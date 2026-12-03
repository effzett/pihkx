#include "hauptfenster.h"
#include "simulationsfenster.h"
#include "einstellungendialog.h"
#include "pdfausgabe.h"
#include "prueferdialog.h"
#include "standardansicht.h"
#include "tabellenansicht.h"
#include "notenskalaansicht.h"
#include "kartenansicht.h"
#include "dashboardansicht.h"
#include "bogenansicht.h"
#include "version.h"

#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

using namespace pihkx;

QList<QPair<QString, QString>> Hauptfenster::ansichten()
{
    return {{QStringLiteral("standard"), tr("&Standard")}, {QStringLiteral("tabelle"), tr("&Tabellenblatt")},
            {QStringLiteral("notenskala"), tr("&Notenskala")},
            {QStringLiteral("karten"), tr("&Karten")},
            {QStringLiteral("dashboard"), tr("&Dashboard")},
            {QStringLiteral("bogen"), tr("&Bewertungsbogen")}};
}

Hauptfenster::Hauptfenster(QWidget *parent) : QMainWindow(parent)
{
    m_sitzung = new Sitzung(this);

    auto *zentral = new QWidget(this);
    auto *aussen = new QVBoxLayout(zentral);
    m_stapel = new QStackedWidget(zentral);
    aussen->addWidget(m_stapel, 1);

    m_ansichten.insert(QStringLiteral("standard"), new StandardAnsicht(m_sitzung, m_stapel));
    m_ansichten.insert(QStringLiteral("tabelle"), new TabellenAnsicht(m_sitzung, m_stapel));
    m_ansichten.insert(QStringLiteral("notenskala"), new NotenskalaAnsicht(m_sitzung, m_stapel));
    m_ansichten.insert(QStringLiteral("karten"), new KartenAnsicht(m_sitzung, m_stapel));
    m_ansichten.insert(QStringLiteral("dashboard"), new DashboardAnsicht(m_sitzung, m_stapel));
    m_ansichten.insert(QStringLiteral("bogen"), new BogenAnsicht(m_sitzung, m_stapel));
    for (Ansicht *a : std::as_const(m_ansichten)) {
        m_stapel->addWidget(a);
        connect(a, &Ansicht::prueferVerwaltenGewuenscht, this, &Hauptfenster::prueferVerwalten);
        connect(a, &Ansicht::befehlGewuenscht, this, [this](Ansicht::Befehl b) {
            switch (b) {
            case Ansicht::Befehl::Neu: neu(false); break;
            case Ansicht::Befehl::NeuMitAnwesenheit: neu(true); break;
            case Ansicht::Befehl::Oeffnen: oeffnen(); break;
            case Ansicht::Befehl::Speichern: speichern(); break;
            case Ansicht::Befehl::Ausgabeblatt: ausgabeblatt(true); break;
            case Ansicht::Befehl::Arbeitsordner: waehleArbeitsordner(); break;
            }
        });
    }

    // Notenschlüssel wie unten auf dem IHK-Bogen, klein und in den Farben der Anzeige
    auto *schluessel = new QLabel(zentral);
    schluessel->setAlignment(Qt::AlignCenter);
    {
        QFont f = schluessel->font();
        f.setPointSizeF(f.pointSizeF() * 0.85);
        schluessel->setFont(f);
        struct Stufe { int von, bis; const char *text; const char *farbe; };
        const Stufe stufen[] = {{100, 92, "1 = sehr gut", ansicht::Gruen}, {91, 81, "2 = gut", ansicht::Gruen},
                                {80, 67, "3 = befriedigend", ansicht::Gruen}, {66, 50, "4 = ausreichend", ansicht::Gruen},
                                {49, 30, "5 = mangelhaft", ansicht::Orange}, {29, 0, "6 = ungenügend", ansicht::Rot}};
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
    m_simFenster = new SimulationsFenster(m_sitzung, this);
    baueMenue();
    connect(m_simFenster, &SimulationsFenster::sichtbarGeaendert, m_simAktion, &QAction::setChecked);

    connect(m_sitzung, &Sitzung::aenderungsStatus, this, &Hauptfenster::aktualisiereTitel);

    // ---------------- Einstellungen, Prüferliste ----------------
    QSettings st;
    m_einstellungen = Einstellungen::laden(st);
    restoreGeometry(st.value("fenster/geometrie").toByteArray());
    if (!st.contains("fenster/geometrie"))
        resize(1180, 880);
    m_sitzung->uhr()->setzeSollMinuten(m_einstellungen.sollzeitMinuten);

    m_listePfad = PrueferListe::standardPfad();
    ladePrueferListe();
    m_sitzung->setzeListe(m_liste);
    // Fachrichtung beim Start: fest eingestellt oder die zuletzt verwendete
    m_sitzung->setzeRegelwerk(!m_einstellungen.startRegelwerk.isEmpty()
                                  ? m_einstellungen.startRegelwerk
                                  : st.value("regelwerk", QString::fromLatin1(Regelwerk::StandardId)).toString());
    m_sitzung->waehleAusschuss(st.value("ausschuss").toString());
    m_sitzung->setzeGeaendert(false);

    waehleAnsicht(m_einstellungen.ansicht);
    aktualisiereTitel();
    if (st.value("simulation/offen", false).toBool())
        m_simAktion->trigger();
}

void Hauptfenster::closeEvent(QCloseEvent *event)
{
    if (!frageSpeichern()) {
        event->ignore();
        return;
    }
    QSettings st;
    st.setValue("regelwerk", m_sitzung->regelwerkId());
    st.setValue("ausschuss", m_sitzung->ausschussId());
    st.setValue("fenster/geometrie", saveGeometry());
    st.setValue("simulation/offen", m_simFenster->isVisible());
    if (m_simFenster->isVisible())
        st.setValue("simulation/geometrie", m_simFenster->saveGeometry());
    event->accept();
}

void Hauptfenster::waehleAnsicht(const QString &id)
{
    Ansicht *a = m_ansichten.value(id, m_ansichten.value(QStringLiteral("standard")));
    m_stapel->setCurrentWidget(a);
    const QString aktiv = m_ansichten.key(a);
    for (QAction *act : std::as_const(m_ansichtAktionen))
        act->setChecked(act->data().toString() == aktiv);
}

QString Hauptfenster::aktuelleAnsicht() const
{
    return m_ansichten.key(qobject_cast<Ansicht *>(m_stapel->currentWidget()));
}

// ======================================================================
// Menü

void Hauptfenster::baueMenue()
{
    QMenu *datei = menuBar()->addMenu(tr("&Datei"));
    QAction *aNeu = datei->addAction(tr("&Neuer Prüfling"), this, [this] { neu(false); });
    aNeu->setShortcut(QKeySequence::New);
    aNeu->setToolTip(tr("Punkte, Name und Korrektoren leeren; anwesende Prüfer bleiben"));
    QAction *aNeuAlles = datei->addAction(tr("Neuer Prüfling, auch &Anwesenheit zurücksetzen"), this,
                                          [this] { neu(true); });
    aNeuAlles->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    datei->setToolTipsVisible(true);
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
    datei->addAction(tr("A&rbeitsordner wählen …"), this, &Hauptfenster::waehleArbeitsordner);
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

    QMenu *ansichtMenue = menuBar()->addMenu(tr("&Ansicht"));
    auto *gruppe = new QActionGroup(this);
    for (const auto &a : ansichten()) {
        QAction *act = ansichtMenue->addAction(a.second);
        act->setCheckable(true);
        act->setData(a.first);
        gruppe->addAction(act);
        m_ansichtAktionen.append(act);
        const QString id = a.first;
        connect(act, &QAction::triggered, this, [this, id] {
            waehleAnsicht(id);
            m_einstellungen.ansicht = id;
            QSettings st;
            m_einstellungen.speichern(st);
        });
    }
    for (int i = 0; i < m_ansichtAktionen.size(); ++i)
        m_ansichtAktionen[i]->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | (Qt::Key_1 + i)));
    ansichtMenue->addSeparator();
    m_simAktion = ansichtMenue->addAction(tr("&Simulationsfenster (Ergebnisfläche, Stufen)"));
    m_simAktion->setCheckable(true);
    m_simAktion->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S));
    connect(m_simAktion, &QAction::triggered, this, [this](bool an) {
        if (an) {
            m_simFenster->show();
            m_simFenster->raise();
            m_simFenster->activateWindow();
        } else {
            m_simFenster->hide();
        }
    });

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
    const Pruefling p = m_sitzung->alsPruefling();
    const QString ordner = m_dateiPfad.isEmpty()
        ? m_einstellungen.ordner()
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
    if (m_sitzung->istGeaendert()) {
        const auto antwort = QMessageBox::question(
            this, tr("Bericht"),
            tr("Der aktuelle Prüfling ist noch nicht gespeichert und fehlt deshalb im Bericht. Jetzt speichern?"),
            QMessageBox::Save | QMessageBox::Ignore | QMessageBox::Cancel, QMessageBox::Save);
        if (antwort == QMessageBox::Cancel || (antwort == QMessageBox::Save && !speichern()))
            return;
    }
    const QString start = m_dateiPfad.isEmpty()
        ? m_einstellungen.ordner()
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
    m_einstellungen.ansicht = aktuelleAnsicht();
    EinstellungenDialog dlg(m_einstellungen, m_sitzung->alsPruefling(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_einstellungen = dlg.einstellungen();
    aktualisiereTitel();
    QSettings st;
    m_einstellungen.speichern(st);
    m_sitzung->uhr()->setzeSollMinuten(m_einstellungen.sollzeitMinuten);
    waehleAnsicht(m_einstellungen.ansicht);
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
// Prüferliste

void Hauptfenster::setzePrueferListenPfad(const QString &pfad)
{
    m_listePfad = pfad;
    ladePrueferListe();
    m_sitzung->setzeListe(m_liste);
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
    PrueferDialog dlg(m_liste, m_sitzung->regelwerkId(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_liste = dlg.liste();
    speicherePrueferListe();
    const bool geaendert = m_sitzung->istGeaendert();
    m_sitzung->setzeListe(m_liste);
    m_sitzung->setzeGeaendert(geaendert);
}

// ======================================================================
// Prüflingsdatei

bool Hauptfenster::oeffneDatei(const QString &pfad)
{
    Pruefling p;
    QString fehler;
    if (!Pruefling::laden(pfad, p, &fehler)) {
        QMessageBox::critical(this, tr("Datei nicht geöffnet"), fehler);
        return false;
    }
    m_dateiPfad = pfad;
    m_sitzung->lade(p);
    aktualisiereTitel();
    merkeOrdner(pfad);
    if (!m_sitzung->dateiAusschussName().isEmpty())
        statusBar()->showMessage(tr("Der Ausschuss „%1“ steht nicht in der Prüferliste; "
                                    "Prüfer und Rollen werden aus der Datei angezeigt.")
                                     .arg(m_sitzung->dateiAusschussName()),
                                 10000);
    return true;
}

void Hauptfenster::oeffnen()
{
    if (!frageSpeichern())
        return;
    const QString ordner = m_einstellungen.ordner();
    const QString pfad = QFileDialog::getOpenFileName(this, tr("Prüfling öffnen"), ordner,
                                                      tr("PIHKX-Prüfling (*.json)"));
    if (!pfad.isEmpty())
        oeffneDatei(pfad);
}

void Hauptfenster::neu(bool auchAnwesenheit)
{
    if (!frageSpeichern())
        return;
    m_dateiPfad.clear();
    m_sitzung->neu(auchAnwesenheit);
    aktualisiereTitel();
    if (auto *a = qobject_cast<Ansicht *>(m_stapel->currentWidget()))
        a->fokusAufName();
}

void Hauptfenster::merkeOrdner(const QString &dateiPfad)
{
    const QString ordner = QFileInfo(dateiPfad).absolutePath();
    if (!m_einstellungen.ordnerMerken || ordner == m_einstellungen.arbeitsordner)
        return;
    m_einstellungen.arbeitsordner = ordner;
    QSettings einst;
    m_einstellungen.speichern(einst);
    aktualisiereTitel();
}

void Hauptfenster::waehleArbeitsordner()
{
    const QString ordner = QFileDialog::getExistingDirectory(this, tr("Arbeitsordner"), m_einstellungen.ordner(),
                                                             QFileDialog::ShowDirsOnly);
    if (ordner.isEmpty())
        return;
    m_einstellungen.arbeitsordner = ordner;
    QSettings einst;
    m_einstellungen.speichern(einst);
    aktualisiereTitel();
    statusBar()->showMessage(tr("Arbeitsordner: %1").arg(QDir::toNativeSeparators(ordner)), 5000);
}

bool Hauptfenster::schreibe(const QString &pfad)
{
    const Pruefling p = m_sitzung->alsPruefling();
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
    merkeOrdner(pfad);
    m_sitzung->setzeGeaendert(false);
    aktualisiereTitel();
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
    const QString ordner = m_einstellungen.ordner();
    const QString vorschlag = m_dateiPfad.isEmpty()
        ? ordner + QLatin1Char('/') + m_einstellungen.dateinamen.dateiname(m_sitzung->alsPruefling())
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
    if (!m_sitzung->istGeaendert())
        return true;
    const auto antwort = QMessageBox::question(this, tr("Änderungen speichern?"),
                                               tr("Die Angaben zu diesem Prüfling sind noch nicht gespeichert."),
                                               QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
                                               QMessageBox::Save);
    if (antwort == QMessageBox::Save)
        return speichern();
    return antwort == QMessageBox::Discard;
}

void Hauptfenster::aktualisiereTitel()
{
    const QString datei = m_dateiPfad.isEmpty() ? tr("Unbenannt") : QFileInfo(m_dateiPfad).fileName();
    // [*] zeigt Qt je nach System als "*" im Titel (Windows) bzw. als Punkt im
    // Schließen-Knopf (macOS), solange windowModified gesetzt ist.
    setWindowTitle(QStringLiteral("%1[*] – %2 %3")
                       .arg(datei, QStringLiteral(PIHKX_APP_NAME), QStringLiteral(PIHKX_APP_VERSION_ANZEIGE)));
    setWindowModified(m_sitzung->istGeaendert());
    for (Ansicht *a : std::as_const(m_ansichten))
        a->zeigeDatei(m_dateiPfad, m_einstellungen.ordner());
}
