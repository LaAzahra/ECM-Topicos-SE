/* ============================================================================
 * main.c - Ponto de entrada do PCM
 *
 * Voce (Pessoa B) e' o integrador, entao este arquivo e' seu.
 * Ele so' faz uma coisa: inicializar o estado e ligar as tasks de todo mundo.
 *
 * Enquanto A e C nao terminarem, as chamadas delas ficam comentadas e voce
 * roda so' a sua task com a simulacao de entradas ligada. Assim voce nunca
 * fica travado esperando os outros.
 * ========================================================================== */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "pcm_state.h"

static const char *TAG = "PCM";

/* Suas tasks */
void motor_task_start(void);

/* Task da Pessoa A - descomente quando ela entregar */
/* void entradas_task_start(void); */
/* void saidas_task_start(void);   */

/* Tasks da Pessoa C - descomente quando ela entregar */
/* void can_task_start(void);      */
/* void display_task_start(void);  */

/* ----------------------------------------------------------------------------
 * ANDAIME TEMPORARIO
 * Enquanto a Pessoa A nao entrega as entradas reais, esta task finge ser ela:
 * varre o acelerador de 0 a 100 e volta, para voce ver o motor reagindo no
 * terminal. APAGUE quando as entradas de verdade chegarem.
 * -------------------------------------------------------------------------- */
static void entradas_falsas_task(void *arg)
{
    int tps = 0;
    int passo = 2;

    /* liga a ignicao para o motor sair da inercia */
    pcm_state_t *s = pcm_state_lock();
    s->ignicao_ligada = true;
    s->ect_bruto_c    = 85;
    s->mapa           = MAPA_NORMAL;
    pcm_state_unlock();

    for (;;) {
        tps += passo;
        if (tps >= 100) { tps = 100; passo = -2; }
        if (tps <= 0)   { tps = 0;   passo =  2; }

        s = pcm_state_lock();
        s->tps_pct = (uint8_t)tps;
        uint16_t rpm = s->rpm;
        uint8_t  vel = s->velocidade_kmh;
        uint8_t  bar = s->nivel_barra;
        bool     cut = s->corte_giro;
        pcm_state_unlock();

        ESP_LOGI(TAG, "TPS %3d%% | RPM %5u | %3u km/h | barra %u %s",
                 tps, rpm, vel, bar, cut ? "| CORTE" : "");

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Powertrain Control Module - FATEC Santo Andre");

    /* 1. O estado compartilhado precisa existir ANTES de qualquer task */
    pcm_state_init();

    /* 2. Sua task - o modelo do motor */
    motor_task_start();

    /* 3. Andaime temporario. Apague quando a Pessoa A entregar. */
    xTaskCreate(entradas_falsas_task, "fake_in", 4096, NULL, 3, NULL);

    /* 4. Tasks dos outros - descomente conforme forem chegando */
    /* entradas_task_start(); */
    /* saidas_task_start();   */
    /* can_task_start();      */
    /* display_task_start();  */
}
