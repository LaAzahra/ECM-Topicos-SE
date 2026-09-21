/* ============================================================================
 * motor_model.h - Modelo de simulacao do motor (PCM)
 *
 * PROPOSITO
 *   Este arquivo e' C PURO. Ele NAO inclui nada do ESP-IDF, nada de FreeRTOS,
 *   nada de GPIO. Isso e' de proposito: assim voce consegue compilar e testar
 *   este modelo no seu PC com gcc, sem placa nenhuma.
 *
 *   Entra:  posicao do acelerador, botoes, mapa escolhido, comandos da rede
 *   Sai:    RPM, velocidade, temperatura efetiva, flags de alarme
 *
 * RESPONSAVEL: Pessoa B
 * ========================================================================== */

#ifndef MOTOR_MODEL_H
#define MOTOR_MODEL_H

#include <stdint.h>
#include <stdbool.h>

/* --- Limites vindos do PDF (slide 7) ------------------------------------- */
#define RPM_MARCHA_LENTA    800     /* motor ligado e sem acelerar            */
#define RPM_MAXIMO         7000     /* teto da barra de LEDs                  */
#define RPM_CORTE_GIRO     6800     /* acima disso: alarme + corta            */
#define TEMP_ALARME         110     /* acima disso: alarme de superaquecimento*/
#define TEMP_MIN_C           20     /* faixa do potenciometro 2 (sensor ECT)  */
#define TEMP_MAX_C          130

/* --- Mapas de injecao (slide 6) ------------------------------------------ */
typedef enum {
    MAPA_ECO    = 0,
    MAPA_NORMAL = 1,
    MAPA_SPORT  = 2,
    MAPA_QTD    = 3
} mapa_t;

/* ============================================================================
 * ENTRADAS DO MODELO
 * Quem preenche: a Pessoa A (sensores/botoes) e a Pessoa C (comandos da rede).
 * Voce (B) so le' esta struct, nunca escreve nela.
 * ========================================================================== */
typedef struct {
    /* --- Vindo dos perifericos (Pessoa A) --- */
    uint8_t tps_pct;            /* Pot 1: acelerador, 0 a 100 %              */
    int16_t ect_bruto_c;        /* Pot 2: sensor de temperatura, 20 a 130 C  */
    bool    botao_embreagem;    /* Botao 1: corte de torque                  */
    bool    botao_freio;        /* Botao 2: prioridade sobre aceleracao      */
    bool    ignicao_ligada;     /* Botao 3: chave de ignicao                 */
    bool    resfria_forcado;    /* Botao 4: resfriamento forcado             */
    mapa_t  mapa;               /* Encoder giro: Eco / Normal / Sport        */
    bool    launch_control;     /* Encoder clique: launch control ligado     */

    /* --- Vindo da rede CAN, ID 0x300 (Pessoa C) --- */
    bool    can_corte_ignicao;      /* Painel mandou cortar a injecao        */
    uint8_t can_cruise_limite_kmh;  /* Limite do piloto automatico. 0 = off  */
} motor_in_t;

/* ============================================================================
 * ESTADO DO MODELO
 * Os campos "float" sao internos (precisao). Os campos "_out" sao os valores
 * prontos para a barra de LEDs, o OLED e a mensagem CAN.
 * ========================================================================== */
typedef struct {
    /* internos - nao use estes diretamente, use os _out */
    float rpm_f;
    float velocidade_f;
    float resfriamento_f;   /* quanto o botao 4 ja' derrubou a temperatura */

    /* saidas prontas para usar */
    uint16_t rpm;               /* 0 a 7000                                  */
    uint8_t  velocidade_kmh;    /* 0 a 255                                   */
    int16_t  temperatura_c;     /* temperatura efetiva (pot - resfriamento)  */

    /* flags de estado */
    bool injecao_ativa;         /* motor rodando?                            */
    bool corte_giro;            /* RPM passou de 6800 -> buzzer              */
    bool superaquecendo;        /* temperatura passou de 110 C -> buzzer     */
    bool launch_armado;         /* launch control engatado agora             */
    bool cruise_limitando;      /* cruise control esta segurando o motor     */
} motor_t;

/* Zera o modelo. Chame uma vez no boot. */
void motor_init(motor_t *m);

/* Avanca a simulacao em dt_ms milissegundos.
 * Chame periodicamente e SEMPRE com o mesmo dt (ex: a cada 50 ms). */
void motor_update(motor_t *m, const motor_in_t *in, uint32_t dt_ms);

/* Nome do mapa para mostrar no OLED. Ex: "SPORT" */
const char *motor_nome_mapa(mapa_t mapa);

/* Nivel 0..8 da barra de LEDs, proporcional ao RPM. Pronto para a Pessoa A. */
uint8_t motor_nivel_barra(const motor_t *m);

#endif /* MOTOR_MODEL_H */
