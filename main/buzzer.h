#ifndef BUZZER_H_
#define BUZZER_H_

#define PIN_BUZZER 13

typedef enum {
    BUZZER_OFF = 0,
    BUZZER_BIPE_CURTO,
    BUZZER_ALARME_PULSADO
} buzzer_padrao_t;

void buzzer_init(void);
void buzzer_padrao(buzzer_padrao_t tipo);
void buzzer_tick(void);

#endif
