#include "buzzer.h"
#include "driver/gpio.h"
#include "esp_timer.h"

static buzzer_padrao_t s_padrao = BUZZER_OFF;
static int64_t s_ultimo_tick_us = 0;
static bool s_estado = false;

void buzzer_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << PIN_BUZZER),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    gpio_config(&config);

    gpio_set_level(PIN_BUZZER, 0);

    s_ultimo_tick_us = esp_timer_get_time();
}

void buzzer_padrao(buzzer_padrao_t tipo)
{
    if (tipo == s_padrao) {
        return;
    }

    s_padrao = tipo;
    s_estado = false;

    gpio_set_level(PIN_BUZZER, 0);

    s_ultimo_tick_us = esp_timer_get_time();
}

void buzzer_tick(void)
{
    int64_t agora = esp_timer_get_time();
    int64_t intervalo_us;

    switch (s_padrao) {

        case BUZZER_BIPE_CURTO:
            intervalo_us = s_estado ? 100000 : 300000;
            break;

        case BUZZER_ALARME_PULSADO:
            intervalo_us = 250000;
            break;

        case BUZZER_OFF:
        default:
            gpio_set_level(PIN_BUZZER, 0);
            s_estado = false;
            return;
    }

    if ((agora - s_ultimo_tick_us) >= intervalo_us) {

        s_ultimo_tick_us = agora;
        s_estado = !s_estado;

        gpio_set_level(PIN_BUZZER, s_estado);
    }
}
