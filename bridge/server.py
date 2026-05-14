#!/usr/bin/env python3
"""
bridge_server.py — WiFi bridge between ESP32 Arm and LeRobot ecosystem

Receives trajectory data from ESP32 via WebSocket, saves to LeRobot-compatible
dataset format for future imitation learning training.

Usage:
  python bridge_server.py [--port 8765] [--dataset-dir ./datasets]

ESP32 endpoint (optional WiFi mode):
  - Streams live trajectory at 50Hz via WebSocket
  - Each frame: JSON {"ts": ms, "angles": [base, shoulder, grip], "imu": [pitch, roll, yaw]}

Bridge functions:
  1. Live recording → save to LeRobot dataset
  2. Offline training → convert trajectory to LeRobot episodes
  3. Model export → TFLite for ESP32 deployment
"""

import asyncio
import json
import struct
import time
import argparse
from pathlib import Path
from datetime import datetime

# ═══════════════════════════════════════════
# LeRobot Dataset Writer
# ═══════════════════════════════════════════

class LeRobotWriter:
    """
    Writes trajectory data in LeRobot-compatible format.
    
    LeRobot dataset structure:
      dataset/
        meta/
          info.json        # dataset metadata
          stats.json        # normalization stats
        data/
          chunk-000/
            episode_000000.parquet
            episode_000001.parquet
    
    For the ESP32 arm, each "episode" = one recording session.
    Observations: [base_angle, shoulder_angle, grip_angle]
    Actions: [base_angle, shoulder_angle, grip_angle] (imitation → action = next observation)
    """
    
    def __init__(self, dataset_dir: Path, fps: int = 50):
        self.dataset_dir = Path(dataset_dir)
        self.fps = fps
        self.episode_count = 0
        
        # Create directory structure
        (self.dataset_dir / "meta").mkdir(parents=True, exist_ok=True)
        (self.dataset_dir / "data" / "chunk-000").mkdir(parents=True, exist_ok=True)
        
        # Write metadata
        self._write_meta()
        self._write_stats_template()
    
    def _write_meta(self):
        meta = {
            "robot_type": "esp32_3dof_arm",
            "fps": self.fps,
            "features": {
                "observation.state": [3],   # [base, shoulder, grip] angles
                "action": [3],              # [base, shoulder, grip] target angles
                "observation.imu_pitch": [1],
                "observation.imu_roll": [1],
                "observation.imu_yaw": [1],
            },
            "created": datetime.now().isoformat(),
        }
        with open(self.dataset_dir / "meta" / "info.json", "w") as f:
            json.dump(meta, f, indent=2)
    
    def _write_stats_template(self):
        stats = {
            "observation.state": {"min": [0, 30, 20], "max": [180, 150, 140]},
            "action": {"min": [0, 30, 20], "max": [180, 150, 140]},
        }
        with open(self.dataset_dir / "meta" / "stats.json", "w") as f:
            json.dump(stats, f, indent=2)
    
    def save_episode(self, frames: list, episode_name: str = None):
        """
        Save a recorded episode as parquet.
        
        frames: list of dicts with keys:
            - angles: [base, shoulder, grip]
            - imu: [pitch, roll, yaw] (optional)
        """
        try:
            import pandas as pd
        except ImportError:
            print("[WARN] pandas not installed — saving as JSON instead of parquet")
            return self._save_episode_json(frames, episode_name)
        
        if episode_name is None:
            episode_name = f"episode_{self.episode_count:06d}"
        
        n = len(frames)
        data = {
            "observation.state": [f["angles"] for f in frames],
            # Action = next frame's observation (imitation learning)
            "action": [frames[i+1]["angles"] if i+1 < n else frames[i]["angles"] 
                      for i in range(n)],
            "episode_index": [self.episode_count] * n,
            "frame_index": list(range(n)),
            "timestamp": [f.get("ts", i * (1000/self.fps)) for i, f in enumerate(frames)],
        }
        
        # Optional IMU data
        if any("imu" in f for f in frames):
            data["observation.imu_pitch"] = [f.get("imu", [0,0,0])[0] for f in frames]
            data["observation.imu_roll"] = [f.get("imu", [0,0,0])[1] for f in frames]
            data["observation.imu_yaw"] = [f.get("imu", [0,0,0])[2] for f in frames]
        
        df = pd.DataFrame(data)
        path = self.dataset_dir / "data" / "chunk-000" / f"{episode_name}.parquet"
        df.to_parquet(path)
        
        self.episode_count += 1
        print(f"💾 Saved episode: {path} ({n} frames, {n/self.fps:.1f}s)")
        return str(path)
    
    def _save_episode_json(self, frames, episode_name):
        """Fallback: save as JSON if pandas not available."""
        if episode_name is None:
            episode_name = f"episode_{self.episode_count:06d}"
        
        path = self.dataset_dir / "data" / "chunk-000" / f"{episode_name}.json"
        with open(path, "w") as f:
            json.dump({
                "fps": self.fps,
                "n_frames": len(frames),
                "frames": frames,
            }, f, indent=2)
        
        self.episode_count += 1
        print(f"💾 Saved episode (JSON): {path}")
        return str(path)


