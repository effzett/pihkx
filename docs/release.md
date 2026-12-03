# Versionen und Releases

## Versionsnummer

`MAJOR.MINOR.PATCH` (Semantic Versioning). Die Nummer steht an **drei Stellen**, die gleich sein
müssen – der Test `versionen` (`ctest`) prüft das bei jedem Build:

| Datei | Stelle |
|---|---|
| `CMakeLists.txt` | `set(PIHKX_VERSION "x.y.z" …)` |
| `docs/handbuch/version.tex` | `\newcommand{\vnr}{x.y.z}` |
| `CHANGELOG.md` | oberste Überschrift `## [x.y.z] – …` |

Zusätzlich braucht die Änderungshistorie am Ende von `docs/handbuch/pihkx.tex` eine Zeile mit
`& x.y.z\\`.

Beim Release-Build kommt die Version aus dem Tag (`-DPIHKX_VERSION=<tag>`). Passt das Tag nicht
zu den Dateien, schlägt `versionen` fehl und es wird **nichts** veröffentlicht.

## Laufende Arbeit

Neue Einträge kommen unter die oberste Version in `CHANGELOG.md`, solange sie
„unveröffentlicht“ ist (Abschnitte *Neu*, *Geändert*, *Behoben*).

## Testen auf dem Mac

```
tools/mac-test.sh            # aktuellen Stand lokal bauen und starten (schnellster Weg)
tools/mac-test.sh --dmg      # neueste PIHKX-*.dmg aus ~/Downloads installieren und starten
```

Das Skript beendet eine laufende PIHKX vorher. Qt wird in `$QT_DIR` oder im neuesten
`~/Qt/6.*/macos` gesucht; gebaut wird nach `build-mac/` (von Git ignoriert). Lokal gebaute
Programme brauchen weder `ditto` noch eine neue Signatur.

## Release (zweistufig, damit die Handbuch-PDF zur Version passt)

1. **Claude auf `develop`:** Versionsnummer an allen drei Stellen setzen, im CHANGELOG
   „unveröffentlicht“ durch das Datum ersetzen, Zeile in der Änderungshistorie des Handbuchs
   (Datum statt „in Arbeit“), committen. **Dann stoppen** und Frank Bescheid geben.
2. **Frank:** Handbuch bauen (mit Frutiger) und committen:
   ```
   cd docs/handbuch && pdflatex pihkx.tex && pdflatex pihkx.tex && cd ../..
   git add docs/handbuch/pihkx.pdf && git commit -m "Handbuch-PDF x.y.z"
   ```
3. **Claude:** Merge-Commit auf `master` ohne Checkout, annotiertes Tag `x.y.z` (ohne „v“),
   `develop` nachziehen (Befehle wie bei PIHK, siehe Projekt-Notizen).
4. **Frank:** `git push origin master develop x.y.z`

Das Release enthält: `PIHKX-x.y.z-win64-setup.exe`, `PIHKX-x.y.z-win64.zip`,
`PIHKX-x.y.z-macos-arm64.dmg`, `PIHKX-macos-arm64.dmg` (fester Name für das
Installationsskript), `PIHKX-x.y.z-linux-x86_64.AppImage`, `PIHKX-Handbuch-x.y.z.pdf` (falls im Repo)
und `SHA256SUMS.txt`.

## Linux lokal

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j"$(nproc)"
tools/linux-appimage.sh build dist/PIHKX-test-linux-x86_64.AppImage
```

Braucht Qt 6 (qmake über `$QMAKE` oder im PATH) und lädt linuxdeploy beim ersten Lauf von GitHub.
