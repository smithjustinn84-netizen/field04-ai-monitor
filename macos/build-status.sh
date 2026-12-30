#!/bin/bash
# Builds the optional universal Mac status reader. No Xcode install is needed by the end user.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
dest=${1:-"$here/.."}
app="$dest/FIELD-04 Status.app"
stage=$(mktemp -d "$dest/.status.XXXXXX"); trap 'rm -rf "$stage"' EXIT
out="$stage/FIELD-04 Status.app"
mkdir -p "$out/Contents/MacOS"
cp "$here/Info.plist" "$out/Contents/Info.plist"
clang -O2 -Wall -Wextra -Werror -fobjc-arc -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 \
      -framework AppKit -framework ApplicationServices "$here/ClaudeStatus.m" -o "$out/Contents/MacOS/Field04Status"
codesign --force --options runtime --sign - "$out"
codesign --verify --strict "$out"
if [ -e "$app" ]; then
    [ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$app/Contents/Info.plist")" = local.field04.claude-status ] || exit 1
    mv "$app" "$stage/previous"
fi
mv "$out" "$app" || { [ ! -d "$stage/previous" ] || mv "$stage/previous" "$app"; exit 1; }
