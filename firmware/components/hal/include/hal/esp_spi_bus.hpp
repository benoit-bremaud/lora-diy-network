#pragma once

#include "driver/spi_master.h"

#include <cstdint>
#include <vector>

#include "hal/spi_bus.hpp"

namespace hal {

struct EspSpiBusConfig {
  spi_host_device_t host;
  int mosi_pin;
  int miso_pin;
  int sclk_pin;
  int cs_pin;
  int clock_speed_hz;
  int mode;
  spi_dma_chan_t dma_channel;
  int max_transfer_sz;
};

// ESP-IDF SPI adapter that owns a bus + a single device handle.
class EspSpiBus final : public ISpiBus {
 public:
  explicit EspSpiBus(const EspSpiBusConfig& config);
  ~EspSpiBus() override;

  bool transfer(const std::vector<std::uint8_t>& write_bytes,
                std::vector<std::uint8_t>& read_bytes) override;

  bool is_ready() const;

 private:
  bool initialize_bus_and_device(const EspSpiBusConfig& config);
  void teardown();

  spi_host_device_t host_ = SPI2_HOST;
  spi_device_handle_t device_ = nullptr;
  bool bus_initialized_ = false;
  bool ready_ = false;
};

}  // namespace hal

