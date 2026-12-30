#!/bin/bash
# Removes what "Install FIELD-04.command" added for the signed-in user, and nothing else.

say()  { printf '%s\n' "$*"; }
quit() { say "$1"; exit "${2:-1}"; }

main() {
  set -u
  local label job dest plist log dir answer d i
  label=${FIELD04_LABEL:-local.field04-bridge}; job="gui/$(id -u)/$label"
  dest="$HOME/Library/Application Support/FIELD-04"
  plist="$HOME/Library/LaunchAgents/$label.plist"
  log="$HOME/Library/Logs/field04-bridge.log"

  [ "$(id -u)" != 0 ] || quit "Run this as yourself, without sudo."
  if [ -f "$plist" ]; then
    dir=$(/usr/libexec/PlistBuddy -c 'Print :WorkingDirectory' "$plist" 2>/dev/null)
    [ "$dir" = "$dest" ] || quit "This Mac runs FIELD-04 from ${dir:-another folder}, which the installer didn't set up. Nothing was changed."
  elif [ ! -f "$dest/.field04-install" ]; then
    quit "FIELD-04 isn't installed on this Mac." 0
  fi
  if [ "${1:-}" != --yes ]; then
    printf 'Remove FIELD-04 and its settings from this Mac? Type y and press Return: '
    read -r answer || answer=""
    case "$answer" in y|Y|yes|Yes) ;; *) quit "Nothing was changed." 0 ;; esac
  fi

  if [ -f "$plist" ] && launchctl print "$job" >/dev/null 2>&1; then
    launchctl bootout "$job" 2>/dev/null; i=0
    while launchctl print "$job" >/dev/null 2>&1; do
      [ $i -ge 75 ] && quit "The bridge didn't stop, so nothing was removed. Restart the Mac and try again."
      sleep 0.2; i=$((i + 1))
    done
  fi
  rm -f "$plist" "$log"
  if [ -L "$HOME/.local/bin/field04" ] && [ "$(readlink "$HOME/.local/bin/field04" 2>/dev/null)" = "$dest/field04" ]; then
    rm -f "$HOME/.local/bin/field04"
  fi
  if [ -f "$dest/.field04-install" ]; then   # only the items the installer makes
    if [ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$dest/FIELD-04 Status.app/Contents/Info.plist" 2>/dev/null)" = local.field04.claude-status ]; then
      rm -rf "$dest/FIELD-04 Status.app"
    fi
    for d in "$dest"/runtime-* "$dest"/.stage.*; do [ -d "$d" ] && rm -rf "$d"; done
    rm -f "$dest/field04_bridge.py" "$dest/field04_office.py" "$dest/config.json" "$dest/field04-board.bin" "$dest/.board-update.json" "$dest/.office.json" "$dest/.bluetooth-key" "$dest/field04" "$dest/Uninstall FIELD-04.command" "$dest/.DS_Store"
    if [ -n "$(ls -A "$dest" | grep -vxF .field04-install)" ]; then
      say "Left in place, because it holds files the installer didn't make: $dest"
    else
      rm -f "$dest/.field04-install"; rmdir "$dest"
    fi
  fi
  say "FIELD-04 has been removed from this Mac."
}

main "$@"; exit
