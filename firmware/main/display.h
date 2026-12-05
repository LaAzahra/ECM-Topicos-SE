#ifndef DISPLAY_H
#define DISPLAY_H

#include "pcm_state.h"

void display_init(void);
void display_update(const pcm_state_t *s);

#endif
