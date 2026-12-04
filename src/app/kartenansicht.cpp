#include "kartenansicht.h"

#include "pruefungstimer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace pihkx;
using namespace ansicht;

namespace {

const char *const Lila = "#7d52d9";

QFrame *karte(QWidget *parent)
{
    auto *f = new QFrame(parent);
    f->setObjectName(QStringLiteral("karte"));
    setzeStil(f, QStringLiteral("QFrame#karte { background: palette(base); border: 1px solid %R%; border-radius: 10px; }"));
    return f;
}

QLabel *kartenTitel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setBold(true);
    f.setPointSizeF(f.pointSizeF() * 0.9);
    f.setLetterSpacing(QFont::PercentageSpacing, 108);
    l->setFont(f);
    setzeStil(l, QStringLiteral("color: %G%;"));
    return l;
}

// Hinweis-Plakette rechts im Kartentitel („variiert T21b“)
QLabel *marke(QWidget *parent, const QString &farbe)
{
    auto *l = new QLabel(parent);
    QFont f = l->font();
    f.setPointSizeF(f.pointSizeF() * 0.85);
    l->setFont(f);
    l->setStyleSheet(QStringLiteral("QLabel { color: %1; border: 1px solid %1; border-radius: 8px; padding: 0px 8px; }")
                         .arg(farbe));
    return l;
}

QSpinBox *zahlFeld(QWidget *parent, int minimum = 0)
{
    auto *s = new QSpinBox(parent);
    s->setRange(minimum, 100);
    s->setAlignment(Qt::AlignRight);
    s->setAccelerated(true);
    s->setMinimumWidth(70);
    return s;
}

void setzeWert(QSpinBox *s, int v)
{
    if (s && s->value() != v) {
        const QSignalBlocker sperre(s);
        s->setValue(v);
    }
}

QString kurzVon(const Regelwerk &rw, Bereich b)
{
    return QString::fromStdString(rw.info(b).kurz);
}

Bereich bereichVon(Mep m)
{
    return static_cast<Bereich>(static_cast<int>(m) + 1);
}

void simTabelleEinrichten(QTableWidget *t)
{
    t->setFrameShape(QFrame::NoFrame);
    t->setShowGrid(false);
    t->setStyleSheet(QStringLiteral("QTableWidget { background: transparent; }"));
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
}

// Tabelle genau so hoch wie ihr Inhalt (keine Bildlaufleiste in den Simulationen)
void anInhaltAnpassen(QTableWidget *t)
{
    int h = t->horizontalHeader()->isHidden() ? 0 : t->horizontalHeader()->sizeHint().height();
    for (int r = 0; r < t->rowCount(); ++r)
        h += t->rowHeight(r);
    t->setFixedHeight(h + 2 * t->frameWidth() + 2);
}

} // namespace

KartenAnsicht::ErgebnisKachel KartenAnsicht::neueKachel(QWidget *parent)
{
    ErgebnisKachel k;
    k.rahmen = new QFrame(parent);
    k.rahmen->setObjectName(QStringLiteral("kachel"));
    auto *v = new QVBoxLayout(k.rahmen);
    v->setContentsMargins(14, 8, 14, 8);
    v->setSpacing(0);
    k.kopf = new QLabel(k.rahmen);
    QFont fk = k.kopf->font();
    fk.setPointSizeF(fk.pointSizeF() * 0.85);
    fk.setLetterSpacing(QFont::PercentageSpacing, 108);
    k.kopf->setFont(fk);
    setzeStil(k.kopf, QStringLiteral("color: %G%;"));
    k.zahl = new QLabel(k.rahmen);
    QFont fz = k.zahl->font();
    fz.setBold(true);
    fz.setPointSizeF(fz.pointSizeF() * 2.4);
    k.zahl->setFont(fz);
    k.note = new QLabel(k.rahmen);
    QFont fn = k.note->font();
    fn.setBold(true);
    fn.setPointSizeF(fn.pointSizeF() * 1.1);
    k.note->setFont(fn);
    v->addWidget(k.kopf);
    v->addWidget(k.zahl);
    v->addWidget(k.note);
    return k;
}

