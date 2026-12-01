#!/bin/sh
set -eu
cd "$(dirname "$0")"
${CXX:-c++} -std=c++17 -O2 -pthread -I. host.cpp -o neon-host
