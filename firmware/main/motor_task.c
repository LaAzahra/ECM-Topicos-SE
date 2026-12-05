#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>

#include "config.h"
#include "pcm_state.h"
#include "motor_model.h"

static const char *TAG = "motor";

static void motor_task(void *arg)
{
    (void)arg;

    motor_t motor;
    motor_in_t in;
    motor_init(&motor);

    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        pcm_state_t *s = pcm_state_lock();
        if (s) {
            in.tps_pct = s->tps_pct;
            in.ect_bruto_c = s->ect_bruto_c;
            in.botao_embreagem = s->botao_embreagem;
            in.botao_freio = s->botao_freio;
            in.ignicao_ligada = s->ignicao_ligada;
            in.resfria_forcado = s->resfria_forcado;
            in.mapa = s->mapa;
            in.launch_control = s->launch_control;
            in.can_corte_ignicao = s->rede_ok && s->can_corte_ignicao;
            in.can_cruise_limite_kmh = s->rede_ok ? s->can_cruise_limite_kmh : 0;
            pcm_state_unlock();
        } else {
            memset(&in, 0, sizeof(in));
            in.ect_bruto_c = TEMP_MIN_C;
        }

        motor_update(&motor, &in, MOTOR_PERIOD_MS);

        s = pcm_state_lock();
        if (s) {
            s->rpm = motor.rpm;
            s->velocidade_kmh = motor.velocidade_kmh;
            s->temperatura_c = motor.temperatura_c;
            s->injecao_ativa = motor.injecao_ativa;
            s->corte_giro = motor.corte_giro;
            s->superaquecendo = motor.superaquecendo;
            s->launch_armado = motor.launch_armado;
            s->cruise_limitando = motor.cruise_limitando;
            s->nivel_barra = motor_nivel_barra(&motor);
            pcm_state_unlock();
        }

        vTaskDelayUntil(&wake, pdMS_TO_TICKS(MOTOR_PERIOD_MS));
    }
}

void motor_task_start(void)
{
    BaseType_t ok = xTaskCreatePinnedToCore(
        motor_task, "motor", 4096, NULL, 5, NULL, 1);

    if (ok != pdPASS)
        ESP_LOGE(TAG, "Falha ao criar task do motor");
    else
        ESP_LOGI(TAG, "Task do motor iniciada");
}