void KartenAnsicht::setzeKachel(ErgebnisKachel &k, const QString &kopf, int punkte, const QString &flaeche)
{
    k.kopf->setText(kopf);
    k.zahl->setText(QString::number(punkte));
    k.note->setText(notenWort(punkte));
    k.note->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(farbe(punkte))));
    setzeStil(k.rahmen, QStringLiteral("QFrame#kachel { background: %1; border-radius: 10px; }").arg(flaeche));
}

KartenAnsicht::KartenAnsicht(Sitzung *sitzung, QWidget *parent) : Ansicht(sitzung, parent)
{
    auto *aussen = new QVBoxLayout(this);
    aussen->setContentsMargins(0, 0, 0, 0);

    // ---------------- Kopf: Name und Zeitmessung, darunter die Angaben ----------------
    auto *kopf1 = new QHBoxLayout;
    m_name = new QLineEdit(this);
    m_name->setPlaceholderText(tr("Name des Prüflings"));
    m_name->setFrame(false);
    QFont fn = m_name->font();
    fn.setBold(true);
    fn.setPointSizeF(fn.pointSizeF() * 1.5);
    m_name->setFont(fn);
    m_name->setStyleSheet(QStringLiteral("QLineEdit { background: transparent; }"));
    kopf1->addWidget(m_name, 1);
    kopf1->addWidget(new PruefungsTimer(sitzung->uhr(), this, true));
    aussen->addLayout(kopf1);

    auto *kopf2 = new QHBoxLayout;
    m_nummer = new QLineEdit(this);
    m_nummer->setPlaceholderText(tr("Prüflingsnummer"));
    m_nummer->setMinimumWidth(110);
    m_nummer->setMaximumWidth(150);
    m_datum = new QDateEdit(QDate::currentDate(), this);
    m_datum->setCalendarPopup(true);
    m_datum->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    m_regelwerk = new QComboBox(this);
    for (const auto &rw : Regelwerk::alle())
        m_regelwerk->addItem(QString::fromStdString("FI " + rw.fachrichtung), QString::fromStdString(rw.id));
    m_ausschuss = new QComboBox(this);
    m_ausschuss->setMinimumContentsLength(8);
    m_wiederholung = new QCheckBox(tr("Wiederholung"), this);
    m_wiederholung->setToolTip(tr("Wiederholungsprüfung: Bereiche aus früherer Prüfung übernehmen (B)"));
    kopf2->addWidget(new QLabel(tr("Nr."), this));
    kopf2->addWidget(m_nummer);
    kopf2->addWidget(m_datum);
    kopf2->addWidget(m_regelwerk);
    kopf2->addWidget(m_ausschuss);
    kopf2->addWidget(m_wiederholung);
    kopf2->addStretch(1);
    aussen->addLayout(kopf2);

    // ---------------- Hauptteil ----------------
    auto *haupt = new QHBoxLayout;
    haupt->setSpacing(12);
    aussen->addLayout(haupt, 1);
    auto *links = new QVBoxLayout;
    auto *rechts = new QVBoxLayout;
    links->setSpacing(10);
    rechts->setSpacing(10);
    haupt->addLayout(links, 1);
    haupt->addLayout(rechts, 1);

    auto neueZeile = [&](QGridLayout *g, int zeile, Zeile z, Sitzung::Feld f) {
        m_titel[z] = new QLabel(this);
        m_titel[z]->setTextFormat(Qt::RichText);
        m_titel[z]->setWordWrap(true);
        m_punkte[z] = zahlFeld(this);
        g->addWidget(m_titel[z], zeile, 0);
        g->addWidget(m_punkte[z], zeile, 1);
        connect(m_punkte[z], &QSpinBox::valueChanged, this, [this, f](int v) {
            if (!m_fuelle)
                m_sitzung->setzePunkte(f, v);
        });
    };
    auto neueNote = [&](QGridLayout *g, int zeile, int spalte) {
        auto *l = new QLabel(this);
        l->setAlignment(Qt::AlignCenter);
        l->setMinimumWidth(110);
        l->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        g->addWidget(l, zeile, spalte, Qt::AlignRight | Qt::AlignVCenter);
        return l;
    };
    auto neuesB = [&](QGridLayout *g, int zeile) {
        auto *c = new QCheckBox(this);
        g->addWidget(c, zeile, 2, Qt::AlignCenter);
        return c;
    };

    // Karte Teil 1
    {
        auto *k = karte(this);
        auto *g = new QGridLayout(k);
        g->setContentsMargins(16, 12, 16, 12);
        g->setColumnStretch(0, 1);
        g->addWidget(kartenTitel(tr("TEIL 1"), k), 0, 0);
        m_bKopf1 = new QLabel(tr("B"), k);
        setzeStil(m_bKopf1, QStringLiteral("color: %G%;"));
        g->addWidget(m_bKopf1, 0, 2, Qt::AlignCenter);
        neueZeile(g, 1, ZT1, Sitzung::Feld::Teil1);
        m_b[ZT1] = neuesB(g, 1);
        m_note[ZT1] = neueNote(g, 1, 3);
        links->addWidget(k);
    }

    // Karte Teil 2
    {
        auto *k = karte(this);
        auto *g = new QGridLayout(k);
        g->setContentsMargins(16, 12, 16, 12);
        g->setVerticalSpacing(6);
        g->setColumnStretch(0, 1);
        g->addWidget(kartenTitel(tr("TEIL 2"), k), 0, 0);
        m_bKopf2 = new QLabel(tr("B"), k);
        setzeStil(m_bKopf2, QStringLiteral("color: %G%;"));
        g->addWidget(m_bKopf2, 0, 2, Qt::AlignCenter);
        auto *mepKopf = kartenTitel(tr("MEP"), k);
        g->addWidget(mepKopf, 0, 3, 1, 3, Qt::AlignLeft);
        neueZeile(g, 1, ZT21a, Sitzung::Feld::Doku);
        neueZeile(g, 2, ZT21b, Sitzung::Feld::Praesentation);

        // Zeile Projektarbeit (Summe) auf getönter Fläche
        auto *flaeche = new QFrame(k);
        flaeche->setObjectName(QStringLiteral("flaeche"));
        setzeStil(flaeche, QStringLiteral("QFrame#flaeche { background: %FL%; border-radius: 6px; }"));
        auto *hp = new QHBoxLayout(flaeche);
        hp->setContentsMargins(8, 4, 8, 4);
        m_projektTitel = new QLabel(flaeche);
        m_projektTitel->setTextFormat(Qt::RichText);
        m_projektWert = new QLabel(flaeche);
        QFont fw = m_projektWert->font();
        fw.setBold(true);
        fw.setPointSizeF(fw.pointSizeF() * 1.1);
        m_projektWert->setFont(fw);
        m_bProjekt = new QCheckBox(flaeche);
        m_projektNote = new QLabel(flaeche);
        m_projektNote->setAlignment(Qt::AlignCenter);
        m_projektNote->setMinimumWidth(110);
        hp->addWidget(m_projektTitel, 1);
        hp->addWidget(m_projektWert);
        hp->addSpacing(12);
        hp->addWidget(m_bProjekt);
        hp->addSpacing(12);
        hp->addWidget(m_projektNote);
        g->addWidget(flaeche, 3, 0, 1, 7);

        const struct {
            Zeile z;
            Sitzung::Feld f;
            Mep m;
        } schrift[] = {{ZT22, Sitzung::Feld::Schrift1, Mep::Schrift1},
                       {ZT23, Sitzung::Feld::Schrift2, Mep::Schrift2},
                       {ZT24, Sitzung::Feld::Wiso, Mep::Wiso}};
        int zeile = 4;
        for (const auto &x : schrift) {
            neueZeile(g, zeile, x.z, x.f);
            m_b[x.z] = neuesB(g, zeile);
            m_mepWahl[x.z] = new QRadioButton(k);
            m_mepWahl[x.z]->setAutoExclusive(false);
            m_mep[x.z] = zahlFeld(k, -1);
            m_mep[x.z]->setSpecialValueText(tr("offen"));
            m_mepPfeil[x.z] = new QLabel(k);
            m_mepPfeil[x.z]->setMinimumWidth(fontMetrics().horizontalAdvance(QStringLiteral("→ 100")) + 4);
            g->addWidget(m_mepWahl[x.z], zeile, 3);
            g->addWidget(m_mep[x.z], zeile, 4);
            g->addWidget(m_mepPfeil[x.z], zeile, 5);
            m_note[x.z] = neueNote(g, zeile, 6);
            const Mep m = x.m;
            connect(m_mepWahl[x.z], &QRadioButton::clicked, this, [this, m](bool an) {
                if (!an) {
                    m_sitzung->setzeMepBereich(Mep::Keine);
                } else if (!m_sitzung->setzeMepBereich(m)) {
                    aktualisiere();   // nicht zulässig
                }
            });
            connect(m_mep[x.z], &QSpinBox::valueChanged, this, [this](int v) {
                if (!m_fuelle)
                    m_sitzung->setzeMepPunkte(v);
            });
            ++zeile;
        }
        m_mepHinweis = new QLabel(k);
        m_mepHinweis->setWordWrap(true);
        setzeStil(m_mepHinweis, QStringLiteral("color: %G%;"));
        g->addWidget(m_mepHinweis, zeile, 0, 1, 7);
        links->addWidget(k);
    }

    // Karte Ergebnis
    {
        auto *k = karte(this);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(16, 12, 16, 12);
        v->addWidget(kartenTitel(tr("ERGEBNIS"), k));
        auto *h = new QHBoxLayout;
        m_kTeil1 = neueKachel(k);
        m_kTeil2 = neueKachel(k);
        m_kGesamt = neueKachel(k);
        h->addWidget(m_kTeil1.rahmen, 1);
        h->addWidget(m_kTeil2.rahmen, 1);
        h->addWidget(m_kGesamt.rahmen, 1);
        v->addLayout(h);
        links->addWidget(k);
    }
    links->addStretch(1);

    // rechts: Simulationen und Ausschuss
    {
        auto *k = karte(this);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(16, 12, 16, 12);
        auto *h = new QHBoxLayout;
        h->addWidget(kartenTitel(tr("SIMULATION PRÄSENTATION + FACHGESPRÄCH"), k), 1);
        m_simPraesMarke = marke(k, QLatin1String(Rot));
        m_simPraesMarke->setText(tr("variiert T21b"));
        h->addWidget(m_simPraesMarke);
        v->addLayout(h);
        m_simPraes = neueSimulationstabelle(k);
        simTabelleEinrichten(m_simPraes);
        v->addWidget(m_simPraes);
        rechts->addWidget(k);
    }
    {
        auto *k = karte(this);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(16, 12, 16, 12);
        auto *h = new QHBoxLayout;
        m_simMepTitel = kartenTitel(tr("SIMULATION MÜNDLICHE ERGÄNZUNGSPRÜFUNG"), k);
        h->addWidget(m_simMepTitel, 1);
        m_simMepMarke = marke(k, QLatin1String(Lila));
        h->addWidget(m_simMepMarke);
        v->addLayout(h);
        m_simMep = neueSimulationstabelle(k);
        simTabelleEinrichten(m_simMep);
        v->addWidget(m_simMep);
        m_simMepInfo = new QLabel(k);
        m_simMepInfo->setWordWrap(true);
        setzeStil(m_simMepInfo, QStringLiteral("color: %G%;"));
        v->addWidget(m_simMepInfo);
        rechts->addWidget(k);
    }
    {
        auto *k = karte(this);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(16, 12, 16, 12);
        auto *h = new QHBoxLayout;
        m_ausschussTitel = kartenTitel(QString(), k);
        auto *verwalten = new QPushButton(tr("Prüfer verwalten …"), k);
        h->addWidget(m_ausschussTitel, 1);
        h->addWidget(verwalten);
        v->addLayout(h);
        m_prueferTabelle = neuePrueferTabelle(k);
        m_prueferTabelle->setFrameShape(QFrame::NoFrame);
        m_prueferTabelle->setMinimumHeight(110);
        v->addWidget(m_prueferTabelle, 1);
        m_besetzung = new QLabel(k);
        m_besetzung->setWordWrap(true);
        v->addWidget(m_besetzung);
        rechts->addWidget(k, 1);
        connect(verwalten, &QPushButton::clicked, this, &Ansicht::prueferVerwaltenGewuenscht);
    }

    // ---------------- Eingaben → Sitzung ----------------
    connect(m_name, &QLineEdit::textEdited, m_sitzung, &Sitzung::setzeName);
    connect(m_nummer, &QLineEdit::textEdited, m_sitzung, &Sitzung::setzeNummer);
    connect(m_datum, &QDateEdit::dateChanged, this, [this](const QDate &d) {
        if (!m_fuelle)
            m_sitzung->setzeDatum(d);
    });
    connect(m_regelwerk, &QComboBox::currentIndexChanged, this, [this] {
        if (!m_fuelle)
            m_sitzung->setzeRegelwerk(m_regelwerk->currentData().toString());
    });
    connect(m_ausschuss, &QComboBox::activated, this,
            [this] {
                if (!ansicht::waehleAusschuss(this, m_sitzung, m_ausschuss->currentData().toString()))
                    baueAusschuss();
            });
    connect(m_wiederholung, &QCheckBox::toggled, m_sitzung, &Sitzung::setzeWiederholung);
    const struct {
        QCheckBox *c;
        Bereich b;
    } bs[] = {{m_b[ZT1], Bereich::Teil1},       {m_bProjekt, Bereich::Projekt}, {m_b[ZT22], Bereich::Schrift1},
              {m_b[ZT23], Bereich::Schrift2}, {m_b[ZT24], Bereich::Wiso}};
    for (const auto &x : bs) {
        const Bereich b = x.b;
        connect(x.c, &QCheckBox::toggled, this, [this, b](bool an) {
            if (!m_fuelle)
                m_sitzung->setzeUebernommen(b, an);
        });
    }
    connect(m_simPraes, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (auto *it = m_simPraes->item(row, 0))
            m_sitzung->setzePunkte(Sitzung::Feld::Praesentation, it->data(Qt::UserRole).toInt());
    });
    connect(m_simMep, &QTableWidget::cellClicked, this, [this](int row, int) {
        const auto *it = m_simMep->item(row, 0);
        if (!it)
            return;
        // Werte vorher lesen: setzeMepBereich() löst über Sitzung::geaendert ein
        // Neuaufbauen von m_simMep aus, danach ist 'it' bereits gelöscht.
        const auto bereich = static_cast<Mep>(it->data(Qt::UserRole + 1).toInt());
        const int punkte = it->data(Qt::UserRole).toInt();
        if (m_sitzung->setzeMepBereich(bereich))
            m_sitzung->setzeMepPunkte(punkte);
    });

    // ---------------- Sitzung → Anzeige ----------------
    connect(m_sitzung, &Sitzung::regelwerkGeaendert, this, &KartenAnsicht::aktualisiereBeschriftungen);
    connect(m_sitzung, &Sitzung::ausschussGeaendert, this, &KartenAnsicht::baueAusschuss);
    connect(m_sitzung, &Sitzung::geaendert, this, &KartenAnsicht::aktualisiere);

    aktualisiereBeschriftungen();
    baueAusschuss();
    aktualisiere();
}

