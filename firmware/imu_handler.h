// imu_handler.h — MPU6050 I2C driver with complementary filter
#ifndef IMU_HANDLER_H
#define IMU_HANDLER_H

#include <Wire.h>
#include "config.h"

class IMUHandler {
private:
    // MPU6050 I2C address (AD0 pin = GND → 0x68)
    const uint8_t MPU_ADDR = 0x68;
    
    // Calibration offsets (updated during begin())
    float gyro_bias[3] = {0, 0, 0};
    
    // Current orientation (degrees)
    float pitch = 0, roll = 0, yaw = 0;
    
    // Last update time
    unsigned long last_update_us = 0;
    
    // Complementary filter weight (0.98 = mostly gyro, 0.02 = accel correction)
    const float ALPHA = 0.98f;

public:
    bool begin() {
        Wire.begin(I2C_SDA, I2C_SCL);
        Wire.setClock(400000);  // 400kHz — MPU6050 supports it
        
        // Wake up MPU6050
        Wire.beginTransmission(MPU_ADDR);
        Wire.write(0x6B);  // PWR_MGMT_1 register
        Wire.write(0x00);  // Wake up, use internal 8MHz oscillator
        if (Wire.endTransmission() != 0) {
            return false;  // MPU6050 not found
        }
        
        // Configure accelerometer: ±2g
        Wire.beginTransmission(MPU_ADDR);
        Wire.write(0x1C);  // ACCEL_CONFIG
        Wire.write(0x00);  // ±2g
        Wire.endTransmission();
        
        // Configure gyroscope: ±250°/s (most sensitive)
        Wire.beginTransmission(MPU_ADDR);
        Wire.write(0x1B);  // GYRO_CONFIG
        Wire.write(0x00);  // ±250°/s
        Wire.endTransmission();
        
        // Calibrate gyroscope (average 200 samples)
        calibrateGyro();
        
        last_update_us = micros();
        return true;
    }
    
    void calibrateGyro() {
        const int N = 200;
        float sum_x = 0, sum_y = 0, sum_z = 0;
        
        for (int i = 0; i < N; i++) {
            int16_t gx, gy, gz;
            readGyroRaw(gx, gy, gz);
            sum_x += gx;
            sum_y += gy;
            sum_z += gz;
            delay(2);
        }
        
        gyro_bias[0] = sum_x / N;
        gyro_bias[1] = sum_y / N;
        gyro_bias[2] = sum_z / N;
        
        Serial.printf("Gyro bias: %.1f, %.1f, %.1f\n", 
                      gyro_bias[0], gyro_bias[1], gyro_bias[2]);
    }
    
    // Read and update orientation (call at a fixed rate, e.g., 50Hz)
    void update() {
        unsigned long now = micros();
        float dt = (now - last_update_us) / 1000000.0f;  // seconds
        last_update_us = now;
        
        if (dt <= 0 || dt > 0.1f) {
            dt = 0.02f;  // fallback to 50Hz assumption
        }
        
        // Read raw data
        int16_t ax, ay, az, gx, gy, gz;
        readAccelRaw(ax, ay, az);
        readGyroRaw(gx, gy, gz);
        
        // Convert gyro to °/s (subtract bias)
        float gyro_x = (gx - gyro_bias[0]) / 131.0f;  // ±250°/s → 131 LSB/°/s
        float gyro_y = (gy - gyro_bias[1]) / 131.0f;
        float gyro_z = (gz - gyro_bias[2]) / 131.0f;
        
        // Convert accel to g
        float accel_x = ax / 16384.0f;  // ±2g → 16384 LSB/g
        float accel_y = ay / 16384.0f;
        float accel_z = az / 16384.0f;
        
        // Compute angles from accelerometer (gravity vector)
        float accel_pitch = atan2(-accel_x, sqrt(accel_y * accel_y + accel_z * accel_z)) * 180.0f / PI;
        float accel_roll  = atan2(accel_y, accel_z) * 180.0f / PI;
        
        // Integrate gyroscope
        pitch += gyro_x * dt;
        roll  += gyro_y * dt;
        yaw   += gyro_z * dt;
        
        // Complementary filter: fuse accel and gyro
        pitch = ALPHA * pitch + (1.0f - ALPHA) * accel_pitch;
        roll  = ALPHA * roll  + (1.0f - ALPHA) * accel_roll;
        // Yaw has no absolute reference without magnetometer — gyro-only drift
        
        // Wrap yaw to -180..180
        while (yaw > 180) yaw -= 360;
        while (yaw < -180) yaw += 360;
    }
    
    // IMU → Servo angle mapping
    // Converts the IMU orientation on the user's hand into servo commands
    void getServoAngles(int& base, int& shoulder, int& grip) {
        // Pitch (hand up/down) → shoulder servo
        // IMU pitch: -90° (hand pointing down) to +90° (hand pointing up)
        // Map to servo: 30° (down) to 150° (up), centered at 90°
        shoulder = constrain(90 + (int)(pitch * PITCH_TO_SERVO), 
                            SHLDR_ANGLE_MIN, SHLDR_ANGLE_MAX);
        
        // Yaw (hand left/right) → base servo
        // IMU yaw direction: positive = right turn
        base = constrain(90 + (int)(yaw * YAW_TO_SERVO),
                        BASE_ANGLE_MIN, BASE_ANGLE_MAX);
        
        // Roll (palm tilt) → gripper
        // IMU roll: -90° (palm down/flat) to +90° (palm up)
        // Map: palm down = open (20°), palm up = closed (140°)
        grip = constrain(80 + (int)(roll * ROLL_TO_SERVO),
                        GRIP_ANGLE_MIN, GRIP_ANGLE_MAX);
    }
    
    float getPitch() { return pitch; }
    float getRoll()  { return roll; }
    float getYaw()   { return yaw; }

private:
    void readAccelRaw(int16_t& x, int16_t& y, int16_t& z) {
        Wire.beginTransmission(MPU_ADDR);
        Wire.write(0x3B);  // ACCEL_XOUT_H
        Wire.endTransmission(false);
        Wire.requestFrom(MPU_ADDR, (uint8_t)6);
        
        x = (Wire.read() << 8) | Wire.read();
        y = (Wire.read() << 8) | Wire.read();
        z = (Wire.read() << 8) | Wire.read();
    }
    
    void readGyroRaw(int16_t& x, int16_t& y, int16_t& z) {
        Wire.beginTransmission(MPU_ADDR);
        Wire.write(0x43);  // GYRO_XOUT_H
        Wire.endTransmission(false);
        Wire.requestFrom(MPU_ADDR, (uint8_t)6);
        
        x = (Wire.read() << 8) | Wire.read();
        y = (Wire.read() << 8) | Wire.read();
        z = (Wire.read() << 8) | Wire.read();
    }
};

#endif
