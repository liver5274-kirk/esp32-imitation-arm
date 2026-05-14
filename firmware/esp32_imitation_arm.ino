/*
 * esp32_imitation_arm.ino — Main sketch
 * 
 * ESP32-S3 Imitation Learning Robot Arm Demo
 * ============================================
 * 
 * Modes:
 *   1. IDLE — Waiting for button press
 *   2. RECORD — IMU glove → record trajectory
 *   3. PLAY — Replay recorded trajectory on servo arm
 * 
 * Controls:
 *   BTN_RECORD — Start/stop recording
 *   BTN_PLAY   — Start/stop playback (loops if held)
 *   BTN_STOP   — Emergency stop (detach servos)
 * 
 * LED:
 *   Off     = IDLE
 *   Blinking red (fast)   = RECORDING
 *   Blinking green (fast) = PLAYING
 *   Solid green           = Trajectory loaded, ready
 *   Solid red             = Error (IMU not found, etc.)
 */

#include <SPIFFS.h>
#include "config.h"
#include "servo_controller.h"
#include "imu_handler.h"
#include "trajectory.h"

// ═══════════════════════════════════════════
// Global objects
// ═══════════════════════════════════════════

ServoController servos;
IMUHandler imu;
TrajectoryEngine traj;

// State
enum Mode { IDLE, RECORDING, PLAYING, ERROR };
Mode mode = IDLE;

// Button debounce
struct Button {
    int pin;
    bool last_state = HIGH;
    bool pressed = false;
    unsigned long last_debounce = 0;
};
Button btn_rec = {BTN_RECORD};
Button btn_play = {BTN_PLAY};
Button btn_stop = {BTN_STOP};

// Timing
unsigned long last_record_tick = 0;
unsigned long last_playback_tick = 0;
unsigned long last_led_tick = 0;
bool led_state = false;

// ═══════════════════════════════════════════
// Setup
// ═══════════════════════════════════════════

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n╔══════════════════════════════════╗");
    Serial.println("║  ESP32 Imitation Arm v1.0      ║");
    Serial.println("║  Record → Replay → Impress     ║");
    Serial.println("╚══════════════════════════════════╝\n");
    
    // ── GPIO ──
    pinMode(BTN_RECORD, INPUT_PULLUP);
    pinMode(BTN_PLAY, INPUT_PULLUP);
    pinMode(BTN_STOP, INPUT_PULLUP);
    pinMode(LED_STATUS, OUTPUT);
    digitalWrite(LED_STATUS, LOW);
    
    // ── SPIFFS ──
    if (!SPIFFS.begin(true)) {
        Serial.println("❌ SPIFFS mount failed");
        setMode(ERROR);
        return;
    }
    Serial.printf("📁 SPIFFS: %d / %d bytes used\n", 
                 SPIFFS.usedBytes(), SPIFFS.totalBytes());
    
    // ── Servos ──
    servos.begin();
    Serial.println("✅ Servos initialized");
    
    // ── IMU ──
    if (!imu.begin()) {
        Serial.println("❌ MPU6050 not found! Check I2C wiring.");
        setMode(ERROR);
        return;
    }
    Serial.println("✅ MPU6050 IMU ready");
    
    // ── Load saved trajectory ──
    if (traj.loadFromFile()) {
        Serial.printf("📂 Loaded previous trajectory (%.1f sec)\n", traj.getDuration());
    }
    
    Serial.println("\n🤖 Ready. Press RECORD to start.");
    Serial.println("   Buttons: REC=" + String(BTN_RECORD) + 
                  " PLAY=" + String(BTN_PLAY) + 
                  " STOP=" + String(BTN_STOP));
    
    setMode(IDLE);
}

// ═══════════════════════════════════════════
// Main Loop
// ═══════════════════════════════════════════

void loop() {
    readButtons();
    updateIMU();
    
    switch (mode) {
        case IDLE:
            loopIdle();
            break;
        case RECORDING:
            loopRecording();
            break;
        case PLAYING:
            loopPlaying();
            break;
        case ERROR:
            loopError();
            break;
    }
    
    updateLED();
}

// ═══════════════════════════════════════════
// Mode Loops
// ═══════════════════════════════════════════

void loopIdle() {
    // Servos stay at last position
    // Check for button presses in readButtons()
}

void loopRecording() {
    unsigned long now = millis();
    
    // Record at fixed rate
    if (now - last_record_tick >= RECORD_INTERVAL_MS) {
        last_record_tick = now;
        
        // Read IMU → map to servo angles
        int base, shoulder, grip;
        imu.getServoAngles(base, shoulder, grip);
        
        // Store to trajectory
        traj.recordFrame(base, shoulder, grip);
        
        // Also move servos to give tactile feedback
        // (The user sees the arm following their hand)
        servos.moveAll(base, shoulder, grip);
    }
}

