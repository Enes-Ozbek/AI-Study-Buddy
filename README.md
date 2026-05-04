# AI Study Buddy 🎓

An ESP32-S3 based smart study companion that helps you stay focused using the **Pomodoro Technique**, **phone distraction detection**, and **environmental monitoring**.

## Features

| Feature | Description |
|---------|-------------|
| 🍅 **Pomodoro Timer** | 25-min work / 5-min break cycles (4 cycles → 15-min long break) |
| 📱 **Phone Detection** | HX711 load cell detects when you remove your phone during a work session |
| 🌡️ **Environment Monitor** | BME280 measures temperature & humidity, advises on ideal study conditions |
| 🔊 **Audio Alerts** | Chimes for Pomodoro transitions, urgent beeps for phone removal |
| 🖥️ **OLED Display** | 3 auto-rotating screens: Status, Pomodoro Timer, Environment |
| 🔘 **Physical Buttons** | Button 1: cycle screens / Button 2: start/pause/stop Pomodoro |

## Hardware

| Component | Model | Interface |
|-----------|-------|-----------|
| Microcontroller | ESP32-S3 SuperMini | — |
| Display | 1.3" OLED (SSD1306) | I2C (GP1/GP3) |
| Env. Sensor | BME280 | I2C (GP1/GP3, shared) |
| Weight Sensor | HX711 + Load Cell | Digital (GP8/GP9) |
| Microphone | INMP441 | I2S Bus 0 (GP4/GP5/GP6) |
| Amplifier | MAX98357A | I2S Bus 1 (GP10/GP11/GP12) |
| Buttons | 2× Tactile Switch | GPIO (GP2, GP13) |

### Pin Mapping

```
I2C (Shared):  SDA=GP1,  SCL=GP3
I2S Mic:       SD=GP4,   SCK=GP5,   WS=GP6
I2S Amp:       LRCLK=GP10, BCLK=GP11, DIN=GP12
HX711:         DT=GP8,   SCK=GP9
Buttons:       BTN1=GP2,  BTN2=GP13
Power:         5V→MAX98357A, 3.3V→all others
```

## Software Architecture

```
study_buddy.ino          ← Main sketch (setup + loop)
study_buddy_pins.h       ← Pin definitions (single source of truth)
weight_sensor.h/.cpp     ← Phone detection (HX711)
environment_sensor.h/.cpp← Temperature/humidity (BME280)
pomodoro_timer.h/.cpp    ← Pomodoro state machine
button_handler.h/.cpp    ← Debounced short/long press
display_manager.h/.cpp   ← 3-screen OLED UI
tone_player.h/.cpp       ← Alert tones via I2S
```

## Dependencies

Install these via **Arduino Library Manager** (Sketch → Include Library → Manage Libraries):

- `Adafruit SSD1306`
- `Adafruit GFX Library`
- `Adafruit BME280 Library`
- `Adafruit Unified Sensor`
- `HX711 Arduino Library` (by bogde)

## Setup

1. Open `study_buddy.ino` in Arduino IDE
2. Select board: **Tools → Board → ESP32 → ESP32S3 Dev Module**
3. Install the dependencies listed above
4. Connect the ESP32-S3 SuperMini via USB-C
5. Upload!

### HX711 Calibration

After the first upload, the weight sensor needs calibration:

1. Open Serial Monitor (115200 baud)
2. With the load cell **empty**, the reading should be ~0g
3. Place a **known weight** (e.g., 200g) on the cell
4. Adjust `set_scale(420.0)` in `weight_sensor.cpp` until the reading matches
5. Re-upload

## Usage

| Action | How |
|--------|-----|
| Start Pomodoro | Short press **Button 2** |
| Pause Pomodoro | Short press **Button 2** (while running) |
| Resume Pomodoro | Short press **Button 2** (while paused) |
| Stop Pomodoro | Long press **Button 2** (hold 2 seconds) |
| Cycle OLED screen | Short press **Button 1** |

## Future Work

- [ ] Wi-Fi integration with Xiaozhi LLM for voice assistant
- [ ] Voice commands ("Start Pomodoro", "How's the temperature?")
- [ ] OTA firmware updates
- [ ] Study session statistics / history

## License

This project is built upon the [Xiaozhi-for-XiaoESP32S3](https://github.com/TechTalkies/Xiaozhi-for-XiaoESP32S3) platform.
