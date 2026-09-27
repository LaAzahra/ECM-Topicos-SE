#include "adc_entradas.h"

#include "esp_adc/adc_oneshot.h"

#define PINO_POT_TPS ADC_CHANNEL_6
#define PINO_POT_ECT ADC_CHANNEL_7


#define ADC_UNIDADE ADC_UNIT_1


#define ADC_FILTER_SAMPLES 8


#define TPS_MIN 0.0f
#define TPS_MAX 100.0f


#define ECT_MIN 20.0f
#define ECT_MAX 130.0f


static adc_oneshot_unit_handle_t adc_handle;

static int adc_media(adc_channel_t canal){
    int soma = 0;
    for (int i = 0;i < ADC_FILTER_SAMPLES;i++) {

        int valor = 0;
        adc_oneshot_read(adc_handle,canal,&valor);
        soma += valor;
    }
    return
        soma / ADC_FILTER_SAMPLES;
}

static float limitar(float valor,float minimo,float maximo){
    if (valor < minimo) {
        return minimo;
    }

    if (valor > maximo) {
        return maximo;
    }
    return valor;
}


void adc_entrada_start(void){
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIDADE,
        .ulp_mode = ADC_ULP_MODE_DISABLE
    };

    adc_oneshot_new_unit(&init_config,&adc_handle);
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12
    };

    adc_oneshot_config_channel(adc_handle,PINO_POT_TPS,&config);
    adc_oneshot_config_channel(adc_handle,PINO_POT_ECT,&config);
}

void adc_entrada_update(float *tps,float *ect){
    if (tps == NULL || ect == NULL) {
        return;
    }

    int valor_tps = adc_media(PINO_POT_TPS);
    int valor_ect = adc_media(PINO_POT_ECT);

    *tps = ((float)valor_tps / 4095.0f) * 100.0f;
    *ect = ECT_MIN + (((float)valor_ect / 4095.0f) * (ECT_MAX - ECT_MIN));
    *tps = limitar(*tps,TPS_MIN,TPS_MAX);
    *ect = limitar(*ect,ECT_MIN,ECT_MAX);
}

void adc_entrada_get(dados_adc_t *dados){
    if (dados == NULL) {
        return;
    }

    adc_entrada_update(&dados->tps,&dados->ect);
}
