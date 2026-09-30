#include "motor_model.h"

typedef struct {
    float rpm_teto;
    float subida_rpm_s;
    float descida_rpm_s;
} mapa_cfg_t;

static const mapa_cfg_t MAPAS[MAPA_QTD] = {
    {4500.0f, 1800.0f, 2500.0f},  /* ECO */
    {6000.0f, 3200.0f, 3000.0f},  /* NORMAL */
    {7000.0f, 5500.0f, 3500.0f}   /* SPORT */
};

#define RPM_LAUNCH             4000.0f
#define RPM_HISTERESE_CORTE     300.0f
#define K_RPM_PARA_KMH           0.029f
#define ACEL_KMH_S               25.0f
#define INERCIA_KMH_S             8.0f
#define FREIO_KMH_S              45.0f

/* Dinamica termica: o potenciometro e a leitura-base do ECT.
 * O motor tambem pode aquecer acima dessa leitura em carga alta.
 * O valor final continua limitado a 20..130 C. */
#define TEMP_CARGA_GANHO_C_S      8.0f
#define TEMP_AMBIENTE_PUXA_C_S    0.80f
#define TEMP_RESFRIA_C_S          4.0f
#define RESFRIA_MAX_C             15.0f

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

void motor_init(motor_t *m)
{
    if (!m) return;

    m->rpm_f = 0.0f;
    m->velocidade_f = 0.0f;
    m->resfriamento_f = 0.0f;
    m->temperatura_f = TEMP_MIN_C;
    m->rpm = 0;
    m->velocidade_kmh = 0;
    m->temperatura_c = TEMP_MIN_C;
    m->injecao_ativa = false;
    m->corte_giro = false;
    m->superaquecendo = false;
    m->launch_armado = false;
    m->cruise_limitando = false;
}

