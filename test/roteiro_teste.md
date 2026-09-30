# Roteiro de teste para a apresentação

Base: requisitos do PCM dos slides 4 a 8 do PDF da disciplina.

## 1. ADC / TPS

**Ação:** ligar a placa e girar o potenciômetro 1.

**Esperado:**
- OLED mostra `TPS: 0%` próximo do mínimo.
- OLED mostra `TPS: 100%` próximo do máximo.
- log serial mostra `TPS=...%`.

**Pergunta provável:** por que existe média de amostras?

**Resposta:** para reduzir ruído e deixar a leitura estável; são feitas 8 amostras.

---

## 2. ADC / ECT

**Ação:** girar o potenciômetro 2.

**Esperado:** OLED mostra aproximadamente 20 a 130 C.

**Pergunta provável:** por que não mostrar o ADC bruto?

**Resposta:** o ADC representa o sensor; o projeto lineariza a leitura para a grandeza física definida no requisito: 20-130 °C.

---

## 3. Botão 1 - embreagem

**Ação:** acelerar e pressionar o botão 1.

**Esperado:** o torque é cortado e o RPM volta para a região de marcha lenta.

**No modelo:** `botao_embreagem` força o alvo para 800 RPM.

---

## 4. Botão 2 - freio

**Ação:** acelerar e pressionar o botão 2.

**Esperado:** o freio tem prioridade sobre o TPS, o RPM cai e a velocidade também cai.

**Pergunta provável:** onde está implementada a prioridade?

**Resposta:** em `motor_model.c`, antes do cálculo do RPM alvo, o freio zera o TPS efetivo.

---

## 5. Botão 3 - ignição

**Ação:** clicar no botão 3.

**Esperado:**
- primeira pressão: ignição ON;
- segunda pressão: ignição OFF;
- com ignição OFF, RPM vai a zero;
- injeção fica OFF.

O botão tem debounce de 50 ms, então um clique não deve alternar várias vezes.

---

## 6. Botão 4 - resfriamento

**Ação:** coloque ECT alto e pressione o botão 4.

**Esperado:** aparece uma queda progressiva da temperatura.

**Comportamento definido pelo projeto:** cada clique dispara 10 segundos de resfriamento forçado.

---

## 7. Encoder - mapas

**Ação:** girar o KY-040.

**Esperado:**

`ECO <-> NORMAL <-> SPORT`

Nas extremidades o mapa não faz wrap-around.

**Pergunta provável:** por que não usar o encoder diretamente no motor?

**Resposta:** o encoder é uma entrada; ele escreve somente o estado compartilhado. O modelo do motor apenas lê esse estado.

---

## 8. Encoder - Launch Control

**Ação:** clicar no encoder com ignição ligada e embreagem pressionada.

**Esperado:** OLED mostra `LC:ON`.

Com o acelerador e embreagem adequados, o motor fica limitado próximo de 4000 RPM.

---

## 9. Barra de LEDs

**Ação:** acelerar progressivamente.

**Esperado:** os 8 LEDs representam proporcionalmente a faixa de 800 a 7000 RPM.

- abaixo/próximo de 800: nenhum LED;
- RPM intermediário: LEDs progressivos;
- perto de 7000: barra cheia.

---

## 10. Buzzer - corte de giro

**Ação:** usar mapa SPORT e acelerar até a região de 6800 RPM.

**Esperado:** o RPM não passa continuamente pelo corte; o limitador reduz o giro e o buzzer pulsa.

---

## 11. Buzzer - temperatura

**Ação:** aumentar o ECT para a região acima de 110 °C.

**Esperado:** buzzer pulsado e indicação `TEMP ALTA` no OLED.

---

## 12. OLED

**Esperado na tela:**

- RPM;
- TPS;
- ECT;
- mapa;
- estado do Launch Control;
- estado do CAN;
- mensagens de corte, temperatura ou cruise quando aplicáveis.

---

## 13. CAN TX 0x100

Conecte outro nó CAN ou analisador.

**Esperado:** um frame `0x100` a cada 100 ms.

Formato:

- Byte 0-1: RPM;
- Byte 2: velocidade;
- Byte 3: TPS;
- Byte 4: temperatura + 40;
- Byte 5: flags;
- Byte 6: mapa;
- Byte 7: contador.

O contador deve mudar a cada transmissão.

---

## 14. CAN RX 0x300 - corte de ignição

Envie:

```text
ID: 300
DLC: 3
DATA: 01 00 xx
```

**Esperado:**
- `can_corte_ignicao = true`;
- injeção OFF;
- RPM começa a cair.

Depois envie:

```text
ID: 300
DLC: 3
DATA: 00 00 xx
```

O corte deixa de ser solicitado.

---

## 15. CAN RX 0x300 - Cruise

