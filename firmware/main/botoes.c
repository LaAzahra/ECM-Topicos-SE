#include "botoes.h"

#include "config.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void botoes_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask =
            (1ULL << PIN_BTN1_EMBREAGEM) |
            (1ULL << PIN_BTN2_FREIO) |
            (1ULL << PIN_BTN3_IGNICAO) |
            (1ULL << PIN_BTN4_REGEN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&cfg);

    /* Todos os botoes sao ativos em nivel alto e usam pull-down. */
    gpio_set_pull_mode(PIN_BTN1_EMBREAGEM, GPIO_PULLDOWN_ONLY);
    gpio_set_pull_mode(PIN_BTN2_FREIO, GPIO_PULLDOWN_ONLY);
    gpio_set_pull_mode(PIN_BTN3_IGNICAO, GPIO_PULLDOWN_ONLY);
    gpio_set_pull_mode(PIN_BTN4_REGEN, GPIO_PULLDOWN_ONLY);
}

static bool debounced_level(gpio_num_t pin, bool *last_raw,
                            bool *stable, TickType_t *changed)
{
    bool raw = gpio_get_level(pin) != 0;
    TickType_t now = xTaskGetTickCount();

    if (raw != *last_raw) {
        *last_raw = raw;
        *changed = now;
    }

    if ((now - *changed) >= pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS))
        *stable = raw;

    return *stable;
}

bool botoes_embreagem(void)
{
    static bool raw = false, stable = false;
    static TickType_t changed = 0;
    return debounced_level(PIN_BTN1_EMBREAGEM, &raw, &stable, &changed);
}

bool botoes_freio(void)
{
    static bool raw = false, stable = false;
    static TickType_t changed = 0;
    return debounced_level(PIN_BTN2_FREIO, &raw, &stable, &changed);
}

bool botoes_ignicao_evento(void)
{
    static bool last_raw = false;
    static bool stable = false;
    static TickType_t changed = 0;

    bool raw = gpio_get_level(PIN_BTN3_IGNICAO) != 0;
    TickType_t now = xTaskGetTickCount();

    if (raw != last_raw) {
        last_raw = raw;
        changed = now;
    }

    if ((now - changed) >= pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS) &&
        stable != raw) {
        stable = raw;
        if (stable) return true;
    }

    return false;
}

bool botoes_resfriamento_evento(void)
{
    static bool last_raw = false;
    static bool stable = false;
    static TickType_t changed = 0;

    bool raw = gpio_get_level(PIN_BTN4_REGEN) != 0;
    TickType_t now = xTaskGetTickCount();

    if (raw != last_raw) {
        last_raw = raw;
        changed = now;
    }

    if ((now - changed) >= pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS) &&
        stable != raw) {
        stable = raw;
        if (stable) return true;
    }

    return false;
}
