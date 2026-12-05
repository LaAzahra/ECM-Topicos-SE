#include "display.h"

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "ssd1306.h"

static SSD1306_t oled;

void display_init(void)
{
    ssd1306_i2c_init(&oled, I2C_NUM_0,
                      PIN_OLED_SDA, PIN_OLED_SCL, OLED_ADDR);
    ssd1306_init(&oled);
}

void display_update(const pcm_state_t *s)
{
    if (!s) return;

    char line[32];

    //ssd1306_clear(&oled);

    snprintf(line, sizeof(line), "RPM: %u", s->rpm);
    ssd1306_display_text(&oled, 0, line, false);

    snprintf(line, sizeof(line), "TPS: %u%%", s->tps_pct);
    ssd1306_display_text(&oled, 1, line, false);

    snprintf(line, sizeof(line), "ECT: %d C", s->temperatura_c);
    ssd1306_display_text(&oled, 2, line, false);

    snprintf(line, sizeof(line), "MAPA: %s", motor_nome_mapa(s->mapa));
    ssd1306_display_text(&oled, 3, line, false);

    snprintf(line, sizeof(line), "LC:%s CAN:%s",
             s->launch_control ? "ON" : "OFF",
             s->can_bus_ok ? "OK" : "ERRO");
    ssd1306_display_text(&oled, 4, line, false);

    if (s->corte_giro)
        ssd1306_display_text(&oled, 5, "CORTE GIRO", false);
    else if (s->superaquecendo)
        ssd1306_display_text(&oled, 5, "TEMP ALTA", false);
    else if (s->cruise_limitando)
        ssd1306_display_text(&oled, 5, "CRUISE LIMIT", false);
    else
        ssd1306_display_text(&oled, 5,
                             s->injecao_ativa ? "INJECAO ON" : "INJECAO OFF",
                             false);
}
