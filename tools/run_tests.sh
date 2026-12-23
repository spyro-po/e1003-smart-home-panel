#!/usr/bin/env bash
# Testy logiki/renderowania UI na hoście (g++ + ASan/UBSan) oraz render podglądów. Nie wymaga urządzenia ani HA.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 tools/gen.py
g++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Wno-unused-parameter \
    -I tools/preview/mock -I src tools/preview/test_logic.cpp -o /tmp/ui_test
/tmp/ui_test
