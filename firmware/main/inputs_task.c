#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "config.h"
#include "adc_entradas.h"
#include "botoes.h"
#include "encoder.h"
#include "pcm_state.h"

static const char *TAG = "inputs";

void inputs_task(void *arg)
{
    (void)arg;

    TickType_t wake = xTaskGetTickCount();
    TickType_t cooling_until = 0;

    for (;;) {
        uint8_t tps = 0;
        int16_t ect = TEMP_MIN_C;

        adc_entradas_ler(&tps, &ect);

        bool embreagem = botoes_embreagem();
        bool freio = botoes_freio();
        bool ign_event = botoes_ignicao_evento();
        bool cool_event = botoes_resfriamento_evento();

        if (ign_event) {
            pcm_state_t *s = pcm_state_lock();
            if (s) {
                s->ignicao_ligada = !s->ignicao_ligada;
                ESP_LOGI(TAG, "Ignicao %s",
                         s->ignicao_ligada ? "LIGADA" : "DESLIGADA");
                pcm_state_unlock();
            }
        }

        if (cool_event) {
            cooling_until =
                xTaskGetTickCount() + pdMS_TO_TICKS(COOLING_PULSE_MS);
            ESP_LOGI(TAG, "Resfriamento forcado disparado por %d s",
                     COOLING_PULSE_MS / 1000);
        }

        encoder_evento_t ev = encoder_ler();

        pcm_state_t *s = pcm_state_lock();
        if (s) {
            s->tps_pct = tps;
            s->ect_bruto_c = ect;
            s->botao_embreagem = embreagem;
            s->botao_freio = freio;
            s->resfria_forcado =
                ((int32_t)(cooling_until - xTaskGetTickCount()) > 0);

            if (ev == ENCODER_DIREITA && s->mapa < MAPA_SPORT) {
                s->mapa++;
                ESP_LOGI(TAG, "Mapa -> %s", motor_nome_mapa(s->mapa));
            } else if (ev == ENCODER_ESQUERDA && s->mapa > MAPA_ECO) {
                s->mapa--;
                ESP_LOGI(TAG, "Mapa -> %s", motor_nome_mapa(s->mapa));
            } else if (ev == ENCODER_CLIQUE) {
                s->launch_control = !s->launch_control;
                ESP_LOGI(TAG, "Launch Control %s",
                         s->launch_control ? "ATIVO" : "DESATIVADO");
            }

            pcm_state_unlock();
        }

        vTaskDelayUntil(&wake, pdMS_TO_TICKS(INPUTS_PERIOD_MS));
    }
}

void inputs_task_start(void)
{
    if (xTaskCreatePinnedToCore(inputs_task, "inputs", 4096,
                                NULL, 4, NULL, 1) != pdPASS) {
        ESP_LOGE(TAG, "Falha ao criar task de entradas");
    }
}
