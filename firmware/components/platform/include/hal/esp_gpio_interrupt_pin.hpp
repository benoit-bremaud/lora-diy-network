#pragma once

#include "driver/gpio.h"

#include "hal/gpio_interrupt_pin.hpp"

namespace hal {

struct EspGpioInterruptPinConfig {
  gpio_num_t pin;
  gpio_pull_mode_t pull_mode;
};

// ESP-IDF GPIO interrupt adapter.
class EspGpioInterruptPin final : public IGpioInterruptPin {
 public:
  explicit EspGpioInterruptPin(const EspGpioInterruptPinConfig& config);

  bool register_rising_edge_isr(GpioIsrCallback callback,
                                void* context) override;

  gpio_num_t pin() const;

 private:
  static void IRAM_ATTR isr_handler(void* arg);
  static bool ensure_isr_service();

  gpio_num_t pin_;
  GpioIsrCallback callback_ = nullptr;
  void* context_ = nullptr;
};

}  // namespace hal

