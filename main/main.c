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

#include "pcm.h"
#include "adc_entradas.h"
#include "botoes.h"
#include "encoder.h"
#include "leds.h"
#include "buzzer.h"
#include "display.h"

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

static pcm_t pcm;

static void task_principal(void *arg){
    dados_adc_t dados_adc;

    while (1) {

        adc_entrada_get(&dados_adc);

        static int ultimo_tps = -1;
        static int ultimo_ect = -1;

        int tps_atual = (int)dados_adc.tps;
        int ect_atual = (int)dados_adc.ect;

        if (tps_atual != ultimo_tps || ect_atual != ultimo_ect) {
            printf("ADC -> TPS: %d%% | ECT: %d C\n", tps_atual, ect_atual);
            ultimo_tps = tps_atual;
            ultimo_ect = ect_atual;
        }

        pcm_set_embreagem(&pcm,botao_embreagem());
        pcm_set_freio(&pcm,botao_freio());

        if (botao_ignicao_pressionado()) {
            pcm_toggle_ignicao(&pcm);
            printf("Ignicao: %s\n", pcm.ignicao ? "LIGADA" : "DESLIGADA");
        }

        if (botao_regeneracao_pressionado()) {
            pcm_toggle_regeneracao(&pcm);
            printf("Resfriamento forcado: %s\n", pcm.regeneracao ? "ATIVO" : "DESATIVADO");
        }

        encoder_evento_t evento = encoder_ler();

        switch (evento) {

            case ENCODER_DIREITA:

                pcm_mapa_incrementar(&pcm);
                printf("Mapa: %s\n",pcm_nome_mapa(pcm.mapa_atual));

                break;

            case ENCODER_ESQUERDA:

                pcm_mapa_decrementar(&pcm);
                printf("Mapa: %s\n",pcm_nome_mapa(pcm.mapa_atual));

                break;

            case ENCODER_CLIQUE:

                pcm_toggle_launch_control(&pcm);
                printf("Launch Control: %s\n", pcm.launch_control ? "ATIVO" : "DESATIVADO");
                break;

            case ENCODER_SEM_EVENTO:
            default:
                break;
        }

        leds_desligar();
        buzzer_atualizar(false,false);
        display_atualizar(&pcm);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void app_main(void)
{
    pcm_entrada_t pcm = {
        .tps_pct = 0.0f,
        .ect_c = TEMP_MIN_C,

        .btn1_embreagem = false,
        .btn2_freio = false,
        .btn3_ignicao = false,
        .btn4_regeneracao = false,

        .mapa_atual = MAPA_NORMAL,
        .launch_control = false,
        .update_count = 0,
    };
    
    ESP_LOGI(TAG, "Powertrain Control Module - FATEC Santo Andre");

    /* 1. O estado compartilhado precisa existir ANTES de qualquer task */
    pcm_state_init();

    /* 2. Sua task - o modelo do motor */
    motor_task_start();

    /* 3. Andaime temporario. Apague quando a Pessoa A entregar. */
    xTaskCreate(entradas_falsas_task, "fake_in", 4096, NULL, 3, NULL);

    /* 4. Tasks dos outros - descomente conforme forem chegando */
    adc_entrada_start();
    botao_init();
    buzzer_init();
    encoder_init();
    display_init();

    bool ultima_ignicao = false;

    while (1) {

        adc_entrada_update(&pcm.tps_pct,&pcm.ect_c);
        botao_update(&pcm.btn1_embreagem,&pcm.btn2_freio,&pcm.btn3_ignicao,&pcm.btn4_regeneracao);
        encoder_update(&pcm.mapa_atual, &pcm.launch_control);

        pcm.rpm = 800.0f + (pcm.tps_pct / 100.0f) * 6200.0f;
        pcm.corte_torque = pcm.btn1_embreagem;

        display_update(pcm.mapa_atual,pcm.rpm,pcm.tps_pct,pcm.ect_c);

        if (pcm.btn2_freio) {
            pcm.freio_prioridade = true;
            pcm.corte_torque = true;
        } else {
            pcm.freio_prioridade = false;
        }

        if (pcm.btn3_ignicao && !ultima_ignicao) {
            pcm.injecao_habilitada = !pcm.injecao_habilitada;
        }

        ultima_ignicao = pcm.btn3_ignicao;
        pcm.resfriamento_forcado = pcm.btn4_regeneracao;
        uint8_t nivel;

        if (pcm.rpm <= 800.0f) {
            nivel = 0;
        } else {
            nivel = (uint8_t)(((pcm.rpm - 800.0f) / 6200.0f) * LED_QTD);
        }

        if (nivel > LED_QTD) {
            nivel = LED_QTD;
        }

        barra_set(nivel);

        if (pcm.ect_c > 110.0f || pcm.rpm > 6800.0f) {
            buzzer_padrao(BUZZER_ALARME_PULSADO);
        } else {
            buzzer_padrao(BUZZER_OFF);
        }

        buzzer_tick();
        barra_tick();

        pcm.update_count++;

        vTaskDelay(pdMS_TO_TICKS(20));

    /*printf("\n");
    printf("========================================\n");
    printf("PCM - INICIO\n");
    printf("========================================\n");

    pcm_init(&pcm);
    adc_entrada_start();
    botoes_init();
    encoder_init();
    leds_init();
    buzzer_init();
    display_init();

    xTaskCreate(task_principal,"task_principal",8192,NULL,5,NULL);*/

    }
}