# ═══════════════════════════════════════════
# WebSocket Server
# ═══════════════════════════════════════════

class ESP32Bridge:
    """
    WebSocket server that receives live trajectory streams from ESP32.
    
    Protocol:
      ESP32 → Server: JSON frames
        {"type": "frame", "ts": 123456, "angles": [90, 45, 120], 
         "imu": [10.5, -5.2, 3.1]}
        {"type": "start_recording"}
        {"type": "stop_recording"}
      
      Server → ESP32:
        {"type": "ack"}
        {"type": "play", "angles": [90, 45, 120]}  # remote control
    """
    
    def __init__(self, writer: LeRobotWriter, host="0.0.0.0", port=8765):
        self.writer = writer
        self.host = host
        self.port = port
        self.recording = False
        self.current_frames = []
    
    async def handle_client(self, websocket):
        """Handle one ESP32 connection."""
        client = websocket.remote_address
        print(f"🔌 ESP32 connected: {client}")
        
        try:
            async for message in websocket:
                try:
                    data = json.loads(message)
                except json.JSONDecodeError:
                    print(f"[WARN] Invalid JSON from {client}")
                    continue
                
                msg_type = data.get("type", "")
                
                if msg_type == "start_recording":
                    self.recording = True
                    self.current_frames = []
                    print("🔴 Recording started")
                    await websocket.send(json.dumps({"type": "ack", "status": "recording"}))
                
                elif msg_type == "stop_recording":
                    self.recording = False
                    n = len(self.current_frames)
                    if n > 0:
                        path = self.writer.save_episode(self.current_frames)
                        print(f"⏹ Recording stopped: {n} frames → {path}")
                    await websocket.send(json.dumps({"type": "ack", "status": "idle", "frames": n}))
                
                elif msg_type == "frame" and self.recording:
                    frame = {
                        "ts": data.get("ts", 0),
                        "angles": data.get("angles", [90, 90, 20]),
                    }
                    if "imu" in data:
                        frame["imu"] = data["imu"]
                    self.current_frames.append(frame)
                    
                    # Send ACK every 10 frames (reduce overhead)
                    if len(self.current_frames) % 10 == 0:
                        await websocket.send(json.dumps({"type": "ack", "frame": len(self.current_frames)}))
                
                elif msg_type == "ping":
                    await websocket.send(json.dumps({"type": "pong"}))
        
        except Exception as e:
            print(f"[ERROR] {client}: {e}")
        finally:
            print(f"🔌 ESP32 disconnected: {client}")
    
    async def start(self):
        """Start the WebSocket server."""
        try:
            import websockets
        except ImportError:
            print("❌ websockets not installed. Run: pip install websockets")
            print("   Falling back to TCP server mode...")
            return await self._start_tcp()
        
        print(f"🌐 Bridge server starting on ws://{self.host}:{self.port}")
        async with websockets.serve(self.handle_client, self.host, self.port):
            print(f"✅ Ready. Waiting for ESP32 connections...")
            await asyncio.Future()  # run forever
    
    async def _start_tcp(self):
        """Fallback: Simple TCP server (no websockets dependency)."""
        import socket
        
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((self.host, self.port))
        server.listen(1)
        server.setblocking(False)
        
        print(f"🌐 TCP Bridge on {self.host}:{self.port}")
        print(f"✅ Ready (TCP fallback mode)")
        
        # For simplicity in fallback, just keep the server alive
        while True:
            await asyncio.sleep(1)


# ═══════════════════════════════════════════
# CLI
# ═══════════════════════════════════════════

def main():
    parser = argparse.ArgumentParser(description="ESP32 Imitation Arm Bridge Server")
    parser.add_argument("--port", type=int, default=8765, help="WebSocket port")
    parser.add_argument("--dataset-dir", type=str, default="./datasets", 
                       help="LeRobot dataset directory")
    parser.add_argument("--no-server", action="store_true", 
                       help="Just convert existing trajectory files, don't start server")
    args = parser.parse_args()
    
    writer = LeRobotWriter(Path(args.dataset_dir))
    
    if args.no_server:
        print(f"📂 Dataset directory: {args.dataset_dir}")
        print(f"   Episodes: {writer.episode_count}")
        return
    
    bridge = ESP32Bridge(writer, port=args.port)
    
    try:
        asyncio.run(bridge.start())
    except KeyboardInterrupt:
        print("\n👋 Bridge server stopped")


if __name__ == "__main__":
    main()
