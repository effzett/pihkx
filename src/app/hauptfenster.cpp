#include "hauptfenster.h"
#include "version.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QFont>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QSettings>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace pihkx;

namespace {

const char *kGruen = "#1f9d55";
const char *kRot = "#d63b3b";
const char *kOrange = "#d98a00";

QString farbe(int punkte)
{
    if (istUngenuegend(punkte)) return kRot;
    if (!istAusreichend(punkte)) return kOrange;
    return kGruen;
}

QString punkteText(int punkte)
{
    return QStringLiteral("<span style='color:%1'><b>%2</b> %3</span>")
        .arg(farbe(punkte))
        .arg(punkte)
        .arg(QString::fromUtf8(notenText(noteAusPunkten(punkte))));
}

QSpinBox *punkteFeld(QWidget *parent)
{
    auto *s = new QSpinBox(parent);
    s->setRange(0, 100);
    s->setAlignment(Qt::AlignRight);
    s->setAccelerated(true);
    s->setMinimumWidth(70);
    return s;
}

QString regelText(bool ok, const QString &text)
{
    return QStringLiteral("<span style='color:%1'>%2 %3</span>")
        .arg(ok ? kGruen : kRot, ok ? QStringLiteral("✓") : QStringLiteral("✗"), text);
}

} // namespace

Hauptfenster::Hauptfenster(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("%1 %2").arg(PIHKX_APP_NAME, PIHKX_APP_VERSION));

    auto *zentral = new QWidget(this);
    auto *haupt = new QHBoxLayout(zentral);

    // ---------------- links: Eingabe + Ergebnis ----------------
    auto *links = new QVBoxLayout;

    m_regelwerk = new QComboBox(zentral);
    for (const auto &rw : Regelwerk::alle())
        m_regelwerk->addItem(QString::fromUtf8((rw.beruf + " – " + rw.fachrichtung).c_str()),
                             QString::fromStdString(rw.id));
    links->addWidget(m_regelwerk);

    auto *boxEingabe = new QGroupBox(tr("Punkte"), zentral);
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

    int z = 0;
    auto kopf = [&](const QString &t) {
        auto *l = new QLabel(QStringLiteral("<b>%1</b>").arg(t), boxEingabe);
        grid->addWidget(l, z++, 0, 1, 3);
    };
    kopf(tr("Teil 1"));
    grid->addWidget(m_lblTeil1, z, 0);
    grid->addWidget(m_teil1, z, 1);
    grid->addWidget(m_erTeil1, z++, 2);

    kopf(tr("Teil 2"));
    grid->addWidget(m_lblProjekt, z++, 0, 1, 3);
    grid->addWidget(new QLabel(tr("    Dokumentation (T21a)"), boxEingabe), z, 0);
    grid->addWidget(m_doku, z++, 1);
    grid->addWidget(new QLabel(tr("    Präsentation + Fachgespräch (T21b)"), boxEingabe), z, 0);
    grid->addWidget(m_praes, z, 1);
    grid->addWidget(m_erProjekt, z++, 2);
    grid->addWidget(m_lblSchrift1, z, 0);
    grid->addWidget(m_schrift1, z, 1);
    grid->addWidget(m_erSchrift1, z++, 2);
    grid->addWidget(m_lblSchrift2, z, 0);
    grid->addWidget(m_schrift2, z, 1);
    grid->addWidget(m_erSchrift2, z++, 2);
    grid->addWidget(m_lblWiso, z, 0);
    grid->addWidget(m_wiso, z, 1);
    grid->addWidget(m_erWiso, z++, 2);

    kopf(tr("Mündliche Ergänzungsprüfung"));
    m_mepBereich = new QComboBox(boxEingabe);
    m_mepPunkte = punkteFeld(boxEingabe);
    auto *mepZeile = new QHBoxLayout;
    mepZeile->addWidget(new QLabel(tr("Bereich"), boxEingabe));
    mepZeile->addWidget(m_mepBereich, 1);
    grid->addLayout(mepZeile, z, 0);
    grid->addWidget(m_mepPunkte, z++, 1);
    links->addWidget(boxEingabe);

    auto *boxErgebnis = new QGroupBox(tr("Ergebnis"), zentral);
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
    links->addStretch(1);

    // ---------------- rechts: Simulationen ----------------
    auto *rechts = new QVBoxLayout;
    auto baueSim = [&](const QString &titel, QLabel *&info, QTableWidget *&tab) {
        auto *box = new QGroupBox(titel, zentral);
        auto *v = new QVBoxLayout(box);
        info = new QLabel(box);
        info->setWordWrap(true);
        tab = new QTableWidget(0, 5, box);
        tab->verticalHeader()->setVisible(false);
        tab->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tab->setSelectionMode(QAbstractItemView::NoSelection);
        tab->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        tab->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        tab->setToolTip(tr("Zeile anklicken, um den Punktwert zu übernehmen"));
        v->addWidget(info);
        v->addWidget(tab);
        rechts->addWidget(box);
    };
    baueSim(tr("Simulation Präsentation + Fachgespräch"), m_simPraesInfo, m_simPraes);
    baueSim(tr("Simulation Mündliche Ergänzungsprüfung"), m_simMepInfo, m_simMep);

    haupt->addLayout(links, 5);
    haupt->addLayout(rechts, 4);
    setCentralWidget(zentral);

    // ---------------- Verbindungen ----------------
    for (QSpinBox *s : {m_teil1, m_doku, m_praes, m_schrift1, m_schrift2, m_wiso, m_mepPunkte})
        connect(s, &QSpinBox::valueChanged, this, &Hauptfenster::aktualisiere);
    connect(m_mepBereich, &QComboBox::currentIndexChanged, this, &Hauptfenster::aktualisiere);
    connect(m_regelwerk, &QComboBox::currentIndexChanged, this, [this](int) {
        const auto *rw = Regelwerk::finde(m_regelwerk->currentData().toString().toStdString());
        m_rechner = Rechner(rw ? *rw : Regelwerk::standard());
        setzeBeschriftungen();
        aktualisiere();
    });
    connect(m_simPraes, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (auto *it = m_simPraes->item(row, 0))
            m_praes->setValue(it->data(Qt::UserRole).toInt());
    });
    connect(m_simMep, &QTableWidget::cellClicked, this, [this](int row, int) {
        auto *it = m_simMep->item(row, 0);
        if (!it)
            return;
        const int bereich = it->data(Qt::UserRole + 1).toInt();
        if (m_mepBereich->currentIndex() != bereich)
            m_mepBereich->setCurrentIndex(bereich);
        m_mepPunkte->setValue(it->data(Qt::UserRole).toInt());
    });

    // ---------------- Einstellungen ----------------
    QSettings st;
    const int idx = m_regelwerk->findData(st.value("regelwerk", "FIAE-2020"));
    m_regelwerk->setCurrentIndex(idx >= 0 ? idx : 0);
    restoreGeometry(st.value("fenster/geometrie").toByteArray());
    if (!st.contains("fenster/geometrie"))
        resize(1100, 700);

    setzeBeschriftungen();
    aktualisiere();
}

