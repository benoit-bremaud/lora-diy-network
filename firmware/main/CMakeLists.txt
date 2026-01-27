idf_component_register(
  SRCS
    "main.cpp"
    "platform_config.cpp"
    "radio_config.cpp"
  INCLUDE_DIRS "."
  REQUIRES core platform radio
)
