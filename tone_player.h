/*******************************************************************************
 * tone_player.h
 *
 * Simple tone generator for Study Buddy alerts.
 * Generates PCM sine-wave tones and plays them through the I2S amplifier.
 ******************************************************************************/

#ifndef TONE_PLAYER_H
#define TONE_PLAYER_H

#include <Arduino.h>
#include <driver/i2s.h>

class TonePlayer {
public:
    TonePlayer();

    // Initialize with the I2S port for the amplifier
    void begin(i2s_port_t port, uint32_t sample_rate = 16000);

    // Play a single tone: frequency (Hz) for duration (ms)
    void playTone(uint16_t freq_hz, uint16_t duration_ms, float volume = 0.3f);

    // Pre-composed alert patterns
    void playPomodoroStart();      // Pleasant ascending chime
    void playPomodoroEnd();        // Completion melody
    void playBreakStart();         // Relaxing two-tone
    void playPhoneAlert();         // Urgent 3-beep warning
    void playButtonClick();        // Quick feedback click

    // Non-blocking: check if tone is currently playing
    bool isPlaying() const;

private:
    i2s_port_t _port;
    uint32_t   _sample_rate;
    bool       _initialized;
    bool       _playing;

    // Generate and write a sine wave burst to I2S
    void _writeSine(uint16_t freq_hz, uint16_t duration_ms, float volume);

    // Write silence for a duration
    void _writeSilence(uint16_t duration_ms);
};

#endif // TONE_PLAYER_H
