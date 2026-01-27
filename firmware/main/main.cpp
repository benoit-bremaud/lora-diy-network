#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "sdkconfig.h"
#include "esp_idf_version.h"

#ifndef LORA_BUILD_GIT_SHA
#define LORA_BUILD_GIT_SHA "unknown"
#endif
#ifndef LORA_BUILD_TIME
#define LORA_BUILD_TIME "unknown"
#endif
#ifndef IDF_VER
#define IDF_VER "unknown"
#endif

#include "core/app/p2p_service.hpp"
#include "core/app/tracing_radio.hpp"
#include "core/lora/radio_parameters.hpp"
#include "hal/esp_clock.hpp"
#include "hal/esp_logger.hpp"
#include "hal/esp_gpio_interrupt_pin.hpp"
#include "hal/esp_gpio_pin.hpp"
#include "hal/esp_spi_bus.hpp"
#include "radio/sx1276_radio.hpp"
#include "platform_config.hpp"
#include "radio_config.hpp"

namespace {

constexpr std::uint32_t k_loop_step_ms = 50U;
constexpr std::uint32_t k_tx_period_ms = 5'000U;
constexpr std::size_t k_max_logged_payload_bytes =
    static_cast<std::size_t>(CONFIG_LORA_TRACE_MAX_PREVIEW_BYTES);

const char* spi_host_to_string(spi_host_device_t host) {
  switch (host) {
    case SPI2_HOST:
      return "SPI2_HOST";
    case SPI3_HOST:
      return "SPI3_HOST";
    default:
      return "SPI_HOST_UNKNOWN";
  }
}

const char* dma_channel_to_string(spi_dma_chan_t channel) {
  switch (channel) {
    case SPI_DMA_DISABLED:
      return "disabled";
    case SPI_DMA_CH_AUTO:
      return "auto";
    default:
      return "unknown";
  }
}

const char* pull_mode_to_string(gpio_pull_mode_t mode) {
  switch (mode) {
    case GPIO_FLOATING:
      return "floating";
    case GPIO_PULLUP_ONLY:
      return "pullup";
    case GPIO_PULLDOWN_ONLY:
      return "pulldown";
    default:
      return "unknown";
  }
}

const char* interrupt_type_to_string(gpio_int_type_t type) {
  switch (type) {
    case GPIO_INTR_POSEDGE:
      return "rising";
    case GPIO_INTR_NEGEDGE:
      return "falling";
    case GPIO_INTR_ANYEDGE:
      return "any";
    default:
      return "unknown";
  }
}

const char* op_mode_bits_to_string(std::uint8_t op_mode) {
  switch (op_mode & 0x07U) {
    case 0x00U:
      return "sleep";
    case 0x01U:
      return "standby";
    case 0x03U:
      return "tx";
    case 0x05U:
      return "rx_continuous";
    default:
      return "unknown";
  }
}

std::string format_rx_metrics(const radio::Sx1276RxMetrics& metrics) {
  if (!metrics.valid) {
    return "metrics=unavailable";
  }
  const int snr_q4 = metrics.snr_q4;
  const int snr_abs_q4 = snr_q4 < 0 ? -snr_q4 : snr_q4;
  const int snr_int = snr_abs_q4 / 4;
  const int snr_frac = (snr_abs_q4 % 4) * 25;
  const char* snr_sign = snr_q4 < 0 ? "-" : "";

  std::array<char, 160> buffer{};
  const int written = std::snprintf(
      buffer.data(),
      buffer.size(),
      "metrics rssi=%ddBm snr=%s%d.%02ddB raw_rssi=0x%02X raw_snr=0x%02X",
      static_cast<int>(metrics.rssi_dbm),
      snr_sign,
      snr_int,
      snr_frac,
      static_cast<unsigned int>(metrics.rssi_raw),
      static_cast<unsigned int>(static_cast<std::uint8_t>(metrics.snr_raw)));
  if (written <= 0) {
    return "metrics=<format_error>";
  }
  const std::size_t length =
      static_cast<std::size_t>(written) < buffer.size()
          ? static_cast<std::size_t>(written)
          : buffer.size() - 1U;
  return std::string(buffer.data(), length);
}

std::string format_spi_config(const PlatformPinsConfig& pins) {
  std::array<char, 192> buffer{};
  const int written = std::snprintf(
      buffer.data(),
      buffer.size(),
      "SPI host=%s mosi=%d miso=%d sclk=%d cs=%d clk=%dHz mode=%d dma=%s max=%d",
      spi_host_to_string(pins.spi_host),
      pins.spi_mosi_pin,
      pins.spi_miso_pin,
      pins.spi_sclk_pin,
      pins.spi_cs_pin,
      pins.spi_clock_hz,
      pins.spi_mode,
      dma_channel_to_string(pins.spi_dma_channel),
      pins.spi_max_transfer_sz);
  if (written <= 0) {
    return "SPI config=<format_error>";
  }
  const std::size_t length =
      static_cast<std::size_t>(written) < buffer.size()
          ? static_cast<std::size_t>(written)
          : buffer.size() - 1U;
  return std::string(buffer.data(), length);
}

std::string format_radio_diag(const radio::Sx1276Diagnostics& diag) {
  std::array<char, 128> buffer{};
  const char* lora_mode = (diag.op_mode & 0x80U) != 0U ? "lora" : "fsk";
  const char* op_mode = op_mode_bits_to_string(diag.op_mode);
  const int written = std::snprintf(
      buffer.data(),
      buffer.size(),
      "diag version=0x%02X op_mode=0x%02X (%s %s) irq=0x%02X",
      static_cast<unsigned int>(diag.version),
      static_cast<unsigned int>(diag.op_mode),
      lora_mode,
      op_mode,
      static_cast<unsigned int>(diag.irq_flags));
  if (written <= 0) {
    return "diag=<format_error>";
  }
  const std::size_t length =
      static_cast<std::size_t>(written) < buffer.size()
          ? static_cast<std::size_t>(written)
          : buffer.size() - 1U;
  return std::string(buffer.data(), length);
}

std::string format_stats_line(const core::app::P2PStats& stats) {
  std::array<char, 128> buffer{};
  const int written = std::snprintf(
      buffer.data(),
      buffer.size(),
      "stats=tx_ok=%lu tx_fail=%lu rx_ok=%lu rx_fail=%lu",
      static_cast<unsigned long>(stats.tx_ok),
      static_cast<unsigned long>(stats.tx_fail),
      static_cast<unsigned long>(stats.rx_ok),
      static_cast<unsigned long>(stats.rx_fail));
  if (written <= 0) {
    return "stats=<format_error>";
  }
  const std::size_t length =
      static_cast<std::size_t>(written) < buffer.size()
          ? static_cast<std::size_t>(written)
          : buffer.size() - 1U;
  return std::string(buffer.data(), length);
}

bool stats_equal(const core::app::P2PStats& left,
                 const core::app::P2PStats& right) {
  return left.tx_ok == right.tx_ok && left.tx_fail == right.tx_fail &&
         left.rx_ok == right.rx_ok && left.rx_fail == right.rx_fail;
}

std::string format_gpio_config(const PlatformPinsConfig& pins) {
  std::array<char, 192> buffer{};
  const int written = std::snprintf(
      buffer.data(),
      buffer.size(),
      "GPIO reset=%d dio0=%d dio0_pull=%s dio0_irq=%s dio1=%d (%s) dio2=%d (%s)",
      static_cast<int>(pins.reset_pin),
      static_cast<int>(pins.dio0_pin),
      pull_mode_to_string(pins.dio0_pull_mode),
      interrupt_type_to_string(pins.dio0_interrupt_type),
      static_cast<int>(pins.dio1_pin),
      pins.dio1_enabled ? "enabled" : "disabled",
      static_cast<int>(pins.dio2_pin),
      pins.dio2_enabled ? "enabled" : "disabled");
  if (written <= 0) {
    return "GPIO config=<format_error>";
  }
  const std::size_t length =
      static_cast<std::size_t>(written) < buffer.size()
          ? static_cast<std::size_t>(written)
          : buffer.size() - 1U;
  return std::string(buffer.data(), length);
}

const char* frame_type_to_string(core::lora::FrameType type) {
  switch (type) {
    case core::lora::FrameType::Ping:
      return "Ping";
    case core::lora::FrameType::Data:
      return "Data";
    default:
      return "Unknown";
  }
}

std::string to_hex_preview(const std::vector<std::uint8_t>& bytes) {
  if (bytes.empty()) {
    return "<empty>";
  }
  if (k_max_logged_payload_bytes == 0U) {
    return "<preview disabled>";
  }

  const std::size_t preview_size =
      bytes.size() < k_max_logged_payload_bytes ? bytes.size()
                                                : k_max_logged_payload_bytes;

  std::string out;
  out.reserve(preview_size * 3U);

  std::array<char, 4> buffer{};
  for (std::size_t i = 0; i < preview_size; ++i) {
    const int written =
        std::snprintf(buffer.data(), buffer.size(), "%02X", bytes[i]);
    if (written > 0) {
      out.append(buffer.data(), static_cast<std::size_t>(written));
    }
    if (i + 1U < preview_size) {
      out.push_back(' ');
    }
  }

  if (bytes.size() > preview_size) {
    out.append(" ...");
  }

  return out;
}

}  // namespace

