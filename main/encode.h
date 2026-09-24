#ifndef ENCODE_H_
#define ENCODE_H_

#include <stdbool.h>
#include "pcm.h"

#define PIN_ENC_CLK 18
#define PIN_ENC_DT  19
#define PIN_ENC_SW  23

void encoder_init(void);

void encoder_update(mapa_injecao_t *mapa_atual,mapa_injecao_t *mapa_ativo,bool *launch_control);

#endif
