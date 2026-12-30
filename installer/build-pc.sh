#!/bin/bash
# Makes the Linux and Windows installers: FIELD-04-Linux.tar.gz and FIELD-04-Windows.zip.
# Usage: installer/build-pc.sh OUTPUT_FOLDER [field04-firmware.bin]
# As with build.sh, give it a firmware.factory.bin and the installers also update boards.
set -eu
out=$(cd "${1:?Give an output folder}" && pwd); firmware=${2:-}
[ -z "$firmware" ] || firmware=$(cd "$(dirname "$firmware")" && pwd)/$(basename "$firmware")
cd "$(dirname "$0")"
work=$(mktemp -d); trap 'rm -rf "${work:?}"' EXIT
mkdir -p "$work/files" "$work/linux/FIELD-04" "$work/windows/FIELD-04"
cat ../field04_bridge.py >"$work/files/field04_bridge.py"
cat ../field04_office.py >"$work/files/field04_office.py"
cat ../field04_pc.py >"$work/files/field04_pc.py"
cat ../config.json >"$work/files/config.json"
cat requirements-pc.txt >"$work/files/requirements.txt"
if [ -n "$firmware" ]; then
  tail -c +65537 "$firmware" >"$work/files/field04-board.bin"
  grep -aq 'field04-ai ' "$work/files/field04-board.bin" || { echo "Stopped: $firmware isn't FIELD-04 firmware." >&2; exit 1; }
fi
for f in linux windows; do cp -R "$work/files" "$work/$f/FIELD-04/files"; done
for f in install field04 uninstall; do cat "linux/$f" >"$work/linux/FIELD-04/$f"; chmod 755 "$work/linux/FIELD-04/$f"; bash -n "$work/linux/FIELD-04/$f"; done
for f in install.ps1 field04.ps1; do cat "windows/$f" >"$work/windows/FIELD-04/$f"; done
if grep -arnoE '/Users/[a-z]+' "$work"; then echo "Stopped: a personal path is in the package." >&2; exit 1; fi
COPYFILE_DISABLE=1 tar -czf "$out/FIELD-04-Linux.tar.gz" -C "$work/linux" FIELD-04
python3 -c 'import shutil, sys; shutil.make_archive(sys.argv[1], "zip", sys.argv[2], "FIELD-04")' "$out/FIELD-04-Windows" "$work/windows"
echo "Made: $out/FIELD-04-Linux.tar.gz and $out/FIELD-04-Windows.zip"
