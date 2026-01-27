#pragma once

#include <cstdint>
#include <vector>

#include "core/lora/radio_parameters.hpp"
#include "core/ports/iradio.hpp"

namespace radio {

// Infrastructure stub for the radio port.
// This is intentionally simple and deterministic for early MVP wiring.
class RadioStub final : public core::ports::IRadio {
 public:
  bool configure(const core::lora::RadioParameters& parameters) override;
  bool send(const std::vector<std::uint8_t>& bytes) override;
  bool receive(std::vector<std::uint8_t>& out_bytes) override;

  void queue_receive(const std::vector<std::uint8_t>& bytes);

  bool is_configured() const;
  const core::lora::RadioParameters& last_parameters() const;
  const std::vector<std::uint8_t>& last_sent() const;

 private:
  bool configured_ = false;
  core::lora::RadioParameters last_parameters_{
      core::lora::Region::EU868, 0U, 0U, 0U, 0U, 0, 0U};
  std::vector<std::uint8_t> last_sent_;
  std::vector<std::uint8_t> next_receive_;
};

}  // namespace radio

