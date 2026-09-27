#ifndef PCM_H
#define PCM_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MAPA_ECO = 0,
    MAPA_NORMAL,
    MAPA_SPORT,
    MAPA_QTD
} mapa_injecao_t;

typedef struct {

    float rpm;
    float tps;
    float ect;

    bool dados_validos;

} dados_motor_t;

typedef struct {

    float tps;
    float ect;

} dados_adc_t;

typedef struct {

    dados_motor_t motor;

    bool embreagem;
    bool freio;
    bool ignicao;
    bool regeneracao;

    bool corte_torque;
    bool freio_prioridade;
    bool injecao_habilitada;
    bool resfriamento_forcado;

    bool corte_giro;
    bool superaquecimento;

    mapa_injecao_t mapa_atual;

    bool launch_control;

} pcm_t;

void pcm_init(pcm_t *pcm);
void pcm_atualizar(pcm_t *pcm,const dados_motor_t *dados);
void pcm_set_embreagem(pcm_t *pcm,bool estado);
void pcm_set_freio(pcm_t *pcm,bool estado);
void pcm_toggle_ignicao(pcm_t *pcm);
void pcm_toggle_regeneracao(pcm_t *pcm);
void pcm_toggle_launch_control(pcm_t *pcm);
void pcm_mapa_incrementar(pcm_t *pcm);
void pcm_mapa_decrementar(pcm_t *pcm);
const char *pcm_nome_mapa(mapa_injecao_t mapa);

#endif
