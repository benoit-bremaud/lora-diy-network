#pragma once

#include "core/ports/ilogger.hpp"

namespace hal {

// ESP-IDF adapter for the core logging port.
class EspIdfLogger final : public core::ports::ILogger {
 public:
  explicit EspIdfLogger(const char* default_tag);

  void info(const char* tag, const char* message) override;
  void warn(const char* tag, const char* message) override;
  void error(const char* tag, const char* message) override;

 private:
  const char* resolve_tag(const char* tag) const;

  const char* default_tag_;
};

}  // namespace hal

