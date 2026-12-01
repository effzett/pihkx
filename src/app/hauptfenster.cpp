#include "hauptfenster.h"
#include "ankreuzfeld.h"
#include "prueferdialog.h"
#include "einstellungendialog.h"
#include "pruefungstimer.h"
#include "pdfausgabe.h"
#include "version.h"

#include <QAction>
#include <QCheckBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>
#include <QCloseEvent>
#include <QDateEdit>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QStatusBar>
#include <QDateTime>
#include <QFile>
#include <QComboBox>
#include <QFont>
#include <QFontMetrics>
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
    auto *zentral = new QWidget(this);
    auto *aussen = new QVBoxLayout(zentral);
    auto *haupt = new QHBoxLayout;
    aussen->addLayout(haupt, 1);

    // ---------------- links: Prüfling, Eingabe, Ergebnis ----------------
    auto *links = new QVBoxLayout;

    m_regelwerk = new QComboBox(zentral);
    for (const auto &rw : Regelwerk::alle())
        m_regelwerk->addItem(QString::fromUtf8((rw.beruf + " – " + rw.fachrichtung).c_str()),
                             QString::fromStdString(rw.id));
    links->addWidget(m_regelwerk);

    auto *boxPruefling = new QGroupBox(tr("Prüfling"), zentral);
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
    // Ergebnisspalte fest so breit wie der längste mögliche Text: sonst ändert sich
    // ihre Breite bei jeder Eingabe, die Spalten daneben rücken um ein paar Pixel,
    // und umgebrochene Bereichsnamen springen in der Höhe.
    {
        QFont fett = m_erWiso->font();
        fett.setBold(true);
        const QFontMetrics fm(fett);
        int breite = 0;
        for (const QString &t : {tr("T21 = 100 befriedigend"), tr("100 befriedigend (mit MEP)"),
                                 tr("100 ungenügend (mit MEP)")})
            breite = qMax(breite, fm.horizontalAdvance(t));
        grid->setColumnMinimumWidth(2, breite + 12);
    }
    for (QSpinBox *s : {m_teil1, m_doku, m_praes, m_schrift1, m_schrift2, m_wiso})
        s->setFixedWidth(qMax(s->sizeHint().width(), 80));

    // Wiederholungsprüfung: je Bereich „übernommen“ (Spalte B der IHK-Niederschrift)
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
    m_mepPunkte->setValue(-1);
    m_mepPunkte->setToolTip(tr("„offen“: Ergänzungsprüfung geplant, Punkte noch nicht bekannt"));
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

    auto *boxZeit = new QGroupBox(tr("Zeitmessung"), zentral);
    auto *zeitLay = new QVBoxLayout(boxZeit);
    m_timer = new PruefungsTimer(boxZeit);
    zeitLay->addWidget(m_timer);
    links->addWidget(boxZeit);
    links->addStretch(1);

    // ---------------- rechts: Simulationen, Ausschuss ----------------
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
        rechts->addWidget(box, 1);
    };
    baueSim(tr("Simulation Präsentation + Fachgespräch"), m_simPraesInfo, m_simPraes);
    baueSim(tr("Simulation Mündliche Ergänzungsprüfung"), m_simMepInfo, m_simMep);

    auto *boxAusschuss = new QGroupBox(tr("Prüfungsausschuss"), zentral);
    auto *va = new QVBoxLayout(boxAusschuss);
    auto *ha = new QHBoxLayout;
    m_ausschuss = new QComboBox(boxAusschuss);
    auto *verwalten = new QPushButton(tr("Prüfer verwalten …"), boxAusschuss);
    ha->addWidget(m_ausschuss, 1);
    ha->addWidget(verwalten);
    va->addLayout(ha);
    m_prueferTabelle = new QTableWidget(0, 4, boxAusschuss);
    m_prueferTabelle->setHorizontalHeaderLabels({tr("Prüfer"), tr("K1"), tr("K2"), tr("anwesend")});
    m_prueferTabelle->verticalHeader()->setVisible(false);
    m_prueferTabelle->setSelectionMode(QAbstractItemView::NoSelection);
    m_prueferTabelle->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_prueferTabelle->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_prueferTabelle->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    va->addWidget(m_prueferTabelle);
    m_besetzung = new QLabel(boxAusschuss);
    m_besetzung->setWordWrap(true);
    va->addWidget(m_besetzung);
    rechts->addWidget(boxAusschuss, 1);

    haupt->addLayout(links, 5);
    haupt->addLayout(rechts, 4);

    // Notenschlüssel wie unten auf dem IHK-Bogen, klein und in den Farben der Anzeige
    auto *schluessel = new QLabel(zentral);
    schluessel->setAlignment(Qt::AlignCenter);
    {
        QFont f = schluessel->font();
        f.setPointSizeF(f.pointSizeF() * 0.85);
        schluessel->setFont(f);
        struct Stufe { int von, bis; const char *text; const char *farbe; };
        const Stufe stufen[] = {{100, 92, "1 = sehr gut", kGruen}, {91, 81, "2 = gut", kGruen},
                                {80, 67, "3 = befriedigend", kGruen}, {66, 50, "4 = ausreichend", kGruen},
                                {49, 30, "5 = mangelhaft", kOrange}, {29, 0, "6 = ungenügend", kRot}};
        QStringList teile;
        for (const Stufe &st : stufen)
            teile << QStringLiteral("<span style='color:%1'>%2–%3 Punkte: <b>%4</b></span>")
                         .arg(QLatin1String(st.farbe))
                         .arg(st.von)
                         .arg(st.bis)
                         .arg(QString::fromUtf8(st.text));
        schluessel->setText(teile.join(QStringLiteral(" &nbsp;·&nbsp; ")));
    }
    aussen->addWidget(schluessel);
    setCentralWidget(zentral);
    baueMenue();

    // ---------------- Verbindungen ----------------
    auto eingabeGeaendert = [this] {
        if (!m_lade)
            setzeGeaendert(true);
        aktualisiere();
    };
    for (QSpinBox *s : {m_teil1, m_doku, m_praes, m_schrift1, m_schrift2, m_wiso, m_mepPunkte})
        connect(s, &QSpinBox::valueChanged, this, eingabeGeaendert);
    connect(m_mepBereich, &QComboBox::currentIndexChanged, this, [this, eingabeGeaendert] {
        // neuer Bereich: Punkte zunächst offen (MEP geplant), statt sofort mit 0 zu rechnen
        if (!m_lade && !m_aktualisiere) {
            const QSignalBlocker sperre(m_mepPunkte);
            m_mepPunkte->setValue(-1);
        }
        eingabeGeaendert();
    });
    connect(m_wiederholung, &QCheckBox::toggled, this, [this](bool an) {
        for (QCheckBox *c : m_uebernommen)
            c->setVisible(an);
        if (!m_lade)
            setzeGeaendert(true);
    });
    for (QCheckBox *c : m_uebernommen)
        connect(c, &QCheckBox::toggled, this, [this] {
            if (!m_lade)
                setzeGeaendert(true);
        });
    for (QLineEdit *e : {m_name, m_nummer})
        connect(e, &QLineEdit::textEdited, this, [this] { setzeGeaendert(true); });
    connect(m_datum, &QDateEdit::dateChanged, this, [this] {
        if (!m_lade)
            setzeGeaendert(true);
    });
    connect(m_regelwerk, &QComboBox::currentIndexChanged, this, [this](int) {
        const auto *rw = Regelwerk::finde(regelwerkId().toStdString());
        m_rechner = Rechner(rw ? *rw : Regelwerk::standard());
        setzeBeschriftungen();
        if (!m_lade) {
            fuelleAusschussAuswahl(QString());
            setzeGeaendert(true);
        }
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
    connect(m_ausschuss, &QComboBox::activated, this, [this] {
        ausschussGewechselt();
        setzeGeaendert(true);
    });
    connect(verwalten, &QPushButton::clicked, this, &Hauptfenster::prueferVerwalten);

    // ---------------- Einstellungen, Prüferliste ----------------
    QSettings st;
    m_einstellungen = Einstellungen::laden(st);
    m_lade = true;
    // Fachrichtung beim Start: fest eingestellt oder die zuletzt verwendete
    const QString startId = !m_einstellungen.startRegelwerk.isEmpty()
        ? m_einstellungen.startRegelwerk
        : st.value("regelwerk", QString::fromLatin1(Regelwerk::StandardId)).toString();
    const int idx = m_regelwerk->findData(startId);
    m_regelwerk->setCurrentIndex(idx >= 0 ? idx : 0);
    m_lade = false;
    restoreGeometry(st.value("fenster/geometrie").toByteArray());
    if (!st.contains("fenster/geometrie"))
        resize(1180, 820);

    m_timer->setzeSollzeit(m_einstellungen.sollzeitMinuten);
    connect(m_timer, &PruefungsTimer::zeitGeaendert, this, [this] {
        if (!m_lade)
            setzeGeaendert(true);
    });

    m_listePfad = PrueferListe::standardPfad();
    ladePrueferListe();
    fuelleAusschussAuswahl(st.value("ausschuss").toString());

    setzeBeschriftungen();
    aktualisiere();
    setzeGeaendert(false);
}

void Hauptfenster::closeEvent(QCloseEvent *event)
{
    if (!frageSpeichern()) {
        event->ignore();
        return;
    }
    QSettings st;
    st.setValue("regelwerk", m_regelwerk->currentData());
    st.setValue("ausschuss", m_ausschuss->currentData());
    st.setValue("fenster/geometrie", saveGeometry());
    event->accept();
}

QString Hauptfenster::regelwerkId() const
{
    return m_regelwerk->currentData().toString();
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

bool Hauptfenster::mepOffen() const
{
    return gewaehlteMep() != Mep::Keine && m_mepPunkte->value() < 0;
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
    // geplante MEP ohne Punkte wird nicht eingerechnet
    e.mep = mepOffen() ? Mep::Keine : gewaehlteMep();
    e.mepPunkte = qMax(0, m_mepPunkte->value());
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
    const Mep gewaehlt = gewaehlteMep();
    if (gewaehlt != Mep::Keine && !erg.mepAngewendet
        && !(mepOffen() && erg.mepZulaessig[static_cast<int>(gewaehlt) - 1])) {
        const QSignalBlocker sperre(m_mepBereich);
        m_mepBereich->setCurrentIndex(0);
        erg = m_rechner.bewerte(eingabe());
    }
    m_mepBereich->setEnabled(erg.mepMoeglich() || gewaehlteMep() != Mep::Keine);
    m_mepPunkte->setEnabled(gewaehlteMep() != Mep::Keine);

    m_erTeil1->setText(punkteText(erg.werte.teil1));
    m_erProjekt->setText(QStringLiteral("%1 = %2").arg(QString::fromStdString(rw.info(Bereich::Projekt).kurz),
                                                       punkteText(erg.werte.projekt)));
    auto mitMep = [&](Mep m, int wert) {
        QString s = punkteText(wert);
        if (erg.mepAngewendet && eingabe().mep == m)
            s += tr(" <span style='color:gray'>(mit MEP)</span>");
        else if (mepOffen() && gewaehlteMep() == m)
            s += tr(" <span style='color:gray'>(MEP geplant)</span>");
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
    if (mepOffen())
        regeln << tr("MEP in <b>%1</b> geplant – Punkte noch offen, nicht eingerechnet")
                      .arg(m_mepBereich->currentText());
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

    Mep simMep = erg.mepAngewendet ? e.mep : (mepOffen() ? gewaehlteMep() : Mep::Keine);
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
        fuelleSimulation(m_simMep, {}, tr("Bereich"));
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
        else if (mepOffen())
            info += tr(" (geplant, Punkte offen)");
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

// ======================================================================
// Menü

void Hauptfenster::baueMenue()
{
    QMenu *datei = menuBar()->addMenu(tr("&Datei"));
    QAction *aNeu = datei->addAction(tr("&Neuer Prüfling"), this, &Hauptfenster::neu);
    aNeu->setShortcut(QKeySequence::New);
    QAction *aOeffnen = datei->addAction(tr("Ö&ffnen …"), this, &Hauptfenster::oeffnen);
    aOeffnen->setShortcut(QKeySequence::Open);
    QAction *aSpeichern = datei->addAction(tr("&Speichern"), this, &Hauptfenster::speichern);
    aSpeichern->setShortcut(QKeySequence::Save);
    QAction *aUnter = datei->addAction(tr("Speichern &unter …"), this, &Hauptfenster::speichernUnter);
    aUnter->setShortcut(QKeySequence::SaveAs);
    datei->addSeparator();
    QMenu *blatt = datei->addMenu(tr("&Ausgabeblatt als PDF"));
    QAction *aNieder = blatt->addAction(tr("im Stil der &Niederschrift …"), this, [this] { ausgabeblatt(true); });
    aNieder->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_P));
    blatt->addAction(tr("&Übersicht …"), this, [this] { ausgabeblatt(false); });
    datei->addAction(tr("&Bericht über einen Ordner als PDF …"), this, &Hauptfenster::bericht);
    datei->addSeparator();
    QAction *aEnde = datei->addAction(tr("&Beenden"), this, &QWidget::close);
    aEnde->setShortcut(QKeySequence::Quit);
    aEnde->setMenuRole(QAction::QuitRole);

    QMenu *bearbeiten = menuBar()->addMenu(tr("&Bearbeiten"));
    bearbeiten->addAction(tr("&Prüfer und Ausschüsse …"), this, &Hauptfenster::prueferVerwalten);
    bearbeiten->addSeparator();
    QAction *aEinst = bearbeiten->addAction(tr("&Einstellungen …"), this, &Hauptfenster::einstellungenBearbeiten);
    aEinst->setShortcut(QKeySequence::Preferences);
    aEinst->setMenuRole(QAction::PreferencesRole);   // macOS: im Programm-Menü

    QMenu *hilfe = menuBar()->addMenu(tr("&Hilfe"));
    QAction *aHandbuch = hilfe->addAction(tr("&Handbuch"), this, &Hauptfenster::zeigeHandbuch);
    aHandbuch->setShortcut(QKeySequence::HelpContents);
    hilfe->addAction(tr("&Regularien (FIAusbV) …"), this, &Hauptfenster::zeigeRegularien);
    hilfe->addSeparator();
    QAction *aUeber = hilfe->addAction(tr("Über &PIHKX …"), this, &Hauptfenster::ueberPihkx);
    aUeber->setMenuRole(QAction::AboutRole);
}

// ======================================================================
// Ausgabeblatt

void Hauptfenster::ausgabeblatt(bool niederschrift)
{
    const AusgabeblattArt art = niederschrift ? AusgabeblattArt::Niederschrift : AusgabeblattArt::Uebersicht;
    const Pruefling p = sammle();
    const QString ordner = m_dateiPfad.isEmpty()
        ? QSettings().value("ordner", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString()
        : QFileInfo(m_dateiPfad).absolutePath();
    const QString pfad = QFileDialog::getSaveFileName(this, tr("Ausgabeblatt speichern"),
                                                      ordner + QLatin1Char('/') + ausgabeblattDateiname(art, p, m_einstellungen.dateinamen),
                                                      tr("PDF-Dateien (*.pdf)"));
    if (pfad.isEmpty())
        return;

    if (schreibeAusgabeblattPdf(art, p, QStringLiteral(PIHKX_APP_VERSION_ANZEIGE), pfad) == 0) {
        QMessageBox::warning(this, tr("Ausgabeblatt"), tr("Die PDF-Datei konnte nicht geschrieben werden:\n%1").arg(pfad));
        return;
    }
    statusBar()->showMessage(tr("Ausgabeblatt gespeichert: %1").arg(QDir::toNativeSeparators(pfad)), 5000);
    QDesktopServices::openUrl(QUrl::fromLocalFile(pfad));
}

void Hauptfenster::bericht()
{
    if (m_geaendert) {
        const auto antwort = QMessageBox::question(
            this, tr("Bericht"),
            tr("Der aktuelle Prüfling ist noch nicht gespeichert und fehlt deshalb im Bericht. Jetzt speichern?"),
            QMessageBox::Save | QMessageBox::Ignore | QMessageBox::Cancel, QMessageBox::Save);
        if (antwort == QMessageBox::Cancel || (antwort == QMessageBox::Save && !speichern()))
            return;
    }
    const QString start = m_dateiPfad.isEmpty()
        ? QSettings().value("ordner", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString()
        : QFileInfo(m_dateiPfad).absolutePath();
    const QString ordner = QFileDialog::getExistingDirectory(this, tr("Ordner mit Prüflingsdateien"), start);
    if (ordner.isEmpty())
        return;
    const BerichtDaten daten = ladeBerichtsordner(ordner);
    if (daten.eintraege.isEmpty()) {
        QMessageBox::information(this, tr("Bericht"),
                                 tr("In diesem Ordner gibt es keine Prüflingsdateien von PIHKX:\n%1")
                                     .arg(QDir::toNativeSeparators(ordner)));
        return;
    }
    const QString pfad = QFileDialog::getSaveFileName(this, tr("Bericht speichern"),
                                                      ordner + QLatin1Char('/') + berichtDateiname(daten),
                                                      tr("PDF-Dateien (*.pdf)"));
    if (pfad.isEmpty())
        return;
    if (schreibeBerichtPdf(daten, QStringLiteral(PIHKX_APP_VERSION_ANZEIGE), pfad) == 0) {
        QMessageBox::warning(this, tr("Bericht"), tr("Die PDF-Datei konnte nicht geschrieben werden:\n%1").arg(pfad));
        return;
    }
    QString meldung = tr("Bericht mit %n Prüfling(en) gespeichert", nullptr, static_cast<int>(daten.eintraege.size()));
    if (!daten.uebersprungen.isEmpty())
        meldung += tr(", %1 Datei(en) übersprungen").arg(daten.uebersprungen.size());
    statusBar()->showMessage(meldung, 8000);
    QDesktopServices::openUrl(QUrl::fromLocalFile(pfad));
}

// ======================================================================
// Hilfe

void Hauptfenster::zeigeHandbuch()
{
    // Das Handbuch ist als Ressource eingebettet und wird zum Anzeigen in den
    // Programmdatenordner kopiert (je Version eine Datei).
    const QFile quelle(QStringLiteral(":/handbuch/pihkx.pdf"));
    if (!quelle.exists()) {
        QMessageBox::information(this, tr("Handbuch"),
                                 tr("Dieser Build enthält kein Handbuch. Es liegt jedem Release auf GitHub als PDF bei."));
        return;
    }
    const QString ordner = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(ordner);
    const QString ziel = ordner + QStringLiteral("/PIHKX-Handbuch-%1.pdf").arg(QStringLiteral(PIHKX_APP_VERSION_ANZEIGE));
    if (!QFileInfo::exists(ziel) || QFileInfo(ziel).size() != quelle.size()) {
        QFile::remove(ziel);
        if (!QFile::copy(quelle.fileName(), ziel)) {
            QMessageBox::warning(this, tr("Handbuch"), tr("Das Handbuch konnte nicht nach\n%1\nkopiert werden.").arg(ziel));
            return;
        }
        QFile::setPermissions(ziel, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(ziel)))
        QMessageBox::warning(this, tr("Handbuch"), tr("Kein Programm zum Anzeigen von PDF-Dateien gefunden.\n%1").arg(ziel));
}

void Hauptfenster::zeigeRegularien()
{
    auto *dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle(tr("Regularien – Fachinformatikerausbildungsverordnung"));
    auto *lay = new QVBoxLayout(dlg);
    auto *text = new QTextBrowser(dlg);
    text->setOpenExternalLinks(false);
    text->setSource(QUrl(QStringLiteral("qrc:/regularien/fiausbv.html")));
    lay->addWidget(text);
    auto *knoepfe = new QDialogButtonBox(QDialogButtonBox::Close, dlg);
    connect(knoepfe, &QDialogButtonBox::rejected, dlg, &QDialog::close);
    lay->addWidget(knoepfe);
    dlg->resize(760, 820);
    dlg->show();
}

void Hauptfenster::einstellungenBearbeiten()
{
    EinstellungenDialog dlg(m_einstellungen, sammle(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_einstellungen = dlg.einstellungen();
    QSettings st;
    m_einstellungen.speichern(st);
    m_timer->setzeSollzeit(m_einstellungen.sollzeitMinuten);
    statusBar()->showMessage(tr("Einstellungen gespeichert"), 3000);
}

void Hauptfenster::ueberPihkx()
{
    QMessageBox::about(
        this, tr("Über PIHKX"),
        tr("<h3>PIHKX %1</h3>"
           "<p>Punkte, Noten und Simulation für die Abschlussprüfung Teil 2 der "
           "Fachinformatiker/-innen nach FIAusbV 2020.</p>"
           "<p>© %2 · Lizenz: LGPL-3.0<br/>Qt %3</p>"
           "<p><a href='https://github.com/effzett/pihkx'>github.com/effzett/pihkx</a></p>")
            .arg(QStringLiteral(PIHKX_APP_VERSION_ANZEIGE), QStringLiteral(PIHKX_AUTHOR), QString::fromLatin1(qVersion())));
}

// ======================================================================
// Prüferliste und Ausschuss

void Hauptfenster::setzePrueferListenPfad(const QString &pfad)
{
    m_listePfad = pfad;
    ladePrueferListe();
    fuelleAusschussAuswahl(QString());
}

void Hauptfenster::ladePrueferListe()
{
    QString fehler;
    m_listeDefekt = false;
    if (!m_liste.laden(m_listePfad, &fehler)) {
        m_listeDefekt = true;
        m_liste = PrueferListe();
        QMessageBox::warning(this, tr("Prüferliste nicht lesbar"),
                             tr("%1\n\nPIHKX startet mit einer leeren Prüferliste. Die alte Datei wird "
                                "beim nächsten Speichern der Prüferliste als Sicherung umbenannt, "
                                "nicht überschrieben.")
                                 .arg(fehler));
    }
}

bool Hauptfenster::speicherePrueferListe()
{
    // Vorherigen Stand sichern: bei defekter Datei mit Zeitstempel, sonst als .bak
    if (QFile::exists(m_listePfad)) {
        const QString sicherung = m_listeDefekt
            ? m_listePfad + QStringLiteral(".defekt-")
                  + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"))
            : m_listePfad + QStringLiteral(".bak");
        if (!m_listeDefekt)
            QFile::remove(sicherung);
        if (m_listeDefekt)
            QFile::rename(m_listePfad, sicherung);
        else
            QFile::copy(m_listePfad, sicherung);
    }
    QString fehler;
    if (!m_liste.speichern(m_listePfad, &fehler)) {
        QMessageBox::critical(this, tr("Prüferliste nicht gespeichert"), fehler);
        return false;
    }
    m_listeDefekt = false;
    return true;
}

void Hauptfenster::prueferVerwalten()
{
    PrueferDialog dlg(m_liste, regelwerkId(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_liste = dlg.liste();
    speicherePrueferListe();
    fuelleAusschussAuswahl(m_ausschuss->currentData().toString());
}

void Hauptfenster::fuelleAusschussAuswahl(const QString &auswahlId)
{
    const QSignalBlocker sperre(m_ausschuss);
    m_ausschuss->clear();
    for (const Ausschuss *a : m_liste.ausschuesseFuer(regelwerkId()))
        m_ausschuss->addItem(a->name, a->id);
    if (!m_dateiAusschussName.isEmpty())
        m_ausschuss->addItem(tr("%1 (nur in der Datei)").arg(m_dateiAusschussName), QStringLiteral("__datei__"));
    if (m_ausschuss->count() == 0)
        m_ausschuss->addItem(tr("– kein Ausschuss für diese Fachrichtung angelegt –"), QString());
    const int idx = m_ausschuss->findData(auswahlId);
    m_ausschuss->setCurrentIndex(idx >= 0 ? idx : 0);
    ausschussGewechselt();
}

void Hauptfenster::ausschussGewechselt()
{
    const QString id = m_ausschuss->currentData().toString();
    if (id == QLatin1String("__datei__"))
        return;   // Einträge aus der Datei bleiben stehen
    // Rollen gleicher Prüfer übernehmen
    QList<PrueferEintrag> neu;
    if (const Ausschuss *a = m_liste.findeAusschuss(id)) {
        for (const QString &pid : a->mitglieder) {
            const Pruefer *p = m_liste.findePruefer(pid);
            if (!p)
                continue;
            PrueferEintrag e;
            e.id = p->id;
            e.name = p->name;
            for (const PrueferEintrag &alt : m_eintraege)
                if (alt.id == p->id) {
                    e.k1 = alt.k1;
                    e.k2 = alt.k2;
                    e.anwesend = alt.anwesend;
                }
            neu.append(e);
        }
    }
    m_eintraege = neu;
    fuellePrueferTabelle();
}

void Hauptfenster::fuellePrueferTabelle()
{
    m_prueferTabelle->clearContents();
    m_prueferTabelle->setRowCount(static_cast<int>(m_eintraege.size()));
    int zeilenHoehe = 0;
    int zellenBreite = 0;
    for (int r = 0; r < m_eintraege.size(); ++r) {
        const PrueferEintrag &e = m_eintraege[r];
        auto *name = new QTableWidgetItem(e.name);
        name->setFlags(Qt::ItemIsEnabled);
        if (!m_liste.findePruefer(e.id))
            name->setToolTip(tr("Nicht (mehr) in der Prüferliste"));
        m_prueferTabelle->setItem(r, 0, name);
        // Echte QCheckBox-Widgets statt ankreuzbarer Tabelleneinträge: Letztere
        // zeichnet der macOS-Stil im Dunkelmodus praktisch unsichtbar.
        const bool werte[3] = {e.k1, e.k2, e.anwesend};
        for (int c = 0; c < 3; ++c) {
            auto *zelle = new QWidget;
            auto *lay = new QHBoxLayout(zelle);
            lay->setContentsMargins(2, 2, 2, 2);
            lay->setAlignment(Qt::AlignCenter);
            auto *box = ankreuzfeld(zelle);
            box->setChecked(werte[c]);
            lay->addWidget(box);
            const QString id = e.id;
            connect(box, &QCheckBox::toggled, this, [this, r, c, id](bool an) {
                prueferHaekchenGeaendert(r, c, id, an);
            });
            m_prueferTabelle->setCellWidget(r, c + 1, zelle);
            zelle->ensurePolished();
            box->ensurePolished();
            zeilenHoehe = qMax(zeilenHoehe, zelle->sizeHint().height() + 2);
            zellenBreite = qMax(zellenBreite, zelle->sizeHint().width() + 8);
        }
    }
    // Zeilen und Spalten an die Ankreuzfelder anpassen: Der Windows-11-Stil zeichnet
    // sie größer (mit Rahmen für Fokus/Hover) als die Standard-Zeilenhöhe vorsieht.
    // Alle Zeilen gleich hoch: Text oder Ankreuzfeld, je nachdem was höher ist
    zeilenHoehe = qMax(zeilenHoehe, m_prueferTabelle->fontMetrics().height() + 10);
    m_prueferTabelle->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_prueferTabelle->verticalHeader()->setDefaultSectionSize(zeilenHoehe);
    for (int r = 0; r < m_prueferTabelle->rowCount(); ++r)
        m_prueferTabelle->setRowHeight(r, zeilenHoehe);
    m_prueferTabelle->scrollToTop();
    // Spalten K1/K2/anwesend mindestens so breit wie das Ankreuzfeld: "an Inhalt
    // anpassen" berücksichtigt nur die Überschrift, nicht die Zell-Widgets, und unter
    // Windows 11 wurde das Kästchen rechts abgeschnitten.
    QHeaderView *kopf = m_prueferTabelle->horizontalHeader();
    for (int c = 1; c <= 3; ++c) {
        kopf->setSectionResizeMode(c, QHeaderView::Fixed);
        const QString titel = m_prueferTabelle->horizontalHeaderItem(c) ? m_prueferTabelle->horizontalHeaderItem(c)->text()
                                                                         : QString();
        kopf->resizeSection(c, qMax(zellenBreite, kopf->fontMetrics().horizontalAdvance(titel) + 24));
    }
    aktualisiereBesetzung();
}

void Hauptfenster::aktualisiereBesetzung()
{
    const BesetzungsBefund b = pruefeBesetzung(m_eintraege);
    QStringList zeilen;
    for (const QString &f : b.fehler)
        zeilen << QStringLiteral("<span style='color:#d63b3b'>✗ %1</span>").arg(f.toHtmlEscaped());
    for (const QString &h : b.hinweise)
        zeilen << QStringLiteral("<span style='color:#d98a00'>! %1</span>").arg(h.toHtmlEscaped());
    if (zeilen.isEmpty() && !m_eintraege.isEmpty())
        zeilen << QStringLiteral("<span style='color:#1f9d55'>✓ %1</span>").arg(tr("Besetzung in Ordnung"));
    m_besetzung->setText(zeilen.join(QStringLiteral("<br>")));
}

void Hauptfenster::prueferHaekchenGeaendert(int zeile, int spalte, const QString &id, bool an)
{
    if (zeile < 0 || zeile >= m_eintraege.size() || m_eintraege[zeile].id != id)
        return;
    PrueferEintrag &e = m_eintraege[zeile];
    switch (spalte) {
    case 0: e.k1 = an; break;
    case 1: e.k2 = an; break;
    case 2: e.anwesend = an; break;
    }
    setzeGeaendert(true);
    aktualisiereBesetzung();
}

// ======================================================================
// Prüflingsdatei

Pruefling Hauptfenster::sammle() const
{
    Pruefling p;
    p.regelwerk = regelwerkId();
    p.name = m_name->text().trimmed();
    p.nummer = m_nummer->text().trimmed();
    p.datum = m_datum->date();
    p.punkte = eingabe();
    p.punkte.mep = gewaehlteMep();   // auch eine geplante MEP speichern
    p.mepOffen = mepOffen();
    const QString aid = m_ausschuss->currentData().toString();
    if (aid == QLatin1String("__datei__")) {
        p.ausschussName = m_dateiAusschussName;
    } else if (const Ausschuss *a = m_liste.findeAusschuss(aid)) {
        p.ausschussId = a->id;
        p.ausschussName = a->name;
    }
    p.pruefer = m_eintraege;
    p.pruefungszeitSekunden = m_timer->sekunden();
    p.wiederholung = m_wiederholung->isChecked();
    for (int i = 0; i < AnzahlBereiche; ++i)
        p.uebernommen[i] = p.wiederholung && m_uebernommen[i]->isChecked();
    return p;
}

void Hauptfenster::zeige(const Pruefling &p)
{
    m_lade = true;
    const int rw = m_regelwerk->findData(p.regelwerk);
    m_regelwerk->setCurrentIndex(rw >= 0 ? rw : 0);
    m_name->setText(p.name);
    m_nummer->setText(p.nummer);
    m_datum->setDate(p.datum.isValid() ? p.datum : QDate::currentDate());
    m_teil1->setValue(p.punkte.teil1);
    m_doku->setValue(p.punkte.doku);
    m_praes->setValue(p.punkte.praesentation);
    m_schrift1->setValue(p.punkte.schrift1);
    m_schrift2->setValue(p.punkte.schrift2);
    m_wiso->setValue(p.punkte.wiso);
    m_mepPunkte->setValue(p.mepOffen ? -1 : p.punkte.mepPunkte);
    // MEP-Bereich erst nach den Punkten setzen, sonst wäre er evtl. (noch) nicht zulässig
    aktualisiere();
    m_mepBereich->setCurrentIndex(static_cast<int>(p.punkte.mep));
    m_timer->setzeSekunden(p.pruefungszeitSekunden);
    for (int i = 0; i < AnzahlBereiche; ++i)
        m_uebernommen[i]->setChecked(p.uebernommen[i]);
    m_wiederholung->setChecked(p.wiederholung);

    // Ausschuss: aus der Prüferliste, sonst so wie in der Datei
    const Ausschuss *a = m_liste.findeAusschuss(p.ausschussId);
    if (a && a->regelwerk == p.regelwerk) {
        m_dateiAusschussName.clear();
        m_eintraege = p.pruefer;   // Rollen übernehmen ...
        fuelleAusschussAuswahl(a->id);   // ... und mit den aktuellen Mitgliedern abgleichen
        // Prüfer aus der Datei, die nicht mehr im Ausschuss sind, trotzdem zeigen
        for (const PrueferEintrag &e : p.pruefer) {
            bool da = false;
            for (const PrueferEintrag &x : m_eintraege)
                da = da || x.id == e.id;
            if (!da) {
                PrueferEintrag kopie = e;
                kopie.name += tr(" (nicht mehr im Ausschuss)");
                m_eintraege.append(kopie);
            }
        }
        fuellePrueferTabelle();
    } else {
        m_dateiAusschussName = p.ausschussName.isEmpty() ? tr("unbekannter Ausschuss") : p.ausschussName;
        m_eintraege = p.pruefer;
        fuelleAusschussAuswahl(QStringLiteral("__datei__"));
        fuellePrueferTabelle();
    }
    m_lade = false;
    aktualisiere();
}

bool Hauptfenster::oeffneDatei(const QString &pfad)
{
    Pruefling p;
    QString fehler;
    if (!Pruefling::laden(pfad, p, &fehler)) {
        QMessageBox::critical(this, tr("Datei nicht geöffnet"), fehler);
        return false;
    }
    zeige(p);
    m_dateiPfad = pfad;
    setzeGeaendert(false);
    QSettings().setValue("ordner", QFileInfo(pfad).absolutePath());
    if (!m_dateiAusschussName.isEmpty())
        statusBar()->showMessage(tr("Der Ausschuss „%1“ steht nicht in der Prüferliste; "
                                    "Prüfer und Rollen werden aus der Datei angezeigt.")
                                     .arg(m_dateiAusschussName),
                                 10000);
    return true;
}

void Hauptfenster::oeffnen()
{
    if (!frageSpeichern())
        return;
    const QString ordner = QSettings().value("ordner", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
    const QString pfad = QFileDialog::getOpenFileName(this, tr("Prüfling öffnen"), ordner,
                                                      tr("PIHKX-Prüfling (*.json)"));
    if (!pfad.isEmpty())
        oeffneDatei(pfad);
}

void Hauptfenster::neu()
{
    if (!frageSpeichern())
        return;
    m_lade = true;
    m_name->clear();
    m_nummer->clear();
    m_datum->setDate(QDate::currentDate());
    for (QSpinBox *s : {m_teil1, m_doku, m_praes, m_schrift1, m_schrift2, m_wiso})
        s->setValue(0);
    m_mepPunkte->setValue(-1);
    m_mepBereich->setCurrentIndex(0);
    m_timer->setzeSekunden(0);
    m_wiederholung->setChecked(false);
    for (QCheckBox *c : m_uebernommen)
        c->setChecked(false);
    // Korrektoren zurücksetzen, Anwesenheit bleibt (gleicher Prüfungstag)
    for (PrueferEintrag &e : m_eintraege)
        e.k1 = e.k2 = false;
    if (!m_dateiAusschussName.isEmpty()) {
        m_dateiAusschussName.clear();
        fuelleAusschussAuswahl(QString());
    }
    fuellePrueferTabelle();
    m_lade = false;
    m_dateiPfad.clear();
    aktualisiere();
    setzeGeaendert(false);
    m_name->setFocus();
}

bool Hauptfenster::schreibe(const QString &pfad)
{
    const Pruefling p = sammle();
    const BesetzungsBefund b = pruefeBesetzung(p.pruefer);
    if (!b.inOrdnung()) {
        const QString text = (b.fehler + b.hinweise).join(QLatin1Char('\n'))
                             + QStringLiteral("\n\n") + tr("Trotzdem speichern?");
        if (QMessageBox::warning(this, tr("Prüfungsausschuss prüfen"), text,
                                 QMessageBox::Save | QMessageBox::Cancel)
            != QMessageBox::Save)
            return false;
    }
    QString fehler;
    if (!p.speichern(pfad, QStringLiteral(PIHKX_APP_VERSION_ANZEIGE), &fehler)) {
        QMessageBox::critical(this, tr("Nicht gespeichert"), fehler);
        return false;
    }
    m_dateiPfad = pfad;
    QSettings().setValue("ordner", QFileInfo(pfad).absolutePath());
    setzeGeaendert(false);
    statusBar()->showMessage(tr("Gespeichert: %1").arg(QDir::toNativeSeparators(pfad)), 5000);
    return true;
}

bool Hauptfenster::speichern()
{
    if (m_dateiPfad.isEmpty())
        return speichernUnter();
    return schreibe(m_dateiPfad);
}

bool Hauptfenster::speichernUnter()
{
    const QString ordner = QSettings().value("ordner", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
    const QString vorschlag = m_dateiPfad.isEmpty() ? ordner + QLatin1Char('/') + m_einstellungen.dateinamen.dateiname(sammle())
                                                    : m_dateiPfad;
    QString pfad = QFileDialog::getSaveFileName(this, tr("Prüfling speichern"), vorschlag,
                                                tr("PIHKX-Prüfling (*.json)"));
    if (pfad.isEmpty())
        return false;
    if (!pfad.endsWith(QLatin1String(".json"), Qt::CaseInsensitive))
        pfad += QStringLiteral(".json");
    return schreibe(pfad);
}

bool Hauptfenster::frageSpeichern()
{
    if (!m_geaendert)
        return true;
    const auto antwort = QMessageBox::question(this, tr("Änderungen speichern?"),
                                               tr("Die Angaben zu diesem Prüfling sind noch nicht gespeichert."),
                                               QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
                                               QMessageBox::Save);
    if (antwort == QMessageBox::Save)
        return speichern();
    return antwort == QMessageBox::Discard;
}

void Hauptfenster::setzeGeaendert(bool geaendert)
{
    m_geaendert = geaendert;
    aktualisiereTitel();
}

void Hauptfenster::aktualisiereTitel()
{
    const QString datei = m_dateiPfad.isEmpty() ? tr("Unbenannt") : QFileInfo(m_dateiPfad).fileName();
    // [*] zeigt Qt je nach System als "*" im Titel (Windows) bzw. als Punkt im
    // Schließen-Knopf (macOS), solange windowModified gesetzt ist.
    setWindowTitle(QStringLiteral("%1[*] – %2 %3")
                       .arg(datei, QStringLiteral(PIHKX_APP_NAME), QStringLiteral(PIHKX_APP_VERSION_ANZEIGE)));
    setWindowModified(m_geaendert);
}
