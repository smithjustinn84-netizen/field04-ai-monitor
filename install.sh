#!/bin/bash
# Downloads the latest FIELD-04 installer and runs it:
#   curl -fsSL https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.sh | bash
# It needs no password. The download is deleted afterwards.
URL=https://github.com/smithjustinn84-netizen/field04-ai-monitor/releases/latest/download/FIELD-04-Installer.zip

main() {
  set -u
  [ "$(uname -s)" = Darwin ] || { echo "FIELD-04 only works on a Mac."; exit 1; }
  work=$(mktemp -d) || exit 1
  trap 'rm -rf "$work"' EXIT
  echo "Downloading the FIELD-04 installer..."
  curl -fsSL --proto '=https' --retry 2 --connect-timeout 15 -o "$work/installer.zip" "$URL" ||
    { echo "The download didn't work. Check the internet connection, then try again."; exit 1; }
  /usr/bin/ditto -x -k "$work/installer.zip" "$work" || { echo "The download couldn't be opened."; exit 1; }
  /bin/bash "$work/FIELD-04 Installer/Install FIELD-04.command" </dev/null
}

main "$@"; exit
