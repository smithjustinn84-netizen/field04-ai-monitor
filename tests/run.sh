#!/bin/bash
# Tests alerts, night dimming and board updates without a board. Run "pio run -d firmware" once first. Needs a C++ compiler and Python with
# the bridge's packages: PYTHON=python3 tests/run.sh, or leave PYTHON out to let uv supply them.
set -eu
cd "$(dirname "$0")/.."
export PYTHONPATH=$PWD
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -O1 -Wall -Wextra -Itests/stub -Ifirmware/.pio/libdeps/field04/ArduinoJson/src tests/fake_board.cpp firmware/src/ota.cpp -o "$work/fake_board"
if [ -n "${PYTHON:-}" ]; then run=("$PYTHON"); else run=(uv run -q --with pyserial --with psutil python); fi
"${run[@]}" -B tests/test_alerts.py
"${run[@]}" -B tests/test_night.py
FAKE_BOARD="$work/fake_board" "${run[@]}" -B tests/test_update.py "$@"
