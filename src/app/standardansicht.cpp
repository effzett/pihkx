#include "standardansicht.h"

#include "pruefungstimer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFontMetrics>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace pihkx;
using namespace ansicht;

namespace {

QSpinBox *punkteFeld(QWidget *parent)
{
    auto *s = new QSpinBox(parent);
    s->setRange(0, 100);
    s->setAlignment(Qt::AlignRight);
    s->setAccelerated(true);
    s->setMinimumWidth(70);
    return s;
}

void setzeWert(QSpinBox *s, int v)
{
    if (s->value() != v) {
        const QSignalBlocker sperre(s);
        s->setValue(v);
    }
}

} // namespace

StandardAnsicht::StandardAnsicht(Sitzung *sitzung, QWidget *parent) : Ansicht(sitzung, parent)
{
    auto *haupt = new QHBoxLayout(this);
    haupt->setContentsMargins(0, 0, 0, 0);

    // ---------------- links: Prüfling, Eingabe, Ergebnis, Zeit ----------------
    auto *links = new QVBoxLayout;

    m_regelwerk = new QComboBox(this);
    for (const auto &rw : Regelwerk::alle())
        m_regelwerk->addItem(QString::fromUtf8((rw.beruf + " – " + rw.fachrichtung).c_str()),
                             QString::fromStdString(rw.id));
    links->addWidget(m_regelwerk);

    auto *boxPruefling = new QGroupBox(tr("Prüfling"), this);
    auto *formP = new QFormLayout(boxPruefling);
    formP->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_name = new QLineEdit(boxPruefling);
    m_nummer = new QLineEdit(boxPruefling);
    m_datum = new QDateEdit(QDate::currentDate(), boxPruefling);
    m_datum->setCalendarPopup(true);
    m_datum->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    auto *zeileNr = new QHBoxLayout;
    zeileNr->addWidget(m_nummer, 1);
    zeileNr->addWidget(new QLabel(tr("Datum"), boxPruefling));
    zeileNr->addWidget(m_datum);
    formP->addRow(tr("Name"), m_name);
    formP->addRow(tr("Prüflingsnummer"), zeileNr);
    m_wiederholung = new QCheckBox(tr("Wiederholungsprüfung (Bereiche aus früherer Prüfung übernehmen)"),
                                   boxPruefling);
    formP->addRow(QString(), m_wiederholung);
    links->addWidget(boxPruefling);

    auto *boxEingabe = new QGroupBox(tr("Punkte"), this);
    auto *grid = new QGridLayout(boxEingabe);
    grid->setColumnStretch(0, 1);

    m_teil1 = punkteFeld(boxEingabe);
    m_doku = punkteFeld(boxEingabe);
    m_praes = punkteFeld(boxEingabe);
    m_schrift1 = punkteFeld(boxEingabe);
    m_schrift2 = punkteFeld(boxEingabe);
    m_wiso = punkteFeld(boxEingabe);

    m_lblTeil1 = new QLabel(boxEingabe);
    m_lblProjekt = new QLabel(boxEingabe);
    m_lblSchrift1 = new QLabel(boxEingabe);
    m_lblSchrift2 = new QLabel(boxEingabe);
    m_lblWiso = new QLabel(boxEingabe);
    for (QLabel *l : {m_lblTeil1, m_lblProjekt, m_lblSchrift1, m_lblSchrift2, m_lblWiso})
        l->setWordWrap(true);

    m_erTeil1 = new QLabel(boxEingabe);
    m_erProjekt = new QLabel(boxEingabe);
    m_erSchrift1 = new QLabel(boxEingabe);
    m_erSchrift2 = new QLabel(boxEingabe);
    m_erWiso = new QLabel(boxEingabe);
    // Ergebnisspalte fest so breit wie der längste mögliche Text: sonst ändert sich
    // ihre Breite bei jeder Eingabe, und die Spalten daneben rücken.
    {
        QFont fett = m_erWiso->font();
        fett.setBold(true);
        const QFontMetrics fm(fett);
        int breite = 0;
        for (const QString &t : {tr("T21 = 100 befriedigend"), tr("100 befriedigend (mit MEP)"),
                                 tr("100 ungenügend (MEP geplant)")})
            breite = qMax(breite, fm.horizontalAdvance(t));
        grid->setColumnMinimumWidth(2, breite + 12);
    }
    for (QSpinBox *s : {m_teil1, m_doku, m_praes, m_schrift1, m_schrift2, m_wiso})
        s->setFixedWidth(qMax(s->sizeHint().width(), 80));

    for (int i = 0; i < AnzahlBereiche; ++i) {
        m_uebernommen[i] = new QCheckBox(tr("übernommen"), boxEingabe);
        m_uebernommen[i]->setToolTip(tr("Ergebnis aus einer früheren Prüfung übernommen (Spalte B der Niederschrift)"));
        m_uebernommen[i]->setVisible(false);
    }
    int z = 0;
    auto kopf = [&](const QString &t) {
        auto *l = new QLabel(QStringLiteral("<b>%1</b>").arg(t), boxEingabe);
        grid->addWidget(l, z++, 0, 1, 3);
    };
    kopf(tr("Teil 1"));
    grid->addWidget(m_lblTeil1, z, 0);
    grid->addWidget(m_teil1, z, 1);
    grid->addWidget(m_erTeil1, z, 2);
    grid->addWidget(m_uebernommen[static_cast<int>(Bereich::Teil1)], z++, 3);

    kopf(tr("Teil 2"));
    grid->addWidget(m_lblProjekt, z, 0, 1, 3);
    grid->addWidget(m_uebernommen[static_cast<int>(Bereich::Projekt)], z++, 3);
    grid->addWidget(new QLabel(tr("    Dokumentation (T21a)"), boxEingabe), z, 0);
    grid->addWidget(m_doku, z++, 1);
    grid->addWidget(new QLabel(tr("    Präsentation + Fachgespräch (T21b)"), boxEingabe), z, 0);
    grid->addWidget(m_praes, z, 1);
    grid->addWidget(m_erProjekt, z++, 2);
    grid->addWidget(m_lblSchrift1, z, 0);
    grid->addWidget(m_schrift1, z, 1);
    grid->addWidget(m_erSchrift1, z, 2);
    grid->addWidget(m_uebernommen[static_cast<int>(Bereich::Schrift1)], z++, 3);
    grid->addWidget(m_lblSchrift2, z, 0);
    grid->addWidget(m_schrift2, z, 1);
    grid->addWidget(m_erSchrift2, z, 2);
    grid->addWidget(m_uebernommen[static_cast<int>(Bereich::Schrift2)], z++, 3);
    grid->addWidget(m_lblWiso, z, 0);
    grid->addWidget(m_wiso, z, 1);
    grid->addWidget(m_erWiso, z, 2);
    grid->addWidget(m_uebernommen[static_cast<int>(Bereich::Wiso)], z++, 3);

    kopf(tr("Mündliche Ergänzungsprüfung"));
    m_mepBereich = new QComboBox(boxEingabe);
    m_mepPunkte = punkteFeld(boxEingabe);
    m_mepPunkte->setFixedWidth(m_teil1->maximumWidth());
    // -1 = „offen“: MEP geplant, Punkte noch nicht bekannt (wird nicht eingerechnet)
    m_mepPunkte->setMinimum(-1);
    m_mepPunkte->setSpecialValueText(tr("offen"));
    m_mepPunkte->setToolTip(tr("„offen“: Ergänzungsprüfung geplant, Punkte noch nicht bekannt"));
    auto *mepZeile = new QHBoxLayout;
    mepZeile->addWidget(new QLabel(tr("Bereich"), boxEingabe));
    mepZeile->addWidget(m_mepBereich, 1);
    grid->addLayout(mepZeile, z, 0);
    grid->addWidget(m_mepPunkte, z++, 1);
    links->addWidget(boxEingabe);

    auto *boxErgebnis = new QGroupBox(tr("Ergebnis"), this);
    auto *ergGrid = new QGridLayout(boxErgebnis);
    m_erTeil2 = new QLabel(boxErgebnis);
    m_erGesamt = new QLabel(boxErgebnis);
    m_erStatus = new QLabel(boxErgebnis);
    m_erRegeln = new QLabel(boxErgebnis);
    QFont gross = m_erStatus->font();
    gross.setPointSizeF(gross.pointSizeF() * 1.4);
    m_erStatus->setFont(gross);
    m_erGesamt->setFont(gross);
    ergGrid->addWidget(new QLabel(tr("Teil 2"), boxErgebnis), 0, 0);
    ergGrid->addWidget(m_erTeil2, 0, 1);
    ergGrid->addWidget(new QLabel(tr("Gesamt"), boxErgebnis), 1, 0);
    ergGrid->addWidget(m_erGesamt, 1, 1);
    ergGrid->addWidget(m_erStatus, 2, 0, 1, 2);
    ergGrid->addWidget(m_erRegeln, 3, 0, 1, 2);
    ergGrid->setColumnStretch(1, 1);
    links->addWidget(boxErgebnis);

    auto *boxZeit = new QGroupBox(tr("Zeitmessung"), this);
    auto *zeitLay = new QVBoxLayout(boxZeit);
    zeitLay->addWidget(new PruefungsTimer(sitzung->uhr(), boxZeit));
    links->addWidget(boxZeit);
    links->addStretch(1);

    // ---------------- rechts: Simulationen, Ausschuss ----------------
    auto *rechts = new QVBoxLayout;
    auto baueSim = [&](const QString &titel, QLabel *&info, QTableWidget *&tab) {
        auto *box = new QGroupBox(titel, this);
        auto *v = new QVBoxLayout(box);
        info = new QLabel(box);
        info->setWordWrap(true);
        tab = neueSimulationstabelle(box);
        v->addWidget(info);
        v->addWidget(tab);
        rechts->addWidget(box, 1);
    };
    baueSim(tr("Simulation Präsentation + Fachgespräch"), m_simPraesInfo, m_simPraes);
    baueSim(tr("Simulation Mündliche Ergänzungsprüfung"), m_simMepInfo, m_simMep);

    auto *boxAusschuss = new QGroupBox(tr("Prüfungsausschuss"), this);
    auto *va = new QVBoxLayout(boxAusschuss);
    auto *ha = new QHBoxLayout;
    m_ausschuss = new QComboBox(boxAusschuss);
    auto *verwalten = new QPushButton(tr("Prüfer verwalten …"), boxAusschuss);
    ha->addWidget(m_ausschuss, 1);
    ha->addWidget(verwalten);
    va->addLayout(ha);
    m_prueferTabelle = neuePrueferTabelle(boxAusschuss);
    va->addWidget(m_prueferTabelle);
    m_besetzung = new QLabel(boxAusschuss);
    m_besetzung->setWordWrap(true);
    va->addWidget(m_besetzung);
    rechts->addWidget(boxAusschuss, 1);

    haupt->addLayout(links, 5);
    haupt->addLayout(rechts, 4);

    // ---------------- Eingaben → Sitzung ----------------
    const struct {
        QSpinBox *feld;
        Sitzung::Feld f;
    } felder[] = {{m_teil1, Sitzung::Feld::Teil1},       {m_doku, Sitzung::Feld::Doku},
                  {m_praes, Sitzung::Feld::Praesentation}, {m_schrift1, Sitzung::Feld::Schrift1},
                  {m_schrift2, Sitzung::Feld::Schrift2},   {m_wiso, Sitzung::Feld::Wiso}};
    for (const auto &x : felder) {
        const Sitzung::Feld f = x.f;
        connect(x.feld, &QSpinBox::valueChanged, this, [this, f](int v) { m_sitzung->setzePunkte(f, v); });
    }
    connect(m_mepBereich, &QComboBox::currentIndexChanged, this, [this](int i) {
        if (m_fuelle)
            return;
        if (!m_sitzung->setzeMepBereich(static_cast<Mep>(qMax(0, i))))
            aktualisiere();   // unzulässig: Auswahl zurücksetzen
    });
    connect(m_mepPunkte, &QSpinBox::valueChanged, this, [this](int v) { m_sitzung->setzeMepPunkte(v); });
    connect(m_wiederholung, &QCheckBox::toggled, m_sitzung, &Sitzung::setzeWiederholung);
    for (int i = 0; i < AnzahlBereiche; ++i) {
        const Bereich b = static_cast<Bereich>(i);
        connect(m_uebernommen[i], &QCheckBox::toggled, this, [this, b](bool an) { m_sitzung->setzeUebernommen(b, an); });
    }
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
    connect(m_ausschuss, &QComboBox::activated, this,
            [this] {
                if (!ansicht::waehleAusschuss(this, m_sitzung, m_ausschuss->currentData().toString()))
                    baueAusschuss();
            });
    connect(verwalten, &QPushButton::clicked, this, &Ansicht::prueferVerwaltenGewuenscht);

    // ---------------- Sitzung → Anzeige ----------------
    connect(m_sitzung, &Sitzung::regelwerkGeaendert, this, &StandardAnsicht::aktualisiereBeschriftungen);
    connect(m_sitzung, &Sitzung::ausschussGeaendert, this, &StandardAnsicht::baueAusschuss);
    connect(m_sitzung, &Sitzung::geaendert, this, &StandardAnsicht::aktualisiere);

    aktualisiereBeschriftungen();
    baueAusschuss();
    aktualisiere();
}

