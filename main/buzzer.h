#ifndef BUZZER_H
#define BUZZER_H

#include <stdbool.h>

void buzzer_init(void);

void buzzer_atualizar(bool superaquecimento, bool corte_giro);

#endif