void Hauptfenster::closeEvent(QCloseEvent *event)
{
    QSettings st;
    st.setValue("regelwerk", m_regelwerk->currentData());
    st.setValue("fenster/geometrie", saveGeometry());
    event->accept();
}

void Hauptfenster::setzeBeschriftungen()
{
    const Regelwerk &rw = m_rechner.regeln();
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

    const QSignalBlocker sperre(m_mepBereich);
    const int alt = m_mepBereich->currentIndex();
    m_mepBereich->clear();
    m_mepBereich->addItem(tr("keine"));
    m_mepBereich->addItem(QString::fromStdString(rw.info(Bereich::Schrift1).kurz));
    m_mepBereich->addItem(QString::fromStdString(rw.info(Bereich::Schrift2).kurz));
    m_mepBereich->addItem(QString::fromStdString(rw.info(Bereich::Wiso).kurz));
    m_mepBereich->setCurrentIndex(alt < 0 ? 0 : alt);
}

Mep Hauptfenster::gewaehlteMep() const
{
    return static_cast<Mep>(m_mepBereich->currentIndex() < 0 ? 0 : m_mepBereich->currentIndex());
}

Eingabe Hauptfenster::eingabe() const
{
    Eingabe e;
    e.teil1 = m_teil1->value();
    e.doku = m_doku->value();
    e.praesentation = m_praes->value();
    e.schrift1 = m_schrift1->value();
    e.schrift2 = m_schrift2->value();
    e.wiso = m_wiso->value();
    e.mep = gewaehlteMep();
    e.mepPunkte = m_mepPunkte->value();
    return e;
}

