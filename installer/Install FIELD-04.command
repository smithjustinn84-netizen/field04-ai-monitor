#!/bin/bash
# Installs (or updates) the FIELD-04 bridge for the signed-in user, and starts it at login.
# Uses only what a new Mac has: bash 3.2 and Apple's own tools. No password is needed.
# Everything goes in ~/Library/Application Support/FIELD-04, plus one login item and one log file.

UV_VERSION=0.14.0   # downloads Python and the parts; removed again afterwards
UV_SHA_aarch64=9f29a3f22aff771cb5695eb5e3f77e359177e6d09ea0278b0aa3928ec6b63fb1
UV_SHA_x86_64=07fdb9ee2c47f75a690aa112499a47795d16f4d4c6003e1fb039d129a7f75f45
PY_VERSION=3.13.18

say()  { printf '%s\n' "$*"; }
fail() { printf '\nFIELD-04 was not installed: %s\n' "$1"; shift; for l in "$@"; do say "$l"; done; exit 1; }
sha()  { { /usr/bin/shasum -a 256 "$1" 2>/dev/null || /usr/bin/openssl dgst -sha256 -r "$1"; } | cut -c1-64; }

cleanup() {
  [ -n "${STAGE:-}" ] && rm -rf "$STAGE"
  [ -n "${NEW_RT:-}" ] && [ -z "${ACTIVE:-}" ] && rm -rf "$NEW_RT"
  [ -n "${MADE_DEST:-}" ] && [ -z "${ACTIVE:-}" ] && { rm -f "$DEST/.field04-install"; rmdir "$DEST" 2>/dev/null; }
  return 0
}

stop_job() {
  local i=0
  launchctl print "$JOB" >/dev/null 2>&1 || return 0
  launchctl bootout "$JOB" 2>/dev/null
  while launchctl print "$JOB" >/dev/null 2>&1; do   # stopping isn't instant
    [ $i -ge 75 ] && return 1
    sleep 0.2; i=$((i + 1))
  done
}

start_job() {
  local i
  for i in 1 2 3 4 5; do
    launchctl bootstrap "gui/$(id -u)" "$PLIST" 2>"$STAGE/start.txt" && return 0
    sleep 1
  done
  return 1
}

new_log() { tail -c "+$((LOG_START + 1))" "$LOG" 2>/dev/null; }

wait_until_running() {   # sets RESULT to connected, waiting, busy or silent
  local i=0
  RESULT=silent
  while [ $i -lt 100 ]; do
    case "$(new_log)" in
      *"connected on"*) RESULT=connected; return 0 ;;
      *"already running"*) RESULT=busy; return 1 ;;
      *"waiting for the board"*) RESULT=waiting; return 0 ;;
    esac
    sleep 0.2; i=$((i + 1))
  done
  return 1
}

# Loads the bridge the way it will run, without contacting the board or any AI tool.
check_runtime() {
  "$1/venv/bin/python" -I -B - "$2" >"$STAGE/check.txt" 2>&1 <<'PY'
import importlib.util, sys
from zoneinfo import ZoneInfo
import bleak, libusb_package, psutil, serial, usb.core
from Crypto.Cipher import AES
ZoneInfo("America/New_York")
assert libusb_package.get_libusb1_backend() is not None, "USB library did not load"
from pathlib import Path
sys.path.insert(0, str(Path(sys.argv[1]).parent))
spec = importlib.util.spec_from_file_location("bridge", sys.argv[1])
b = importlib.util.module_from_spec(spec); spec.loader.exec_module(b)
b.Mac().controls(); b.find_port()
PY
}

