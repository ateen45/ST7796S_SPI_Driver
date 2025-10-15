idf_component_register(
  SRCS "st7796s.c"
  INCLUDE_DIRS "include"
  REQUIRES esp_driver_spi esp_driver_gpio
)
