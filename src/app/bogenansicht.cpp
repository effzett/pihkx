#include "bogenansicht.h"

#include "ankreuzfeld.h"
#include "pruefungstimer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace pihkx;
using namespace ansicht;

namespace {

const char *const Lila = "#7d52d9";
const char *const Kopfblau = "#0b3a7a";

QFrame *karte(QWidget *parent, const QString &name = QStringLiteral("karte"))
{
    auto *f = new QFrame(parent);
    f->setObjectName(name);
    setzeStil(f, QStringLiteral("QFrame#%1 { background: palette(base); border: 1px solid %R%; border-radius: 10px; }")
                     .arg(name));
    return f;
}

QLabel *kartenTitel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setBold(true);
    f.setPointSizeF(f.pointSizeF() * 1.12);
    l->setFont(f);
    setzeStil(l, QStringLiteral("color: %AK%;"));
    return l;
}

QLabel *gedaempft(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    setzeStil(l, QStringLiteral("color: %G%;"));
    return l;
}

QSpinBox *zahlFeld(QWidget *parent, int minimum = 0)
{
    auto *s = new QSpinBox(parent);
    s->setRange(minimum, 100);
    s->setAlignment(Qt::AlignCenter);
    s->setAccelerated(true);
    s->setMinimumWidth(66);
    QFont f = s->font();
    f.setBold(true);
    s->setFont(f);
    return s;
}

QWidget *mittig(QWidget *w, QWidget *zweites = nullptr)
{
    auto *rahmen = new QWidget;
    auto *l = new QHBoxLayout(rahmen);
    l->setContentsMargins(4, 2, 4, 2);
    l->setSpacing(4);
    l->setAlignment(Qt::AlignCenter);
    l->addWidget(w);
    if (zweites)
        l->addWidget(zweites);
    return rahmen;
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

void tabelleEinrichten(QTableWidget *t)
{
    t->setFrameShape(QFrame::NoFrame);
    t->setShowGrid(false);
    t->setStyleSheet(QStringLiteral("QTableWidget { background: transparent; }"));
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    t->verticalHeader()->setDefaultSectionSize(t->fontMetrics().height() + 10);
}

void anInhaltAnpassen(QTableWidget *t)
{
    int h = t->horizontalHeader()->isHidden() ? 0 : t->horizontalHeader()->sizeHint().height();
    for (int r = 0; r < t->rowCount(); ++r)
        if (!t->isRowHidden(r))
            h += t->rowHeight(r);
    t->setFixedHeight(h + 2 * t->frameWidth() + 2);
}

} // namespace

