#include "encode.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

static const char *TAG = "ENCODER";
static volatile int s_encoder_movimento = 0;
static portMUX_TYPE s_encoder_mux = portMUX_INITIALIZER_UNLOCKED;

static const char *mapa_nome(mapa_injecao_t mapa)
{
    switch (mapa) {
        case MAPA_ECO: return "ECO";
        case MAPA_NORMAL: return "NORMAL";
        case MAPA_SPORT: return "SPORT";
        default: return "DESCONHECIDO";
    }
}

static void IRAM_ATTR encoder_isr(void *arg)
{
    int clk = gpio_get_level(PIN_ENC_CLK);
    int dt = gpio_get_level(PIN_ENC_DT);

    if (clk == 0) {
        portENTER_CRITICAL_ISR(&s_encoder_mux);

        if (dt == 1)
            s_encoder_movimento++;
        else
            s_encoder_movimento--;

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

    gpio_config_t sw_config = {
        .pin_bit_mask = (1ULL << PIN_ENC_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    gpio_config(&sw_config);

    ESP_LOGI(TAG, "Encoder inicializado");
}

void encoder_update(mapa_injecao_t *mapa_atual, mapa_injecao_t *mapa_ativo, bool *launch_control)
{
    if (mapa_atual == NULL || mapa_ativo == NULL || launch_control == NULL)
        return;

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

    static mapa_injecao_t ultimo_mapa = MAPA_NORMAL;

    if (*mapa_atual != ultimo_mapa) {
        ESP_LOGI(TAG, "Mapa selecionado: %s", mapa_nome(*mapa_atual));

        if (*mapa_atual != *mapa_ativo)
            *launch_control = false;

        ultimo_mapa = *mapa_atual;
    }

    static bool ultimo_sw = false;
    bool sw = (gpio_get_level(PIN_ENC_SW) == 0);

    if (sw && !ultimo_sw) {
        *mapa_ativo = *mapa_atual;
        *launch_control = true;

        ESP_LOGI(TAG, "Botao do encoder pressionado");
        ESP_LOGI(TAG, "Mapa ativo: %s", mapa_nome(*mapa_ativo));
        ESP_LOGI(TAG, "Launch Control: ATIVADO");
    }

    ultimo_sw = sw;
}