void motor_update(motor_t *m, const motor_in_t *in, uint32_t dt_ms)
{
    if (!m || !in || dt_ms == 0) return;

    const float dt = (float)dt_ms / 1000.0f;
    const mapa_t mapa = (in->mapa < MAPA_QTD) ? in->mapa : MAPA_NORMAL;
    const mapa_cfg_t cfg = MAPAS[mapa];

    /* CAN 0x300 tem veto sobre a ignicao fisica. */
    const bool ignicao = in->ignicao_ligada && !in->can_corte_ignicao;

    float tps = (float)in->tps_pct;
    if (!ignicao || in->botao_freio) tps = 0.0f;

    m->cruise_limitando = false;
    if (in->can_cruise_limite_kmh > 0 &&
        m->velocidade_f > (float)in->can_cruise_limite_kmh) {
        /* Histerese simples: corta somente acima do limite e deixa a
         * dinamica do veiculo reduzir a velocidade suavemente. */
        tps = 0.0f;
        m->cruise_limitando = true;
    }

    m->launch_armado =
        in->launch_control &&
        in->botao_embreagem &&
        ignicao;

    float rpm_alvo;

    if (!ignicao) {
        rpm_alvo = 0.0f;
    } else if (m->launch_armado) {
        rpm_alvo = RPM_LAUNCH;
    } else if (in->botao_embreagem) {
        rpm_alvo = (float)RPM_MARCHA_LENTA;
    } else {
        rpm_alvo = (float)RPM_MARCHA_LENTA +
                   (cfg.rpm_teto - RPM_MARCHA_LENTA) * (tps / 100.0f);
    }

    const float taxa_rpm =
        (rpm_alvo >= m->rpm_f) ? cfg.subida_rpm_s : cfg.descida_rpm_s;

    m->rpm_f = aproxima(m->rpm_f, rpm_alvo, taxa_rpm * dt);

    if (m->rpm_f > RPM_CORTE_GIRO) {
        m->corte_giro = true;
        m->rpm_f -= cfg.descida_rpm_s * 2.0f * dt;
    } else if (m->rpm_f < RPM_CORTE_GIRO - RPM_HISTERESE_CORTE) {
        m->corte_giro = false;
    }

    m->rpm_f = limita(m->rpm_f, 0.0f, RPM_MAXIMO);

    float vel_alvo = 0.0f;
    if (ignicao && !in->botao_embreagem) {
        vel_alvo = (m->rpm_f - RPM_MARCHA_LENTA) * K_RPM_PARA_KMH;
        if (vel_alvo < 0.0f) vel_alvo = 0.0f;
    }

    float taxa_vel;
    if (in->botao_freio) {
        taxa_vel = FREIO_KMH_S;
        vel_alvo = 0.0f;
    } else if (vel_alvo > m->velocidade_f) {
        taxa_vel = ACEL_KMH_S;
    } else {
        taxa_vel = INERCIA_KMH_S;
    }

    m->velocidade_f = aproxima(m->velocidade_f, vel_alvo, taxa_vel * dt);
    m->velocidade_f = limita(m->velocidade_f, 0.0f, 255.0f);

    /* ECT:
     * - ect_bruto_c representa o potenciometro;
     * - carga alta aumenta a temperatura;
     * - sem carga a temperatura tende de volta ao valor do potenciometro;
     * - botao 4 aplica resfriamento adicional por um periodo. */
    float base = limita((float)in->ect_bruto_c, TEMP_MIN_C, TEMP_MAX_C);
    float carga = (float)in->tps_pct / 100.0f;

    if (!ignicao) {
        m->resfriamento_f = aproxima(
            m->resfriamento_f, 0.0f, 2.0f * dt);
    } else if (in->resfria_forcado) {
        m->resfriamento_f = aproxima(
            m->resfriamento_f, RESFRIA_MAX_C, TEMP_RESFRIA_C_S * dt);
    } else {
        m->resfriamento_f = aproxima(
            m->resfriamento_f, 0.0f, 1.0f * dt);
    }

    /* Com carga, a temperatura interna sobe acima da leitura-base. */
    static const float MAX_CARGA_EXTRA = 12.0f;
    float alvo_termico = base + carga * MAX_CARGA_EXTRA;

    if (m->rpm_f > 5500.0f)
        alvo_termico += 4.0f;

    /* Resfriamento forcado desloca o alvo termico para baixo. */
    alvo_termico -= m->resfriamento_f;
    alvo_termico = limita(alvo_termico, (float)TEMP_MIN_C, (float)TEMP_MAX_C);

    /* Resfriamento natural puxa em direcao ao potenciometro. */
    float temp = m->temperatura_f;

    temp = aproxima(temp, alvo_termico,
                    (temp < alvo_termico ? TEMP_CARGA_GANHO_C_S
                                         : TEMP_AMBIENTE_PUXA_C_S) * dt);

    temp = limita(temp, TEMP_MIN_C, TEMP_MAX_C);

    m->superaquecendo = temp > TEMP_ALARME;

    m->rpm = (uint16_t)(m->rpm_f + 0.5f);
    m->velocidade_kmh = (uint8_t)(m->velocidade_f + 0.5f);
    m->temperatura_f = temp;
    m->temperatura_c = (int16_t)(temp + 0.5f);
    m->injecao_ativa = ignicao && m->rpm > 0;
}

const char *motor_nome_mapa(mapa_t mapa)
{
    switch (mapa) {
        case MAPA_ECO: return "ECO";
        case MAPA_SPORT: return "SPORT";
        case MAPA_NORMAL:
        default: return "NORMAL";
    }
}

uint8_t motor_nivel_barra(const motor_t *m)
{
    if (!m || m->rpm <= RPM_MARCHA_LENTA) return 0;

    const uint32_t faixa = RPM_MAXIMO - RPM_MARCHA_LENTA;
    uint32_t nivel =
        ((uint32_t)(m->rpm - RPM_MARCHA_LENTA) * 8u + faixa / 2u) / faixa;

    return (nivel > 8u) ? 8u : (uint8_t)nivel;
}
