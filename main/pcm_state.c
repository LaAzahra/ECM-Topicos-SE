#include <string.h>
#include "pcm_state.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"

static const char *TAG = "pcm_state";

static pcm_state_t       estado;
static SemaphoreHandle_t mutex = NULL;

void pcm_state_init(void)
{
    memset(&estado, 0, sizeof(estado));
    estado.mapa         = MAPA_NORMAL;
    estado.ect_bruto_c  = TEMP_MIN_C;
    estado.rede_ok      = false;

    mutex = xSemaphoreCreateMutex();
    if (mutex == NULL) {
        ESP_LOGE(TAG, "falha ao criar o mutex do estado");
    }
}

pcm_state_t *pcm_state_lock(void)
{
    xSemaphoreTake(mutex, portMAX_DELAY);
    return &estado;
}

void pcm_state_unlock(void)
{
    xSemaphoreGive(mutex);
}
