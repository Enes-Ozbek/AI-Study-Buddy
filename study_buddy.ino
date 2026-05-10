/*******************************************************************************
 * study_buddy.ino
 *
 * AI Study Buddy — Main Firmware
 * Target: ESP32-S3 SuperMini  |  Framework: Arduino + ESP-IDF drivers
 *
 * Modules integrated:
 *   - WeightSensor       → Phone detection via HX711 load cell
 *   - EnvironmentSensor  → BME280 temperature / humidity monitoring
 *   - PomodoroTimer      → 25/5 Pomodoro state machine
 *   - ButtonHandler      → Debounced short/long press for 2 buttons
 *   - DisplayManager     → 3-screen OLED UI with auto-rotation
 *   - TonePlayer         → Alert tones via I2S amplifier
 *
 * Libraries required (install via Arduino Library Manager):
 *   - Adafruit SSD1306        (SSD1306 OLED driver)
 *   - Adafruit GFX Library    (graphics primitives)
 *   - Adafruit BME280 Library (environmental sensor)
 *   - Adafruit Unified Sensor (dependency for BME280)
 *   - HX711 Arduino Library   (by bogde)
 ******************************************************************************/

#include "study_buddy_pins.h"

// ── Library Includes ─────────────────────────────────────────────────────────
#include <Wire.h>
#include <driver/i2s.h>

// ── I2S Configuration (depends on ESP-IDF types from driver/i2s.h) ───────────
// Microphone (I2S Bus 0)
#define I2S_MIC_PORT             I2S_NUM_0
#define I2S_MIC_SAMPLE_RATE      16000
#define I2S_MIC_SAMPLE_BITS      I2S_BITS_PER_SAMPLE_16BIT
#define I2S_MIC_CHANNEL_FMT      I2S_CHANNEL_FMT_ONLY_LEFT
#define I2S_MIC_DMA_BUF_COUNT    4
#define I2S_MIC_DMA_BUF_LEN      1024

// Amplifier (I2S Bus 1)
#define I2S_AMP_PORT             I2S_NUM_1
#define I2S_AMP_SAMPLE_RATE      16000
#define I2S_AMP_SAMPLE_BITS      I2S_BITS_PER_SAMPLE_16BIT
#define I2S_AMP_CHANNEL_FMT      I2S_CHANNEL_FMT_ONLY_LEFT
#define I2S_AMP_DMA_BUF_COUNT    8
#define I2S_AMP_DMA_BUF_LEN      1024

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ── Module Includes ──────────────────────────────────────────────────────────
#include "weight_sensor.h"
#include "environment_sensor.h"
#include "pomodoro_timer.h"
#include "button_handler.h"
#include "display_manager.h"
#include "tone_player.h"

// ── Global Objects ───────────────────────────────────────────────────────────
Adafruit_SSD1306  oled(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN);
WeightSensor      weightSensor;
EnvironmentSensor envSensor;
PomodoroTimer     pomodoro;
ButtonHandler     btnVoice;
ButtonHandler     btnPomodoro;
DisplayManager    displayMgr;
TonePlayer        tonePlayer;

// ── Timing variables ─────────────────────────────────────────────────────────
unsigned long lastWeightRead   = 0;   // Weight sensor polling     (~10 Hz)
unsigned long lastPomodoroTick = 0;   // Pomodoro 1-second tick
unsigned long lastEnvRead      = 0;   // BME280 read               (~30s)
unsigned long lastDisplayDraw  = 0;   // OLED refresh              (~5 Hz)

static const unsigned long WEIGHT_INTERVAL_MS   = 100;     // 10 Hz
static const unsigned long POMO_TICK_MS          = 1000;    // 1 Hz
static const unsigned long ENV_INTERVAL_MS       = 30000;   // Every 30 seconds
static const unsigned long DISPLAY_INTERVAL_MS   = 200;     // 5 Hz

// Phone alert cooldown (don't spam alerts)
unsigned long lastPhoneAlert = 0;
static const unsigned long PHONE_ALERT_COOLDOWN_MS = 5000;  // 5 seconds

