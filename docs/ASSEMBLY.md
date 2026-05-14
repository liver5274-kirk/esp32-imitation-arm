# Assembly Instructions — ESP32 Imitation Arm

## 步驟 1：3D 列印（前一天）

1. 從 `mechanical/arm.scad` 匯出 7 個 STL：
   - 用 OpenSCAD 打開 `arm.scad`
   - 分別取消註解每個 module，按 F6 → Export as STL
   - 或用 PrusaSlicer 直接開 `.scad`

2. 切片設定：
   - Layer: 0.2mm
   - Infill: 20% grid
   - Perimeters: 3
   - No supports (設計時已避免懸空)
   - Brim: 5mm（base_plate 和 turntable 建議）

3. 列印順序：base_plate → turntable → lower_arm → upper_arm → grippers → imu_clip

## 步驟 2：組裝手臂（30 分鐘）

### 2.1 Base
1. 將 SG90 伺服裝入 `base_plate` 的凹槽
2. 用 M2 螺絲從底部鎖定（伺服耳朵對準底板的孔）
3. 將伺服 horn 鎖到 `turntable` 底部（用附贈的小螺絲）
4. 把 turntable 壓上 base 伺服，確定 horn 卡入

### 2.2 Lower Arm
5. 將第二顆 SG90 裝入 `lower_arm` 底部凹槽（這是 shoulder）
6. M2 螺絲鎖定
7. 把 lower_arm 底部 horn 鎖到 turntable 的側面（讓手臂能前後擺動）

### 2.3 Upper Arm + Gripper
8. 第三顆 SG90 裝入 `upper_arm` 尾端（這是 gripper servo）
9. 把 upper_arm 的根部 horn 鎖到 lower_arm 頂部伺服
10. 把 `gripper_left` 和 `gripper_right` 裝到 gripper servo 的 horn 上
    - 注意：兩片 gripper 要對稱，左右各一片
    - 用 M2 螺絲穿過 gripper 的孔鎖到 horn 上

## 步驟 3：IMU 手套（5 分鐘）

1. 把 MPU6050 放入 `imu_clip` 的凹槽
2. 用彈性束帶穿過 clip 兩側的槽
3. 綁在手背上（晶片朝上，排針朝手腕方向）
4. 杜邦線從 clip 往手臂方向走，用束線帶固定在手腕

## 步驟 4：接線（15 分鐘）

照 `docs/WIRING.md` 接線。

關鍵檢查：
- [ ] MPU6050 的 VCC 接 3.3V（不是 5V！）
- [ ] 三個伺服的電源從 VBUS(5V) 直接拉
- [ ] 所有 GND 共地
- [ ] 按鈕一腳接 GPIO，一腳接 GND（用 INPUT_PULLUP）

## 步驟 5：上傳韌體（5 分鐘）

### Arduino IDE 設定：
1. 安裝 ESP32 開發板：File → Preferences → Additional Boards Manager URLs
   貼上：`https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. 安裝函式庫：Tools → Manage Libraries
   - `ESP32Servo` by Kevin Harrington
   - `MPU6050` by Electronic Cats（或用 I2C 直接讀）
3. 選擇開發板：`ESP32S3 Dev Module`
4. USB 接上，選擇 Port，按 Upload

### 或用 arduino-cli：
```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 firmware/esp32_imitation_arm.ino
arduino-cli upload -p /dev/ttyACM0 --fqbn esp32:esp32:esp32s3 firmware/
```

## 步驟 6：校正與測試（5 分鐘）

1. **校正 IMU**：
   - 上傳後打開 Serial Monitor (115200 baud)
   - 看到 `Gyro bias: X, Y, Z` — 這是自動校正值
   - 手平放不動，看 `pitch/roll/yaw` 應該接近 0

2. **測試錄製**：
   - 按 REC 按鈕（GPIO10）
   - LED 快速閃爍 = 錄製中
   - 手做動作：上下（pitch）、左右（yaw）、翻轉（roll）
   - 手臂應該即時跟隨你的手
   - 再按一次 REC 停止 → Serial 顯示 `X frames saved`

3. **測試重放**：
   - 按 PLAY 按鈕（GPIO11）
   - LED 閃爍綠色 = 播放中
   - 手臂重現你的動作
   - 播放完自動停止

4. **調參數**（如果需要）：
   編輯 `firmware/config.h`：
   - `PITCH_TO_SERVO`：調上下靈敏度
   - `YAW_TO_SERVO`：調左右靈敏度
   - `ROLL_TO_SERVO`：調夾爪靈敏度

## 給客戶的 Demo 流程（3 分鐘）

> **0:00-0:30** — 展示手臂，說明「不用寫程式」
> **0:30-1:30** — 戴上手套，按 REC，做一次揀貨動作，按 STOP
> **1:30-2:30** — 按 PLAY，手臂自己重現（「你剛剛教的，它學會了」）
> **2:30-3:00** — 結尾：「這個核心技術，可以放到你的 ____ 產線上」

## 下一步擴展

1. **WiFi 串流**：取消註解 `config.h` 的 `#define ENABLE_WIFI`，啟動 `bridge/server.py`
2. **多段軌跡**：按 STOP → 換動作 → REC → 按 PLAY 選不同軌跡（長按切換）
3. **LeRobot 訓練**：收集多段 episodes → Colab 訓練 policy → 轉 TFLite → OTA 部署
4. **加裝吸盤/夾爪**：把 gripper servo 換成電磁閥或真空泵
