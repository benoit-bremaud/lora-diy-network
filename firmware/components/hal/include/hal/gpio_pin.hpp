#pragma once

namespace hal {

// Minimal GPIO abstraction for infrastructure drivers.
class IGpioPin {
 public:
  virtual ~IGpioPin() = default;

  virtual void set_high() = 0;
  virtual void set_low() = 0;
};

}  // namespace hal