// ── Forward Declarations ─────────────────────────────────────────────────────
bool init_i2c();
bool init_oled();
bool init_i2s_mic();
bool init_i2s_amp();
void onPomodoroStateChange(PomodoroState oldState, PomodoroState newState);
void onVoiceShortPress();
void onVoiceLongPress();
void onPomodoroShortPress();
void onPomodoroLongPress();

// =============================================================================
//  setup() — One-time hardware initialization
// =============================================================================
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println();
    Serial.println("========================================");
    Serial.println("   AI Study Buddy — Initializing...");
    Serial.println("========================================");

    // ── I2C Bus ──────────────────────────────────────────────────────────────
    if (!init_i2c()) {
        Serial.println("[FATAL] I2C bus failed!");
        while (1) delay(1000);
    }

    // ── OLED Display ─────────────────────────────────────────────────────────
    if (init_oled()) {
        // Show splash while other peripherals initialize
        oled.clearDisplay();
        oled.setTextSize(2);
        oled.setTextColor(SSD1306_WHITE);
        oled.setCursor(10, 8);
        oled.println("Study");
        oled.println("  Buddy");
        oled.setTextSize(1);
        oled.setCursor(28, 50);
        oled.print("Initializing...");
        oled.display();
    }

    // ── BME280 Environmental Sensor ──────────────────────────────────────────
    envSensor.begin(BME280_I2C_ADDR, &Wire);

    // ── I2S Microphone ───────────────────────────────────────────────────────
    // Mic not initialized until voice assistant is implemented (TODO).
    // Call init_i2s_mic() here when integrating Xiaozhi / push-to-talk.

    // ── I2S Amplifier ────────────────────────────────────────────────────────
    init_i2s_amp();

    // ── Tone Player (uses I2S amp port) ──────────────────────────────────────
    tonePlayer.begin(I2S_AMP_PORT, I2S_AMP_SAMPLE_RATE);

    // ── HX711 Weight Sensor ──────────────────────────────────────────────────
    weightSensor.begin(HX711_DT_PIN, HX711_SCK_PIN);

    // ── Pomodoro Timer ───────────────────────────────────────────────────────
    pomodoro.init();
    pomodoro.onStateChange(onPomodoroStateChange);

    // ── Buttons ──────────────────────────────────────────────────────────────
    btnVoice.begin(BTN_VOICE_PIN);
    btnVoice.onShortPress(onVoiceShortPress);
    btnVoice.onLongPress(onVoiceLongPress);

    btnPomodoro.begin(BTN_POMODORO_PIN);
    btnPomodoro.onShortPress(onPomodoroShortPress);
    btnPomodoro.onLongPress(onPomodoroLongPress);

    // ── Display Manager ──────────────────────────────────────────────────────
    displayMgr.begin(&oled);
    displayMgr.setPomodoro(&pomodoro);
    displayMgr.setWeight(&weightSensor);
    displayMgr.setEnvironment(&envSensor);
    displayMgr.setAutoRotate(true, 10000);  // Rotate every 10 seconds

    // ── Ready ────────────────────────────────────────────────────────────────
    Serial.println();
    Serial.println("========================================");
    Serial.println("   All peripherals initialized.");
    Serial.println("   Study Buddy is ready!");
    Serial.println("========================================");
    Serial.println();

    // Play startup chime
    tonePlayer.playPomodoroStart();

    // Initialize timing
    unsigned long now = millis();
    lastWeightRead   = now;
    lastPomodoroTick = now;
    lastEnvRead      = now;
    lastDisplayDraw  = now;
}

