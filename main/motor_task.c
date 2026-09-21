/* ============================================================================
 * motor_task.c - A ponte entre o FreeRTOS e o modelo do motor
 *
 * Esta task e' bem burra de proposito, e isso e' bom. Ela faz 4 coisas:
 *   1. copia as entradas do estado compartilhado
 *   2. chama motor_update() (que e' C puro e nao sabe que o FreeRTOS existe)
 *   3. copia os resultados de volta para o estado compartilhado
 *   4. dorme ate' o proximo ciclo
 *
 * Toda a inteligencia esta' em motor_model.c. Por isso voce consegue testar
 * o modelo no PC: ele nao depende de nada disto aqui.
 *
 * RESPONSAVEL: Pessoa B
 * ========================================================================== */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "pcm_state.h"
#include "motor_model.h"

static const char *TAG = "motor";

#define PERIODO_MS   50      /* 20 vezes por segundo. Suficiente e estavel. */

static void motor_task(void *arg)
{
    motor_t    motor;
    motor_in_t entrada;

    motor_init(&motor);

    /* vTaskDelayUntil da' um periodo EXATO, sem acumular atraso.
     * Isso importa: o modelo assume que dt e' sempre 50 ms. */
    TickType_t ultimo_acordar = xTaskGetTickCount();

    ESP_LOGI(TAG, "modelo do motor iniciado (%d ms por ciclo)", PERIODO_MS);

    for (;;) {
        /* ---- 1. Le' as entradas, com o mutex travado o minimo possivel --- */
        pcm_state_t *s = pcm_state_lock();
        entrada.tps_pct          = s->tps_pct;
        entrada.ect_bruto_c      = s->ect_bruto_c;
        entrada.botao_embreagem  = s->botao_embreagem;
        entrada.botao_freio      = s->botao_freio;
        entrada.ignicao_ligada   = s->ignicao_ligada;
        entrada.resfria_forcado  = s->resfria_forcado;
        entrada.mapa             = s->mapa;
        entrada.launch_control   = s->launch_control;
        entrada.can_corte_ignicao     = s->can_corte_ignicao;
        entrada.can_cruise_limite_kmh = s->can_cruise_limite_kmh;
        pcm_state_unlock();

        /* ---- 2. Roda a fisica (fora do mutex: pode demorar a vontade) --- */
        motor_update(&motor, &entrada, PERIODO_MS);

        /* ---- 3. Publica os resultados ----------------------------------- */
        s = pcm_state_lock();
        s->rpm             = motor.rpm;
        s->velocidade_kmh  = motor.velocidade_kmh;
        s->temperatura_c   = motor.temperatura_c;
        s->injecao_ativa   = motor.injecao_ativa;
        s->corte_giro      = motor.corte_giro;
        s->superaquecendo  = motor.superaquecendo;
        s->launch_armado   = motor.launch_armado;
        s->cruise_limitando= motor.cruise_limitando;
        s->nivel_barra     = motor_nivel_barra(&motor);
        pcm_state_unlock();

        /* ---- 4. Dorme ate' o proximo ciclo ------------------------------ */
        vTaskDelayUntil(&ultimo_acordar, pdMS_TO_TICKS(PERIODO_MS));
    }
}

void motor_task_start(void)
{
    /* Prioridade 5: abaixo da task de CAN (7, no twai_app.c do professor),
     * acima do display. Core 1 para nao brigar com o WiFi, que mora no 0. */
    xTaskCreatePinnedToCore(motor_task, "motor", 4096, NULL, 5, NULL, 1);
}
