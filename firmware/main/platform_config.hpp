#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

// PlatformPinsConfig lives in the composition root. It centralizes board-
// specific wiring choices without leaking them into the core.
struct PlatformPinsConfig {
  spi_host_device_t spi_host;
  int spi_mosi_pin;
  int spi_miso_pin;
  int spi_sclk_pin;
  int spi_cs_pin;
  int spi_clock_hz;
  int spi_mode;
  spi_dma_chan_t spi_dma_channel;
  int spi_max_transfer_sz;

  gpio_num_t reset_pin;
  gpio_num_t dio0_pin;
  gpio_pull_mode_t dio0_pull_mode;
  gpio_int_type_t dio0_interrupt_type;

  bool dio1_enabled;
  gpio_num_t dio1_pin;
  bool dio2_enabled;
  gpio_num_t dio2_pin;
};

// MVP reference mapping (ESP32-S3 SPI2 + SX1276 on EU868).
PlatformPinsConfig mvp_platform_pins_config();
