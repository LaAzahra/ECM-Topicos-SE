idf_component_register(
    SRCS
        "main.c"
        "pcm_state.c"
        "motor_model.c"
        "motor_task.c"
        "inputs_task.c"
        "adc_entradas.c"
        "botoes.c"
        "encoder.c"
        "leds.c"
        "buzzer.c"
        "display.c"
        "ssd1306.c"
        "outputs_task.c"
        "can_frames.c"
        "twai_app.c"
        "bluetooth_app.c"
    INCLUDE_DIRS "."
    REQUIRES driver esp_adc esp_driver_gpio esp_driver_uart bt nvs_flash
)
