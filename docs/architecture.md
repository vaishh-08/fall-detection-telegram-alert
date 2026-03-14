# System Architecture

## Workflow

MPU6050 Sensor → ESP32 → Fall Detection Algorithm → Telegram Alert

## Description

1. Accelerometer measures body motion.
2. ESP32 analyzes sudden acceleration changes.
3. If fall threshold is exceeded, the system sends an alert through Telegram.