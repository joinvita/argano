#!/bin/sh
# Needs only g++ or clang++. With a folder name, it also saves a picture of every page there (.ppm).
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
${CXX:-g++} -std=c++17 -O1 -Wall -Wextra -I"$here/include" -I"$here/../firmware/include" "$here/test/test_ui.cpp" -o "$out/t"
"$out/t" ${1:+"$1"}
