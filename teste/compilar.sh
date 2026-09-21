#!/bin/bash
# Compila e roda o teste do modelo no PC, sem ESP32.
cd "$(dirname "$0")/.."
gcc -Wall -Imain main/motor_model.c teste/teste_motor.c -o teste_motor -lm && ./teste_motor
