#pragma once

#include "driver/gpio.h"

#include "hal/gpio_pin.hpp"

namespace hal {

struct EspGpioPinConfig {
  gpio_num_t pin;
  bool initial_high;
};

// ESP-IDF GPIO adapter for the minimal GPIO abstraction.
class EspGpioPin final : public IGpioPin {
 public:
  explicit EspGpioPin(const EspGpioPinConfig& config);

  void set_high() override;
  void set_low() override;

  gpio_num_t pin() const;

 private:
  gpio_num_t pin_;
};

}  // namespace hal

