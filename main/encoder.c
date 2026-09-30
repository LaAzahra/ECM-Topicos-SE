#include "encoder.h"

#include "config.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static uint8_t prev_ab;
static int8_t accum;
static bool prev_sw;
static bool stable_sw;
static TickType_t sw_changed;

static const int8_t transition_table[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

void encoder_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask =
            (1ULL << PIN_ENCODER_CLK) |
            (1ULL << PIN_ENCODER_DT) |
            (1ULL << PIN_ENCODER_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&cfg);

    int a = gpio_get_level(PIN_ENCODER_CLK);
    int b = gpio_get_level(PIN_ENCODER_DT);
    prev_ab = (uint8_t)((a << 1) | b);
    accum = 0;

    prev_sw = gpio_get_level(PIN_ENCODER_SW) != 0;
    stable_sw = prev_sw;
    sw_changed = xTaskGetTickCount();
}

encoder_evento_t encoder_ler(void)
{
    encoder_evento_t ev = ENCODER_SEM_EVENTO;

    int a = gpio_get_level(PIN_ENCODER_CLK);
    int b = gpio_get_level(PIN_ENCODER_DT);
    uint8_t now_ab = (uint8_t)((a << 1) | b);

    if (now_ab != prev_ab) {
        uint8_t index = (uint8_t)((prev_ab << 2) | now_ab);
        accum += transition_table[index];
        prev_ab = now_ab;

        /* Um detent completo gera exatamente um evento. */
        if (accum >= 4) {
            accum = 0;
            ev = ENCODER_DIREITA;
        } else if (accum <= -4) {
            accum = 0;
            ev = ENCODER_ESQUERDA;
        }
    }

    bool sw = gpio_get_level(PIN_ENCODER_SW) != 0;
    TickType_t now = xTaskGetTickCount();

    if (sw != prev_sw) {
        prev_sw = sw;
        sw_changed = now;
    }

    if ((now - sw_changed) >= pdMS_TO_TICKS(ENCODER_SW_DEBOUNCE_MS) &&
        stable_sw != sw) {
        stable_sw = sw;
        if (!stable_sw)
            ev = ENCODER_CLIQUE;
    }

    return ev;
}
