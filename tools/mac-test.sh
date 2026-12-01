#!/bin/bash
# PIHKX auf dem Mac zum Testen starten – ohne DMG-Handarbeit.
#
#   tools/mac-test.sh            lokal bauen (aktueller Stand im Repo) und starten
#   tools/mac-test.sh --dmg      neueste PIHKX-*.dmg aus ~/Downloads (auch in
#                                entpackten Artefakt-Ordnern) nach ~/Applications
#                                installieren und starten
#   tools/mac-test.sh --dmg DATEI   diese DMG installieren und starten
#
# Eine laufende PIHKX wird vorher beendet (sonst holt "open" nur das alte
# Fenster nach vorn). Lokal gebaute Programme brauchen keine Signatur-Nacharbeit.
#
# Qt wird gesucht in $QT_DIR, sonst im neuesten ~/Qt/6.*/macos.
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$REPO/build-mac"

beende_laufende() {
    if pgrep -x PIHKX >/dev/null; then
        echo "Beende laufende PIHKX …"
        osascript -e 'tell application "PIHKX" to quit' >/dev/null 2>&1 || true
        for _ in 1 2 3 4 5 6 7 8 9 10; do
            pgrep -x PIHKX >/dev/null || return 0
            sleep 0.5
        done
        echo "PIHKX reagiert nicht (evtl. Speichern-Dialog offen) – wird beendet."
        pkill -x PIHKX || true
        sleep 0.5
    fi
}

finde_qt() {
    if [[ -n "${QT_DIR:-}" ]]; then echo "$QT_DIR"; return; fi
    local kandidat
    kandidat=$(ls -d "$HOME"/Qt/6.*/macos 2>/dev/null | sort -V | tail -1 || true)
    if [[ -z "$kandidat" ]]; then
        echo "Qt 6 nicht gefunden. Bitte QT_DIR setzen, z. B.:" >&2
        echo "  QT_DIR=\$HOME/Qt/6.8.3/macos tools/mac-test.sh" >&2
        exit 1
    fi
    echo "$kandidat"
}

# CMake/Ninja: aus dem PATH, sonst die vom Qt-Installer (~/Qt/Tools) oder Homebrew
finde_werkzeuge() {
    local d
    for d in "$HOME/Qt/Tools/CMake/CMake.app/Contents/bin" "$HOME/Qt/Tools/Ninja" /opt/homebrew/bin /usr/local/bin; do
        [[ -d "$d" ]] && PATH="$PATH:$d"
    done
    export PATH
    if ! command -v cmake >/dev/null; then
        echo "CMake nicht gefunden. Im Qt Maintenance Tool unter \"Developer and Designer Tools\"" >&2
        echo "CMake und Ninja installieren (oder: brew install cmake ninja)." >&2
        exit 1
    fi
}

lokal() {
    local qt
    qt=$(finde_qt)
    finde_werkzeuge
    echo "Qt: $qt"
    echo "CMake: $(command -v cmake)"
    if [[ ! -f "$BUILD/CMakeCache.txt" ]]; then
        local generator=()
        command -v ninja >/dev/null && generator=(-G Ninja)
        cmake -S "$REPO" -B "$BUILD" ${generator[@]+"${generator[@]}"} -DCMAKE_BUILD_TYPE=Release \
              -DCMAKE_PREFIX_PATH="$qt" -DCMAKE_OSX_ARCHITECTURES=arm64
    else
        # Version (aus CMakeLists.txt) und Build-Kennung (Git-Commit) bei jedem Lauf neu bestimmen
        cmake -U PIHKX_BUILD -U PIHKX_VERSION "$BUILD" >/dev/null
    fi
    cmake --build "$BUILD" -j"$(sysctl -n hw.ncpu)"
    local app
    app=$(find "$BUILD" -name PIHKX.app -maxdepth 4 -type d | head -1)
    [[ -n "$app" ]] || { echo "PIHKX.app nicht gefunden" >&2; exit 1; }
    beende_laufende
    echo "Starte $app"
    open "$app"
}

dmg() {
    local datei="${1:-}"
    if [[ -z "$datei" ]]; then
        datei=$(find "$HOME/Downloads" -maxdepth 3 -name 'PIHKX-*macos-arm64.dmg' -print0 2>/dev/null |
                xargs -0 ls -t 2>/dev/null | head -1 || true)
        [[ -n "$datei" ]] || { echo "Keine PIHKX-*.dmg in ~/Downloads gefunden." >&2; exit 1; }
    fi
    echo "DMG: $datei"
    local mp
    mp=$(mktemp -d)
    hdiutil attach -nobrowse -quiet -mountpoint "$mp" "$datei"
    beende_laufende
    mkdir -p "$HOME/Applications"
    rm -rf "$HOME/Applications/PIHKX.app"
    ditto --norsrc --noextattr --noacl "$mp/PIHKX.app" "$HOME/Applications/PIHKX.app"
    diskutil eject "$mp" >/dev/null || hdiutil detach -quiet "$mp" || true
    codesign --force --deep -s - "$HOME/Applications/PIHKX.app" 2>/dev/null
    echo "Installiert: ~/Applications/PIHKX.app"
    open "$HOME/Applications/PIHKX.app"
}

case "${1:-}" in
    --dmg) shift; dmg "${1:-}" ;;
    -h|--help) sed -n '2,13p' "$0" ;;
    "") lokal ;;
    *) echo "Unbekannte Option: $1 (Hilfe: --help)" >&2; exit 1 ;;
esac
