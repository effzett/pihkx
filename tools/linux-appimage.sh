#!/usr/bin/env bash
# Baut aus einem fertigen Linux-Build ein AppImage (x86_64) mit linuxdeploy.
#
# Aufruf: tools/linux-appimage.sh <build-ordner> <ausgabedatei.AppImage>
#
# Qt wird über qmake gefunden ($QMAKE, sonst qmake6/qmake im PATH). linuxdeploy
# und das Qt-Plugin werden aus $LINUXDEPLOY_DIR genommen oder heruntergeladen.
set -euo pipefail

BUILD=${1:?Build-Ordner fehlt}
AUSGABE=${2:?Ausgabedatei fehlt}
REPO=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$(dirname "$AUSGABE")"
AUSGABE=$(cd "$(dirname "$AUSGABE")" && pwd)/$(basename "$AUSGABE")

EXE=$(find "$BUILD" -type f -name PIHKX -perm -u+x | head -1)
[ -n "$EXE" ] || { echo "PIHKX nicht in $BUILD gefunden" >&2; exit 1; }
EXE=$(cd "$(dirname "$EXE")" && pwd)/PIHKX

ARBEIT=$(mktemp -d)
WERKZEUG=${LINUXDEPLOY_DIR:-$ARBEIT/werkzeug}
mkdir -p "$WERKZEUG"
for t in linuxdeploy/linuxdeploy-x86_64 linuxdeploy-plugin-qt/linuxdeploy-plugin-qt-x86_64; do
    datei="$WERKZEUG/$(basename "$t").AppImage"
    if [ ! -x "$datei" ]; then
        curl -fsSL -o "$datei" "https://github.com/linuxdeploy/$(dirname "$t")/releases/download/continuous/$(basename "$t").AppImage"
        chmod +x "$datei"
    fi
done

cp "$REPO/resources/linux/pihkx.desktop" "$ARBEIT/pihkx.desktop"
cp "$REPO/resources/pihkx-256.png" "$ARBEIT/pihkx.png"

export QMAKE=${QMAKE:-$(command -v qmake6 || command -v qmake)}
export APPIMAGE_EXTRACT_AND_RUN=1     # ohne FUSE (CI, Container)
export PATH="$WERKZEUG:$PATH"         # linuxdeploy findet das Qt-Plugin im PATH
export OUTPUT=$(basename "$AUSGABE")
export LDAI_OUTPUT=$OUTPUT
echo "qmake: $QMAKE"

cd "$ARBEIT"
linuxdeploy-x86_64.AppImage --appdir AppDir -e "$EXE" -d pihkx.desktop -i pihkx.png \
    --plugin qt --output appimage
mv "$ARBEIT/$OUTPUT" "$AUSGABE"
echo "AppImage: $AUSGABE"
