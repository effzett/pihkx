#include "tabellenansicht.h"

#include "pruefungstimer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace pihkx;
using namespace ansicht;

namespace {

const char *const Blau = "#1a6fc9";

// Hintergrund einer Note als „Plakette“ (hell, mit dunkler Schrift: in Hell und Dunkel lesbar)
QString plakette(int punkte)
{
    const char *hg = istUngenuegend(punkte) ? "#f8d3d3" : !istAusreichend(punkte) ? "#fbe3c2" : "#d5f0de";
    const char *vg = istUngenuegend(punkte) ? "#9b1c1c" : !istAusreichend(punkte) ? "#8a4b00" : "#17633a";
    return QStringLiteral("QLabel { background: %1; color: %2; border-radius: 4px; padding: 1px 8px; font-weight: bold; }")
        .arg(QLatin1String(hg), QLatin1String(vg));
}

QSpinBox *zahlFeld(QWidget *parent, int minimum = 0)
{
    auto *s = new QSpinBox(parent);
    s->setRange(minimum, 100);
    s->setAlignment(Qt::AlignRight);
    s->setAccelerated(true);
    s->setButtonSymbols(QAbstractSpinBox::NoButtons);
    s->setMinimumWidth(64);
    return s;
}

QWidget *mittig(QWidget *w)
{
    auto *rahmen = new QWidget;
    auto *l = new QHBoxLayout(rahmen);
    l->setContentsMargins(4, 1, 4, 1);
    l->addWidget(w);
    return rahmen;
}

void setzeWert(QSpinBox *s, int v)
{
    if (s && s->value() != v) {
        const QSignalBlocker sperre(s);
        s->setValue(v);
    }
}

} // namespace

