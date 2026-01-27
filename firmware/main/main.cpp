#include <cstdint>
#include <vector>

#include "core/app/p2p_service.hpp"
#include "core/lora/radio_parameters.hpp"
#include "hal/esp_clock.hpp"
#include "hal/esp_logger.hpp"
#include "hal/esp_gpio_interrupt_pin.hpp"
#include "hal/esp_gpio_pin.hpp"
#include "hal/esp_spi_bus.hpp"
#include "radio/sx1276_radio.hpp"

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
  hal::EspGpioInterruptPin dio0_pin(
      {k_dio0_pin, GPIO_PULLUP_DISABLE});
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

  logger.warn("MAIN", "SX1276 RX path requires DIO0 IRQ events on hardware");
}
