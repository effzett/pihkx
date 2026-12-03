# PIHKX

Hilfsprogramm für Prüfungsausschüsse der IHK-Abschlussprüfung **Fachinformatiker/-in**
(Verordnung von 2020, alle vier Fachrichtungen). Nachfolger von
[PIHK](https://github.com/effzett/pihk), als eigenständiges Programm neu aufgebaut.

Zweck: in der Prüfung schnell und präzise sehen,

- welches Ergebnis (Teil 2, Gesamt, bestanden/nicht bestanden) sich aus den Punkten ergibt,
- welche Punktzahl in Präsentation + Fachgespräch zu welchen Noten führt,
- ob und in welchem Bereich eine mündliche Ergänzungsprüfung (MEP) zulässig ist
  und welche MEP-Punkte zum Bestehen reichen.

## Aufbau

| Ordner | Inhalt |
|---|---|
| `src/core/` | Rechenkern in reinem C++17 (ohne Qt): Notenschlüssel, Regelwerke, Bewertung, Simulation |
| `src/daten/` | Prüferliste und Prüflingsdatei (JSON, Qt Core), Prüfung der Ausschussbesetzung |
| `src/app/` | Qt-6-Oberfläche (zurzeit eine vorläufige Prüfansicht und der Dialog „Prüfer und Ausschüsse“) |
| `tests/` | Einzeltests und Vergleichstest gegen die Rechenlogik von PIHK 3.6.0 (`tests/legacy/`) |
| `windows/`, `macos/` | Windows-Installer (Inno Setup, mit Bildern), macOS-Installationsskript; Linux: `resources/linux/` (Startmenü-Eintrag) |
| `resources/` | App-Symbole (`pihkx.icns`, `pihkx.ico`, `pihkx-256.png`); Vorlagen in `resources/logo/` (Varianten a, b, c) |
| `tools/` | `erzeuge_icons.py`: erzeugt alle Symbole und Logo-Bilder aus einer Vorlage; `mac-test.sh`: lokal bauen und starten (Mac); `linux-appimage.sh`: Linux-Build als AppImage packen |
| `docs/` | Handbuch (`handbuch/pihkx.tex`), Dateiformate, Release-Ablauf, Befunde aus PIHK 3, `bilder/` (PNG + PDF für LaTeX) |

## Regeln

Grundlage ist die Fachinformatikerausbildungsverordnung (FIAusbV) vom 28.02.2020:
Gewichtung 20/50/10/10/10 %, Projektarbeit Dokumentation : Präsentation+Fachgespräch = 50 : 50,
Bestehensregeln (Gesamt und Teil 2 mindestens ausreichend, mindestens drei Bereiche von Teil 2
ausreichend, keiner ungenügend), MEP nur in einem schriftlichen Bereich von Teil 2, wenn er
schlechter als ausreichend ist und die MEP den Ausschlag geben kann, Gewichtung 2 : 1.

Gerundet wird auf jeder Stufe kaufmännisch auf ganze Punkte (wie PIHK 3 und das IHK-Ausgabeblatt).

## Bauen

Voraussetzungen: CMake ≥ 3.21, C++17-Compiler, Qt ≥ 6.4 (Widgets).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Nur Rechenkern und Tests (ohne Qt): `-DPIHKX_BUILD_APP=OFF`.
Ausführlicher Vergleich mit PIHK 3 (85,8 Mio. Kombinationen, einige Minuten):
`PIHKX_VOLL=1 ./build/tests/test_vergleich_pihk3`.

## Änderungen und Versionen

Siehe `CHANGELOG.md` und `docs/release.md`.

## Branches und Releases

- `develop`: Arbeitszweig, jeder Push baut und testet (Artefakte im Actions-Tab).
- `master`: nur freigegebene Stände. Release über ein annotiertes Tag `x.y.z` (ohne „v“)
  auf einem master-Commit.
- Versionsnummer: `CMakeLists.txt`, `docs/handbuch/version.tex` und `CHANGELOG.md` – gleich halten (Test `versionen`).

## Lizenz

LGPL-3.0, siehe `LICENSE`.
