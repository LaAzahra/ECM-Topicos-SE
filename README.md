# PCM — Powertrain Control Module

Projeto acadêmico desenvolvido em equipe na disciplina de **Tópicos Especiais**, no curso de **Sistemas Embarcados da FATEC Santo André**. O repositório reúne o firmware da PCM simulada em ESP32 e o aplicativo Android usado para visualizar a telemetria recebida por Bluetooth.

> **Escopo:** trata-se de uma plataforma didática de simulação e demonstração de conceitos de controle embarcado e comunicação automotiva. Não é uma ECU homologada e não deve ser instalada ou utilizada para controlar um veículo real.

## Visão geral

O ESP32 executa o modelo de funcionamento do motor, lê entradas físicas, atualiza os periféricos locais e publica informações por dois caminhos:

1. **CAN:** transmite o estado da PCM e recebe comandos externos definidos no protocolo do projeto.
2. **Bluetooth Classic (SPP):** envia uma linha de telemetria ao aplicativo Android, que apresenta os dados em um dashboard.

### Registro do protótipo

| Protótipo e aplicativo | Bancada de integração |
|:--:|:--:|
| ![Protótipo ESP32 e aplicativo Android](docs/media/prototipo-e-app.jpg) | ![Bancada com protótipo e computadores](docs/media/bancada-de-integracao.jpg) |

| Arquitetura discutida pela equipe | Interface CAN Vector |
|:--:|:--:|
| ![Diagrama de arquitetura no quadro](docs/media/arquitetura-no-quadro.jpg) | ![Interface Vector VN1610 e VN1611](docs/media/interface-vector-can.jpg) |

### Vídeos de demonstração

- [ESP32 e dashboard Android via Bluetooth](docs/media/videos/demo-esp32-e-dashboard-bluetooth.mp4)
- [Monitoramento CANoe e telemetria](docs/media/videos/demo-monitoramento-canoe-e-telemetria.mp4)
- [Interação com entradas e periféricos](docs/media/videos/demo-entradas-e-perifericos.mp4)
- [Visão geral da bancada](docs/media/videos/demo-bancada-geral.mp4)

## Arquitetura do sistema

```mermaid
flowchart LR
    TPS[Potenciômetro TPS] --> IN[Task de entradas]
    ECT[Potenciômetro ECT] --> IN
    B[Botões e encoder] --> IN
    IN --> STATE[(Estado compartilhado)]
    STATE --> MOTOR[Task / modelo do motor]
    MOTOR --> STATE
    STATE --> OUT[Task de saídas]
    OUT --> DISPLAY[OLED, LEDs e buzzer]
    OUT --> BT[Bluetooth Classic SPP]
    BT --> APP[Aplicativo Android Kotlin]
    STATE <--> CAN[Task CAN / TWAI]
    CAN <--> TRANS[TJA1050 e barramento CAN]
```

O firmware organiza o processamento em tarefas FreeRTOS e utiliza um estado compartilhado protegido por mecanismo de sincronização. Os principais períodos configurados são:

| Rotina | Período |
|---|---:|
| Aquisição de entradas | 20 ms |
| Atualização do modelo do motor | 50 ms |
| Atualização de saídas e envio da telemetria Bluetooth | 100 ms |
| Transmissão periódica CAN | 100 ms |
| Timeout dos comandos recebidos via CAN | 500 ms |

## Funcionalidades implementadas

### Modelo de funcionamento do motor

O arquivo `firmware/main/motor_model.c` contém a lógica de simulação. A posição do acelerador (TPS) é convertida em uma rotação-alvo entre a marcha lenta e o limite do mapa selecionado. A rotação não muda instantaneamente: o modelo aplica taxas distintas de subida e descida para representar uma resposta dinâmica.

- **Marcha lenta:** 800 RPM.
- **ECO:** teto de referência de 4.500 RPM; taxas de subida/descida de 1.800/2.500 RPM por segundo.
- **NORMAL:** teto de referência de 6.000 RPM; taxas de 3.200/3.000 RPM por segundo.
- **SPORT:** teto de referência de 7.000 RPM; taxas de 5.500/3.500 RPM por segundo.
- **Limitador de giro:** corte acima de 6.800 RPM, com histerese de 300 RPM para evitar alternância rápida do estado de corte.

Os mapas são selecionados girando o encoder KY-040. O clique do encoder habilita/desabilita a função Launch Control.

