#ifndef DISPLAY_H_
#define DISPLAY_H_

#include "pcm.h"

#define DISPLAY_SDA_GPIO 21
#define DISPLAY_SCL_GPIO 22
#define DISPLAY_I2C_ADDRESS 0x3C
#define DISPLAY_I2C_FREQ_HZ 400000
#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGHT 64

void display_init(void);

void display_update(
    mapa_injecao_t mapa,
    float rpm,
    float tps,
    float temperatura
);

#endif