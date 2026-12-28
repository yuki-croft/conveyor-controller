#pragma once
#include <stdint.h>

enum State { READY, RUNNING, WARNING, EMERGENCY };
constexpr int objectLimitCm = 6;
constexpr int movementCm = 2;
constexpr uint32_t warnMs = 4000;
constexpr uint32_t stopMs = 8000;
constexpr uint32_t debounceMs = 30;

class Button {
    bool raw = false;
    bool stable = false;
    uint32_t changed = 0;

public:
    bool pressed(bool down, uint32_t now) {
        if (raw != down) {
            raw = down;
            changed = now;
        }
        if (stable == raw || now - changed < debounceMs) return false;
        stable = raw;
        return stable;
    }
};

class Controller {
    State mode = READY;
    int previous = 0;
    bool tracking = false;
    uint32_t since = 0;

    void clearHistory() {
        previous = 0;
        tracking = false;
    }

public:
    State state() const { return mode; }

    void buttons(bool start, bool reset) {
        if (mode == EMERGENCY) {
            if (reset) mode = READY;
            return;
        }
        if (!start || reset) return;
        clearHistory();
        mode = mode == READY ? RUNNING : READY;
    }

    void sample(int cm, uint32_t now) {
        if (mode == READY || mode == EMERGENCY) return;
        if (cm <= 0) {
            mode = EMERGENCY;
            return;
        }
        const int delta = cm - previous;
        const bool still = previous > 0 && previous < objectLimitCm &&
                           cm < objectLimitCm && delta > -movementCm && delta < movementCm;
        previous = cm;
        if (!still) {
            tracking = false;
            mode = RUNNING;
            return;
        }
        if (!tracking) since = now;
        tracking = true;
        const uint32_t elapsed = now - since;
        if (elapsed > stopMs) mode = EMERGENCY;
        else if (elapsed > warnMs) mode = WARNING;
        else mode = RUNNING;
    }

    int output(int requested) const {
        if (mode == RUNNING) return requested;
        if (mode == WARNING) return requested / 2;
        return 0;
    }
};
