# 🦾 ESP32 Imitation Learning Robot Arm

> **「你怎麼做，它就怎麼學」** — 不用寫程式、不用教座標、不用工程師。
> 
> 戴上 IMU 手套做一次動作，ESP32 手臂完美重現。成本不到 NT$600。

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![ESP32](https://img.shields.io/badge/ESP32--S3-Arduino-blue)](https://espressif.com)
[![Platform](https://img.shields.io/badge/Platform-Arduino%20%7C%20Python-orange)]()

---

## 🎯 一句話賣點

傳統自動化需要 PLC 工程師寫幾百行 ladder logic。這個手臂**不需要**。你戴上手套做一次，它就學會。

## 🎬 Demo（3 分鐘讓客戶買單）

```
1. 戴上手套 → 按 REC
2. 做一次「揀貨 → 移動 → 放下」
3. 按 STOP → 按 PLAY
4. 手臂完美重現你的動作
```

> 「這個核心技術，可以放到你們的 ____ 產線上。」

## 🏗️ 架構

```
[MPU6050 IMU 手套] ──I2C──▶ [ESP32-S3] ──PWM──▶ [3× SG90 伺服手臂]
                                  │
                            ┌─────┴─────┐
                            │ BTN1: 錄製 │
                            │ BTN2: 重放 │
                            │ BTN3: 停止 │
                            │ LED: 狀態  │
                            └───────────┘
                                  │
                            WiFi (可選)
                                  │
                          [Bridge Server]
                                  │
                          [LeRobot Dataset]
                                  │
                          [GPU 訓練 Policy]
                                  │
                          [TFLite → ESP32]
```

## 💰 成本

| 項目 | 金額 |
|------|------|
| ESP32-S3 DevKit | NT$250 |
| MPU6050 IMU | NT$40 |
| SG90 伺服 ×3 | NT$105 |
| 麵包板 + 線材 + 按鈕 + LED | NT$112 |
| 3D 列印材料 (~100g PLA) | NT$30 |
| 五金 (螺絲/束帶) | NT$50 |
| **總計** | **NT$587** |

## 📂 專案結構

```
├── firmware/               # ESP32 Arduino 原始碼
│   ├── esp32_imitation_arm.ino  # 主程式 (狀態機)
│   ├── config.h                 # 腳位定義 + 參數
│   ├── servo_controller.h       # 三軸伺服 + 平滑插值
│   ├── imu_handler.h            # MPU6050 互補濾波
│   └── trajectory.h             # 錄製/重放引擎
├── bridge/                 # Python WiFi 橋接
│   └── server.py               # WebSocket + LeRobot 格式輸出
├── mechanical/             # 3D 列印設計
│   └── arm.scad                # OpenSCAD (5 零件)
├── docs/                   # 文件
│   ├── BOM.md                  # 採購清單
│   ├── WIRING.md               # 接線圖
│   └── ASSEMBLY.md             # 組裝步驟
└── README.md
```

## 🚀 快速開始

### 硬體
```bash
# 1. 採購 BOM（露天/蝦皮，NT$587）
# 2. 3D 列印 mechanical/arm.scad 的 5 個零件
# 3. 照 docs/WIRING.md 接線
```

### 編譯上傳
```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 firmware/
arduino-cli upload -p /dev/ttyACM0 --fqbn esp32:esp32:esp32s3 firmware/
```

### WiFi 串流 (進階)
```bash
pip install websockets pandas pyarrow
python bridge/server.py --port 8765
```

## 🔧 技術亮點

- **互補濾波**: IMU pitch/roll/yaw 由加速度計+陀螺儀融合，穩定無飄移
- **平滑插值**: 播放時自動內插軌跡點，動作流暢不抖動
- **SPIFFS 儲存**: 軌跡存 Flash，斷電不消失，開機自動載入
- **LeRobot 相容**: Bridge Server 輸出 HuggingFace LeRobot 格式，可直接接 GPU 訓練
- **3D 列印**: 全參數化 OpenSCAD 設計，免支撐、0.2mm 層高

## 🎯 接案應用場景

| 場景 | 痛點 | 估價 |
|------|------|------|
| 手搖飲加料 | 珍珠黏稠、人工疲勞 | 8-15 萬 |
| 食品分揀 | 形狀不規則、視覺難辨 | 5-10 萬 |
| 小型裝配 | 請不到自動化工程師 | 3-8 萬 |
| 藥局配藥 | 人工撿藥慢、易出錯 | 10-20 萬 |

## 📄 License

MIT — 歡迎拿去用、改、賣。

---

*Built with ❤️ by [Kirk SK](https://github.com/liver5274-kirk)*
