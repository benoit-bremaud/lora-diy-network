#include "hal/gpio_pin_stub.hpp"

namespace hal {

void GpioPinStub::set_high() { is_high_ = true; }

void GpioPinStub::set_low() { is_high_ = false; }

bool GpioPinStub::is_high() const { return is_high_; }

}  // namespace hal