void Hauptfenster::aktualisiere()
{
    if (m_aktualisiere)
        return;
    m_aktualisiere = true;

    const Regelwerk &rw = m_rechner.regeln();
    Ergebnis erg = m_rechner.bewerte(eingabe());

    // MEP-Auswahl: nur zulässige Bereiche anwählbar; unzulässige Wahl zurücksetzen
    if (auto *modell = qobject_cast<QStandardItemModel *>(m_mepBereich->model())) {
        for (int i = 0; i < 3; ++i)
            if (auto *it = modell->item(i + 1))
                it->setEnabled(erg.mepZulaessig[i]);
    }
    if (gewaehlteMep() != Mep::Keine && !erg.mepAngewendet) {
        const QSignalBlocker sperre(m_mepBereich);
        m_mepBereich->setCurrentIndex(0);
        erg = m_rechner.bewerte(eingabe());
    }
    m_mepBereich->setEnabled(erg.mepMoeglich());
    m_mepPunkte->setEnabled(erg.mepAngewendet);

    m_erTeil1->setText(punkteText(erg.werte.teil1));
    m_erProjekt->setText(QStringLiteral("%1 = %2").arg(QString::fromStdString(rw.info(Bereich::Projekt).kurz),
                                                       punkteText(erg.werte.projekt)));
    auto mitMep = [&](Mep m, int wert) {
        QString s = punkteText(wert);
        if (erg.mepAngewendet && eingabe().mep == m)
            s += tr(" <span style='color:gray'>(mit MEP)</span>");
        return s;
    };
    m_erSchrift1->setText(mitMep(Mep::Schrift1, erg.werte.schrift1));
    m_erSchrift2->setText(mitMep(Mep::Schrift2, erg.werte.schrift2));
    m_erWiso->setText(mitMep(Mep::Wiso, erg.werte.wiso));
    m_erTeil2->setText(punkteText(erg.teil2));
    m_erGesamt->setText(punkteText(erg.gesamt));

    const bool ok = erg.bestehen.bestanden();
    m_erStatus->setText(QStringLiteral("<span style='color:%1'><b>%2</b></span>")
                            .arg(ok ? kGruen : kRot, ok ? tr("BESTANDEN") : tr("NICHT BESTANDEN")));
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
    m_erRegeln->setText(regeln.join(QStringLiteral("<br>")));

    // Simulationen
    const Eingabe e = eingabe();
    const auto praes = m_rechner.simulierePraesentation(e);
    fuelleSimulation(m_simPraes, praes, QString::fromStdString(rw.info(Bereich::Projekt).kurz));
    const int abP = Rechner::bestandenAb(praes);
    m_simPraesInfo->setText(abP < 0 ? tr("Mit den übrigen Punkten ist kein Bestehen möglich.")
                                    : tr("Bestanden ab <b>%1</b> Punkten in T21b (aktuell %2).")
                                          .arg(abP)
                                          .arg(e.praesentation));

    Mep simMep = erg.mepAngewendet ? e.mep : Mep::Keine;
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
        const auto mep = m_rechner.simuliereMep(e, simMep);
        const QString kurz = m_mepBereich->itemText(static_cast<int>(simMep));
        fuelleSimulation(m_simMep, mep, kurz);
        for (int r = 0; r < m_simMep->rowCount(); ++r)
            m_simMep->item(r, 0)->setData(Qt::UserRole + 1, static_cast<int>(simMep));
        QString info = tr("MEP in %1: bestanden ab <b>%2</b> Punkten.").arg(kurz).arg(Rechner::bestandenAb(mep));
        if (vorschau)
            info += tr(" (Vorschau – Bereich noch nicht gewählt)");
        m_simMepInfo->setText(info);
    }

    m_aktualisiere = false;
}

void Hauptfenster::fuelleSimulation(QTableWidget *tabelle, const std::vector<SimZeile> &zeilen,
                                    const QString &bereichKurz)
{
    tabelle->setHorizontalHeaderLabels({tr("ab"), bereichKurz, tr("Teil 2"), tr("Gesamt"), tr("Status")});
    tabelle->setRowCount(static_cast<int>(zeilen.size()));
    const QColor gruen(31, 157, 85, 40);
    for (int r = 0; r < static_cast<int>(zeilen.size()); ++r) {
        const SimZeile &z = zeilen[static_cast<size_t>(r)];
        auto *ab = new QTableWidgetItem(QString::number(z.ab));
        ab->setData(Qt::UserRole, z.ab);
        ab->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QFont f = ab->font();
        f.setBold(true);
        ab->setFont(f);
        auto note = [](int p) {
            auto *it = new QTableWidgetItem(QString::fromUtf8(notenText(noteAusPunkten(p))));
            it->setForeground(QColor(farbe(p)));
            return it;
        };
        auto *status = new QTableWidgetItem(z.bestanden ? tr("✓ bestanden") : tr("✗"));
        status->setForeground(QColor(z.bestanden ? kGruen : kRot));
        tabelle->setItem(r, 0, ab);
        tabelle->setItem(r, 1, note(z.bereich));
        tabelle->setItem(r, 2, note(z.teil2));
        tabelle->setItem(r, 3, note(z.gesamt));
        tabelle->setItem(r, 4, status);
        if (z.bestanden)
            for (int c = 0; c < 5; ++c)
                tabelle->item(r, c)->setBackground(gruen);
    }
}