TabellenAnsicht::TabellenAnsicht(Sitzung *sitzung, QWidget *parent) : Ansicht(sitzung, parent)
{
    auto *aussen = new QVBoxLayout(this);
    aussen->setContentsMargins(0, 0, 0, 0);

    // ---------------- Kopfzeile ----------------
    auto *kopf = new QHBoxLayout;
    m_name = new QLineEdit(this);
    m_name->setPlaceholderText(tr("Name"));
    m_nummer = new QLineEdit(this);
    m_nummer->setPlaceholderText(tr("Prüflingsnummer"));
    m_nummer->setMaximumWidth(160);
    m_datum = new QDateEdit(QDate::currentDate(), this);
    m_datum->setCalendarPopup(true);
    m_datum->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    m_regelwerk = new QComboBox(this);
    for (const auto &rw : Regelwerk::alle())
        m_regelwerk->addItem(QString::fromStdString("FI " + rw.fachrichtung), QString::fromStdString(rw.id));
    m_ausschuss = new QComboBox(this);
    m_ausschuss->setMinimumContentsLength(10);
    m_wiederholung = new QCheckBox(tr("Wiederholung"), this);
    m_wiederholung->setToolTip(tr("Wiederholungsprüfung: Bereiche aus früherer Prüfung übernehmen (Spalte B)"));
    kopf->addWidget(new QLabel(tr("Prüfling"), this));
    kopf->addWidget(m_name, 2);
    kopf->addWidget(new QLabel(tr("Nr."), this));
    kopf->addWidget(m_nummer, 1);
    kopf->addWidget(new QLabel(tr("Datum"), this));
    kopf->addWidget(m_datum);
    kopf->addSpacing(12);
    kopf->addWidget(m_regelwerk);
    kopf->addWidget(m_ausschuss);
    kopf->addWidget(m_wiederholung);
    aussen->addLayout(kopf);

    // ---------------- Hauptteil ----------------
    auto *haupt = new QHBoxLayout;
    aussen->addLayout(haupt, 1);
    auto *links = new QVBoxLayout;
    auto *rechts = new QVBoxLayout;
    haupt->addLayout(links, 11);
    haupt->addLayout(rechts, 9);

    auto *boxTabelle = new QGroupBox(tr("Prüfungsergebnisse"), this);
    auto *vt = new QVBoxLayout(boxTabelle);
    m_tabelle = new QTableWidget(ZAnzahl, SAnzahl, boxTabelle);
    vt->addWidget(m_tabelle);
    m_hinweis = new QLabel(boxTabelle);
    m_hinweis->setWordWrap(true);
    m_hinweis->setStyleSheet(QStringLiteral("color: gray;"));
    vt->addWidget(m_hinweis);
    links->addWidget(boxTabelle, 0);
    baueTabelle();

    auto *boxAusschuss = new QGroupBox(this);
    auto *va = new QVBoxLayout(boxAusschuss);
    auto *ha = new QHBoxLayout;
    m_ausschussTitel = new QLabel(boxAusschuss);
    auto *verwalten = new QPushButton(tr("Prüfer verwalten …"), boxAusschuss);
    ha->addWidget(m_ausschussTitel, 1);
    ha->addWidget(verwalten);
    va->addLayout(ha);
    m_prueferTabelle = neuePrueferTabelle(boxAusschuss);
    va->addWidget(m_prueferTabelle);
    m_besetzung = new QLabel(boxAusschuss);
    m_besetzung->setWordWrap(true);
    va->addWidget(m_besetzung);
    links->addWidget(boxAusschuss, 1);

    auto *boxZeit = new QGroupBox(tr("Präsentation und Fachgespräch"), this);
    auto *vz = new QVBoxLayout(boxZeit);
    vz->addWidget(new PruefungsTimer(sitzung->uhr(), boxZeit, true));
    rechts->addWidget(boxZeit);

    m_reiter = new QTabWidget(this);
    auto baueSim = [&](QTableWidget *&tab, QLabel *&info) {
        auto *seite = new QWidget;
        auto *v = new QVBoxLayout(seite);
        tab = neueSimulationstabelle(seite);
        info = new QLabel(seite);
        info->setWordWrap(true);
        v->addWidget(tab, 1);
        v->addWidget(info);
        return seite;
    };
    m_reiter->addTab(baueSim(m_simPraes, m_simPraesInfo), QString());
    m_reiter->addTab(baueSim(m_simMep, m_simMepInfo), QString());
    rechts->addWidget(m_reiter, 1);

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
            [this] { m_sitzung->waehleAusschuss(m_ausschuss->currentData().toString()); });
    connect(m_wiederholung, &QCheckBox::toggled, m_sitzung, &Sitzung::setzeWiederholung);
    connect(verwalten, &QPushButton::clicked, this, &Ansicht::prueferVerwaltenGewuenscht);
    connect(m_hinweis, &QLabel::linkActivated, this, [this] { m_sitzung->setzeMepBereich(Mep::Keine); });
    connect(m_simPraes, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (auto *it = m_simPraes->item(row, 0))
            m_sitzung->setzePunkte(Sitzung::Feld::Praesentation, it->data(Qt::UserRole).toInt());
    });
    connect(m_simMep, &QTableWidget::cellClicked, this, [this](int row, int) {
        auto *it = m_simMep->item(row, 0);
        if (it && m_sitzung->setzeMepBereich(static_cast<Mep>(it->data(Qt::UserRole + 1).toInt())))
            m_sitzung->setzeMepPunkte(it->data(Qt::UserRole).toInt());
    });

    // ---------------- Sitzung → Anzeige ----------------
    connect(m_sitzung, &Sitzung::regelwerkGeaendert, this, &TabellenAnsicht::aktualisiereBeschriftungen);
    connect(m_sitzung, &Sitzung::ausschussGeaendert, this, &TabellenAnsicht::baueAusschuss);
    connect(m_sitzung, &Sitzung::geaendert, this, &TabellenAnsicht::aktualisiere);

    aktualisiereBeschriftungen();
    baueAusschuss();
    aktualisiere();
}

void TabellenAnsicht::fokusAufName()
{
    m_name->setFocus();
}