extern "C" void app_main(void) {
  hal::EspIdfLogger logger("MAIN");
  hal::EspClock clock;

  const PlatformPinsConfig pins = mvp_platform_pins_config();
  const std::string spi_config_line = format_spi_config(pins);
  const std::string gpio_config_line = format_gpio_config(pins);

  const hal::EspSpiBusConfig spi_config{
      pins.spi_host,
      pins.spi_mosi_pin,
      pins.spi_miso_pin,
      pins.spi_sclk_pin,
      pins.spi_cs_pin,
      pins.spi_clock_hz,
      pins.spi_mode,
      pins.spi_dma_channel,
      pins.spi_max_transfer_sz,
  };

  hal::EspSpiBus spi_bus(spi_config);
  if (!spi_bus.is_ready()) {
    logger.error("MAIN", "SPI bus initialization failed");
    return;
  }

  hal::EspGpioPin reset_pin({pins.reset_pin, true});
  const hal::EspGpioInterruptPinConfig dio0_config{
      pins.dio0_pin,
      pins.dio0_pull_mode,
      pins.dio0_interrupt_type,
  };
  hal::EspGpioInterruptPin dio0_pin(dio0_config);
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);
#if CONFIG_LORA_TRACE_RADIO
  const core::app::RadioTraceConfig trace_config{
      static_cast<std::size_t>(CONFIG_LORA_TRACE_MAX_PREVIEW_BYTES)};
  core::app::TracingRadio tracing_radio(radio, logger, trace_config);
  core::ports::IRadio& active_radio = tracing_radio;