BogenAnsicht::BogenAnsicht(Sitzung *sitzung, QWidget *parent) : Ansicht(sitzung, parent)
{
    auto *aussen = new QHBoxLayout(this);
    aussen->setContentsMargins(0, 0, 0, 0);
    aussen->setSpacing(12);

    // ================= Blatt =================
    auto *blatt = new QFrame(this);
    blatt->setObjectName(QStringLiteral("blatt"));
    setzeStil(blatt, QStringLiteral("QFrame#blatt { background: palette(base); border: 1px solid %R%; }"));
    auto *b = new QVBoxLayout(blatt);
    b->setContentsMargins(22, 16, 22, 16);
    b->setSpacing(8);
    aussen->addWidget(blatt, 1);

    // Titel
    {
        auto *h = new QHBoxLayout;
        auto *v = new QVBoxLayout;
        v->setSpacing(0);
        auto *titel = new QLabel(tr("Ergebnisübersicht Abschlussprüfung"), blatt);
        QFont ft = titel->font();
        ft.setBold(true);
        ft.setPointSizeF(ft.pointSizeF() * 1.55);
        titel->setFont(ft);
        setzeStil(titel, QStringLiteral("color: %AK%;"));
        m_untertitel = new QLabel(blatt);
        v->addWidget(titel);
        v->addWidget(m_untertitel);
        h->addLayout(v, 1);
        auto *logo = new QLabel(QStringLiteral("PIHKX"), blatt);
        QFont fl = logo->font();
        fl.setBold(true);
        fl.setPointSizeF(fl.pointSizeF() * 1.2);
        logo->setFont(fl);
        setzeStil(logo, QStringLiteral("QLabel { color: %AK%; border: 2px solid %AK%; padding: 4px 10px; }"));
        h->addWidget(logo, 0, Qt::AlignTop);
        b->addLayout(h);
        auto *linie = new QFrame(blatt);
        linie->setFixedHeight(3);
        linie->setObjectName(QStringLiteral("linie"));
        setzeStil(linie, QStringLiteral("QFrame#linie { background: %AK%; border: none; }"));
        b->addWidget(linie);
    }

    // Kopfangaben als Raster mit Linien
    {
        auto *kopf = new QFrame(blatt);
        kopf->setObjectName(QStringLiteral("kopf"));
        setzeStil(kopf, QStringLiteral("QFrame#kopf { border: 1px solid %G%; }"));
        auto *g = new QGridLayout(kopf);
        g->setContentsMargins(8, 4, 8, 4);
        g->setHorizontalSpacing(10);
        g->setVerticalSpacing(4);
        auto fett = [&](const QString &t) {
            auto *l = new QLabel(t, kopf);
            QFont f = l->font();
            f.setBold(true);
            l->setFont(f);
            return l;
        };
        m_name = new QLineEdit(kopf);
        m_name->setPlaceholderText(tr("Name des Prüflings"));
        m_nummer = new QLineEdit(kopf);
        m_datum = new QDateEdit(QDate::currentDate(), kopf);
        m_datum->setCalendarPopup(true);
        m_datum->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
        m_regelwerk = new QComboBox(kopf);
        for (const auto &rw : Regelwerk::alle())
            m_regelwerk->addItem(QString::fromStdString("FI " + rw.fachrichtung), QString::fromStdString(rw.id));
        m_regelwerk->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        m_regelwerk->setMinimumContentsLength(12);
        m_ausschuss = new QComboBox(kopf);
        m_ausschuss->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        m_ausschuss->setMinimumContentsLength(8);
        m_wiederholung = new QCheckBox(tr("Wiederholungsprüfung"), kopf);
        m_wiederholung->setToolTip(tr("Bereiche aus früherer Prüfung übernehmen (Spalte B)"));
        for (QWidget *w : {static_cast<QWidget *>(m_name), static_cast<QWidget *>(m_nummer)})
            setzeStil(w, QStringLiteral("QLineEdit { color: %AK%; font-family: monospace; font-weight: bold; }"));
        g->addWidget(fett(tr("Prüfling")), 0, 0);
        g->addWidget(m_name, 0, 1);
        g->addWidget(fett(tr("Prüfl.-Nr.")), 0, 2);
        g->addWidget(m_nummer, 0, 3);
        g->addWidget(fett(tr("Ausschuss")), 1, 0);
        g->addWidget(m_ausschuss, 1, 1);
        g->addWidget(fett(tr("Datum")), 1, 2);
        g->addWidget(m_datum, 1, 3);
        g->addWidget(fett(tr("Fachrichtung")), 2, 0);
        g->addWidget(m_regelwerk, 2, 1);
        g->addWidget(m_wiederholung, 2, 2, 1, 2);
        g->setColumnStretch(1, 3);
        g->setColumnStretch(3, 2);
        b->addWidget(kopf);
    }

    // Bewertungstabelle
    m_tabelle = new QTableWidget(ZAnzahl, SAnzahl, blatt);
    baueTabelle();
    b->addWidget(m_tabelle);

    // Ergebnis und Ausschuss
    {
        auto *h = new QHBoxLayout;
        h->setSpacing(12);
        m_ergebnisRahmen = new QFrame(blatt);
        m_ergebnisRahmen->setObjectName(QStringLiteral("ergebnis"));
        auto *v = new QVBoxLayout(m_ergebnisRahmen);
        v->setContentsMargins(14, 8, 14, 8);
        v->setSpacing(0);
        m_ergebnisKopf = new QLabel(tr("Prüfung"), m_ergebnisRahmen);
        m_ergebnisWort = new QLabel(m_ergebnisRahmen);
        QFont fw = m_ergebnisWort->font();
        fw.setBold(true);
        fw.setPointSizeF(fw.pointSizeF() * 2.0);
        fw.setLetterSpacing(QFont::PercentageSpacing, 104);
        m_ergebnisWort->setFont(fw);
        m_ergebnisText = new QLabel(m_ergebnisRahmen);
        m_ergebnisText->setWordWrap(true);
        v->addWidget(m_ergebnisKopf);
        v->addWidget(m_ergebnisWort);
        v->addWidget(m_ergebnisText);
        v->addStretch(1);
        h->addWidget(m_ergebnisRahmen, 1);

        auto *a = new QFrame(blatt);
        a->setObjectName(QStringLiteral("ausschuss"));
        setzeStil(a, QStringLiteral("QFrame#ausschuss { border: 1px solid %G%; }"));
        auto *va = new QVBoxLayout(a);
        va->setContentsMargins(10, 6, 10, 6);
        auto *ka = new QHBoxLayout;
        auto *ta = new QLabel(tr("Prüfungsausschuss"), a);
        QFont fa = ta->font();
        fa.setBold(true);
        ta->setFont(fa);
        auto *verwalten = new QPushButton(tr("Verwalten …"), a);
        ka->addWidget(ta, 1);
        ka->addWidget(verwalten);
        va->addLayout(ka);
        m_prueferTabelle = neuePrueferTabelle(a);
        tabelleEinrichten(m_prueferTabelle);
        va->addWidget(m_prueferTabelle);
        m_besetzung = new QLabel(a);
        m_besetzung->setWordWrap(true);
        va->addWidget(m_besetzung);
        va->addStretch(1);
        h->addWidget(a, 1);
        b->addLayout(h);
        connect(verwalten, &QPushButton::clicked, this, &Ansicht::prueferVerwaltenGewuenscht);
    }
    b->addStretch(1);

    // ================= rechte Spalte =================
    auto *rechts = new QVBoxLayout;
    rechts->setSpacing(10);
    auto *rechtsFlaeche = new QWidget(this);
    rechtsFlaeche->setLayout(rechts);
    rechtsFlaeche->setMinimumWidth(420);
    rechtsFlaeche->setMaximumWidth(460);
    rechts->setContentsMargins(0, 0, 0, 0);
    aussen->addWidget(rechtsFlaeche);
    {
        auto *k = karte(rechtsFlaeche);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(14, 8, 14, 8);
        v->addWidget(kartenTitel(tr("Präsentation und Fachgespräch"), k));
        auto *uhr = new PruefungsTimer(sitzung->uhr(), k, false);
        uhr->stapeln();
        v->addWidget(uhr);
        rechts->addWidget(k);
    }
    auto simKarte = [&](const QString &titel, QLabel *&unter, QTableWidget *&tab) {
        auto *k = karte(rechtsFlaeche);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(14, 8, 14, 8);
        auto *h = new QHBoxLayout;
        h->addWidget(kartenTitel(titel, k), 1);
        unter = gedaempft(QString(), k);
        h->addWidget(unter);
        v->addLayout(h);
        tab = neueSimulationstabelle(k);
        tabelleEinrichten(tab);
        v->addWidget(tab);
        rechts->addWidget(k);
        return v;
    };
    QLabel *praesUnter = nullptr;
    simKarte(tr("Simulation T21b"), praesUnter, m_simPraes);
    praesUnter->setText(tr("Präs. + Fachgespräch"));
    QVBoxLayout *mepKarte = simKarte(tr("Simulation MEP"), m_simMepUnter, m_simMep);
    m_simMepLeer = gedaempft(QString(), rechtsFlaeche);
    m_simMepLeer->setWordWrap(true);
    mepKarte->addWidget(m_simMepLeer);
    {
        auto *k = karte(rechtsFlaeche);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(14, 8, 14, 8);
        v->addWidget(kartenTitel(tr("Datei"), k));
        m_datei = new QLabel(k);
        m_datei->setWordWrap(true);
        m_datei->setTextInteractionFlags(Qt::TextSelectableByMouse);
        v->addWidget(m_datei);
        auto *g = new QGridLayout;
        g->setSpacing(6);
        const struct {
            QString text;
            Befehl bef;
            QString tipp;
        } kn[] = {{tr("Arbeitsordner …"), Befehl::Arbeitsordner, tr("Ordner für Öffnen und Speichern wählen")},
                  {tr("Speichern"), Befehl::Speichern, tr("Prüfling speichern (Strg+S)")},
                  {tr("Neuer Prüfling"), Befehl::Neu, tr("Punkte, Name und Korrektoren leeren; Anwesenheit bleibt")},
                  {tr("Ausgabeblatt …"), Befehl::Ausgabeblatt, tr("Ausgabeblatt im Stil der Niederschrift als PDF")}};
        for (int i = 0; i < 4; ++i) {
            auto *knopf = new QPushButton(kn[i].text, k);
            knopf->setToolTip(kn[i].tipp);
            if (kn[i].bef == Befehl::Speichern)
                knopf->setDefault(true);
            const Befehl bef = kn[i].bef;
            connect(knopf, &QPushButton::clicked, this, [this, bef] { emit befehlGewuenscht(bef); });
            g->addWidget(knopf, i / 2, i % 2);
        }
        v->addLayout(g);
        rechts->addWidget(k);
    }
    rechts->addStretch(1);

    // ================= Eingaben → Sitzung =================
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

    connect(m_sitzung, &Sitzung::regelwerkGeaendert, this, &BogenAnsicht::aktualisiereBeschriftungen);
    connect(m_sitzung, &Sitzung::ausschussGeaendert, this, &BogenAnsicht::baueAusschuss);
    connect(m_sitzung, &Sitzung::geaendert, this, &BogenAnsicht::aktualisiere);

    zeigeDatei(QString(), QString());
    aktualisiereBeschriftungen();
    baueAusschuss();
    aktualisiere();
}