void TabellenAnsicht::baueTabelle()
{
    QTableWidget *t = m_tabelle;
    t->setHorizontalHeaderLabels({tr("Prüfungsbereich"), tr("Gewicht"), tr("Punkte"), tr("MEP"), tr("gewertet"),
                                  tr("Note"), tr("B")});
    t->horizontalHeaderItem(SB)->setToolTip(tr("aus früherer Prüfung übernommen (Wiederholungsprüfung)"));
    t->verticalHeader()->setVisible(false);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setFocusPolicy(Qt::NoFocus);
    t->setShowGrid(false);
    t->setWordWrap(true);
    QHeaderView *h = t->horizontalHeader();
    h->setSectionResizeMode(QHeaderView::ResizeToContents);
    h->setSectionResizeMode(SBereich, QHeaderView::Stretch);
    for (int c = 1; c < SAnzahl; ++c)
        if (auto *it = t->horizontalHeaderItem(c))
            it->setTextAlignment(c == SNote || c == SB ? Qt::AlignCenter : Qt::AlignRight | Qt::AlignVCenter);
    t->horizontalHeaderItem(SBereich)->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    for (int r = 0; r < ZAnzahl; ++r)
        for (int c = 0; c < SAnzahl; ++c)
            t->setItem(r, c, new QTableWidgetItem);

    // Abschnittszeilen
    for (int r : {int(ZTeil1Kopf), int(ZTeil2Kopf)}) {
        t->setSpan(r, 0, 1, SAnzahl);
        QFont f = t->font();
        f.setBold(true);
        f.setPointSizeF(f.pointSizeF() * 0.9);
        t->item(r, 0)->setFont(f);
        t->item(r, 0)->setForeground(QColor(QLatin1String(Blau)));
        t->item(r, 0)->setText(r == ZTeil1Kopf ? tr("TEIL 1") : tr("TEIL 2"));
    }

    // Eingabefelder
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
    // MEP-Felder in T22–T24: „–“ = keine MEP; im gewählten Bereich „offen“ = geplant
    const struct {
        Zeile z;
        Mep m;
    } meps[] = {{ZT22, Mep::Schrift1}, {ZT23, Mep::Schrift2}, {ZT24, Mep::Wiso}};
    for (const auto &x : meps) {
        auto *s = zahlFeld(t, -1);
        s->setSpecialValueText(QStringLiteral("–"));
        m_mep[x.z] = s;
        t->setCellWidget(x.z, SMep, mittig(s));
        const Mep m = x.m;
        connect(s, &QSpinBox::valueChanged, this, [this, m](int v) {
            if (m_fuelle)
                return;
            if (m_sitzung->mepBereich() != m) {
                if (v < 0)
                    return;
                if (!m_sitzung->setzeMepBereich(m)) {
                    aktualisiere();   // nicht zulässig
                    return;
                }
            }
            m_sitzung->setzeMepPunkte(v);
        });
    }
    // übernommen (Wiederholung)
    const struct {
        Zeile z;
        Bereich b;
    } bs[] = {{ZT1, Bereich::Teil1},   {ZT21, Bereich::Projekt}, {ZT22, Bereich::Schrift1},
              {ZT23, Bereich::Schrift2}, {ZT24, Bereich::Wiso}};
    for (const auto &x : bs) {
        auto *c = new QCheckBox(t);
        m_b[x.z] = c;
        auto *rahmen = new QWidget;
        auto *l = new QHBoxLayout(rahmen);
        l->setContentsMargins(2, 1, 2, 1);
        l->setAlignment(Qt::AlignCenter);
        l->addWidget(c);
        t->setCellWidget(x.z, SB, rahmen);
        const Bereich b = x.b;
        connect(c, &QCheckBox::toggled, this, [this, b](bool an) {
            if (!m_fuelle)
                m_sitzung->setzeUebernommen(b, an);
        });
    }

    // Zeilenhöhen und Hervorhebungen
    const int hoehe = qMax(m_punkte[ZT1]->sizeHint().height() + 6, t->fontMetrics().height() + 12);
    t->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    t->verticalHeader()->setDefaultSectionSize(hoehe);
    t->setRowHeight(ZTeil1Kopf, t->fontMetrics().height() + 8);
    t->setRowHeight(ZTeil2Kopf, t->fontMetrics().height() + 8);
    QColor grau = palette().color(QPalette::Text);
    grau.setAlpha(18);
    for (int r : {int(ZT21), int(ZTeil2)})
        for (int c = 0; c < SAnzahl; ++c)
            t->item(r, c)->setBackground(grau);
    for (int c = 0; c < SAnzahl; ++c)
        for (int r : {int(ZT21a), int(ZT21b)})
            t->item(r, c)->setForeground(palette().color(QPalette::Text));
    // Tabelle genau so hoch wie ihr Inhalt; der Ausschuss darunter bekommt den Rest
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setFixedHeight(hoehe * (ZAnzahl - 2) + 2 * (t->fontMetrics().height() + 8)
                      + t->horizontalHeader()->sizeHint().height() + 2 * t->frameWidth() + 2);
}

