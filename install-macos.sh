#!/bin/bash
# Installiert die neueste PIHKX-Version (macOS, Apple Silicon) direkt aus
# dem GitHub-Release. Aufruf im Terminal:
#   curl -fsSL https://raw.githubusercontent.com/effzett/pihkx/master/install-macos.sh | bash
set -u

REPO="effzett/pihkx"
URL="https://github.com/$REPO/releases/latest/download/PIHKX-macos-arm64.dmg"
COMMON="https://raw.githubusercontent.com/$REPO/master/macos/install_common.sh"

TMP="$(mktemp -d)"
cleanup() { diskutil eject "$TMP/mnt" >/dev/null 2>&1 || hdiutil detach "$TMP/mnt" -quiet >/dev/null 2>&1; rm -rf "$TMP"; }
trap cleanup EXIT

echo "Lade PIHKX herunter ..."
curl -fL --progress-bar -o "$TMP/PIHKX.dmg" "$URL" || { echo "Download fehlgeschlagen."; exit 1; }
curl -fsSL -o "$TMP/install_common.sh" "$COMMON" || { echo "Download fehlgeschlagen."; exit 1; }
# shellcheck source=macos/install_common.sh
source "$TMP/install_common.sh"

mkdir -p "$TMP/mnt"
hdiutil attach "$TMP/PIHKX.dmg" -nobrowse -readonly -mountpoint "$TMP/mnt" -quiet || { echo "DMG konnte nicht geoeffnet werden."; exit 1; }
pihkx_install "$TMP/mnt/PIHKX.app"
