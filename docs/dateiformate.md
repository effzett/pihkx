# Dateiformate von PIHKX

Beide Dateien sind JSON (UTF-8), mit `format` und `version` am Anfang. Eine Datei aus einer
neueren PIHKX-Version wird mit Meldung abgelehnt statt falsch gelesen.

## Prüferliste – `pruefer.json`

Liegt nur lokal im Datenordner von PIHKX:

- macOS: `~/Library/Application Support/zenmeister/PIHKX/pruefer.json`
- Windows: `%APPDATA%\zenmeister\PIHKX\pruefer.json`

Vor jedem Speichern wird der vorige Stand als `pruefer.json.bak` gesichert. Ist die Datei beim
Start nicht lesbar, startet PIHKX mit leerer Liste und benennt die alte Datei beim nächsten
Speichern in `pruefer.json.defekt-JJJJMMTT-HHMMSS` um (nichts wird überschrieben).

```json
{
  "format": "pihkx-prueferliste",
  "version": 1,
  "pruefer": [
    { "id": "…uuid…", "name": "Anna Arndt", "gruppe": "arbeitgeber",
      "telefonFirma": "0511 4711", "telefonPrivat": "…", "email": "…", "bemerkung": "…" }
  ],
  "ausschuesse": [
    { "id": "…uuid…", "name": "FIAE 2", "regelwerk": "FIAE-2020", "mitglieder": ["…uuid…"] }
  ]
}
```

- `gruppe`: `arbeitgeber`, `arbeitnehmer`, `lehrkraft` oder fehlt (optional, nur zur Information).
- Leere Felder werden weggelassen.
- Ein Prüfer kann in mehreren Ausschüssen sein; die Reihenfolge von `mitglieder` ist die Anzeigereihenfolge.

## Prüflingsdatei – `<Name>_<JJJJMMTT>_<Nummer>.json`

```json
{
  "format": "pihkx-pruefling",
  "version": 1,
  "programm": "PIHKX 1.0.0",
  "regelwerk": "FIAE-2020",
  "pruefling": { "name": "Max Mustermann", "nummer": "123456789" },
  "datum": "2026-11-24",
  "punkte": { "teil1": 50, "doku": 55, "praesentation": 55,
              "schrift1": 45, "schrift2": 40, "wiso": 55 },
  "mep": { "bereich": "schrift1", "punkte": 59 },
  "ausschuss": { "id": "…uuid…", "name": "FIAE 2" },
  "pruefer": [
    { "id": "…uuid…", "name": "Anna Arndt",
      "erstkorrektur": true, "zweitkorrektur": false, "anwesend": true }
  ],
  "pruefungszeitSekunden": 0
}
```

- Punkte sind ganze Zahlen 0–100; alles andere wird beim Laden mit Meldung abgelehnt.
- `mep` ist `null` oder enthält `bereich` (`schrift1` = T22, `schrift2` = T23, `wiso` = T24).
  Ab PIHKX 1.1 darf `punkte` `null` sein: MEP geplant, Punkte noch offen (nicht eingerechnet).
  PIHKX 1.0 lehnt solche Dateien mit einer Meldung ab.
- Ergebnisse (Teil 2, Gesamt, bestanden) werden **nicht** gespeichert, sondern immer neu berechnet.
- Prüfer: nur beteiligte (Korrektur oder anwesend), mit ID **und** Name, damit die Datei auch
  ohne Prüferliste lesbar ist. Kontaktdaten werden nicht übernommen.
- Ist der Ausschuss beim Laden nicht (mehr) in der Prüferliste, zeigt PIHKX Prüfer und Rollen
  aus der Datei und weist darauf hin, statt still einen anderen Ausschuss zu verwenden.
- Ab PIHKX 1.1 (Format weiterhin 1, optionales Feld): bei einer Wiederholungsprüfung
  `"wiederholung": { "uebernommen": ["teil1", "projekt", "wiso"] }` – die Bereiche, deren
  Ergebnis aus einer früheren Prüfung übernommen wird (`teil1`, `projekt`, `schrift1`,
  `schrift2`, `wiso`). Fehlt das Feld, ist es keine Wiederholungsprüfung. PIHKX 1.0 ignoriert
  das Feld beim Lesen (die Markierung ginge beim Speichern mit 1.0 verloren).
