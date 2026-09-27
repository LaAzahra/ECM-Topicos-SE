#include "display.h"

#include <stdio.h>
#include <string.h>

#include "ssd1306.h"

#define OLED_SDA GPIO_NUM_21
#define OLED_SCL GPIO_NUM_22

static SSD1306_t oled;

void display_init(void){
    i2c_master_init(&oled,OLED_SDA,OLED_SCL,-1);
    ssd1306_init(&oled,128,64);
    ssd1306_contrast(&oled,0xFF);
    ssd1306_clear_screen(&oled,false);
}

void display_atualizar(const pcm_t *pcm){
    if (pcm == NULL) {
        return;
    }

    char linha[32];

    ssd1306_clear_screen(&oled,false);

    if (!pcm->motor.dados_validos) {
        ssd1306_display_text(&oled,0,"AGUARDANDO CAN",14,false);
        ssd1306_display_text(&oled,2,"SEM DADOS MOTOR",15,false);
        ssd1306_display_text(&oled,4,"PCM BLOQUEADA",13,false);
        return;
    }

    snprintf(linha,sizeof(linha),"RPM: %.0f",pcm->motor.rpm);
    ssd1306_display_text(&oled,0,linha,strlen(linha),false);
    snprintf(linha,sizeof(linha),"TPS: %.1f%%",pcm->motor.tps);
    ssd1306_display_text(&oled,1,linha,strlen(linha),false);
    snprintf(linha,sizeof(linha),"ECT: %.1f C",pcm->motor.ect);
    ssd1306_display_text(&oled,2,linha,strlen(linha),false);
    snprintf(linha,sizeof(linha),"MAPA: %s",pcm_nome_mapa(pcm->mapa_atual));
    ssd1306_display_text(&oled,3,linha,strlen(linha),false);
    snprintf(linha,sizeof(linha), "LC: %s", pcm->launch_control ? "ON" : "OFF");
    ssd1306_display_text(&oled,4,linha,strlen(linha),false
    );

    if (
        pcm->corte_giro) {
        ssd1306_display_text(&oled,5,"CORTE GIRO",10,false);
    } else if (
        pcm->superaquecimento) {
        ssd1306_display_text(&oled,5,"TEMP ALTA",9,false);
    }
}
