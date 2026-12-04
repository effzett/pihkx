#include "dashboardansicht.h"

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
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QToolButton>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <QCoreApplication>

using namespace pihkx;
using namespace ansicht;

namespace dashboard {

const char *const Lila = "#7d52d9";

// Farben der Balkenabschnitte (weiße Schrift darauf, hell und dunkel lesbar)
const char *const FarbeUngenuegend = "#7a2e2e";
const char *const FarbeNicht = "#b4473a";
const char *const FarbeKnapp = "#c07a2c";
const char *const FarbeBestanden = "#23704a";
const char *const FarbeBesser = "#2f9a63";

QColor abschnittFarbe(const SimZeile &z)
{
    if (!z.bestanden) {
        if (istUngenuegend(z.bereich))
            return QColor(QLatin1String(FarbeUngenuegend));
        if (!istAusreichend(z.bereich))
            return QColor(QLatin1String(FarbeNicht));
        return QColor(QLatin1String(FarbeKnapp));   // Bereich reicht, aber noch nicht bestanden
    }
    return QColor(QLatin1String(z.bereich >= 67 ? FarbeBesser : FarbeBestanden));
}

// Balken einer Simulation: Abschnitte je Zeile, Schwellen oben, Marke „aktuell“ unten
class SimBalken : public QWidget {
public:
    explicit SimBalken(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMouseTracking(true);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setFixedHeight(fontMetrics().height() * 4 + 16);
    }

    void setze(const std::vector<SimZeile> &zeilen, int aktuell, const QString &kurz, int bestandenAb)
    {
        m_zeilen = zeilen;
        m_aktuell = aktuell;
        m_kurz = kurz;
        m_bestandenAb = bestandenAb;
        update();
    }

protected:
    QRectF balken() const
    {
        const int fh = fontMetrics().height();
        return QRectF(1, fh + 6, width() - 2, fh * 2);
    }
    double xAus(double p) const
    {
        const QRectF b = balken();
        return b.left() + b.width() * p / 100.0;
    }
    int bis(size_t i) const { return i + 1 < m_zeilen.size() ? m_zeilen[i + 1].ab : 101; }

