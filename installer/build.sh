#!/bin/bash
# Makes "FIELD-04 Installer.zip" from the current bridge. Run it again after changing the bridge.
# Usage: installer/build.sh [field04-firmware.bin]
# Give it a firmware.factory.bin and the installer also updates boards. Without one, it leaves them alone.
# Only the files named here go in: never backup/ (it can hold Wi-Fi settings), firmware/ or .venv/.
set -eu
here=$(cd "$(dirname "$0")" && pwd); name="FIELD-04 Installer"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/$name/files"
for f in "Install FIELD-04.command" "Uninstall FIELD-04.command" "Read me first.txt"; do cat "$here/$f" >"$work/$name/$f"; done
cat "$here/requirements.txt" >"$work/$name/files/requirements.txt"
cat "$here/field04" >"$work/$name/files/field04"
cat "$here/../field04_bridge.py" >"$work/$name/files/field04_bridge.py"
cat "$here/../field04_office.py" >"$work/$name/files/field04_office.py"
"$here/../macos/build-status.sh" "$work/$name/files"
cat "$here/../config.json" >"$work/$name/files/config.json"
if [ $# -ge 1 ]; then   # the program itself starts 64 KB in, after the parts that only a full flash writes
  tail -c +65537 "$1" >"$work/$name/files/field04-board.bin"
  grep -aq 'field04-ai ' "$work/$name/files/field04-board.bin" || { echo "Stopped: $1 isn't FIELD-04 firmware." >&2; exit 1; }
fi
chmod 755 "$work/$name"/*.command "$work/$name/files/field04"
for f in "$work/$name"/*.command "$work/$name/files/field04"; do /bin/bash -n "$f"; done
if grep -arnoE '/Users/[a-z]+' "$work/$name"; then echo "Stopped: a personal path is in the package." >&2; exit 1; fi
rm -f "$here/$name.zip"
/usr/bin/ditto -c -k --norsrc --noextattr --keepParent "$work/$name" "$here/$name.zip"
echo "Made: $here/$name.zip"
