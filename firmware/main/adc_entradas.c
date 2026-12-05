#include "adc_entradas.h"

#include "config.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"

#if __has_include("esp_adc/adc_cali.h")
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#define PCM_HAS_ADC_CAL 1
#else
#define PCM_HAS_ADC_CAL 0
#endif

#define ADC_SAMPLES 8
#define ECT_MIN 20
#define ECT_MAX 130

static const char *TAG = "adc";
static adc_oneshot_unit_handle_t adc_handle;
static bool adc_ready;

#if PCM_HAS_ADC_CAL
static adc_cali_handle_t cal_tps;
static adc_cali_handle_t cal_ect;
#endif

static int media_adc(adc_channel_t ch)
{
    int sum = 0;
    for (int i = 0; i < ADC_SAMPLES; ++i) {
        int raw = 0;
        if (adc_oneshot_read(adc_handle, ch, &raw) == ESP_OK)
            sum += raw;
    }
    return sum / ADC_SAMPLES;
}

void adc_entradas_init(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE
    };

    if (adc_oneshot_new_unit(&unit_cfg, &adc_handle) != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar ADC1");
        return;
    }

    adc_oneshot_chan_cfg_t ch_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12
    };

    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_6, &ch_cfg);
    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_7, &ch_cfg);

#if PCM_HAS_ADC_CAL
    adc_cali_line_fitting_config_t cal_cfg_tps = {
        .unit_id = ADC_UNIT_1,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT
    };
    adc_cali_line_fitting_config_t cal_cfg_ect = cal_cfg_tps;

    if (adc_cali_create_scheme_line_fitting(&cal_cfg_tps, &cal_tps) == ESP_OK &&
        adc_cali_create_scheme_line_fitting(&cal_cfg_ect, &cal_ect) == ESP_OK) {
        ESP_LOGI(TAG, "Calibracao ADC habilitada");
    } else {
        cal_tps = NULL;
        cal_ect = NULL;
        ESP_LOGW(TAG, "Calibracao ADC indisponivel; usando escala raw");
    }
#else
    ESP_LOGW(TAG, "API de calibracao nao disponivel; usando escala raw");
#endif

    adc_ready = true;
}

static int raw_para_mv(adc_channel_t ch, int raw)
{
#if PCM_HAS_ADC_CAL
    int mv = 0;
    adc_cali_handle_t cal = (ch == ADC_CHANNEL_6) ? cal_tps : cal_ect;
    if (cal && adc_cali_raw_to_voltage(cal, raw, &mv) == ESP_OK)
        return mv;
#endif
    /* fallback aproximado para ADC 12-bit com 12 dB */
    return (raw * 3300) / 4095;
}

void adc_entradas_ler(uint8_t *tps_pct, int16_t *ect_c)
{
    if (!tps_pct || !ect_c || !adc_ready) return;

    int raw_tps = media_adc(ADC_CHANNEL_6);
    int raw_ect = media_adc(ADC_CHANNEL_7);

    int mv_tps = raw_para_mv(ADC_CHANNEL_6, raw_tps);
    int mv_ect = raw_para_mv(ADC_CHANNEL_7, raw_ect);

    int tps = ((mv_tps - 132)*100) / (3135 - 132);
    if (tps < 0) tps = 0;
    if (tps > 100) tps = 100;

    int ect = ECT_MIN + (mv_ect * (ECT_MAX - ECT_MIN)) / 3300;
    if (ect < ECT_MIN) ect = ECT_MIN;
    if (ect > ECT_MAX) ect = ECT_MAX;

    *tps_pct = (uint8_t)tps;
    *ect_c = (int16_t)ect;
}
