#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/lora/radio_parameters.hpp"
#include "hal/clock_stub.hpp"
#include "hal/gpio_interrupt_pin_stub.hpp"
#include "hal/gpio_pin_stub.hpp"
#include "hal/spi_bus.hpp"
#include "radio/sx1276_radio.hpp"

namespace {

core::lora::RadioParameters eu868_test_radio_parameters() {
  return core::lora::RadioParameters{
      core::lora::Region::EU868,
      868100000U,
      125000U,
      7U,
      5U,  // 4/5
      14,
      0x34U,
  };
}

// Local copies of the registers and IRQ bits we need for simulation.
constexpr std::uint8_t k_reg_fifo = 0x00U;
constexpr std::uint8_t k_reg_fifo_addr_ptr = 0x0DU;
constexpr std::uint8_t k_reg_fifo_rx_current_addr = 0x10U;
constexpr std::uint8_t k_reg_irq_flags = 0x12U;
constexpr std::uint8_t k_reg_rx_nb_bytes = 0x13U;
constexpr std::uint8_t k_reg_pkt_snr_value = 0x19U;
constexpr std::uint8_t k_reg_pkt_rssi_value = 0x1AU;
constexpr std::uint8_t k_reg_modem_config1 = 0x1DU;
constexpr std::uint8_t k_reg_modem_config2 = 0x1EU;
constexpr std::uint8_t k_reg_payload_length = 0x22U;
constexpr std::uint8_t k_reg_version = 0x42U;

constexpr std::uint8_t k_irq_rx_done = 0x40U;
constexpr std::uint8_t k_irq_payload_crc_error = 0x20U;
constexpr std::uint8_t k_irq_tx_done = 0x08U;

// A deterministic SPI bus simulator that models registers and FIFO behavior
// closely enough to validate the SX1276 adapter logic without hardware.
class SimulatedSx1276SpiBus final : public hal::ISpiBus {
 public:
  SimulatedSx1276SpiBus() { registers_[k_reg_version] = 0x12U; }

  bool transfer(const std::vector<std::uint8_t>& write_bytes,
                std::vector<std::uint8_t>& read_bytes) override {
    if (write_bytes.size() < 2U) {
      return false;
    }

    const std::uint8_t raw_address = write_bytes[0];
    const std::uint8_t address = static_cast<std::uint8_t>(raw_address & 0x7FU);
    const bool is_write = (raw_address & 0x80U) != 0U;
    const std::uint8_t value = write_bytes[1];

    if (is_write) {
      handle_write(address, value);
      read_bytes = {0U, 0U};
      return true;
    }

    const std::uint8_t read_value = handle_read(address);
    read_bytes = {0U, read_value};
    return true;
  }

  void set_next_irq_flags(std::uint8_t flags) { next_irq_flags_ = flags; }

  void set_irq_flags_now(std::uint8_t flags) {
    registers_[k_reg_irq_flags] = flags;
  }

  void load_rx_payload(const std::vector<std::uint8_t>& payload) {
    fifo_ptr_ = 0U;
    fifo_.fill(0U);
    for (std::size_t i = 0; i < payload.size() && i < fifo_.size(); ++i) {
      fifo_[i] = payload[i];
    }

    registers_[k_reg_fifo_rx_current_addr] = 0U;
    registers_[k_reg_rx_nb_bytes] =
        static_cast<std::uint8_t>(payload.size() & 0xFFU);
  }

  std::vector<std::uint8_t> last_fifo_prefix(std::size_t length) const {
    std::vector<std::uint8_t> out;
    out.reserve(length);
    for (std::size_t i = 0; i < length && i < fifo_.size(); ++i) {
      out.push_back(fifo_[i]);
    }
    return out;
  }

  std::uint8_t payload_length_register() const {
    return registers_[k_reg_payload_length];
  }

  std::uint8_t register_value(std::uint8_t address) const {
    return registers_[address];
  }

  void set_register(std::uint8_t address, std::uint8_t value) {
    registers_[address] = value;
  }

 private:
  static constexpr std::size_t k_fifo_capacity = 256U;

  void handle_write(std::uint8_t address, std::uint8_t value) {
    if (address == k_reg_irq_flags) {
      // Writing IRQ flags clears the requested bits. If a test has queued
      // the next flags, apply them once after the clear.
      registers_[k_reg_irq_flags] =
          static_cast<std::uint8_t>(registers_[k_reg_irq_flags] & ~value);
      registers_[k_reg_irq_flags] =
          static_cast<std::uint8_t>(registers_[k_reg_irq_flags] |
                                    next_irq_flags_);
      next_irq_flags_ = 0U;
      return;
    }

    if (address == k_reg_fifo_addr_ptr) {
      fifo_ptr_ = value;
      registers_[address] = value;
      return;
    }

    if (address == k_reg_fifo) {
      fifo_[fifo_ptr_] = value;
      fifo_ptr_ = static_cast<std::uint8_t>(fifo_ptr_ + 1U);
      return;
    }

    registers_[address] = value;
  }

  std::uint8_t handle_read(std::uint8_t address) {
    if (address == k_reg_fifo) {
      const std::uint8_t value = fifo_[fifo_ptr_];
      fifo_ptr_ = static_cast<std::uint8_t>(fifo_ptr_ + 1U);
      return value;
    }
    return registers_[address];
  }

  std::array<std::uint8_t, 256U> registers_{};
  std::array<std::uint8_t, k_fifo_capacity> fifo_{};
  std::uint8_t fifo_ptr_ = 0U;
  std::uint8_t next_irq_flags_ = 0U;
};

void test_sx1276_configure_and_send() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  const auto params = eu868_test_radio_parameters();
  const bool configured = radio.configure(params);
  assert(configured);

