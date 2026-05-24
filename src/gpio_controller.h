#pragma once

#include <map>
#include <mutex>
#include <string>
#include <vector>

struct PinState {
    int mode;  // PI_INPUT or PI_OUTPUT
    int level; // 0 or 1
    int pwm;   // duty cycle 0-255, -1 = not in PWM mode
};

class GpioController {
public:
    static const std::vector<int> VALID_PINS;
    static const std::vector<int> INPUT_PINS;
    static const std::vector<int> OUTPUT_PINS;

    bool isValidPin(int pin) const;
    bool isFixedInputPin(int pin) const;
    bool isFixedOutputPin(int pin) const;
    bool isFixedMappedPin(int pin) const;

    // Configure default input/output mapping and mirror input states to outputs
    // once during startup.
    bool initializeDefaultMapping(std::string &error);

    // Human-readable label for known mapped pins.
    std::string getPinName(int pin) const;

    // Set pin direction: PI_INPUT or PI_OUTPUT
    bool setMode(int pin, int mode);

    // Set output level: 0 or 1 (pin must be OUTPUT)
    bool setValue(int pin, int value, std::string &error);

    // Set PWM duty cycle 0-255 (automatically sets OUTPUT mode)
    bool setPwm(int pin, int duty, std::string &error);

    // Read current level of a pin (configures as INPUT if unknown)
    int getValue(int pin);

    // Snapshot of all currently configured pins
    std::map<int, PinState> getStatus();

private:
    mutable std::mutex mutex_;
    std::map<int, PinState> pins_;
};
