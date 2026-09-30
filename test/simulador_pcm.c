#define _POSIX_C_SOURCE 200809L

/*
 * simulador_pcm.c
 *
 * Simulador interativo do PCM para rodar no PC/WSL sem ESP32.
 * Usa a mesma motor_model.c e can_frames.c do firmware.
 *
 * Comandos principais:
 *   status                 mostra painel virtual
 *   tps 0..100             ajusta TPS
 *   ect 20..130            ajusta ECT bruto
 *   btn1 / btn2            alterna embreagem / freio
 *   btn3 / ign             alterna ignicao
 *   btn4                   dispara resfriamento forcado por 10 s
 *   map eco|normal|sport   troca mapa
 *   launch on|off          ativa/desativa Launch Control
 *   can cut on|off         envia comando 0x300 de corte
 *   can cruise 60          envia comando 0x300 com limite de 60 km/h
 *   can clear              limpa comandos CAN
 *   can100                 mostra o frame 0x100 atual
 *   can300 ...             mostra um frame 0x300 e sua interpretacao
 *   step 1000              avanca 1000 ms sem esperar tempo real
 *   run 10                 simula 10 s em tempo real
 *   bell on|off            ativa/desativa o beep do terminal
 *   help                   mostra ajuda
 *   reset                  volta ao estado inicial
 *   quit                   sai
 */

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#endif
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#define strcasecmp _stricmp
static void sleep_ms(unsigned ms) { Sleep(ms); }
#else
#include <unistd.h>
static void sleep_ms(unsigned ms) {
    struct timespec ts;
    ts.tv_sec = (time_t)(ms / 1000u);
    ts.tv_nsec = (long)(ms % 1000u) * 1000000L;
    nanosleep(&ts, NULL);
}
#endif

#include "motor_model.h"
#include "can_frames.h"

#define DT_MS 50u
#define COOLING_MS 10000u
#define DISPLAY_EVERY_MS 500u
#define BUZZER_HALF_PERIOD_MS 250u

static motor_t motor;
static motor_in_t in;
static uint32_t cooling_remaining_ms;
static uint32_t sim_time_ms;
static uint8_t can_counter;
static bool rede_ok;
static bool bell_enabled;
static bool buzzer_phase;
static uint32_t buzzer_timer_ms;

static const char *onoff(bool v) { return v ? "ON" : "OFF"; }

static void trim(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    size_t start = 0;
    while (s[start] && isspace((unsigned char)s[start])) start++;
    if (start) memmove(s, s + start, strlen(s + start) + 1);
}

static void clear_screen(void)
{
    /* ANSI funciona no terminal do VS Code/WSL. Se nao funcionar, nao afeta a simulacao. */
    printf("\033[2J\033[H");
}

static void reset_sim(void)
{
    memset(&in, 0, sizeof(in));
    in.ect_bruto_c = 85;
    in.mapa = MAPA_NORMAL;
    in.ignicao_ligada = false;
    motor_init(&motor);
    cooling_remaining_ms = 0;
    sim_time_ms = 0;
    can_counter = 0;
    rede_ok = false;
    buzzer_phase = false;
    buzzer_timer_ms = 0;
}

static void print_led_bar(void)
{
    uint8_t n = motor_nivel_barra(&motor);
    printf("[");
    for (uint8_t i = 0; i < 8; ++i)
        printf(i < n ? "#" : ".");
    printf("]");
}

static void print_oled(void)
{
    printf("\n+------------------------+\n");
    printf("|       OLED 128x64      |\n");
    printf("| RPM: %5u             |\n", motor.rpm);
    printf("| TPS: %3u %%             |\n", in.tps_pct);
    printf("| ECT: %3d C             |\n", motor.temperatura_c);
    printf("| MAP: %-6s             |\n", motor_nome_mapa(in.mapa));
    printf("| LC : %-3s              |\n", onoff(motor.launch_armado));
    printf("| CAN: %-3s              |\n", rede_ok ? "OK" : "SEM");
    printf("+------------------------+\n");
}

