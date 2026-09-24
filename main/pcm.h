#ifndef PCM_H_
#define PCM_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum { MAPA_ECO = 0, MAPA_NORMAL, MAPA_SPORT, MAPA_QTD } mapa_injecao_t;

typedef struct
{
    float tps_pct;
    float ect_c;
    float rpm;

    bool btn1_embreagem;
    bool btn2_freio;
    bool btn3_ignicao;
    bool btn4_regeneracao;

    bool corte_torque;
    bool injecao_habilitada;
    bool freio_prioridade;
    bool resfriamento_forcado;

    mapa_injecao_t mapa_atual;
    bool launch_control;

    uint32_t update_count;
} pcm_entrada_t;

#endif