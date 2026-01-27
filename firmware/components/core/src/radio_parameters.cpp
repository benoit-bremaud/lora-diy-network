#include "core/lora/radio_parameters.hpp"

namespace core::lora {

RadioParameters eu868_default_radio_parameters() {
  return RadioParameters{
      Region::EU868,
      868100000U,
      125000U,
      7U,
      5U,  // 4/5
      14,
      0x34U,
  };
}

}  // namespace core::lora
