#!/bin/bash
# Tests agent states, alerts, night dimming, board updates and Bluetooth without a board. Run "pio run -d firmware" once first.
# Needs a C++ compiler, OpenSSL's headers and Python with the bridge's packages: PYTHON=python3 tests/run.sh, or leave PYTHON out to let uv supply them.
set -eu
cd "$(dirname "$0")/.."
export PYTHONPATH=$PWD
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  clang -O2 -Wall -Wextra -Werror -fobjc-arc -framework AppKit -framework ApplicationServices tests/test_claude_status.m -o "$work/claude_status"
  "$work/claude_status"
fi
c++ -std=c++17 -O1 -Wall -Wextra -Itests/stub -Ifirmware/.pio/libdeps/field04/ArduinoJson/src tests/fake_board.cpp firmware/src/ota.cpp -o "$work/fake_board"
read -ra crypto <<<"${CRYPTO:-$(pkg-config --cflags --libs libcrypto)} -Itests/stub"
c++ -std=c++17 -O1 -Wall -Wextra -Ifirmware/.pio/libdeps/field04/ArduinoJson/src tests/fake_radio.cpp firmware/src/wireless.cpp "${crypto[@]}" -o "$work/fake_radio"
if [ -n "${PYTHON:-}" ]; then run=("$PYTHON"); else run=(uv run -q --with pyserial --with psutil --with pycryptodome python); fi
export FAKE_BOARD="$work/fake_board" FAKE_RADIO="$work/fake_radio"
pids=(); names=(alerts claude_desktop parallel_sessions guest_desks thread_view work office night bluetooth update)   # side by side, because each has its own files
for t in "${names[@]}"; do "${run[@]}" -B "tests/test_$t.py" >"$work/$t.txt" 2>&1 & pids+=($!); done
bad=0
for i in "${!names[@]}"; do wait "${pids[$i]}" || bad=1; echo "== ${names[$i]}"; cat "$work/${names[$i]}.txt"; done
exit $bad