build_runtime() {
  local v want got
  say "Downloading Python and the other parts for this Mac..."
  curl -fsSL --proto '=https' --retry 2 --connect-timeout 15 -o "$STAGE/uv.tgz" \
    "${FIELD04_UV_URL:-https://github.com/astral-sh/uv/releases/download/$UV_VERSION}/uv-$ARCH-apple-darwin.tar.gz" \
    || fail "the download didn't work." "Check the internet connection, then run this again."
  v="UV_SHA_$ARCH"; want=${!v}; got=$(sha "$STAGE/uv.tgz")
  [ "$got" = "$want" ] || fail "a downloaded file didn't match its expected checksum, so it was not used."
  tar -xzf "$STAGE/uv.tgz" -C "$STAGE" --strip-components 1 || fail "a downloaded file couldn't be opened."

  # Ignore any uv settings already on this Mac, and keep everything inside our own folder.
  for v in $(compgen -e | grep '^UV_'); do unset "$v"; done
  export UV_NO_CONFIG=1 UV_MANAGED_PYTHON=1 UV_CACHE_DIR="$STAGE/cache"
  NEW_RT="$DEST/runtime-$(date +%Y%m%d%H%M%S)"
  export UV_PYTHON_INSTALL_DIR="$NEW_RT/python"
  mkdir "$NEW_RT" || fail "couldn't write to $DEST."
  {
    "$STAGE/uv" python install -q --no-bin "cpython-$PY_VERSION-macos-$ARCH-none" &&
    "$STAGE/uv" venv -q --no-project --python "cpython-$PY_VERSION-macos-$ARCH-none" "$NEW_RT/venv" &&
    "$STAGE/uv" pip install -q --python "$NEW_RT/venv/bin/python" --require-hashes --only-binary :all: -r "$SRC/requirements.txt"
  } >"$STAGE/build.txt" 2>&1 || fail "Python or one of its parts couldn't be set up." "$(tail -5 "$STAGE/build.txt")"
  printf '%s' "$RT_ID" >"$NEW_RT/id"
  RT=$NEW_RT
}

# Writes the login item, and reports which AI agents it can find.
write_plist() {
  "$RT/venv/bin/python" -I -B - "$DEST" "$RT" "$LABEL" "$LOG" "$STAGE/job.plist" "$STAGE/app/field04_bridge.py" "$STAGE/on_path" <<'PY'
import importlib.util, os, plistlib, pwd, re, shutil, subprocess, sys, tempfile
dest, rt, label, log, out, bridge, on_path = sys.argv[1:]
home = os.path.expanduser("~")

def login_path():
    """The folders your own Terminal searches, so tools installed in unusual places are found."""
    shell = pwd.getpwuid(os.getuid()).pw_shell or "/bin/zsh"
    with tempfile.TemporaryFile("w+", errors="replace") as f:
        try:
            p = subprocess.Popen([shell, "-lic", 'printf "\\n@@PATH=%s\\n" "$PATH"'], stdin=subprocess.DEVNULL,
                                 stdout=f, stderr=subprocess.DEVNULL, start_new_session=True)
            try:
                p.wait(10)
            except subprocess.TimeoutExpired:
                os.killpg(p.pid, 9); p.wait()
        except OSError:
            return []
        f.seek(0)
        m = re.findall(r"^@@PATH=(.*)$", f.read(), re.M)
    return [d for d in m[-1].split(":") if d.startswith("/")] if m else []

shell_path = login_path()
if f"{home}/.local/bin" in (d.rstrip("/") for d in shell_path):
    open(on_path, "w").close()   # so "field04" works by name in Terminal
found = [os.path.dirname(p) for p in (shutil.which(t, path=":".join(shell_path)) for t in ("claude", "codex", "agy", "node", "gh")) if p]
std = [f"{home}/.local/bin", f"{home}/.claude/local", "/opt/homebrew/bin", "/usr/local/bin", "/usr/bin", "/bin", "/usr/sbin", "/sbin"]
path = ":".join(dict.fromkeys(found + std))
with open(out, "wb") as f:
    plistlib.dump({"Label": label, "ProgramArguments": [f"{rt}/venv/bin/python", f"{dest}/field04_bridge.py"],
                   "WorkingDirectory": dest, "RunAtLoad": True, "KeepAlive": True, "ThrottleInterval": 10,
                   "EnvironmentVariables": {"PATH": path, "LANG": "en_US.UTF-8"},
                   "StandardOutPath": log, "StandardErrorPath": log}, f)

os.environ["PATH"] = path   # look for the agents the way the bridge will
sys.path.insert(0, os.path.dirname(bridge))
spec = importlib.util.spec_from_file_location("bridge", bridge)
b = importlib.util.module_from_spec(spec); spec.loader.exec_module(b)
missing = []
for i, name in enumerate(b.NAMES):
    cmd = b.COMMANDS[i]
    if not b.installed(i):
        missing.append(name)
    elif cmd == "codex":
        print("  Codex: found")
    elif b.tool(cmd):
        print(f"  {name}: found. For its usage limits, sign in to the '{cmd}' command if you haven't")
    elif cmd == "agy":
        print("  Gemini: found, but its usage limits need the 'agy' command:")
        print("    curl -fsSL https://antigravity.google/cli/install.sh | bash")
        print("    Then sign in with 'agy' and run: field04 restart")
    else:
        print(f"  {name}: found, but its usage limits need the '{cmd}' command. Install it, sign in, then run: field04 restart")
if missing:
    print(f"  Not on this Mac: {', '.join(missing)}. The screen leaves out what isn't installed, and adds it if you install it later")
PY
}

