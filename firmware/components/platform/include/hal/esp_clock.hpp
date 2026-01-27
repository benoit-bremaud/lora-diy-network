#pragma once

#include <cstdint>

#include "hal/clock.hpp"

namespace hal {

// ESP-IDF clock adapter backed by FreeRTOS delays.
class EspClock final : public IClock {
 public:
  void delay_ms(std::uint32_t milliseconds) override;
};

}  // namespace hal