void BogenAnsicht::baueTabelle()
{
    QTableWidget *t = m_tabelle;
    t->setHorizontalHeaderLabels(
        {tr("Prüfungsbereich"), tr("Gewichtung"), tr("Punkte"), tr("MEP"), tr("Ergebnis"), tr("Note"), tr("B")});
    t->horizontalHeaderItem(SB)->setToolTip(tr("aus früherer Prüfung übernommen (Wiederholungsprüfung)"));
    t->verticalHeader()->setVisible(false);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setFocusPolicy(Qt::NoFocus);
    t->setShowGrid(true);
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // Kopfzeile dunkelblau mit weißer Schrift wie auf dem Bogen (in Hell und Dunkel gleich)
    t->horizontalHeader()->setStyleSheet(
        QStringLiteral("QHeaderView::section { background: %1; color: white; font-weight: bold; padding: 5px;"
                       " border: none; border-right: 1px solid #2a5596; }")
            .arg(QLatin1String(Kopfblau)));
    setzeStil(t, QStringLiteral("QTableWidget { gridline-color: %G%; border: 1px solid %G%; background: palette(base); }"));
    QHeaderView *h = t->horizontalHeader();
    h->setSectionResizeMode(QHeaderView::Fixed);
    h->setSectionResizeMode(SBereich, QHeaderView::Stretch);
    const int breite = t->fontMetrics().horizontalAdvance(tr("Gewichtung")) + 26;
    for (int c : {int(SGewicht), int(SPunkte), int(SErgebnis)})
        h->resizeSection(c, breite);
    h->resizeSection(SNote, t->fontMetrics().horizontalAdvance(tr("Note")) + 30);
    h->resizeSection(SB, 34);

    for (int r = 0; r < ZAnzahl; ++r)
        for (int c = 0; c < SAnzahl; ++c) {
            auto *it = new QTableWidgetItem;
            it->setTextAlignment(c == SBereich ? Qt::AlignLeft | Qt::AlignVCenter : Qt::AlignCenter);
            t->setItem(r, c, it);
        }
    // Projektarbeit: Gewichtung, MEP, Ergebnis und Note über T21a und T21b
    for (int c : {int(SGewicht), int(SMep), int(SErgebnis), int(SNote), int(SB)})
        t->setSpan(ZT21a, c, 2, 1);
    // Summenzeilen fett und hinterlegt
    QFont fett = t->font();
    fett.setBold(true);
    for (int r : {int(ZTeil2), int(ZGesamt)})
        for (int c = 0; c < SAnzahl; ++c)
            t->item(r, c)->setFont(fett);
    for (int r = 0; r < ZAnzahl; ++r)
        for (int c : {int(SErgebnis)})
            t->item(r, c)->setFont(fett);

    const struct {
        Zeile z;
        Sitzung::Feld f;
    } felder[] = {{ZT1, Sitzung::Feld::Teil1},          {ZT21a, Sitzung::Feld::Doku},
                  {ZT21b, Sitzung::Feld::Praesentation}, {ZT22, Sitzung::Feld::Schrift1},
                  {ZT23, Sitzung::Feld::Schrift2},       {ZT24, Sitzung::Feld::Wiso}};
    for (const auto &x : felder) {
        auto *s = zahlFeld(t);
        m_punkte[x.z] = s;
        t->setCellWidget(x.z, SPunkte, mittig(s));
        const Sitzung::Feld f = x.f;
        connect(s, &QSpinBox::valueChanged, this, [this, f](int v) {
            if (!m_fuelle)
                m_sitzung->setzePunkte(f, v);
        });
    }
    const struct {
        Zeile z;
        Mep m;
    } meps[] = {{ZT22, Mep::Schrift1}, {ZT23, Mep::Schrift2}, {ZT24, Mep::Wiso}};
    for (const auto &x : meps) {
        auto *c = ankreuzfeld(t);
        auto *s = zahlFeld(t, -1);
        s->setSpecialValueText(tr("offen"));
        s->setStyleSheet(QStringLiteral("QSpinBox { color: %1; }").arg(QLatin1String(Lila)));
        m_mepWahl[x.z] = c;
        m_mep[x.z] = s;
        t->setCellWidget(x.z, SMep, mittig(c, s));
        const Mep m = x.m;
        connect(c, &QCheckBox::clicked, this, [this, m](bool an) {
            if (!an)
                m_sitzung->setzeMepBereich(Mep::Keine);
            else if (!m_sitzung->setzeMepBereich(m))
                aktualisiere();
        });
        connect(s, &QSpinBox::valueChanged, this, [this](int v) {
            if (!m_fuelle)
                m_sitzung->setzeMepPunkte(v);
        });
    }
    const struct {
        Zeile z;
        Bereich b;
    } bs[] = {{ZT1, Bereich::Teil1},       {ZT21a, Bereich::Projekt}, {ZT22, Bereich::Schrift1},
              {ZT23, Bereich::Schrift2}, {ZT24, Bereich::Wiso}};
    for (const auto &x : bs) {
        auto *c = ankreuzfeld(t);
        m_b[x.z] = c;
        t->setCellWidget(x.z, SB, mittig(c));
        const Bereich b = x.b;
        connect(c, &QCheckBox::toggled, this, [this, b](bool an) {
            if (!m_fuelle)
                m_sitzung->setzeUebernommen(b, an);
        });
    }
    const int hoehe = qMax(m_punkte[ZT1]->sizeHint().height() + 8, t->fontMetrics().height() + 14);
    t->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    t->verticalHeader()->setDefaultSectionSize(hoehe);
    anInhaltAnpassen(t);
}

