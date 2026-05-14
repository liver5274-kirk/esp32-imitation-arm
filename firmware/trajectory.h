// trajectory.h — Recording and playback engine
#ifndef TRAJECTORY_H
#define TRAJECTORY_H

#include <SPIFFS.h>
#include "config.h"

struct TrajectoryFrame {
    int base_angle;
    int shoulder_angle;
    int grip_angle;
};

class TrajectoryEngine {
private:
    TrajectoryFrame buffer[MAX_FRAMES];
    int frame_count = 0;
    bool is_recording = false;
    bool is_playing = false;
    int play_index = 0;
    unsigned long last_record_time = 0;

public:
    // ── Recording ──

    void startRecording() {
        frame_count = 0;
        is_recording = true;
        is_playing = false;
        play_index = 0;
        last_record_time = millis();
        Serial.println("🔴 RECORDING started");
    }

    // Call at fixed interval (RECORD_HZ)
    void recordFrame(int base, int shoulder, int grip) {
        if (!is_recording) return;
        if (frame_count >= MAX_FRAMES) {
            stopRecording();
            Serial.println("⚠️ Buffer full — recording stopped");
            return;
        }
        
        buffer[frame_count].base_angle = base;
        buffer[frame_count].shoulder_angle = shoulder;
        buffer[frame_count].grip_angle = grip;
        frame_count++;
    }

    void stopRecording() {
        is_recording = false;
        Serial.printf("⏹ Recording stopped. %d frames (%d seconds)\n", 
                     frame_count, frame_count / RECORD_HZ);
    }

    bool isRecording() { return is_recording; }
    int getFrameCount() { return frame_count; }
    float getDuration() { return (float)frame_count / RECORD_HZ; }

    // ── Playback ──

    void startPlayback() {
        if (frame_count == 0) {
            Serial.println("⚠️ No trajectory recorded");
            return;
        }
        is_playing = true;
        is_recording = false;
        play_index = 0;
        Serial.printf("▶ PLAYBACK started. %d frames (%.1f sec)\n", 
                     frame_count, getDuration());
    }

    // Call at fixed interval (PLAYBACK_HZ).
    // Returns true if there are more frames, false when done.
    // out_angles receives the interpolated servo positions.
    bool playbackFrame(int out_angles[3], bool loop = false) {
        if (!is_playing) return false;
        
        if (play_index >= frame_count) {
            if (loop) {
                play_index = 0;
                Serial.println("↩ Looping");
            } else {
                stopPlayback();
                return false;
            }
        }
        
        // Get current and next frame
        int curr = play_index;
        int next = (play_index + 1 < frame_count) ? play_index + 1 : curr;
        
        // For smooth motion, we can interpolate between frames.
        // For simplicity in v1, use direct frame values.
        // (Interpolation would require sub-frame timing.)
        out_angles[0] = buffer[curr].base_angle;
        out_angles[1] = buffer[curr].shoulder_angle;
        out_angles[2] = buffer[curr].grip_angle;
        
        play_index++;
        return true;
    }

    void stopPlayback() {
        is_playing = false;
        play_index = 0;
        Serial.println("⏹ Playback finished");
    }

    bool isPlaying() { return is_playing; }
    int getPlayProgress() { return play_index; }

    // ── Persistence (SPIFFS) ──

    bool saveToFile(const char* path = TRAJECTORY_FILE) {
        File f = SPIFFS.open(path, "w");
        if (!f) {
            Serial.println("❌ Cannot open file for writing");
            return false;
        }
        
        // Write header: frame count + sample rate
        f.write((uint8_t*)&frame_count, sizeof(frame_count));
        int hz = RECORD_HZ;
        f.write((uint8_t*)&hz, sizeof(hz));
        
        // Write all frames
        size_t bytes = frame_count * sizeof(TrajectoryFrame);
        f.write((uint8_t*)buffer, bytes);
        f.close();
        
        Serial.printf("💾 Saved %d frames (%d bytes) to %s\n", 
                     frame_count, bytes, path);
        return true;
    }

    bool loadFromFile(const char* path = TRAJECTORY_FILE) {
        if (!SPIFFS.exists(path)) {
            Serial.println("❌ No saved trajectory found");
            return false;
        }
        
        File f = SPIFFS.open(path, "r");
        if (!f) return false;
        
        // Read header
        f.read((uint8_t*)&frame_count, sizeof(frame_count));
        int saved_hz;
        f.read((uint8_t*)&saved_hz, sizeof(saved_hz));
        
        if (frame_count > MAX_FRAMES) {
            Serial.printf("⚠️ File has %d frames, buffer max is %d — truncating\n", 
                         frame_count, MAX_FRAMES);
            frame_count = MAX_FRAMES;
        }
        
        // Read frames
        size_t bytes = frame_count * sizeof(TrajectoryFrame);
        f.read((uint8_t*)buffer, bytes);
        f.close();
        
        Serial.printf("📂 Loaded %d frames (%.1f sec @ %dHz)\n", 
                     frame_count, getDuration(), saved_hz);
        return true;
    }

    void clear() {
        frame_count = 0;
        is_recording = false;
        is_playing = false;
    }
};

#endif
