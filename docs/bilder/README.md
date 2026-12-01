# Bilder für die Dokumentation

Alle Bilder liegen als PNG (Raster, doppelte Auflösung) und – wo sinnvoll – als PDF (Vektor) vor.
Für LaTeX die PDF-Fassung nehmen, sie bleibt in jeder Größe scharf:

```latex
\usepackage{graphicx}
\graphicspath{{bilder/}}
...
\includegraphics[width=3cm]{pihkx-logo}            % Logo
\includegraphics[width=0.8\textwidth]{pihkx-wortmarke}
\begin{figure}[htb]
  \centering
  \includegraphics[width=\textwidth]{entwurf3-tabellenblatt}
  \caption{Ansicht „Tabellenblatt“}
\end{figure}
```

(Ohne Dateiendung wählt pdflatex automatisch die PDF-Datei.)

| Datei | Inhalt |
|---|---|
| `pihkx-logo` | App-Symbol |
| `pihkx-wortmarke` | Symbol mit Schriftzug „PIHKX“ |
| `entwurf1-karten` … `entwurf5-bewertungsbogen` | Design-Entwürfe der Hauptansicht (Beispielprüfling, Werte von PIHKX berechnet) |
| `ansicht-tabellenblatt` | Ansicht „Tabellenblatt“ (1180 × 880), nur PNG |
| `ansicht-notenskala` | Ansicht „Notenskala“ (1180 × 880), nur PNG |
| `ansicht-karten` | Ansicht „Karten“ (1180 × 880), nur PNG |
| `ansicht-dashboard` | Ansicht „Dashboard“ (1180 × 880, hell), nur PNG |
| `ansicht-bewertungsbogen` | Ansicht „Bewertungsbogen“ (1180 × 880), nur PNG |
| `pruefansicht` | aktuelle Prüfansicht (1180 × 880, doppelte Auflösung), nur PNG |
| `prueferdialog-pruefer`, `prueferdialog-ausschuesse` | Dialog „Prüfer und Ausschüsse“, nur PNG |

Beispielwerte in allen Bildern: T1 50, Dokumentation 55, Präsentation 55, T22 45 mit MEP 59,
T23 40, WISO 55 → Teil 2 53, Gesamt 52, bestanden; Bestehensgrenze in T21b ab 46 Punkten.

Logo und Wortmarke erzeugt `tools/erzeuge_icons.py` (siehe dort); die Entwürfe sind
HTML-Mockups, keine Bildschirmfotos des Programms.
