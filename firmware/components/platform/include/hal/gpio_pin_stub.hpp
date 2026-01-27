#pragma once

#include "hal/gpio_pin.hpp"

namespace hal {

// Deterministic GPIO stub for early MVP wiring.
class GpioPinStub final : public IGpioPin {
 public:
  void set_high() override;
  void set_low() override;

  bool is_high() const;

 private:
  bool is_high_ = false;
};

}  // namespace hal

