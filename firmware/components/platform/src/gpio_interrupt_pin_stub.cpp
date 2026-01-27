#include "hal/gpio_interrupt_pin_stub.hpp"

namespace hal {

bool GpioInterruptPinStub::register_rising_edge_isr(GpioIsrCallback callback,
                                                    void* context) {
  callback_ = callback;
  context_ = context;
  return callback_ != nullptr;
}

void GpioInterruptPinStub::trigger_rising_edge() {
  if (callback_ != nullptr) {
    callback_(context_);
  }
}

}  // namespace hal