main() {
  set -u
  LABEL=${FIELD04_LABEL:-local.field04-bridge}   # only tests change this
  JOB="gui/$(id -u)/$LABEL"
  HERE=$(cd "$(dirname "$0")" 2>/dev/null && pwd)
  SRC="$HERE/files"
  DEST="$HOME/Library/Application Support/FIELD-04"
  STATUS="FIELD-04 Status.app"
  PLIST="$HOME/Library/LaunchAgents/$LABEL.plist"
  LOG="$HOME/Library/Logs/field04-bridge.log"

  say "FIELD-04 installer"; say ""
  [ "$(uname -s)" = Darwin ] || fail "this only works on a Mac."
  [ "$(id -u)" != 0 ] || fail "run it as yourself, without sudo."
  for f in "$SRC/field04_bridge.py" "$SRC/field04_office.py" "$SRC/config.json" "$SRC/requirements.txt" "$SRC/field04" "$HERE/Uninstall FIELD-04.command"; do
    cat "$f" >/dev/null 2>&1 || fail "couldn't read \"$(basename "$f")\"." \
      "Keep everything in the FIELD-04 Installer folder together. If macOS asked whether Terminal may" \
      "use this folder, allow it, or move the folder to your home folder and try again."
  done
  if [ -n "${FIELD04_ARCH:-}" ]; then ARCH=$FIELD04_ARCH
  elif [ "$(/usr/sbin/sysctl -n hw.optional.arm64 2>/dev/null)" = 1 ]; then ARCH=aarch64
  else ARCH=x86_64; fi

  # Never take over a copy that something else set up.
  if [ -f "$PLIST" ]; then
    OLD=$(/usr/libexec/PlistBuddy -c 'Print :WorkingDirectory' "$PLIST" 2>/dev/null)
    [ "$OLD" = "$DEST" ] || fail "this Mac already runs FIELD-04 from ${OLD:-another folder}." "Nothing was changed."
  elif launchctl print "$JOB" >/dev/null 2>&1; then
    fail "this Mac is already running a FIELD-04 bridge that this installer didn't set up." "Nothing was changed."
  fi
  if [ -d "$DEST" ] && [ ! -f "$DEST/.field04-install" ] && [ -n "$(ls -A "$DEST" 2>/dev/null)" ]; then
    fail "the folder $DEST already exists and wasn't made by this installer." "Nothing was changed."
  fi

  trap cleanup EXIT
  trap 'exit 1' INT TERM HUP
  [ -f "$DEST/.field04-install" ] || MADE_DEST=1
  mkdir -p "$DEST" "$HOME/Library/LaunchAgents" "$HOME/Library/Logs" || fail "couldn't create $DEST."
  : >"$DEST/.field04-install"
  STAGE=$(mktemp -d "$DEST/.stage.XXXXXX") || fail "couldn't write to $DEST."
  mkdir "$STAGE/app"
  # cat, not cp, so the copies don't carry the "came from another computer" mark
  cat "$SRC/field04_bridge.py" >"$STAGE/app/field04_bridge.py"
  cat "$SRC/field04_office.py" >"$STAGE/app/field04_office.py"
  /usr/bin/ditto "$SRC/$STATUS" "$STAGE/app/$STATUS" &&
    /usr/bin/codesign --verify --strict "$STAGE/app/$STATUS" ||
    fail "the Claude desktop status helper is missing or damaged."
  if [ -e "$DEST/$STATUS" ] &&
     [ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$DEST/$STATUS/Contents/Info.plist" 2>/dev/null)" != local.field04.claude-status ]; then
    fail "another app already uses $DEST/$STATUS. It was left alone."
  fi
  cat "$SRC/config.json" >"$STAGE/app/config.json"
  [ -f "$SRC/field04-board.bin" ] && cat "$SRC/field04-board.bin" >"$STAGE/app/field04-board.bin"
  cat "$SRC/field04" >"$STAGE/field04"; chmod 755 "$STAGE/field04"
  cat "$HERE/Uninstall FIELD-04.command" >"$STAGE/uninstall"; chmod 755 "$STAGE/uninstall"

  # Reuse the Python that's already installed when it's the right one and still works.
  RT_ID="$ARCH $PY_VERSION $(sha "$SRC/requirements.txt")"; RT=""
  if [ -f "$PLIST" ]; then
    p=$(/usr/libexec/PlistBuddy -c 'Print :ProgramArguments:0' "$PLIST" 2>/dev/null); p=${p%/venv/bin/python}
    case "$p" in "$DEST"/runtime-*)
      [ "$(cat "$p/id" 2>/dev/null)" = "$RT_ID" ] && check_runtime "$p" "$STAGE/app/field04_bridge.py" && RT=$p ;;
    esac
  fi
  if [ -n "$RT" ]; then say "Updating the bridge..."; else
    build_runtime
    check_runtime "$RT" "$STAGE/app/field04_bridge.py" || fail "the bridge didn't pass its check on this Mac." "$(tail -5 "$STAGE/check.txt")"
  fi
  TOOLS=$(write_plist) || fail "couldn't prepare the login item."
  /usr/bin/plutil -lint -s "$STAGE/job.plist" || fail "couldn't prepare the login item."

  # Switch over. Up to here, an existing install hasn't been touched and is still running.
  trap '' INT TERM HUP
  [ -f "$PLIST" ] && cat "$PLIST" >"$STAGE/old.plist"
  [ -f "$DEST/field04_bridge.py" ] && cat "$DEST/field04_bridge.py" >"$STAGE/old_bridge.py"
  [ -f "$DEST/field04_office.py" ] && cat "$DEST/field04_office.py" >"$STAGE/old_office.py"
  [ -f "$DEST/field04-board.bin" ] && mv "$DEST/field04-board.bin" "$STAGE/old_board.bin"
  KEPT=""; [ -f "$DEST/config.json" ] && KEPT=1
  LOG_START=$(cat "$LOG" 2>/dev/null | wc -c); LOG_START=$((LOG_START))
  RESULT=silent
  if stop_job && mv "$STAGE/app/field04_bridge.py" "$DEST/field04_bridge.py" &&
     mv "$STAGE/app/field04_office.py" "$DEST/field04_office.py" &&
     { [ ! -d "$DEST/$STATUS" ] || mv "$DEST/$STATUS" "$STAGE/old_status"; } &&
     mv "$STAGE/app/$STATUS" "$DEST/$STATUS" &&
     { [ ! -f "$STAGE/app/field04-board.bin" ] || mv "$STAGE/app/field04-board.bin" "$DEST/field04-board.bin"; } &&
     { [ -n "$KEPT" ] || mv "$STAGE/app/config.json" "$DEST/config.json"; } &&
     mv "$STAGE/job.plist" "$PLIST" && chmod 644 "$PLIST" && start_job && wait_until_running; then
    ACTIVE=1
  else
    WHY=$(new_log | tail -5; cat "$STAGE/start.txt" 2>/dev/null)
    stop_job
    [ -d "$STAGE/app/$STATUS" ] || mv "$DEST/$STATUS" "$STAGE/app/$STATUS"
    [ ! -d "$STAGE/old_status" ] || mv "$STAGE/old_status" "$DEST/$STATUS"
    rm -f "$DEST/field04-board.bin" "$DEST/field04_office.py"
    [ ! -f "$STAGE/old_office.py" ] || mv "$STAGE/old_office.py" "$DEST/field04_office.py"
    [ -f "$STAGE/old_board.bin" ] && mv "$STAGE/old_board.bin" "$DEST/field04-board.bin"
    if [ -f "$STAGE/old.plist" ] && [ -f "$STAGE/old_bridge.py" ]; then
      cat "$STAGE/old_bridge.py" >"$DEST/field04_bridge.py"; cat "$STAGE/old.plist" >"$PLIST"; start_job
      fail "the new version didn't start, so the previous one was put back." "$WHY"
    fi
    rm -f "$PLIST" "$DEST/field04_bridge.py"; [ -n "$KEPT" ] || rm -f "$DEST/config.json"
    [ "$RESULT" = busy ] && fail "another copy of the bridge is already running on this Mac."
    fail "the bridge didn't start." "$WHY"
  fi
  mv "$STAGE/uninstall" "$DEST/Uninstall FIELD-04.command"
  mv "$STAGE/field04" "$DEST/field04"
  CLI_LINK="$HOME/.local/bin/field04"
  mkdir -p "$HOME/.local/bin" 2>/dev/null || true
  if [ ! -e "$CLI_LINK" ] || [ "$(readlink "$CLI_LINK" 2>/dev/null)" = "$DEST/field04" ]; then
    ln -sf "$DEST/field04" "$CLI_LINK" 2>/dev/null || true
  fi
  for d in "$DEST"/runtime-*; do [ "$d" = "$RT" ] || rm -rf "$d"; done

  say ""; say "FIELD-04 is installed and starts by itself when you log in."
  if [ "$RESULT" = connected ]; then say "  Board: connected"
  else say "  Board: not plugged in yet. Connect it by USB and it starts by itself"; fi
  [ -f "$DEST/field04-board.bin" ] && say "  Boards with firmware 1.3 or newer are now updated too. The screen goes dark for about a minute while that happens"
  say "$TOOLS"
  say "  Optional Claude desktop activity on this Mac: field04 claude-status"
  [ -n "$KEPT" ] && say "  Your existing config.json was kept"
  if [ -L "$CLI_LINK" ] && [ "$(readlink "$CLI_LINK" 2>/dev/null)" = "$DEST/field04" ]; then
    say "  Helper command: field04 status | logs | restart | print | flash"
    if [ ! -f "$STAGE/on_path" ]; then
      say "  Terminal can't find field04 by name yet. To fix that, paste this line, then open a new window:"
      case "${SHELL:-}" in
        */bash) say "    echo 'export PATH=\"\$HOME/.local/bin:\$PATH\"' >> ~/.bash_profile" ;;
        */fish) say "    fish_add_path ~/.local/bin" ;;
        *)      say "    echo 'export PATH=\"\$HOME/.local/bin:\$PATH\"' >> ~/.zshrc" ;;
      esac
      say "  Until then, use ~/.local/bin/field04 instead"
    fi
  fi
  say ""; say "To remove it later, run 'field04 uninstall' or open \"Uninstall FIELD-04.command\" in:"; say "  $DEST"
}

main "$@"; exit
