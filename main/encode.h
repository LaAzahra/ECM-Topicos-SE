#ifndef ENCODER_H
#define ENCODER_H

#include <stdbool.h>

typedef enum {

    ENCODER_SEM_EVENTO = 0,

    ENCODER_DIREITA,

    ENCODER_ESQUERDA,

    ENCODER_CLIQUE

} encoder_evento_t;

void encoder_init(void);

encoder_evento_t encoder_ler(void);

#endif
