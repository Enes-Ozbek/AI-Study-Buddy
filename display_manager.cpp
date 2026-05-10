/*******************************************************************************
 * display_manager.cpp
 *
 * Multi-screen OLED display manager.
 ******************************************************************************/

#include "display_manager.h"

DisplayManager::DisplayManager()
    : _display(nullptr)
    , _pomo(nullptr)
    , _weight(nullptr)
    , _env(nullptr)
    , _current_screen(SCREEN_MAIN)
    , _alert_active(false)
    , _alert_blink(false)
    , _alert_blink_time(0)
    , _auto_rotate(true)
    , _auto_rotate_interval(10000)
    , _last_rotate_time(0)
{
    _alert_message[0] = '\0';
}

void DisplayManager::begin(Adafruit_SSD1306* display) {
    _display = display;
    _last_rotate_time = millis();
}

void DisplayManager::setPomodoro(PomodoroTimer* pomo)       { _pomo = pomo; }
void DisplayManager::setWeight(WeightSensor* weight)        { _weight = weight; }
void DisplayManager::setEnvironment(EnvironmentSensor* env) { _env = env; }

void DisplayManager::setScreen(ScreenID screen) {
    _current_screen = screen;
    _last_rotate_time = millis();  // Reset auto-rotate timer
}

void DisplayManager::nextScreen() {
    int next = ((int)_current_screen + 1) % SCREEN_COUNT;
    setScreen((ScreenID)next);
}

void DisplayManager::showAlert(const char* message) {
    _alert_active = true;
    strncpy(_alert_message, message, ALERT_MSG_MAX);
    _alert_message[ALERT_MSG_MAX] = '\0';
    _alert_blink_time = millis();
    _alert_blink = true;
}

void DisplayManager::hideAlert() {
    _alert_active = false;
}

ScreenID DisplayManager::getCurrentScreen() const { return _current_screen; }

void DisplayManager::setAutoRotate(bool enabled, unsigned long interval_ms) {
    _auto_rotate = enabled;
    _auto_rotate_interval = interval_ms;
    _last_rotate_time = millis();
}

// ── Main Draw Call ───────────────────────────────────────────────────────────

void DisplayManager::draw() {
    if (!_display) return;

    // Auto-rotate screens (only when no Pomodoro is active and no alert)
    if (_auto_rotate && !_alert_active) {
        bool pomo_active = _pomo && _pomo->isActive();

        if (!pomo_active && (millis() - _last_rotate_time >= _auto_rotate_interval)) {
            nextScreen();
        }

        // Lock to Pomodoro screen during active session
        if (pomo_active && _current_screen != SCREEN_POMODORO) {
            setScreen(SCREEN_POMODORO);
        }
    }

    _display->clearDisplay();

    // Draw the current screen content
    switch (_current_screen) {
        case SCREEN_MAIN:        _drawMain();        break;
        case SCREEN_POMODORO:    _drawPomodoro();    break;
        case SCREEN_ENVIRONMENT: _drawEnvironment(); break;
        default:                 _drawMain();        break;
    }

    // Draw alert overlay on top if active
    if (_alert_active) {
        _drawAlertOverlay();
    }

    _display->display();
}

// ── Screen 0: Main / Status ─────────────────────────────────────────────────

void DisplayManager::_drawMain() {
    // Title
    _display->setTextSize(2);
    _display->setTextColor(SSD1306_WHITE);
    _display->setCursor(15, 2);
    _display->print("Study");

    _display->setTextSize(1);
    _display->setCursor(82, 8);
    _display->print("Buddy");

    // Divider line
    _display->drawFastHLine(0, 20, 128, SSD1306_WHITE);

    // Pomodoro status
    _display->setTextSize(1);
    _display->setCursor(0, 25);
    _display->print("Pomo: ");
    if (_pomo) {
        _display->print(_pomo->getStateName());
        if (_pomo->isActive()) {
            char buf[8];
            _pomo->getFormattedTime(buf, sizeof(buf));
            _display->print(" ");
            _display->print(buf);
        }
    } else {
        _display->print("N/A");
    }

    // Environment summary
    _display->setCursor(0, 37);
    if (_env && _env->isSensorReady()) {
        _display->print("Temp: ");
        _display->print(_env->getTemperature(), 1);
        _display->print("C ");
        _display->print(_env->isTemperatureIdeal() ? "[OK]" : "[!]");
    } else {
        _display->print("Temp: N/A");
    }

    // Phone status at bottom
    _drawPhoneStatus(52);
}

