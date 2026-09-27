#include "encoder.h"

#include "driver/gpio.h"


#define PIN_ENCODER_CLK GPIO_NUM_18
#define PIN_ENCODER_DT  GPIO_NUM_19
#define PIN_ENCODER_SW  GPIO_NUM_23

static int ultimo_clk = 1;

static int ultimo_sw = 1;

void encoder_init(void)
{
    gpio_config_t config = {

        .pin_bit_mask =
            (
                (1ULL << PIN_ENCODER_CLK) |
                (1ULL << PIN_ENCODER_DT) |
                (1ULL << PIN_ENCODER_SW)
            ),

        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };


    gpio_config(&config);

    ultimo_clk =gpio_get_level(PIN_ENCODER_CLK);
    ultimo_sw = gpio_get_level(PIN_ENCODER_SW);
}

encoder_evento_t encoder_ler(void)
{
    int clk =gpio_get_level(PIN_ENCODER_CLK);
    int dt =gpio_get_level(PIN_ENCODER_DT);
    int sw =gpio_get_level(PIN_ENCODER_SW);

    encoder_evento_t evento = ENCODER_SEM_EVENTO;

    if (clk != ultimo_clk) {
        if (dt != clk) {
            evento =ENCODER_DIREITA;

        } else {
            evento = ENCODER_ESQUERDA;
        }
    }

    if (ultimo_sw == 1 &&sw == 0) {

        evento = ENCODER_CLIQUE;
    }

    ultimo_clk =clk;
    ultimo_sw = sw;

    return evento;
}
