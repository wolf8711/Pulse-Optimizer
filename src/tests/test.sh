#!/bin/bash
set -eu
d=$(dirname "$(realpath "$0")")
python3 "$d/../link.py"
gcc -mabi=ms -fshort-wchar -fno-builtin -mno-red-zone -O1 -c "$d/sim.c" -o sim.o
gcc -c app.s -o linux.o
nm -u linux.o | awk '{print $NF}'|sort >requested.txt
nm -g --defined-only sim.o | awk '{print $NF}'|sort >mocked.txt
comm -23 requested.txt mocked.txt | awk '{print ".globl "$1"\n"$1": xor %eax,%eax; ret"}' >empty.s
gcc -no-pie linux.o sim.o empty.s -Wl,-z,noexecstack -o sim
./sim
./sim recovery
./sim video simulate
./sim video simulate demo
python3 "$d/shader.py"
python3 "$d/motion.py"
python3 "$d/verify.py"