static void print_status(void)
{
    bool alarm = motor.superaquecendo || motor.corte_giro;

    printf("\n============================================================\n");
    printf("                    PCM - SIMULADOR\n");
    printf("============================================================\n");
    printf("Tempo: %6.2f s\n", sim_time_ms / 1000.0);
    printf("\n[ENTRADAS]\n");
    printf(" TPS:          %3u %%\n", in.tps_pct);
    printf(" ECT bruto:    %3d C\n", in.ect_bruto_c);
    printf(" Embreagem:    %s\n", onoff(in.botao_embreagem));
    printf(" Freio:        %s\n", onoff(in.botao_freio));
    printf(" Ignicao:      %s\n", onoff(in.ignicao_ligada));
    printf(" Resfriamento: %s\n", onoff(in.resfria_forcado));
    printf(" Mapa:         %s\n", motor_nome_mapa(in.mapa));
    printf(" Launch:       %s\n", onoff(in.launch_control));

    printf("\n[MOTOR]\n");
    printf(" RPM:          %4u\n", motor.rpm);
    printf(" Velocidade:   %3u km/h\n", motor.velocidade_kmh);
    printf(" Temperatura:  %3d C\n", motor.temperatura_c);
    printf(" Injecao:      %s\n", onoff(motor.injecao_ativa));
    printf(" Corte giro:   %s\n", onoff(motor.corte_giro));
    printf(" Temp. alta:   %s\n", onoff(motor.superaquecendo));
    printf(" Launch armado:%s\n", onoff(motor.launch_armado));
    printf(" Cruise limit.:%s\n", onoff(motor.cruise_limitando));

    printf("\n[CAN 0x300 RECEBIDO]\n");
    printf(" Corte ignicao:%s\n", onoff(in.can_corte_ignicao));
    printf(" Cruise limite:%u km/h\n", in.can_cruise_limite_kmh);
    printf(" Rede:         %s\n", rede_ok ? "OK" : "SEM COMANDO");

    printf("\n[SAIDAS]\n");
    printf(" LEDs:         ");
    print_led_bar();
    printf("\n");
    printf(" Buzzer:       %s\n", alarm ? (buzzer_phase ? "BIP" : "silencio") : "OFF");
    if (alarm) {
        if (motor.superaquecendo) printf("               motivo: TEMP > %d C\n", TEMP_ALARME);
        if (motor.corte_giro) printf("               motivo: RPM > %d\n", RPM_CORTE_GIRO);
    }
    printf("\n");
    print_oled();
    printf("============================================================\n");
}

static void print_can100(void)
{
    can_frame_simple_t f;
    can_build_status(&f,
                     motor.rpm,
                     motor.velocidade_kmh,
                     in.tps_pct,
                     motor.temperatura_c,
                     motor.injecao_ativa,
                     motor.corte_giro,
                     motor.superaquecendo,
                     motor.launch_armado,
                     motor.cruise_limitando,
                     in.mapa,
                     can_counter++);

    printf("CAN TX 0x%03X DLC=%u DATA:", f.id, f.dlc);
    for (uint8_t i = 0; i < f.dlc; ++i) printf(" %02X", f.data[i]);
    printf("\n");
}

static void print_can300(bool cut, uint8_t cruise, uint8_t counter)
{
    can_frame_simple_t f;
    bool parsed_cut = false;
    uint8_t parsed_cruise = 0;

    can_build_panel_cmd(&f, cut, cruise, counter);
    printf("CAN TX 0x%03X DLC=%u DATA:", f.id, f.dlc);
    for (uint8_t i = 0; i < f.dlc; ++i) printf(" %02X", f.data[i]);
    printf("\n");

    if (can_parse_panel_cmd(&f, &parsed_cut, &parsed_cruise)) {
        in.can_corte_ignicao = parsed_cut;
        in.can_cruise_limite_kmh = parsed_cruise;
        rede_ok = true;
        printf("PCM RX: corte=%s, cruise=%u km/h\n",
               onoff(parsed_cut), parsed_cruise);
    }
}

static void buzzer_update(uint32_t dt)
{
    bool alarm = motor.superaquecendo || motor.corte_giro;
    if (!alarm) {
        buzzer_phase = false;
        buzzer_timer_ms = 0;
        return;
    }

    buzzer_timer_ms += dt;
    if (buzzer_timer_ms >= BUZZER_HALF_PERIOD_MS) {
        buzzer_timer_ms -= BUZZER_HALF_PERIOD_MS;
        buzzer_phase = !buzzer_phase;
        if (buzzer_phase) {
            if (bell_enabled) printf("\a");
            printf("[BUZZER] BIP");
            if (motor.superaquecendo) printf(" - superaquecimento");
            if (motor.corte_giro) printf(" - corte de giro");
            printf("\n");
        }
        fflush(stdout);
    }
}

static void simulation_step(uint32_t dt)
{
    if (cooling_remaining_ms > 0) {
        in.resfria_forcado = true;
        if (cooling_remaining_ms > dt) cooling_remaining_ms -= dt;
        else cooling_remaining_ms = 0;
    } else {
        in.resfria_forcado = false;
    }

    motor_update(&motor, &in, dt);
    sim_time_ms += dt;
    buzzer_update(dt);
}

