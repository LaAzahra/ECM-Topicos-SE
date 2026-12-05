#ifndef ADC_ENTRADAS_H
#define ADC_ENTRADAS_H

#include <stdint.h>

void adc_entradas_init(void);
void adc_entradas_ler(uint8_t *tps_pct, int16_t *ect_c);

#endif
