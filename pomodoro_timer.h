/*******************************************************************************
 * pomodoro_timer.h
 *
 * Pomodoro Technique state machine.
 * Manages 25-min work / 5-min break cycles with phone distraction detection.
 * Supports start, pause, resume, and stop via button or voice command.
 ******************************************************************************/

#ifndef POMODORO_TIMER_H
#define POMODORO_TIMER_H

#include <Arduino.h>
#include <functional>

// Pomodoro states
enum PomodoroState {
    POMO_IDLE,          // Not running — waiting for user to start
    POMO_WORK,          // 25-minute work session in progress
    POMO_BREAK_SHORT,   // 5-minute short break
    POMO_BREAK_LONG,    // 15-minute long break (after 4 work cycles)
    POMO_PAUSED         // Timer paused mid-session
};

// Callback types
typedef std::function<void(PomodoroState oldState, PomodoroState newState)> StateChangeCallback;
typedef std::function<void()> AlertCallback;

class PomodoroTimer {
public:
    PomodoroTimer();

    void init();

    // ── Control Methods ──────────────────────────────────────────────────────
    void start();        // IDLE → WORK
    void pause();        // WORK/BREAK → PAUSED
    void resume();       // PAUSED → previous state
    void stop();         // Any → IDLE (resets everything)
    void toggle();       // Smart toggle: IDLE→start, WORK→pause, PAUSED→resume

    // ── Timer Tick (call every 1 second) ─────────────────────────────────────
    // Returns true if a state transition occurred during this tick.
    bool tick();

    // ── Getters ──────────────────────────────────────────────────────────────
    PomodoroState getState() const;
    int  getRemainingSeconds() const;
    int  getCompletedCycles() const;
    int  getTotalCycles() const;
    bool isActive() const;             // True if WORK or BREAK (not IDLE/PAUSED)

    // Formatted time string "MM:SS" — writes into provided buffer
    void getFormattedTime(char* buf, size_t buf_size) const;

    // State name as string
    const char* getStateName() const;

    // ── Callbacks ────────────────────────────────────────────────────────────
    void onStateChange(StateChangeCallback cb);

    // ── Configuration ────────────────────────────────────────────────────────
    void setWorkDuration(int minutes);
    void setShortBreakDuration(int minutes);
    void setLongBreakDuration(int minutes);
    void setCyclesBeforeLongBreak(int cycles);

private:
    void _changeState(PomodoroState newState);
    void _startTimer(int seconds);

    PomodoroState _state;
    PomodoroState _state_before_pause;  // Remember state for resume
    int  _remaining_seconds;
    int  _completed_cycles;

    // Durations (in seconds)
    int  _work_duration;
    int  _short_break_duration;
    int  _long_break_duration;
    int  _cycles_before_long_break;

    // Callback
    StateChangeCallback _on_state_change;
};

#endif // POMODORO_TIMER_H