void loopPlaying() {
    unsigned long now = millis();
    
    if (now - last_playback_tick >= RECORD_INTERVAL_MS) {
        last_playback_tick = now;
        
        int angles[3];
        bool has_more = traj.playbackFrame(angles, false);
        
        if (has_more) {
            servos.moveAll(angles[0], angles[1], angles[2]);
        } else {
            // Playback finished
            setMode(IDLE);
            servos.moveAll(90, 90, 20);  // return to neutral
        }
    }
}

void loopError() {
    // Blink LED slowly to indicate error
    // Wait for reset
}

// ═══════════════════════════════════════════
// IMU Update (runs every loop iteration)
// ═══════════════════════════════════════════

void updateIMU() {
    imu.update();
}

// ═══════════════════════════════════════════
// Button Handling (debounced, edge-triggered)
// ═══════════════════════════════════════════

void readButtons() {
    unsigned long now = millis();
    Button* btns[] = {&btn_rec, &btn_play, &btn_stop};
    int n = 3;
    
    for (int i = 0; i < n; i++) {
        Button* b = btns[i];
        bool reading = digitalRead(b->pin);
        
        if (reading != b->last_state) {
            b->last_debounce = now;
        }
        
        if ((now - b->last_debounce) > 50) {  // 50ms debounce
            if (reading == LOW && !b->pressed) {
                b->pressed = true;
                handleButton(b->pin);
            }
            if (reading == HIGH && b->pressed) {
                b->pressed = false;
            }
        }
        
        b->last_state = reading;
    }
}

void handleButton(int pin) {
    Serial.printf("🔘 Button pressed: %d (mode=%d)\n", pin, mode);
    
    if (pin == BTN_STOP) {
        emergencyStop();
        return;
    }
    
    switch (mode) {
        case IDLE:
            if (pin == BTN_RECORD) {
                traj.startRecording();
                setMode(RECORDING);
            } else if (pin == BTN_PLAY) {
                if (traj.getFrameCount() > 0) {
                    traj.startPlayback();
                    setMode(PLAYING);
                } else {
                    Serial.println("⚠️ No trajectory to play");
                    // Quick blink to indicate error
                    for (int i = 0; i < 3; i++) {
                        digitalWrite(LED_STATUS, HIGH);
                        delay(100);
                        digitalWrite(LED_STATUS, LOW);
                        delay(100);
                    }
                }
            }
            break;
            
        case RECORDING:
            if (pin == BTN_RECORD) {
                traj.stopRecording();
                traj.saveToFile();
                setMode(IDLE);
            }
            break;
            
        case PLAYING:
            if (pin == BTN_PLAY) {
                traj.stopPlayback();
                servos.moveAll(90, 90, 20);
                setMode(IDLE);
            }
            break;
            
        case ERROR:
            // Any button = try to recover
            ESP.restart();
            break;
    }
}

void emergencyStop() {
    Serial.println("🛑 EMERGENCY STOP");
    servos.detachAll();
    traj.clear();
    setMode(IDLE);
    // Re-attach after a moment
    delay(500);
    servos.begin();
    servos.moveAll(90, 90, 20);
}

// ═══════════════════════════════════════════
// LED & Mode Management
// ═══════════════════════════════════════════

void setMode(Mode new_mode) {
    mode = new_mode;
    led_state = false;
    digitalWrite(LED_STATUS, LOW);
    
    const char* names[] = {"IDLE", "RECORDING", "PLAYING", "ERROR"};
    Serial.printf("→ Mode: %s\n", names[new_mode]);
}

void updateLED() {
    unsigned long now = millis();
    int interval;
    bool blinking = true;
    
    switch (mode) {
        case IDLE:
            // Solid ON if trajectory loaded, OFF if empty
            if (traj.getFrameCount() > 0) {
                digitalWrite(LED_STATUS, HIGH);
            } else {
                digitalWrite(LED_STATUS, LOW);
            }
            return;  // no blinking in idle
            
        case RECORDING:
            interval = 150;  // fast red blink → use short interval
            break;
        case PLAYING:
            interval = 200;
            break;
        case ERROR:
            interval = 500;  // slow blink
            break;
    }
    
    if (now - last_led_tick >= interval) {
        last_led_tick = now;
        led_state = !led_state;
        digitalWrite(LED_STATUS, led_state ? HIGH : LOW);
    }
}