static void simulate(uint32_t total_ms, bool realtime)
{
    uint32_t elapsed = 0;
    uint32_t display_timer = 0;

    printf("Simulando %.2f s (%s)...\n", total_ms / 1000.0,
           realtime ? "tempo real" : "sem espera");

    while (elapsed < total_ms) {
        uint32_t dt = DT_MS;
        if (total_ms - elapsed < dt) dt = total_ms - elapsed;
        simulation_step(dt);
        elapsed += dt;
        display_timer += dt;

        if (display_timer >= DISPLAY_EVERY_MS || elapsed >= total_ms) {
            display_timer = 0;
            printf("t=%6.2fs | RPM=%4u | V=%3ukm/h | TPS=%3u%% | ECT=%3dC | MAP=%-6s | ",
                   sim_time_ms / 1000.0,
                   motor.rpm,
                   motor.velocidade_kmh,
                   in.tps_pct,
                   motor.temperatura_c,
                   motor_nome_mapa(in.mapa));
            print_led_bar();
            if (motor.superaquecendo) printf(" | TEMP_ALTA");
            if (motor.corte_giro) printf(" | CORTE_GIRO");
            if (motor.cruise_limitando) printf(" | CRUISE_LIMIT");
            printf("\n");
        }

        if (realtime) sleep_ms(dt);
    }
}

static int parse_u32(const char *s, uint32_t *out)
{
    char *end = NULL;
    unsigned long v;
    if (!s || !*s) return 0;
    v = strtoul(s, &end, 10);
    if (*end != '\0') return 0;
    *out = (uint32_t)v;
    return 1;
}

static int parse_bool(const char *s, bool *out)
{
    if (!s) return 0;
    if (!strcasecmp(s, "on") || !strcasecmp(s, "1") || !strcasecmp(s, "true")) {
        *out = true; return 1;
    }
    if (!strcasecmp(s, "off") || !strcasecmp(s, "0") || !strcasecmp(s, "false")) {
        *out = false; return 1;
    }
    return 0;
}

static void toggle_bool(bool *v) { *v = !*v; }

static void print_help(void)
{
    printf("\nComandos do simulador:\n");
    printf("  status                  mostra entradas, motor, LEDs, buzzer, OLED e CAN\n");
    printf("  tps 0..100              ajusta TPS\n");
    printf("  ect 20..130             ajusta temperatura bruta do potenciometro\n");
    printf("  btn1                    alterna embreagem\n");
    printf("  btn2                    alterna freio\n");
    printf("  btn3 | ign              alterna ignicao\n");
    printf("  btn4                    dispara resfriamento forcado por 10 s\n");
    printf("  map eco|normal|sport    seleciona mapa\n");
    printf("  launch on|off           ativa/desativa Launch Control\n");
    printf("  can cut on|off          recebe comando 0x300 de corte\n");
    printf("  can cruise N            recebe comando 0x300 com limite N km/h\n");
    printf("  can clear               limpa comandos CAN\n");
    printf("  can100                  monta e mostra TX 0x100\n");
    printf("  can300 cut cruise       monta/mostra RX 0x300 (ex.: can300 1 60)\n");
    printf("  step N                  avanca N ms sem esperar\n");
    printf("  run N                   roda N segundos em tempo real\n");
    printf("  runfast N               roda N segundos sem esperar\n");
    printf("  bell on|off             liga/desliga o beep ASCII do terminal\n");
    printf("  clear                   limpa a tela\n");
    printf("  reset                   volta ao estado inicial\n");
    printf("  help                    mostra esta ajuda\n");
    printf("  quit                    sai\n\n");
}

