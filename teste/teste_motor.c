/* ============================================================================
 * teste_motor.c - Banco de testes do modelo, para rodar NO SEU PC
 *
 * Este arquivo NAO vai para o ESP32. Ele existe so' para voce ver o motor
 * funcionando sem ter placa nenhuma.
 *
 * COMO RODAR (dentro da pasta pcm/):
 *     gcc -Imain main/motor_model.c teste/teste_motor.c -o teste_motor -lm
 *     ./teste_motor
 *
 * No Windows, se voce tiver o MinGW instalado, o comando e' o mesmo.
 * Se nao tiver gcc, o terminal do ESP-IDF tambem traz um.
 * ========================================================================== */

#include <stdio.h>
#include <string.h>
#include "motor_model.h"

#define PASSO_MS 50     /* mesmo periodo da task no ESP32 */

static motor_t   motor;
static motor_in_t entrada;

/* Imprime uma linha da tabela com o estado atual */
static void linha(float t)
{
    char flags[40] = "";
    if (motor.corte_giro)      strcat(flags, "CORTE ");
    if (motor.superaquecendo)  strcat(flags, "QUENTE ");
    if (motor.launch_armado)   strcat(flags, "LAUNCH ");
    if (motor.cruise_limitando)strcat(flags, "CRUISE ");
    if (!motor.injecao_ativa)  strcat(flags, "OFF ");

    printf("%6.2fs | TPS %3d%% | RPM %5u | %3u km/h | %3d C | barra %u | %s\n",
           t, entrada.tps_pct, motor.rpm, motor.velocidade_kmh,
           motor.temperatura_c, motor_nivel_barra(&motor), flags);
}

/* Roda a simulacao por N segundos, imprimindo a cada 0,5 s */
static void avanca(float segundos, float *relogio)
{
    int passos = (int)(segundos * 1000.0f / PASSO_MS);
    for (int i = 0; i < passos; i++) {
        motor_update(&motor, &entrada, PASSO_MS);
        *relogio += PASSO_MS / 1000.0f;
        if (i % (500 / PASSO_MS) == 0) linha(*relogio);
    }
}

static void titulo(const char *s)
{
    printf("\n=== %s ===\n", s);
}

int main(void)
{
    float t = 0.0f;

    motor_init(&motor);
    memset(&entrada, 0, sizeof(entrada));
    entrada.ect_bruto_c = 85;          /* pot 2 numa temperatura normal */
    entrada.mapa        = MAPA_NORMAL;

    titulo("1. Ignicao desligada - nada deve acontecer");
    entrada.tps_pct = 100;             /* pe' no fundo, mas sem ignicao */
    avanca(1.0f, &t);

    titulo("2. Liga a ignicao - deve subir para a marcha lenta (800)");
    entrada.tps_pct = 0;
    entrada.ignicao_ligada = true;
    avanca(1.5f, &t);

    titulo("3. Acelera a 100% no mapa NORMAL - teto em 6000");
    entrada.tps_pct = 100;
    avanca(3.0f, &t);

    titulo("4. Troca para SPORT - deve subir ate' bater o corte de giro");
    entrada.mapa = MAPA_SPORT;
    avanca(3.0f, &t);

    titulo("5. Pisa a embreagem - corte de torque, volta para marcha lenta");
    entrada.botao_embreagem = true;
    avanca(3.0f, &t);

    titulo("6. Solta embreagem e pisa o freio - freio ganha do acelerador");
    entrada.botao_embreagem = false;
    entrada.botao_freio     = true;
    avanca(3.0f, &t);

    titulo("7. Solta o freio, mapa ECO - teto mais baixo (4500)");
    entrada.botao_freio = false;
    entrada.mapa        = MAPA_ECO;
    avanca(4.0f, &t);

    titulo("8. Painel manda limite de cruise em 60 km/h (CAN 0x300)");
    entrada.can_cruise_limite_kmh = 60;
    avanca(4.0f, &t);

    titulo("9. Sensor ECT sobe para 120 C - deve disparar superaquecimento");
    entrada.can_cruise_limite_kmh = 0;
    entrada.ect_bruto_c = 120;
    avanca(1.0f, &t);

    titulo("10. Botao 4: resfriamento forcado - temperatura deve cair");
    entrada.resfria_forcado = true;
    avanca(6.0f, &t);

    titulo("11. Painel manda CORTE DE IGNICAO (CAN 0x300) - motor morre");
    entrada.resfria_forcado  = false;
    entrada.can_corte_ignicao = true;
    avanca(3.0f, &t);

    printf("\nFim dos testes.\n");
    return 0;
}
