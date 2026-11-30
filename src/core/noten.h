// PIHKX – Notenschlüssel (100-Punkte-Schlüssel der IHK)
#pragma once

#include <string>

namespace pihkx {

enum class Note {
    SehrGut = 1,
    Gut = 2,
    Befriedigend = 3,
    Ausreichend = 4,
    Mangelhaft = 5,
    Ungenuegend = 6
};

// 0-29 ungenügend, 30-49 mangelhaft, 50-66 ausreichend,
// 67-80 befriedigend, 81-91 gut, 92-100 sehr gut
constexpr Note noteAusPunkten(int punkte)
{
    if (punkte >= 92) return Note::SehrGut;
    if (punkte >= 81) return Note::Gut;
    if (punkte >= 67) return Note::Befriedigend;
    if (punkte >= 50) return Note::Ausreichend;
    if (punkte >= 30) return Note::Mangelhaft;
    return Note::Ungenuegend;
}

constexpr int notenZiffer(Note n) { return static_cast<int>(n); }

// mindestens "ausreichend"
constexpr bool istAusreichend(int punkte) { return punkte >= 50; }
// "ungenügend"
constexpr bool istUngenuegend(int punkte) { return punkte < 30; }

// Langform, z. B. "ausreichend" (UTF-8)
const char *notenText(Note n);

// Untergrenze (Punkte) der Note, z. B. Ausreichend -> 50
int notenUntergrenze(Note n);

} // namespace pihkx