### Launch Control

O Launch Control é considerado armado quando as três condições abaixo são verdadeiras ao mesmo tempo:

- função Launch Control habilitada;
- ignição ligada;
- embreagem pressionada.

Quando armado, o modelo utiliza uma rotação-alvo de aproximadamente **4.000 RPM**. A lógica está no modelo de motor; o clique do encoder apenas altera a habilitação da função.

### Freio, embreagem e velocidade

- O freio tem prioridade sobre o acelerador: o TPS efetivo é zerado e o modelo aplica desaceleração à velocidade simulada.
- Com a embreagem pressionada, a rotação-alvo volta à região de marcha lenta, exceto quando o Launch Control está armado.
- A velocidade do veículo é estimada a partir da rotação do motor e atualizada com taxas de aceleração, inércia e frenagem. É uma relação simplificada para fins didáticos.

### Gerenciamento térmico e resfriamento

O potenciômetro ECT fornece uma temperatura-base simulada entre **20 °C e 130 °C**. O modelo acrescenta uma parcela térmica proporcional à carga do acelerador; acima de 5.500 RPM, acrescenta mais 4 °C ao alvo térmico.

O botão de resfriamento dispara uma rotina temporizada de **10 segundos**. No modelo, ela aumenta gradualmente um fator de resfriamento até 15 °C, deslocando o alvo térmico para baixo. O alarme de temperatura é ativado acima de **110 °C**.

> O resfriamento é uma simulação matemática no firmware. O projeto não aciona uma ventoinha ou outro atuador físico de arrefecimento.

### Entradas e periféricos locais

O mapeamento de pinos está centralizado em `firmware/main/config.h`. A configuração fornecida é para **ESP32 clássico**:

| Função | GPIO / canal |
|---|---|
| TPS | ADC1_CH6 / GPIO34 |
| ECT | ADC1_CH7 / GPIO35 |
| Botão de embreagem | GPIO26 |
| Botão de freio | GPIO25 |
| Botão de ignição | GPIO27 |
| Botão de resfriamento | GPIO14 |
| Encoder KY-040 | GPIO18, GPIO19 e GPIO23 |
| OLED SSD1306 (I²C) | SDA GPIO21, SCL GPIO22, endereço `0x3C` |
| Buzzer | GPIO13 |
| CAN / TWAI | TX GPIO5, RX GPIO4 |
| Barra de LEDs | 8 GPIOs definidos em `config.h` |

As leituras analógicas são calculadas pela média de oito amostras. A task de saídas atualiza o OLED, a barra de LEDs e o buzzer. O buzzer sinaliza corte de giro ou superaquecimento.

## Comunicação CAN

A comunicação utiliza o controlador **TWAI** do ESP32, em modo normal, com taxa de **500 kbit/s**, por meio do transceiver TJA1050. O formato dos frames está definido em `firmware/main/can_frames.h` e `can_frames.c`.

### Frame `0x100` — PCM para a rede

Frame padrão com DLC 8, transmitido a cada 100 ms.

| Byte | Conteúdo |
|---:|---|
| 0–1 | RPM (`uint16`, little-endian) |
| 2 | Velocidade em km/h |
| 3 | TPS em porcentagem |
| 4 | Temperatura codificada como temperatura + 40 |
| 5 | Flags: injeção, corte de giro, temperatura alta, Launch Control armado e Cruise limitando |
| 6 | Mapa: 0 = ECO, 1 = NORMAL, 2 = SPORT |
| 7 | Contador incremental |

### Frame `0x300` — painel para PCM

Frame padrão com DLC 3.

| Byte | Conteúdo |
|---:|---|
| 0 | Bit 0: solicitação de corte de ignição |
| 1 | Limite de Cruise em km/h; `0` desabilita o limite |
| 2 | Contador/heartbeat |

O recebimento de comandos atualiza o estado de rede. Se nenhum comando válido for recebido por 500 ms após a comunicação ter sido estabelecida, os comandos de corte e limite de Cruise são limpos (timeout). O firmware também contém rotina de recuperação do estado bus-off do controlador TWAI.

## Aplicativo Android

O projeto Android está em `android-app/` e foi desenvolvido em **Kotlin**. Ele procura o dispositivo Bluetooth chamado **`PCM-ESP32`** e estabelece uma conexão Bluetooth Classic usando o perfil serial **SPP**.