void KartenAnsicht::changeEvent(QEvent *e)
{
    Ansicht::changeEvent(e);
    if (e->type() == QEvent::PaletteChange || e->type() == QEvent::ApplicationPaletteChange
        || e->type() == QEvent::StyleChange) {
        if (m_stilWechsel)
            return;
        m_stilWechsel = true;
        wendeStileAn(this);
        m_stilWechsel = false;
    }
}

void KartenAnsicht::fokusAufName()
{
    m_name->setFocus();
}

void KartenAnsicht::aktualisiereBeschriftungen()
{
    const Regelwerk &rw = m_sitzung->regelwerk();
    auto titel = [](const QString &name, const QString &zusatz) {
        return QStringLiteral("%1&nbsp;&nbsp;<span style='color:gray; font-size:small'>%2</span>")
            .arg(name.toHtmlEscaped(), zusatz.toHtmlEscaped());
    };
    auto zusatz = [&](Bereich b) { return QStringLiteral("%1 · %2 %").arg(kurzVon(rw, b)).arg(rw.info(b).gewicht); };
    m_titel[ZT1]->setText(titel(QString::fromStdString(rw.info(Bereich::Teil1).name), zusatz(Bereich::Teil1)));
    m_titel[ZT21a]->setText(titel(tr("Dokumentation"), QStringLiteral("T21a")));
    m_titel[ZT21b]->setText(titel(tr("Präsentation + Fachgespräch"), QStringLiteral("T21b")));
    m_projektTitel->setText(QStringLiteral("<b>%1</b>&nbsp;&nbsp;<span style='color:gray; font-size:small'>%2</span>")
                                .arg(tr("Betriebliche Projektarbeit"), zusatz(Bereich::Projekt)));
    m_projektTitel->setToolTip(QString::fromStdString(rw.info(Bereich::Projekt).name));
    m_titel[ZT22]->setText(titel(QString::fromStdString(rw.info(Bereich::Schrift1).name), zusatz(Bereich::Schrift1)));
    m_titel[ZT23]->setText(titel(QString::fromStdString(rw.info(Bereich::Schrift2).name), zusatz(Bereich::Schrift2)));
    m_titel[ZT24]->setText(titel(QString::fromStdString(rw.info(Bereich::Wiso).name), zusatz(Bereich::Wiso)));
    aktualisiere();
}

