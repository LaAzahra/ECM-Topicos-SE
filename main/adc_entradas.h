#ifndef ADC_ENTRADAS_H
#define ADC_ENTRADAS_H

#include "pcm.h"

void adc_entrada_start(void);

void adc_entrada_update(float *tps,float *ect);

void adc_entrada_get(dados_adc_t *dados);

#endif
