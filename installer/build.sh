#!/bin/bash
# Makes "FIELD-04 Installer.zip" from the current bridge. Run it again after changing the bridge.
# Only the files named here go in: never backup/ (it can hold Wi-Fi settings), firmware/ or .venv/.
set -eu
here=$(cd "$(dirname "$0")" && pwd); name="FIELD-04 Installer"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/$name/files"
for f in "Install FIELD-04.command" "Uninstall FIELD-04.command" "Read me first.txt"; do cat "$here/$f" >"$work/$name/$f"; done
cat "$here/requirements.txt" >"$work/$name/files/requirements.txt"
cat "$here/field04" >"$work/$name/files/field04"
cat "$here/../field04_bridge.py" >"$work/$name/files/field04_bridge.py"
cat "$here/../config.json" >"$work/$name/files/config.json"
chmod 755 "$work/$name"/*.command "$work/$name/files/field04"
for f in "$work/$name"/*.command "$work/$name/files/field04"; do /bin/bash -n "$f"; done
if grep -rnE '/Users/[a-z]' "$work/$name"; then echo "Stopped: a personal path is in the package." >&2; exit 1; fi
rm -f "$here/$name.zip"
/usr/bin/ditto -c -k --norsrc --noextattr --keepParent "$work/$name" "$here/$name.zip"
echo "Made: $here/$name.zip"