static void command(char *line)
{
    char *cmd = strtok(line, " \t");
    char *a = strtok(NULL, " \t");
    char *b = strtok(NULL, " \t");
    uint32_t n;
    bool v;

    if (!cmd) return;

    if (!strcasecmp(cmd, "help") || !strcmp(cmd, "?")) {
        print_help();
    } else if (!strcasecmp(cmd, "status")) {
        print_status();
    } else if (!strcasecmp(cmd, "reset")) {
        reset_sim();
        printf("PCM resetado.\n");
        print_status();
    } else if (!strcasecmp(cmd, "clear")) {
        clear_screen();
    } else if (!strcasecmp(cmd, "tps")) {
        if (!parse_u32(a, &n) || n > 100) {
            printf("TPS deve estar entre 0 e 100.\n");
        } else {
            in.tps_pct = (uint8_t)n;
            printf("TPS = %u%%\n", in.tps_pct);
        }
    } else if (!strcasecmp(cmd, "ect")) {
        if (!parse_u32(a, &n) || n < TEMP_MIN_C || n > TEMP_MAX_C) {
            printf("ECT deve estar entre %d e %d C.\n", TEMP_MIN_C, TEMP_MAX_C);
        } else {
            in.ect_bruto_c = (int16_t)n;
            printf("ECT bruto = %d C\n", in.ect_bruto_c);
        }
    } else if (!strcasecmp(cmd, "btn1")) {
        toggle_bool(&in.botao_embreagem);
        printf("Embreagem = %s\n", onoff(in.botao_embreagem));
    } else if (!strcasecmp(cmd, "btn2")) {
        toggle_bool(&in.botao_freio);
        printf("Freio = %s\n", onoff(in.botao_freio));
    } else if (!strcasecmp(cmd, "btn3") || !strcasecmp(cmd, "ign")) {
        toggle_bool(&in.ignicao_ligada);
        printf("Ignicao = %s\n", onoff(in.ignicao_ligada));
    } else if (!strcasecmp(cmd, "btn4")) {
        cooling_remaining_ms = COOLING_MS;
        printf("Resfriamento forcado disparado por 10 s.\n");
    } else if (!strcasecmp(cmd, "map")) {
        if (!a) {
            printf("Mapa atual: %s\n", motor_nome_mapa(in.mapa));
        } else if (!strcasecmp(a, "eco")) {
            in.mapa = MAPA_ECO; printf("Mapa = ECO\n");
        } else if (!strcasecmp(a, "normal")) {
            in.mapa = MAPA_NORMAL; printf("Mapa = NORMAL\n");
        } else if (!strcasecmp(a, "sport")) {
            in.mapa = MAPA_SPORT; printf("Mapa = SPORT\n");
        } else {
            printf("Mapa invalido. Use eco, normal ou sport.\n");
        }
    } else if (!strcasecmp(cmd, "launch")) {
        if (!parse_bool(a, &v)) {
            printf("Use: launch on|off\n");
        } else {
            in.launch_control = v;
            printf("Launch Control = %s\n", onoff(v));
        }
    } else if (!strcasecmp(cmd, "can")) {
        if (!a) {
            printf("Use: can cut on|off | can cruise N | can clear\n");
        } else if (!strcasecmp(a, "cut")) {
            if (!parse_bool(b, &v)) printf("Use: can cut on|off\n");
            else print_can300(v, in.can_cruise_limite_kmh, can_counter++);
        } else if (!strcasecmp(a, "cruise")) {
            if (!parse_u32(b, &n) || n > 255) printf("Cruise deve estar entre 0 e 255 km/h.\n");
            else print_can300(in.can_corte_ignicao, (uint8_t)n, can_counter++);
        } else if (!strcasecmp(a, "clear")) {
            print_can300(false, 0, can_counter++);
            rede_ok = false;
        } else {
            printf("Use: can cut on|off | can cruise N | can clear\n");
        }
    } else if (!strcasecmp(cmd, "can100")) {
        print_can100();
    } else if (!strcasecmp(cmd, "can300")) {
        bool cut = false;
        uint32_t cruise = 0;
        if (!parse_bool(a, &cut)) {
            printf("Use: can300 on 60  ou  can300 off 0\n");
        } else if (!parse_u32(b, &cruise) || cruise > 255) {
            printf("Cruise deve estar entre 0 e 255.\n");
        } else {
            print_can300(cut, (uint8_t)cruise, can_counter++);
        }
    } else if (!strcasecmp(cmd, "step")) {
        if (!parse_u32(a, &n) || n == 0) printf("Use: step <milissegundos>\n");
        else {
            simulate(n, false);
            print_status();
        }
    } else if (!strcasecmp(cmd, "run") || !strcasecmp(cmd, "runfast")) {
        if (!parse_u32(a, &n) || n == 0 || n > 600) {
            printf("Use: run <segundos>, de 1 a 600.\n");
        } else {
            simulate(n * 1000u, !strcasecmp(cmd, "run"));
            print_status();
        }
    } else if (!strcasecmp(cmd, "bell")) {
        if (!parse_bool(a, &v)) printf("Use: bell on|off\n");
        else { bell_enabled = v; printf("Bell = %s\n", onoff(v)); }
    } else if (!strcasecmp(cmd, "quit") || !strcasecmp(cmd, "exit")) {
        exit(0);
    } else {
        printf("Comando desconhecido: %s. Digite 'help'.\n", cmd);
    }
}

int main(void)
{
    char line[256];

    reset_sim();

    printf("============================================================\n");
    printf("              PCM - SIMULADOR INTERATIVO\n");
    printf("============================================================\n");
    printf("Este simulador usa a mesma logica C pura do firmware.\n");
    printf("Nao precisa de ESP32 nem de ESP-IDF.\n");
    printf("Digite 'help' para ver os comandos.\n\n");
    print_status();

    for (;;) {
        printf("\nPCM> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        trim(line);
        command(line);
    }

    return 0;
}
