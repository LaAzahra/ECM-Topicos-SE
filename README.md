# PCM - Powertrain Control Module

Projeto da disciplina Tópicos Especiais em Sistemas Embarcados - FATEC Santo André.

## Arquitetura

O projeto usa **C com ESP-IDF**:

- `motor_model.c`: C puro, sem ESP-IDF. Simula o motor e pode ser testado no PC.
- `pcm_state.c`: estado compartilhado protegido por mutex.
- `inputs_task.c`: ADC, botões e encoder.
- `motor_task.c`: executa o modelo a cada 50 ms.
- `outputs_task.c`: LEDs, buzzer e OLED.
- `twai_app.c`: CAN/TWAI.
- `can_frames.c`: definição pura dos frames 0x100 e 0x300.
- `ssd1306.c`: driver local mínimo para OLED SSD1306, sem depender de componente externo.

## Requisitos do PDF atendidos

O PDF define para o PCM:

1. TPS por potenciômetro, 0-100%.
2. ECT por potenciômetro, 20-130 °C.
3. Botões de embreagem, freio, ignição e resfriamento.
4. Encoder: mapas ECO/NORMAL/SPORT e Launch Control.
5. Barra de LEDs proporcional a 800-7000 RPM.
6. Buzzer pulsado acima de 110 °C ou 6800 RPM.
7. OLED com RPM, TPS, temperatura e mapa.
8. TX periódico 0x100.
9. RX 0x300 para corte de ignição e limite de cruise.

## Comportamentos definidos pelo grupo

O PDF não especifica valores de dinâmica, então estes são parâmetros de projeto:

- mapa ECO: teto 4500 RPM;
- mapa NORMAL: teto 6000 RPM;
- mapa SPORT: teto 7000 RPM;
- Launch Control: 4000 RPM com embreagem pressionada;
- botão 4: pulso de resfriamento de 10 s;
- CAN: 500 kbit/s;
- TX 0x100: 100 ms;
- timeout do comando 0x300: 500 ms;
- 0x300 deve ser enviado periodicamente pelo Painel para funcionar como heartbeat.

## Frame CAN 0x100

| Byte | Conteúdo |
|---|---|
| 0-1 | RPM uint16 little-endian |
| 2 | velocidade km/h |
| 3 | TPS % |
| 4 | temperatura + 40 |
| 5 | flags: bit0 injeção, bit1 corte, bit2 temperatura alta, bit3 launch, bit4 cruise |
| 6 | mapa: 0 ECO, 1 NORMAL, 2 SPORT |
| 7 | contador |

## Frame CAN 0x300

| Byte | Conteúdo |
|---|---|
| 0 | bit0 = corte de ignição |
| 1 | limite de cruise em km/h; 0 = desabilitado |
| 2 | contador/heartbeat |

## Pinagem adotada

- TPS: GPIO34 / ADC1_CH6
- ECT: GPIO35 / ADC1_CH7
- BTN1: GPIO36
- BTN2: GPIO39
- BTN3: GPIO27
- BTN4: GPIO14
- Encoder CLK/DT/SW: GPIO18/19/23
- OLED SDA/SCL: GPIO21/22
- Buzzer: GPIO13
- CAN TX/RX: GPIO4/5
- LEDs: GPIO2,12,15,16,17,25,26,33

BTN1/BTN2 usam GPIO somente de entrada; precisam de resistor externo de 10 kOhm para GND e botão para 3V3.

### Atenção ao TJA1050

O RXD do TJA1050 pode trabalhar em 5 V. O ESP32 não é tolerante a 5 V. Portanto, use divisor resistivo/level shifter entre RXD do TJA1050 e GPIO5.

Para um barramento CAN físico, use terminação de 120 Ohms nas duas extremidades.

## Build

No terminal do ESP-IDF:

```bash
idf.py set-target esp32
idf.py build
idf.py flash monitor
```

## Testes de PC

```bash
cd test
./compilar.sh
```

Isso executa testes com `assert` para:

- ignição;
- marcha lenta;
- mapas;
- freio;
- embreagem;
- corte de giro;
- temperatura;
- resfriamento;
- Launch Control;
- cruise;
- corte CAN;
- frame 0x100;
- frame 0x300;
- timeout lógico.

Consulte `test/roteiro_teste.md` para o roteiro da demonstração.