  const std::vector<std::uint8_t> payload{0xDEU, 0xADU, 0xBEU, 0xEFU};
  spi_bus.set_next_irq_flags(k_irq_tx_done);
  const bool sent = radio.send(payload);
  assert(sent);

  assert(spi_bus.payload_length_register() == payload.size());
  assert(spi_bus.last_fifo_prefix(payload.size()) == payload);
}

void test_sx1276_receive_path() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  const auto params = eu868_test_radio_parameters();
  assert(radio.configure(params));

  const std::vector<std::uint8_t> rx_payload{0x01U, 0x02U, 0xA5U};
  spi_bus.load_rx_payload(rx_payload);
  spi_bus.set_irq_flags_now(k_irq_rx_done);
  dio0_pin.trigger_rising_edge();

  std::vector<std::uint8_t> out_bytes;
  const bool received = radio.receive(out_bytes);
  assert(received);
  assert(out_bytes == rx_payload);
}

void test_sx1276_receive_without_irq_event() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  const auto params = eu868_test_radio_parameters();
  assert(radio.configure(params));

  spi_bus.load_rx_payload({0x11U, 0x22U});
  spi_bus.set_irq_flags_now(k_irq_rx_done);

  std::vector<std::uint8_t> out_bytes;
  const bool received = radio.receive(out_bytes);
  assert(!received);
  assert(out_bytes.empty());
}

void test_sx1276_receive_crc_error() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  const auto params = eu868_test_radio_parameters();
  assert(radio.configure(params));

  spi_bus.load_rx_payload({0xAAU, 0xBBU});
  spi_bus.set_irq_flags_now(static_cast<std::uint8_t>(
      k_irq_rx_done | k_irq_payload_crc_error));
  dio0_pin.trigger_rising_edge();

  std::vector<std::uint8_t> out_bytes;
  const bool received = radio.receive(out_bytes);
  assert(!received);
  assert(out_bytes.empty());
}

void test_sx1276_rx_metrics_capture() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  const auto params = eu868_test_radio_parameters();
  assert(radio.configure(params));

  spi_bus.load_rx_payload({0x01U, 0x02U});
  spi_bus.set_irq_flags_now(k_irq_rx_done);
  spi_bus.set_register(k_reg_pkt_rssi_value, 0x50U);
  spi_bus.set_register(k_reg_pkt_snr_value, 0xFCU);  // -4 (=-1.0 dB)
  dio0_pin.trigger_rising_edge();

  std::vector<std::uint8_t> out_bytes;
  const bool received = radio.receive(out_bytes);
  assert(received);

  const auto metrics = radio.last_rx_metrics();
  assert(metrics.valid);
  assert(metrics.rssi_raw == 0x50U);
  assert(metrics.rssi_dbm == -157 + 0x50);
  assert(metrics.snr_q4 == -4);
}

void test_sx1276_modem_config_mapping() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  auto params = eu868_test_radio_parameters();
  params.bandwidth_hz = 250'000U;
  params.coding_rate_denominator = 6U;  // 4/6
  params.spreading_factor = 9U;
  assert(radio.configure(params));

  const std::uint8_t modem_config1 =
      spi_bus.register_value(k_reg_modem_config1);
  const std::uint8_t modem_config2 =
      spi_bus.register_value(k_reg_modem_config2);

  assert(modem_config1 == 0x84U);  // BW=250k (0x80) | CR=4/6 (0x04)
  assert((modem_config2 & 0xF0U) == 0x90U);  // SF9 in [7:4]
  assert((modem_config2 & 0x04U) == 0x04U);  // CRC enabled
}

void test_sx1276_diagnostics_snapshot() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  const auto params = eu868_test_radio_parameters();
  assert(radio.configure(params));

  radio::Sx1276Diagnostics diag{};
  const bool ok = radio.read_diagnostics(diag);
  assert(ok);
  assert(diag.version == 0x12U);
  assert((diag.op_mode & 0x80U) != 0U);
  assert((diag.op_mode & 0x07U) == 0x05U);
}

void test_sx1276_invalid_bandwidth() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  auto params = eu868_test_radio_parameters();
  params.bandwidth_hz = 123'456U;
  const bool configured = radio.configure(params);
  assert(!configured);
  assert(radio.last_error() == radio::Sx1276Error::UnsupportedBandwidth);
}

void test_sx1276_invalid_coding_rate() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  auto params = eu868_test_radio_parameters();
  params.coding_rate_denominator = 9U;
  const bool configured = radio.configure(params);
  assert(!configured);
  assert(radio.last_error() == radio::Sx1276Error::UnsupportedCodingRate);
}

void test_sx1276_send_timeout_without_tx_done() {
  SimulatedSx1276SpiBus spi_bus;
  hal::GpioPinStub reset_pin;
  hal::GpioInterruptPinStub dio0_pin;
  hal::ClockStub clock;
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);

  const auto params = eu868_test_radio_parameters();
  assert(radio.configure(params));

  const bool sent = radio.send({0x01U, 0x02U, 0x03U});
  assert(!sent);
}

}  // namespace

void run_sx1276_radio_tests() {
  test_sx1276_configure_and_send();
  test_sx1276_receive_path();
  test_sx1276_receive_without_irq_event();
  test_sx1276_receive_crc_error();
  test_sx1276_rx_metrics_capture();
  test_sx1276_modem_config_mapping();
  test_sx1276_diagnostics_snapshot();
  test_sx1276_invalid_bandwidth();
  test_sx1276_invalid_coding_rate();
  test_sx1276_send_timeout_without_tx_done();
}
