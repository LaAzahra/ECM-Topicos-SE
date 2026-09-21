/* ============================================================================
 * pcm_state.h - O "contrato" entre as tres pessoas do grupo
 *
 * Esta struct e' o unico ponto de encontro entre as tres partes do projeto.
 * Ela fica na memoria, protegida por um mutex, e todo mundo conversa por aqui.
 *
 * REGRA DE OURO: cada campo tem UM dono que escreve. Os outros so' leem.
 * Se duas pessoas escreverem no mesmo campo, voces vao passar a noite
 * cacando um bug que nao existe.
 *
 * RESPONSAVEL POR ESTE ARQUIVO: Pessoa B
 * ========================================================================== */

#ifndef PCM_STATE_H
#define PCM_STATE_H

#include <stdint.h>
#include <stdbool.h>
#include "motor_model.h"

typedef struct {
    /* --------------------------------------------------------------------
     * ESCRITO PELA PESSOA A (task de entradas, 20 ms)
     * Lido por B.
     * ------------------------------------------------------------------ */
    uint8_t tps_pct;
    int16_t ect_bruto_c;
    bool    botao_embreagem;
    bool    botao_freio;
    bool    ignicao_ligada;
    bool    resfria_forcado;
    mapa_t  mapa;
    bool    launch_control;

    /* --------------------------------------------------------------------
     * ESCRITO PELA PESSOA B (task do motor, 50 ms)
     * Lido por A (barra de LEDs, buzzer) e por C (OLED, CAN TX).
     * ------------------------------------------------------------------ */
    uint16_t rpm;
    uint8_t  velocidade_kmh;
    int16_t  temperatura_c;
    bool     injecao_ativa;
    bool     corte_giro;
    bool     superaquecendo;
    bool     launch_armado;
    bool     cruise_limitando;
    uint8_t  nivel_barra;        /* 0..8, pronto para a Pessoa A          */

    /* --------------------------------------------------------------------
     * ESCRITO PELA PESSOA C (task de CAN RX)
     * Lido por B.
     * ------------------------------------------------------------------ */
    bool     can_corte_ignicao;
    uint8_t  can_cruise_limite_kmh;
    bool     rede_ok;            /* false = o Painel parou de transmitir  */
} pcm_state_t;

/* Cria o mutex e zera o estado. Chame UMA vez, no comeco do app_main,
 * antes de criar qualquer task. */
void pcm_state_init(void);

/* Trava o estado para uso. SEMPRE chame pcm_state_unlock() depois.
 * Uso tipico:
 *     pcm_state_t *s = pcm_state_lock();
 *     uint16_t rpm = s->rpm;
 *     pcm_state_unlock();
 *
 * Segure o mutex pelo MENOR tempo possivel: copie o que precisa e solte.
 * Nunca desenhe no OLED nem mande frame CAN com o mutex na mao. */
pcm_state_t *pcm_state_lock(void);
void         pcm_state_unlock(void);

#endif /* PCM_STATE_H */
