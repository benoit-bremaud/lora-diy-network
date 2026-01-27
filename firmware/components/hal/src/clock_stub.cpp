#include "hal/clock_stub.hpp"

namespace hal {

void ClockStub::delay_ms(std::uint32_t milliseconds) {
  last_delay_ms_ = milliseconds;
}

std::uint32_t ClockStub::last_delay_ms() const { return last_delay_ms_; }

}  // namespace hal

