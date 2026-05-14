# Wiring Diagram

## ESP32-S3 ↔ MPU6050 (I2C)

```
ESP32-S3          MPU6050 (GY-521)
────────          ────────────────
3.3V      ────▶   VCC
GND       ────▶   GND
GPIO 41   ────▶   SDA
GPIO 42   ────▶   SCL
```

## ESP32-S3 ↔ Servos (PWM)

```
ESP32-S3          SG90 ×3
────────          ────────
5V (VBUS)  ───▶   紅線 (電源) — 全部並聯
GND        ───▶   棕線 (地線) — 全部並聯
GPIO 5     ───▶   橙線 (信號) — Base 伺服
GPIO 6     ───▶   橙線 (信號) — Shoulder 伺服
GPIO 7     ───▶   橙線 (信號) — Gripper 伺服
```

⚠️ **注意**：SG90 三個一起用會吃 ~2A，最好從 USB 供電直接拉，不要經過 ESP32 的 3.3V。

## ESP32-S3 ↔ 按鈕 + LED

```
ESP32-S3          元件
────────          ────
GPIO 10   ───▶    按鈕 REC (另一腳 → GND)
GPIO 11   ───▶    按鈕 PLAY (另一腳 → GND)
GPIO 12   ───▶    按鈕 STOP (另一腳 → GND)
GPIO 13   ───▶    220Ω 電阻 ──▶ LED 陽極 ──▶ GND
```

## 完整接線圖 (ASCII)

```
                    ┌──────────────────────────┐
                    │     ESP32-S3 DevKit       │
                    │                          │
   MPU6050 ──I2C──▶│ GPIO41(SDA)  GPIO42(SCL) │
                    │                          │
   BTN_REC ───────▶│ GPIO10                   │
   BTN_PLAY ──────▶│ GPIO11                   │
   BTN_STOP ──────▶│ GPIO12                   │
   LED ◀───────────│ GPIO13                   │
                    │                          │
                    │ GPIO5 ────▶ SERVO BASE   │
                    │ GPIO6 ────▶ SERVO SHLDR  │
                    │ GPIO7 ────▶ SERVO GRIP   │
                    │                          │
                    │ VBUS(5V) ──▶ 伺服電源    │
                    │ GND     ──▶ 共地         │
                    └──────────────────────────┘
```

## Breadboard 布局建議

```
   [麵包板左側 (+)]── ESP32 5V
   [麵包板左側 (-)]── ESP32 GND
   
   伺服接線：
   Base   紅→(+), 棕→(-), 橙→GPIO5
   Shldr  紅→(+), 棕→(-), 橙→GPIO6
   Grip   紅→(+), 棕→(-), 橙→GPIO7
   
   MPU6050 放在麵包板中央
   按鈕 ×3 放在麵包板右側，共地接 GND
```
