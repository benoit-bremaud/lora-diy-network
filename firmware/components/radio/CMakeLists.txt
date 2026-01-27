idf_component_register(
  SRCS
    "src/radio_stub.cpp"
    "src/sx1276_radio.cpp"
  INCLUDE_DIRS
    "include"
  REQUIRES
    core platform
)
