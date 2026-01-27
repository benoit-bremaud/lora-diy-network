idf_component_register(
  SRCS
    "main.cpp"
    "platform_config.cpp"
    "radio_config.cpp"
  INCLUDE_DIRS "."
  REQUIRES core platform radio
)

execute_process(
  COMMAND git rev-parse --short=8 HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE GIT_SHA
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET
)

if(NOT GIT_SHA)
  set(GIT_SHA "unknown")
endif()

set(COMPILE_TIME "$ENV{SOURCE_DATE_EPOCH}")
if(COMPILE_TIME STREQUAL "")
  string(TIMESTAMP COMPILE_TIME "%Y-%m-%dT%H:%M:%SZ" UTC)
else()
  string(TIMESTAMP COMPILE_TIME "%Y-%m-%dT%H:%M:%SZ" UTC ${COMPILE_TIME})
endif()

target_compile_definitions(${COMPONENT_LIB} PRIVATE
  LORA_BUILD_GIT_SHA="${GIT_SHA}"
  LORA_BUILD_TIME="${COMPILE_TIME}"
)
