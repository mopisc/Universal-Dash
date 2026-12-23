idf_component_register(SRCS "app_main.c"
    INCLUDE_DIRS "."
    REQUIRES can_transport holley_protocol signals display board_waveshare_touch_lcd_7)
