#!/bin/bash
set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

echo "== Compilando teste do modelo =="
gcc -std=c11 -Wall -Wextra -Werror \
    -I"$ROOT/main" \
    "$ROOT/main/motor_model.c" \
    "$ROOT/test/test_motor.c" \
    -o "$ROOT/teste_motor" -lm

echo
echo "== Executando teste do modelo =="
"$ROOT/teste_motor"

echo
echo "== Compilando teste CAN =="
gcc -std=c11 -Wall -Wextra -Werror \
    -I"$ROOT/main" \
    "$ROOT/main/can_frames.c" \
    "$ROOT/test/test_can.c" \
    -o "$ROOT/teste_can"

echo
echo "== Executando teste CAN =="
"$ROOT/teste_can"

echo
echo "== Compilando simulador interativo =="
gcc -std=c11 -Wall -Wextra -Werror \
    -I"$ROOT/main" \
    "$ROOT/main/motor_model.c" \
    "$ROOT/main/can_frames.c" \
    "$ROOT/test/simulador_pcm.c" \
    -o "$ROOT/simulador_pcm" -lm

echo
echo "Simulador compilado em: $ROOT/simulador_pcm"
echo "Execute com: ./simulador_pcm"
echo
echo "Todos os testes passaram."
