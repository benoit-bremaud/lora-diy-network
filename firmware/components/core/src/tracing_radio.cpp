#include "core/app/tracing_radio.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <string>

namespace core::app {
namespace {

std::string hex_preview(const std::vector<std::uint8_t>& bytes,
                        std::size_t max_preview_bytes) {
  if (bytes.empty() || max_preview_bytes == 0U) {
    return {};
  }

  const std::size_t preview_size =
      std::min(bytes.size(), max_preview_bytes);
  std::string out;
  out.reserve(preview_size * 3U);

  std::array<char, 4> buffer{};
  for (std::size_t i = 0; i < preview_size; ++i) {
    const int written =
        std::snprintf(buffer.data(), buffer.size(), "%02X", bytes[i]);
    if (written > 0) {
      out.append(buffer.data(), static_cast<std::size_t>(written));
    }
    if (i + 1U < preview_size) {
      out.push_back(' ');
    }
  }

  if (bytes.size() > preview_size) {
    out.append(" ...");
  }

  return out;
}

}  // namespace

TracingRadio::TracingRadio(core::ports::IRadio& radio,
                           core::ports::ILogger& logger,
                           RadioTraceConfig config)
    : radio_(radio), logger_(logger), config_(config) {}

bool TracingRadio::configure(const core::lora::RadioParameters& parameters) {
  const std::string params_line =
      core::lora::radio_parameters_to_string(parameters);
  const std::string line = std::string("configure ") + params_line;
  logger_.info("RADIO", line.c_str());
  const bool ok = radio_.configure(parameters);
  logger_.info("RADIO", ok ? "configure ok" : "configure failed");
  return ok;
}

bool TracingRadio::send(const std::vector<std::uint8_t>& bytes) {
  std::string line = std::string("tx len=") + std::to_string(bytes.size());
  const std::string preview = hex_preview(bytes, config_.max_preview_bytes);
  if (!preview.empty()) {
    line += " data=";
    line += preview;
  }
  logger_.info("RADIO", line.c_str());
  const bool ok = radio_.send(bytes);
  logger_.info("RADIO", ok ? "tx ok" : "tx failed");
  return ok;
}

bool TracingRadio::receive(std::vector<std::uint8_t>& out_bytes) {
  const bool ok = radio_.receive(out_bytes);
  if (ok && !out_bytes.empty()) {
    std::string line =
        std::string("rx len=") + std::to_string(out_bytes.size());
    const std::string preview =
        hex_preview(out_bytes, config_.max_preview_bytes);
    if (!preview.empty()) {
      line += " data=";
      line += preview;
    }
    logger_.info("RADIO", line.c_str());
  }
  return ok;
}

}  // namespace core::app
