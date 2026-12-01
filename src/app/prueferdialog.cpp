#include "prueferdialog.h"
#include "ankreuzfeld.h"
#include <QCheckBox>
#include <QSize>
#include "regelwerk.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

using namespace pihkx;

namespace {

QString regelwerkText(const QString &id)
{
    const Regelwerk *rw = Regelwerk::finde(id.toStdString());
    return rw ? QString::fromUtf8(rw->fachrichtung.c_str()) : id;
}

} // namespace

PrueferDialog::PrueferDialog(const PrueferListe &liste, const QString &regelwerkVorauswahl, QWidget *parent)
    : QDialog(parent), m_liste(liste), m_regelwerkVorauswahl(regelwerkVorauswahl)
{
    setWindowTitle(tr("Prüfer und Ausschüsse"));
    auto *v = new QVBoxLayout(this);
    auto *tabs = new QTabWidget(this);
    tabs->addTab(baueSeitePruefer(), tr("Prüfer"));
    tabs->addTab(baueSeiteAusschuesse(), tr("Ausschüsse"));
    v->addWidget(tabs);

    auto *hinweis = new QLabel(tr("Die Prüferliste wird nur auf diesem Rechner gespeichert. "
                                  "In Prüflingsdateien stehen nur Namen und Rollen, keine Kontaktdaten."),
                               this);
    hinweis->setWordWrap(true);
    hinweis->setStyleSheet(QStringLiteral("color: gray;"));
    v->addWidget(hinweis);

    auto *knoepfe = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(knoepfe, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(knoepfe, &QDialogButtonBox::rejected, this, &QDialog::reject);
    v->addWidget(knoepfe);

    fuellePrueferListe();
    fuelleAusschussListe();
    resize(820, 560);
}

// ---------------------------------------------------------------- Prüfer

QWidget *PrueferDialog::baueSeitePruefer()
{
    auto *seite = new QWidget(this);
    auto *h = new QHBoxLayout(seite);

    auto *links = new QVBoxLayout;
    m_prueferListe = new QListWidget(seite);
    links->addWidget(m_prueferListe);
    auto *knoepfe = new QHBoxLayout;
    auto *neu = new QPushButton(tr("Neu"), seite);
    m_prueferLoeschen = new QPushButton(tr("Löschen …"), seite);
    knoepfe->addWidget(neu);
    knoepfe->addWidget(m_prueferLoeschen);
    links->addLayout(knoepfe);
    h->addLayout(links, 2);

    m_prueferFormular = new QWidget(seite);
    auto *form = new QFormLayout(m_prueferFormular);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_name = new QLineEdit(m_prueferFormular);
    m_gruppe = new QComboBox(m_prueferFormular);
    m_gruppe->addItem(tr("– nicht angegeben –"), static_cast<int>(Gruppe::Keine));
    for (Gruppe g : {Gruppe::Arbeitgeber, Gruppe::Arbeitnehmer, Gruppe::Lehrkraft})
        m_gruppe->addItem(gruppeText(g), static_cast<int>(g));
    m_telFirma = new QLineEdit(m_prueferFormular);
    m_telPrivat = new QLineEdit(m_prueferFormular);
    m_email = new QLineEdit(m_prueferFormular);
    m_bemerkung = new QPlainTextEdit(m_prueferFormular);
    m_inAusschuessen = new QLabel(m_prueferFormular);
    m_inAusschuessen->setWordWrap(true);
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Gruppe"), m_gruppe);
    form->addRow(tr("Telefon Firma"), m_telFirma);
    form->addRow(tr("Telefon privat"), m_telPrivat);
    form->addRow(tr("E-Mail"), m_email);
    form->addRow(tr("Bemerkung"), m_bemerkung);
    form->addRow(tr("Ausschüsse"), m_inAusschuessen);
    h->addWidget(m_prueferFormular, 3);

    connect(m_prueferListe, &QListWidget::currentRowChanged, this, &PrueferDialog::zeigePruefer);
    connect(neu, &QPushButton::clicked, this, &PrueferDialog::neuerPruefer);
    connect(m_prueferLoeschen, &QPushButton::clicked, this, &PrueferDialog::loeschePruefer);
    for (QLineEdit *e : {m_name, m_telFirma, m_telPrivat, m_email})
        connect(e, &QLineEdit::textEdited, this, &PrueferDialog::prueferGeaendert);
    connect(m_bemerkung, &QPlainTextEdit::textChanged, this, &PrueferDialog::prueferGeaendert);
    connect(m_gruppe, &QComboBox::activated, this, &PrueferDialog::prueferGeaendert);
    return seite;
}

QString PrueferDialog::aktuellePrueferId() const
{
    const QListWidgetItem *it = m_prueferListe->currentItem();
    return it ? it->data(Qt::UserRole).toString() : QString();
}

void PrueferDialog::fuellePrueferListe(const QString &auswahlId)
{
    m_fuelle = true;
    m_prueferListe->clear();
    int auswahl = -1;
    for (int i = 0; i < m_liste.pruefer.size(); ++i) {
        const Pruefer &p = m_liste.pruefer[i];
        auto *it = new QListWidgetItem(p.name.isEmpty() ? tr("(ohne Namen)") : p.name, m_prueferListe);
        it->setData(Qt::UserRole, p.id);
        if (p.id == auswahlId)
            auswahl = i;
    }
    m_fuelle = false;
    m_prueferListe->setCurrentRow(auswahl >= 0 ? auswahl : (m_liste.pruefer.isEmpty() ? -1 : 0));
    zeigePruefer();
}

void PrueferDialog::zeigePruefer()
{
    if (m_fuelle)
        return;
    const Pruefer *p = m_liste.findePruefer(aktuellePrueferId());
    m_prueferFormular->setEnabled(p != nullptr);
    m_prueferLoeschen->setEnabled(p != nullptr);
    m_fuelle = true;
    m_name->setText(p ? p->name : QString());
    m_gruppe->setCurrentIndex(p ? m_gruppe->findData(static_cast<int>(p->gruppe)) : 0);
    m_telFirma->setText(p ? p->telefonFirma : QString());
    m_telPrivat->setText(p ? p->telefonPrivat : QString());
    m_email->setText(p ? p->email : QString());
    m_bemerkung->setPlainText(p ? p->bemerkung : QString());
    const QStringList aus = p ? m_liste.ausschuesseMitPruefer(p->id) : QStringList();
    m_inAusschuessen->setText(aus.isEmpty() ? tr("in keinem Ausschuss") : aus.join(QStringLiteral(", ")));
    m_fuelle = false;
}

void PrueferDialog::prueferGeaendert()
{
    if (m_fuelle)
        return;
    Pruefer *p = m_liste.findePruefer(aktuellePrueferId());
    if (!p)
        return;
    p->name = m_name->text();
    p->gruppe = static_cast<Gruppe>(m_gruppe->currentData().toInt());
    p->telefonFirma = m_telFirma->text();
    p->telefonPrivat = m_telPrivat->text();
    p->email = m_email->text();
    p->bemerkung = m_bemerkung->toPlainText();
    if (auto *it = m_prueferListe->currentItem())
        it->setText(p->name.isEmpty() ? tr("(ohne Namen)") : p->name);
    m_geaendert = true;
}

void PrueferDialog::neuerPruefer()
{
    const QString id = m_liste.neuerPruefer(QString()).id;
    m_geaendert = true;
    fuellePrueferListe(id);
    m_name->setFocus();
}

void PrueferDialog::loeschePruefer()
{
    const Pruefer *p = m_liste.findePruefer(aktuellePrueferId());
    if (!p)
        return;
    QString text = tr("Prüfer „%1“ wirklich löschen?").arg(p->name);
    const QStringList aus = m_liste.ausschuesseMitPruefer(p->id);
    if (!aus.isEmpty())
        text += QLatin1Char('\n') + tr("Er wird auch aus diesen Ausschüssen entfernt: %1").arg(aus.join(QStringLiteral(", ")));
    if (QMessageBox::question(this, tr("Prüfer löschen"), text) != QMessageBox::Yes)
        return;
    const int zeile = m_prueferListe->currentRow();
    m_liste.entfernePruefer(p->id);
    m_geaendert = true;
    const QString naechste = zeile < m_liste.pruefer.size() && zeile >= 0 ? m_liste.pruefer[zeile].id
                             : m_liste.pruefer.isEmpty()                  ? QString()
                                                                          : m_liste.pruefer.last().id;
    fuellePrueferListe(naechste);
    fuelleMitglieder();
}

// ---------------------------------------------------------------- Ausschüsse

QWidget *PrueferDialog::baueSeiteAusschuesse()
{
    auto *seite = new QWidget(this);
    auto *h = new QHBoxLayout(seite);

    auto *links = new QVBoxLayout;
    m_ausschussListe = new QListWidget(seite);
    links->addWidget(m_ausschussListe);
    auto *knoepfe = new QHBoxLayout;
    auto *neu = new QPushButton(tr("Neu"), seite);
    m_ausschussLoeschen = new QPushButton(tr("Löschen …"), seite);
    knoepfe->addWidget(neu);
    knoepfe->addWidget(m_ausschussLoeschen);
    links->addLayout(knoepfe);
    h->addLayout(links, 2);

    m_ausschussFormular = new QWidget(seite);
    auto *v = new QVBoxLayout(m_ausschussFormular);
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_ausschussName = new QLineEdit(m_ausschussFormular);
    m_ausschussRegelwerk = new QComboBox(m_ausschussFormular);
    for (const auto &rw : Regelwerk::alle())
        m_ausschussRegelwerk->addItem(QString::fromUtf8(rw.fachrichtung.c_str()), QString::fromStdString(rw.id));
    form->addRow(tr("Name"), m_ausschussName);
    form->addRow(tr("Fachrichtung"), m_ausschussRegelwerk);
    v->addLayout(form);
    v->addWidget(new QLabel(tr("Mitglieder (anhaken; Reihenfolge mit den Pfeilen):"), m_ausschussFormular));
    auto *mh = new QHBoxLayout;
    m_mitglieder = new QListWidget(m_ausschussFormular);
    mh->addWidget(m_mitglieder);
    auto *pfeile = new QVBoxLayout;
    auto *hoch = new QPushButton(QStringLiteral("▲"), m_ausschussFormular);
    auto *runter = new QPushButton(QStringLiteral("▼"), m_ausschussFormular);
    hoch->setToolTip(tr("Nach oben"));
    runter->setToolTip(tr("Nach unten"));
    pfeile->addWidget(hoch);
    pfeile->addWidget(runter);
    pfeile->addStretch(1);
    mh->addLayout(pfeile);
    v->addLayout(mh);
    h->addWidget(m_ausschussFormular, 3);

    connect(m_ausschussListe, &QListWidget::currentRowChanged, this, &PrueferDialog::zeigeAusschuss);
    connect(neu, &QPushButton::clicked, this, &PrueferDialog::neuerAusschuss);
    connect(m_ausschussLoeschen, &QPushButton::clicked, this, &PrueferDialog::loescheAusschuss);
    connect(m_ausschussName, &QLineEdit::textEdited, this, &PrueferDialog::ausschussGeaendert);
    connect(m_ausschussRegelwerk, &QComboBox::activated, this, &PrueferDialog::ausschussGeaendert);
    connect(hoch, &QPushButton::clicked, this, [this] { verschiebeMitglied(-1); });
    connect(runter, &QPushButton::clicked, this, [this] { verschiebeMitglied(+1); });
    return seite;
}

QString PrueferDialog::aktuelleAusschussId() const
{
    const QListWidgetItem *it = m_ausschussListe->currentItem();
    return it ? it->data(Qt::UserRole).toString() : QString();
}

void PrueferDialog::fuelleAusschussListe(const QString &auswahlId)
{
    m_fuelle = true;
    m_ausschussListe->clear();
    int auswahl = -1;
    for (int i = 0; i < m_liste.ausschuesse.size(); ++i) {
        const Ausschuss &a = m_liste.ausschuesse[i];
        auto *it = new QListWidgetItem(QStringLiteral("%1  –  %2")
                                           .arg(a.name.isEmpty() ? tr("(ohne Namen)") : a.name,
                                                regelwerkText(a.regelwerk)),
                                       m_ausschussListe);
        it->setData(Qt::UserRole, a.id);
        if (a.id == auswahlId)
            auswahl = i;
    }
    m_fuelle = false;
    m_ausschussListe->setCurrentRow(auswahl >= 0 ? auswahl : (m_liste.ausschuesse.isEmpty() ? -1 : 0));
    zeigeAusschuss();
}

void PrueferDialog::zeigeAusschuss()
{
    if (m_fuelle)
        return;
    const Ausschuss *a = m_liste.findeAusschuss(aktuelleAusschussId());
    m_ausschussFormular->setEnabled(a != nullptr);
    m_ausschussLoeschen->setEnabled(a != nullptr);
    m_fuelle = true;
    m_ausschussName->setText(a ? a->name : QString());
    m_ausschussRegelwerk->setCurrentIndex(a ? qMax(0, m_ausschussRegelwerk->findData(a->regelwerk)) : 0);
    m_fuelle = false;
    fuelleMitglieder();
}

void PrueferDialog::ausschussGeaendert()
{
    if (m_fuelle)
        return;
    Ausschuss *a = m_liste.findeAusschuss(aktuelleAusschussId());
    if (!a)
        return;
    a->name = m_ausschussName->text();
    a->regelwerk = m_ausschussRegelwerk->currentData().toString();
    if (auto *it = m_ausschussListe->currentItem())
        it->setText(QStringLiteral("%1  –  %2")
                        .arg(a->name.isEmpty() ? tr("(ohne Namen)") : a->name, regelwerkText(a->regelwerk)));
    m_geaendert = true;
}

void PrueferDialog::fuelleMitglieder()
{
    m_fuelle = true;
    const QString auswahl = m_mitglieder->currentItem() ? m_mitglieder->currentItem()->data(Qt::UserRole).toString()
                                                        : QString();
    m_mitglieder->clear();
    const Ausschuss *a = m_liste.findeAusschuss(aktuelleAusschussId());
    if (a) {
        // erst die Mitglieder in ihrer Reihenfolge, dann alle anderen Prüfer
        auto fuege = [&](const Pruefer &p, bool mitglied) {
            // Echte QCheckBox statt ankreuzbarer Listeneinträge: Letztere zeichnet der
            // macOS-Stil im Dunkelmodus (nicht angehakt) unsichtbar.
            auto *it = new QListWidgetItem(m_mitglieder);
            it->setData(Qt::UserRole, p.id);
            auto *zeile = new QWidget;
            auto *lay = new QHBoxLayout(zeile);
            lay->setContentsMargins(4, 2, 4, 2);
            auto *box = ankreuzfeld(zeile);
            box->setChecked(mitglied);
            auto *name = new QLabel(p.name.isEmpty() ? tr("(ohne Namen)") : p.name, zeile);
            lay->addWidget(box);
            lay->addWidget(name, 1);
            // Stil erst anwenden, dann messen – sonst ist die Zeile unter Windows zu niedrig
            zeile->ensurePolished();
            box->ensurePolished();
            name->ensurePolished();
            it->setSizeHint(zeile->sizeHint().expandedTo(QSize(0, box->sizeHint().height() + 6)));
            m_mitglieder->setItemWidget(it, zeile);
            const QString id = p.id;
            connect(box, &QCheckBox::toggled, this, [this, id](bool an) {
                // Liste erst nach Rückkehr aus dem Signal neu aufbauen (die Box wird dabei gelöscht)
                QMetaObject::invokeMethod(this, [this, id, an] { mitgliedUmgeschaltet(id, an); },
                                          Qt::QueuedConnection);
            });
            if (p.id == auswahl)
                m_mitglieder->setCurrentItem(it);
        };
        for (const QString &id : a->mitglieder)
            if (const Pruefer *p = m_liste.findePruefer(id))
                fuege(*p, true);
        for (const Pruefer &p : m_liste.pruefer)
            if (!a->mitglieder.contains(p.id))
                fuege(p, false);
    }
    m_fuelle = false;
}

void PrueferDialog::mitgliedUmgeschaltet(const QString &id, bool an)
{
    Ausschuss *a = m_liste.findeAusschuss(aktuelleAusschussId());
    if (!a)
        return;
    a->mitglieder.removeAll(id);
    if (an)
        a->mitglieder.append(id);
    m_geaendert = true;
    // Auswahl auf den umgeschalteten Prüfer setzen, damit die Pfeile direkt greifen
    for (int i = 0; i < m_mitglieder->count(); ++i)
        if (m_mitglieder->item(i)->data(Qt::UserRole).toString() == id)
            m_mitglieder->setCurrentRow(i);
    fuelleMitglieder();
    zeigePruefer();   // "Ausschüsse"-Anzeige auf der Prüferseite aktualisieren
}

void PrueferDialog::verschiebeMitglied(int richtung)
{
    Ausschuss *a = m_liste.findeAusschuss(aktuelleAusschussId());
    const QListWidgetItem *it = m_mitglieder->currentItem();
    if (!a || !it)
        return;
    const int i = a->mitglieder.indexOf(it->data(Qt::UserRole).toString());
    const int j = i + richtung;
    if (i < 0 || j < 0 || j >= a->mitglieder.size())
        return;
    a->mitglieder.swapItemsAt(i, j);
    m_geaendert = true;
    fuelleMitglieder();
}

void PrueferDialog::neuerAusschuss()
{
    const QString rw = m_regelwerkVorauswahl.isEmpty() ? QString::fromStdString(Regelwerk::standard().id)
                                                       : m_regelwerkVorauswahl;
    const QString id = m_liste.neuerAusschuss(tr("Neuer Ausschuss"), rw).id;
    m_geaendert = true;
    fuelleAusschussListe(id);
    m_ausschussName->setFocus();
    m_ausschussName->selectAll();
}

void PrueferDialog::loescheAusschuss()
{
    const Ausschuss *a = m_liste.findeAusschuss(aktuelleAusschussId());
    if (!a)
        return;
    if (QMessageBox::question(this, tr("Ausschuss löschen"),
                              tr("Ausschuss „%1“ wirklich löschen? Die Prüfer bleiben erhalten.")
                                  .arg(a->name))
        != QMessageBox::Yes)
        return;
    m_liste.entferneAusschuss(a->id);
    m_geaendert = true;
    fuelleAusschussListe();
    zeigePruefer();
}

// ---------------------------------------------------------------- OK / Abbrechen

void PrueferDialog::accept()
{
    for (const Pruefer &p : m_liste.pruefer)
        if (p.name.trimmed().isEmpty()) {
            QMessageBox::warning(this, tr("Prüfer ohne Namen"),
                                 tr("Mindestens ein Prüfer hat keinen Namen. Bitte Namen eintragen oder den Eintrag löschen."));
            return;
        }
    for (const Ausschuss &a : m_liste.ausschuesse)
        if (a.name.trimmed().isEmpty()) {
            QMessageBox::warning(this, tr("Ausschuss ohne Namen"),
                                 tr("Mindestens ein Ausschuss hat keinen Namen."));
            return;
        }
    QDialog::accept();
}

void PrueferDialog::reject()
{
    if (m_geaendert
        && QMessageBox::question(this, tr("Änderungen verwerfen?"),
                                 tr("Die Änderungen an Prüfern und Ausschüssen gehen verloren."),
                                 QMessageBox::Discard | QMessageBox::Cancel)
               != QMessageBox::Discard)
        return;
    QDialog::reject();
}
