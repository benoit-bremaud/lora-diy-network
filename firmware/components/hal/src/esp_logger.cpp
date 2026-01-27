#include "hal/esp_logger.hpp"

#include "esp_log.h"

namespace hal {
namespace {

constexpr const char* k_fallback_tag = "APP";

const char* safe_tag(const char* tag) {
  if (tag == nullptr || tag[0] == '\0') {
    return k_fallback_tag;
  }
  return tag;
}

}  // namespace

EspIdfLogger::EspIdfLogger(const char* default_tag)
    : default_tag_(safe_tag(default_tag)) {}

const char* EspIdfLogger::resolve_tag(const char* tag) const {
  if (tag == nullptr || tag[0] == '\0') {
    return default_tag_;
  }
  return tag;
}

void EspIdfLogger::info(const char* tag, const char* message) {
  ESP_LOGI(resolve_tag(tag), "%s", message);
}

void EspIdfLogger::warn(const char* tag, const char* message) {
  ESP_LOGW(resolve_tag(tag), "%s", message);
}

void EspIdfLogger::error(const char* tag, const char* message) {
  ESP_LOGE(resolve_tag(tag), "%s", message);
}

}  // namespace hal

