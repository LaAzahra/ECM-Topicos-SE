idf_component_register(
    SRCS
        "main.c"
        "pcm_state.c"
        "motor_model.c"
        "motor_task.c"
        # "twai_app.c"     # Pessoa C: descomente ao integrar o CAN
        # "i2c_hw.c"       # Pessoa C: descomente ao integrar o OLED
    INCLUDE_DIRS "."
)
