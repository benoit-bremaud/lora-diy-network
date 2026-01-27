#include "hal/spi_bus_stub.hpp"

namespace hal {

bool SpiBusStub::transfer(const std::vector<std::uint8_t>& write_bytes,
                          std::vector<std::uint8_t>& read_bytes) {
  last_write_ = write_bytes;
  read_bytes.assign(write_bytes.size(), 0U);
  return true;
}

const std::vector<std::uint8_t>& SpiBusStub::last_write() const {
  return last_write_;
}

}  // namespace hal

