#include "gpio_controller.h"

#include <algorithm>
#include <array>
#include <pigpio.h>

const std::vector<int> GpioController::VALID_PINS = {
    1,  2,  3,  4,  5,  6,  7,  8,  9,  10,
    11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
    21, 22, 23, 24, 25, 26, 27, 28, 29};

const std::vector<int> GpioController::INPUT_PINS = {1, 2, 3, 4, 5, 6, 7, 8};
const std::vector<int> GpioController::OUTPUT_PINS = {
    21, 22, 23, 25, 24, 27, 28, 29};

namespace {
const std::array<const char *, 8> PIN_LABELS = {
    "14_PFC200",
    "15_PFC200",
    "16_PFC200",
    "17_CC100",
    "18_SPE_HVAC",
    "19_PFC300_VxWorks",
    "20_Pfc300_Debug",
    "21_PFC300"};
}

bool GpioController::isValidPin(int pin) const {
    return std::find(VALID_PINS.begin(), VALID_PINS.end(), pin) !=
           VALID_PINS.end();
}

bool GpioController::isFixedInputPin(int pin) const {
    return std::find(INPUT_PINS.begin(), INPUT_PINS.end(), pin) !=
           INPUT_PINS.end();
}

bool GpioController::isFixedOutputPin(int pin) const {
    return std::find(OUTPUT_PINS.begin(), OUTPUT_PINS.end(), pin) !=
           OUTPUT_PINS.end();
}

bool GpioController::isFixedMappedPin(int pin) const {
    return isFixedInputPin(pin) || isFixedOutputPin(pin);
}

bool GpioController::initializeDefaultMapping(std::string &error) {
    if (INPUT_PINS.size() != OUTPUT_PINS.size()) {
        error = "Input/output pin mapping size mismatch";
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    for (size_t i = 0; i < INPUT_PINS.size(); ++i) {
        const int input_pin = INPUT_PINS[i];
        const int output_pin = OUTPUT_PINS[i];
        if (!isValidPin(input_pin) || !isValidPin(output_pin)) {
            error = "Invalid pin in default mapping";
            return false;
        }

        gpioSetMode(input_pin, PI_INPUT);
        int level = gpioRead(input_pin);
        pins_[input_pin] = {PI_INPUT, level, -1};

        gpioSetMode(output_pin, PI_OUTPUT);
        gpioWrite(output_pin, level);
        pins_[output_pin] = {PI_OUTPUT, level, -1};
    }

    return true;
}

std::string GpioController::getPinName(int pin) const {
    for (size_t i = 0; i < INPUT_PINS.size(); ++i) {
        if (INPUT_PINS[i] == pin) {
            return std::string(PIN_LABELS[i]);
        }
    }
    for (size_t i = 0; i < OUTPUT_PINS.size(); ++i) {
        if (OUTPUT_PINS[i] == pin) {
            return std::string(PIN_LABELS[i]);
        }
    }
    return "GPIO " + std::to_string(pin);
}

bool GpioController::setMode(int pin, int mode) {
    if (!isValidPin(pin))
        return false;

    if (isFixedInputPin(pin) && mode != PI_INPUT)
        return false;
    if (isFixedOutputPin(pin) && mode != PI_OUTPUT)
        return false;

    std::lock_guard<std::mutex> lock(mutex_);
    gpioSetMode(pin, mode);
    auto &ps  = pins_[pin];
    ps.mode   = mode;
    ps.pwm    = -1;
    ps.level  = gpioRead(pin);
    return true;
}

bool GpioController::setValue(int pin, int value, std::string &error) {
    if (!isValidPin(pin)) {
        error = "Invalid GPIO pin";
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    auto it = pins_.find(pin);
    if (it == pins_.end() || it->second.mode != PI_OUTPUT) {
        error = "Pin not configured as OUTPUT";
        return false;
    }
    gpioWrite(pin, value ? 1 : 0);
    it->second.level = value ? 1 : 0;
    it->second.pwm   = -1;
    return true;
}

bool GpioController::setPwm(int pin, int duty, std::string &error) {
    if (!isValidPin(pin)) {
        error = "Invalid GPIO pin";
        return false;
    }
    if (isFixedInputPin(pin)) {
        error = "Pin is fixed as INPUT";
        return false;
    }
    if (duty < 0 || duty > 255) {
        error = "Duty cycle must be 0-255";
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    gpioSetMode(pin, PI_OUTPUT);
    gpioPWM(pin, duty);
    auto &ps = pins_[pin];
    ps.mode  = PI_OUTPUT;
    ps.level = duty > 0 ? 1 : 0;
    ps.pwm   = duty;
    return true;
}

int GpioController::getValue(int pin) {
    if (!isValidPin(pin))
        return -1;

    std::lock_guard<std::mutex> lock(mutex_);
    if (pins_.find(pin) == pins_.end()) {
        gpioSetMode(pin, PI_INPUT);
        pins_[pin] = {PI_INPUT, gpioRead(pin), -1};
    }
    int level = gpioRead(pin);
    pins_[pin].level = level;
    return level;
}

std::map<int, PinState> GpioController::getStatus() {
    std::lock_guard<std::mutex> lock(mutex_);
    // Refresh all known pin levels
    for (auto &[pin, ps] : pins_) {
        ps.level = gpioRead(pin);
    }
    return pins_;
}
