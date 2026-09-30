#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "motor_model.h"

#define DT 50

static void step(motor_t *m, motor_in_t *in, int ms)
{
    int n = ms / DT;
    for (int i = 0; i < n; ++i)
        motor_update(m, in, DT);
}

static void reset(motor_t *m, motor_in_t *in)
{
    motor_init(m);
    memset(in, 0, sizeof(*in));
    in->ect_bruto_c = 85;
    in->mapa = MAPA_NORMAL;
}

static void test_ignition(void)
{
    motor_t m; motor_in_t in; reset(&m, &in);
    in.tps_pct = 100;
    step(&m, &in, 1000);
    assert(m.rpm == 0);
    assert(!m.injecao_ativa);

    in.ignicao_ligada = true;
    in.tps_pct = 0;
    step(&m, &in, 1000);
    assert(m.rpm >= 780 && m.rpm <= 820);
    assert(m.injecao_ativa);
    printf("[OK] ignicao + marcha lenta\n");
}

static void test_maps(void)
{
    motor_t m; motor_in_t in; reset(&m, &in);
    in.ignicao_ligada = true;
    in.tps_pct = 100;

    in.mapa = MAPA_ECO;
    step(&m, &in, 5000);
    assert(m.rpm <= 4500);

    in.mapa = MAPA_NORMAL;
    step(&m, &in, 3000);
    assert(m.rpm <= 6000);

    in.mapa = MAPA_SPORT;
    step(&m, &in, 3000);
    assert(m.rpm <= RPM_CORTE_GIRO);
    assert(m.corte_giro);

    printf("[OK] mapas ECO/NORMAL/SPORT + corte\n");
}

static void test_brake_and_clutch(void)
{
    motor_t m; motor_in_t in; reset(&m, &in);
    in.ignicao_ligada = true;
    in.tps_pct = 100;
    step(&m, &in, 1500);
    assert(m.rpm > 1000);

    in.botao_freio = true;
    step(&m, &in, 1500);
    assert(m.rpm <= RPM_MARCHA_LENTA + 100);

    in.botao_freio = false;
    in.botao_embreagem = true;
    step(&m, &in, 1000);
    assert(m.rpm <= RPM_MARCHA_LENTA + 100);

    printf("[OK] freio tem prioridade + embreagem corta torque\n");
}

static void test_launch(void)
{
    motor_t m; motor_in_t in; reset(&m, &in);
    in.ignicao_ligada = true;
    in.launch_control = true;
    in.botao_embreagem = true;
    step(&m, &in, 2000);
    assert(m.launch_armado);
    assert(m.rpm >= 3900 && m.rpm <= 4100);
    printf("[OK] Launch Control ~4000 RPM\n");
}

static void test_thermal(void)
{
    motor_t m; motor_in_t in; reset(&m, &in);
    in.ignicao_ligada = true;
    in.tps_pct = 100;
    in.mapa = MAPA_SPORT;
    in.ect_bruto_c = 120;

    step(&m, &in, 20000);
    assert(m.superaquecendo);
    int quente = m.temperatura_c;

    in.resfria_forcado = true;
    step(&m, &in, 10000);
    assert(m.temperatura_c < quente);

    printf("[OK] superaquecimento + resfriamento forcado (%d -> %d C)\n",
           quente, m.temperatura_c);
}

static void test_cruise(void)
{
    motor_t m; motor_in_t in; reset(&m, &in);
    in.ignicao_ligada = true;
    in.tps_pct = 100;
    in.mapa = MAPA_SPORT;
    step(&m, &in, 8000);
    assert(m.velocidade_kmh > 60);

    in.can_cruise_limite_kmh = 40;
    step(&m, &in, 500);
    assert(m.cruise_limitando);

    int v = m.velocidade_kmh;
    step(&m, &in, 3000);
    assert(m.velocidade_kmh < v);

    printf("[OK] Cruise Control por limite CAN\n");
}

static void test_can_cut(void)
{
    motor_t m; motor_in_t in; reset(&m, &in);
    in.ignicao_ligada = true;
    in.tps_pct = 100;
    step(&m, &in, 3000);
    assert(m.rpm > 1000);

    in.can_corte_ignicao = true;
    step(&m, &in, 1000);
    assert(!m.injecao_ativa);
    assert(m.rpm < 4000);

    printf("[OK] corte de ignicao via CAN\n");
}

int main(void)
{
    printf("=== TESTES DO MODELO PCM ===\n");
    test_ignition();
    test_maps();
    test_brake_and_clutch();
    test_launch();
    test_thermal();
    test_cruise();
    test_can_cut();
    printf("=== TODOS OS TESTES DO MODELO PASSARAM ===\n");
    return 0;
}
