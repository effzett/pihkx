#include "ansicht.h"

#include "ankreuzfeld.h"

#include <QApplication>
#include <QGuiApplication>
#include <QPalette>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>

using namespace pihkx;

namespace ansicht {

const char *farbe(int punkte)
{
    if (istUngenuegend(punkte))
        return Rot;
    if (!istAusreichend(punkte))
        return Orange;
    return Gruen;
}

// Gedämpfte Farben aus der aktuellen Palette (hell und dunkel lesbar). Stile mit Platzhaltern
// %G% (gedämpfte Schrift), %R% (Rahmen), %D% (abgeschaltet) werden in der Eigenschaft
// „stilVorlage“ gemerkt und bei jedem Wechsel der Palette (Hell/Dunkel) neu eingesetzt.
QColor mische(const QColor &a, const QColor &b, double anteilA)
{
    return QColor::fromRgbF(a.redF() * anteilA + b.redF() * (1 - anteilA),
                            a.greenF() * anteilA + b.greenF() * (1 - anteilA),
                            a.blueF() * anteilA + b.blueF() * (1 - anteilA));
}

void wendeStilAn(QWidget *w)
{
    const QString vorlage = w->property("stilVorlage").toString();
    if (vorlage.isEmpty())
        return;
    const QPalette pal = QGuiApplication::palette();
    const QColor text = pal.color(QPalette::WindowText), grund = pal.color(QPalette::Window);
    QString stil = vorlage;
    stil.replace(QLatin1String("%G%"), mische(text, grund, 0.62).name());
    stil.replace(QLatin1String("%R%"), mische(text, grund, 0.30).name());
    stil.replace(QLatin1String("%D%"), mische(text, grund, 0.40).name());
    stil.replace(QLatin1String("%OK%"), mische(QColor(QLatin1String(Gruen)), grund, 0.16).name());
    stil.replace(QLatin1String("%NOK%"), mische(QColor(QLatin1String(Rot)), grund, 0.16).name());
    stil.replace(QLatin1String("%FL%"), mische(text, grund, 0.06).name());
    // Akzentfarbe (Dunkelblau wie auf dem IHK-Bogen, im Dunkelmodus aufgehellt)
    stil.replace(QLatin1String("%AK%"), QLatin1String(grund.lightness() < 128 ? "#8db4f0" : "#0b3a7a"));
    w->setStyleSheet(stil);
}

void setzeStil(QWidget *w, const QString &vorlage)
{
    w->setProperty("stilVorlage", vorlage);
    wendeStilAn(w);
}

void wendeStileAn(QWidget *wurzel)
{
    wendeStilAn(wurzel);
    for (QWidget *w : wurzel->findChildren<QWidget *>())
        wendeStilAn(w);
}

QString plakette(int punkte)
{
    const char *hg = istUngenuegend(punkte) ? "#f8d3d3" : !istAusreichend(punkte) ? "#fbe3c2" : "#d5f0de";
    const char *vg = istUngenuegend(punkte) ? "#9b1c1c" : !istAusreichend(punkte) ? "#8a4b00" : "#17633a";
    return QStringLiteral("QLabel { background: %1; color: %2; border-radius: 9px; padding: 2px 10px; font-weight: bold; }")
        .arg(QLatin1String(hg), QLatin1String(vg));
}

QString notenWort(int punkte)
{
    return QString::fromUtf8(notenText(noteAusPunkten(punkte)));
}

QString punkteText(int punkte)
{
    return QStringLiteral("<span style='color:%1'><b>%2</b> %3</span>")
        .arg(QLatin1String(farbe(punkte)))
        .arg(punkte)
        .arg(notenWort(punkte));
}

QString regelText(bool ok, const QString &text)
{
    return QStringLiteral("<span style='color:%1'>%2 %3</span>")
        .arg(QLatin1String(ok ? Gruen : Rot), ok ? QStringLiteral("✓") : QStringLiteral("✗"), text);
}

QString besetzungsText(const BesetzungsBefund &b, bool leer)
{
    QStringList zeilen;
    for (const QString &f : b.fehler)
        zeilen << QStringLiteral("<span style='color:%1'>✗ %2</span>").arg(QLatin1String(Rot), f.toHtmlEscaped());
    for (const QString &h : b.hinweise)
        zeilen << QStringLiteral("<span style='color:%1'>! %2</span>").arg(QLatin1String(Orange), h.toHtmlEscaped());
    if (zeilen.isEmpty() && !leer)
        zeilen << QStringLiteral("<span style='color:%1'>✓ %2</span>")
                      .arg(QLatin1String(Gruen), QApplication::translate("Ansicht", "Besetzung in Ordnung"));
    return zeilen.join(QStringLiteral("<br>"));
}

QTableWidget *neueSimulationstabelle(QWidget *parent)
{
    auto *tab = new QTableWidget(0, 5, parent);
    tab->verticalHeader()->setVisible(false);
    tab->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tab->setSelectionMode(QAbstractItemView::NoSelection);
    tab->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tab->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tab->setToolTip(QApplication::translate("Ansicht", "Zeile anklicken, um den Punktwert zu übernehmen"));
    return tab;
}

void fuelleSimulation(QTableWidget *tabelle, const std::vector<SimZeile> &zeilen, const QString &bereichKurz,
                      int aktuell)
{
    const auto tr = [](const char *t) { return QApplication::translate("Ansicht", t); };
    tabelle->setHorizontalHeaderLabels(
        {tr("ab"), bereichKurz.isEmpty() ? tr("Bereich") : bereichKurz, tr("Teil 2"), tr("Gesamt"), tr("Status")});
    tabelle->setRowCount(static_cast<int>(zeilen.size()));
    const QColor gruen(31, 157, 85, 40);
    const QColor gelb(240, 200, 60, 70);
    for (int r = 0; r < static_cast<int>(zeilen.size()); ++r) {
        const SimZeile &z = zeilen[static_cast<size_t>(r)];
        const bool istAktuell = aktuell >= 0 && aktuell >= z.ab
                                && (r + 1 >= static_cast<int>(zeilen.size())
                                    || aktuell < zeilen[static_cast<size_t>(r + 1)].ab);
        auto *ab = new QTableWidgetItem(QString::number(z.ab));
        ab->setData(Qt::UserRole, z.ab);
        ab->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QFont f = ab->font();
        f.setBold(true);
        ab->setFont(f);
        auto note = [](int p) {
            auto *it = new QTableWidgetItem(notenWort(p));
            it->setForeground(QColor(QLatin1String(farbe(p))));
            return it;
        };
        QString st = z.bestanden ? tr("✓ bestanden") : tr("✗");
        if (istAktuell)
            st += QStringLiteral("  ◂");
        auto *status = new QTableWidgetItem(st);
        status->setForeground(QColor(QLatin1String(z.bestanden ? Gruen : Rot)));
        tabelle->setItem(r, 0, ab);
        tabelle->setItem(r, 1, note(z.bereich));
        tabelle->setItem(r, 2, note(z.teil2));
        tabelle->setItem(r, 3, note(z.gesamt));
        tabelle->setItem(r, 4, status);
        if (istAktuell || z.bestanden)
            for (int c = 0; c < 5; ++c)
                tabelle->item(r, c)->setBackground(istAktuell ? gelb : gruen);
    }
}

QTableWidget *neuePrueferTabelle(QWidget *parent)
{
    const auto tr = [](const char *t) { return QApplication::translate("Ansicht", t); };
    auto *t = new QTableWidget(0, 4, parent);
    t->setHorizontalHeaderLabels({tr("Prüfer"), tr("K1"), tr("K2"), tr("anwesend")});
    t->verticalHeader()->setVisible(false);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    t->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    return t;
}

namespace {
QCheckBox *rollenFeld(QTableWidget *t, int r, int c)
{
    QWidget *w = t->cellWidget(r, c);
    return w ? w->findChild<QCheckBox *>() : nullptr;
}
} // namespace

void baueRollen(QTableWidget *tabelle, Sitzung *sitzung)
{
    const auto &pruefer = sitzung->pruefer();
    tabelle->clearContents();
    tabelle->setRowCount(static_cast<int>(pruefer.size()));
    int zeilenHoehe = 0;
    int zellenBreite = 0;
    for (int r = 0; r < pruefer.size(); ++r) {
        const PrueferEintrag &e = pruefer[r];
        auto *name = new QTableWidgetItem(e.name);
        name->setFlags(Qt::ItemIsEnabled);
        if (!sitzung->liste().findePruefer(e.id))
            name->setToolTip(QApplication::translate("Ansicht", "Nicht (mehr) in der Prüferliste"));
        tabelle->setItem(r, 0, name);
        // Echte QCheckBox-Widgets statt ankreuzbarer Tabelleneinträge: Letztere
        // zeichnet der macOS-Stil im Dunkelmodus praktisch unsichtbar.
        const bool werte[3] = {e.k1, e.k2, e.anwesend};
        const Sitzung::Rolle rollen[3] = {Sitzung::Rolle::Erstkorrektur, Sitzung::Rolle::Zweitkorrektur,
                                          Sitzung::Rolle::Anwesend};
        for (int c = 0; c < 3; ++c) {
            auto *zelle = new QWidget;
            auto *lay = new QHBoxLayout(zelle);
            lay->setContentsMargins(2, 2, 2, 2);
            lay->setAlignment(Qt::AlignCenter);
            auto *box = ankreuzfeld(zelle);
            box->setChecked(werte[c]);
            lay->addWidget(box);
            const Sitzung::Rolle rolle = rollen[c];
            QObject::connect(box, &QCheckBox::toggled, sitzung,
                             [sitzung, r, rolle](bool an) { sitzung->setzeRolle(r, rolle, an); });
            tabelle->setCellWidget(r, c + 1, zelle);
            zelle->ensurePolished();
            box->ensurePolished();
            zeilenHoehe = qMax(zeilenHoehe, zelle->sizeHint().height() + 2);
            zellenBreite = qMax(zellenBreite, zelle->sizeHint().width() + 8);
        }
    }
    // Alle Zeilen gleich hoch: Text oder Ankreuzfeld, je nachdem was höher ist
    // (der Windows-11-Stil zeichnet die Kästchen größer als die Standardzeile)
    zeilenHoehe = qMax(zeilenHoehe, tabelle->fontMetrics().height() + 10);
    tabelle->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    tabelle->verticalHeader()->setDefaultSectionSize(zeilenHoehe);
    for (int r = 0; r < tabelle->rowCount(); ++r)
        tabelle->setRowHeight(r, zeilenHoehe);
    tabelle->scrollToTop();
    // Spalten mindestens so breit wie das Ankreuzfeld („an Inhalt anpassen“
    // berücksichtigt nur die Überschrift, nicht die Zell-Widgets)
    QHeaderView *kopf = tabelle->horizontalHeader();
    for (int c = 1; c <= 3; ++c) {
        kopf->setSectionResizeMode(c, QHeaderView::Fixed);
        const QString titel = tabelle->horizontalHeaderItem(c) ? tabelle->horizontalHeaderItem(c)->text() : QString();
        kopf->resizeSection(c, qMax(zellenBreite, kopf->fontMetrics().horizontalAdvance(titel) + 24));
    }
}

void setzeRollen(QTableWidget *tabelle, const QList<PrueferEintrag> &pruefer)
{
    for (int r = 0; r < qMin(tabelle->rowCount(), static_cast<int>(pruefer.size())); ++r) {
        const bool werte[3] = {pruefer[r].k1, pruefer[r].k2, pruefer[r].anwesend};
        for (int c = 0; c < 3; ++c)
            if (QCheckBox *b = rollenFeld(tabelle, r, c + 1); b && b->isChecked() != werte[c]) {
                const QSignalBlocker sperre(b);
                b->setChecked(werte[c]);
            }
    }
}

bool waehleAusschuss(QWidget *eltern, pihkx::Sitzung *sitzung, const QString &id)
{
    if (sitzung->verwirftDateiRollen(id)) {
        QString ziel;
        for (const auto &a : sitzung->ausschussAuswahl())
            if (a.first == id)
                ziel = a.second;
        QMessageBox box(QMessageBox::Question, QObject::tr("Ausschuss wechseln"),
                        QObject::tr("Die Rollen aus der Datei (Ausschuss „%1“) lassen sich nicht auf „%2“ "
                                    "übertragen, weil die beteiligten Prüfer dort nicht eingetragen sind.")
                            .arg(sitzung->dateiAusschussName(), ziel),
                        QMessageBox::NoButton, eltern);
        box.setInformativeText(QObject::tr("Über die Auswahl „%1 (nur in der Datei)“ lassen sie sich "
                                           "wiederherstellen. Gespeichert wird die gerade gewählte Besetzung.")
                                   .arg(sitzung->dateiAusschussName()));
        QPushButton *wechseln = box.addButton(QObject::tr("Wechseln"), QMessageBox::AcceptRole);
        QPushButton *abbrechen = box.addButton(QMessageBox::Cancel);
        box.setDefaultButton(abbrechen);
        box.exec();
        if (box.clickedButton() != wechseln)
            return false;
    }
    sitzung->waehleAusschuss(id);
    return true;
}

} // namespace ansicht