void StandardAnsicht::fokusAufName()
{
    m_name->setFocus();
}

void StandardAnsicht::aktualisiereBeschriftungen()
{
    const Regelwerk &rw = m_sitzung->regelwerk();
    auto txt = [&](Bereich b) {
        const auto &i = rw.info(b);
        return QStringLiteral("%1 <span style='color:gray'>%2 · %3 %</span>")
            .arg(QString::fromUtf8(i.name.c_str()), QString::fromStdString(i.kurz))
            .arg(i.gewicht);
    };
    m_lblTeil1->setText(txt(Bereich::Teil1));
    m_lblProjekt->setText(txt(Bereich::Projekt));
    m_lblSchrift1->setText(txt(Bereich::Schrift1));
    m_lblSchrift2->setText(txt(Bereich::Schrift2));
    m_lblWiso->setText(txt(Bereich::Wiso));

    m_fuelle = true;
    m_mepBereich->clear();
    m_mepBereich->addItem(tr("keine"));
    m_mepBereich->addItem(QString::fromStdString(rw.info(Bereich::Schrift1).kurz));
    m_mepBereich->addItem(QString::fromStdString(rw.info(Bereich::Schrift2).kurz));
    m_mepBereich->addItem(QString::fromStdString(rw.info(Bereich::Wiso).kurz));
    m_fuelle = false;
    aktualisiere();
}

