# config.h — Pin definitions and constants for ESP32 Imitation Arm

#ifndef CONFIG_H
#define CONFIG_H

// ═══════════════════════════════════════════════
// Pin Definitions (ESP32-S3 DevKit)
// ═══════════════════════════════════════════════

// I2C for MPU6050
#define I2C_SDA      41
#define I2C_SCL      42

// Servo PWM pins
#define SERVO_BASE   5    // Base rotation (horizontal sweep)
#define SERVO_SHLDR  6    // Shoulder lift (vertical)
#define SERVO_GRIP    7    // Gripper open/close

// Control buttons (active LOW with internal pullup)
#define BTN_RECORD   10
#define BTN_PLAY     11
#define BTN_STOP     12

// Status LED
#define LED_STATUS   13

// ═══════════════════════════════════════════════
// Timing
// ═══════════════════════════════════════════════

#define RECORD_HZ      50     // Samples per second during recording
#define PLAYBACK_HZ    50     // Updates per second during playback
#define RECORD_INTERVAL_MS  (1000 / RECORD_HZ)

// ═══════════════════════════════════════════════
// Servo Limits (microseconds) — SG90 safe range
// ═══════════════════════════════════════════════

#define SERVO_MIN_US  500
#define SERVO_MAX_US  2400
#define SERVO_MID_US  1500

// Per-servo angle ranges (degrees) and directions
// servo_base:  0° = left,  180° = right (horizontal sweep)
// servo_shldr: 0° = down,  180° = up   (vertical lift)
// servo_grip:  0° = open,  180° = closed

#define BASE_ANGLE_MIN    0
#define BASE_ANGLE_MAX    180
#define SHLDR_ANGLE_MIN   30    // prevent hitting table
#define SHLDR_ANGLE_MAX   150
#define GRIP_ANGLE_MIN    20    // slightly open
#define GRIP_ANGLE_MAX    140   // tight grip

// ═══════════════════════════════════════════════
// MPU6050 IMU — Angle Mapping
// ═══════════════════════════════════════════════

// The IMU is worn on the back of the hand.
// 
// Hand pitch (up/down)  → shoulder servo angle
//   Hand horizontal = 90°, hand up = 150°, hand down = 30°
//
// Hand yaw (left/right) → base servo angle
//   Hand forward = 90°, hand left = 0°, hand right = 180°
//
// Hand roll (tilt)      → gripper servo angle
//   Palm down = open, palm up = closed

#define IMU_PITCH_OFFSET    0.0f   // calibrate: what pitch = 90° servo
#define IMU_YAW_OFFSET      0.0f
#define IMU_ROLL_OFFSET     0.0f

// Sensitivity: how many IMU degrees = 1 servo degree
#define PITCH_TO_SERVO      1.0f
#define YAW_TO_SERVO        0.5f   // yaw range is larger, compress it
#define ROLL_TO_SERVO       2.0f   // roll range is smaller, amplify

// ═══════════════════════════════════════════════
// Recording Buffer
// ═══════════════════════════════════════════════

// ESP32-S3 PSRAM: up to 8MB available
// Each frame: 12 bytes (3 × float = servo angles)
// At 50Hz, 60 seconds = 3000 frames = 36KB
// 5 minutes = 15000 frames = 180KB — easily fits

#define MAX_FRAMES      18000   // ~6 minutes at 50Hz
#define TRAJECTORY_FILE "/trajectory.bin"

// ═══════════════════════════════════════════════
// WiFi (optional — for streaming to Bridge Server)
// ═══════════════════════════════════════════════

#define WIFI_SSID     "YOUR_WIFI"
#define WIFI_PASS     "YOUR_PASS"
#define BRIDGE_HOST   "192.168.1.100"
#define BRIDGE_PORT   8765

// Comment this out for standalone (no WiFi) mode:
// #define ENABLE_WIFI

#endif
