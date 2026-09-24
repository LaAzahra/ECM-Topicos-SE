#include "display.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include <stdio.h>
#include <string.h>

static i2c_master_bus_handle_t s_i2c_bus = NULL;
static i2c_master_dev_handle_t s_ssd1306 = NULL;
static uint8_t s_buffer[DISPLAY_WIDTH * DISPLAY_HEIGHT / 8];

static const uint8_t font5x7[][5] = {
    {0x00,0x00,0x00,0x00,0x00},
    {0x3E,0x51,0x49,0x45,0x3E},
    {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},
    {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30},
    {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},
    {0x06,0x49,0x49,0x29,0x1E},

    {0x7E,0x11,0x11,0x11,0x7E},
    {0x7F,0x49,0x49,0x49,0x36},
    {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41},
    {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F},
    {0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F},
    {0x7F,0x04,0x08,0x10,0x7F},
    {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},
    {0x3E,0x41,0x51,0x21,0x5E},
    {0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},
    {0x61,0x51,0x49,0x45,0x43}
};

static int font_index(char c)
{
    if (c == ' ') return 0;
    if (c >= '0' && c <= '9') return 1 + (c - '0');
    if (c >= 'A' && c <= 'Z') return 11 + (c - 'A');
    return 0;
}

static void ssd1306_cmd(uint8_t cmd)
{
    uint8_t data[2] = {0x00, cmd};
    ESP_ERROR_CHECK(i2c_master_transmit(s_ssd1306, data, sizeof(data), -1));
}

static void ssd1306_update_screen(void)
{
    uint8_t data[DISPLAY_WIDTH + 1];
    data[0] = 0x40;

    for (int page = 0; page < 8; page++) {
        ssd1306_cmd(0xB0 + page);
        ssd1306_cmd(0x00);
        ssd1306_cmd(0x10);

        memcpy(
            &data[1],
            &s_buffer[page * DISPLAY_WIDTH],
            DISPLAY_WIDTH
        );

        ESP_ERROR_CHECK(
            i2c_master_transmit(
                s_ssd1306,
                data,
                sizeof(data),
                -1
            )
        );
    }
}

static void display_i2c_init(void)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = DISPLAY_SDA_GPIO,
        .scl_io_num = DISPLAY_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(
        i2c_new_master_bus(
            &bus_config,
            &s_i2c_bus
        )
    );

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = DISPLAY_I2C_ADDRESS,
        .scl_speed_hz = DISPLAY_I2C_FREQ_HZ,
    };

    ESP_ERROR_CHECK(
        i2c_master_bus_add_device(
            s_i2c_bus,
            &dev_config,
            &s_ssd1306
        )
    );
}

static void ssd1306_init(void)
{
    ssd1306_cmd(0xAE);
    ssd1306_cmd(0xD5);
    ssd1306_cmd(0x80);
    ssd1306_cmd(0xA8);
    ssd1306_cmd(0x3F);
    ssd1306_cmd(0xD3);
    ssd1306_cmd(0x00);
    ssd1306_cmd(0x40);
    ssd1306_cmd(0x8D);
    ssd1306_cmd(0x14);
    ssd1306_cmd(0x20);
    ssd1306_cmd(0x00);
    ssd1306_cmd(0xA1);
    ssd1306_cmd(0xC8);
    ssd1306_cmd(0xDA);
    ssd1306_cmd(0x12);
    ssd1306_cmd(0x81);
    ssd1306_cmd(0x7F);
    ssd1306_cmd(0xD9);
    ssd1306_cmd(0xF1);
    ssd1306_cmd(0xDB);
    ssd1306_cmd(0x40);
    ssd1306_cmd(0xA4);
    ssd1306_cmd(0xA6);
    ssd1306_cmd(0xAF);
}

static void display_clear(void)
{
    memset(s_buffer, 0, sizeof(s_buffer));
}

static void draw_pixel(int x, int y)
{
    if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) {
        return;
    }

    s_buffer[(y / 8) * DISPLAY_WIDTH + x] |= (1 << (y % 8));
}

static void draw_char(int x, int y, char c)
{
    int index = font_index(c);

    for (int col = 0; col < 5; col++) {
        uint8_t bits = font5x7[index][col];

        for (int row = 0; row < 7; row++) {
            if (bits & (1 << row)) {
                draw_pixel(x + col, y + row);
            }
        }
    }
}

static void draw_string(int x, int y, const char *texto)
{
    while (*texto) {
        draw_char(x, y, *texto);
        x += 6;
        texto++;
    }
}

static const char *mapa_nome(mapa_injecao_t mapa)
{
    switch (mapa) {
        case MAPA_ECO:
            return "ECO";

        case MAPA_NORMAL:
            return "NORMAL";

        case MAPA_SPORT:
            return "SPORT";

        default:
            return "???";
    }
}

void display_init(void)
{
    display_i2c_init();
    ssd1306_init();
    display_clear();
    ssd1306_update_screen();
}

void display_update(mapa_injecao_t mapa, float rpm, float tps, float temperatura)
{
    char linha[32];

    display_clear();

    snprintf(linha,sizeof(linha),"MAPA: %s",mapa_nome(mapa));
    draw_string(0, 0, linha);

    snprintf(linha,sizeof(linha),"RPM: %d",(int)rpm);
    draw_string(0, 16, linha);

    snprintf(linha,sizeof(linha),"TPS: %d%%",(int)tps);
    draw_string(0, 32, linha);

    snprintf(linha,sizeof(linha),"TEMP: %d C",(int)temperatura);
    draw_string(0, 48, linha);

    ssd1306_update_screen();
}