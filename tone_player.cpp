/*******************************************************************************
 * tone_player.cpp
 *
 * Simple PCM tone generator for I2S amplifier output.
 ******************************************************************************/

#include "tone_player.h"
#include <math.h>

// Size of the PCM buffer for I2S writes (in samples)
#define TONE_BUF_SAMPLES  256

TonePlayer::TonePlayer()
    : _port(I2S_NUM_1)
    , _sample_rate(16000)
    , _initialized(false)
    , _playing(false)
{
}

void TonePlayer::begin(i2s_port_t port, uint32_t sample_rate) {
    _port = port;
    _sample_rate = sample_rate;
    _initialized = true;
    Serial.println("[TONE] Player initialized.");
}

bool TonePlayer::isPlaying() const { return _playing; }

// ── Core Tone Generation ─────────────────────────────────────────────────────

void TonePlayer::_writeSine(uint16_t freq_hz, uint16_t duration_ms, float volume) {
    if (!_initialized) return;

    uint32_t total_samples = (_sample_rate * duration_ms) / 1000;
    int16_t buf[TONE_BUF_SAMPLES];

    // Clamp volume to 0.0–1.0
    if (volume > 1.0f) volume = 1.0f;
    if (volume < 0.0f) volume = 0.0f;

    float amplitude = 32767.0f * volume;
    float phase_increment = 2.0f * M_PI * freq_hz / _sample_rate;

    uint32_t samples_written = 0;
    float phase = 0.0f;

    while (samples_written < total_samples) {
        uint32_t chunk = min((uint32_t)TONE_BUF_SAMPLES, total_samples - samples_written);

        for (uint32_t i = 0; i < chunk; i++) {
            buf[i] = (int16_t)(amplitude * sinf(phase));
            phase += phase_increment;
            if (phase >= 2.0f * M_PI) phase -= 2.0f * M_PI;
        }

        size_t bytes_written = 0;
        i2s_write(_port, buf, chunk * sizeof(int16_t), &bytes_written, portMAX_DELAY);
        samples_written += chunk;
    }
}

void TonePlayer::_writeSilence(uint16_t duration_ms) {
    if (!_initialized) return;

    uint32_t total_samples = (_sample_rate * duration_ms) / 1000;
    int16_t buf[TONE_BUF_SAMPLES];
    memset(buf, 0, sizeof(buf));

    uint32_t samples_written = 0;
    while (samples_written < total_samples) {
        uint32_t chunk = min((uint32_t)TONE_BUF_SAMPLES, total_samples - samples_written);
        size_t bytes_written = 0;
        i2s_write(_port, buf, chunk * sizeof(int16_t), &bytes_written, portMAX_DELAY);
        samples_written += chunk;
    }
}

void TonePlayer::playTone(uint16_t freq_hz, uint16_t duration_ms, float volume) {
    _playing = true;
    _writeSine(freq_hz, duration_ms, volume);
    _writeSilence(10);  // Brief silence to prevent click
    _playing = false;
}

// ── Pre-composed Alert Patterns ──────────────────────────────────────────────

void TonePlayer::playPomodoroStart() {
    _playing = true;
    // Ascending C5 → E5 → G5 chime
    _writeSine(523, 150, 0.25f);   // C5
    _writeSilence(30);
    _writeSine(659, 150, 0.25f);   // E5
    _writeSilence(30);
    _writeSine(784, 300, 0.3f);    // G5 (held longer)
    _writeSilence(50);
    _playing = false;
}

void TonePlayer::playPomodoroEnd() {
    _playing = true;
    // Descending G5 → E5 → C5 → C6 (celebratory)
    _writeSine(784, 150, 0.25f);   // G5
    _writeSilence(30);
    _writeSine(659, 150, 0.25f);   // E5
    _writeSilence(30);
    _writeSine(523, 150, 0.25f);   // C5
    _writeSilence(50);
    _writeSine(1047, 400, 0.3f);   // C6 (octave up, held)
    _writeSilence(50);
    _playing = false;
}

void TonePlayer::playBreakStart() {
    _playing = true;
    // Gentle two-tone: G4 → C5
    _writeSine(392, 200, 0.2f);    // G4
    _writeSilence(50);
    _writeSine(523, 300, 0.2f);    // C5
    _writeSilence(50);
    _playing = false;
}

void TonePlayer::playPhoneAlert() {
    _playing = true;
    // Urgent: 3 short beeps at 1 kHz
    for (int i = 0; i < 3; i++) {
        _writeSine(1000, 100, 0.4f);   // 1 kHz, 100ms
        _writeSilence(100);             // 100ms gap
    }
    _playing = false;
}

void TonePlayer::playButtonClick() {
    _playing = true;
    // Very brief click
    _writeSine(800, 30, 0.15f);
    _writeSilence(10);
    _playing = false;
}
