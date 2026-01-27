#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "core/app/p2p_service.hpp"
#include "core/app/tracing_radio.hpp"
#include "core/lora/frame.hpp"
#include "core/lora/radio_parameters.hpp"
#include "core/ports/ilogger.hpp"
#include "core/ports/iradio.hpp"

void run_sx1276_radio_tests();

namespace {

core::lora::RadioParameters eu868_test_radio_parameters() {
  return core::lora::RadioParameters{
      core::lora::Region::EU868,
      868100000U,
      125000U,
      7U,
      5U,  // 4/5
      14,
      0x34U,
  };
}

void test_eu868_defaults() {
  const auto params = eu868_test_radio_parameters();
  assert(params.region == core::lora::Region::EU868);
  assert(params.frequency_hz == 868100000U);
  assert(params.bandwidth_hz == 125000U);
  assert(params.spreading_factor == 7U);
  assert(params.coding_rate_denominator == 5U);
  assert(params.tx_power_dbm == 14);
  assert(params.sync_word == 0x34U);
}

void test_frame_roundtrip_and_crc() {
  const core::lora::Frame frame{
      0U,  // Version 0 means: use the supported default version.
      core::lora::FrameType::Ping,
      std::vector<std::uint8_t>{0x10U, 0x20U, 0x30U},
  };

  const auto encoded = core::lora::encode_frame(frame);
  assert(!encoded.empty());

  const auto decoded = core::lora::decode_frame(encoded);
  assert(decoded.status == core::lora::FrameDecodeStatus::Ok);
  assert(decoded.frame.version == 1U);
  assert(decoded.frame.type == core::lora::FrameType::Ping);
  assert(decoded.frame.payload.size() == 3U);
  assert(decoded.frame.payload[0] == 0x10U);
  assert(decoded.frame.payload[1] == 0x20U);
  assert(decoded.frame.payload[2] == 0x30U);

  auto corrupted = encoded;
  corrupted.back() ^= 0xFFU;
  const auto corrupted_result = core::lora::decode_frame(corrupted);
  assert(corrupted_result.status == core::lora::FrameDecodeStatus::CrcMismatch);
}

void test_radio_parameters_log_line() {
  const auto params = eu868_test_radio_parameters();
  const std::string line = core::lora::radio_parameters_to_string(params);

  assert(line.find("region=EU868") != std::string::npos);
  assert(line.find("freq=868100000Hz") != std::string::npos);
  assert(line.find("sf=7") != std::string::npos);
  assert(line.find("cr=4/5") != std::string::npos);
}

void test_decode_status_strings() {
  assert(std::string(core::lora::frame_decode_status_to_string(
             core::lora::FrameDecodeStatus::Ok)) == "Ok");
  assert(std::string(core::lora::frame_decode_status_to_string(
             core::lora::FrameDecodeStatus::CrcMismatch)) == "CrcMismatch");
}

class NullLogger final : public core::ports::ILogger {
 public:
  void info(const char*, const char*) override {}
  void warn(const char*, const char*) override {}
  void error(const char*, const char*) override {}
};

class CapturingLogger final : public core::ports::ILogger {
 public:
  std::vector<std::string> info_lines;
  std::vector<std::string> warn_lines;
  std::vector<std::string> error_lines;

  void info(const char* tag, const char* message) override {
    info_lines.emplace_back(std::string(tag) + ":" + message);
  }

  void warn(const char* tag, const char* message) override {
    warn_lines.emplace_back(std::string(tag) + ":" + message);
  }

  void error(const char* tag, const char* message) override {
    error_lines.emplace_back(std::string(tag) + ":" + message);
  }
};

class CapturingRadio final : public core::ports::IRadio {
 public:
  bool configured = false;
  bool send_result = true;
  core::lora::RadioParameters last_parameters{
      core::lora::Region::EU868, 0U, 0U, 0U, 0U, 0, 0U};
  std::vector<std::uint8_t> last_sent;
  std::vector<std::uint8_t> next_receive;

  bool configure(const core::lora::RadioParameters& parameters) override {
    configured = true;
    last_parameters = parameters;
    return true;
  }

  bool send(const std::vector<std::uint8_t>& bytes) override {
    last_sent = bytes;
    return send_result;
  }

