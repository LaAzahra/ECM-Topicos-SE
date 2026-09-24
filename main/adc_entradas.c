#include "adc_entradas.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include <math.h>

#define ADC_CH_TPS ADC_CHANNEL_6
#define ADC_CH_ECT ADC_CHANNEL_7

static const char *TAG = "ADC";

static adc_oneshot_unit_handle_t s_adc1_handle;

void adc_entrada_start(void)
{
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
    };

    ESP_ERROR_CHECK(
        adc_oneshot_new_unit(&init_config, &s_adc1_handle)
    );

    adc_oneshot_chan_cfg_t chan_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            s_adc1_handle,
            ADC_CH_TPS,
            &chan_config
        )
    );

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            s_adc1_handle,
            ADC_CH_ECT,
            &chan_config
        )
    );

    ESP_LOGI(TAG, "ADC inicializado");
    ESP_LOGI(TAG, "TPS -> GPIO34");
    ESP_LOGI(TAG, "ECT -> GPIO35");
}

void adc_entrada_update(float *tps_pct, float *ect_c)
{
    if (tps_pct == NULL ||
        ect_c == NULL ||
        s_adc1_handle == NULL) {
        return;
    }

    int tps_raw = 0;
    int ect_raw = 0;

    int tps_sum = 0;
    int ect_sum = 0;

    for (int i = 0; i < ADC_FILTER_SAMPLES; i++) {

        adc_oneshot_read(
            s_adc1_handle,
            ADC_CH_TPS,
            &tps_raw
        );

        adc_oneshot_read(
            s_adc1_handle,
            ADC_CH_ECT,
            &ect_raw
        );

        tps_sum += tps_raw;
        ect_sum += ect_raw;
    }

    float tps = (float)tps_sum / ADC_FILTER_SAMPLES;
    float ect = (float)ect_sum / ADC_FILTER_SAMPLES;

    int novo_tps = (int)roundf(
        ACELERADOR_MIN +
        (tps / 4095.0f) *
        (ACELERADOR_MAX - ACELERADOR_MIN)
    );

    int novo_ect = (int)roundf(
        TEMP_MIN_C +
        (ect / 4095.0f) *
        (TEMP_MAX_C - TEMP_MIN_C)
    );

    if (novo_tps < 0) {
        novo_tps = 0;
    }

    if (novo_tps > 100) {
        novo_tps = 100;
    }

    if (novo_ect < 20) {
        novo_ect = 20;
    }

    if (novo_ect > 130) {
        novo_ect = 130;
    }

    static int ultimo_tps = -1;
    static int ultimo_ect = -1;

    if (novo_tps != ultimo_tps) {

        ESP_LOGI(
            TAG,
            "TPS: %d %%",
            novo_tps
        );

        ultimo_tps = novo_tps;
    }

    if (novo_ect != ultimo_ect) {

        ESP_LOGI(
            TAG,
            "ECT: %d C",
            novo_ect
        );

        ultimo_ect = novo_ect;
    }

    *tps_pct = (float)novo_tps;
    *ect_c = (float)novo_ect;
}
