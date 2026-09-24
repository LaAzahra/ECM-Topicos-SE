#ifndef ADC_ENTRADAS_H_
#define ADC_ENTRADAS_H_

#define PINO_POT_TPS 34
#define PINO_POT_ECT 35
#define ADC_FILTER_SAMPLES 8
#define ACELERADOR_MIN 0.0f
#define ACELERADOR_MAX 100.0f
#define TEMP_MIN_C 20.0f
#define TEMP_MAX_C 130.0f

void adc_entrada_start(void);
void adc_entrada_update(float *tps_pct, float *ect_c);

#endif
