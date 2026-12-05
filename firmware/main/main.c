#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "pcm_state.h"
#include "adc_entradas.h"
#include "botoes.h"
#include "encoder.h"
#include "leds.h"
#include "buzzer.h"
#include "display.h"
#include "bluetooth_app.h"

void inputs_task_start(void);
void motor_task_start(void);
void outputs_task_start(void);
void twai_app_start(void);

static const char *TAG = "PCM";

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "PCM - FATEC Santo Andre");
    ESP_LOGI(TAG, "Entrega parcial - Grupo 1");
    ESP_LOGI(TAG, "========================================");

    /* 1. Contrato compartilhado */
    pcm_state_init();

    /* 2. Hardware local */
    adc_entradas_init();
    botoes_init();
    encoder_init();
    leds_init();
    buzzer_init();
    display_init();

    /* 3. Comunicacao CAN */
    twai_app_start();

    /* 4. Comunicacao Bluetooth */
    bluetooth_app_start();

    /* 5. Tasks da aplicacao */
    inputs_task_start();
    motor_task_start();
    outputs_task_start();

    ESP_LOGI(TAG, "Sistema PCM iniciado");
    ESP_LOGI(TAG, "TPS/ECT: ADC1 CH6/CH7");
    ESP_LOGI(TAG, "Botoes: 1=embreagem 2=freio 3=ignicao 4=resfriamento");
    ESP_LOGI(TAG, "Encoder: giro=mapa, clique=Launch Control");

    /* app_main pode terminar: as tasks continuam executando. */
}
