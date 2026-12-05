#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"

#include "config.h"
#include "pcm_state.h"
#include "leds.h"
#include "buzzer.h"
#include "display.h"
#include "bluetooth_app.h"

static const char *TAG = "outputs";

static void outputs_task(void *arg)
{
    (void)arg;

    for (;;) {
        pcm_state_t snap;

        pcm_state_t *s = pcm_state_lock();
        if (s) {
            snap = *s;
            pcm_state_unlock();

            leds_set_level(snap.nivel_barra);
            buzzer_update(snap.superaquecendo || snap.corte_giro);
            display_update(&snap);

            // Envia telemetria e estados dos botoes pelo Bluetooth
            bluetooth_send_telemetry(
                snap.rpm,
                (float)snap.tps_pct,
                (float)snap.temperatura_c,
                snap.ignicao_ligada,
                snap.botao_embreagem,
                snap.botao_freio,
                snap.resfria_forcado,
                (uint8_t)snap.mapa,
                snap.launch_control,
                snap.rede_ok && snap.can_corte_ignicao,
                snap.rede_ok && snap.can_cruise_limite_kmh > 0,
                snap.rede_ok ? snap.can_cruise_limite_kmh : 0
            );

            ESP_LOGI(TAG,
                     "RPM=%u TPS=%u%% ECT=%dC V=%ukm/h MAPA=%s BAR=%u "
                     "INJ=%s CLU=%s BRK=%s COOL=%s LC=%s CAN_CUT=%s CRUISE=%s BTN1_GPIO=%d BTN2_GPIO=%d %s%s",
                     snap.rpm, snap.tps_pct, snap.temperatura_c,
                     snap.velocidade_kmh, motor_nome_mapa(snap.mapa),
                     snap.nivel_barra,
                     snap.injecao_ativa ? "ON" : "OFF",
                     snap.botao_embreagem ? "ON" : "OFF",
                     snap.botao_freio ? "ON" : "OFF",
                     snap.resfria_forcado ? "ON" : "OFF",
                     snap.launch_control ? "ON" : "OFF",
                     (snap.rede_ok && snap.can_corte_ignicao) ? "ON" : "OFF",
                     (snap.rede_ok && snap.can_cruise_limite_kmh > 0) ? "ON" : "OFF",
                     gpio_get_level(PIN_BTN1_EMBREAGEM),
                     gpio_get_level(PIN_BTN2_FREIO),
                     snap.corte_giro ? "CORTE " : "",
                     snap.superaquecendo ? "TEMP_ALTA" : "");
        }

        vTaskDelay(pdMS_TO_TICKS(OUTPUT_PERIOD_MS));
    }
}

void outputs_task_start(void)
{
    if (xTaskCreatePinnedToCore(outputs_task, "outputs", 6144,
                                NULL, 2, NULL, 1) != pdPASS) {
        ESP_LOGE(TAG, "Falha ao criar task de saidas");
    }
}
