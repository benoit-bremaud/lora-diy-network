#include "radio/radio_stub.hpp"

namespace radio {

bool RadioStub::configure(const core::lora::RadioParameters& parameters) {
  configured_ = true;
  last_parameters_ = parameters;
  return true;
}

bool RadioStub::send(const std::vector<std::uint8_t>& bytes) {
  if (!configured_) {
    return false;
  }
  last_sent_ = bytes;
  return true;
}

bool RadioStub::receive(std::vector<std::uint8_t>& out_bytes) {
  if (!configured_ || next_receive_.empty()) {
    return false;
  }
  out_bytes = next_receive_;
  next_receive_.clear();
  return true;
}

void RadioStub::queue_receive(const std::vector<std::uint8_t>& bytes) {
  next_receive_ = bytes;
}

bool RadioStub::is_configured() const { return configured_; }

const core::lora::RadioParameters& RadioStub::last_parameters() const {
  return last_parameters_;
}

const std::vector<std::uint8_t>& RadioStub::last_sent() const {
  return last_sent_;
}

}  // namespace radio

