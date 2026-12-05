#include "leds.h"

#include "config.h"
#include "driver/gpio.h"

void leds_init(void)
{
    uint64_t mask = 0;
    for (int i = 0; i < LED_QTD; ++i)
        mask |= (1ULL << LED_PINS[i]);

    gpio_config_t cfg = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&cfg);
    leds_set_level(0);
}

void leds_set_level(uint8_t level)
{
    if (level > LED_QTD) level = LED_QTD;

    for (int i = 0; i < LED_QTD; ++i)
        gpio_set_level(LED_PINS[i], (i < level) ? 1 : 0);
}
