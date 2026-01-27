#pragma once

#include <cstdint>

namespace hal {

// Minimal clock abstraction for infrastructure drivers that need delays.
class IClock {
 public:
  virtual ~IClock() = default;

  virtual void delay_ms(std::uint32_t milliseconds) = 0;
};

}  // namespace hal

