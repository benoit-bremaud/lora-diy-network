#pragma once

#include <cstdint>

#include "hal/clock.hpp"

namespace hal {

// Deterministic clock stub for early MVP wiring.
class ClockStub final : public IClock {
 public:
  void delay_ms(std::uint32_t milliseconds) override;

  std::uint32_t last_delay_ms() const;

 private:
  std::uint32_t last_delay_ms_ = 0U;
};

}  // namespace hal

