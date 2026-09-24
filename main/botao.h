#ifndef BOTAO_H_
#define BOTAO_H_

#include <stdbool.h>
#include <stdint.h>

#define PIN_BTN1 25
#define PIN_BTN2 26
#define PIN_BTN3 27
#define PIN_BTN4 14

#define BOTAO_DEBOUNCE_MS 30

typedef struct {

    int gpio;

    bool estado_estavel;
    bool ultima_leitura_bruta;

    int64_t t_ultima_mudanca_us;

} botao_t;

void botao_init(void);

void botao_configurar_pino(botao_t *btn, int gpio);

bool botao_update_individual(botao_t *btn);

void botao_update(bool *btn1,
                  bool *btn2,
                  bool *btn3,
                  bool *btn4);

#endif