void BogenAnsicht::changeEvent(QEvent *e)
{
    Ansicht::changeEvent(e);
    if (e->type() == QEvent::PaletteChange || e->type() == QEvent::ApplicationPaletteChange
        || e->type() == QEvent::StyleChange) {
        if (m_stilWechsel)
            return;
        m_stilWechsel = true;
        wendeStileAn(this);
        m_stilWechsel = false;
        aktualisiere();   // Hinterlegungen der Tabelle hängen an der Palette
    }
}

void BogenAnsicht::fokusAufName()
{
    m_name->setFocus();
}

void BogenAnsicht::zeigeDatei(const QString &pfad, const QString &arbeitsordner)
{
    if (pfad.isEmpty())
        m_datei->setText(tr("noch nicht gespeichert") + QStringLiteral("<br><span style='color:gray'>")
                         + tr("Arbeitsordner: %1").arg(QDir::toNativeSeparators(arbeitsordner).toHtmlEscaped())
                         + QStringLiteral("</span>"));
    else
        m_datei->setText(QDir::toNativeSeparators(pfad).toHtmlEscaped());
    m_datei->setToolTip(QDir::toNativeSeparators(pfad));
}

void BogenAnsicht::aktualisiereBeschriftungen()
{
    const Regelwerk &rw = m_sitzung->regelwerk();
    m_untertitel->setText(tr("%1 · Fachrichtung %2")
                              .arg(QString::fromStdString(rw.beruf), QString::fromStdString(rw.fachrichtung)));
    auto name = [&](Bereich b) {
        return QStringLiteral("%1 (%2)").arg(QString::fromStdString(rw.info(b).name), kurzVon(rw, b));
    };
    QTableWidget *t = m_tabelle;
    t->item(ZT1, SBereich)->setText(name(Bereich::Teil1));
    t->item(ZT21a, SBereich)->setText(tr("   a) Dokumentation (T21a)"));
    t->item(ZT21b, SBereich)->setText(tr("   b) Präsentation + Fachgespräch (T21b)"));
    t->item(ZT21a, SBereich)->setToolTip(QString::fromStdString(rw.info(Bereich::Projekt).name));
    t->item(ZT22, SBereich)->setText(name(Bereich::Schrift1));
    t->item(ZT23, SBereich)->setText(name(Bereich::Schrift2));
    t->item(ZT24, SBereich)->setText(name(Bereich::Wiso));
    t->item(ZTeil2, SBereich)->setText(tr("Ergebnis Teil 2"));
    t->item(ZGesamt, SBereich)->setText(tr("Gesamtergebnis"));
    for (int r : {int(ZT1), int(ZT22), int(ZT23), int(ZT24)})
        t->item(r, SBereich)->setToolTip(t->item(r, SBereich)->text());
    auto prozent = [](int g) { return QStringLiteral("%1 %").arg(g); };
    t->item(ZT1, SGewicht)->setText(prozent(rw.info(Bereich::Teil1).gewicht));
    t->item(ZT21a, SGewicht)->setText(prozent(rw.info(Bereich::Projekt).gewicht));
    t->item(ZT22, SGewicht)->setText(prozent(rw.info(Bereich::Schrift1).gewicht));
    t->item(ZT23, SGewicht)->setText(prozent(rw.info(Bereich::Schrift2).gewicht));
    t->item(ZT24, SGewicht)->setText(prozent(rw.info(Bereich::Wiso).gewicht));
    t->item(ZTeil2, SGewicht)->setText(prozent(100 - rw.info(Bereich::Teil1).gewicht));
    t->item(ZGesamt, SGewicht)->setText(prozent(100));
    for (int r : {int(ZT1), int(ZT21a)})
        t->item(r, SMep)->setText(QStringLiteral("—"));
    aktualisiere();
}

