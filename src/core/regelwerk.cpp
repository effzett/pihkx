#include "regelwerk.h"

namespace pihkx {

namespace {

const char *kTeil1 = "Einrichten eines IT-gest\xC3\xBCtzten Arbeitsplatzes";
const char *kWiso = "Wirtschafts- und Sozialkunde";

Regelwerk fi(const std::string &id, const std::string &fachrichtung, const std::string &quelle,
             const std::string &projekt, const std::string &s1, const std::string &s2)
{
    Regelwerk r;
    r.id = id;
    r.beruf = "Fachinformatiker/-in";
    r.fachrichtung = fachrichtung;
    r.quelle = quelle;
    r.bereiche[0] = {"T1", kTeil1, 20};
    r.bereiche[1] = {"T21", projekt, 50};
    r.bereiche[2] = {"T22", s1, 10};
    r.bereiche[3] = {"T23", s2, 10};
    r.bereiche[4] = {"T24", kWiso, 10};
    return r;
}

} // namespace

const std::vector<Regelwerk> &Regelwerk::alle()
{
    static const std::vector<Regelwerk> liste = {
        fi("FIAE-2020", "Anwendungsentwicklung", "FIAusbV 2020, \xC2\xA7\xC2\xA7 16, 17",
           "Planen und Umsetzen eines Softwareprojektes",
           "Planen eines Softwareproduktes",
           "Entwicklung und Umsetzung von Algorithmen"),
        fi("FISI-2020", "Systemintegration", "FIAusbV 2020, \xC2\xA7\xC2\xA7 24, 25",
           "Planen und Umsetzen eines Projektes der Systemintegration",
           "Konzeption und Administration von IT-Systemen",
           "Analyse und Entwicklung von Netzwerken"),
        fi("FIDP-2020", "Daten- und Prozessanalyse", "FIAusbV 2020, \xC2\xA7\xC2\xA7 32, 33",
           "Planen und Durchf\xC3\xBChren eines Projektes der Datenanalyse",
           "Durchf\xC3\xBChren einer Prozessanalyse",
           "Sicherstellen der Datenqualit\xC3\xA4t"),
        fi("FIDV-2020", "Digitale Vernetzung", "FIAusbV 2020, \xC2\xA7\xC2\xA7 40, 41",
           "Planen und Umsetzen eines Projektes der digitalen Vernetzung",
           "Diagnose und St\xC3\xB6rungsbeseitigung in vernetzten Systemen",
           "Betrieb und Erweiterung von vernetzten Systemen"),
    };
    return liste;
}

const Regelwerk *Regelwerk::finde(const std::string &id)
{
    for (const auto &r : alle())
        if (r.id == id)
            return &r;
    return nullptr;
}

const char *const Regelwerk::StandardId = "FISI-2020";

const Regelwerk &Regelwerk::standard()
{
    // Voreinstellung: Systemintegration
    const Regelwerk *rw = finde(StandardId);
    return rw ? *rw : alle().front();
}

} // namespace pihkx
