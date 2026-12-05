#include "ssd1306.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const uint8_t FONT_5X7[][5] = {
    /* 0-9 */
    {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},
    {33,65,69,75,49},{24,20,18,127,16},{39,69,69,69,57},
    {60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30},
};

static const uint8_t GLYPH_A_Z[][5] = {
    {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},
    {127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},
    {62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},
    {32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
    {127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},
    {70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},
    {31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67}
};

static const uint8_t GLYPH_SPACE[5] = {0,0,0,0,0};
static const uint8_t GLYPH_COLON[5] = {0,54,54,0,0};
static const uint8_t GLYPH_PERCENT[5] = {98,100,8,19,35};
static const uint8_t GLYPH_SLASH[5] = {4,8,16,32,64};
static const uint8_t GLYPH_DASH[5] = {8,8,8,8,8};
static const uint8_t GLYPH_PLUS[5] = {8,8,62,8,8};
static const uint8_t GLYPH_EXCL[5] = {0,0,95,0,0};

static const uint8_t *glyph(char c)
{
    if (c >= '0' && c <= '9') return FONT_5X7[c - '0'];
    if (c >= 'A' && c <= 'Z') return GLYPH_A_Z[c - 'A'];

    switch (c) {
        case ' ': return GLYPH_SPACE;
        case ':': return GLYPH_COLON;
        case '%': return GLYPH_PERCENT;
        case '/': return GLYPH_SLASH;
        case '-': return GLYPH_DASH;
        case '+': return GLYPH_PLUS;
        case '!': return GLYPH_EXCL;
        default: return GLYPH_EXCL;
    }
}

static void write_cmd(SSD1306_t *d, uint8_t cmd)
{
    i2c_cmd_handle_t c = i2c_cmd_link_create();
    i2c_master_start(c);
    i2c_master_write_byte(c, (d->address << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(c, 0x00, true);
    i2c_master_write_byte(c, cmd, true);
    i2c_master_stop(c);
    i2c_master_cmd_begin(d->port, c, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(c);
}

static void write_data(SSD1306_t *d, const uint8_t *data, size_t len)
{
    i2c_cmd_handle_t c = i2c_cmd_link_create();
    i2c_master_start(c);
    i2c_master_write_byte(c, (d->address << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(c, 0x40, true);
    i2c_master_write(c, (uint8_t *)data, len, true);
    i2c_master_stop(c);
    i2c_master_cmd_begin(d->port, c, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(c);
}

void ssd1306_i2c_init(SSD1306_t *dev, i2c_port_t port,
                      int sda, int scl, uint8_t address)
{
    dev->port = port;
    dev->address = address;
    dev->width = 128;
    dev->height = 64;

    i2c_config_t cfg = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400000,
        .clk_flags = 0
    };

    i2c_param_config(port, &cfg);
    i2c_driver_install(port, cfg.mode, 0, 0, 0);
}

void ssd1306_init(SSD1306_t *d)
{
    static const uint8_t init_seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00,
        0x40, 0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8,
        0xDA, 0x12, 0x81, 0x7F, 0xD9, 0xF1, 0xDB,
        0x40, 0xA4, 0xA6, 0xAF
    };

    for (size_t i = 0; i < sizeof(init_seq); ++i)
        write_cmd(d, init_seq[i]);

    ssd1306_clear(d);
}

void ssd1306_clear(SSD1306_t *d)
{
    uint8_t zeros[128] = {0};

    for (int page = 0; page < 8; ++page) {
        write_cmd(d, (uint8_t)(0xB0 | page));
        write_cmd(d, 0x00);
        write_cmd(d, 0x10);
        write_data(d, zeros, sizeof(zeros));
    }
}

void ssd1306_display_text(SSD1306_t *d, int page,
                           const char *text, bool invert)
{
    if (!d || !text || page < 0 || page > 7) return;

    uint8_t buf[128];
    size_t pos = 0;

    while (*text && pos + 6 <= sizeof(buf)) {
        const uint8_t *g = glyph(*text++);
        for (int i = 0; i < 5; ++i) {
            uint8_t col = g[i];
            if (invert) col = (uint8_t)~col;
            buf[pos++] = col;
        }
        buf[pos++] = invert ? 0xFF : 0x00;
    }

    while (pos < sizeof(buf))
        buf[pos++] = 0;

    write_cmd(d, (uint8_t)(0xB0 | page));
    write_cmd(d, 0x00);
    write_cmd(d, 0x10);
    write_data(d, buf, sizeof(buf));
}