void KartenAnsicht::baueAusschuss()
{
    m_fuelle = true;
    {
        const QSignalBlocker sperre(m_ausschuss);
        m_ausschuss->clear();
        for (const auto &a : m_sitzung->ausschussAuswahl())
            m_ausschuss->addItem(a.second, a.first);
        const int idx = m_ausschuss->findData(m_sitzung->ausschussId());
        m_ausschuss->setCurrentIndex(idx >= 0 ? idx : 0);
    }
    m_ausschussTitel->setText(tr("PRÜFUNGSAUSSCHUSS %1").arg(m_ausschuss->currentText().toUpper()));
    baueRollen(m_prueferTabelle, m_sitzung);
    m_fuelle = false;
    m_besetzung->setText(besetzungsText(m_sitzung->besetzung(), m_sitzung->pruefer().isEmpty()));
}

void KartenAnsicht::aktualisiere()
{
    m_fuelle = true;
    const Sitzung &s = *m_sitzung;
    const Regelwerk &rw = s.regelwerk();
    const Eingabe &p = s.punkte();
    const Ergebnis erg = s.ergebnis();
    const Bereichswerte &w = erg.werte;

    // ---- Kopf
    {
        const QSignalBlocker sperre(m_regelwerk);
        const int i = m_regelwerk->findData(s.regelwerkId());
        if (i >= 0)
            m_regelwerk->setCurrentIndex(i);
    }
    if (m_name->text() != s.name())
        m_name->setText(s.name());
    if (m_nummer->text() != s.nummer())
        m_nummer->setText(s.nummer());
    if (m_datum->date() != s.datum()) {
        const QSignalBlocker sperre(m_datum);
        m_datum->setDate(s.datum().isValid() ? s.datum() : QDate::currentDate());
    }
    {
        const QSignalBlocker sperre(m_wiederholung);
        m_wiederholung->setChecked(s.wiederholung());
    }

    // ---- Punkte, Noten
    setzeWert(m_punkte[ZT1], p.teil1);
    setzeWert(m_punkte[ZT21a], p.doku);
    setzeWert(m_punkte[ZT21b], p.praesentation);
    setzeWert(m_punkte[ZT22], p.schrift1);
    setzeWert(m_punkte[ZT23], p.schrift2);
    setzeWert(m_punkte[ZT24], p.wiso);
    auto note = [](QLabel *l, int punkte) {
        l->setText(notenWort(punkte));
        l->setStyleSheet(plakette(punkte));
    };
    note(m_note[ZT1], w.teil1);
    note(m_projektNote, w.projekt);
    m_projektWert->setText(QString::number(w.projekt));
    note(m_note[ZT22], w.schrift1);
    note(m_note[ZT23], w.schrift2);
    note(m_note[ZT24], w.wiso);

    // ---- MEP-Spalte
    const struct {
        Zeile z;
        Mep m;
        int i;
        int wert;
    } meps[] = {{ZT22, Mep::Schrift1, 0, w.schrift1}, {ZT23, Mep::Schrift2, 1, w.schrift2}, {ZT24, Mep::Wiso, 2, w.wiso}};
    for (const auto &x : meps) {
        const bool gewaehlt = s.mepBereich() == x.m;
        {
            const QSignalBlocker sperre(m_mepWahl[x.z]);
            m_mepWahl[x.z]->setChecked(gewaehlt);
        }
        m_mepWahl[x.z]->setEnabled(gewaehlt || erg.mepZulaessig[x.i]);
        m_mepWahl[x.z]->setToolTip(gewaehlt ? tr("Ergänzungsprüfung hier – erneut klicken nimmt sie zurück")
                                   : erg.mepZulaessig[x.i] ? tr("Ergänzungsprüfung in diesem Bereich")
                                                           : tr("Hier ist keine Ergänzungsprüfung zulässig"));
        m_mep[x.z]->setVisible(gewaehlt);
        setzeWert(m_mep[x.z], gewaehlt && !s.mepOffen() ? p.mepPunkte : -1);
        m_mep[x.z]->setStyleSheet(gewaehlt ? QStringLiteral("QSpinBox { border: 2px solid %1; border-radius: 4px; }")
                                                 .arg(QLatin1String(Lila))
                                           : QString());
        const bool angewendet = gewaehlt && erg.mepAngewendet;
        m_mepPfeil[x.z]->setText(angewendet ? QStringLiteral("→ <b>%1</b>").arg(x.wert) : QString());
    }
    if (s.mepBereich() != Mep::Keine) {
        const QString kurz = kurzVon(rw, bereichVon(s.mepBereich()));
        m_mepHinweis->setText(s.mepOffen() ? tr("MEP in %1 geplant – Punkte noch offen, nicht eingerechnet.").arg(kurz)
                                           : tr("MEP in %1 eingerechnet (2:1). Erneuter Klick auf den Kreis nimmt "
                                                "sie zurück.")
                                                 .arg(kurz));
    } else if (erg.mepMoeglich()) {
        m_mepHinweis->setText(tr("Ergänzungsprüfung zulässig – Kreis im Bereich anklicken."));
    } else {
        m_mepHinweis->setText(tr("Ergänzungsprüfung nur in einem schriftlichen Bereich und nur, wenn sie das "
                                 "Bestehen bewirken kann."));
    }

    // ---- übernommen
    const bool wdh = s.wiederholung();
    m_bKopf1->setVisible(wdh);
    m_bKopf2->setVisible(wdh);
    const struct {
        QCheckBox *c;
        Bereich b;
    } bs[] = {{m_b[ZT1], Bereich::Teil1},       {m_bProjekt, Bereich::Projekt}, {m_b[ZT22], Bereich::Schrift1},
              {m_b[ZT23], Bereich::Schrift2}, {m_b[ZT24], Bereich::Wiso}};
    for (const auto &x : bs) {
        const QSignalBlocker sperre(x.c);
        x.c->setChecked(s.uebernommen(x.b));
        x.c->setVisible(wdh);
        x.c->setToolTip(tr("%1 aus früherer Prüfung übernommen").arg(kurzVon(rw, x.b)));
    }

    // ---- Ergebnis
    const bool ok = erg.bestehen.bestanden();
    setzeKachel(m_kTeil1, tr("TEIL 1"), w.teil1, QStringLiteral("%FL%"));
    setzeKachel(m_kTeil2, tr("TEIL 2"), erg.teil2, QStringLiteral("%FL%"));
    setzeKachel(m_kGesamt, ok ? tr("GESAMT · BESTANDEN") : tr("GESAMT · NICHT BESTANDEN"), erg.gesamt,
                ok ? QStringLiteral("%OK%") : QStringLiteral("%NOK%"));
    m_kGesamt.zahl->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(ok ? Gruen : Rot)));
    QStringList fehlt;
    if (!erg.bestehen.gesamtAusreichend)
        fehlt << tr("Gesamtergebnis unter 50");
    if (!erg.bestehen.teil2Ausreichend)
        fehlt << tr("Teil 2 unter 50");
    if (!erg.bestehen.dreiBereicheAusreichend)
        fehlt << tr("weniger als drei Bereiche von Teil 2 ausreichend");
    if (!erg.bestehen.keinUngenuegend)
        fehlt << tr("ein Bereich von Teil 2 ungenügend");
    m_kGesamt.rahmen->setToolTip(fehlt.isEmpty() ? tr("alle vier Bestehensregeln erfüllt") : fehlt.join(QLatin1Char('\n')));

    // ---- Simulationen
    const Eingabe e = s.rechenEingabe();
    fuelleSimulation(m_simPraes, s.rechner().simulierePraesentation(e), kurzVon(rw, Bereich::Projekt), e.praesentation);

    Mep simMep = s.mepBereich();
    bool vorschau = false;
    if (simMep == Mep::Keine)
        for (int i = 0; i < 3; ++i)
            if (erg.mepZulaessig[i]) {
                simMep = AlleMep[i];
                vorschau = true;
                break;
            }
    if (simMep == Mep::Keine) {
        fuelleSimulation(m_simMep, {}, QString());
        m_simMepMarke->hide();
        m_simMepInfo->setText(tr("Keine mündliche Ergänzungsprüfung zulässig."));
    } else {
        const QString kurz = kurzVon(rw, bereichVon(simMep));
        const auto mep = s.rechner().simuliereMep(e, simMep);
        fuelleSimulation(m_simMep, mep, kurz, (!vorschau && !s.mepOffen()) ? p.mepPunkte : -1);
        for (int r = 0; r < m_simMep->rowCount(); ++r)
            m_simMep->item(r, 0)->setData(Qt::UserRole + 1, static_cast<int>(simMep));
        m_simMepMarke->setText(tr("variiert MEP %1").arg(kurz));
        m_simMepMarke->show();
        m_simMepInfo->setText(vorschau ? tr("Vorschau – noch kein Bereich gewählt. Zeile anklicken übernimmt den Wert.")
                              : s.mepOffen() ? tr("Geplant, Punkte noch offen. Zeile anklicken übernimmt den Wert.")
                                             : QString());
        m_simMepInfo->setVisible(!m_simMepInfo->text().isEmpty());
    }

    anInhaltAnpassen(m_simPraes);
    anInhaltAnpassen(m_simMep);

    // ---- Ausschuss
    setzeRollen(m_prueferTabelle, s.pruefer());
    m_besetzung->setText(besetzungsText(s.besetzung(), s.pruefer().isEmpty()));
    m_fuelle = false;
}