Envie, por exemplo:

```text
ID: 300
DLC: 3
DATA: 00 3C xx
```

`3C` hexadecimal = 60 km/h.

**Esperado:** quando a velocidade ultrapassar 60 km/h, o PCM deixa de pedir aceleração e a velocidade começa a cair.

---

## 16. Timeout CAN

Pare de enviar o `0x300`.

Depois de 500 ms:

- `rede_ok` fica false;
- corte de ignição é limpo;
- limite de cruise é zerado.

Isso evita que um comando antigo fique travado no PCM.

---

## 17. Teste sem os outros ECUs

Se o PCM estiver sozinho no barramento, ele pode não receber ACK de outro nó.

Isso pode gerar erros de transmissão e eventualmente bus-off.

O código tenta recuperar automaticamente o controlador CAN.

Para testar comunicação real entre ECUs, use pelo menos dois nós no barramento e terminação correta.

---

# Perguntas que o professor pode fazer

### "Por que usar mutex?"

Porque várias tasks acessam o mesmo `pcm_state_t`. O mutex impede que uma task leia enquanto outra está modificando os dados.

### "Por que o motor_model.c é C puro?"

Para separar a lógica de negócio do hardware. Assim o modelo pode ser compilado com GCC no PC e testado com `assert`.

### "Onde está o FreeRTOS?"

Nas tasks: entradas, motor, saídas e CAN. O modelo em si não depende do FreeRTOS.

### "Quem escreve cada dado?"

- Inputs -> entradas físicas.
- Motor -> RPM, velocidade, temperatura e flags.
- CAN -> comandos recebidos.
- Outputs -> somente leem o estado.

### "Por que o frame 0x100 tem contador?"

Para o receptor detectar se os frames continuam chegando e se a mensagem não ficou congelada.

### "O que acontece se o Painel parar?"

Após o timeout do 0x300, os comandos CAN são limpos.

### "Como o BCM usa o PCM?"

O BCM pode ler o 0x100 e usar a velocidade. O PDF especifica travamento automático das portas quando a velocidade simulada passa de 20 km/h.

### "Como o Painel usa o PCM?"

O Painel recebe o 0x100 e utiliza, entre outros dados, a velocidade e a temperatura.

---

# Observação de hardware

O TJA1050 é alimentado em 5 V. O RXD dele não deve ser conectado diretamente a um GPIO do ESP32 se o nível for 5 V. Use adaptação de nível.

O barramento CAN também precisa de 120 Ohms nas duas extremidades.

## Simulador interativo no PC

O arquivo `test/simulador_pcm.c` usa os mesmos `motor_model.c` e `can_frames.c` do firmware, mas substitui os periféricos físicos por comandos no terminal.

### Compilar

```bash
cd PCM-Final/test
./compilar.sh
cd ..
./simulador_pcm
```

### Ensaios rápidos

**1. Ignição + marcha lenta**

```text
ign
step 1000
status
```

**2. Aceleração / mapa SPORT / corte de giro**

```text
ign
map sport
tps 100
runfast 3
status
```

Procure `CORTE_GIRO`, `RPM` próximo de 6800/7000 e a barra de LEDs cheia.

**3. Freio com prioridade**

```text
btn2
step 1000
status
```

O TPS pode continuar configurado, mas o modelo deve reduzir a demanda do motor por causa do freio.

**4. Embreagem**

```text
btn2
btn1
step 1000
status
```

**5. Launch Control**

```text
reset
ign
launch on
btn1
step 2000
status
```

O RPM deve ficar próximo de 4000 e `Launch armado` deve aparecer como ON.

**6. Superaquecimento e buzzer**

```text
reset
ign
map sport
tps 100
ect 120
runfast 20
status
```

O simulador deve mostrar `TEMP_ALTA` e mensagens `[BUZZER] BIP`.

**7. Resfriamento forçado**

Depois do teste anterior:

```text
btn4
runfast 10
status
```

A temperatura deve cair em relação ao valor anterior.

**8. CAN 0x300 - corte de ignição**

```text
reset
ign
tps 100
runfast 3
can cut on
step 1000
status
```

O comando 0x300 deve colocar `Corte ignicao: ON` e desligar a injeção.

**9. CAN 0x300 - Cruise Control**

```text
reset
ign
map sport
tps 100
runfast 8
can cruise 40
step 1000
status
```

O estado `Cruise limit.:ON` deve aparecer quando a velocidade estiver acima do limite.

**10. CAN 0x100**

```text
can100
```

O simulador mostra o ID, DLC e os 8 bytes do frame que o PCM transmitiria.

**11. Ver tudo em uma tela**

```text
status
```

A tela mostra entradas, motor, CAN, barra de LEDs, buzzer e OLED virtual.
