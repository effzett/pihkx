# Änderungshistorie PIHKX

Format angelehnt an [Keep a Changelog](https://keepachangelog.com/de/1.1.0/), Versionen nach
[Semantic Versioning](https://semver.org/lang/de/) (`MAJOR.MINOR.PATCH`).

**Versionsnummer an drei Stellen gleich halten** (ein Test in `ctest` prüft das):
`PIHKX_VERSION` in `CMakeLists.txt`, `\vnr` in `docs/handbuch/version.tex` und die oberste
Versionsüberschrift hier. Ein Release entsteht nur über ein Tag `x.y.z` auf `master`.

## [1.5.0] – unveröffentlicht

Austausch von Prüflingsdateien zwischen Prüfern mit eigenen Prüferlisten abgesichert.

### Neu
- Rückfrage, bevor ein Wechsel vom Ausschuss aus der Datei auf einen eigenen Ausschuss Rollen
  verwirft (die beteiligten Prüfer stehen dort nicht – z. B. andere Kennungen beim Kollegen).

### Behoben
- Nach dem Wechsel auf einen eigenen Ausschuss und zurück auf „… (nur in der Datei)“ erschienen
  die Prüfer des eigenen Ausschusses ohne Rollen; beim Speichern ging die Besetzung aus der Datei
  verloren. Prüfer und Rollen aus der Datei werden jetzt wiederhergestellt (auch nach einem
  Fachrichtungswechsel).
- Eine Prüflingsdatei ohne Ausschuss und ohne Prüfer (z. B. erzeugte Testdaten) zeigte den
  Pseudo-Ausschuss „unbekannter Ausschuss (nur in der Datei)“ mit leerer Prüfertabelle; Rollen
  ließen sich nicht vergeben. Jetzt wird wie bei einem neuen Prüfling der Ausschuss aus der
  Prüferliste genommen (der bisherige, wenn er zur Fachrichtung passt, sonst der erste).
- Prüflingsdatei: doppelt eingetragene Prüfer werden zu einer Zeile zusammengefasst (Rollen
  vereinigt), leere Einträge übersprungen.
- Prüferliste: doppelte Ausschuss-IDs werden beim Laden gemeldet statt still überdeckt.

## [1.4.1] – 2026-12-04

### Behoben
- Absturz (macOS: `EXC_BAD_ACCESS`) beim Klick in die MEP-Simulationstabelle, wenn der Klick
  den MEP-Bereich wechselte (z. B. erste Auswahl aus der Vorschau). Die Tabelle wurde dabei neu
  aufgebaut und der Klick-Handler las anschließend noch aus der bereits gelöschten Zeile.

## [1.4.0] – 2026-12-03

### Neu
- Linux als dritte Plattform: Release enthält `PIHKX-x.y.z-linux-x86_64.AppImage` (Qt 6.8.3
  eingebaut, keine Installation nötig; gebaut auf Ubuntu 24.04, läuft auf Distributionen mit
  glibc ab 2.39). Gebaut und getestet wird in GitHub Actions wie Windows und macOS;
  `tools/linux-appimage.sh` packt einen fertigen Build mit linuxdeploy, Startmenü-Eintrag in
  `resources/linux/pihkx.desktop`.

## [1.3.0] – 2026-12-03

### Neu
- Simulationsfenster (Menü „Ansicht“, Strg+Alt+S; auf dem Mac Cmd+Alt+S): eigenes Fenster, das
  sich beliebig aufziehen und auf einen zweiten Bildschirm legen lässt; es folgt dem Prüfling in
  jeder Ansicht. Offen/geschlossen, Größe, Lage und Darstellung werden gemerkt.
  - Ergebnisfläche P+F × MEP: für einen MEP-Bereich zeigt eine Fläche über T21b (0–100) und die
    MEP-Punkte (0–100), wo die Prüfung ohne MEP, mit MEP oder auch mit MEP 100 nicht bestanden
    ist; dicke Linien markieren die Bestehensgrenzen. Fadenkreuz per Klick/Ziehen oder mit zwei
    Reglern, wahlweise magnetisch an den Grenzen einrastend; Färbung nach Bestehen oder
    Gesamtnote. Eine Legende im Bild nennt alle Stufen exakt und gerundet mit Note.
  - Stufendiagramm P+F: Treppenkurven Teil 2.1, Teil 2 und Gesamt über T21b mit Farbverlauf nach
    Noten, Cursor mit Ablese-Linien und Legende; ein zweiter Regler (oder Ziehen links neben der
    y-Achse) sucht umgekehrt das kleinste P+F für einen Zielwert der gewählten Kurve.
  - „Werte übernehmen“ oder Doppelklick trägt P+F und ggf. die MEP in den Prüfling ein.
  - Ist in keinem schriftlichen Bereich eine MEP möglich, zeigt das Fenster das Stufendiagramm.
- Rechenkern: `Rechner::flaeche`, `stufenPraesentation` und `exakt`; Tests gleichen sie mit
  `bewerte()` und den Simulationstabellen ab.

## [1.2.0] – 2026-12-01

### Neu
- Menü „Ansicht“ mit wählbaren Ansichten (Strg+Alt+1 bis 6; auf dem Mac Cmd+Alt); die
  Wahl wird gespeichert und lässt sich auch in den Einstellungen festlegen. Alle Ansichten
  rechnen mit demselben Kern und zeigen denselben Prüfling – Umschalten verliert nichts, auch
  die laufende Zeitmessung nicht.
- Ansicht „Tabellenblatt“ (Entwurf 3): alle Bereiche in einer Tabelle mit Gewichtung, Punkten,
  MEP-Spalte, gewerteten Punkten und farbiger Note; Teil 2 und Gesamtergebnis als Summenzeilen;
  MEP direkt in der Zeile eintragen („offen“ = geplant), „MEP zurücknehmen“ als Link;
  Zeitmessung und Simulationen (T21b, MEP mit Markierung der aktuellen Zeile) rechts daneben.
- Ansicht „Notenskala“ (Entwurf 4, Strg+Alt+3): je Bereich ein Notenband 0–100 in den Farben des
  Notenschlüssels mit Marke beim Wert (bei MEP: grauer Wert ohne, lila Wert mit MEP); Teil 1,
  Teil 2 und Gesamt als Kacheln; MEP-Bereich als Knopfleiste; Prüfer als Schaltflächen mit
  Menü K1/K2/anwesend. Rechts „Was wäre, wenn …“ für T21b und die MEP: ein Schieber zeigt Noten
  und Bestehen für einen anderen Wert, ohne etwas zu ändern; Doppelklick oder Eingabetaste
  übernimmt den Wert. Darunter die Schwellen als Text („0–3 T21 ungenügend … ab 46 bestanden“).
- Ansicht „Karten“ (Entwurf 1, Strg+Alt+4): Karten „Teil 1“, „Teil 2“ (MEP per Kreis in der
  Zeile des Bereichs, erneuter Klick nimmt sie zurück, „→ 50“ zeigt den Wert mit MEP) und
  „Ergebnis“ mit drei großen Kacheln; rechts die Simulationen als Tabellen (Zeile anklicken
  übernimmt den Wert) und der Prüfungsausschuss.
- Ansicht „Dashboard“ (Entwurf 2, Strg+Alt+5): drei Spalten – Prüfling, Zeitmessung, Prüfer und
  Datei mit Knöpfen (Arbeitsordner, Speichern, Neuer Prüfling, Ausgabeblatt); Bereiche als
  Kacheln mit MEP-Knopf; Simulationen als farbiger Balken (nicht bestanden / knapp / bestanden)
  mit Schwellen, Marke „aktuell“ und Tooltip, darunter die Tabelle.
- Ansicht „Bewertungsbogen“ (Entwurf 5, Strg+Alt+6): Blatt im Stil des IHK-Bogens mit Tabelle
  (Gewichtung, Punkte, MEP, Ergebnis, Note als Ziffer), Prüfungsergebnis mit nicht erfüllten
  Bestehensregeln und Prüfungsausschuss; rechts Zeitmessung, Simulationen und Datei.
- Alle neuen Ansichten passen ihre Farben an Hell/Dunkel an (auch beim Umschalten).
- Datei → „Neuer Prüfling, auch Anwesenheit zurücksetzen“ (Strg+Umschalt+N), wie „Prüfling
  Reset“ mit „Incl. anwesende Prüfer“ in PIHK.
- Arbeitsordner: Datei → „Arbeitsordner wählen …“ und in den Einstellungen; Öffnen, Speichern,
  Ausgabeblatt und Bericht beginnen dort. Abschaltbar, dass der Ordner einer anderswo
  geöffneten oder gespeicherten Datei übernommen wird. Der bisher gemerkte Ordner wird
  übernommen.

### Geändert
- Intern: Prüflingsdaten, Ausschussbesetzung und Zeitmessung liegen in einem gemeinsamen Modell
  (`Sitzung`), die Oberfläche ist davon getrennt. Die bisherige Oberfläche heißt jetzt Ansicht
  „Standard“ und verhält sich wie in 1.1.

## [1.1.0] – 2026-12-01

### Neu
- Dialog „Einstellungen“ (Bearbeiten → Einstellungen …, auf dem Mac im Programm-Menü):
  Fachrichtung beim Start (zuletzt verwendete oder eine feste) und Muster für Dateinamen wie in
  PIHK – bis zu drei Bestandteile (Name, Datum, Prüflingsnummer) in beliebiger Reihenfolge,
  Trennzeichen, Ersatz für Leerzeichen im Namen, Datumsformat, mit Vorschau. Das Muster gilt
  für neue Prüflingsdateien und die Ausgabeblätter. Außerdem die Sollzeit der Zeitmessung.
- Zeitmessung für Präsentation und Fachgespräch: Start/Stopp/Weiter/Zurücksetzen, Balken grün →
  orange (ab 80 %) → rot (ab Sollzeit), überzogene Zeit („+2:12 überzogen“) bleibt nach „Stopp“
  ablesbar; wird mit dem Prüfling gespeichert.
- Notenschlüssel am unteren Fensterrand wie auf dem IHK-Bogen, in den Farben der Anzeige.
- Wiederholungsprüfung: Bereiche als „übernommen“ markieren (Spalte B der IHK-Niederschrift).
  Niederschrift-Blatt mit B-Spalte; übernommene Projektarbeit nicht rot, Summen nur rot, wenn
  neu gerechnet werden muss; Übersicht und Bericht kennzeichnen übernommene Bereiche.
  Prüflingsdatei: optionales Feld `wiederholung` (Format bleibt 1).
- MEP geplant: Wird ein MEP-Bereich gewählt, stehen die Punkte zunächst auf „offen“; die MEP wird
  erst eingerechnet, wenn Punkte eingetragen sind (vorher zog die sofortige 0 das Ergebnis
  herunter). Anzeige „(MEP geplant)“, Simulation für den geplanten Bereich; Ausgabeblätter und
  Bericht zeigen „geplant“/„offen“. In der Datei `"mep": {"bereich": …, "punkte": null}`.

### Geändert
- MEP-Simulation ohne zulässigen Bereich: Spaltenkopf „Bereich“ statt leer.
- Handbuch: neue Bildschirmfotos (Prüfansicht mit Zeitmessung und Notenschlüssel, Dialog
  „Prüfer und Ausschüsse“ mit Ankreuzfeldern), Bereiche F und G in der Übersicht.

## [1.0.0] – 2026-12-01

Erste Version des Nachfolgers von PIHK 3.6.0, als eigenständiges Programm neu aufgebaut.

### Neu
- Rechenkern in reinem C++17: Notenschlüssel, Regelwerke aller vier Fachrichtungen
  Fachinformatiker/-in nach FIAusbV 2020, Bewertung, Bestehensregeln, Zulässigkeit der
  mündlichen Ergänzungsprüfung (MEP), Simulation Präsentation + Fachgespräch und MEP.
- Vergleichstest gegen die Rechenlogik von PIHK 3.6.0: keine Abweichung in 116 Mio. Fällen
  (Standardlauf in `ctest`: 2,8 Mio. Fälle).
- Prüferliste als eigene Datei: Prüfer mit fester ID, optional Gruppe (Arbeitgeber,
  Arbeitnehmer, Lehrkraft), Telefon Firma/privat, E-Mail, Bemerkung; Ausschüsse je
  Fachrichtung, ein Prüfer in mehreren Ausschüssen möglich; Dialog „Prüfer und Ausschüsse“.
- Prüflingsdatei (JSON, Formatversion 1) mit Prüfling, Datum, Punkten, MEP, Ausschuss und
  Rollen (Erst-/Zweitkorrektur, anwesend); Ergebnisse werden nicht gespeichert, sondern
  immer neu berechnet.
- Prüfung der Ausschussbesetzung mit Hinweis, wenn ein Korrektor nicht anwesend ist.
- Vorläufige Prüfansicht mit Simulationen; Klick auf eine Simulationszeile übernimmt den Wert;
  MEP-Simulation als Vorschau, bevor ein Bereich gewählt ist.
- Neues Programmsymbol (Tacho mit Notengrenzen), Windows-Installer mit eigener AppId,
  macOS-Installationsskript, Handbuch (LaTeX).
- Voreingestellte Fachrichtung: Systemintegration.
- `tools/mac-test.sh`: auf dem Mac lokal bauen und starten bzw. eine heruntergeladene DMG installieren.
- Build und Tests über GitHub Actions für Windows x64 und macOS (Apple Silicon).
- Ausgabeblatt als PDF in zwei Varianten: im Stil der IHK-Niederschrift (Rechenweg Zeile für
  Zeile, Ankreuzfeld, Unterschriften) und als Übersicht (Bereiche, Bestehensregeln, Rechenweg
  mit ungerundeten Zwischenwerten, MEP-Grenzen, beteiligte Prüfer); immer auf einer A4-Seite, die
  Schrift wird bei Bedarf verkleinert. In der Niederschrift-Variante stehen die Rechenzeichen
  in einem festen Raster; Werte, die in der IHK-Niederschrift von Hand eingetragen werden
  (Projektarbeit, Summe/Ergebnis Teil 2, Gesamtergebnis, ggf. MEP-Zeile), sind hellrot hinterlegt.
- Handbuch: Formeln in der Textschrift (mathastext), Spalte §§ der Bereichstabelle erklärt.
- Bericht über einen Ordner als PDF (A4 quer): je Prüfling Punkte, MEP, Teil 2, Gesamt,
  Ergebnis, Korrektoren und anwesende Prüfer als Kürzel; Legende der Bereiche; Zusammenfassung
  mit Notenspiegel und Prüfertabelle (Kürzel, Einsätze);
  ungültige Dateien werden mit Grund aufgeführt.
- Menü Hilfe: Handbuch (eingebettetes PDF), Regularien (Text der FIAusbV mit
  Inhaltsverzeichnis), Über PIHKX.
- Testfälle aus echten IHK-Niederschriften (anonymisiert, nur Punktwerte): Rundung und
  Rechenweg stimmen mit dem Formular der IHK überein.
- Testbuilds zeigen eine Build-Kennung in Titel und Prüflingsdatei
  (z. B. `1.0.0-dev.17+ab12cd3`); Releases nur die Versionsnummer.

### Geändert gegenüber PIHK 3.6.0
- Simulationen zeigen immer eine Zeile für 0 Punkte.
- Prüferliste wird sofort gespeichert (mit Sicherungskopie) statt beim Beenden nach Rückfrage;
  „Abbrechen“ im Dialog verwirft Änderungen.
- Prüflingsdateien: neues Format (ISO-Datum, Zahlen statt Text); kaputte oder ungültige
  Dateien werden mit Meldung abgelehnt; fehlt der Ausschuss in der Prüferliste, werden Prüfer
  und Rollen aus der Datei angezeigt.
- Prüfertabelle (K1/K2/anwesend) und Mitgliederliste der Ausschüsse mit echten
  Ankreuzfeldern (vorher im macOS-Dunkelmodus nicht sichtbar, Anhaken im Dialog ohne Wirkung).

### Noch nicht übernommen aus PIHK
- Timer für die Präsentation, einstellbares Dateinamensmuster.