#else
  core::ports::IRadio& active_radio = radio;
#endif
  core::app::LoRaP2PService service(active_radio, logger);

  logger.info("MAIN", "LoRa MVP boot (SX1276 shell)");
  const std::string profile_line =
      std::string("profile=") + mvp_profile_name();
  const std::string trace_line =
      std::string("trace=") + (CONFIG_LORA_TRACE_RADIO ? "on" : "off") +
      " preview=" + std::to_string(CONFIG_LORA_TRACE_MAX_PREVIEW_BYTES);
  const std::string metrics_cfg_line =
      std::string("rx_metrics=") +
      (CONFIG_LORA_LOG_RX_METRICS ? "on" : "off");
  logger.info("CFG", profile_line.c_str());
  logger.info("CFG", trace_line.c_str());
  logger.info("CFG", metrics_cfg_line.c_str());
  logger.info("CFG", spi_config_line.c_str());
  logger.info("CFG", gpio_config_line.c_str());

  const auto parameters = mvp_radio_parameters_config();
  const std::string radio_config_line =
      core::lora::radio_parameters_to_string(parameters);
  logger.info("CFG", radio_config_line.c_str());
  const std::string stats_line = format_stats_line(service.stats());
  logger.info("CFG", stats_line.c_str());
  const std::string build_line =
      std::string("BUILD=") + LORA_BUILD_GIT_SHA + " " + LORA_BUILD_TIME;
  const std::string idf_line = std::string("IDF=") + IDF_VER;
  logger.info("CFG", build_line.c_str());
  logger.info("CFG", idf_line.c_str());
  const std::string summary_line =
      std::string("SUMMARY=") + build_line + " | " + profile_line + " | " +
      trace_line + " | " + metrics_cfg_line + " | " + stats_line + " | " +
      radio_config_line + " | " + spi_config_line + " | " + gpio_config_line;
  logger.info("CFG", summary_line.c_str());
  if (!service.initialize(parameters)) {
    const auto error = radio.last_error();
    if (error == radio::Sx1276Error::UnsupportedBandwidth) {
      const std::string line =
          std::string("SX1276 unsupported bandwidth hz=") +
          std::to_string(parameters.bandwidth_hz);
      logger.error("CFG", line.c_str());
    } else if (error == radio::Sx1276Error::UnsupportedCodingRate) {
      const std::string line =
          std::string("SX1276 unsupported coding rate denom=") +
          std::to_string(parameters.coding_rate_denominator);
      logger.error("CFG", line.c_str());
    }
    logger.error("MAIN", "MVP initialization failed");
    return;
  }

  radio::Sx1276Diagnostics diagnostics{};
  if (radio.read_diagnostics(diagnostics)) {
    const std::string diag_line = format_radio_diag(diagnostics);
    logger.info("CFG", diag_line.c_str());
  } else {
    logger.warn("CFG", "radio diagnostics unavailable");
  }

  logger.info("MAIN", "Sending MVP ping via SX1276 shell");
  if (!service.send_ping({0x4DU, 0x56U, 0x50U})) {  // "MVP"
    logger.error("MAIN", "MVP send failed");
    return;
  }

  logger.info("MAIN", "Entering MVP demo loop (TX periodic + RX polling)");

  std::uint32_t elapsed_since_tx_ms = 0U;
  std::uint32_t tx_counter = 1U;  // We already sent one frame above.
  core::app::P2PStats last_stats = service.stats();

  while (true) {
    const auto receive_result = service.receive_once();
    if (receive_result.status == core::lora::FrameDecodeStatus::Ok) {
      const std::string payload_hex =
          to_hex_preview(receive_result.frame.payload);
      logger.info("RX", "Frame decoded successfully");
      logger.info("RX", frame_type_to_string(receive_result.frame.type));
      logger.info("RX", payload_hex.c_str());
#if CONFIG_LORA_LOG_RX_METRICS
      const auto metrics = radio.last_rx_metrics();
      const std::string metrics_line = format_rx_metrics(metrics);
      logger.info("RX", metrics_line.c_str());
#endif
    }

    if (elapsed_since_tx_ms >= k_tx_period_ms) {
      // Periodic ping with a tiny counter in payload for visibility.
      const std::vector<std::uint8_t> payload{
          0x4DU, 0x56U, 0x50U, static_cast<std::uint8_t>(tx_counter & 0xFFU)};
      if (service.send_ping(payload)) {
        ++tx_counter;
        elapsed_since_tx_ms = 0U;
        logger.info("TX", "Periodic ping sent");
      } else {
        logger.warn("TX", "Periodic ping send failed");
      }
    }

    const auto stats = service.stats();
    if (!stats_equal(stats, last_stats)) {
      const std::string updated_stats = format_stats_line(stats);
      logger.info("STATS", updated_stats.c_str());
      last_stats = stats;
    }

    clock.delay_ms(k_loop_step_ms);
    elapsed_since_tx_ms += k_loop_step_ms;
  }
}
