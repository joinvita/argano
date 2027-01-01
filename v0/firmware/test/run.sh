#!/bin/sh
# Needs only g++ or clang++. No board, no downloads.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
${CXX:-g++} -std=c++17 -O1 -Wall -Wextra -DCOMMISSIONING_STAGE=4 -DPAYOUT_SIGN=1 -Iinclude -I../display/include test/test_machine.cpp -o "$out/t"
"$out/t"
