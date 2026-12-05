#ifndef MOTOR_MODEL_H
#define MOTOR_MODEL_H

#include <stdint.h>
#include <stdbool.h>

#define RPM_MARCHA_LENTA 800
#define RPM_MAXIMO       7000
#define RPM_CORTE_GIRO   6800

#define TEMP_MIN_C       20
#define TEMP_MAX_C       130
#define TEMP_ALARME      110

typedef enum {
    MAPA_ECO = 0,
    MAPA_NORMAL = 1,
    MAPA_SPORT = 2,
    MAPA_QTD = 3
} mapa_t;

typedef struct {
    uint8_t tps_pct;
    int16_t ect_bruto_c;
    bool botao_embreagem;
    bool botao_freio;
    bool ignicao_ligada;
    bool resfria_forcado;
    mapa_t mapa;
    bool launch_control;

    bool can_corte_ignicao;
    uint8_t can_cruise_limite_kmh;
} motor_in_t;

typedef struct {
    float rpm_f;
    float velocidade_f;
    float resfriamento_f;
    float temperatura_f;

    uint16_t rpm;
    uint8_t velocidade_kmh;
    int16_t temperatura_c;

    bool injecao_ativa;
    bool corte_giro;
    bool superaquecendo;
    bool launch_armado;
    bool cruise_limitando;
} motor_t;

void motor_init(motor_t *m);
void motor_update(motor_t *m, const motor_in_t *in, uint32_t dt_ms);
const char *motor_nome_mapa(mapa_t mapa);
uint8_t motor_nivel_barra(const motor_t *m);

#endif