    QString text(size_t i) const
    {
        const SimZeile &z = m_zeilen[i];
        if (!z.bestanden) {
            if (!istAusreichend(z.bereich))
                return QStringLiteral("%1 %2").arg(m_kurz, notenWort(z.bereich));
            if (!istAusreichend(z.teil2))
                return QCoreApplication::translate("DashboardAnsicht", "Teil 2 %1").arg(notenWort(z.teil2));
            return QCoreApplication::translate("DashboardAnsicht", "nicht bestanden");
        }
        if (i == 0 || !m_zeilen[i - 1].bestanden)
            return QCoreApplication::translate("DashboardAnsicht", "bestanden");
        if (m_zeilen[i - 1].noteBereich() != z.noteBereich())
            return QStringLiteral("%1 %2").arg(m_kurz, notenWort(z.bereich));
        if (m_zeilen[i - 1].noteTeil2() != z.noteTeil2())
            return QCoreApplication::translate("DashboardAnsicht", "Teil 2 %1").arg(notenWort(z.teil2));
        return QCoreApplication::translate("DashboardAnsicht", "Gesamt %1").arg(notenWort(z.gesamt));
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF b = balken();
        QPainterPath form;
        form.addRoundedRect(b, 5, 5);
        p.save();
        p.setClipPath(form);
        p.fillRect(b, QColor(QLatin1String(FarbeUngenuegend)));
        QFont fett = font();
        fett.setBold(true);
        fett.setPointSizeF(fett.pointSizeF() * 0.92);
        const QFontMetrics fmF(fett);
        for (size_t i = 0; i < m_zeilen.size(); ++i) {
            const double x0 = xAus(m_zeilen[i].ab), x1 = xAus(std::min(bis(i), 100)) + (bis(i) > 100 ? 2 : 0);
            const QRectF r(x0, b.top(), x1 - x0, b.height());
            p.fillRect(r, abschnittFarbe(m_zeilen[i]));
            const QString t = text(i);
            if (fmF.horizontalAdvance(t) + 14 <= r.width()) {
                p.setFont(fett);
                p.setPen(Qt::white);
                p.drawText(r.adjusted(7, 0, -7, 0), Qt::AlignVCenter | (m_zeilen[i].bestanden ? Qt::AlignRight : Qt::AlignLeft), t);
            }
        }
        p.restore();

        // Schwellen oben; die Bestehensgrenze hat Vorrang, überlappende Zahlen entfallen
        p.setFont(fett);
        p.setPen(palette().color(QPalette::WindowText));
        std::vector<int> werte{0};
        for (const SimZeile &z : m_zeilen)
            if (z.ab > 0)
                werte.push_back(z.ab);
        std::stable_sort(werte.begin(), werte.end(),
                         [this](int a, int c) { return (a == m_bestandenAb) > (c == m_bestandenAb); });
        QList<QRectF> belegt;
        for (int w : werte) {
            const QString t = QString::number(w);
            const int br = fmF.horizontalAdvance(t);
            const double x = std::clamp(xAus(w) - br / 2.0, 0.0, double(width() - br));
            const QRectF tr(x - 2, 0, br + 4, fmF.height());
            bool frei = true;
            for (const QRectF &o : belegt)
                frei = frei && !o.intersects(tr);
            if (!frei)
                continue;
            belegt.append(tr);
            p.drawText(tr, Qt::AlignCenter, t);
        }

        // Marke „aktuell“
        if (m_aktuell >= 0) {
            const double x = xAus(m_aktuell);
            const QRectF m(x - 2.5, b.top() - 4, 5, b.height() + 8);
            p.setPen(QPen(QColor(0, 0, 0, 160), 1));
            p.setBrush(Qt::white);
            p.drawRoundedRect(m, 2, 2);
            const QString t = QCoreApplication::translate("DashboardAnsicht", "aktuell %1").arg(m_aktuell);
            QFont f = font();
            p.setFont(f);
            const int br = fontMetrics().horizontalAdvance(t);
            const double tx = std::clamp(x - br / 2.0, 0.0, double(width() - br));
            p.setPen(palette().color(QPalette::WindowText));
            p.drawText(QRectF(tx, b.bottom() + 5, br + 2, fontMetrics().height()), Qt::AlignCenter, t);
        }
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        const QRectF b = balken();
        if (m_zeilen.empty() || !b.adjusted(0, -6, 0, 6).contains(e->position())) {
            QToolTip::hideText();
            return;
        }
        const int w = std::clamp(int(std::lround((e->position().x() - b.left()) / b.width() * 100.0)), 0, 100);
        size_t i = 0;
        for (size_t k = 0; k < m_zeilen.size(); ++k)
            if (m_zeilen[k].ab <= w)
                i = k;
        const SimZeile &z = m_zeilen[i];
        const int von = z.ab, b2 = std::min(bis(i) - 1, 100);
        QToolTip::showText(e->globalPosition().toPoint(),
                           QCoreApplication::translate("DashboardAnsicht", "%1–%2: %3 %4, Teil 2 %5, %6")
                               .arg(von)
                               .arg(b2)
                               .arg(m_kurz, notenWort(z.bereich), notenWort(z.teil2),
                                    z.bestanden ? QCoreApplication::translate("DashboardAnsicht", "bestanden")
                                                : QCoreApplication::translate("DashboardAnsicht", "nicht bestanden")),
                           this);
    }

private:
    std::vector<SimZeile> m_zeilen;
    int m_aktuell = -1;
    int m_bestandenAb = -1;
    QString m_kurz;
};

} // namespace dashboard

using namespace dashboard;

namespace {

QFrame *karte(QWidget *parent, const QString &name = QStringLiteral("karte"))
{
    auto *f = new QFrame(parent);
    f->setObjectName(name);
    setzeStil(f, QStringLiteral("QFrame#%1 { background: palette(base); border: 1px solid %R%; border-radius: 10px; }")
                     .arg(name));
    return f;
}

QFrame *kachelRahmen(QWidget *parent, bool gestrichelt = false)
{
    auto *f = new QFrame(parent);
    f->setObjectName(QStringLiteral("bereich"));
    setzeStil(f, gestrichelt ? QStringLiteral("QFrame#bereich { background: transparent; border: 1px dashed %R%;"
                                              " border-radius: 8px; }")
                             : QStringLiteral("QFrame#bereich { background: %FL%; border-radius: 8px; }"));
    return f;
}

QLabel *abschnitt(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setBold(true);
    f.setPointSizeF(f.pointSizeF() * 0.88);
    f.setLetterSpacing(QFont::PercentageSpacing, 110);
    l->setFont(f);
    setzeStil(l, QStringLiteral("color: %G%; margin-top: 4px;"));
    return l;
}

QLabel *feldTitel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    setzeStil(l, QStringLiteral("color: %G%;"));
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
        h += t->rowHeight(r);
    t->setFixedHeight(h + 2 * t->frameWidth() + 2);
}

