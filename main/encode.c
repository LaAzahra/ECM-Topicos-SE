#include "encode.h"
#include "botao.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static volatile int s_encoder_movimento;
static portMUX_TYPE s_encoder_mux = portMUX_INITIALIZER_UNLOCKED;
static botao_t s_sw;   

static void IRAM_ATTR encoder_isr(void *arg)
{
    int clk = gpio_get_level(PIN_ENC_CLK);
    int dt = gpio_get_level(PIN_ENC_DT);

    if (clk == 0) {
        portENTER_CRITICAL_ISR(&s_encoder_mux);
        if (dt == 1) {
            s_encoder_movimento++;
        } else {
            s_encoder_movimento--;
        }
        portEXIT_CRITICAL_ISR(&s_encoder_mux);
    }
}

void encoder_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << PIN_ENC_CLK) | (1ULL << PIN_ENC_DT),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    gpio_config(&config);

    gpio_install_isr_service(0);
    gpio_set_intr_type(PIN_ENC_CLK, GPIO_INTR_NEGEDGE);
    gpio_isr_handler_add(PIN_ENC_CLK, encoder_isr, NULL);

    botao_configurar_pino(&s_sw, PIN_ENC_SW);   
}

void encoder_update(mapa_injecao_t *mapa_atual, bool *launch_control)
{
    if (mapa_atual == NULL || launch_control == NULL) {
        return;
    }

    int movimento;
    portENTER_CRITICAL(&s_encoder_mux);
    movimento = s_encoder_movimento;
    s_encoder_movimento = 0;
    portEXIT_CRITICAL(&s_encoder_mux);

    while (movimento > 0) {
        *mapa_atual = (mapa_injecao_t)((*mapa_atual + 1) % MAPA_QTD);
        movimento--;
    }

    while (movimento < 0) {
        *mapa_atual = (mapa_injecao_t)((*mapa_atual + MAPA_QTD - 1) % MAPA_QTD);
        movimento++;
    }

    static bool ultimo_sw = false;
    bool sw = botao_update_individual(&s_sw);

    if (sw && !ultimo_sw) {
        *launch_control = !*launch_control;
    }
    ultimo_sw = sw;
}