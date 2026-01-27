#include "hal/esp_spi_bus.hpp"

#include "esp_check.h"

namespace hal {
namespace {

EspSpiBusConfig normalize_config(const EspSpiBusConfig& config) {
  EspSpiBusConfig normalized = config;
  if (normalized.clock_speed_hz <= 0) {
    normalized.clock_speed_hz = 1'000'000;
  }
  if (normalized.mode < 0 || normalized.mode > 3) {
    normalized.mode = 0;
  }
  if (normalized.dma_channel == SPI_DMA_DISABLED) {
    normalized.dma_channel = SPI_DMA_CH_AUTO;
  }
  if (normalized.max_transfer_sz < 0) {
    normalized.max_transfer_sz = 0;
  }
  return normalized;
}

}  // namespace

EspSpiBus::EspSpiBus(const EspSpiBusConfig& config) {
  const auto normalized = normalize_config(config);
  host_ = normalized.host;
  ready_ = initialize_bus_and_device(normalized);
}

EspSpiBus::~EspSpiBus() { teardown(); }

bool EspSpiBus::initialize_bus_and_device(const EspSpiBusConfig& config) {
  spi_bus_config_t bus_config{};
  bus_config.mosi_io_num = config.mosi_pin;
  bus_config.miso_io_num = config.miso_pin;
  bus_config.sclk_io_num = config.sclk_pin;
  bus_config.quadwp_io_num = -1;
  bus_config.quadhd_io_num = -1;
  bus_config.max_transfer_sz = config.max_transfer_sz;

  const esp_err_t bus_err =
      spi_bus_initialize(config.host, &bus_config, config.dma_channel);
  if (bus_err != ESP_OK) {
    return false;
  }
  bus_initialized_ = true;

  spi_device_interface_config_t device_config{};
  device_config.clock_speed_hz = config.clock_speed_hz;
  device_config.mode = config.mode;
  device_config.spics_io_num = config.cs_pin;
  device_config.queue_size = 1;

  const esp_err_t dev_err =
      spi_bus_add_device(config.host, &device_config, &device_);
  if (dev_err != ESP_OK) {
    teardown();
    return false;
  }

  return true;
}

void EspSpiBus::teardown() {
  if (device_ != nullptr) {
    spi_bus_remove_device(device_);
    device_ = nullptr;
  }
  if (bus_initialized_) {
    spi_bus_free(host_);
    bus_initialized_ = false;
  }
  ready_ = false;
}

bool EspSpiBus::transfer(const std::vector<std::uint8_t>& write_bytes,
                         std::vector<std::uint8_t>& read_bytes) {
  if (!ready_) {
    return false;
  }

  if (write_bytes.empty()) {
    read_bytes.clear();
    return true;
  }

  read_bytes.assign(write_bytes.size(), 0U);

  spi_transaction_t transaction{};
  transaction.length = static_cast<int>(write_bytes.size() * 8U);
  transaction.rxlength = transaction.length;
  transaction.tx_buffer = write_bytes.data();
  transaction.rx_buffer = read_bytes.data();

  const esp_err_t err = spi_device_transmit(device_, &transaction);
  return err == ESP_OK;
}

bool EspSpiBus::is_ready() const { return ready_; }

}  // namespace hal

