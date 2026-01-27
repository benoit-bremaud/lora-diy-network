#pragma once

namespace core::ports {

class ILogger {
 public:
  virtual ~ILogger() = default;

  virtual void info(const char* tag, const char* message) = 0;
  virtual void warn(const char* tag, const char* message) = 0;
  virtual void error(const char* tag, const char* message) = 0;
};

}  // namespace core::ports

