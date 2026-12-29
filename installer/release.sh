#!/bin/bash
# Builds the Mac installer and pre-built ESP32-S3 factory binary, and publishes a GitHub release.
# Usage: installer/release.sh v1.0.2
# Needs gh (signed in), PlatformIO (pio), and everything committed and pushed to main.
set -eu
version=${1:?Give a version, such as v1.0.2}
cd "$(dirname "$0")/.."
export PATH="$HOME/.local/bin:$PATH"
[ -z "$(git status --porcelain)" ] || { echo "Commit your changes first." >&2; exit 1; }
git fetch -q origin
[ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || { echo "Push to main first." >&2; exit 1; }
installer/build.sh
pio run -d firmware
factory="firmware/.pio/build/field04/firmware.factory.bin"
[ -f "$factory" ] || { echo "Merged factory binary not found at $factory" >&2; exit 1; }
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cat "installer/FIELD-04 Installer.zip" >"$work/FIELD-04-Installer.zip"   # no spaces, so the link stays the same
cat "$factory" >"$work/field04-firmware.bin"
gh release create "$version" "$work/FIELD-04-Installer.zip" "$work/field04-firmware.bin" \
  --target "$(git rev-parse HEAD)" --title "FIELD-04 $version" --latest \
  --notes '1. **Flash the board** (one-click in Chrome/Edge at https://smithjustinn84-netizen.github.io/field04-ai-monitor/ or via `firmware/flash.sh --release`).

2. **Install or update the Mac bridge**: open Terminal, paste this line and press Return.

```bash
curl -fsSL https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.sh | bash
```

Or download `FIELD-04-Installer.zip` below and follow "Read me first.txt" inside it.'
gh workflow run release-firmware.yml --ref main ||
  { echo "Published, but the web flasher page wasn't updated. Run: gh workflow run release-firmware.yml --ref main" >&2; exit 1; }
echo "Published $version. The web flasher page updates in a few minutes."
