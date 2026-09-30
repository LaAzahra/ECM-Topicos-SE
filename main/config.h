#ifndef PCM_CONFIG_H
#define PCM_CONFIG_H

#include "driver/gpio.h"

/* ===========================
 * ADC - ESP32 classico
 * GPIO34 = ADC1_CH6 -> TPS
 * GPIO35 = ADC1_CH7 -> ECT
 * =========================== */
#define PIN_ADC_TPS       34
#define PIN_ADC_ECT       35

/* ===========================
 * Botoes
 * BTN1/BTN2 usam GPIO36/39:
 * sao somente entrada. Use resistor externo de 10 kOhm para GND
 * e ligue o botao ao 3V3.
 * BTN3/BTN4 usam pull-down interno.
 * =========================== */
#define PIN_BTN1_EMBREAGEM GPIO_NUM_36
#define PIN_BTN2_FREIO     GPIO_NUM_39
#define PIN_BTN3_IGNICAO   GPIO_NUM_27
#define PIN_BTN4_REGEN     GPIO_NUM_14

/* ===========================
 * Encoder KY-040
 * =========================== */
#define PIN_ENCODER_CLK    GPIO_NUM_18
#define PIN_ENCODER_DT     GPIO_NUM_19
#define PIN_ENCODER_SW     GPIO_NUM_23

/* ===========================
 * OLED SSD1306 I2C
 * =========================== */
#define PIN_OLED_SDA       GPIO_NUM_21
#define PIN_OLED_SCL       GPIO_NUM_22
#define OLED_ADDR          0x3C

/* ===========================
 * Buzzer ativo
 * =========================== */
#define PIN_BUZZER         GPIO_NUM_13

/* ===========================
 * CAN / TJA1050
 * ESP32 TX -> TXD do TJA1050
 * ESP32 RX <- RXD do TJA1050
 * =========================== */
#define PIN_CAN_TX         GPIO_NUM_4
#define PIN_CAN_RX         GPIO_NUM_5

/* ===========================
 * Barra de 8 LEDs
 * Cada LED deve ter resistor.
 *
 * ATENCAO: GPIO12 e GPIO15 sao strapping pins.
 * Mantenha a carga sem forcar nivel incorreto durante o boot.
 * =========================== */
#define LED_QTD 8
static const gpio_num_t LED_PINS[LED_QTD] = {
    GPIO_NUM_2,
    GPIO_NUM_12,
    GPIO_NUM_15,
    GPIO_NUM_16,
    GPIO_NUM_17,
    GPIO_NUM_25,
    GPIO_NUM_26,
    GPIO_NUM_33
};

/* Periodos das tasks */
#define INPUTS_PERIOD_MS    20
#define MOTOR_PERIOD_MS     50
#define OUTPUT_PERIOD_MS   100
#define CAN_PERIOD_MS      100
#define CAN_TIMEOUT_MS     500

/* Debounce */
#define BUTTON_DEBOUNCE_MS 50
#define ENCODER_SW_DEBOUNCE_MS 50

/* Botao 4: pulso de resfriamento forcado */
#define COOLING_PULSE_MS 10000

#endif
