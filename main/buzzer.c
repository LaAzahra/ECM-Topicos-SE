#include "buzzer.h"

#include "config.h"
#include "driver/gpio.h"

void buzzer_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << PIN_BUZZER,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&cfg);
    gpio_set_level(PIN_BUZZER, 0);
}

void buzzer_update(bool alarm)
{
    static uint32_t phase = 0;

    if (!alarm) {
        phase = 0;
        gpio_set_level(PIN_BUZZER, 0);
        return;
    }

    /* A cada chamada de 100 ms, alterna:
     * 500 ms ligado / 500 ms desligado. */
    phase = (phase + 1) % 10;
    gpio_set_level(PIN_BUZZER, phase < 5);
}
