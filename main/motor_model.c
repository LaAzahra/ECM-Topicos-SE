/* ============================================================================
 * motor_model.c - A logica do motor simulado
 *
 * COMO LER ESTE ARQUIVO
 *   A funcao motor_update() roda em 6 etapas, em ordem. Cada etapa depende
 *   da anterior. Leia de cima para baixo que faz sentido.
 *
 *   Marcadores "// DECISAO" = ponto onde o PDF nao diz nada e voce escolheu.
 *   Sao esses que o professor pode perguntar. Saiba justificar cada um.
 * ========================================================================== */

#include "motor_model.h"

/* ----------------------------------------------------------------------------
 * PARAMETROS DE CALIBRACAO
 * Mexa aqui para mudar o "feeling" do motor. Sao todos DECISAO sua.
 * -------------------------------------------------------------------------- */

/* Cada mapa de injecao muda o teto de giro e a rapidez da resposta.
 * Eco = economico e preguicoso. Sport = agressivo e solto. */
typedef struct {
    float rpm_teto;       /* RPM maximo que o mapa permite atingir   */
    float subida_rpm_s;   /* quao rapido o RPM sobe, em RPM/segundo  */
    float descida_rpm_s;  /* quao rapido o RPM cai                   */
} mapa_cfg_t;

static const mapa_cfg_t MAPAS[MAPA_QTD] = {
    /* rpm_teto, subida, descida */
    {  4500.0f,  1800.0f, 2500.0f },   /* ECO    - segura o giro          */
    {  6000.0f,  3200.0f, 3000.0f },   /* NORMAL - equilibrado            */
    {  7000.0f,  5500.0f, 3500.0f }    /* SPORT  - solta tudo             */
};

#define RPM_LAUNCH            4000.0f  /* DECISAO: giro preso no launch control */
#define RPM_HISTERESE_CORTE    300.0f  /* evita o alarme piscar na fronteira    */

/* Conversao RPM -> velocidade. Calibrado para que o teto de 7000 RPM
 * corresponda a ~180 km/h. DECISAO: representa uma marcha unica fixa. */
#define K_RPM_PARA_KMH        0.029f

#define ACEL_KMH_S            25.0f    /* ganho de velocidade acelerando   */
#define INERCIA_KMH_S          8.0f    /* perda de velocidade so' rolando  */
#define FREIO_KMH_S           45.0f    /* perda de velocidade freando      */

/* Resfriamento forcado (Botao 4). DECISAO: o PDF nao diz o que ele faz,
 * entao ele derruba a leitura do sensor ate' 15 C, progressivamente. */
#define RESFRIA_MAX_C         15.0f
#define RESFRIA_TAXA_C_S       3.0f    /* quao rapido esfria  */
#define REAQUECE_TAXA_C_S      1.0f    /* quao rapido volta   */

/* ----------------------------------------------------------------------------
 * Funcoes auxiliares
 * -------------------------------------------------------------------------- */

/* Move "atual" na direcao de "alvo", no maximo "passo". Nunca passa do alvo.
 * E' isso que faz o RPM subir suave em vez de pular de 800 para 5000. */
static float aproxima(float atual, float alvo, float passo)
{
    if (atual < alvo) {
        atual += passo;
        if (atual > alvo) atual = alvo;
    } else if (atual > alvo) {
        atual -= passo;
        if (atual < alvo) atual = alvo;
    }
    return atual;
}

static float limita(float v, float min, float max)
{
    if (v < min) return min;
    if (v > max) return max;
    return v;
}

/* ----------------------------------------------------------------------------
 * API
 * -------------------------------------------------------------------------- */

void motor_init(motor_t *m)
{
    m->rpm_f          = 0.0f;
    m->velocidade_f   = 0.0f;
    m->resfriamento_f = 0.0f;

    m->rpm            = 0;
    m->velocidade_kmh = 0;
    m->temperatura_c  = TEMP_MIN_C;

    m->injecao_ativa   = false;
    m->corte_giro      = false;
    m->superaquecendo  = false;
    m->launch_armado   = false;
    m->cruise_limitando = false;
}