// ── Screen 1: Pomodoro Timer ─────────────────────────────────────────────────

void DisplayManager::_drawPomodoro() {
    // Header
    _display->setTextSize(1);
    _display->setTextColor(SSD1306_WHITE);
    _display->setCursor(0, 0);
    _display->print("POMODORO");

    // State badge (right-aligned)
    if (_pomo) {
        const char* state = _pomo->getStateName();
        int16_t x = 128 - (int16_t)(strlen(state) * 6);
        if (x < 0) x = 0;
        _display->setCursor(x, 0);
        _display->print(state);
    }

    _display->drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (_pomo) {
        // Large countdown timer
        char buf[8];
        _pomo->getFormattedTime(buf, sizeof(buf));

        _display->setTextSize(3);
        // Center the "MM:SS" text (5 chars × 18px = 90px → offset = 19)
        _display->setCursor(19, 16);
        _display->print(buf);

        // Cycle indicator
        _display->setTextSize(1);
        _display->setCursor(30, 44);
        _display->print("Cycle ");
        _display->print(_pomo->getCompletedCycles() + 1);
        _display->print("/");
        _display->print(_pomo->getTotalCycles());
    } else {
        _display->setTextSize(1);
        _display->setCursor(20, 28);
        _display->print("Not available");
    }

    // Phone status at bottom
    _drawPhoneStatus(55);
}

// ── Screen 2: Environment ────────────────────────────────────────────────────

void DisplayManager::_drawEnvironment() {
    // Header
    _display->setTextSize(1);
    _display->setTextColor(SSD1306_WHITE);
    _display->setCursor(0, 0);
    _display->print("ENVIRONMENT");

    _display->drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (_env && _env->isSensorReady()) {
        // Temperature
        _display->setTextSize(1);
        _display->setCursor(0, 15);
        _display->print("Temp:  ");
        _display->print(_env->getTemperature(), 1);
        _display->print(" C  ");
        _display->print(_env->isTemperatureIdeal() ? "[OK]" : "[!]");

        // Humidity
        _display->setCursor(0, 28);
        _display->print("Humid: ");
        _display->print(_env->getHumidity(), 1);
        _display->print(" %  ");
        _display->print(_env->isHumidityIdeal() ? "[OK]" : "[!]");

        // Pressure
        _display->setCursor(0, 41);
        _display->print("Press: ");
        _display->print(_env->getPressure(), 0);
        _display->print(" hPa");

        // Overall status
        _display->setCursor(0, 54);
        _display->print("Status: ");
        _display->print(_env->getConditionText());
    } else {
        _display->setTextSize(1);
        _display->setCursor(10, 28);
        _display->print("Sensor not found");
    }
}

// ── Phone Status Bar ─────────────────────────────────────────────────────────

void DisplayManager::_drawPhoneStatus(int y) {
    _display->setTextSize(1);
    _display->setTextColor(SSD1306_WHITE);
    _display->setCursor(0, y);
    _display->print("Phone: ");

    if (_weight && _weight->isSensorReady()) {
        if (_weight->isPhonePresent()) {
            _display->print("[ON PAD]  ");
            _display->print(_weight->getCurrentWeight(), 0);
            _display->print("g");
        } else {
            _display->print("[OFF]");
        }
    } else {
        _display->print("N/A");
    }
}

// ── Alert Overlay ────────────────────────────────────────────────────────────

void DisplayManager::_drawAlertOverlay() {
    // Blink every 300ms for attention
    if (millis() - _alert_blink_time >= 300) {
        _alert_blink = !_alert_blink;
        _alert_blink_time = millis();
    }

    if (_alert_blink) {
        // Draw a filled rectangle with inverted text in the center
        int box_y = 18;
        int box_h = 28;
        _display->fillRect(0, box_y, 128, box_h, SSD1306_WHITE);

        _display->setTextSize(1);
        _display->setTextColor(SSD1306_BLACK);

        // Center the alert message
        int msg_len = strlen(_alert_message);
        int text_x = (128 - (msg_len * 6)) / 2;
        if (text_x < 0) text_x = 0;

        _display->setCursor(text_x, box_y + 4);
        _display->print(_alert_message);

        // Second line
        _display->setCursor(14, box_y + 16);
        _display->print("Put phone back!");
    }
}
