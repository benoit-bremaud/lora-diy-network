#include "platform_config.hpp"

PlatformPinsConfig mvp_platform_pins_config() {
  // Keep these defaults explicit and centralized so they can be overridden
  // later without changing any core or driver logic.
  return PlatformPinsConfig{
      SPI2_HOST,
      11,         // MOSI
      13,         // MISO
      12,         // SCLK
      10,         // CS / NSS
      1'000'000,  // 1 MHz safe default for MVP bring-up
      0,          // SPI mode 0
      SPI_DMA_CH_AUTO,
      0,
      GPIO_NUM_33,  // RESET
      GPIO_NUM_14,  // DIO0
      GPIO_FLOATING,
  };
}

