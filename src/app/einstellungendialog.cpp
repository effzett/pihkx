#include "einstellungendialog.h"
#include "hauptfenster.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QCheckBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

using namespace pihkx;

namespace {

void waehle(QComboBox *c, const QVariant &wert)
{
    const int i = c->findData(wert);
    c->setCurrentIndex(i >= 0 ? i : 0);
}

} // namespace

EinstellungenDialog::EinstellungenDialog(const Einstellungen &e, const Pruefling &beispiel, QWidget *parent)
    : QDialog(parent), m_beispiel(beispiel)
{
    setWindowTitle(tr("Einstellungen"));
    // Ohne Angaben eine Musterperson, damit die Vorschau etwas zeigt
    if (m_beispiel.name.trimmed().isEmpty())
        m_beispiel.name = tr("Max Mustermann");
    if (m_beispiel.nummer.trimmed().isEmpty())
        m_beispiel.nummer = QStringLiteral("123456789");
    if (!m_beispiel.datum.isValid())
        m_beispiel.datum = QDate::currentDate();

    auto *lay = new QVBoxLayout(this);

    // ---- Allgemein
    auto *allg = new QGroupBox(tr("Allgemein"), this);
    auto *fa = new QFormLayout(allg);
    m_start = new QComboBox(allg);
    m_start->addItem(tr("zuletzt verwendete"), QString());
    for (const Regelwerk &rw : Regelwerk::alle())
        m_start->addItem(QString::fromStdString(rw.beruf + " – " + rw.fachrichtung), QString::fromStdString(rw.id));
    m_ansicht = new QComboBox(allg);
    for (const auto &a : Hauptfenster::ansichten())
        m_ansicht->addItem(QString(a.second).remove(QLatin1Char('&')), a.first);
    fa->addRow(tr("Ansicht"), m_ansicht);
    fa->addRow(tr("Fachrichtung beim Start"), m_start);
    m_soll = new QSpinBox(allg);
    m_soll->setRange(1, 180);
    m_soll->setSuffix(tr(" min"));
    m_soll->setToolTip(tr("Präsentation höchstens 15 min, Präsentation + Fachgespräch höchstens 30 min (FIAusbV)"));
    fa->addRow(tr("Sollzeit der Zeitmessung"), m_soll);
    auto *ordnerZeile = new QHBoxLayout;
    m_ordner = new QLineEdit(allg);
    m_ordner->setPlaceholderText(QDir::toNativeSeparators(
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)));
    m_ordner->setMinimumWidth(260);
    auto *ordnerWahl = new QPushButton(tr("Wählen …"), allg);
    ordnerZeile->addWidget(m_ordner, 1);
    ordnerZeile->addWidget(ordnerWahl);
    fa->addRow(tr("Arbeitsordner"), ordnerZeile);
    m_ordnerMerken = new QCheckBox(tr("Ordner zuletzt geöffneter oder gespeicherter Dateien übernehmen"), allg);
    fa->addRow(QString(), m_ordnerMerken);
    connect(ordnerWahl, &QPushButton::clicked, this, [this] {
        const QString start = m_ordner->text().isEmpty() ? m_ordner->placeholderText() : m_ordner->text();
        const QString o = QFileDialog::getExistingDirectory(this, tr("Arbeitsordner"), QDir::fromNativeSeparators(start),
                                                            QFileDialog::ShowDirsOnly);
        if (!o.isEmpty())
            m_ordner->setText(QDir::toNativeSeparators(o));
    });
    lay->addWidget(allg);

    // ---- Dateinamen
    auto *dn = new QGroupBox(tr("Dateinamen für Prüflinge"), this);
    auto *fd = new QFormLayout(dn);
    auto *teile = new QHBoxLayout;
    for (int i = 0; i < 3; ++i) {
        m_teil[i] = new QComboBox(dn);
        m_teil[i]->addItem(tr("Name"), static_cast<int>(Dateinamensmuster::Teil::Name));
        m_teil[i]->addItem(tr("Datum"), static_cast<int>(Dateinamensmuster::Teil::Datum));
        m_teil[i]->addItem(tr("Prüflingsnummer"), static_cast<int>(Dateinamensmuster::Teil::Nummer));
        m_teil[i]->addItem(tr("(nichts)"), static_cast<int>(Dateinamensmuster::Teil::Leer));
        teile->addWidget(m_teil[i]);
    }
    fd->addRow(tr("Bestandteile"), teile);

    m_trenner = new QComboBox(dn);
    m_trenner->addItem(tr("Unterstrich  _"), QStringLiteral("_"));
    m_trenner->addItem(tr("Bindestrich  -"), QStringLiteral("-"));
    m_trenner->addItem(tr("Plus  +"), QStringLiteral("+"));
    m_trenner->addItem(tr("Punkt  ."), QStringLiteral("."));
    m_trenner->addItem(tr("Leerzeichen"), QStringLiteral(" "));
    m_trenner->addItem(tr("ohne"), QString());
    fd->addRow(tr("Trennzeichen"), m_trenner);

    m_leerzeichen = new QComboBox(dn);
    m_leerzeichen->addItem(tr("durch _ ersetzen"), QStringLiteral("_"));
    m_leerzeichen->addItem(tr("durch - ersetzen"), QStringLiteral("-"));
    m_leerzeichen->addItem(tr("durch + ersetzen"), QStringLiteral("+"));
    m_leerzeichen->addItem(tr("beibehalten"), QStringLiteral(" "));
    m_leerzeichen->addItem(tr("entfernen"), QString());
    fd->addRow(tr("Leerzeichen im Namen"), m_leerzeichen);

    m_datum = new QComboBox(dn);
    m_datum->addItem(QStringLiteral("JJJJMMTT"), static_cast<int>(Dateinamensmuster::Datumsformat::JJJJMMTT));
    m_datum->addItem(QStringLiteral("JJJJ-MM-TT"), static_cast<int>(Dateinamensmuster::Datumsformat::JJJJ_MM_TT));
    m_datum->addItem(QStringLiteral("TTMMJJJJ"), static_cast<int>(Dateinamensmuster::Datumsformat::TTMMJJJJ));
    fd->addRow(tr("Datumsformat"), m_datum);

    m_vorschau = new QLabel(dn);
    m_vorschau->setTextInteractionFlags(Qt::TextSelectableByMouse);
    fd->addRow(tr("Vorschau"), m_vorschau);
    auto *hinweis = new QLabel(tr("Zeichen, die unter Windows oder macOS in Dateinamen nicht erlaubt sind, "
                                  "werden weggelassen. Das Muster gilt für neue Dateien und für die "
                                  "Ausgabeblätter."),
                               dn);
    hinweis->setWordWrap(true);
    hinweis->setStyleSheet(QStringLiteral("color: gray;"));
    fd->addRow(hinweis);
    lay->addWidget(dn);

    // ---- Knöpfe
    auto *knoepfe = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel
                                             | QDialogButtonBox::RestoreDefaults,
                                         this);
    knoepfe->button(QDialogButtonBox::RestoreDefaults)->setText(tr("Standard"));
    connect(knoepfe, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(knoepfe, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(knoepfe->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this,
            &EinstellungenDialog::setzeStandard);
    lay->addWidget(knoepfe);

    // Werte setzen
    waehle(m_start, e.startRegelwerk);
    waehle(m_ansicht, e.ansicht);
    m_soll->setValue(e.sollzeitMinuten);
    m_ordner->setText(QDir::toNativeSeparators(e.arbeitsordner));
    m_ordnerMerken->setChecked(e.ordnerMerken);
    for (int i = 0; i < 3; ++i)
        waehle(m_teil[i], static_cast<int>(e.dateinamen.teile[i]));
    waehle(m_trenner, e.dateinamen.trenner);
    waehle(m_leerzeichen, e.dateinamen.leerzeichen);
    waehle(m_datum, static_cast<int>(e.dateinamen.datumsformat));

    for (QComboBox *c : {m_teil[0], m_teil[1], m_teil[2], m_trenner, m_leerzeichen, m_datum})
        connect(c, &QComboBox::currentIndexChanged, this, &EinstellungenDialog::aktualisiereVorschau);
    aktualisiereVorschau();
}

Einstellungen EinstellungenDialog::einstellungen() const
{
    Einstellungen e;
    e.startRegelwerk = m_start->currentData().toString();
    e.sollzeitMinuten = m_soll->value();
    e.ansicht = m_ansicht->currentData().toString();
    e.arbeitsordner = QDir::fromNativeSeparators(m_ordner->text().trimmed());
    e.ordnerMerken = m_ordnerMerken->isChecked();
    for (int i = 0; i < 3; ++i)
        e.dateinamen.teile[i] = static_cast<Dateinamensmuster::Teil>(m_teil[i]->currentData().toInt());
    e.dateinamen.trenner = m_trenner->currentData().toString();
    e.dateinamen.leerzeichen = m_leerzeichen->currentData().toString();
    e.dateinamen.datumsformat = static_cast<Dateinamensmuster::Datumsformat>(m_datum->currentData().toInt());
    return e;
}

void EinstellungenDialog::aktualisiereVorschau()
{
    m_vorschau->setText(QStringLiteral("<b>%1</b>").arg(einstellungen().dateinamen.dateiname(m_beispiel).toHtmlEscaped()));
}

void EinstellungenDialog::setzeStandard()
{
    const Einstellungen std;
    waehle(m_start, std.startRegelwerk);
    waehle(m_ansicht, std.ansicht);
    m_soll->setValue(std.sollzeitMinuten);
    m_ordner->clear();
    m_ordnerMerken->setChecked(std.ordnerMerken);
    for (int i = 0; i < 3; ++i)
        waehle(m_teil[i], static_cast<int>(std.dateinamen.teile[i]));
    waehle(m_trenner, std.dateinamen.trenner);
    waehle(m_leerzeichen, std.dateinamen.leerzeichen);
    waehle(m_datum, static_cast<int>(std.dateinamen.datumsformat));
}
