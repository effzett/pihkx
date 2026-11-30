// Referenz: Rechenlogik aus PIHK 3.6.0 (effzett/pihk, mainwindow.cpp)
//
// Die Funktionen sind möglichst wörtlich übernommen. Statt aus den Widgets
// lesen sie aus einem Zustandsobjekt; qRound wird nachgebildet. Dient nur den
// Vergleichstests – nicht im Programm verwenden.
#pragma once

#include <string>
#include <vector>

namespace legacy {

struct Zustand {
    // Spinboxen (decimals = 0)
    int ga0 = 0, doku = 0, prfg = 0, ga1 = 0, ga2 = 0, wiso = 0;
    // gewählter Radiobutton (0 = keiner, 1 = GA1, 2 = GA2, 3 = WISO) und MEP-Punkte
    int radio = 0;
    int mepPunkte = 0;
};

struct SimEintrag {
    int i;
    std::string a, b, g;   // Notentexte
    bool passed;
};

struct Ergebnis {
    int nr = 0;            // wirksame MEP (Radiobutton bleibt nur gesetzt, wenn zulässig)
    int points = 0;
    bool mAllowed = false; // checkMAllowed()
    bool radioEnabled[4] = {false, false, false, false};
    int t21 = 0, t22 = 0, t23 = 0, t24 = 0;  // label_t2x
    int t2 = 0, all = 0;
    int status = 0;        // hasPassedExamination(): 0 = bestanden
    std::vector<SimEintrag> prfg;
    std::vector<SimEintrag> mepr;
};

// Bildet writeResults() + fillPRFG() + fillMEPR() nach
Ergebnis auswerten(const Zustand &z, bool mitSimulation = true);

std::string getGrade(int points);

} // namespace legacy
