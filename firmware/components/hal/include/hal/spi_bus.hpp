#pragma once

#include <cstdint>
#include <vector>

namespace hal {

// Minimal SPI abstraction for infrastructure drivers.
class ISpiBus {
 public:
  virtual ~ISpiBus() = default;

  // Performs a full-duplex transfer. Implementations may ignore the read data
  // when not needed.
  virtual bool transfer(const std::vector<std::uint8_t>& write_bytes,
                        std::vector<std::uint8_t>& read_bytes) = 0;
};

}  // namespace hal

