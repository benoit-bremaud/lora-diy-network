#pragma once

#include "hal/gpio_interrupt_pin.hpp"

namespace hal {

// Deterministic interrupt-capable GPIO stub for early MVP wiring.
class GpioInterruptPinStub final : public IGpioInterruptPin {
 public:
  bool register_rising_edge_isr(GpioIsrCallback callback,
                                void* context) override;

  void trigger_rising_edge();

 private:
  GpioIsrCallback callback_ = nullptr;
  void* context_ = nullptr;
};

}  // namespace hal

