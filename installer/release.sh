#!/bin/bash
# Builds the installer and publishes it as a GitHub release. Usage: installer/release.sh v1.0.1
# Needs the GitHub command line tool (gh), signed in, and everything committed and pushed.
set -eu
version=${1:?Give a version, such as v1.0.1}
cd "$(dirname "$0")/.."
[ -z "$(git status --porcelain)" ] || { echo "Commit your changes first." >&2; exit 1; }
git fetch -q origin
[ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || { echo "Push to main first." >&2; exit 1; }
installer/build.sh
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cat "installer/FIELD-04 Installer.zip" >"$work/FIELD-04-Installer.zip"   # no spaces, so the link stays the same
gh release create "$version" "$work/FIELD-04-Installer.zip" --target "$(git rev-parse HEAD)" --title "FIELD-04 $version" --latest \
  --notes 'Install or update: open Terminal, paste this line and press Return.

```bash
curl -fsSL https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.sh | bash
```

Or download FIELD-04-Installer.zip below and follow "Read me first.txt" inside it.'
