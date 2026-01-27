#include "radio/sx1276_radio.hpp"

#include <cstdint>

namespace radio {
const char* sx1276_error_to_string(Sx1276Error error) {
  switch (error) {
    case Sx1276Error::None:
      return "none";
    case Sx1276Error::UnsupportedBandwidth:
      return "unsupported bandwidth";
    case Sx1276Error::UnsupportedCodingRate:
      return "unsupported coding rate";
    default:
      return "unknown";
  }
}

namespace {

// SX1276 register map (LoRa).
constexpr std::uint8_t k_reg_fifo = 0x00U;
constexpr std::uint8_t k_reg_op_mode = 0x01U;
constexpr std::uint8_t k_reg_fr_msb = 0x06U;
constexpr std::uint8_t k_reg_fr_mid = 0x07U;
constexpr std::uint8_t k_reg_fr_lsb = 0x08U;
constexpr std::uint8_t k_reg_fifo_rx_current_addr = 0x10U;
constexpr std::uint8_t k_reg_irq_flags = 0x12U;
constexpr std::uint8_t k_reg_rx_nb_bytes = 0x13U;
constexpr std::uint8_t k_reg_pa_config = 0x09U;
constexpr std::uint8_t k_reg_fifo_addr_ptr = 0x0DU;
constexpr std::uint8_t k_reg_fifo_tx_base_addr = 0x0EU;
constexpr std::uint8_t k_reg_fifo_rx_base_addr = 0x0FU;
constexpr std::uint8_t k_reg_modem_config1 = 0x1DU;
constexpr std::uint8_t k_reg_modem_config2 = 0x1EU;
constexpr std::uint8_t k_reg_pkt_snr_value = 0x19U;
constexpr std::uint8_t k_reg_pkt_rssi_value = 0x1AU;
constexpr std::uint8_t k_reg_payload_length = 0x22U;
constexpr std::uint8_t k_reg_modem_config3 = 0x26U;
constexpr std::uint8_t k_reg_sync_word = 0x39U;
constexpr std::uint8_t k_reg_dio_mapping1 = 0x40U;
constexpr std::uint8_t k_reg_version = 0x42U;

// Operating modes.
constexpr std::uint8_t k_long_range_mode = 0x80U;
constexpr std::uint8_t k_mode_sleep = 0x00U;
constexpr std::uint8_t k_mode_standby = 0x01U;
constexpr std::uint8_t k_mode_tx = 0x03U;
constexpr std::uint8_t k_mode_rx_continuous = 0x05U;

// Packet engine defaults.
constexpr std::uint8_t k_fifo_base_addr = 0x00U;

// Modem config helpers.
constexpr std::uint8_t k_crc_on = 0x04U;       // ModemConfig2 CRC bit.
constexpr std::uint8_t k_agc_auto_on = 0x04U;  // ModemConfig3 AGC bit.

// DIO mapping: DIO0 = 00 (TxDone / RxDone).
constexpr std::uint8_t k_dio0_default = 0x00U;

// IRQ flags.
constexpr std::uint8_t k_irq_rx_done = 0x40U;
constexpr std::uint8_t k_irq_payload_crc_error = 0x20U;
constexpr std::uint8_t k_irq_tx_done = 0x08U;
constexpr std::uint8_t k_irq_clear_all = 0xFFU;

// Frequency synthesis constants.
constexpr std::uint32_t k_f_xosc_hz = 32'000'000U;
constexpr std::uint32_t k_frf_shift = 19U;

constexpr std::uint8_t k_spi_write_mask = 0x80U;
constexpr std::uint8_t k_spi_read_mask = 0x7FU;

std::uint8_t clamp_u8(int value, int min_value, int max_value) {
  if (value < min_value) {
    return static_cast<std::uint8_t>(min_value);
  }
  if (value > max_value) {
    return static_cast<std::uint8_t>(max_value);
  }
  return static_cast<std::uint8_t>(value);
}

std::uint8_t spreading_factor_bits(std::uint8_t spreading_factor) {
  // SX1276 expects SF in bits [7:4] of ModemConfig2.
  const std::uint8_t clamped_sf = clamp_u8(spreading_factor, 6, 12);
  return static_cast<std::uint8_t>(clamped_sf << 4U);
}

bool bandwidth_bits(std::uint32_t bandwidth_hz, std::uint8_t& out_bits) {
  switch (bandwidth_hz) {
    case 7'800U:
      out_bits = 0x00U;
      return true;
    case 10'400U:
      out_bits = 0x10U;
      return true;
    case 15'600U:
      out_bits = 0x20U;
      return true;
    case 20'800U:
      out_bits = 0x30U;
      return true;
    case 31'250U:
      out_bits = 0x40U;
      return true;
    case 41'700U:
      out_bits = 0x50U;
      return true;
    case 62'500U:
      out_bits = 0x60U;
      return true;
    case 125'000U:
      out_bits = 0x70U;
      return true;
    case 250'000U:
      out_bits = 0x80U;
      return true;
    case 500'000U:
      out_bits = 0x90U;
      return true;
    default:
      return false;
  }
}

bool coding_rate_bits(std::uint8_t coding_rate_denominator,
                      std::uint8_t& out_bits) {
  switch (coding_rate_denominator) {
    case 5U:
      out_bits = 0x02U;
      return true;
    case 6U:
      out_bits = 0x04U;
      return true;
    case 7U:
      out_bits = 0x06U;
      return true;
    case 8U:
      out_bits = 0x08U;
      return true;
    default:
      return false;
  }
}

std::uint32_t compute_frf(std::uint32_t frequency_hz) {
  const std::uint64_t numerator =
      static_cast<std::uint64_t>(frequency_hz) << k_frf_shift;
  return static_cast<std::uint32_t>(numerator / k_f_xosc_hz);
}

std::int16_t rssi_offset_dbm_for_frequency(std::uint32_t frequency_hz) {
  // SX1276 datasheet: different offsets for LF (< 525 MHz) and HF (>= 525 MHz).
  return frequency_hz >= 525'000'000U ? -157 : -164;
}

}  // namespace

Sx1276Radio::Sx1276Radio(hal::ISpiBus& spi_bus, hal::IGpioPin& reset_pin,
                         hal::IGpioInterruptPin& dio0_pin, hal::IClock& clock)
    : spi_bus_(spi_bus),
      reset_pin_(reset_pin),
      dio0_pin_(dio0_pin),
      clock_(clock) {}

bool Sx1276Radio::configure(const core::lora::RadioParameters& parameters) {
  set_error(Sx1276Error::None);
  last_rx_metrics_.valid = false;

  // Hardware reset with explicit delays to avoid relying on implicit timing.
  reset_pin_.set_low();
  clock_.delay_ms(1U);
  reset_pin_.set_high();
  clock_.delay_ms(10U);

  if (!configure_lora_mode()) {
    configured_ = false;
    return false;
  }

  if (!configure_frequency(parameters.frequency_hz)) {
    configured_ = false;
    return false;
  }

  if (!configure_tx_power(parameters.tx_power_dbm)) {
    configured_ = false;
    return false;
  }

  if (!configure_modem(parameters)) {
    configured_ = false;
    return false;
  }

  if (!configure_packet_engine()) {
    configured_ = false;
    return false;
  }

  if (!write_register(k_reg_sync_word, parameters.sync_word)) {
    configured_ = false;
    return false;
  }

  std::uint8_t version = 0U;
  if (!read_register(k_reg_version, version)) {
    configured_ = false;
    return false;
  }

  if (!set_mode_standby()) {
    configured_ = false;
    return false;
  }

  dio0_registered_ =
      dio0_pin_.register_isr(&Sx1276Radio::dio0_isr_trampoline, this);
  if (!dio0_registered_) {
    configured_ = false;
    return false;
  }

  if (!write_register(k_reg_irq_flags, k_irq_clear_all)) {
    configured_ = false;
    return false;
  }

  if (!set_mode_rx_continuous()) {
    configured_ = false;
    return false;
  }

  last_parameters_ = parameters;
  configured_ = true;
  (void)version;  // Reserved for future sanity checks.
  return true;
}

bool Sx1276Radio::send(const std::vector<std::uint8_t>& bytes) {
  if (!configured_ || bytes.empty()) {
    return false;
  }

  dio0_rising_edge_.store(false, std::memory_order_relaxed);

  if (!set_mode_standby()) {
    return false;
  }

  if (!write_register(k_reg_irq_flags, k_irq_clear_all)) {
    return false;
  }

  if (!write_register(k_reg_fifo_addr_ptr, k_fifo_base_addr)) {
    return false;
  }

  if (!write_fifo(bytes)) {
    return false;
  }

  if (!write_register(k_reg_payload_length,
                      static_cast<std::uint8_t>(bytes.size()))) {
    return false;
  }

  if (!set_mode_tx()) {
    return false;
  }

  // Poll for TX done with a bounded wait to keep the MVP deterministic.
  constexpr std::uint32_t k_max_wait_ms = 500U;
  constexpr std::uint32_t k_step_ms = 5U;
  std::uint32_t waited_ms = 0U;
  bool tx_done_observed = false;
  while (waited_ms < k_max_wait_ms) {
    std::uint8_t irq_flags = 0U;
    if (!read_irq_flags(irq_flags)) {
      return false;
    }
    if ((irq_flags & k_irq_tx_done) != 0U) {
      // Clear TX done and exit early.
      write_register(k_reg_irq_flags, k_irq_tx_done);
      tx_done_observed = true;
      break;
    }
    clock_.delay_ms(k_step_ms);
    waited_ms += k_step_ms;
  }

  // Always return to RX continuous after TX in the MVP shell.
  set_mode_rx_continuous();

  if (!tx_done_observed) {
    return false;
  }

  last_sent_ = bytes;
  return true;
}

bool Sx1276Radio::receive(std::vector<std::uint8_t>& out_bytes) {
  out_bytes.clear();
  if (!configured_) {
    return false;
  }

  const bool saw_rising_edge =
      dio0_rising_edge_.exchange(false, std::memory_order_relaxed);
  if (!saw_rising_edge) {
    return false;
  }

  std::uint8_t irq_flags = 0U;
  if (!read_irq_flags(irq_flags)) {
    return false;
  }

  const bool rx_done = (irq_flags & k_irq_rx_done) != 0U;
  const bool crc_error = (irq_flags & k_irq_payload_crc_error) != 0U;

  if (!rx_done || crc_error) {
    write_register(k_reg_irq_flags, irq_flags);
    set_mode_rx_continuous();
    return false;
  }

  std::uint8_t current_addr = 0U;
  if (!read_register(k_reg_fifo_rx_current_addr, current_addr)) {
    return false;
  }
  if (!write_register(k_reg_fifo_addr_ptr, current_addr)) {
    return false;
  }

  std::uint8_t rx_nb_bytes = 0U;
  if (!read_register(k_reg_rx_nb_bytes, rx_nb_bytes)) {
    return false;
  }
  if (rx_nb_bytes == 0U) {
    write_register(k_reg_irq_flags, irq_flags);
    set_mode_rx_continuous();
    return false;
  }

  if (!read_fifo(rx_nb_bytes, out_bytes)) {
    return false;
  }

  std::uint8_t snr_raw = 0U;
  std::uint8_t rssi_raw = 0U;
  if (read_register(k_reg_pkt_snr_value, snr_raw) &&
      read_register(k_reg_pkt_rssi_value, rssi_raw)) {
    last_rx_metrics_.valid = true;
    last_rx_metrics_.snr_raw = static_cast<std::int8_t>(snr_raw);
    last_rx_metrics_.snr_q4 = static_cast<std::int8_t>(snr_raw);
    last_rx_metrics_.rssi_raw = rssi_raw;
    last_rx_metrics_.rssi_dbm = static_cast<std::int16_t>(rssi_raw) +
                                rssi_offset_dbm_for_frequency(
                                    last_parameters_.frequency_hz);
  } else {
    last_rx_metrics_.valid = false;
  }

  write_register(k_reg_irq_flags, irq_flags);
  set_mode_rx_continuous();
  return !out_bytes.empty();
}

bool Sx1276Radio::read_diagnostics(Sx1276Diagnostics& out_diagnostics) {
  std::uint8_t version = 0U;
  std::uint8_t op_mode = 0U;
  std::uint8_t irq_flags = 0U;
  if (!read_register(k_reg_version, version)) {
    return false;
  }
  if (!read_register(k_reg_op_mode, op_mode)) {
    return false;
  }
  if (!read_register(k_reg_irq_flags, irq_flags)) {
    return false;
  }
  out_diagnostics.version = version;
  out_diagnostics.op_mode = op_mode;
  out_diagnostics.irq_flags = irq_flags;
  return true;
}

Sx1276Error Sx1276Radio::last_error() const { return last_error_; }

Sx1276RxMetrics Sx1276Radio::last_rx_metrics() const {
  return last_rx_metrics_;
}

const core::lora::RadioParameters& Sx1276Radio::last_parameters() const {
  return last_parameters_;
}

void Sx1276Radio::set_error(Sx1276Error error) { last_error_ = error; }

bool Sx1276Radio::configure_lora_mode() {
  // LoRa mode can only be set reliably from sleep mode.
  if (!write_register(k_reg_op_mode, k_mode_sleep)) {
    return false;
  }
  clock_.delay_ms(1U);
  return write_register(k_reg_op_mode, k_long_range_mode | k_mode_sleep);
}

bool Sx1276Radio::configure_frequency(std::uint32_t frequency_hz) {
  const std::uint32_t frf = compute_frf(frequency_hz);
  const std::uint8_t fr_msb = static_cast<std::uint8_t>((frf >> 16U) & 0xFFU);
  const std::uint8_t fr_mid = static_cast<std::uint8_t>((frf >> 8U) & 0xFFU);
  const std::uint8_t fr_lsb = static_cast<std::uint8_t>(frf & 0xFFU);

  return write_register(k_reg_fr_msb, fr_msb) &&
         write_register(k_reg_fr_mid, fr_mid) &&
         write_register(k_reg_fr_lsb, fr_lsb);
}

bool Sx1276Radio::configure_tx_power(std::int8_t tx_power_dbm) {
  // MVP default path: PA_BOOST with output power encoded as (power - 2).
  constexpr std::uint8_t k_pa_boost = 0x80U;
  const int power = static_cast<int>(tx_power_dbm);
  const std::uint8_t clamped_power = clamp_u8(power, 2, 17);
  const std::uint8_t output_power =
      static_cast<std::uint8_t>(clamped_power - 2U);

  return write_register(k_reg_pa_config,
                        static_cast<std::uint8_t>(k_pa_boost | output_power));
}

bool Sx1276Radio::configure_modem(
    const core::lora::RadioParameters& parameters) {
  std::uint8_t bw_bits = 0U;
  if (!bandwidth_bits(parameters.bandwidth_hz, bw_bits)) {
    set_error(Sx1276Error::UnsupportedBandwidth);
    return false;
  }

  std::uint8_t cr_bits = 0U;
  if (!coding_rate_bits(parameters.coding_rate_denominator, cr_bits)) {
    set_error(Sx1276Error::UnsupportedCodingRate);
    return false;
  }

  const std::uint8_t modem_config1 =
      static_cast<std::uint8_t>(bw_bits | cr_bits);
  const std::uint8_t modem_config2 = static_cast<std::uint8_t>(
      spreading_factor_bits(parameters.spreading_factor) | k_crc_on);
  const std::uint8_t modem_config3 = k_agc_auto_on;

  return write_register(k_reg_modem_config1, modem_config1) &&
         write_register(k_reg_modem_config2, modem_config2) &&
         write_register(k_reg_modem_config3, modem_config3);
}

bool Sx1276Radio::configure_packet_engine() {
  // Keep FIFO bases simple and deterministic for the MVP.
  return write_register(k_reg_fifo_tx_base_addr, k_fifo_base_addr) &&
         write_register(k_reg_fifo_rx_base_addr, k_fifo_base_addr) &&
         write_register(k_reg_fifo_addr_ptr, k_fifo_base_addr) &&
         write_register(k_reg_dio_mapping1, k_dio0_default);
}

bool Sx1276Radio::set_mode_sleep() {
  return write_register(k_reg_op_mode, k_long_range_mode | k_mode_sleep);
}

bool Sx1276Radio::set_mode_standby() {
  return write_register(k_reg_op_mode, k_long_range_mode | k_mode_standby);
}

bool Sx1276Radio::set_mode_tx() {
  return write_register(k_reg_op_mode, k_long_range_mode | k_mode_tx);
}

bool Sx1276Radio::set_mode_rx_continuous() {
  return write_register(k_reg_op_mode, k_long_range_mode | k_mode_rx_continuous);
}

bool Sx1276Radio::write_fifo(const std::vector<std::uint8_t>& bytes) {
  for (const std::uint8_t value : bytes) {
    if (!write_register(k_reg_fifo, value)) {
      return false;
    }
  }
  return true;
}

bool Sx1276Radio::read_fifo(std::uint8_t length,
                            std::vector<std::uint8_t>& out_bytes) {
  out_bytes.clear();
  out_bytes.reserve(length);
  for (std::uint8_t i = 0U; i < length; ++i) {
    std::uint8_t value = 0U;
    if (!read_register(k_reg_fifo, value)) {
      return false;
    }
    out_bytes.push_back(value);
  }
  return true;
}

bool Sx1276Radio::read_irq_flags(std::uint8_t& out_flags) {
  return read_register(k_reg_irq_flags, out_flags);
}

void Sx1276Radio::on_dio0_rising_edge() {
  dio0_rising_edge_.store(true, std::memory_order_relaxed);
}

void Sx1276Radio::dio0_isr_trampoline(void* context) {
  auto* self = static_cast<Sx1276Radio*>(context);
  if (self != nullptr) {
    self->on_dio0_rising_edge();
  }
}

bool Sx1276Radio::write_register(std::uint8_t address, std::uint8_t value) {
  const std::vector<std::uint8_t> write_bytes{
      static_cast<std::uint8_t>(address | k_spi_write_mask),
      value,
  };
  std::vector<std::uint8_t> read_bytes;
  return spi_bus_.transfer(write_bytes, read_bytes);
}

bool Sx1276Radio::read_register(std::uint8_t address, std::uint8_t& out_value) {
  const std::vector<std::uint8_t> write_bytes{
      static_cast<std::uint8_t>(address & k_spi_read_mask),
      0x00U,
  };
  std::vector<std::uint8_t> read_bytes;
  if (!spi_bus_.transfer(write_bytes, read_bytes)) {
    return false;
  }
  if (read_bytes.size() < 2U) {
    return false;
  }
  out_value = read_bytes[1];
  return true;
}

}  // namespace radio
