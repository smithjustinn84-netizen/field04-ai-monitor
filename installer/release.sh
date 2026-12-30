#!/bin/bash
# Builds the Mac installer and publishes it as a GitHub release, with the firmware GitHub built from the same commit.
# A firmware built on your own Mac has your user name inside it, in file paths, so that one isn't published.
# Usage: installer/release.sh v1.0.2
# Needs gh (signed in) and everything committed and pushed to main.
set -eu
version=${1:?Give a version, such as v1.0.2}
cd "$(dirname "$0")/.."
[ -z "$(git status --porcelain)" ] || { echo "Commit your changes first." >&2; exit 1; }
git fetch -q origin
[ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || { echo "Push to main first." >&2; exit 1; }
commit=$(git rev-parse HEAD)
runs() { gh run list --workflow release-firmware.yml --branch main --commit "$commit" --json databaseId,status,conclusion --jq "$1"; }
run=$(runs 'map(select(.conclusion == "success"))[0].databaseId // empty')
if [ -z "$run" ]; then
  run=$(runs 'map(select(.status != "completed"))[0].databaseId // empty')
  [ -n "$run" ] || { echo "GitHub has no good firmware build of this commit. Run: gh workflow run release-firmware.yml --ref main" >&2; exit 1; }
  echo "Waiting for GitHub to finish building the firmware..."
  gh run watch "$run" --exit-status >/dev/null || { echo "GitHub's firmware build failed: gh run view $run" >&2; exit 1; }
fi
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
gh run download "$run" --name field04-firmware --dir "$work"
mv "$work/firmware.factory.bin" "$work/field04-firmware.bin"
if grep -aq '/Users/' "$work/field04-firmware.bin"; then echo "Stopped: a personal path is in the firmware." >&2; exit 1; fi
installer/build.sh "$work/field04-firmware.bin"
cat "installer/FIELD-04 Installer.zip" >"$work/FIELD-04-Installer.zip"   # no spaces, so the link stays the same
installer/build-pc.sh "$work" "$work/field04-firmware.bin"
gh release create "$version" "$work/FIELD-04-Installer.zip" "$work/FIELD-04-Linux.tar.gz" "$work/FIELD-04-Windows.zip" "$work/field04-firmware.bin" \
  --target "$commit" --title "FIELD-04 $version" --latest \
  --notes '1. **New board, or firmware older than 1.3:** flash it once (one-click in Chrome/Edge at https://smithjustinn84-netizen.github.io/field04-ai-monitor/ or via `firmware/flash.sh --release`).

2. **Install or update the bridge on a Mac**: open Terminal, paste this line and press Return. Boards with firmware 1.3 or newer are then updated by themselves.

```bash
curl -fsSL https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.sh | bash
```

On Linux, use the same line. On Windows, open PowerShell and paste this one:

```powershell
irm https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.ps1 | iex
```

On a Mac you can also download `FIELD-04-Installer.zip` below and follow "Read me first.txt" inside it.'
gh workflow run release-firmware.yml --ref main ||
  { echo "Published, but the web flasher page wasn't updated. Run: gh workflow run release-firmware.yml --ref main" >&2; exit 1; }
echo "Published $version. The web flasher page updates in a few minutes."