// =============================================================================
//  loop() — Main application loop (cooperative multitasking)
// =============================================================================
void loop() {
    unsigned long now = millis();

    // ── Buttons (poll at full loop speed for responsiveness) ──────────────────
    btnVoice.update();
    btnPomodoro.update();

    // ── Weight Sensor (~10 Hz) ───────────────────────────────────────────────
    if (now - lastWeightRead >= WEIGHT_INTERVAL_MS) {
        lastWeightRead = now;

        PhoneState state = weightSensor.update();

        if (state == PHONE_JUST_PLACED) {
            Serial.println("[EVENT] Phone placed on pad.");
            displayMgr.hideAlert();
        }
        else if (state == PHONE_JUST_REMOVED) {
            Serial.println("[EVENT] Phone removed from pad!");

            // Only alert during active Pomodoro WORK session
            if (pomodoro.getState() == POMO_WORK) {
                if (now - lastPhoneAlert >= PHONE_ALERT_COOLDOWN_MS) {
                    lastPhoneAlert = now;
                    displayMgr.showAlert("!! PHONE REMOVED !!");
                    tonePlayer.playPhoneAlert();
                    Serial.println("[ALERT] Phone removed during work session!");
                }
            }
        }
    }

    // ── Pomodoro Timer (1 Hz tick) ───────────────────────────────────────────
    if (now - lastPomodoroTick >= POMO_TICK_MS) {
        lastPomodoroTick = now;
        pomodoro.tick();
    }

    // ── Environment Sensor (~30s) ────────────────────────────────────────────
    if (now - lastEnvRead >= ENV_INTERVAL_MS) {
        lastEnvRead = now;
        envSensor.read();

        // Log to serial
        Serial.printf("[ENV] T=%.1f°C H=%.1f%% P=%.0fhPa → %s\n",
            envSensor.getTemperature(),
            envSensor.getHumidity(),
            envSensor.getPressure(),
            envSensor.getConditionText());
    }

    // ── Display Update (~5 Hz) ───────────────────────────────────────────────
    if (now - lastDisplayDraw >= DISPLAY_INTERVAL_MS) {
        lastDisplayDraw = now;
        displayMgr.draw();
    }

    // Small yield to avoid watchdog issues
    delay(1);
}

// =============================================================================
//  Callback Implementations
// =============================================================================

// ── Pomodoro State Change ────────────────────────────────────────────────────
void onPomodoroStateChange(PomodoroState oldState, PomodoroState newState) {
    Serial.print("[POMO] State: ");
    Serial.print(pomodoro.getStateName());
    Serial.println();

    switch (newState) {
        case POMO_WORK:
            if (oldState == POMO_IDLE) {
                tonePlayer.playPomodoroStart();
            } else if (oldState == POMO_BREAK_SHORT) {
                // Returning from break
                tonePlayer.playPomodoroStart();
            }
            // Lock display to Pomodoro screen
            displayMgr.setScreen(SCREEN_POMODORO);
            break;

        case POMO_BREAK_SHORT:
        case POMO_BREAK_LONG:
            tonePlayer.playBreakStart();
            displayMgr.hideAlert();  // Clear any phone alert during break
            break;

        case POMO_IDLE:
            if (oldState == POMO_BREAK_LONG) {
                // Full set complete!
                tonePlayer.playPomodoroEnd();
            }
            displayMgr.hideAlert();
            displayMgr.setScreen(SCREEN_MAIN);
            break;

        case POMO_PAUSED:
            // No tone for pause — just visual
            break;
    }
}

// ── Voice Button (BTN1 / GP2) ────────────────────────────────────────────────
void onVoiceShortPress() {
    Serial.println("[BTN] Voice: short press → push-to-talk");
    tonePlayer.playButtonClick();

    // TODO: Integrate with Xiaozhi voice assistant
    // For now, cycle the display screen as a secondary function
    displayMgr.nextScreen();
}

void onVoiceLongPress() {
    Serial.println("[BTN] Voice: long press → wake assistant");
    tonePlayer.playButtonClick();

    // TODO: Trigger wake word / voice assistant activation
}

// ── Pomodoro Button (BTN2 / GP13) ────────────────────────────────────────────
void onPomodoroShortPress() {
    Serial.print("[BTN] Pomodoro: short press → ");

    tonePlayer.playButtonClick();
    pomodoro.toggle();  // IDLE→start, WORK→pause, PAUSED→resume

    Serial.println(pomodoro.getStateName());
}

void onPomodoroLongPress() {
    Serial.println("[BTN] Pomodoro: long press → STOP");
    tonePlayer.playButtonClick();
    pomodoro.stop();
}

// =============================================================================
//  Peripheral Initialization Functions
// =============================================================================

