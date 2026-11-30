# Befunde aus PIHK 3.6.0 (Stand 30.11.2026)

Durchsicht von `mainwindow.cpp`, `preferences.cpp`, `treemodel.cpp`, `ihk.cpp` im Repo
effzett/pihk als Grundlage für PIHKX.

## Rechenlogik – korrekt

Gegen die FIAusbV 2020 (§§ 16/17, 24/25, 32/33, 40/41) geprüft:

- Gewichtung 20/50/10/10/10 und Projektarbeit 50:50 – stimmt.
- Bestehensregeln Nr. 1–4 – stimmen (`hasPassedExamination`, `passedSimExamination`).
- MEP: nur schriftliche Bereiche von Teil 2, nur bei < 50 Punkten, nur wenn ohne MEP nicht
  bestanden und mit bestmöglicher MEP (100 Punkte) bestanden werden könnte („Ausschlag geben
  kann“), nur ein Bereich, Gewichtung 2:1 – stimmt (`checkMAllowed`, `couldPass`).
- Teil 2 seit Juni 2022 gewichtet (5/8, 1/8, 1/8, 1/8) – stimmt mit dem Ausgabeblatt überein.
- Rundung auf jeder Stufe (T21, Bereich mit MEP, Teil 2, Gesamt): steht nicht in der
  Verordnung; entspricht dem Ausgabeblatt. **Beim echten IHK-Bogen gegenprüfen.**

PIHKX rechnet nachweislich identisch (Vergleichstest `tests/test_vergleich_pihk3.cpp`).

## Kleinere Mängel (ohne Einfluss auf Ergebnisse)

1. Simulationslisten: Die Zeile für 0 Punkte fehlt, wenn dort alle drei Noten „ungenügend“
   sind. → PIHKX zeigt sie immer.
2. MEP-Simulation erscheint erst, nachdem ein Bereich angewählt wurde. → PIHKX zeigt eine
   Vorschau für den ersten zulässigen Bereich.
3. Wird der MEP-Bereich gewählt, zählt die MEP sofort mit 0 Punkten (Bereich sinkt auf 2/3),
   obwohl die MEP noch gar nicht stattgefunden hat. Rechnerisch konsequent, aber irritierend.
   → Vorschlag: Zustand „MEP geplant“ ohne Einrechnung, erst mit eingetragenem Ergebnis rechnen.
4. `hasPassedExamination` liest Werte aus Label-Texten zurück (funktioniert, aber fragil).
5. `getGrade` doppelt in `ihk.cpp`.

## Speichern / Laden

6. Datum wird als Anzeigetext gespeichert und mit `dd.MM.yyyy` gelesen – bricht bei anderem
   Datumsformat (z. B. Windows-Kurzformat `24.11.26`).
7. Keine Fehlerbehandlung: fehlende oder kaputte Datei → alle Felder still auf 0.
8. Punkte als Strings, abgeleitete Ergebnisse („Ergebnis“, „Prüfungsergebnis“) mitgespeichert.
9. Fachrichtung/Ausschuss werden per Name gesucht; gibt es den Namen nicht, bleibt still der
   aktuelle Ausschuss eingestellt und die Prüfer werden dort eingetragen.

## Prüferverwaltung

10. Speicherung als QSettings-Gruppen/-Schlüssel: Namen mit `/` oder `\` zerstören die
    Struktur; QSettings liefert Gruppen alphabetisch → eigene Reihenfolge geht verloren;
    in der Windows-Registry sind Schlüssel unabhängig von Groß-/Kleinschreibung.
11. Gespeichert wird nur beim Beenden nach Rückfrage; „Nein“ oder Absturz → Änderungen weg.
    `settings.clear()` löscht dabei vorher alles.
12. Einstellungsdialog bearbeitet das Live-Modell: „Abbrechen“ macht nichts rückgängig (TODO
    im Code), Löschen ohne Rückfrage, neue Einträge heißen „[No data]“, Einfügen auf falscher
    Ebene möglich (Prüfer als Fachrichtung).
13. Häkchen K1/K2/Anwesend stehen im globalen Prüferbaum (Stammdaten und Prüflingsdaten
    vermischt); beim Ausschusswechsel bleiben Häkchen im anderen Ausschuss stehen.
14. `on_tableView_clicked` setzt den Zustand auf denselben Wert (wirkungslos).
15. Plausibilitätsprüfung (genau ein K1, ein K2, verschiedene Personen, ≥ 3 anwesend) gut;
    nicht geprüft wird, ob K1/K2 anwesend sind. Gruppenzugehörigkeit (Arbeitgeber,
    Arbeitnehmer, Lehrkraft) ist nicht erfasst – Rechtslage vor einer Umsetzung prüfen.

## Umsetzung in PIHKX

Stand develop nach 0.1.0: Nr. 1, 2 und 6–14 sind umgesetzt (Prüferliste als eigene
JSON-Datei mit IDs, Sofortspeicherung mit Sicherung, Dialog mit echtem Abbrechen,
Rollen beim Prüfling, neues Prüflingsformat mit Fehlermeldungen; siehe
`docs/dateiformate.md`). Nr. 15: zusätzlich Hinweis, wenn ein Korrektor nicht als anwesend
markiert ist; Gruppe ist als optionale Angabe erfasst, wird aber nicht geprüft.
Offen: Nr. 3 (MEP geplant).

## Vorschläge für PIHKX

- Prüferstamm als eigene JSON-Datei (Fachrichtung → Ausschuss → Prüfer mit fester ID,
  optional Gruppe), sofort gespeichert, Reihenfolge frei, Bearbeiten mit Rückgängig.
- Prüflingsdatei: JSON mit Formatversion, Zahlen als Zahlen, Datum ISO (`2026-11-24`),
  Regelwerk-ID, Ausschuss- und Prüfer-IDs plus Namen (lesbar auch ohne Stamm).
  Ergebnisse nicht speichern, sondern immer neu berechnen.
- Fehler beim Laden klar melden.
- Simulation für alle zulässigen MEP-Bereiche gleichzeitig anzeigen.