void motor_update(motor_t *m, const motor_in_t *in, uint32_t dt_ms)
{
    const float dt = (float)dt_ms / 1000.0f;   /* passo de tempo em segundos */

    /* protege contra um mapa invalido vindo do encoder */
    mapa_cfg_t cfg = MAPAS[(in->mapa < MAPA_QTD) ? in->mapa : MAPA_NORMAL];

    /* ========================================================================
     * ETAPA 1 - A ignicao esta' realmente ligada?
     * O Painel pode mandar cortar a injecao pelo CAN 0x300 (slide 8). Esse
     * comando tem poder de veto sobre a chave fisica.
     * ====================================================================== */
    const bool ignicao = in->ignicao_ligada && !in->can_corte_ignicao;

    /* ========================================================================
     * ETAPA 2 - Quanto de acelerador realmente vale?
     * A ordem importa. O freio tem PRIORIDADE sobre a aceleracao (slide 5),
     * entao ele zera o pedido mesmo com o pot no maximo.
     * ====================================================================== */
    float tps = (float)in->tps_pct;

    if (!ignicao) {
        tps = 0.0f;
    }
    if (in->botao_freio) {
        tps = 0.0f;                    /* freio manda mais que o acelerador */
    }

    /* Cruise control: se o Painel mandou um limite e ja' passamos dele,
     * o PCM tira o pe' sozinho (slide 8). */
    m->cruise_limitando = false;
    if (in->can_cruise_limite_kmh > 0 &&
        m->velocidade_f > (float)in->can_cruise_limite_kmh) {
        tps = 0.0f;
        m->cruise_limitando = true;
    }

    /* ========================================================================
     * ETAPA 3 - Qual o RPM que o motor esta' TENTANDO atingir?
     * Ainda nao e' o RPM real: e' o alvo. A etapa 4 caminha ate' ele.
     * ====================================================================== */

    /* Launch control so' engata com o motor ligado e a embreagem pisada. */
    m->launch_armado = in->launch_control && in->botao_embreagem && ignicao;

    float rpm_alvo;

    if (!ignicao) {
        rpm_alvo = 0.0f;                       /* motor desligado, morre    */
    } else if (m->launch_armado) {
        rpm_alvo = RPM_LAUNCH;                 /* giro preso esperando largada */
    } else if (in->botao_embreagem) {
        /* DECISAO: "corte de torque" (slide 5) -> o motor volta pra marcha
         * lenta. Uma alternativa seria deixar ele girar livre com o pedal.
         * Escolhi marcha lenta porque e' o comportamento mais seguro e mais
         * facil de demonstrar. */
        rpm_alvo = (float)RPM_MARCHA_LENTA;
    } else {
        /* Caso normal: interpola entre marcha lenta e o teto do mapa. */
        rpm_alvo = (float)RPM_MARCHA_LENTA
                 + (cfg.rpm_teto - (float)RPM_MARCHA_LENTA) * (tps / 100.0f);
    }

    /* ========================================================================
     * ETAPA 4 - Caminha o RPM real ate' o alvo, com rampa
     * Sem isso o tacometro pula e fica feio. A rampa e' o que da' a sensacao
     * de inercia do motor, e e' o que diferencia Eco de Sport.
     * ====================================================================== */
    const float taxa = (rpm_alvo > m->rpm_f) ? cfg.subida_rpm_s
                                             : cfg.descida_rpm_s;
    m->rpm_f = aproxima(m->rpm_f, rpm_alvo, taxa * dt);

    /* Corte de giro: passou de 6800, o limitador puxa de volta (slide 7).
     * A histerese evita que o alarme fique ligando e desligando na fronteira. */
    if (m->rpm_f > (float)RPM_CORTE_GIRO) {
        m->corte_giro = true;
        m->rpm_f -= cfg.descida_rpm_s * 2.0f * dt;   /* puxada forte */
    } else if (m->rpm_f < (float)RPM_CORTE_GIRO - RPM_HISTERESE_CORTE) {
        m->corte_giro = false;
    }

    m->rpm_f = limita(m->rpm_f, 0.0f, (float)RPM_MAXIMO);

    /* ========================================================================
     * ETAPA 5 - Velocidade derivada do RPM
     * Importante: a BCM (grupo 2) e o Painel (grupo 3) dependem deste valor.
     * A BCM tranca as portas acima de 20 km/h (slide 13).
     * ====================================================================== */
    float vel_alvo;

    if (!ignicao || in->botao_embreagem) {
        vel_alvo = 0.0f;               /* sem tracao: o carro so' desacelera */
    } else {
        vel_alvo = (m->rpm_f - (float)RPM_MARCHA_LENTA) * K_RPM_PARA_KMH;
        if (vel_alvo < 0.0f) vel_alvo = 0.0f;
    }
    if (in->botao_freio) {
        vel_alvo = 0.0f;
    }

    float taxa_vel;
    if (vel_alvo > m->velocidade_f)      taxa_vel = ACEL_KMH_S;
    else if (in->botao_freio)            taxa_vel = FREIO_KMH_S;
    else                                 taxa_vel = INERCIA_KMH_S;

    m->velocidade_f = aproxima(m->velocidade_f, vel_alvo, taxa_vel * dt);
    m->velocidade_f = limita(m->velocidade_f, 0.0f, 255.0f);

    /* ========================================================================
     * ETAPA 6 - Temperatura
     * A leitura BRUTA vem do potenciometro 2 (o sensor ECT, slide 4).
     * O botao 4 aplica um resfriamento por cima dessa leitura.
     * ====================================================================== */
    if (in->resfria_forcado) {
        m->resfriamento_f = aproxima(m->resfriamento_f, RESFRIA_MAX_C,
                                     RESFRIA_TAXA_C_S * dt);
    } else {
        m->resfriamento_f = aproxima(m->resfriamento_f, 0.0f,
                                     REAQUECE_TAXA_C_S * dt);
    }

    float temp = (float)in->ect_bruto_c - m->resfriamento_f;
    temp = limita(temp, (float)TEMP_MIN_C, (float)TEMP_MAX_C);

    m->superaquecendo = (temp > (float)TEMP_ALARME);

    /* ========================================================================
     * Converte tudo para as saidas inteiras que os outros modulos consomem
     * ====================================================================== */
    m->rpm            = (uint16_t)(m->rpm_f + 0.5f);
    m->velocidade_kmh = (uint8_t)(m->velocidade_f + 0.5f);
    m->temperatura_c  = (int16_t)(temp + 0.5f);
    m->injecao_ativa  = ignicao && (m->rpm > 0);
}

const char *motor_nome_mapa(mapa_t mapa)
{
    switch (mapa) {
        case MAPA_ECO:    return "ECO";
        case MAPA_SPORT:  return "SPORT";
        case MAPA_NORMAL:
        default:          return "NORMAL";
    }
}

uint8_t motor_nivel_barra(const motor_t *m)
{
    /* A barra representa a faixa util: 800 (apagada) ate' 7000 (cheia). */
    if (m->rpm <= RPM_MARCHA_LENTA) return 0;

    const uint32_t faixa = RPM_MAXIMO - RPM_MARCHA_LENTA;
    uint32_t nivel = ((uint32_t)(m->rpm - RPM_MARCHA_LENTA) * 8u + faixa / 2u)
                     / faixa;

    return (nivel > 8u) ? 8u : (uint8_t)nivel;
}
