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
#ifndef CONFIG_LORA_DIO1_ENABLED
#define CONFIG_LORA_DIO1_ENABLED 0
#endif
#ifndef CONFIG_LORA_DIO1_PIN
#define CONFIG_LORA_DIO1_PIN 26
#endif
#ifndef CONFIG_LORA_DIO2_ENABLED
#define CONFIG_LORA_DIO2_ENABLED 0
#endif
#ifndef CONFIG_LORA_DIO2_PIN
#define CONFIG_LORA_DIO2_PIN 27
#endif
#ifndef CONFIG_LORA_SPI_CLOCK_HZ
#define CONFIG_LORA_SPI_CLOCK_HZ 1000000
#endif
#ifndef CONFIG_LORA_SPI_MODE
#define CONFIG_LORA_SPI_MODE 0
#endif
#ifndef CONFIG_LORA_SPI_MAX_TRANSFER
#define CONFIG_LORA_SPI_MAX_TRANSFER 0
#endif

namespace {

spi_dma_chan_t map_spi_dma_channel() {
#if CONFIG_LORA_SPI_DMA_DISABLED
  return SPI_DMA_DISABLED;
#else
  return SPI_DMA_CH_AUTO;
#endif
}

gpio_int_type_t map_dio0_interrupt_type() {
#if CONFIG_LORA_DIO0_IRQ_FALLING
  return GPIO_INTR_NEGEDGE;
#elif CONFIG_LORA_DIO0_IRQ_ANY
  return GPIO_INTR_ANYEDGE;
#else
  return GPIO_INTR_POSEDGE;
#endif
}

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
      static_cast<int>(CONFIG_LORA_SPI_CLOCK_HZ),
      static_cast<int>(CONFIG_LORA_SPI_MODE),
      map_spi_dma_channel(),
      static_cast<int>(CONFIG_LORA_SPI_MAX_TRANSFER),
      static_cast<gpio_num_t>(CONFIG_LORA_RESET_PIN),
      static_cast<gpio_num_t>(CONFIG_LORA_DIO0_PIN),
      map_dio0_pull_mode(),
      map_dio0_interrupt_type(),
      static_cast<bool>(CONFIG_LORA_DIO1_ENABLED),
      static_cast<gpio_num_t>(CONFIG_LORA_DIO1_PIN),
      static_cast<bool>(CONFIG_LORA_DIO2_ENABLED),
      static_cast<gpio_num_t>(CONFIG_LORA_DIO2_PIN),
  };
}