QLabel *legendenEintrag(const char *farbe, const QString &text, QWidget *parent)
{
    auto *l = new QLabel(QStringLiteral("<span style='color:%1'>■</span> %2").arg(QLatin1String(farbe), text), parent);
    return l;
}

} // namespace

DashboardAnsicht::ErgebnisKachel DashboardAnsicht::neueKachel(QWidget *parent)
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

DashboardAnsicht::DashboardAnsicht(Sitzung *sitzung, QWidget *parent) : Ansicht(sitzung, parent)
{
    auto *aussen = new QHBoxLayout(this);
    aussen->setContentsMargins(0, 0, 0, 0);
    aussen->setSpacing(14);

    // ================= linke Spalte (mit Bildlauf, falls das Fenster niedrig ist) =================
    auto *linksFlaeche = new QWidget;
    auto *links = new QVBoxLayout(linksFlaeche);
    links->setContentsMargins(0, 0, 6, 0);
    links->setSpacing(3);
    auto *rollbereich = new QScrollArea(this);
    rollbereich->setWidget(linksFlaeche);
    rollbereich->setWidgetResizable(true);
    rollbereich->setFrameShape(QFrame::NoFrame);
    rollbereich->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rollbereich->setStyleSheet(QStringLiteral("QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; }"));
    rollbereich->setMinimumWidth(310);
    aussen->addWidget(rollbereich, 10);

    links->addWidget(abschnitt(tr("PRÜFLING"), linksFlaeche));
    links->addWidget(feldTitel(tr("Name"), linksFlaeche));
    m_name = new QLineEdit(linksFlaeche);
    m_name->setPlaceholderText(tr("Name des Prüflings"));
    links->addWidget(m_name);
    auto *zeileNr = new QGridLayout;
    zeileNr->setHorizontalSpacing(8);
    zeileNr->setVerticalSpacing(3);
    zeileNr->addWidget(feldTitel(tr("Prüflingsnummer"), linksFlaeche), 0, 0);
    zeileNr->addWidget(feldTitel(tr("Prüfungsdatum"), linksFlaeche), 0, 1);
    m_nummer = new QLineEdit(linksFlaeche);
    m_datum = new QDateEdit(QDate::currentDate(), linksFlaeche);
    m_datum->setCalendarPopup(true);
    m_datum->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    zeileNr->addWidget(m_nummer, 1, 0);
    zeileNr->addWidget(m_datum, 1, 1);
    zeileNr->setColumnStretch(0, 3);
    zeileNr->setColumnStretch(1, 2);
    links->addLayout(zeileNr);
    links->addWidget(feldTitel(tr("Beruf / Ausschuss"), linksFlaeche));
    m_regelwerk = new QComboBox(linksFlaeche);
    for (const auto &rw : Regelwerk::alle())
        m_regelwerk->addItem(QString::fromStdString("FI " + rw.fachrichtung), QString::fromStdString(rw.id));
    m_regelwerk->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_regelwerk->setMinimumContentsLength(12);
    links->addWidget(m_regelwerk);
    auto *zeileA = new QHBoxLayout;
    m_ausschuss = new QComboBox(linksFlaeche);
    m_ausschuss->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_ausschuss->setMinimumContentsLength(8);
    m_wiederholung = new QCheckBox(tr("Wiederholung"), linksFlaeche);
    m_wiederholung->setToolTip(tr("Wiederholungsprüfung: Bereiche aus früherer Prüfung übernehmen (B)"));
    zeileA->addWidget(m_ausschuss, 1);
    zeileA->addWidget(m_wiederholung);
    links->addLayout(zeileA);

    links->addSpacing(6);
    links->addWidget(abschnitt(tr("PRÄSENTATION UND FACHGESPRÄCH"), linksFlaeche));
    {
        auto *k = karte(linksFlaeche);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(12, 8, 12, 8);
        auto *uhr = new PruefungsTimer(sitzung->uhr(), k, false);
        uhr->stapeln();
        v->addWidget(uhr);
        links->addWidget(k);
    }

    links->addSpacing(6);
    auto *prueferKopf = new QHBoxLayout;
    prueferKopf->addWidget(abschnitt(tr("PRÜFER"), linksFlaeche), 1);
    auto *verwalten = new QPushButton(tr("Verwalten …"), linksFlaeche);
    prueferKopf->addWidget(verwalten);
    links->addLayout(prueferKopf);
    m_prueferTabelle = neuePrueferTabelle(linksFlaeche);
    tabelleEinrichten(m_prueferTabelle);
    links->addWidget(m_prueferTabelle);
    m_besetzung = new QLabel(linksFlaeche);
    m_besetzung->setWordWrap(true);
    links->addWidget(m_besetzung);

    links->addSpacing(6);
    links->addWidget(abschnitt(tr("DATEI"), linksFlaeche));
    m_datei = new QLabel(linksFlaeche);
    m_datei->setWordWrap(true);
    m_datei->setTextInteractionFlags(Qt::TextSelectableByMouse);
    links->addWidget(m_datei);
    auto *knoepfe = new QGridLayout;
    knoepfe->setSpacing(6);
    const struct {
        QString text;
        Befehl b;
        QString tipp;
    } kn[] = {{tr("Arbeitsordner …"), Befehl::Arbeitsordner, tr("Ordner für Öffnen und Speichern wählen")},
              {tr("Speichern"), Befehl::Speichern, tr("Prüfling speichern (Strg+S)")},
              {tr("Neuer Prüfling"), Befehl::Neu, tr("Punkte, Name und Korrektoren leeren; Anwesenheit bleibt")},
              {tr("Ausgabeblatt …"), Befehl::Ausgabeblatt, tr("Ausgabeblatt im Stil der Niederschrift als PDF")}};
    for (int i = 0; i < 4; ++i) {
        auto *b = new QPushButton(kn[i].text, linksFlaeche);
        b->setToolTip(kn[i].tipp);
        if (kn[i].b == Befehl::Speichern)
            b->setDefault(true);
        const Befehl bef = kn[i].b;
        connect(b, &QPushButton::clicked, this, [this, bef] { emit befehlGewuenscht(bef); });
        knoepfe->addWidget(b, i / 2, i % 2);
    }
    links->addLayout(knoepfe);
    links->addStretch(1);

    // ================= mittlere Spalte: Bereiche =================
    auto *mitte = new QVBoxLayout;
    mitte->setSpacing(5);
    aussen->addLayout(mitte, 13);

    auto neueKachelZeile = [&](Zeile z, Sitzung::Feld f, bool mitB, bool mitMep) {
        auto *k = kachelRahmen(this);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(12, 6, 12, 6);
        v->setSpacing(4);
        auto *h = new QHBoxLayout;
        auto *texte = new QVBoxLayout;
        texte->setSpacing(0);
        m_kurz[z] = new QLabel(k);
        QFont fk = m_kurz[z]->font();
        fk.setBold(true);
        fk.setPointSizeF(fk.pointSizeF() * 1.1);
        m_kurz[z]->setFont(fk);
        m_name2[z] = new QLabel(k);
        m_name2[z]->setWordWrap(true);
        setzeStil(m_name2[z], QStringLiteral("color: %G%;"));
        texte->addWidget(m_kurz[z]);
        texte->addWidget(m_name2[z]);
        h->addLayout(texte, 1);
        if (mitMep) {
            m_mepKnopf[z] = new QToolButton(k);
            m_mepKnopf[z]->setText(tr("MEP"));
            m_mepKnopf[z]->setCheckable(true);
            setzeStil(m_mepKnopf[z], QStringLiteral("QToolButton { border: 1px solid %R%; border-radius: 6px; padding: 2px 8px;"
                                                    " color: %1; }"
                                                    "QToolButton:checked { background: %1; color: white; border-color: %1; }")
                                         .arg(QLatin1String(Lila)));
            h->addWidget(m_mepKnopf[z]);
        }
        if (mitB) {
            m_b[z] = new QCheckBox(tr("B"), k);
            h->addWidget(m_b[z]);
        }
        m_punkte[z] = zahlFeld(k);
        h->addWidget(m_punkte[z]);
        m_note[z] = new QLabel(k);
        m_note[z]->setAlignment(Qt::AlignCenter);
        m_note[z]->setMinimumWidth(108);
        m_note[z]->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        h->addWidget(m_note[z]);
        v->addLayout(h);
        if (mitMep) {
            m_mepZeile[z] = new QWidget(k);
            auto *hm = new QHBoxLayout(m_mepZeile[z]);
            hm->setContentsMargins(0, 0, 0, 0);
            auto *l = new QLabel(tr("◉ Ergänzungsprüfung"), m_mepZeile[z]);
            l->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(Lila)));
            m_mep[z] = zahlFeld(m_mepZeile[z], -1);
            m_mep[z]->setSpecialValueText(tr("offen"));
            m_mep[z]->setStyleSheet(QStringLiteral("QSpinBox { border: 2px solid %1; border-radius: 4px; }")
                                        .arg(QLatin1String(Lila)));
            m_mepGewertet[z] = new QLabel(m_mepZeile[z]);
            m_mepGewertet[z]->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(Lila)));
            hm->addWidget(l);
            hm->addWidget(m_mep[z]);
            hm->addWidget(m_mepGewertet[z]);
            hm->addStretch(1);
            v->addWidget(m_mepZeile[z]);
            connect(m_mep[z], &QSpinBox::valueChanged, this, [this](int w) {
                if (!m_fuelle)
                    m_sitzung->setzeMepPunkte(w);
            });
        }
        connect(m_punkte[z], &QSpinBox::valueChanged, this, [this, f](int w) {
            if (!m_fuelle)
                m_sitzung->setzePunkte(f, w);
        });
        mitte->addWidget(k);
    };

    mitte->addWidget(abschnitt(tr("TEIL 1"), this));
    neueKachelZeile(ZT1, Sitzung::Feld::Teil1, true, false);
    mitte->addWidget(abschnitt(tr("TEIL 2 · PROJEKT"), this));
    neueKachelZeile(ZT21a, Sitzung::Feld::Doku, false, false);
    neueKachelZeile(ZT21b, Sitzung::Feld::Praesentation, false, false);
    {
        auto *k = kachelRahmen(this, true);
        auto *h = new QHBoxLayout(k);
        h->setContentsMargins(12, 6, 12, 6);
        auto *texte = new QVBoxLayout;
        texte->setSpacing(0);
        m_projektKurz = new QLabel(k);
        QFont fk = m_projektKurz->font();
        fk.setBold(true);
        fk.setPointSizeF(fk.pointSizeF() * 1.1);
        m_projektKurz->setFont(fk);
        m_projektName = new QLabel(k);
        setzeStil(m_projektName, QStringLiteral("color: %G%;"));
        texte->addWidget(m_projektKurz);
        texte->addWidget(m_projektName);
        h->addLayout(texte, 1);
        m_bProjekt = new QCheckBox(tr("B"), k);
        h->addWidget(m_bProjekt);
        m_projektWert = new QLabel(k);
        QFont fw = m_projektWert->font();
        fw.setBold(true);
        fw.setPointSizeF(fw.pointSizeF() * 1.15);
        m_projektWert->setFont(fw);
        m_projektWert->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_projektWert->setMinimumWidth(70);
        h->addWidget(m_projektWert);
        m_projektNote = new QLabel(k);
        m_projektNote->setAlignment(Qt::AlignCenter);
        m_projektNote->setMinimumWidth(108);
        m_projektNote->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        h->addWidget(m_projektNote);
        mitte->addWidget(k);
    }
    mitte->addWidget(abschnitt(tr("TEIL 2 · SCHRIFTLICH"), this));
    neueKachelZeile(ZT22, Sitzung::Feld::Schrift1, true, true);
    neueKachelZeile(ZT23, Sitzung::Feld::Schrift2, true, true);
    neueKachelZeile(ZT24, Sitzung::Feld::Wiso, true, true);
    m_mepHinweis = new QLabel(this);
    m_mepHinweis->setWordWrap(true);
    setzeStil(m_mepHinweis, QStringLiteral("color: %G%;"));
    mitte->addWidget(m_mepHinweis);
    mitte->addSpacing(6);
    {
        auto *h = new QHBoxLayout;
        m_kTeil1 = neueKachel(this);
        m_kTeil2 = neueKachel(this);
        m_kGesamt = neueKachel(this);
        h->addWidget(m_kTeil1.rahmen, 1);
        h->addWidget(m_kTeil2.rahmen, 1);
        h->addWidget(m_kGesamt.rahmen, 1);
        mitte->addLayout(h);
    }
    mitte->addStretch(1);

    const struct {
        Zeile z;
        Mep m;
    } meps[] = {{ZT22, Mep::Schrift1}, {ZT23, Mep::Schrift2}, {ZT24, Mep::Wiso}};
    for (const auto &x : meps) {
        const Mep m = x.m;
        connect(m_mepKnopf[x.z], &QToolButton::clicked, this, [this, m](bool an) {
            if (!an)
                m_sitzung->setzeMepBereich(Mep::Keine);
            else if (!m_sitzung->setzeMepBereich(m))
                aktualisiere();
        });
    }

    // ================= rechte Spalte: Simulationen =================
    auto *rechts = new QVBoxLayout;
    rechts->setSpacing(12);
    aussen->addLayout(rechts, 13);
    auto neueSimKarte = [&](const QString &titel, QLabel *&unter, SimBalken *&balken, QTableWidget *&tab) {
        auto *k = karte(this);
        auto *v = new QVBoxLayout(k);
        v->setContentsMargins(14, 10, 14, 10);
        auto *h = new QHBoxLayout;
        auto *t = new QLabel(titel, k);
        QFont ft = t->font();
        ft.setBold(true);
        ft.setPointSizeF(ft.pointSizeF() * 1.2);
        t->setFont(ft);
        unter = new QLabel(k);
        setzeStil(unter, QStringLiteral("color: %G%;"));
        h->addWidget(t, 1);
        h->addWidget(unter);
        v->addLayout(h);
        balken = new SimBalken(k);
        v->addWidget(balken);
        tab = neueSimulationstabelle(k);
        tabelleEinrichten(tab);
        v->addWidget(tab);
        rechts->addWidget(k);
        return v;
    };
    neueSimKarte(tr("Simulation T21b"), m_simPraesUnter, m_balkenPraes, m_simPraes);
    QVBoxLayout *mepKarte = neueSimKarte(tr("Simulation MEP"), m_simMepUnter, m_balkenMep, m_simMep);
    m_simMepLeer = new QLabel(this);
    m_simMepLeer->setWordWrap(true);
    setzeStil(m_simMepLeer, QStringLiteral("color: %G%;"));
    mepKarte->addWidget(m_simMepLeer);
    auto *legende = new QHBoxLayout;
    legende->addWidget(legendenEintrag(FarbeNicht, tr("nicht bestanden"), this));
    auto *knapp = legendenEintrag(FarbeKnapp, tr("knapp"), this);
    knapp->setToolTip(tr("Der Bereich ist ausreichend, die Prüfung aber noch nicht bestanden"));
    legende->addWidget(knapp);
    legende->addWidget(legendenEintrag(FarbeBestanden, tr("bestanden"), this));
    legende->addStretch(1);
    rechts->addLayout(legende);
    auto *hilfe = new QLabel(tr("Tabellenzeile anklicken übernimmt den Wert."), this);
    setzeStil(hilfe, QStringLiteral("color: %G%;"));
    rechts->addWidget(hilfe);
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
    connect(verwalten, &QPushButton::clicked, this, &Ansicht::prueferVerwaltenGewuenscht);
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

    connect(m_sitzung, &Sitzung::regelwerkGeaendert, this, &DashboardAnsicht::aktualisiereBeschriftungen);
    connect(m_sitzung, &Sitzung::ausschussGeaendert, this, &DashboardAnsicht::baueAusschuss);
    connect(m_sitzung, &Sitzung::geaendert, this, &DashboardAnsicht::aktualisiere);

    zeigeDatei(QString(), QString());
    aktualisiereBeschriftungen();
    baueAusschuss();
    aktualisiere();
}

