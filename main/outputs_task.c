#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "config.h"
#include "pcm_state.h"
#include "leds.h"
#include "buzzer.h"
#include "display.h"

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

            ESP_LOGI(TAG,
                     "RPM=%u TPS=%u%% ECT=%dC V=%ukm/h MAPA=%s BAR=%u "
                     "INJ=%s %s%s",
                     snap.rpm, snap.tps_pct, snap.temperatura_c,
                     snap.velocidade_kmh, motor_nome_mapa(snap.mapa),
                     snap.nivel_barra,
                     snap.injecao_ativa ? "ON" : "OFF",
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