  bool receive(std::vector<std::uint8_t>& out_bytes) override {
    if (next_receive.empty()) {
      return false;
    }
    out_bytes = next_receive;
    next_receive.clear();
    return true;
  }
};

void test_p2p_service_use_case() {
  CapturingRadio radio;
  NullLogger logger;
  core::app::LoRaP2PService service(radio, logger);

  const auto params = eu868_test_radio_parameters();
  const bool init_ok = service.initialize(params);
  assert(init_ok);
  assert(radio.configured);
  assert(radio.last_parameters.region == core::lora::Region::EU868);

  const bool send_ok = service.send_ping({0xAAU, 0xBBU});
  assert(send_ok);
  assert(!radio.last_sent.empty());

  const auto decoded_sent = core::lora::decode_frame(radio.last_sent);
  assert(decoded_sent.status == core::lora::FrameDecodeStatus::Ok);
  assert(decoded_sent.frame.type == core::lora::FrameType::Ping);
  assert(decoded_sent.frame.payload.size() == 2U);

  radio.next_receive = radio.last_sent;
  const auto receive_result = service.receive_once();
  assert(receive_result.status == core::lora::FrameDecodeStatus::Ok);
}

void test_tracing_radio_decorator() {
  CapturingRadio radio;
  CapturingLogger logger;
  core::app::RadioTraceConfig config{2U};
  core::app::TracingRadio tracing_radio(radio, logger, config);

  const auto params = eu868_test_radio_parameters();
  assert(tracing_radio.configure(params));

  const std::vector<std::uint8_t> payload{0xAAU, 0xBBU, 0xCCU};
  assert(tracing_radio.send(payload));

  radio.next_receive = {0x01U, 0x02U};
  std::vector<std::uint8_t> received;
  assert(tracing_radio.receive(received));
  assert(received.size() == 2U);

  bool saw_config = false;
  bool saw_tx = false;
  bool saw_rx = false;
  for (const auto& line : logger.info_lines) {
    if (line.find("configure ") != std::string::npos) {
      saw_config = true;
    }
    if (line.find("tx len=3") != std::string::npos) {
      saw_tx = true;
    }
    if (line.find("rx len=2") != std::string::npos) {
      saw_rx = true;
    }
  }
  assert(saw_config);
  assert(saw_tx);
  assert(saw_rx);
}

void test_p2p_stats_counters() {
  CapturingRadio radio;
  NullLogger logger;
  core::app::LoRaP2PService service(radio, logger);

  const auto params = eu868_test_radio_parameters();
  assert(service.initialize(params));

  auto stats = service.stats();
  assert(stats.tx_ok == 0U);
  assert(stats.tx_fail == 0U);
  assert(stats.rx_ok == 0U);
  assert(stats.rx_fail == 0U);

  assert(service.send_ping({0xAAU}));
  stats = service.stats();
  assert(stats.tx_ok == 1U);
  assert(stats.tx_fail == 0U);

  radio.send_result = false;
  assert(!service.send_ping({0xBBU}));
  stats = service.stats();
  assert(stats.tx_ok == 1U);
  assert(stats.tx_fail == 1U);

  radio.send_result = true;
  const core::lora::Frame frame{
      0U,
      core::lora::FrameType::Data,
      std::vector<std::uint8_t>{0x10U, 0x20U},
  };
  radio.next_receive = core::lora::encode_frame(frame);
  const auto ok_receive = service.receive_once();
  assert(ok_receive.status == core::lora::FrameDecodeStatus::Ok);
  stats = service.stats();
  assert(stats.rx_ok == 1U);
  assert(stats.rx_fail == 0U);

  auto corrupted = core::lora::encode_frame(frame);
  corrupted.back() ^= 0xFFU;
  radio.next_receive = corrupted;
  const auto bad_receive = service.receive_once();
  assert(bad_receive.status == core::lora::FrameDecodeStatus::CrcMismatch);
  stats = service.stats();
  assert(stats.rx_ok == 1U);
  assert(stats.rx_fail == 1U);
}

}  // namespace

int main() {
  test_eu868_defaults();
  test_frame_roundtrip_and_crc();
  test_radio_parameters_log_line();
  test_decode_status_strings();
  test_p2p_service_use_case();
  test_p2p_stats_counters();
  test_tracing_radio_decorator();
  run_sx1276_radio_tests();

  std::cout << "MVP host-side tests: OK\n";
  return 0;
}
