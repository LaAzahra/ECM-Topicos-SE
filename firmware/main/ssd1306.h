#ifndef SSD1306_LOCAL_H
#define SSD1306_LOCAL_H

#include <stddef.h>
#include <stdbool.h>
#include "driver/i2c.h"

typedef struct {
    i2c_port_t port;
    uint8_t address;
    uint8_t width;
    uint8_t height;
} SSD1306_t;

void ssd1306_i2c_init(SSD1306_t *dev, i2c_port_t port,
                      int sda, int scl, uint8_t address);
void ssd1306_init(SSD1306_t *dev);
void ssd1306_clear(SSD1306_t *dev);
void ssd1306_display_text(SSD1306_t *dev, int page,
                           const char *text, bool invert);

#endif
