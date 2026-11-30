# Gemeinsame Installationsroutine fuer PIHKX (macOS, Apple Silicon).
# Wird von install-macos.sh eingebunden.
#
# Hintergrund: Eine aus dem Internet geladene, nur ad hoc signierte App
# haengt beim Start (Dock-Symbol huepft, kein Fenster). Eine frisch mit
# ditto geschriebene Kopie ohne Attribute, neu signiert, startet normal.

pihkx_install() {
    local SRC="$1"
    local DEST_DIR DEST

    if [ "$(uname -m)" != "arm64" ]; then
        echo "PIHKX benoetigt einen Mac mit Apple Silicon (M1 oder neuer)."
        return 1
    fi
    if [ ! -d "$SRC" ]; then
        echo "PIHKX.app nicht gefunden: $SRC"
        return 1
    fi
    if pgrep -x PIHKX >/dev/null 2>&1; then
        echo "PIHKX laeuft noch. Bitte PIHKX beenden und die Installation erneut starten."
        return 1
    fi

    # Ziel: /Applications, wenn beschreibbar (Admin), sonst ~/Applications
    if [ -w /Applications ]; then
        DEST_DIR="/Applications"
    else
        DEST_DIR="$HOME/Applications"
        mkdir -p "$DEST_DIR"
    fi
    DEST="$DEST_DIR/PIHKX.app"

    if [ -e "$DEST" ]; then
        echo "Ersetze vorhandene Version in $DEST_DIR ..."
        if ! rm -rf "$DEST"; then
            echo "Die vorhandene Version in $DEST_DIR kann nicht ersetzt werden."
            echo "Bitte $DEST im Finder in den Papierkorb legen und erneut starten."
            return 1
        fi
    fi

    echo "Kopiere PIHKX nach $DEST_DIR ..."
    ditto --norsrc --noextattr --noacl "$SRC" "$DEST"
    echo "Signiere ..."
    codesign --force --deep --sign - "$DEST" 2>/dev/null

    if [ "$DEST_DIR" != "/Applications" ] && [ -e /Applications/PIHKX.app ]; then
        echo
        echo "Hinweis: In /Applications liegt noch eine aeltere PIHKX-Version."
        echo "Diese bitte im Finder in den Papierkorb legen (Admin-Passwort noetig)."
    fi

    echo
    echo "PIHKX wurde installiert: $DEST"
    open "$DEST"
}