void DashboardAnsicht::changeEvent(QEvent *e)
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

void DashboardAnsicht::fokusAufName()
{
    m_name->setFocus();
}

void DashboardAnsicht::zeigeDatei(const QString &pfad, const QString &arbeitsordner)
{
    if (pfad.isEmpty())
        m_datei->setText(tr("noch nicht gespeichert") + QStringLiteral("<br><span style='color:gray'>")
                         + tr("Arbeitsordner: %1").arg(QDir::toNativeSeparators(arbeitsordner).toHtmlEscaped())
                         + QStringLiteral("</span>"));
    else
        m_datei->setText(QStringLiteral("<b>%1</b><br><span style='color:gray'>%2</span>")
                             .arg(QFileInfo(pfad).fileName().toHtmlEscaped(),
                                  QDir::toNativeSeparators(QFileInfo(pfad).absolutePath()).toHtmlEscaped()));
    m_datei->setToolTip(QDir::toNativeSeparators(pfad));
}

void DashboardAnsicht::aktualisiereBeschriftungen()
{
    const Regelwerk &rw = m_sitzung->regelwerk();
    auto setze = [&](Zeile z, const QString &kurz, const QString &name) {
        m_kurz[z]->setText(kurz);
        m_name2[z]->setText(name);
    };
    setze(ZT1, kurzVon(rw, Bereich::Teil1), tr("Teil 1 · %1 %").arg(rw.info(Bereich::Teil1).gewicht));
    m_kurz[ZT1]->setToolTip(QString::fromStdString(rw.info(Bereich::Teil1).name));
    setze(ZT21a, QStringLiteral("T21a"), tr("Dokumentation"));
    setze(ZT21b, QStringLiteral("T21b"), tr("Präsentation + Fachgespräch"));
    m_projektKurz->setText(kurzVon(rw, Bereich::Projekt));
    m_projektName->setText(tr("Projektarbeit · %1 %").arg(rw.info(Bereich::Projekt).gewicht));
    for (auto [z, b] : {std::pair{ZT22, Bereich::Schrift1}, std::pair{ZT23, Bereich::Schrift2}, std::pair{ZT24, Bereich::Wiso}})
        setze(z, kurzVon(rw, b), QString::fromStdString(rw.info(b).name));
    aktualisiere();
}