void StandardAnsicht::baueAusschuss()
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
    m_fuelle = false;
    m_besetzung->setText(besetzungsText(m_sitzung->besetzung(), m_sitzung->pruefer().isEmpty()));
}

void StandardAnsicht::aktualisiere()
{
    m_fuelle = true;
    const Sitzung &s = *m_sitzung;
    const Regelwerk &rw = s.regelwerk();
    const Eingabe &p = s.punkte();
    const Ergebnis erg = s.ergebnis();

    // ---- Eingabefelder (nur ändern, wenn nötig: Cursor und Auswahl bleiben)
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
    setzeWert(m_teil1, p.teil1);
    setzeWert(m_doku, p.doku);
    setzeWert(m_praes, p.praesentation);
    setzeWert(m_schrift1, p.schrift1);
    setzeWert(m_schrift2, p.schrift2);
    setzeWert(m_wiso, p.wiso);
    setzeWert(m_mepPunkte, s.mepOffen() ? -1 : p.mepPunkte);
    {
        const QSignalBlocker sperre(m_wiederholung);
        m_wiederholung->setChecked(s.wiederholung());
    }
    for (int i = 0; i < AnzahlBereiche; ++i) {
        const QSignalBlocker sperre(m_uebernommen[i]);
        m_uebernommen[i]->setChecked(s.uebernommen(static_cast<Bereich>(i)));
        m_uebernommen[i]->setVisible(s.wiederholung());
    }

    // ---- MEP-Auswahl: nur zulässige Bereiche anwählbar
    if (auto *modell = qobject_cast<QStandardItemModel *>(m_mepBereich->model()))
        for (int i = 0; i < 3; ++i)
            if (auto *it = modell->item(i + 1))
                it->setEnabled(erg.mepZulaessig[i] || s.mepBereich() == AlleMep[i]);
    {
        const QSignalBlocker sperre(m_mepBereich);
        m_mepBereich->setCurrentIndex(static_cast<int>(s.mepBereich()));
    }
    m_mepBereich->setEnabled(erg.mepMoeglich() || s.mepBereich() != Mep::Keine);
    m_mepPunkte->setEnabled(s.mepBereich() != Mep::Keine);

    // ---- Ergebnisse
    m_erTeil1->setText(punkteText(erg.werte.teil1));
    m_erProjekt->setText(QStringLiteral("%1 = %2").arg(QString::fromStdString(rw.info(Bereich::Projekt).kurz),
                                                       punkteText(erg.werte.projekt)));
    auto mitMep = [&](Mep m, int wert) {
        QString t = punkteText(wert);
        if (erg.mepAngewendet && s.mepBereich() == m)
            t += tr(" <span style='color:gray'>(mit MEP)</span>");
        else if (s.mepOffen() && s.mepBereich() == m)
            t += tr(" <span style='color:gray'>(MEP geplant)</span>");
        return t;
    };
    m_erSchrift1->setText(mitMep(Mep::Schrift1, erg.werte.schrift1));
    m_erSchrift2->setText(mitMep(Mep::Schrift2, erg.werte.schrift2));
    m_erWiso->setText(mitMep(Mep::Wiso, erg.werte.wiso));
    m_erTeil2->setText(punkteText(erg.teil2));
    m_erGesamt->setText(punkteText(erg.gesamt));

    const bool ok = erg.bestehen.bestanden();
    m_erStatus->setText(QStringLiteral("<span style='color:%1'><b>%2</b></span>")
                            .arg(QLatin1String(ok ? Gruen : Rot), ok ? tr("BESTANDEN") : tr("NICHT BESTANDEN")));
    QStringList regeln;
    regeln << regelText(erg.bestehen.gesamtAusreichend, tr("Gesamtergebnis mindestens ausreichend"))
           << regelText(erg.bestehen.teil2Ausreichend, tr("Ergebnis Teil 2 mindestens ausreichend"))
           << regelText(erg.bestehen.dreiBereicheAusreichend, tr("mindestens drei Bereiche von Teil 2 ausreichend"))
           << regelText(erg.bestehen.keinUngenuegend, tr("kein Bereich von Teil 2 ungenügend"));
    if (erg.mepMoeglich()) {
        QStringList moeglich;
        for (int i = 0; i < 3; ++i)
            if (erg.mepZulaessig[i])
                moeglich << m_mepBereich->itemText(i + 1);
        regeln << tr("MEP zulässig in: <b>%1</b>").arg(moeglich.join(QStringLiteral(", ")));
    }
    if (s.mepOffen())
        regeln << tr("MEP in <b>%1</b> geplant – Punkte noch offen, nicht eingerechnet").arg(m_mepBereich->currentText());
    m_erRegeln->setText(regeln.join(QStringLiteral("<br>")));

    // ---- Simulationen
    const Eingabe e = s.rechenEingabe();
    const auto praes = s.rechner().simulierePraesentation(e);
    fuelleSimulation(m_simPraes, praes, QString::fromStdString(rw.info(Bereich::Projekt).kurz));
    const int abP = Rechner::bestandenAb(praes);
    m_simPraesInfo->setText(abP < 0 ? tr("Mit den übrigen Punkten ist kein Bestehen möglich.")
                                    : tr("Bestanden ab <b>%1</b> Punkten in T21b (aktuell %2).")
                                          .arg(abP)
                                          .arg(e.praesentation));

    Mep simMep = erg.mepAngewendet ? s.mepBereich() : (s.mepOffen() ? s.mepBereich() : Mep::Keine);
    bool vorschau = false;
    if (simMep == Mep::Keine) {
        for (int i = 0; i < 3; ++i)
            if (erg.mepZulaessig[i]) {
                simMep = AlleMep[i];
                vorschau = true;
                break;
            }
    }
    if (simMep == Mep::Keine) {
        fuelleSimulation(m_simMep, {}, QString());
        m_simMepInfo->setText(tr("Keine mündliche Ergänzungsprüfung zulässig."));
    } else {
        const auto mep = s.rechner().simuliereMep(e, simMep);
        const QString kurz = m_mepBereich->itemText(static_cast<int>(simMep));
        fuelleSimulation(m_simMep, mep, kurz);
        for (int r = 0; r < m_simMep->rowCount(); ++r)
            m_simMep->item(r, 0)->setData(Qt::UserRole + 1, static_cast<int>(simMep));
        QString info = tr("MEP in %1: bestanden ab <b>%2</b> Punkten.").arg(kurz).arg(Rechner::bestandenAb(mep));
        if (vorschau)
            info += tr(" (Vorschau – Bereich noch nicht gewählt)");
        else if (s.mepOffen())
            info += tr(" (geplant, Punkte offen)");
        m_simMepInfo->setText(info);
    }

    // ---- Ausschuss: Häkchen und Befund
    setzeRollen(m_prueferTabelle, s.pruefer());
    m_besetzung->setText(besetzungsText(s.besetzung(), s.pruefer().isEmpty()));
    m_fuelle = false;
}
