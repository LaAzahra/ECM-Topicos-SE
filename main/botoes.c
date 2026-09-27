#include "botoes.h"

#include "driver/gpio.h"

#define PIN_BTN1_EMBREAGEM GPIO_NUM_25
#define PIN_BTN2_FREIO     GPIO_NUM_26
#define PIN_BTN3_IGNICAO   GPIO_NUM_27
#define PIN_BTN4_REGEN     GPIO_NUM_14


void botoes_init(void)
{
    gpio_config_t config = {

        .pin_bit_mask =
            (
                (1ULL << PIN_BTN1_EMBREAGEM) |
                (1ULL << PIN_BTN2_FREIO) |
                (1ULL << PIN_BTN3_IGNICAO) |
                (1ULL << PIN_BTN4_REGEN)
            ),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&config);
}

bool botao_embreagem(void){
    return
        gpio_get_level(PIN_BTN1_EMBREAGEM) == 1;
}


bool botao_freio(void){
    return
        gpio_get_level(PIN_BTN2_FREIO) == 1;
}

bool botao_ignicao_pressionado(void){
    static bool anterior = false;

    bool atual = gpio_get_level(PIN_BTN3_IGNICAO) == 1;

    bool evento = atual && !anterior;

    anterior = atual;

    return evento;
}

bool botao_regeneracao_pressionado(void){
    static bool anterior = false;
    bool atual = gpio_get_level(PIN_BTN4_REGEN) == 1;

    bool evento = atual && !anterior;
    anterior = atual;

    return evento;
}
