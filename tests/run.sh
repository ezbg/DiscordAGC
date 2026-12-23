#!/bin/sh
# Native test of the audio code, no Windows needed: sh tests/run.sh [plugin source]
set -e
cd "$(dirname "$0")"
src="${1:-../src/DiscordAGC.cpp}"
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
awk '/^struct Plugin \{/{on=1} on{print} on&&/^\};/{exit}' "$src" > "$tmp/agc_extract.inc"
${CXX:-g++} -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=undefined -I"$tmp" test_agc.cpp -o "$tmp/t"
"$tmp/t"
