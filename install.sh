#!/bin/bash
# Downloads the latest FIELD-04 installer and runs it:
#   curl -fsSL https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.sh | bash
# It needs no password. The download is deleted afterwards.
URL=https://github.com/smithjustinn84-netizen/field04-ai-monitor/releases/latest/download/FIELD-04-Installer.zip

linux() {
  work=$(mktemp -d) || exit 1
  trap 'rm -rf "${work:?}"' EXIT
  echo "Downloading the FIELD-04 installer..."
  curl -fsSL --proto '=https' --retry 2 --connect-timeout 15 -o "$work/linux.tar.gz" "${URL%/*}/FIELD-04-Linux.tar.gz" ||
    { echo "The download didn't work. Check the internet connection. If that's fine, the latest release may not support Linux yet."; exit 1; }
  tar -xzf "$work/linux.tar.gz" -C "$work" || { echo "The download couldn't be opened."; exit 1; }
  bash "$work/FIELD-04/install" </dev/null
}

main() {
  set -u
  case "$(uname -s)" in
    Darwin) ;;
    Linux) linux; exit ;;
    *) echo "FIELD-04 works on a Mac, Linux and Windows. On Windows, use install.ps1 in PowerShell instead."; exit 1 ;;
  esac
  work=$(mktemp -d) || exit 1
  trap 'rm -rf "$work"' EXIT
  echo "Downloading the FIELD-04 installer..."
  curl -fsSL --proto '=https' --retry 2 --connect-timeout 15 -o "$work/installer.zip" "$URL" ||
    { echo "The download didn't work. Check the internet connection, then try again."; exit 1; }
  /usr/bin/ditto -x -k "$work/installer.zip" "$work" || { echo "The download couldn't be opened."; exit 1; }
  /bin/bash "$work/FIELD-04 Installer/Install FIELD-04.command" </dev/null
}

main "$@"; exit
