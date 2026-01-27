#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "core/app/p2p_service.hpp"
#include "core/lora/radio_parameters.hpp"
#include "hal/esp_clock.hpp"
#include "hal/esp_logger.hpp"
#include "hal/esp_gpio_interrupt_pin.hpp"
#include "hal/esp_gpio_pin.hpp"
#include "hal/esp_spi_bus.hpp"
#include "radio/sx1276_radio.hpp"

namespace {

constexpr std::uint32_t k_loop_step_ms = 50U;
constexpr std::uint32_t k_tx_period_ms = 5'000U;
constexpr std::size_t k_max_logged_payload_bytes = 16U;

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

  // MVP reference mapping (ESP32-S3 SPI2 + SX1276).
  constexpr int k_mosi_pin = 11;
  constexpr int k_sclk_pin = 12;
  constexpr int k_miso_pin = 13;
  constexpr int k_cs_pin = 10;
  constexpr gpio_num_t k_reset_pin = GPIO_NUM_33;
  constexpr gpio_num_t k_dio0_pin = GPIO_NUM_14;

  const hal::EspSpiBusConfig spi_config{
      SPI2_HOST,
      k_mosi_pin,
      k_miso_pin,
      k_sclk_pin,
      k_cs_pin,
      1'000'000,      // 1 MHz safe default for MVP bring-up.
      0,              // SPI mode 0.
      SPI_DMA_CH_AUTO,
      0,
  };

  hal::EspSpiBus spi_bus(spi_config);
  if (!spi_bus.is_ready()) {
    logger.error("MAIN", "SPI bus initialization failed");
    return;
  }

  hal::EspGpioPin reset_pin({k_reset_pin, true});
  const hal::EspGpioInterruptPinConfig dio0_config{
      k_dio0_pin,
      GPIO_FLOATING,
  };
  hal::EspGpioInterruptPin dio0_pin(dio0_config);
  radio::Sx1276Radio radio(spi_bus, reset_pin, dio0_pin, clock);
  core::app::LoRaP2PService service(radio, logger);

  logger.info("MAIN", "LoRa MVP boot (EU868 default profile, SX1276 shell)");

  const auto parameters = core::lora::eu868_default_radio_parameters();
  if (!service.initialize(parameters)) {
    logger.error("MAIN", "MVP initialization failed");
    return;
  }

  logger.info("MAIN", "Sending MVP ping via SX1276 shell");
  if (!service.send_ping({0x4DU, 0x56U, 0x50U})) {  // "MVP"
    logger.error("MAIN", "MVP send failed");
    return;
  }

  logger.info("MAIN", "Entering MVP demo loop (TX periodic + RX polling)");

  std::uint32_t elapsed_since_tx_ms = 0U;
  std::uint32_t tx_counter = 1U;  // We already sent one frame above.

  while (true) {
    const auto receive_result = service.receive_once();
    if (receive_result.status == core::lora::FrameDecodeStatus::Ok) {
      const std::string payload_hex =
          to_hex_preview(receive_result.frame.payload);
      logger.info("RX", "Frame decoded successfully");
      logger.info("RX", frame_type_to_string(receive_result.frame.type));
      logger.info("RX", payload_hex.c_str());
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

    clock.delay_ms(k_loop_step_ms);
    elapsed_since_tx_ms += k_loop_step_ms;
  }
}
