#include "noten.h"

namespace pihkx {

const char *notenText(Note n)
{
    switch (n) {
    case Note::SehrGut:      return "sehr gut";
    case Note::Gut:          return "gut";
    case Note::Befriedigend: return "befriedigend";
    case Note::Ausreichend:  return "ausreichend";
    case Note::Mangelhaft:   return "mangelhaft";
    case Note::Ungenuegend:  return "ungen\xC3\xBCgend";
    }
    return "?";
}

int notenUntergrenze(Note n)
{
    switch (n) {
    case Note::SehrGut:      return 92;
    case Note::Gut:          return 81;
    case Note::Befriedigend: return 67;
    case Note::Ausreichend:  return 50;
    case Note::Mangelhaft:   return 30;
    case Note::Ungenuegend:  return 0;
    }
    return 0;
}

} // namespace pihkx
