#pragma once

#include "core/lora/radio_parameters.hpp"

// Radio configuration belongs to the composition root. This keeps region- and
// product-specific defaults out of the core while preserving a simple MVP
// entry point.
core::lora::RadioParameters mvp_radio_parameters_config();

// Returns the currently selected profile name for logging purposes.
const char* mvp_profile_name();