void BogenAnsicht::baueAusschuss()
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
    baueRollen(m_prueferTabelle, m_sitzung);
    anInhaltAnpassen(m_prueferTabelle);
    m_fuelle = false;
    m_besetzung->setText(besetzungsText(m_sitzung->besetzung(), m_sitzung->pruefer().isEmpty()));
}

void BogenAnsicht::aktualisiere()
{
    m_fuelle = true;
    const Sitzung &s = *m_sitzung;
    const Regelwerk &rw = s.regelwerk();
    const Eingabe &p = s.punkte();
    const Ergebnis erg = s.ergebnis();
    const Bereichswerte &w = erg.werte;
    QTableWidget *t = m_tabelle;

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

    setzeWert(m_punkte[ZT1], p.teil1);
    setzeWert(m_punkte[ZT21a], p.doku);
    setzeWert(m_punkte[ZT21b], p.praesentation);
    setzeWert(m_punkte[ZT22], p.schrift1);
    setzeWert(m_punkte[ZT23], p.schrift2);
    setzeWert(m_punkte[ZT24], p.wiso);

    // Ergebnis und Note (Ziffer wie auf dem Bogen; Wort im Tooltip), unter 50 rot
    auto ergebnis = [&](int zeile, int punkte) {
        const QColor c = istAusreichend(punkte) ? palette().color(QPalette::Text) : QColor(QLatin1String(Rot));
        t->item(zeile, SErgebnis)->setText(QString::number(punkte));
        t->item(zeile, SErgebnis)->setForeground(c);
        t->item(zeile, SNote)->setText(QString::number(notenZiffer(noteAusPunkten(punkte))));
        t->item(zeile, SNote)->setForeground(c);
        t->item(zeile, SNote)->setToolTip(notenWort(punkte));
    };
    ergebnis(ZT1, w.teil1);
    ergebnis(ZT21a, w.projekt);
    ergebnis(ZT22, w.schrift1);
    ergebnis(ZT23, w.schrift2);
    ergebnis(ZT24, w.wiso);
    ergebnis(ZTeil2, erg.teil2);
    ergebnis(ZGesamt, erg.gesamt);
    QColor grau = palette().color(QPalette::Text);
    grau.setAlpha(22);
    for (int r : {int(ZTeil2), int(ZGesamt)})
        for (int c = 0; c < SAnzahl; ++c)
            t->item(r, c)->setBackground(grau);

    // MEP
    const struct {
        Zeile z;
        Mep m;
        int i;
    } meps[] = {{ZT22, Mep::Schrift1, 0}, {ZT23, Mep::Schrift2, 1}, {ZT24, Mep::Wiso, 2}};
    for (const auto &x : meps) {
        const bool gewaehlt = s.mepBereich() == x.m;
        {
            const QSignalBlocker sperre(m_mepWahl[x.z]);
            m_mepWahl[x.z]->setChecked(gewaehlt);
        }
        m_mepWahl[x.z]->setEnabled(gewaehlt || erg.mepZulaessig[x.i]);
        m_mepWahl[x.z]->setToolTip(gewaehlt                  ? tr("Ergänzungsprüfung zurücknehmen")
                                   : erg.mepZulaessig[x.i] ? tr("Mündliche Ergänzungsprüfung in diesem Bereich")
                                                           : tr("Hier ist keine Ergänzungsprüfung zulässig"));
        m_mep[x.z]->setVisible(gewaehlt);
        setzeWert(m_mep[x.z], gewaehlt && !s.mepOffen() ? p.mepPunkte : -1);
    }

    // übernommen (Spalte B nur bei Wiederholung)
    const bool wdh = s.wiederholung();
    t->setColumnHidden(SB, !wdh);
    const struct {
        Zeile z;
        Bereich b;
    } bs[] = {{ZT1, Bereich::Teil1},       {ZT21a, Bereich::Projekt}, {ZT22, Bereich::Schrift1},
              {ZT23, Bereich::Schrift2}, {ZT24, Bereich::Wiso}};
    for (const auto &x : bs) {
        const QSignalBlocker sperre(m_b[x.z]);
        m_b[x.z]->setChecked(s.uebernommen(x.b));
        m_b[x.z]->setToolTip(tr("%1 aus früherer Prüfung übernommen").arg(kurzVon(rw, x.b)));
    }

    // Prüfungsergebnis
    const bool ok = erg.bestehen.bestanden();
    const char *f = ok ? Gruen : Rot;
    m_ergebnisRahmen->setStyleSheet(QStringLiteral("QFrame#ergebnis { border: 2px solid %1; }").arg(QLatin1String(f)));
    for (QLabel *l : {m_ergebnisKopf, m_ergebnisWort, m_ergebnisText})
        l->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(f)));
    m_ergebnisWort->setText(ok ? tr("BESTANDEN") : tr("NICHT BESTANDEN"));
    QStringList zeilen{tr("Gesamt %1 Punkte – %2").arg(erg.gesamt).arg(notenWort(erg.gesamt))};
    if (!erg.bestehen.gesamtAusreichend)
        zeilen << tr("Gesamtergebnis unter 50 Punkten");
    if (!erg.bestehen.teil2Ausreichend)
        zeilen << tr("Teil 2 unter 50 Punkten");
    if (!erg.bestehen.dreiBereicheAusreichend)
        zeilen << tr("weniger als drei Bereiche von Teil 2 ausreichend");
    if (!erg.bestehen.keinUngenuegend)
        zeilen << tr("ein Bereich von Teil 2 ungenügend");
    if (s.mepBereich() != Mep::Keine && s.mepOffen())
        zeilen << tr("MEP in %1 geplant, noch nicht eingerechnet").arg(kurzVon(rw, bereichVon(s.mepBereich())));
    m_ergebnisText->setText(zeilen.join(QLatin1Char('\n')));

    // Simulationen
    const Eingabe e = s.rechenEingabe();
    fuelleSimulation(m_simPraes, s.rechner().simulierePraesentation(e), kurzVon(rw, Bereich::Projekt), e.praesentation);
    anInhaltAnpassen(m_simPraes);
    Mep simMep = s.mepBereich();
    bool vorschau = false;
    if (simMep == Mep::Keine)
        for (int i = 0; i < 3; ++i)
            if (erg.mepZulaessig[i]) {
                simMep = AlleMep[i];
                vorschau = true;
                break;
            }
    m_simMep->setVisible(simMep != Mep::Keine);
    if (simMep == Mep::Keine) {
        m_simMepUnter->setText(QString());
        m_simMepLeer->setText(tr("Keine mündliche Ergänzungsprüfung zulässig."));
    } else {
        const QString kurz = kurzVon(rw, bereichVon(simMep));
        fuelleSimulation(m_simMep, s.rechner().simuliereMep(e, simMep), kurz,
                         (!vorschau && !s.mepOffen()) ? p.mepPunkte : -1);
        for (int r = 0; r < m_simMep->rowCount(); ++r)
            m_simMep->item(r, 0)->setData(Qt::UserRole + 1, static_cast<int>(simMep));
        anInhaltAnpassen(m_simMep);
        m_simMepUnter->setText(vorschau ? tr("%1 (Vorschau)").arg(kurz) : kurz);
        m_simMepLeer->setText(vorschau ? tr("Noch kein Bereich gewählt. Zeile anklicken übernimmt den Wert.")
                                       : QString());
    }
    m_simMepLeer->setVisible(!m_simMepLeer->text().isEmpty());

    setzeRollen(m_prueferTabelle, s.pruefer());
    m_besetzung->setText(besetzungsText(s.besetzung(), s.pruefer().isEmpty()));
    m_fuelle = false;
}
