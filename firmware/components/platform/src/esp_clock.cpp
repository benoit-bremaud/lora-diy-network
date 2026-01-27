#include "hal/esp_clock.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace hal {

void EspClock::delay_ms(std::uint32_t milliseconds) {
  const TickType_t ticks = pdMS_TO_TICKS(milliseconds);
  vTaskDelay(ticks);
}

}  // namespace hal

