// servo_controller.h — Smooth servo control with angle limiting
#ifndef SERVO_CONTROLLER_H
#define SERVO_CONTROLLER_H

#include <ESP32Servo.h>
#include "config.h"

class ServoController {
private:
    Servo servos[3];
    int pins[3] = {SERVO_BASE, SERVO_SHLDR, SERVO_GRIP};
    
    struct Limits {
        int min_deg, max_deg;
        int min_us, max_us;
    };
    
    Limits limits[3] = {
        {BASE_ANGLE_MIN,  BASE_ANGLE_MAX,  SERVO_MIN_US, SERVO_MAX_US},
        {SHLDR_ANGLE_MIN, SHLDR_ANGLE_MAX, SERVO_MIN_US, SERVO_MAX_US},
        {GRIP_ANGLE_MIN,  GRIP_ANGLE_MAX,  SERVO_MIN_US, SERVO_MAX_US},
    };
    
    int current_angles[3] = {90, 90, 90};

    int angleToUs(int servo_idx, int angle) {
        // Clamp angle to limits
        angle = constrain(angle, limits[servo_idx].min_deg, limits[servo_idx].max_deg);
        // Map to microseconds
        return map(angle, 0, 180, limits[servo_idx].min_us, limits[servo_idx].max_us);
    }

public:
    enum ServoId { BASE = 0, SHOULDER = 1, GRIPPER = 2 };

    void begin() {
        // Allow time for servo power to stabilize
        ESP32PWM::allocateTimer(0);
        ESP32PWM::allocateTimer(1);
        ESP32PWM::allocateTimer(2);
        ESP32PWM::allocateTimer(3);
        
        for (int i = 0; i < 3; i++) {
            servos[i].setPeriodHertz(50);  // Standard 50Hz servo
            servos[i].attach(pins[i], limits[i].min_us, limits[i].max_us);
        }
        
        // Move to default position
        moveTo(BASE, 90);
        moveTo(SHOULDER, 90);
        moveTo(GRIPPER, 20);
        delay(500);
    }

    // Move servo to absolute angle (with limits)
    void moveTo(ServoId id, int angle) {
        int idx = (int)id;
        int clamped = constrain(angle, limits[idx].min_deg, limits[idx].max_deg);
        int us = angleToUs(idx, clamped);
        servos[idx].writeMicroseconds(us);
        current_angles[idx] = clamped;
    }

    // Move all three servos at once
    void moveAll(int base, int shoulder, int grip) {
        moveTo(BASE, base);
        moveTo(SHOULDER, shoulder);
        moveTo(GRIPPER, grip);
    }

    // Smooth interpolation between two positions
    // t: 0.0 = from, 1.0 = to
    void moveInterpolated(int from[3], int to[3], float t) {
        int angles[3];
        for (int i = 0; i < 3; i++) {
            angles[i] = from[i] + (int)((to[i] - from[i]) * t);
        }
        moveAll(angles[0], angles[1], angles[2]);
    }

    int getAngle(ServoId id) {
        return current_angles[(int)id];
    }

    void getAngles(int out[3]) {
        out[0] = current_angles[0];
        out[1] = current_angles[1];
        out[2] = current_angles[2];
    }

    void detachAll() {
        for (int i = 0; i < 3; i++) {
            servos[i].detach();
        }
    }
};

#endif
