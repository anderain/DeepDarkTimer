# Platform shell: ESP32-S3 HAL + the portable app layer.
set(APP_DIR "${CMAKE_CURRENT_LIST_DIR}/../../app")

idf_component_register(
    SRCS "main.c" "hal_esp.c" "hal_storage.c" "touch.c" "msg/msg.c"
         "${APP_DIR}/gfx.c"
         "${APP_DIR}/fusion_text.c"
         "${APP_DIR}/ddb.c"
         "${APP_DIR}/ddt_cfg.c"
         "${APP_DIR}/i18n.c"
         "${APP_DIR}/app_main.c"
    INCLUDE_DIRS "." "msg" "${APP_DIR}"
    REQUIRES driver esp_timer esp_lcd esp_driver_i2c esp_driver_ledc
             esp_driver_gpio esp_driver_sdspi esp_driver_sdmmc fatfs
)
