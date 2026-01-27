#pragma once

#include <cstdint>
#include <vector>

#include "hal/spi_bus.hpp"

namespace hal {

// Deterministic SPI stub for early MVP wiring.
class SpiBusStub final : public ISpiBus {
 public:
  bool transfer(const std::vector<std::uint8_t>& write_bytes,
                std::vector<std::uint8_t>& read_bytes) override;

  const std::vector<std::uint8_t>& last_write() const;

 private:
  std::vector<std::uint8_t> last_write_;
};

}  // namespace hal

