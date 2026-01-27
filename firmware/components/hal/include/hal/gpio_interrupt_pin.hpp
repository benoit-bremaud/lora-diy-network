#pragma once

namespace hal {

using GpioIsrCallback = void (*)(void* context);

// Minimal GPIO interrupt abstraction for infrastructure drivers.
class IGpioInterruptPin {
 public:
  virtual ~IGpioInterruptPin() = default;

  virtual bool register_rising_edge_isr(GpioIsrCallback callback,
                                        void* context) = 0;
};

}  // namespace hal

