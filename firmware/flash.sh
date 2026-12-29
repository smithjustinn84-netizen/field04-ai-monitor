#!/bin/bash
# Flash, back up, or restore the FIELD-04 board (Waveshare ESP32-S3-Touch-LCD-4.3B).
# Automatically stops the Mac bridge before touching USB and restarts it afterwards.
#
# Usage:
#   firmware/flash.sh                     Build from source with PlatformIO and upload
#   firmware/flash.sh --release           Download the latest release binary and flash it
#   firmware/flash.sh --bin FILE          Flash a local merged factory binary at 0x0
#   firmware/flash.sh --backup [FILE]     Save the board's 16 MB flash (default: field04-original.bin)
#   firmware/flash.sh --restore FILE      Write a saved flash image back to 0x0
#   Options: --port /dev/cu.usbmodemXXXX

set -eu

REPO_URL="https://github.com/smithjustinn84-netizen/field04-ai-monitor/releases/latest/download/field04-firmware.bin"
SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
LABEL=${FIELD04_LABEL:-local.field04-bridge}
JOB="gui/$(id -u)/$LABEL"
PLIST="$HOME/Library/LaunchAgents/$LABEL.plist"

MODE=pio
PORT=""
FILE=""
WAS_RUNNING=""
TMPDIR_WORK=""

usage() {
  cat <<'EOF'
Usage: firmware/flash.sh [options]
  (default)             Build firmware with PlatformIO and upload
  --release             Flash the pre-built firmware from the latest GitHub release
  --bin FILE            Flash a local merged factory binary at 0x0
  --backup [FILE]       Back up 16 MB flash (default: field04-original.bin)
  --restore FILE        Restore a saved flash backup at 0x0
  --port DEVICE         Serial port (auto-detected from /dev/cu.usbmodem* if omitted)
EOF
}

while [ $# -gt 0 ]; do
  case "$1" in
    --release) MODE=release; shift ;;
    --bin)     MODE=bin; FILE=${2:?Give a .bin file path}; shift 2 ;;
    --backup)
      MODE=backup
      if [ $# -ge 2 ] && [ "${2#--}" = "$2" ]; then FILE=$2; shift 2; else FILE="field04-original.bin"; shift; fi
      ;;
    --restore) MODE=restore; FILE=${2:?Give a backup file to restore}; shift 2 ;;
    --port)    PORT=${2:?Give a serial device path}; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown option: $1" >&2; usage >&2; exit 1 ;;
  esac
done

find_port() {
  if [ -n "$PORT" ]; then
    [ -e "$PORT" ] || { echo "Serial port not found: $PORT" >&2; exit 1; }
    return 0
  fi
  for p in /dev/cu.usbmodem*; do
    if [ -e "$p" ]; then PORT=$p; return 0; fi
  done
  echo "No board found at /dev/cu.usbmodem*. Plug in the board with a data USB cable or pass --port." >&2
  exit 1
}

run_esptool() {
  if command -v esptool >/dev/null 2>&1; then
    esptool "$@"
  elif command -v esptool.py >/dev/null 2>&1; then
    esptool.py "$@"
  elif [ -x "$HOME/.platformio/penv/bin/python" ] && [ -f "$HOME/.platformio/packages/tool-esptoolpy/esptool.py" ]; then
    "$HOME/.platformio/penv/bin/python" "$HOME/.platformio/packages/tool-esptoolpy/esptool.py" "$@"
  else
    echo "esptool was not found. Install esptool (uv tool install esptool) or PlatformIO first." >&2
    exit 1
  fi
}

stop_bridge() {
  if launchctl print "$JOB" >/dev/null 2>&1; then
    WAS_RUNNING=1
    echo "Stopping $LABEL so USB is free..."
    launchctl bootout "$JOB" 2>/dev/null || true
    local i=0
    while launchctl print "$JOB" >/dev/null 2>&1; do
      [ $i -ge 50 ] && break
      sleep 0.2; i=$((i + 1))
    done
    sleep 0.3
  fi
}

cleanup() {
  [ -n "$TMPDIR_WORK" ] && rm -rf "$TMPDIR_WORK"
  if [ -n "$WAS_RUNNING" ] && [ -f "$PLIST" ]; then
    echo "Restarting $LABEL..."
    sleep 0.6
    launchctl bootstrap "gui/$(id -u)" "$PLIST" 2>/dev/null || true
  fi
}
trap cleanup EXIT

find_port
stop_bridge

case "$MODE" in
  pio)
    export PATH="$HOME/.local/bin:$PATH"
    command -v pio >/dev/null 2>&1 || { echo "PlatformIO (pio) was not found. Install it or use --release." >&2; exit 1; }
    echo "Building and uploading firmware to $PORT..."
    pio run -d "$SCRIPT_DIR" -t upload --upload-port "$PORT"
    ;;
  release)
    TMPDIR_WORK=$(mktemp -d)
    echo "Downloading latest firmware binary..."
    curl -fsSL --proto '=https' --retry 2 --connect-timeout 15 -o "$TMPDIR_WORK/field04-firmware.bin" "$REPO_URL"
    echo "Flashing $PORT..."
    run_esptool --chip esp32s3 --port "$PORT" --baud 921600 write-flash 0x0 "$TMPDIR_WORK/field04-firmware.bin"
    ;;
  bin)
    [ -f "$FILE" ] || { echo "File not found: $FILE" >&2; exit 1; }
    echo "Flashing $FILE to $PORT..."
    run_esptool --chip esp32s3 --port "$PORT" --baud 921600 write-flash 0x0 "$FILE"
    ;;
  backup)
    echo "Backing up 16 MB flash from $PORT to $FILE..."
    echo "Keep this file private: it may contain saved Wi-Fi credentials."
    run_esptool --chip esp32s3 --port "$PORT" --baud 921600 read-flash 0 0x1000000 "$FILE"
    echo "Saved backup to $FILE"
    ;;
  restore)
    [ -f "$FILE" ] || { echo "Backup file not found: $FILE" >&2; exit 1; }
    echo "Restoring $FILE to $PORT..."
    run_esptool --chip esp32s3 --port "$PORT" --baud 921600 write-flash 0x0 "$FILE"
    ;;
esac
