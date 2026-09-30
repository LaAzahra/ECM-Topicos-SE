#ifndef CAN_FRAMES_H
#define CAN_FRAMES_H

#include <stdint.h>
#include <stdbool.h>
#include "motor_model.h"

#define CAN_ID_PCM_STATUS 0x100
#define CAN_ID_PANEL_CMD  0x300
#define CAN_DLC_STATUS    8
#define CAN_DLC_CMD       3

typedef struct {
    uint32_t id;
    uint8_t dlc;
    uint8_t data[8];
} can_frame_simple_t;

/* 0x100 - PCM -> rede
 * B0-1 RPM (uint16 LE)
 * B2 velocidade km/h
 * B3 TPS %
 * B4 temperatura + 40
 * B5 flags: bit0 injecao, bit1 corte, bit2 temp alta,
 *           bit3 launch, bit4 cruise
 * B6 mapa: 0 ECO, 1 NORMAL, 2 SPORT
 * B7 contador rolante
 */
void can_build_status(can_frame_simple_t *f,
                      uint16_t rpm,
                      uint8_t velocidade,
                      uint8_t tps,
                      int16_t temperatura,
                      bool injecao,
                      bool corte,
                      bool temp_alta,
                      bool launch,
                      bool cruise,
                      mapa_t mapa,
                      uint8_t counter);

/* 0x300 - Painel -> PCM
 * B0 bit0 = corte de ignicao
 * B1 = limite de cruise em km/h (0 = desabilitado)
 * B2 contador/heartbeat
 */
void can_build_panel_cmd(can_frame_simple_t *f,
                         bool corte_ignicao,
                         uint8_t cruise_limite,
                         uint8_t counter);

bool can_parse_panel_cmd(const can_frame_simple_t *f,
                         bool *corte_ignicao,
                         uint8_t *cruise_limite);

#endif
