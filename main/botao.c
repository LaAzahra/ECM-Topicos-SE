#include "botao.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"

static const char *TAG = "BOTOES";

static botao_t s_btn1;
static botao_t s_btn2;
static botao_t s_btn3;
static botao_t s_btn4;

void botao_configurar_pino(botao_t *btn, int gpio)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << gpio),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    gpio_config(&config);

    btn->gpio = gpio;

    btn->estado_estavel = false;
    btn->ultima_leitura_bruta = false;

    btn->t_ultima_mudanca_us = esp_timer_get_time();
}

void botao_init(void)
{
    botao_configurar_pino(&s_btn1, PIN_BTN1);
    botao_configurar_pino(&s_btn2, PIN_BTN2);
    botao_configurar_pino(&s_btn3, PIN_BTN3);
    botao_configurar_pino(&s_btn4, PIN_BTN4);

    ESP_LOGI(TAG, "Botoes inicializados");
    ESP_LOGI(TAG, "BTN1 = GPIO %d - Embreagem", PIN_BTN1);
    ESP_LOGI(TAG, "BTN2 = GPIO %d - Freio de servico", PIN_BTN2);
    ESP_LOGI(TAG, "BTN3 = GPIO %d - Ignicao", PIN_BTN3);
    ESP_LOGI(TAG, "BTN4 = GPIO %d - Resfriamento forcado", PIN_BTN4);
}

bool botao_update_individual(botao_t *btn)
{
    if (btn == NULL) {
        return false;
    }

    bool leitura = (gpio_get_level(btn->gpio) == 1);

    int64_t agora = esp_timer_get_time();

    if (leitura != btn->ultima_leitura_bruta) {

        btn->ultima_leitura_bruta = leitura;
        btn->t_ultima_mudanca_us = agora;
    }


    if ((agora - btn->t_ultima_mudanca_us) >=
        (BOTAO_DEBOUNCE_MS * 1000LL)) {

        btn->estado_estavel = btn->ultima_leitura_bruta;
    }

    return btn->estado_estavel;
}

void botao_update(bool *btn1,
                  bool *btn2,
                  bool *btn3,
                  bool *btn4)
{

    bool antigo_btn1 = s_btn1.estado_estavel;
    bool antigo_btn2 = s_btn2.estado_estavel;
    bool antigo_btn3 = s_btn3.estado_estavel;
    bool antigo_btn4 = s_btn4.estado_estavel;

    bool novo_btn1 = botao_update_individual(&s_btn1);
    bool novo_btn2 = botao_update_individual(&s_btn2);
    bool novo_btn3 = botao_update_individual(&s_btn3);
    bool novo_btn4 = botao_update_individual(&s_btn4);

    if (novo_btn1 != antigo_btn1) {

        if (novo_btn1) {
            ESP_LOGI(TAG, "Botao 1: Embreagem pressionada");
        } else {
            ESP_LOGI(TAG, "Botao 1: Embreagem solta");
        }
    }

    if (novo_btn2 != antigo_btn2) {

        if (novo_btn2) {
            ESP_LOGI(TAG, "Botao 2: Freio de servico ligado");
        } else {
            ESP_LOGI(TAG, "Botao 2: Freio de servico desligado");
        }
    }

    if (novo_btn3 != antigo_btn3) {

        if (novo_btn3) {
            ESP_LOGI(TAG, "Botao 3: Ignicao ligada");
        } else {
            ESP_LOGI(TAG, "Botao 3: Ignicao desligada");
        }
    }

    if (novo_btn4 != antigo_btn4) {

        if (novo_btn4) {
            ESP_LOGI(TAG, "Botao 4: Resfriamento forcado ligado");
        } else {
            ESP_LOGI(TAG, "Botao 4: Resfriamento forcado desligado");
        }
    }

    if (btn1) {
        *btn1 = novo_btn1;
    }

    if (btn2) {
        *btn2 = novo_btn2;
    }

    if (btn3) {
        *btn3 = novo_btn3;
    }

    if (btn4) {
        *btn4 = novo_btn4;
    }
}