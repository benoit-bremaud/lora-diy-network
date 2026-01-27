#pragma once

#include <atomic>
#include <cstdint>
#include <vector>

#include "core/lora/radio_parameters.hpp"
#include "core/ports/iradio.hpp"
#include "hal/clock.hpp"
#include "hal/gpio_interrupt_pin.hpp"
#include "hal/gpio_pin.hpp"
#include "hal/spi_bus.hpp"

namespace radio {

struct Sx1276Diagnostics {
  std::uint8_t version = 0U;
  std::uint8_t op_mode = 0U;
  std::uint8_t irq_flags = 0U;
};

struct Sx1276RxMetrics {
  bool valid = false;
  std::uint8_t rssi_raw = 0U;
  std::int8_t snr_raw = 0;
  std::int16_t rssi_dbm = 0;
  std::int8_t snr_q4 = 0;
};

enum class Sx1276Error {
  None,
  UnsupportedBandwidth,
  UnsupportedCodingRate,
};

const char* sx1276_error_to_string(Sx1276Error error);

// SX1276 adapter that implements the core radio port.
// This is a compile-safe MVP shell that will be enriched step by step.
class Sx1276Radio final : public core::ports::IRadio {
 public:
  Sx1276Radio(hal::ISpiBus& spi_bus, hal::IGpioPin& reset_pin,
              hal::IGpioInterruptPin& dio0_pin, hal::IClock& clock);

  bool configure(const core::lora::RadioParameters& parameters) override;
  bool send(const std::vector<std::uint8_t>& bytes) override;
  bool receive(std::vector<std::uint8_t>& out_bytes) override;
  bool read_diagnostics(Sx1276Diagnostics& out_diagnostics);
  Sx1276Error last_error() const;
  Sx1276RxMetrics last_rx_metrics() const;

  const core::lora::RadioParameters& last_parameters() const;

 private:
  void set_error(Sx1276Error error);

  bool configure_lora_mode();
  bool configure_frequency(std::uint32_t frequency_hz);
  bool configure_tx_power(std::int8_t tx_power_dbm);
  bool configure_modem(const core::lora::RadioParameters& parameters);
  bool configure_packet_engine();
  bool set_mode_sleep();
  bool set_mode_standby();
  bool set_mode_tx();
  bool set_mode_rx_continuous();
  bool write_fifo(const std::vector<std::uint8_t>& bytes);
  bool read_fifo(std::uint8_t length, std::vector<std::uint8_t>& out_bytes);
  bool read_irq_flags(std::uint8_t& out_flags);
  void on_dio0_rising_edge();
  static void dio0_isr_trampoline(void* context);

  bool write_register(std::uint8_t address, std::uint8_t value);
  bool read_register(std::uint8_t address, std::uint8_t& out_value);

  hal::ISpiBus& spi_bus_;
  hal::IGpioPin& reset_pin_;
  hal::IGpioInterruptPin& dio0_pin_;
  hal::IClock& clock_;

  bool configured_ = false;
  bool dio0_registered_ = false;
  std::atomic<bool> dio0_rising_edge_{false};
  Sx1276Error last_error_ = Sx1276Error::None;
  Sx1276RxMetrics last_rx_metrics_{};
  core::lora::RadioParameters last_parameters_{
      core::lora::Region::EU868, 0U, 0U, 0U, 0U, 0, 0U};
  std::vector<std::uint8_t> last_sent_;
};

}  // namespace radio
