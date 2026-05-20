# ESP32-S3 Smart Camera (Waveshare Touch LCD 2)

基于**微雪 ESP32-S3-Touch-LCD-2** 开发板的智能相机项目。

## 功能

- 摄像头视频预览（OV5640, 320x240@25fps）在 2" ST7789 LCD 上显示
- 触摸触发 5MP 拍照 → 保存 SD 卡 → WiFi 上传云端
- MQTT 接收云端命令控制 LED（GPIO18/19/20）
- LVGL 9.x 触摸 UI（预览区 + 拍照按钮 + 状态提示）

## 硬件

| 外设 | 芯片 | 接口 |
|------|------|------|
| 显示屏 | ST7789T3 240×320 | SPI |
| 触摸 | CST816D | I2C |
| 摄像头 | OV5640 (5MP) | DVP |
| SD卡 | Micro SD | SPI |
| IMU | QMI8658 | I2C |
| MCU | ESP32-S3R8 | 16MB Flash + 8MB PSRAM |

## 构建

```bash
# ESP-IDF v6.0.1
idf.py set-target esp32s3
idf.py menuconfig   # 配置 WiFi SSID/密码、MQTT Broker
idf.py build
idf.py flash monitor
```

## 本地测试服务器

```bash
pip install flask paho-mqtt
python server/server.py
# 访问 http://<IP>:8080 控制 LED、查看照片
```

## 引脚配置

详见 [main/pin_config.h](main/pin_config.h)
