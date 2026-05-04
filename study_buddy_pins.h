/*******************************************************************************
 * study_buddy_pins.h
 *
 * AI Study Buddy — Hardware Pin Definitions
 * Target: ESP32-S3 SuperMini
 * 
 * This file is the SINGLE SOURCE OF TRUTH for all pin assignments.
 * Every other module must #include this file rather than hardcoding pins.
 ******************************************************************************/

#ifndef STUDY_BUDDY_PINS_H
#define STUDY_BUDDY_PINS_H

#include <Arduino.h>

// =============================================================================
//  I2C Bus — Shared by BME280 + SSD1306 OLED
// =============================================================================
#define I2C_SDA_PIN          1    // GP1
#define I2C_SCL_PIN          3    // GP3
#define I2C_FREQ_HZ          400000  // 400 kHz Fast-Mode

// I2C device addresses
#define BME280_I2C_ADDR      0x76   // BME280 default (SDO→GND); alt 0x77
#define SSD1306_I2C_ADDR     0x3C   // SSD1306 1.3" OLED default

// =============================================================================
//  I2S Bus 0 — INMP441 MEMS Microphone (Recording)
// =============================================================================
#define I2S_MIC_SD_PIN       4    // GP4  — Serial Data
#define I2S_MIC_SCK_PIN      5    // GP5  — Serial Clock (BCLK)
#define I2S_MIC_WS_PIN       6    // GP6  — Word Select (LRCLK)

// =============================================================================
//  I2S Bus 1 — MAX98357A Amplifier (Playback)
// =============================================================================
#define I2S_AMP_LRCLK_PIN   10   // GP10 — Word Select (LRCLK)
#define I2S_AMP_BCLK_PIN    11   // GP11 — Bit Clock
#define I2S_AMP_DIN_PIN     12   // GP12 — Data In

// =============================================================================
//  HX711 — Load Cell ADC (Phone Weight Detection)
// =============================================================================
#define HX711_DT_PIN         8    // GP8  — Data
#define HX711_SCK_PIN        9    // GP9  — Clock

// =============================================================================
//  Push Buttons — Digital Inputs (Active LOW with internal pull-up)
// =============================================================================
#define BTN_VOICE_PIN        2    // GP2  — Button 1: Voice / Xiaozhi trigger
#define BTN_POMODORO_PIN     13   // GP13 — Button 2: Pomodoro Start/Pause

// =============================================================================
//  OLED Display Parameters
// =============================================================================
#define OLED_WIDTH           128
#define OLED_HEIGHT          64
#define OLED_RESET_PIN       -1   // No hardware reset pin (use software reset)

#endif // STUDY_BUDDY_PINS_H