void TabellenAnsicht::setzeText(int zeile, int spalte, const QString &text, bool fett, Qt::Alignment ausrichtung)
{
    QTableWidgetItem *it = m_tabelle->item(zeile, spalte);
    it->setText(text);
    QFont f = m_tabelle->font();
    f.setBold(fett);
    it->setFont(f);
    it->setTextAlignment(ausrichtung);
}

void TabellenAnsicht::setzeNote(int zeile, int punkte, bool fett)
{
    QWidget *w = m_tabelle->cellWidget(zeile, SNote);
    QLabel *l = w ? w->findChild<QLabel *>() : nullptr;
    if (!l) {
        l = new QLabel;
        l->setAlignment(Qt::AlignCenter);
        m_tabelle->setCellWidget(zeile, SNote, mittig(l));
    }
    l->setText(notenWort(punkte));
    l->setStyleSheet(plakette(punkte));
    Q_UNUSED(fett);
}

void TabellenAnsicht::aktualisiereBeschriftungen()
{
    const Regelwerk &rw = m_sitzung->regelwerk();
    auto name = [&](Bereich b) {
        const BereichInfo &i = rw.info(b);
        return QStringLiteral("%1  %2").arg(QString::fromStdString(i.kurz), QString::fromStdString(i.name));
    };
    setzeText(ZT1, SBereich, name(Bereich::Teil1), false, Qt::AlignLeft | Qt::AlignVCenter);
    setzeText(ZT21a, SBereich, tr("     T21a  Dokumentation"), false, Qt::AlignLeft | Qt::AlignVCenter);
    setzeText(ZT21b, SBereich, tr("     T21b  Präsentation + Fachgespräch"), false, Qt::AlignLeft | Qt::AlignVCenter);
    setzeText(ZT21, SBereich, name(Bereich::Projekt), true, Qt::AlignLeft | Qt::AlignVCenter);
    setzeText(ZT22, SBereich, name(Bereich::Schrift1), false, Qt::AlignLeft | Qt::AlignVCenter);
    setzeText(ZT23, SBereich, name(Bereich::Schrift2), false, Qt::AlignLeft | Qt::AlignVCenter);
    setzeText(ZT24, SBereich, name(Bereich::Wiso), false, Qt::AlignLeft | Qt::AlignVCenter);
    setzeText(ZTeil2, SBereich, tr("Ergebnis Teil 2"), true, Qt::AlignLeft | Qt::AlignVCenter);
    for (const auto &[z, b] : {std::pair{ZT1, Bereich::Teil1}, std::pair{ZT21, Bereich::Projekt},
                               std::pair{ZT22, Bereich::Schrift1}, std::pair{ZT23, Bereich::Schrift2},
                               std::pair{ZT24, Bereich::Wiso}})
        setzeText(z, SGewicht, QStringLiteral("%1 %").arg(rw.info(b).gewicht), z == ZT21);
    setzeText(ZTeil2, SGewicht, QStringLiteral("80 %"), true);
    setzeText(ZGesamt, SGewicht, QStringLiteral("100 %"), true);
    m_tabelle->resizeColumnsToContents();
    aktualisiere();
}

void TabellenAnsicht::baueAusschuss()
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
    m_ausschussTitel->setText(QStringLiteral("<b>%1 %2</b>")
                                  .arg(tr("Prüfungsausschuss"), m_ausschuss->currentText().toHtmlEscaped()));
    baueRollen(m_prueferTabelle, m_sitzung);
    m_fuelle = false;
    m_besetzung->setText(besetzungsText(m_sitzung->besetzung(), m_sitzung->pruefer().isEmpty()));
}

