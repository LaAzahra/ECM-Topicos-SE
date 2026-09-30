#ifndef PCM_STATE_H
#define PCM_STATE_H

#include <stdint.h>
#include <stdbool.h>
#include "motor_model.h"

typedef struct {
    /* INPUTS task -> motor */
    uint8_t tps_pct;
    int16_t ect_bruto_c;
    bool botao_embreagem;
    bool botao_freio;
    bool ignicao_ligada;
    bool resfria_forcado;
    mapa_t mapa;
    bool launch_control;

    /* CAN RX -> motor */
    bool can_corte_ignicao;
    uint8_t can_cruise_limite_kmh;
    bool rede_ok;

    /* motor -> outputs/CAN */
    uint16_t rpm;
    uint8_t velocidade_kmh;
    int16_t temperatura_c;
    bool injecao_ativa;
    bool corte_giro;
    bool superaquecendo;
    bool launch_armado;
    bool cruise_limitando;
    uint8_t nivel_barra;
    uint8_t can_tx_counter;

    /* diagnostic */
    bool can_bus_ok;
} pcm_state_t;

void pcm_state_init(void);
pcm_state_t *pcm_state_lock(void);
void pcm_state_unlock(void);

#endif
