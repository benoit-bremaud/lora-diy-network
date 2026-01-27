#include "platform_config.hpp"

#include <cstdint>

#include "sdkconfig.h"

#ifndef CONFIG_LORA_SPI_MOSI_PIN
#define CONFIG_LORA_SPI_MOSI_PIN 11
#endif
#ifndef CONFIG_LORA_SPI_MISO_PIN
#define CONFIG_LORA_SPI_MISO_PIN 13
#endif
#ifndef CONFIG_LORA_SPI_SCLK_PIN
#define CONFIG_LORA_SPI_SCLK_PIN 12
#endif
#ifndef CONFIG_LORA_SPI_CS_PIN
#define CONFIG_LORA_SPI_CS_PIN 10
#endif
#ifndef CONFIG_LORA_RESET_PIN
#define CONFIG_LORA_RESET_PIN 33
#endif
#ifndef CONFIG_LORA_DIO0_PIN
#define CONFIG_LORA_DIO0_PIN 14
#endif

namespace {

gpio_pull_mode_t map_dio0_pull_mode() {
#if CONFIG_LORA_DIO0_PULL_FLOATING
  return GPIO_FLOATING;
#elif CONFIG_LORA_DIO0_PULL_UP
  return GPIO_PULLUP_ONLY;
#elif CONFIG_LORA_DIO0_PULL_DOWN
  return GPIO_PULLDOWN_ONLY;
#else
  return GPIO_FLOATING;
#endif
}

spi_host_device_t map_spi_host() {
#if CONFIG_LORA_SPI_HOST_SPI3
  return SPI3_HOST;
#else
  return SPI2_HOST;
#endif
}

}  // namespace

PlatformPinsConfig mvp_platform_pins_config() {
  // Keep these defaults explicit and centralized so they can be overridden
  // later without changing any core or driver logic.
  return PlatformPinsConfig{
      map_spi_host(),
      static_cast<int>(CONFIG_LORA_SPI_MOSI_PIN),
      static_cast<int>(CONFIG_LORA_SPI_MISO_PIN),
      static_cast<int>(CONFIG_LORA_SPI_SCLK_PIN),
      static_cast<int>(CONFIG_LORA_SPI_CS_PIN),
      1'000'000,  // 1 MHz safe default for MVP bring-up
      0,          // SPI mode 0
      SPI_DMA_CH_AUTO,
      0,
      static_cast<gpio_num_t>(CONFIG_LORA_RESET_PIN),
      static_cast<gpio_num_t>(CONFIG_LORA_DIO0_PIN),
      map_dio0_pull_mode(),
  };
}