void TabellenAnsicht::aktualisiere()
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

    // ---- Punkte
    setzeWert(m_punkte[ZT1], p.teil1);
    setzeWert(m_punkte[ZT21a], p.doku);
    setzeWert(m_punkte[ZT21b], p.praesentation);
    setzeWert(m_punkte[ZT22], p.schrift1);
    setzeWert(m_punkte[ZT23], p.schrift2);
    setzeWert(m_punkte[ZT24], p.wiso);

    // ---- MEP-Spalte
    const struct {
        Zeile z;
        Mep m;
        int i;
    } meps[] = {{ZT22, Mep::Schrift1, 0}, {ZT23, Mep::Schrift2, 1}, {ZT24, Mep::Wiso, 2}};
    for (const auto &x : meps) {
        QSpinBox *sp = m_mep[x.z];
        const bool gewaehlt = s.mepBereich() == x.m;
        sp->setSpecialValueText(gewaehlt ? tr("offen") : QStringLiteral("–"));
        setzeWert(sp, gewaehlt && !s.mepOffen() ? p.mepPunkte : -1);
        sp->setEnabled(gewaehlt || erg.mepZulaessig[x.i]);
        sp->setToolTip(gewaehlt || erg.mepZulaessig[x.i]
                           ? tr("Punkte der mündlichen Ergänzungsprüfung; „offen“ = geplant, noch nicht eingerechnet")
                           : tr("Hier ist keine Ergänzungsprüfung zulässig"));
        sp->setStyleSheet(gewaehlt ? QStringLiteral("QSpinBox { border: 2px solid #8a55d6; border-radius: 3px; }")
                                   : QString());
    }

    // ---- übernommen
    m_tabelle->setColumnHidden(SB, !s.wiederholung());
    for (const auto &[z, b] : {std::pair{ZT1, Bereich::Teil1}, std::pair{ZT21, Bereich::Projekt},
                               std::pair{ZT22, Bereich::Schrift1}, std::pair{ZT23, Bereich::Schrift2},
                               std::pair{ZT24, Bereich::Wiso}}) {
        const QSignalBlocker sperre(m_b[z]);
        m_b[z]->setChecked(s.uebernommen(b));
    }

    // ---- gewertet und Noten
    auto gewertet = [&](int z, int wert, bool fett = false) {
        QString t = QString::number(wert);
        setzeText(z, SGewertet, t, fett);
        m_tabelle->item(z, SGewertet)->setForeground(QColor(QLatin1String(farbe(wert))));
        setzeNote(z, wert);
    };
    gewertet(ZT1, w.teil1);
    gewertet(ZT21, w.projekt, true);
    setzeText(ZT21, SPunkte, QString::number(w.projekt), true);
    gewertet(ZT22, w.schrift1);
    gewertet(ZT23, w.schrift2);
    gewertet(ZT24, w.wiso);
    gewertet(ZTeil2, erg.teil2, true);
    gewertet(ZGesamt, erg.gesamt, true);

    const bool ok = erg.bestehen.bestanden();
    setzeText(ZGesamt, SBereich,
              ok ? tr("Gesamtergebnis   ✓ bestanden") : tr("Gesamtergebnis   ✗ nicht bestanden"), true,
              Qt::AlignLeft | Qt::AlignVCenter);
    QFont gross = m_tabelle->font();
    gross.setBold(true);
    gross.setPointSizeF(gross.pointSizeF() * 1.15);
    for (int c : {int(SBereich), int(SGewertet), int(SGewicht)})
        m_tabelle->item(ZGesamt, c)->setFont(gross);
    m_tabelle->item(ZGesamt, SBereich)->setForeground(QColor(QLatin1String(ok ? Gruen : Rot)));
    QColor hg(QLatin1String(ok ? Gruen : Rot));
    hg.setAlpha(35);
    for (int c = 0; c < SAnzahl; ++c)
        m_tabelle->item(ZGesamt, c)->setBackground(hg);

    // nicht bestandene Regeln als Tooltip der Gesamtzeile
    QStringList fehlt;
    if (!erg.bestehen.gesamtAusreichend)
        fehlt << tr("Gesamtergebnis unter 50");
    if (!erg.bestehen.teil2Ausreichend)
        fehlt << tr("Teil 2 unter 50");
    if (!erg.bestehen.dreiBereicheAusreichend)
        fehlt << tr("weniger als drei Bereiche von Teil 2 ausreichend");
    if (!erg.bestehen.keinUngenuegend)
        fehlt << tr("ein Bereich von Teil 2 ungenügend");
    m_tabelle->item(ZGesamt, SBereich)->setToolTip(fehlt.isEmpty() ? tr("alle vier Bestehensregeln erfüllt")
                                                                     : fehlt.join(QLatin1Char('\n')));

    // ---- Hinweiszeile
    QString hinweis;
    if (!ok && !fehlt.isEmpty())
        hinweis = QStringLiteral("<span style='color:%1'>✗ %2</span><br>").arg(QLatin1String(Rot), fehlt.join(QStringLiteral(" · ")));
    if (s.mepBereich() != Mep::Keine) {
        const QString kurz = QString::fromStdString(rw.info(static_cast<Bereich>(static_cast<int>(s.mepBereich()) + 1)).kurz);
        hinweis += s.mepOffen() ? tr("MEP in %1 geplant – Punkte noch offen, nicht eingerechnet.").arg(kurz)
                                : tr("MEP in %1 eingerechnet (2:1).").arg(kurz);
        hinweis += QStringLiteral(" <a href='weg'>%1</a>").arg(tr("MEP zurücknehmen"));
    } else if (erg.mepMoeglich()) {
        hinweis += tr("Ergänzungsprüfung zulässig – Punkte in der MEP-Spalte des Bereichs eintragen.");
    } else {
        hinweis += tr("MEP nur in genau einem schriftlichen Bereich und nur, wenn sie das Bestehen bewirken kann.");
    }
    m_hinweis->setText(hinweis);

    // ---- Simulationen
    const Eingabe e = s.rechenEingabe();
    const auto praes = s.rechner().simulierePraesentation(e);
    fuelleSimulation(m_simPraes, praes, QString::fromStdString(rw.info(Bereich::Projekt).kurz), e.praesentation);
    m_simPraes->horizontalHeaderItem(0)->setText(tr("T21b ab"));
    m_reiter->setTabText(0, tr("Simulation T21b (Präsentation + FG)"));
    const int abP = Rechner::bestandenAb(praes);
    if (abP < 0)
        m_simPraesInfo->setText(tr("Mit den übrigen Punkten ist kein Bestehen möglich."));
    else if (e.praesentation >= abP)
        m_simPraesInfo->setText(tr("Bestehensgrenze: <b>T21b ≥ %1</b> (bei sonst unveränderten Punkten). "
                                   "Aktueller Wert %2 liegt %3 Punkte darüber.")
                                    .arg(abP)
                                    .arg(e.praesentation)
                                    .arg(e.praesentation - abP));
    else
        m_simPraesInfo->setText(tr("Bestehensgrenze: <b>T21b ≥ %1</b> (bei sonst unveränderten Punkten). "
                                   "Es fehlen noch %2 Punkte.")
                                    .arg(abP)
                                    .arg(abP - e.praesentation));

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
        m_reiter->setTabText(1, tr("Simulation MEP"));
        m_simMepInfo->setText(tr("Keine mündliche Ergänzungsprüfung zulässig."));
    } else {
        const QString kurz = QString::fromStdString(rw.info(static_cast<Bereich>(static_cast<int>(simMep) + 1)).kurz);
        const auto mep = s.rechner().simuliereMep(e, simMep);
        const int aktuell = (!vorschau && !s.mepOffen()) ? p.mepPunkte : -1;
        fuelleSimulation(m_simMep, mep, kurz, aktuell);
        m_simMep->horizontalHeaderItem(0)->setText(tr("MEP ab"));
        for (int r = 0; r < m_simMep->rowCount(); ++r)
            m_simMep->item(r, 0)->setData(Qt::UserRole + 1, static_cast<int>(simMep));
        m_reiter->setTabText(1, tr("Simulation MEP (%1)").arg(kurz));
        QString info = tr("MEP in %1: bestanden ab <b>%2</b> Punkten.").arg(kurz).arg(Rechner::bestandenAb(mep));
        if (vorschau)
            info += tr(" (Vorschau – noch kein Bereich gewählt)");
        else if (s.mepOffen())
            info += tr(" (geplant, Punkte offen)");
        m_simMepInfo->setText(info);
    }

    // ---- Ausschuss
    setzeRollen(m_prueferTabelle, s.pruefer());
    m_besetzung->setText(besetzungsText(s.besetzung(), s.pruefer().isEmpty()));
    m_fuelle = false;
}