O firmware envia linhas de texto delimitadas por `|`, contendo os campos `RPM`, `TPS`, `ECT`, `IGN`, `CLU`, `BRK`, `COOL`, `MODE`, `LC`, `CAN_CUT`, `CRUISE` e `CRUISE_KMH`. O aplicativo interpreta esses campos e atualiza o dashboard com:

- rotação atual e pico de RPM;
- temperatura ECT e posição do acelerador;
- estado da ignição, embreagem, freio e resfriamento;
- mapa de condução selecionado;
- estado do Launch Control;
- indicação dos comandos de corte de ignição e limite de Cruise recebidos via CAN.

O aplicativo é de **monitoramento**: nesta implementação, a telemetria flui do ESP32 para o Android. Os comandos CAN descritos acima são recebidos pelo firmware no barramento CAN, não enviados pelo aplicativo.

## Estrutura do repositório

```text
PCM-Topicos-Especiais/
├── README.md
├── .gitignore
├── firmware/
│   ├── CMakeLists.txt
│   ├── sdkconfig.defaults
│   ├── main/                 # firmware ESP-IDF em C
│   └── test/                 # testes nativos, simulador e roteiro
├── android-app/              # projeto Android Studio / Kotlin
│   ├── app/
│   ├── gradle/
│   ├── gradlew
│   └── settings.gradle.kts
└── docs/
    └── media/                # fotos do protótipo e da arquitetura
```

## Como compilar e testar o firmware

### Requisitos

- ESP-IDF 6.x instalado e configurado no terminal;
- toolchain correspondente ao alvo ESP32;
- placa ESP32 clássica compatível com o mapeamento de GPIO de `firmware/main/config.h`.

### Compilação e gravação

No terminal com o ambiente ESP-IDF habilitado:

```bash
cd firmware
idf.py set-target esp32
idf.py build
```

Para gravar e abrir o monitor serial, substitua `PORTA_SERIAL` pela porta da placa:

```bash
idf.py -p PORTA_SERIAL flash monitor
```

O comando `set-target` gera o arquivo local `sdkconfig`, que não é versionado. As opções-base mantidas no repositório estão em `firmware/sdkconfig.defaults`.

### Testes do modelo e do protocolo CAN no computador

Os testes nativos usam GCC e não exigem a placa ESP32:

```bash
cd firmware
chmod +x test/compilar.sh
./test/compilar.sh
```

O script compila e executa os testes do modelo do motor, os testes de montagem/interpretação dos frames CAN e compila o simulador interativo. Para iniciar o simulador depois da compilação:

```bash
./simulador_pcm
```

Os testes nativos do modelo e dos frames CAN foram executados durante a preparação deste repositório e passaram. A compilação completa com ESP-IDF e a compilação do aplicativo Android não foram executadas neste ambiente.

## Como abrir o aplicativo Android

1. Abra a pasta `android-app/` no Android Studio como projeto Gradle.
2. Aguarde a sincronização das dependências e a instalação das plataformas Android exigidas pela configuração Gradle do projeto.
3. Execute o aplicativo em um aparelho Android com suporte a Bluetooth Classic (SPP).
4. Ative o Bluetooth e permita as permissões solicitadas pelo Android.
5. Com o ESP32 ligado e o servidor SPP iniciado, pareie/conecte ao dispositivo **`PCM-ESP32`**.

O `minSdk` configurado no módulo Android é 24. O aplicativo usa a conexão serial Bluetooth SPP; uma conexão BLE não substitui esse perfil.

## Pastas e arquivos importantes

- `firmware/main/motor_model.c`: lógica de RPM, mapas, Launch Control, velocidade e temperatura.
- `firmware/main/inputs_task.c`: leitura e tratamento de entradas, botões e encoder.
- `firmware/main/twai_app.c`: inicialização e task de comunicação CAN.
- `firmware/main/can_frames.c`: codificação e interpretação dos frames do projeto.
- `firmware/main/bluetooth_app.c`: servidor Bluetooth Classic SPP e envio da telemetria.
- `android-app/app/src/main/java/com/example/previewlayout/MainActivity.kt`: conexão Bluetooth e atualização do dashboard.
- `firmware/test/roteiro_teste.md`: roteiro de demonstração e verificações funcionais.

---

**Projeto acadêmico — Sistemas Embarcados | FATEC Santo André | Tópicos Especiais**
