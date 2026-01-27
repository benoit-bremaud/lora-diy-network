#include "hal/esp_gpio_pin.hpp"

namespace hal {

EspGpioPin::EspGpioPin(const EspGpioPinConfig& config) : pin_(config.pin) {
  // Reset the pin to a known state, then configure it as output.
  gpio_reset_pin(pin_);
  gpio_set_direction(pin_, GPIO_MODE_OUTPUT);
  gpio_set_level(pin_, config.initial_high ? 1 : 0);
}

void EspGpioPin::set_high() { gpio_set_level(pin_, 1); }

void EspGpioPin::set_low() { gpio_set_level(pin_, 0); }

gpio_num_t EspGpioPin::pin() const { return pin_; }

}  // namespace hal

