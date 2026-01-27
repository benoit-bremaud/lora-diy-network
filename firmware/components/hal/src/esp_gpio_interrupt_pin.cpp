#include "hal/esp_gpio_interrupt_pin.hpp"

#include "esp_attr.h"
#include "esp_err.h"
#include "esp_intr_alloc.h"

namespace hal {
namespace {

bool isr_service_ready() {
  const esp_err_t err = gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);
  return err == ESP_OK || err == ESP_ERR_INVALID_STATE;
}

}  // namespace

EspGpioInterruptPin::EspGpioInterruptPin(const EspGpioInterruptPinConfig& config)
    : pin_(config.pin) {
  gpio_reset_pin(pin_);
  gpio_set_direction(pin_, GPIO_MODE_INPUT);
  gpio_set_pull_mode(pin_, config.pull_mode);
  gpio_set_intr_type(pin_, GPIO_INTR_DISABLE);
}

bool EspGpioInterruptPin::register_rising_edge_isr(GpioIsrCallback callback,
                                                   void* context) {
  callback_ = callback;
  context_ = context;

  if (callback_ == nullptr) {
    return false;
  }
  if (!ensure_isr_service()) {
    return false;
  }

  gpio_set_intr_type(pin_, GPIO_INTR_POSEDGE);
  const esp_err_t err = gpio_isr_handler_add(pin_, &EspGpioInterruptPin::isr_handler,
                                             this);
  return err == ESP_OK;
}

gpio_num_t EspGpioInterruptPin::pin() const { return pin_; }

void IRAM_ATTR EspGpioInterruptPin::isr_handler(void* arg) {
  auto* self = static_cast<EspGpioInterruptPin*>(arg);
  if (self->callback_ != nullptr) {
    self->callback_(self->context_);
  }
}

bool EspGpioInterruptPin::ensure_isr_service() { return isr_service_ready(); }

}  // namespace hal