bool init_i2c() {
    Serial.printf("[I2C]  SDA=GP%d, SCL=GP%d @ %d kHz\n",
                  I2C_SDA_PIN, I2C_SCL_PIN, I2C_FREQ_HZ / 1000);

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_FREQ_HZ);

    // Quick I2C scan
    uint8_t found = 0;
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            Serial.printf("       Found device at 0x%02X\n", addr);
            found++;
        }
    }
    Serial.printf("       %d device(s) on I2C bus.\n", found);
    return (found > 0);
}

bool init_oled() {
    Serial.printf("[OLED] SSD1306 at 0x%02X\n", SSD1306_I2C_ADDR);
    if (!oled.begin(SSD1306_SWITCHCAPVCC, SSD1306_I2C_ADDR)) {
        Serial.println("[OLED] FAILED!");
        return false;
    }
    oled.clearDisplay();
    oled.display();
    Serial.println("[OLED] OK — 128x64 ready.");
    return true;
}

bool init_i2s_mic() {
    Serial.println("[MIC]  I2S Bus 0 (INMP441)...");

    const i2s_config_t config = {
        .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate          = I2S_MIC_SAMPLE_RATE,
        .bits_per_sample      = I2S_MIC_SAMPLE_BITS,
        .channel_format       = I2S_MIC_CHANNEL_FMT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count        = I2S_MIC_DMA_BUF_COUNT,
        .dma_buf_len          = I2S_MIC_DMA_BUF_LEN,
        .use_apll             = false,
        .tx_desc_auto_clear   = false,
        .fixed_mclk           = 0
    };

    const i2s_pin_config_t pins = {
        .bck_io_num   = I2S_MIC_SCK_PIN,
        .ws_io_num    = I2S_MIC_WS_PIN,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num  = I2S_MIC_SD_PIN
    };

    esp_err_t err = i2s_driver_install(I2S_MIC_PORT, &config, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("[MIC]  Driver install failed: %s\n", esp_err_to_name(err));
        return false;
    }
    err = i2s_set_pin(I2S_MIC_PORT, &pins);
    if (err != ESP_OK) {
        Serial.printf("[MIC]  Pin config failed: %s\n", esp_err_to_name(err));
        return false;
    }
    i2s_zero_dma_buffer(I2S_MIC_PORT);
    Serial.printf("[MIC]  OK — %dHz 16bit SD=GP%d SCK=GP%d WS=GP%d\n",
                  I2S_MIC_SAMPLE_RATE, I2S_MIC_SD_PIN, I2S_MIC_SCK_PIN, I2S_MIC_WS_PIN);
    return true;
}

bool init_i2s_amp() {
    Serial.println("[AMP]  I2S Bus 1 (MAX98357A)...");

    const i2s_config_t config = {
        .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate          = I2S_AMP_SAMPLE_RATE,
        .bits_per_sample      = I2S_AMP_SAMPLE_BITS,
        .channel_format       = I2S_AMP_CHANNEL_FMT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count        = I2S_AMP_DMA_BUF_COUNT,
        .dma_buf_len          = I2S_AMP_DMA_BUF_LEN,
        .use_apll             = false,
        .tx_desc_auto_clear   = true,
        .fixed_mclk           = 0
    };

    const i2s_pin_config_t pins = {
        .bck_io_num   = I2S_AMP_BCLK_PIN,
        .ws_io_num    = I2S_AMP_LRCLK_PIN,
        .data_out_num = I2S_AMP_DIN_PIN,
        .data_in_num  = I2S_PIN_NO_CHANGE
    };

    esp_err_t err = i2s_driver_install(I2S_AMP_PORT, &config, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("[AMP]  Driver install failed: %s\n", esp_err_to_name(err));
        return false;
    }
    err = i2s_set_pin(I2S_AMP_PORT, &pins);
    if (err != ESP_OK) {
        Serial.printf("[AMP]  Pin config failed: %s\n", esp_err_to_name(err));
        return false;
    }
    i2s_zero_dma_buffer(I2S_AMP_PORT);
    Serial.printf("[AMP]  OK — %dHz 16bit DIN=GP%d BCLK=GP%d LRCLK=GP%d\n",
                  I2S_AMP_SAMPLE_RATE, I2S_AMP_DIN_PIN, I2S_AMP_BCLK_PIN, I2S_AMP_LRCLK_PIN);
    return true;
}
