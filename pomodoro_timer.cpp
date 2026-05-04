/*******************************************************************************
 * pomodoro_timer.cpp
 *
 * Pomodoro Technique state machine implementation.
 ******************************************************************************/

#include "pomodoro_timer.h"

PomodoroTimer::PomodoroTimer()
    : _state(POMO_IDLE)
    , _state_before_pause(POMO_IDLE)
    , _remaining_seconds(0)
    , _completed_cycles(0)
    , _work_duration(25 * 60)           // 25 minutes
    , _short_break_duration(5 * 60)     // 5 minutes
    , _long_break_duration(15 * 60)     // 15 minutes
    , _cycles_before_long_break(4)
    , _on_state_change(nullptr)
{
}

void PomodoroTimer::init() {
    _state = POMO_IDLE;
    _remaining_seconds = 0;
    _completed_cycles = 0;
    Serial.println("[POMO] Timer initialized.");
}

// ── Control Methods ──────────────────────────────────────────────────────────

void PomodoroTimer::start() {
    if (_state != POMO_IDLE) return;

    _completed_cycles = 0;
    _startTimer(_work_duration);
    _changeState(POMO_WORK);

    Serial.println("[POMO] Work session started!");
}

void PomodoroTimer::pause() {
    if (_state != POMO_WORK && _state != POMO_BREAK_SHORT && _state != POMO_BREAK_LONG) return;

    _state_before_pause = _state;
    _changeState(POMO_PAUSED);

    Serial.print("[POMO] Paused at ");
    char buf[8];
    getFormattedTime(buf, sizeof(buf));
    Serial.println(buf);
}

void PomodoroTimer::resume() {
    if (_state != POMO_PAUSED) return;

    _changeState(_state_before_pause);

    Serial.println("[POMO] Resumed.");
}

void PomodoroTimer::stop() {
    if (_state == POMO_IDLE) return;

    Serial.print("[POMO] Stopped. Completed ");
    Serial.print(_completed_cycles);
    Serial.println(" cycles.");

    _remaining_seconds = 0;
    _completed_cycles = 0;
    _changeState(POMO_IDLE);
}

void PomodoroTimer::toggle() {
    switch (_state) {
        case POMO_IDLE:
            start();
            break;
        case POMO_WORK:
        case POMO_BREAK_SHORT:
        case POMO_BREAK_LONG:
            pause();
            break;
        case POMO_PAUSED:
            resume();
            break;
    }
}

// ── Timer Tick ───────────────────────────────────────────────────────────────

bool PomodoroTimer::tick() {
    // Only count down when actively running (not idle or paused)
    if (_state == POMO_IDLE || _state == POMO_PAUSED) return false;

    if (_remaining_seconds > 0) {
        _remaining_seconds--;
        return false;  // No state change
    }

    // Timer has reached zero — handle state transition
    switch (_state) {
        case POMO_WORK:
            _completed_cycles++;
            Serial.print("[POMO] Work cycle ");
            Serial.print(_completed_cycles);
            Serial.println(" complete!");

            if (_completed_cycles >= _cycles_before_long_break) {
                // Long break after completing all cycles
                _startTimer(_long_break_duration);
                _changeState(POMO_BREAK_LONG);
                Serial.println("[POMO] Long break started.");
            } else {
                // Short break
                _startTimer(_short_break_duration);
                _changeState(POMO_BREAK_SHORT);
                Serial.println("[POMO] Short break started.");
            }
            return true;

        case POMO_BREAK_SHORT:
            // Back to work
            _startTimer(_work_duration);
            _changeState(POMO_WORK);
            Serial.println("[POMO] Break over — back to work!");
            return true;

        case POMO_BREAK_LONG:
            // Full pomodoro set complete — reset
            Serial.println("[POMO] Full set complete! Great job!");
            _completed_cycles = 0;
            _remaining_seconds = 0;
            _changeState(POMO_IDLE);
            return true;

        default:
            return false;
    }
}

// ── Getters ──────────────────────────────────────────────────────────────────

PomodoroState PomodoroTimer::getState() const { return _state; }

int PomodoroTimer::getRemainingSeconds() const { return _remaining_seconds; }

int PomodoroTimer::getCompletedCycles() const { return _completed_cycles; }

int PomodoroTimer::getTotalCycles() const { return _cycles_before_long_break; }

bool PomodoroTimer::isActive() const {
    return (_state == POMO_WORK || _state == POMO_BREAK_SHORT || _state == POMO_BREAK_LONG);
}

void PomodoroTimer::getFormattedTime(char* buf, size_t buf_size) const {
    int mins = _remaining_seconds / 60;
    int secs = _remaining_seconds % 60;
    snprintf(buf, buf_size, "%02d:%02d", mins, secs);
}

const char* PomodoroTimer::getStateName() const {
    switch (_state) {
        case POMO_IDLE:        return "IDLE";
        case POMO_WORK:        return "WORK";
        case POMO_BREAK_SHORT: return "BREAK";
        case POMO_BREAK_LONG:  return "LONG BREAK";
        case POMO_PAUSED:      return "PAUSED";
        default:               return "???";
    }
}

// ── Callbacks ────────────────────────────────────────────────────────────────

void PomodoroTimer::onStateChange(StateChangeCallback cb) {
    _on_state_change = cb;
}

// ── Configuration ────────────────────────────────────────────────────────────

void PomodoroTimer::setWorkDuration(int minutes)        { _work_duration = minutes * 60; }
void PomodoroTimer::setShortBreakDuration(int minutes)   { _short_break_duration = minutes * 60; }
void PomodoroTimer::setLongBreakDuration(int minutes)    { _long_break_duration = minutes * 60; }
void PomodoroTimer::setCyclesBeforeLongBreak(int cycles) { _cycles_before_long_break = cycles; }

// ── Private ──────────────────────────────────────────────────────────────────

void PomodoroTimer::_changeState(PomodoroState newState) {
    PomodoroState oldState = _state;
    _state = newState;

    if (_on_state_change && oldState != newState) {
        _on_state_change(oldState, newState);
    }
}

void PomodoroTimer::_startTimer(int seconds) {
    _remaining_seconds = seconds;
}
