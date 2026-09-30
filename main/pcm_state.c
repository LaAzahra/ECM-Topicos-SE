#include "pcm_state.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"

static const char *TAG = "pcm_state";
static pcm_state_t estado;
static SemaphoreHandle_t mutex;

void pcm_state_init(void)
{
    memset(&estado, 0, sizeof(estado));
    estado.mapa = MAPA_NORMAL;
    estado.ect_bruto_c = TEMP_MIN_C;

    mutex = xSemaphoreCreateMutex();
    if (!mutex) {
        ESP_LOGE(TAG, "Nao foi possivel criar o mutex");
        return;
    }
}

pcm_state_t *pcm_state_lock(void)
{
    if (!mutex) return NULL;

    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE)
        return NULL;

    return &estado;
}

void pcm_state_unlock(void)
{
    if (mutex)
        xSemaphoreGive(mutex);
}
