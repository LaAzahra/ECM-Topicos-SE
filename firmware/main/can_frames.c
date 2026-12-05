#include "can_frames.h"

#include <string.h>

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
                      uint8_t counter)
{
    if (!f) return;

    memset(f, 0, sizeof(*f));
    f->id = CAN_ID_PCM_STATUS;
    f->dlc = CAN_DLC_STATUS;

    f->data[0] = (uint8_t)(rpm & 0xFF);
    f->data[1] = (uint8_t)((rpm >> 8) & 0xFF);
    f->data[2] = velocidade;
    f->data[3] = tps;

    int temp_encoded = temperatura + 40;
    if (temp_encoded < 0) temp_encoded = 0;
    if (temp_encoded > 255) temp_encoded = 255;
    f->data[4] = (uint8_t)temp_encoded;

    f->data[5] =
        (injecao ? 1u : 0u) |
        (corte ? 2u : 0u) |
        (temp_alta ? 4u : 0u) |
        (launch ? 8u : 0u) |
        (cruise ? 16u : 0u);

    f->data[6] = (uint8_t)mapa;
    f->data[7] = counter;
}

void can_build_panel_cmd(can_frame_simple_t *f,
                         bool corte_ignicao,
                         uint8_t cruise_limite,
                         uint8_t counter)
{
    if (!f) return;

    memset(f, 0, sizeof(*f));
    f->id = CAN_ID_PANEL_CMD;
    f->dlc = CAN_DLC_CMD;
    f->data[0] = corte_ignicao ? 1u : 0u;
    f->data[1] = cruise_limite;
    f->data[2] = counter;
}

bool can_parse_panel_cmd(const can_frame_simple_t *f,
                         bool *corte_ignicao,
                         uint8_t *cruise_limite)
{
    if (!f || !corte_ignicao || !cruise_limite) return false;
    if (f->id != CAN_ID_PANEL_CMD || f->dlc < 2) return false;

    *corte_ignicao = (f->data[0] & 0x01u) != 0;
    *cruise_limite = f->data[1];

    return true;
}
