#include "pcm.h"
#include <stddef.h>

#define RPM_CORTE_GIRO       6800.0f
#define ECT_SUPERAQUECIMENTO 110.0f

void pcm_init(pcm_t *pcm){
    if (pcm == NULL) {
        return;
    }

    pcm->motor.rpm = 0.0f;
    pcm->motor.tps = 0.0f;
    pcm->motor.ect = 0.0f;

    pcm->motor.dados_validos = false;

    pcm->embreagem = false;
    pcm->freio = false;
    pcm->ignicao = false;
    pcm->regeneracao = false;

    pcm->corte_torque = false;
    pcm->freio_prioridade = false;
    pcm->injecao_habilitada = false;
    pcm->resfriamento_forcado = false;

    pcm->corte_giro = false;
    pcm->superaquecimento = false;

    pcm->mapa_atual = MAPA_NORMAL;

    pcm->launch_control = false;
}

void pcm_atualizar(pcm_t *pcm,const dados_motor_t *dados){
    if (pcm == NULL || dados == NULL) {
        return;
    }

    pcm->motor = *dados;

    if (!pcm->motor.dados_validos) {

        pcm->corte_giro = false;
        pcm->superaquecimento = false;
        return;
    }

    pcm->corte_giro = pcm->motor.rpm > RPM_CORTE_GIRO;

    pcm->superaquecimento = pcm->motor.ect > ECT_SUPERAQUECIMENTO;

    pcm->corte_torque = pcm->embreagem;

    pcm->freio_prioridade = pcm->freio;

    pcm->injecao_habilitada = pcm->ignicao;

    pcm->resfriamento_forcado = pcm->regeneracao;
}

void pcm_set_embreagem(pcm_t *pcm,bool estado){
    if (pcm == NULL) {
        return;
    }

    pcm->embreagem = estado;
    pcm->corte_torque = estado;
}

void pcm_set_freio(pcm_t *pcm,bool estado){
    if (pcm == NULL) {
        return;
    }

    pcm->freio = estado;
    pcm->freio_prioridade = estado;
}

void pcm_toggle_ignicao(pcm_t *pcm){
    if (pcm == NULL) {
        return;
    }

    pcm->ignicao = !pcm->ignicao;
    pcm->injecao_habilitada = pcm->ignicao;
}

void pcm_toggle_regeneracao(pcm_t *pcm){
    if (pcm == NULL) {
        return;
    }

    pcm->regeneracao = !pcm->regeneracao;
    pcm->resfriamento_forcado = pcm->regeneracao;
}

void pcm_toggle_launch_control(pcm_t *pcm){
    if (pcm == NULL) {
        return;
    }

    pcm->launch_control = !pcm->launch_control;
}

void pcm_mapa_incrementar(pcm_t *pcm){
    if (pcm == NULL) {
        return;
    }

    pcm->mapa_atual++;

    if (pcm->mapa_atual >= MAPA_QTD) {
        pcm->mapa_atual = MAPA_ECO;
    }
}

void pcm_mapa_decrementar( pcm_t *pcm){
    if (pcm == NULL) {
        return;
    }

    if (pcm->mapa_atual == MAPA_ECO) {
        pcm->mapa_atual = MAPA_SPORT;
    } else {
        pcm->mapa_atual--;
    }
}

const char *pcm_nome_mapa(mapa_injecao_t mapa) {
    switch (mapa) {

        case MAPA_ECO:
            return "ECO";

        case MAPA_NORMAL:
            return "NORMAL";

        case MAPA_SPORT:
            return "SPORT";

        default:
            return "NORMAL";
    }
}