void DashboardAnsicht::baueAusschuss()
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

void DashboardAnsicht::aktualisiere()
{
    m_fuelle = true;
    const Sitzung &s = *m_sitzung;
    const Regelwerk &rw = s.regelwerk();
    const Eingabe &p = s.punkte();
    const Ergebnis erg = s.ergebnis();
    const Bereichswerte &w = erg.werte;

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
    auto note = [](QLabel *l, int punkte) {
        if (!l)
            return;
        l->setText(notenWort(punkte));
        l->setStyleSheet(plakette(punkte));
    };
    note(m_note[ZT1], w.teil1);
    note(m_note[ZT22], w.schrift1);
    note(m_note[ZT23], w.schrift2);
    note(m_note[ZT24], w.wiso);
    note(m_projektNote, w.projekt);
    m_projektWert->setText(QString::number(w.projekt));
    // T21a/T21b sind Teilwerte ohne eigene Note
    for (Zeile z : {ZT21a, ZT21b})
        m_note[z]->setVisible(false);

    // MEP
    const struct {
        Zeile z;
        Mep m;
        int i;
        int wert;
    } meps[] = {{ZT22, Mep::Schrift1, 0, w.schrift1}, {ZT23, Mep::Schrift2, 1, w.schrift2}, {ZT24, Mep::Wiso, 2, w.wiso}};
    for (const auto &x : meps) {
        const bool gewaehlt = s.mepBereich() == x.m;
        {
            const QSignalBlocker sperre(m_mepKnopf[x.z]);
            m_mepKnopf[x.z]->setChecked(gewaehlt);
        }
        m_mepKnopf[x.z]->setVisible(gewaehlt || erg.mepZulaessig[x.i]);
        m_mepKnopf[x.z]->setToolTip(gewaehlt ? tr("Ergänzungsprüfung zurücknehmen")
                                             : tr("Mündliche Ergänzungsprüfung in diesem Bereich"));
        m_mepZeile[x.z]->setVisible(gewaehlt);
        setzeWert(m_mep[x.z], gewaehlt && !s.mepOffen() ? p.mepPunkte : -1);
        m_mepGewertet[x.z]->setText(gewaehlt && erg.mepAngewendet ? tr("→ gewertet <b>%1</b>").arg(x.wert)
                                    : gewaehlt                    ? tr("geplant, noch nicht eingerechnet")
                                                                  : QString());
    }
    if (s.mepBereich() == Mep::Keine)
        m_mepHinweis->setText(erg.mepMoeglich() ? tr("Ergänzungsprüfung zulässig – „MEP“ im Bereich anklicken.")
                                                : tr("Keine Ergänzungsprüfung zulässig."));
    else
        m_mepHinweis->setText(QString());
    m_mepHinweis->setVisible(!m_mepHinweis->text().isEmpty());

    // übernommen
    const bool wdh = s.wiederholung();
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

    // Ergebnis
    const bool ok = erg.bestehen.bestanden();
    auto kachel = [](ErgebnisKachel &k, const QString &kopf, int punkte, const QString &unten, const char *farbeUnten,
                     const QString &flaeche) {
        k.kopf->setText(kopf);
        k.zahl->setText(QString::number(punkte));
        k.note->setText(unten);
        k.note->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(farbeUnten)));
        setzeStil(k.rahmen, QStringLiteral("QFrame#kachel { background: %1; border-radius: 10px; }").arg(flaeche));
    };
    kachel(m_kTeil1, tr("TEIL 1"), w.teil1, notenWort(w.teil1), farbe(w.teil1), QStringLiteral("%FL%"));
    kachel(m_kTeil2, tr("TEIL 2"), erg.teil2, notenWort(erg.teil2), farbe(erg.teil2), QStringLiteral("%FL%"));
    kachel(m_kGesamt, tr("GESAMT · %1").arg(notenWort(erg.gesamt)).toUpper(), erg.gesamt,
           ok ? tr("bestanden") : tr("nicht bestanden"), ok ? Gruen : Rot,
           ok ? QStringLiteral("%OK%") : QStringLiteral("%NOK%"));

    // Simulationen
    const Eingabe e = s.rechenEingabe();
    const QString kurzP = kurzVon(rw, Bereich::Projekt);
    const auto praes = s.rechner().simulierePraesentation(e);
    m_simPraesUnter->setText(tr("Präsentation + Fachgespräch"));
    m_balkenPraes->setze(praes, e.praesentation, kurzP, Rechner::bestandenAb(praes));
    fuelleSimulation(m_simPraes, praes, kurzP, e.praesentation);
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
    const bool da = simMep != Mep::Keine;
    m_balkenMep->setVisible(da);
    m_simMep->setVisible(da);
    if (!da) {
        m_simMepUnter->setText(QString());
        m_simMepLeer->setText(tr("Keine mündliche Ergänzungsprüfung zulässig."));
    } else {
        const QString kurz = kurzVon(rw, bereichVon(simMep));
        const auto mep = s.rechner().simuliereMep(e, simMep);
        const int aktuell = (!vorschau && !s.mepOffen()) ? p.mepPunkte : -1;
        m_simMepUnter->setText(vorschau ? tr("%1 – Vorschau, noch nicht gewählt").arg(kurz)
                                        : tr("Mündliche Ergänzungsprüfung %1").arg(kurz));
        m_balkenMep->setze(mep, aktuell, kurz, Rechner::bestandenAb(mep));
        fuelleSimulation(m_simMep, mep, kurz, aktuell);
        for (int r = 0; r < m_simMep->rowCount(); ++r)
            m_simMep->item(r, 0)->setData(Qt::UserRole + 1, static_cast<int>(simMep));
        anInhaltAnpassen(m_simMep);
        m_simMepLeer->setText(s.mepOffen() && !vorschau ? tr("Geplant, Punkte noch offen.") : QString());
    }
    m_simMepLeer->setVisible(!m_simMepLeer->text().isEmpty());

    setzeRollen(m_prueferTabelle, s.pruefer());
    m_besetzung->setText(besetzungsText(s.besetzung(), s.pruefer().isEmpty()));
    m_fuelle = false;
}
