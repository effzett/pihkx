#include "simulationsfenster.h"

#include "ansicht.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QLocale>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace pihkx;

namespace {

// Farben der Kurven und Zonen (in beiden Modi lesbar, auf den Grund gemischt)
const QColor FarbeProjekt(0x7F, 0x77, 0xDD);
const QColor FarbeTeil2(0x1D, 0x9E, 0x75);
const QColor FarbeGesamt(0xD8, 0x5A, 0x30);

const int NotenGrenzen[] = {30, 50, 67, 81, 92};

QColor zonenFarbe(Zone z)
{
    switch (z) {
    case Zone::OhneMep: return QColor(0x1D, 0x9E, 0x75);
    case Zone::MitMep: return QColor(0x97, 0xC4, 0x59);
    case Zone::MepReichtNicht: return QColor(0xEF, 0x9F, 0x27);
    case Zone::AuchMitMepNicht: return QColor(0xE2, 0x4B, 0x4A);
    case Zone::MepUnzulaessig: break;
    }
    return QColor(0x88, 0x87, 0x80);
}

double zonenAnteil(Zone z)
{
    switch (z) {
    case Zone::OhneMep: return 0.55;
    case Zone::MitMep: return 0.65;
    case Zone::MepReichtNicht: return 0.45;
    case Zone::AuchMitMepNicht: return 0.45;
    case Zone::MepUnzulaessig: break;
    }
    return 0.25;
}

QColor notenFarbe(int note)
{
    switch (note) {
    case 1: return QColor(0x1D, 0x9E, 0x75);
    case 2: return QColor(0x5D, 0xCA, 0xA5);
    case 3: return QColor(0xA8, 0xD0, 0x7A);
    case 4: return QColor(0xF2, 0xB8, 0x5A);
    case 5: return QColor(0xD8, 0x5A, 0x30);
    default: break;
    }
    return QColor(0xE2, 0x4B, 0x4A);
}

int note(int punkte) { return notenZiffer(noteAusPunkten(punkte)); }

QString zahl(double x) { return QLocale(QLocale::German).toString(x, 'f', 2); }

bool istDunkel(const QPalette &pal) { return pal.color(QPalette::Window).lightness() < 128; }

// ---------------------------------------------------------------------------
// Legende im Diagramm: Kopf, Zeilen „Name  exakt →  Wert  Note“, Statuszeile
struct LegendenZeile {
    QString name;
    QString exakt;   // leer: keine exakte Angabe
    QString wert;
    QString note;    // leer: keine Note
    QColor farbe;    // ungültig: Textfarbe
};

struct Legende {
    QString kopf;
    QList<LegendenZeile> zeilen;
    QString status;
    QColor statusFarbe;
};

// zeichnet die Legende in die Ecke des Plots, die dem Cursor gegenüber liegt
void zeichneLegende(QPainter &p, const QRect &plot, const QPointF &cursor, const Legende &l, const QPalette &pal)
{
    p.save();
    QFont f = p.font();
    const QFontMetrics fm(f);
    QFont klein = f;
    klein.setPointSizeF(f.pointSizeF() * 0.85);
    const QFontMetrics fmk(klein);
    QFont fett = f;
    fett.setBold(true);
    const QFontMetrics fmf(fett);

    const int zeile = fm.height() + 3;
    int wName = fm.horizontalAdvance(l.kopf), wExakt = 0, wWert = 0, wNote = 0;
    for (const auto &z : l.zeilen) {
        wName = std::max(wName, fm.horizontalAdvance(z.name) + (z.farbe.isValid() ? 16 : 0));
        if (!z.exakt.isEmpty())
            wExakt = std::max(wExakt, fmk.horizontalAdvance(z.exakt + QStringLiteral(" →")));
        wWert = std::max(wWert, fmf.horizontalAdvance(z.wert));
        wNote = std::max(wNote, fmk.horizontalAdvance(z.note));
    }
    const QString exaktKopf = QCoreApplication::translate("SimulationsFenster", "exakt → gerundet");
    const int pad = 10, luecke = 10;
    int breite = pad + wName + luecke + wExakt + luecke + wWert + luecke + wNote + pad;
    breite = std::max(breite, pad + fm.horizontalAdvance(l.kopf) + luecke + fmk.horizontalAdvance(exaktKopf) + pad);
    const int hoehe = pad + zeile * (int(l.zeilen.size()) + 1) + (l.status.isEmpty() ? 0 : zeile + 2) + pad / 2;

    const bool links = cursor.x() > plot.center().x();
    const bool unten = cursor.y() < plot.center().y();
    const QRect box(links ? plot.left() + 10 : plot.right() - 10 - breite,
                    unten ? plot.bottom() - 10 - hoehe : plot.top() + 10, breite, hoehe);

    QColor grund = pal.color(QPalette::Base);
    grund.setAlphaF(0.94);
    p.setPen(QPen(pal.color(QPalette::Mid), 1));
    p.setBrush(grund);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.drawRoundedRect(QRectF(box).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);

    const QColor text = pal.color(QPalette::Text);
    QColor gedaempft = ansicht::mische(text, pal.color(QPalette::Base), 0.6);
    int y = box.top() + pad + fm.ascent();
    p.setFont(fett);
    p.setPen(text);
    p.drawText(box.left() + pad, y, l.kopf);
    p.setFont(klein);
    p.setPen(gedaempft);
    p.drawText(QRect(box.left(), y - fm.ascent(), box.width() - pad, fm.height()), Qt::AlignRight | Qt::AlignVCenter,
               exaktKopf);

    const int xExakt = box.left() + pad + wName + luecke;
    const int xWert = xExakt + wExakt + luecke;
    const int xNote = xWert + wWert + luecke;
    for (const auto &z : l.zeilen) {
        y += zeile;
        int xName = box.left() + pad;
        if (z.farbe.isValid()) {
            p.setPen(Qt::NoPen);
            p.setBrush(z.farbe);
            p.drawRoundedRect(QRectF(xName, y - fm.ascent() + 2, 10, 10), 2, 2);
            xName += 16;
        }
        p.setFont(f);
        p.setPen(text);
        p.drawText(xName, y, z.name);
        if (!z.exakt.isEmpty()) {
            p.setFont(klein);
            p.setPen(gedaempft);
            p.drawText(QRect(xExakt, y - fm.ascent(), wExakt, fm.height()), Qt::AlignRight | Qt::AlignVCenter,
                       z.exakt + QStringLiteral(" →"));
        }
        p.setFont(fett);
        p.setPen(text);
        p.drawText(QRect(xWert, y - fm.ascent(), wWert, fm.height()), Qt::AlignRight | Qt::AlignVCenter, z.wert);
        p.setFont(klein);
        p.setPen(gedaempft);
        p.drawText(QRect(xNote, y - fm.ascent(), wNote, fm.height()), Qt::AlignLeft | Qt::AlignVCenter, z.note);
    }
    if (!l.status.isEmpty()) {
        y += zeile + 2;
        p.setFont(fett);
        p.setPen(l.statusFarbe);
        p.drawText(box.left() + pad, y, l.status);
    }
    p.restore();
}

// Achsenbeschriftung 0..100 (x unten, y links)
void zeichneAchsen(QPainter &p, const QRect &plot, const std::function<double(int)> &x,
                   const std::function<double(int)> &y, const QString &xTitel, const QString &yTitel,
                   const QPalette &pal)
{
    p.save();
    QFont klein = p.font();
    klein.setPointSizeF(klein.pointSizeF() * 0.85);
    p.setFont(klein);
    const QFontMetrics fm(klein);
    const QColor text = ansicht::mische(pal.color(QPalette::Text), pal.color(QPalette::Base), 0.7);
    p.setPen(QPen(text, 1));
    p.setBrush(Qt::NoBrush);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.drawRect(plot.adjusted(0, 0, -1, -1));
    for (int v = 0; v <= 100; v += 10) {
        const double xv = x(v);
        p.drawLine(QPointF(xv, plot.bottom()), QPointF(xv, plot.bottom() + 4));
        p.drawText(QRectF(xv - 20, plot.bottom() + 5, 40, fm.height()), Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(v));
        const double yv = y(v);
        p.drawLine(QPointF(plot.left() - 4, yv), QPointF(plot.left(), yv));
        p.drawText(QRectF(plot.left() - 40, yv - fm.height() / 2.0, 34, fm.height()), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(v));
    }
    p.drawText(QRectF(plot.left(), plot.bottom() + 5 + fm.height(), plot.width(), fm.height()),
               Qt::AlignRight | Qt::AlignTop, xTitel);
    p.save();
    p.translate(plot.left() - 40 - fm.height(), plot.top());
    p.rotate(-90);
    p.drawText(QRectF(-plot.height(), 0, plot.height(), fm.height()), Qt::AlignRight | Qt::AlignTop, yTitel);
    p.restore();
    p.restore();
}

} // namespace

// ===========================================================================
namespace simbild {

// Ergebnisfläche: 101 × 101 Felder, Grenzlinien, Fadenkreuz, Legende
class Flaechenbild : public QWidget {
public:
    std::function<void(int, int)> gezogen;
    std::function<void()> doppelklick;

    explicit Flaechenbild(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(420, 320);
        setCursor(Qt::CrossCursor);
        setToolTip(QCoreApplication::translate("SimulationsFenster",
                                               "Klicken/Ziehen: Vorschau · Doppelklick: Werte übernehmen"));
    }

    void setzeDaten(const Flaeche *f, const QString &yTitel)
    {
        m_f = f;
        m_yTitel = yTitel;
        baueBild();
        update();
    }
    void setzeNotenFarben(bool an)
    {
        m_noten = an;
        baueBild();
        update();
    }
    void setzeCursor(int pf, int mep, const Legende &l)
    {
        m_pf = pf;
        m_mep = mep;
        m_legende = l;
        update();
    }

protected:
    void changeEvent(QEvent *e) override
    {
        if (e->type() == QEvent::PaletteChange)
            baueBild();
        QWidget::changeEvent(e);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const QRect pl = plot();
        const double zw = pl.width() / 101.0, zh = pl.height() / 101.0;
        auto X = [&](int v) { return pl.left() + v * zw; };
        auto Y = [&](int v) { return pl.bottom() + 1 - (v + 1) * zh; };   // Oberkante des Feldes
        if (m_f && !m_bild.isNull())
            p.drawImage(QRectF(pl), m_bild);
        zeichneAchsen(
            p, pl, [&](int v) { return X(v) + zw / 2; }, [&](int v) { return Y(v) + zh / 2; },
            QCoreApplication::translate("SimulationsFenster", "P+F (T21b) →"), m_yTitel, palette());
        if (!m_f)
            return;

        // Grenzlinien: MEP-Bestehensgrenze (Treppe) und „ohne MEP bestanden ab“
        p.setRenderHint(QPainter::Antialiasing, true);
        const QColor linie = palette().color(QPalette::Text);
        p.setPen(QPen(linie, 2.5, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
        QPainterPath treppe;
        bool offen = false;
        for (int x = 0; x <= 100; ++x) {
            const int m = m_f->mepAb[x];
            if (m < 0) {
                offen = false;
                continue;
            }
            const double y = Y(m) + zh;   // Unterkante des ersten bestandenen Feldes
            if (!offen)
                treppe.moveTo(X(x), y);
            else
                treppe.lineTo(X(x), y);
            treppe.lineTo(X(x + 1), y);
            offen = true;
        }
        p.drawPath(treppe);
        if (m_f->ohneMepAb >= 0)
            p.drawLine(QPointF(X(m_f->ohneMepAb), pl.top()), QPointF(X(m_f->ohneMepAb), pl.bottom()));

        // Fadenkreuz
        const QPointF c(X(m_pf) + zw / 2, Y(m_mep) + zh / 2);
        p.setPen(QPen(linie, 1, Qt::DashLine));
        p.drawLine(QPointF(c.x(), pl.top()), QPointF(c.x(), pl.bottom()));
        p.drawLine(QPointF(pl.left(), c.y()), QPointF(pl.right(), c.y()));
        p.setPen(QPen(linie, 2));
        p.setBrush(palette().color(QPalette::Base));
        p.drawEllipse(c, 6, 6);

        zeichneLegende(p, pl, c, m_legende, palette());
    }

    void mousePressEvent(QMouseEvent *e) override { melde(e->position()); }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (e->buttons() & Qt::LeftButton)
            melde(e->position());
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        melde(e->position());
        if (doppelklick)
            doppelklick();
    }

private:
    QRect plot() const
    {
        const QFontMetrics fm(font());
        const int links = 48 + fm.height(), unten = 2 * fm.height() + 10;
        return QRect(links, 8, std::max(50, width() - links - 10), std::max(50, height() - 8 - unten));
    }

    void melde(const QPointF &pos)
    {
        const QRect pl = plot();
        const int x = int(std::floor((pos.x() - pl.left()) * 101.0 / pl.width()));
        const int y = int(std::floor((pl.bottom() + 1 - pos.y()) * 101.0 / pl.height()));
        if (gezogen)
            gezogen(std::clamp(x, 0, 100), std::clamp(y, 0, 100));
    }

    void baueBild()
    {
        if (!m_f || m_f->punkte.empty()) {
            m_bild = QImage();
            return;
        }
        const QColor grund = palette().color(QPalette::Base);
        const bool dunkel = istDunkel(palette());
        m_bild = QImage(101, 101, QImage::Format_RGB32);
        for (int x = 0; x <= 100; ++x)
            for (int y = 0; y <= 100; ++y) {
                const FlaechenPunkt &fp = m_f->bei(x, y);
                QColor c;
                if (m_noten)
                    c = ansicht::mische(notenFarbe(note(fp.gesamt)), grund, dunkel ? 0.5 : 0.6);
                else
                    c = ansicht::mische(zonenFarbe(fp.zone), grund, zonenAnteil(fp.zone) * (dunkel ? 0.85 : 1.0));
                m_bild.setPixel(x, 100 - y, c.rgb());
            }
    }

    const Flaeche *m_f = nullptr;
    QImage m_bild;
    QString m_yTitel;
    bool m_noten = false;
    int m_pf = 0;
    int m_mep = 0;
    Legende m_legende;
};

// ---------------------------------------------------------------------------
// Stufendiagramm: Treppenkurven Teil 2.1, Teil 2, Gesamt über P+F
class Stufenbild : public QWidget {
public:
    std::function<void(int)> gezogen;        // P+F
    std::function<void(int)> zielGezogen;    // Zielwert (y)
    std::function<void()> doppelklick;

    explicit Stufenbild(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(420, 320);
        setCursor(Qt::CrossCursor);
        setToolTip(QCoreApplication::translate(
            "SimulationsFenster",
            "Klicken/Ziehen: P+F · links neben der Achse ziehen: Zielwert · Doppelklick: übernehmen"));
    }

    void setzeDaten(const std::vector<Stufe> *s, int bezug)
    {
        m_s = s;
        m_bezug = bezug;
        update();
    }
    void setzeCursor(int pf, int ziel, const Legende &l)
    {
        m_pf = pf;
        m_ziel = ziel;
        m_legende = l;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const QRect pl = plot();
        auto X = [&](double v) { return pl.left() + v * pl.width() / 100.0; };
        auto Y = [&](double v) { return pl.bottom() - v * pl.height() / 100.0; };
        const QColor grund = palette().color(QPalette::Base);
        const double anteil = istDunkel(palette()) ? 0.28 : 0.32;

        // Farbverlauf nach Noten (unten rot, oben grün)
        QLinearGradient g(0, pl.bottom(), 0, pl.top());
        g.setColorAt(0.00, ansicht::mische(QColor(0xE2, 0x4B, 0x4A), grund, anteil));
        g.setColorAt(0.30, ansicht::mische(QColor(0xD8, 0x5A, 0x30), grund, anteil * 0.85));
        g.setColorAt(0.50, ansicht::mische(QColor(0xEF, 0x9F, 0x27), grund, anteil * 0.8));
        g.setColorAt(0.67, ansicht::mische(QColor(0xC0, 0xDD, 0x97), grund, anteil));
        g.setColorAt(0.81, ansicht::mische(QColor(0x97, 0xC4, 0x59), grund, anteil));
        g.setColorAt(1.00, ansicht::mische(QColor(0x1D, 0x9E, 0x75), grund, anteil * 1.1));
        p.fillRect(pl, g);

        // Notengrenzen und Beschriftung rechts
        QFont klein = font();
        klein.setPointSizeF(klein.pointSizeF() * 0.85);
        const QFontMetrics fmk(klein);
        p.setFont(klein);
        const QColor text = palette().color(QPalette::Text);
        const QColor gedaempft = ansicht::mische(text, grund, 0.6);
        int unter = 0;
        for (int i = 0; i <= 5; ++i) {
            const int ober = i < 5 ? NotenGrenzen[i] : 100;
            if (i > 0) {
                p.setPen(QPen(ansicht::mische(text, grund, 0.25), 1));
                p.drawLine(QPointF(pl.left(), Y(unter)), QPointF(pl.right(), Y(unter)));
            }
            p.setPen(gedaempft);
            p.drawText(QRectF(pl.right() + 6, Y(ober), 80, Y(unter) - Y(ober)), Qt::AlignLeft | Qt::AlignVCenter,
                       QCoreApplication::translate("SimulationsFenster", "Note %1").arg(6 - i));
            unter = ober;
        }
        p.setPen(QPen(QColor(QLatin1String(ansicht::Rot)), 1, Qt::DashLine));
        p.drawLine(QPointF(pl.left(), Y(50)), QPointF(pl.right(), Y(50)));

        zeichneAchsen(
            p, pl, [&](int v) { return X(v); }, [&](int v) { return Y(v); },
            QCoreApplication::translate("SimulationsFenster", "P+F (T21b) →"),
            QCoreApplication::translate("SimulationsFenster", "Punkte/Ergebnis →"), palette());
        if (!m_s || m_s->size() != 101)
            return;

        // Kurven
        p.setRenderHint(QPainter::Antialiasing, true);
        const QColor farben[3] = {FarbeProjekt, FarbeTeil2, FarbeGesamt};
        for (int k = 0; k < 3; ++k) {
            QPainterPath pfad;
            int alt = wert(0, k);
            pfad.moveTo(X(0), Y(alt));
            for (int x = 1; x <= 100; ++x) {
                const int v = wert(x, k);
                if (v != alt) {
                    pfad.lineTo(X(x), Y(alt));
                    pfad.lineTo(X(x), Y(v));
                    alt = v;
                }
            }
            pfad.lineTo(X(100), Y(alt));
            p.setPen(QPen(farben[k], k == 2 ? 2.5 : 2));
            p.setBrush(Qt::NoBrush);
            p.drawPath(pfad);
        }

        // Ziel (y) und Cursor (x) mit Ablese-Linien
        const double gx = pl.left() - 48 - fmk.height() - 6;   // Griff links neben der Achse
        if (m_ziel >= 0) {
            p.setPen(QPen(farben[m_bezug], 1, Qt::DotLine));
            p.drawLine(QPointF(gx, Y(m_ziel)), QPointF(pl.right(), Y(m_ziel)));
        }
        const double cx = X(m_pf);
        p.setPen(QPen(text, 1));
        p.drawLine(QPointF(cx, pl.top()), QPointF(cx, pl.bottom()));
        for (int k = 0; k < 3; ++k) {
            const int v = wert(m_pf, k);
            p.setPen(QPen(farben[k], 1, Qt::DashLine));
            p.drawLine(QPointF(pl.left(), Y(v)), QPointF(cx, Y(v)));
            p.setPen(Qt::NoPen);
            p.setBrush(farben[k]);
            p.drawEllipse(QPointF(cx, Y(v)), 4, 4);
        }
        p.setBrush(palette().color(QPalette::Base));
        p.setPen(QPen(text, 1.5));
        p.drawEllipse(QPointF(cx, pl.bottom()), 6, 6);
        // Griff des Zielreglers
        const int zy = m_ziel >= 0 ? m_ziel : wert(m_pf, m_bezug);
        p.setPen(QPen(ansicht::mische(text, grund, 0.3), 3, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(gx, pl.top()), QPointF(gx, pl.bottom()));
        p.setPen(QPen(farben[m_bezug], 2));
        p.drawEllipse(QPointF(gx, Y(zy)), 6, 6);

        zeichneLegende(p, pl, QPointF(cx, Y(wert(m_pf, m_bezug))), m_legende, palette());
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        m_zieltZiel = e->position().x() < plot().left() - 40;
        melde(e->position());
    }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (e->buttons() & Qt::LeftButton)
            melde(e->position());
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        melde(e->position());
        if (!m_zieltZiel && doppelklick)
            doppelklick();
    }

private:
    QRect plot() const
    {
        const QFontMetrics fm(font());
        const int links = 48 + fm.height() + 26, unten = 2 * fm.height() + 10;
        const int rechts = fm.horizontalAdvance(QStringLiteral("Note 6")) + 14;
        return QRect(links, 8, std::max(50, width() - links - rechts), std::max(50, height() - 8 - unten));
    }
    int wert(int x, int k) const
    {
        const Stufe &s = (*m_s)[std::size_t(x)];
        return k == 0 ? s.projekt : k == 1 ? s.teil2 : s.gesamt;
    }
    void melde(const QPointF &pos)
    {
        const QRect pl = plot();
        if (m_zieltZiel) {
            if (zielGezogen)
                zielGezogen(std::clamp(int(std::lround((pl.bottom() - pos.y()) * 100.0 / pl.height())), 0, 100));
        } else if (gezogen) {
            gezogen(std::clamp(int(std::lround((pos.x() - pl.left()) * 100.0 / pl.width())), 0, 100));
        }
    }

    const std::vector<Stufe> *m_s = nullptr;
    int m_bezug = 1;
    int m_pf = 0;
    int m_ziel = -1;
    bool m_zieltZiel = false;
    Legende m_legende;
};

} // namespace simbild

// ===========================================================================
SimulationsFenster::SimulationsFenster(Sitzung *sitzung, QWidget *parent)
    : QWidget(parent, Qt::Window), m_sitzung(sitzung)
{
    setWindowTitle(tr("PIHKX – Simulation"));
    auto *v = new QVBoxLayout(this);

    // ---- Kopf: Modus und Optionen
    m_reiter = new QTabBar(this);
    m_reiter->addTab(tr("Ergebnisfläche P+F × MEP"));
    m_reiter->addTab(tr("Stufendiagramm P+F"));
    m_reiter->setDrawBase(false);
    v->addWidget(m_reiter);

    auto *optionen = new QHBoxLayout;
    m_mepAuswahlText = new QLabel(tr("MEP-Bereich:"), this);
    m_mepAuswahl = new QComboBox(this);
    m_faerbungText = new QLabel(tr("Färbung:"), this);
    m_faerbung = new QComboBox(this);
    m_faerbung->addItems({tr("Bestehen"), tr("Gesamtnote")});
    m_bezugText = new QLabel(tr("Bezugskurve:"), this);
    m_bezug = new QComboBox(this);
    m_bezug->addItems({tr("Teil 2.1 (Projekt)"), tr("Teil 2"), tr("Gesamt")});
    m_bezug->setCurrentIndex(1);
    m_einrasten = new QCheckBox(tr("Magnetisch einrasten"), this);
    m_einrasten->setChecked(true);
    optionen->addWidget(m_mepAuswahlText);
    optionen->addWidget(m_mepAuswahl);
    optionen->addSpacing(12);
    optionen->addWidget(m_faerbungText);
    optionen->addWidget(m_faerbung);
    optionen->addWidget(m_bezugText);
    optionen->addWidget(m_bezug);
    optionen->addSpacing(12);
    optionen->addWidget(m_einrasten);
    optionen->addStretch(1);
    v->addLayout(optionen);

    // ---- Grafik
    m_stapel = new QStackedWidget(this);
    m_flaechenbild = new simbild::Flaechenbild(m_stapel);
    m_stufenbild = new simbild::Stufenbild(m_stapel);
    m_stapel->addWidget(m_flaechenbild);
    m_stapel->addWidget(m_stufenbild);
    v->addWidget(m_stapel, 1);

    m_zonen = new QLabel(this);
    m_zonen->setWordWrap(true);
    v->addWidget(m_zonen);

    // ---- Regler
    auto *regler = new QHBoxLayout;
    regler->addWidget(new QLabel(tr("P+F:"), this));
    m_reglerPf = new QSlider(Qt::Horizontal, this);
    m_reglerPf->setRange(0, 100);
    regler->addWidget(m_reglerPf, 1);
    m_reglerPfWert = new QLabel(this);
    m_reglerPfWert->setMinimumWidth(fontMetrics().horizontalAdvance(QStringLiteral("100")) + 4);
    regler->addWidget(m_reglerPfWert);
    regler->addSpacing(16);
    m_regler2Text = new QLabel(this);
    regler->addWidget(m_regler2Text);
    m_regler2 = new QSlider(Qt::Horizontal, this);
    m_regler2->setRange(0, 100);
    regler->addWidget(m_regler2, 1);
    m_regler2Wert = new QLabel(this);
    m_regler2Wert->setMinimumWidth(fontMetrics().horizontalAdvance(QStringLiteral("100")) + 4);
    regler->addWidget(m_regler2Wert);
    v->addLayout(regler);

    auto *unten = new QHBoxLayout;
    m_info = new QLabel(this);
    m_info->setWordWrap(true);
    unten->addWidget(m_info, 1);
    m_uebernehmen = new QPushButton(tr("Werte übernehmen"), this);
    m_uebernehmen->setToolTip(tr("P+F (und ggf. MEP) in den Prüfling eintragen"));
    unten->addWidget(m_uebernehmen);
    v->addLayout(unten);

    // ---- Verbindungen
    connect(m_reiter, &QTabBar::currentChanged, this, [this](int i) {
        m_modus = static_cast<Modus>(i);
        QSettings().setValue("simulation/modus", i);
        aktualisiere();
    });
    connect(m_mepAuswahl, &QComboBox::activated, this, [this] {
        m_mep = static_cast<Mep>(m_mepAuswahl->currentData().toInt());
        m_flaeche = m_sitzung->rechner().flaeche(m_eingabe, m_mep);
        aktualisiere();
    });
    connect(m_faerbung, &QComboBox::currentIndexChanged, this, [this](int i) {
        m_flaechenbild->setzeNotenFarben(i == 1);
        aktualisiere();
    });
    connect(m_bezug, &QComboBox::currentIndexChanged, this, [this] {
        if (m_ziel >= 0)
            setzeZiel(m_ziel, false);
        else
            aktualisiere();
    });
    connect(m_reglerPf, &QSlider::valueChanged, this, [this](int x) {
        if (m_modus == Modus::Flaeche && !keineMepMoeglich())
            setzeFlaechenCursor(x, m_mepPunkte, false);
        else
            setzeStufenCursor(x, false);
    });
    connect(m_regler2, &QSlider::valueChanged, this, [this](int y) {
        if (m_modus == Modus::Flaeche && !keineMepMoeglich())
            setzeFlaechenCursor(m_pf, y, false);
        else
            setzeZiel(y, false);
    });
    m_flaechenbild->gezogen = [this](int x, int y) { setzeFlaechenCursor(x, y, m_einrasten->isChecked()); };
    m_flaechenbild->doppelklick = [this] { uebernehmen(); };
    m_stufenbild->gezogen = [this](int x) { setzeStufenCursor(x, m_einrasten->isChecked()); };
    m_stufenbild->zielGezogen = [this](int y) { setzeZiel(y, m_einrasten->isChecked()); };
    m_stufenbild->doppelklick = [this] { uebernehmen(); };
    connect(m_uebernehmen, &QPushButton::clicked, this, &SimulationsFenster::uebernehmen);
    connect(m_sitzung, &Sitzung::geaendert, this, &SimulationsFenster::ausSitzung);
    connect(m_sitzung, &Sitzung::regelwerkGeaendert, this, &SimulationsFenster::ausSitzung);

    QSettings st;
    const QByteArray geo = st.value("simulation/geometrie").toByteArray();
    if (geo.isEmpty() || !restoreGeometry(geo))
        resize(820, 640);
    m_reiter->setCurrentIndex(std::clamp(st.value("simulation/modus", 0).toInt(), 0, 1));
    m_modus = static_cast<Modus>(m_reiter->currentIndex());
    ausSitzung();
}

void SimulationsFenster::setzeModus(Modus m)
{
    m_reiter->setCurrentIndex(static_cast<int>(m));
}

void SimulationsFenster::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    emit sichtbarGeaendert(true);
}

void SimulationsFenster::hideEvent(QHideEvent *event)
{
    QSettings().setValue("simulation/geometrie", saveGeometry());
    QWidget::hideEvent(event);
    emit sichtbarGeaendert(false);
}

QString SimulationsFenster::bereichKurz(Mep m) const
{
    const Bereich b = static_cast<Bereich>(static_cast<int>(m) + 1);
    return QString::fromStdString(m_sitzung->regelwerk().info(b).kurz);
}

bool SimulationsFenster::keineMepMoeglich() const
{
    for (Mep m : AlleMep)
        if (!istAusreichend(Rechner::rohwert(m_eingabe, m)))
            return false;
    return true;
}

void SimulationsFenster::baueMepAuswahl()
{
    m_mepAuswahl->clear();
    int index = -1;
    for (Mep m : AlleMep) {
        const int roh = Rechner::rohwert(m_eingabe, m);
        QString text = bereichKurz(m);
        if (istAusreichend(roh))
            text += tr(" (%1 – ausreichend)").arg(roh);
        else
            text += tr(" (%1)").arg(roh);
        m_mepAuswahl->addItem(text, static_cast<int>(m));
        if (m == m_mep)
            index = m_mepAuswahl->count() - 1;
    }
    m_mepAuswahl->setCurrentIndex(std::max(index, 0));
}

// Sitzung → Fenster: neu rechnen; Cursor nur nachführen, wenn sich der Wert im Prüfling geändert hat
void SimulationsFenster::ausSitzung()
{
    const Sitzung &s = *m_sitzung;
    m_eingabe = s.rechenEingabe();

    if (m_eingabe.praesentation != m_syncPf) {
        m_syncPf = m_eingabe.praesentation;
        m_pf = m_syncPf;
        m_ziel = -1;
    }
    // MEP-Bereich: der im Prüfling gewählte, sonst der bisherige, falls möglich, sonst der erste mangelhafte
    if (s.mepBereich() != Mep::Keine && s.mepBereich() != m_syncBereich) {
        m_mep = s.mepBereich();
    } else if (istAusreichend(Rechner::rohwert(m_eingabe, m_mep))) {
        for (Mep m : AlleMep)
            if (!istAusreichend(Rechner::rohwert(m_eingabe, m))) {
                m_mep = m;
                break;
            }
    }
    m_syncBereich = s.mepBereich();
    if (s.mepBereich() != Mep::Keine && !s.mepOffen() && s.punkte().mepPunkte != m_syncMep) {
        m_syncMep = s.punkte().mepPunkte;
        m_mepPunkte = m_syncMep;
    }

    baueMepAuswahl();
    m_flaeche = s.rechner().flaeche(m_eingabe, m_mep);
    m_stufen = s.rechner().stufenPraesentation(m_eingabe);
    aktualisiere();
}

int SimulationsFenster::stufenWert(int pf) const
{
    const Stufe &s = m_stufen[std::size_t(pf)];
    switch (static_cast<Bezug>(m_bezug->currentIndex())) {
    case Bezug::Projekt: return s.projekt;
    case Bezug::Teil2: return s.teil2;
    case Bezug::Gesamt: break;
    }
    return s.gesamt;
}

void SimulationsFenster::setzeFlaechenCursor(int pf, int mep, bool rasten)
{
    pf = std::clamp(pf, 0, 100);
    mep = std::clamp(mep, 0, 100);
    if (rasten && !m_flaeche.punkte.empty()) {
        // P+F: an Stufenkanten (Beginn „ohne MEP bestanden“, Wechsel der MEP-Grenze), Abstand ≤ 2
        int best = -1;
        auto pruefe = [&](int kante) {
            if (std::abs(kante - pf) <= 2 && (best < 0 || std::abs(kante - pf) < std::abs(best - pf)))
                best = kante;
        };
        if (m_flaeche.ohneMepAb >= 0)
            pruefe(m_flaeche.ohneMepAb);
        for (int x = 1; x <= 100; ++x)
            if (m_flaeche.mepAb[x] != m_flaeche.mepAb[x - 1])
                pruefe(x);
        if (best >= 0)
            pf = best;
        // MEP: an der Bestehensgrenze, Abstand ≤ 3
        const int grenze = m_flaeche.mepAb[pf];
        if (grenze >= 0 && std::abs(grenze - mep) <= 3)
            mep = grenze;
    }
    m_pf = pf;
    m_mepPunkte = mep;
    m_ziel = -1;
    aktualisiere();
}

void SimulationsFenster::setzeStufenCursor(int pf, bool rasten)
{
    pf = std::clamp(pf, 0, 100);
    if (rasten && m_stufen.size() == 101) {
        int best = -1;
        for (int x = 1; x <= 100; ++x)
            if (stufenWert(x) != stufenWert(x - 1) && std::abs(x - pf) <= 2
                && (best < 0 || std::abs(x - pf) < std::abs(best - pf)))
                best = x;
        if (best >= 0)
            pf = best;
    }
    m_pf = pf;
    m_ziel = -1;
    aktualisiere();
}

void SimulationsFenster::setzeZiel(int ziel, bool rasten)
{
    ziel = std::clamp(ziel, 0, 100);
    if (rasten)
        for (int g : NotenGrenzen)
            if (std::abs(g - ziel) <= 2) {
                ziel = g;
                break;
            }
    m_ziel = ziel;
    // kleinstes P+F, das den Zielwert erreicht
    for (int x = 0; x <= 100; ++x)
        if (stufenWert(x) >= ziel) {
            m_pf = x;
            break;
        }
    aktualisiere();
}

void SimulationsFenster::aktualisiere()
{
    if (m_stufen.size() != 101)
        return;
    const bool flaeche = m_modus == Modus::Flaeche && !keineMepMoeglich();
    m_stapel->setCurrentIndex(flaeche ? 0 : 1);
    m_mepAuswahlText->setVisible(flaeche);
    m_mepAuswahl->setVisible(flaeche);
    m_faerbungText->setVisible(flaeche);
    m_faerbung->setVisible(flaeche);
    m_bezugText->setVisible(!flaeche);
    m_bezug->setVisible(!flaeche);
    if (flaeche)
        zeigeFlaeche();
    else
        zeigeStufen();
}

void SimulationsFenster::zeigeFlaeche()
{
    const Rechner &r = m_sitzung->rechner();
    const QString kurz = bereichKurz(m_mep);
    const FlaechenPunkt &fp = m_flaeche.bei(m_pf, m_mepPunkte);
    const bool mitMep = fp.zone == Zone::MitMep || fp.zone == Zone::MepReichtNicht;

    Eingabe s = m_eingabe;
    s.praesentation = m_pf;
    const Mep mep = mitMep ? m_mep : Mep::Keine;
    const Bereichswerte w = r.werte(s, mep, m_mepPunkte);
    const Exakt x = r.exakt(s, mep, m_mepPunkte);
    const int t2 = r.teil2(w), ge = r.gesamt(w);
    const bool bestanden = r.pruefe(w).bestanden();
    int bereichWert = w.schrift1;
    if (m_mep == Mep::Schrift2)
        bereichWert = w.schrift2;
    else if (m_mep == Mep::Wiso)
        bereichWert = w.wiso;

    Legende l;
    l.kopf = tr("P+F %1").arg(m_pf);
    l.zeilen << LegendenZeile{tr("MEP %1").arg(kurz), QString(), mitMep ? QString::number(m_mepPunkte) : tr("–"),
                              mitMep ? QString() : tr("nicht zulässig"), QColor()};
    l.zeilen << LegendenZeile{tr("Teil 2.1"), zahl(x.projekt), QString::number(w.projekt),
                              tr("N%1").arg(note(w.projekt)), FarbeProjekt};
    l.zeilen << LegendenZeile{kurz, mitMep ? zahl(x.mepBereich) : QString(), QString::number(bereichWert),
                              tr("N%1").arg(note(bereichWert)), QColor()};
    l.zeilen << LegendenZeile{tr("Teil 2"), zahl(x.teil2), QString::number(t2), tr("N%1").arg(note(t2)), FarbeTeil2};
    l.zeilen << LegendenZeile{tr("Gesamt"), zahl(x.gesamt), QString::number(ge), tr("N%1").arg(note(ge)),
                              FarbeGesamt};
    l.status = bestanden ? tr("bestanden") : tr("nicht bestanden");
    l.statusFarbe = QColor(QLatin1String(bestanden ? ansicht::Gruen : ansicht::Rot));

    m_flaechenbild->setzeDaten(&m_flaeche, tr("MEP %1 →").arg(kurz));
    m_flaechenbild->setzeCursor(m_pf, m_mepPunkte, l);

    // Regler ohne Rückkopplung
    const QSignalBlocker b1(m_reglerPf), b2(m_regler2);
    m_reglerPf->setValue(m_pf);
    m_regler2->setValue(m_mepPunkte);
    m_reglerPfWert->setText(QString::number(m_pf));
    m_regler2Text->setText(tr("MEP %1:").arg(kurz));
    m_regler2Wert->setText(QString::number(m_mepPunkte));

    QString info;
    switch (fp.zone) {
    case Zone::OhneMep: info = tr("Bei P+F %1 bestanden ohne MEP (MEP dann nicht zulässig).").arg(m_pf); break;
    case Zone::MitMep:
    case Zone::MepReichtNicht:
        info = tr("Bei P+F %1: bestanden ab <b>MEP %2</b> in %3.").arg(m_pf).arg(m_flaeche.mepAb[m_pf]).arg(kurz);
        break;
    case Zone::AuchMitMepNicht: info = tr("Bei P+F %1 auch mit MEP 100 in %2 nicht bestanden.").arg(m_pf).arg(kurz); break;
    case Zone::MepUnzulaessig:
        info = tr("MEP in %1 nicht zulässig (%2 Punkte, schon ausreichend).").arg(kurz).arg(Rechner::rohwert(m_eingabe, m_mep));
        break;
    }
    if (m_flaeche.ohneMepAb >= 0)
        info += tr(" Ohne MEP bestanden ab <b>P+F %1</b>.").arg(m_flaeche.ohneMepAb);
    else
        info += tr(" Ohne MEP ist kein Bestehen möglich.");
    m_info->setText(info);

    // Zeichenerklärung
    auto feld = [&](const QColor &c, const QString &t) {
        return QStringLiteral("<span style='color:%1'>&#9632;</span>&nbsp;%2").arg(c.name(), t);
    };
    QStringList teile;
    if (m_faerbung->currentIndex() == 1) {
        for (int n = 1; n <= 6; ++n)
            teile << feld(notenFarbe(n), tr("Note %1").arg(n));
    } else {
        teile << feld(zonenFarbe(Zone::OhneMep), tr("bestanden ohne MEP"))
              << feld(zonenFarbe(Zone::MitMep), tr("bestanden mit MEP"))
              << feld(zonenFarbe(Zone::MepReichtNicht), tr("MEP-Punkte reichen nicht"))
              << feld(zonenFarbe(Zone::AuchMitMepNicht), tr("auch mit MEP 100 nicht"));
        if (istAusreichend(Rechner::rohwert(m_eingabe, m_mep)))
            teile << feld(zonenFarbe(Zone::MepUnzulaessig), tr("MEP nicht zulässig"));
    }
    teile << tr("Linien: Bestehensgrenzen");
    m_zonen->setText(teile.join(QStringLiteral(" &nbsp;&nbsp; ")));
}

void SimulationsFenster::zeigeStufen()
{
    const Stufe &st = m_stufen[std::size_t(m_pf)];
    const int bezug = m_bezug->currentIndex();
    const QString bezugName = m_bezug->currentText();

    Legende l;
    l.kopf = tr("P+F %1").arg(m_pf);
    l.zeilen << LegendenZeile{tr("Teil 2.1"), zahl(st.projektExakt), QString::number(st.projekt),
                              tr("N%1").arg(note(st.projekt)), FarbeProjekt};
    l.zeilen << LegendenZeile{tr("Teil 2"), zahl(st.teil2Exakt), QString::number(st.teil2),
                              tr("N%1").arg(note(st.teil2)), FarbeTeil2};
    l.zeilen << LegendenZeile{tr("Gesamt"), zahl(st.gesamtExakt), QString::number(st.gesamt),
                              tr("N%1").arg(note(st.gesamt)), FarbeGesamt};
    l.status = st.bestanden ? tr("bestanden") : tr("nicht bestanden");
    l.statusFarbe = QColor(QLatin1String(st.bestanden ? ansicht::Gruen : ansicht::Rot));

    m_stufenbild->setzeDaten(&m_stufen, bezug);
    m_stufenbild->setzeCursor(m_pf, m_ziel, l);

    const int zielAnzeige = m_ziel >= 0 ? m_ziel : stufenWert(m_pf);
    const QSignalBlocker b1(m_reglerPf), b2(m_regler2);
    m_reglerPf->setValue(m_pf);
    m_regler2->setValue(zielAnzeige);
    m_reglerPfWert->setText(QString::number(m_pf));
    m_regler2Text->setText(tr("Ziel %1:").arg(bezugName));
    m_regler2Wert->setText(QString::number(zielAnzeige));

    QString info;
    if (keineMepMoeglich() && m_modus == Modus::Flaeche)
        info = tr("Keine MEP möglich (alle schriftlichen Bereiche ausreichend) – Stufendiagramm. ");
    if (m_ziel >= 0) {
        if (stufenWert(100) >= m_ziel)
            info += tr("%1 ≥ %2 (Note %3) ab <b>P+F %4</b>.").arg(bezugName).arg(m_ziel).arg(note(m_ziel)).arg(m_pf);
        else
            info += tr("%1 ≥ %2 ist mit P+F 100 nicht erreichbar (höchstens %3).")
                        .arg(bezugName)
                        .arg(m_ziel)
                        .arg(stufenWert(100));
    } else {
        int ab = -1;
        for (const Stufe &s : m_stufen)
            if (s.bestanden) {
                ab = s.praesentation;
                break;
            }
        info += ab >= 0 ? tr("Bestanden ab <b>P+F %1</b> (übrige Punkte unverändert).").arg(ab)
                        : tr("Mit den übrigen Punkten ist kein Bestehen möglich.");
    }
    m_info->setText(info);

    auto feld = [&](const QColor &c, const QString &t) {
        return QStringLiteral("<span style='color:%1'>&#9632;</span>&nbsp;%2").arg(c.name(), t);
    };
    m_zonen->setText(QStringList{feld(FarbeProjekt, tr("Teil 2.1 (Projekt)")), feld(FarbeTeil2, tr("Teil 2")),
                                 feld(FarbeGesamt, tr("Gesamt")),
                                 tr("<span style='color:%1'>- - -</span> Bestehensgrenze 50").arg(QLatin1String(ansicht::Rot))}
                         .join(QStringLiteral(" &nbsp;&nbsp; ")));
}

void SimulationsFenster::uebernehmen()
{
    const bool flaeche = m_modus == Modus::Flaeche && !keineMepMoeglich();
    const int pf = m_pf, mepPunkte = m_mepPunkte;
    const Mep mep = m_mep;
    bool mitMep = false;
    if (flaeche) {
        const Zone z = m_flaeche.bei(pf, mepPunkte).zone;
        mitMep = z == Zone::MitMep || z == Zone::MepReichtNicht;
    }
    m_sitzung->setzePunkte(Sitzung::Feld::Praesentation, pf);
    if (mitMep && m_sitzung->setzeMepBereich(mep))
        m_sitzung->setzeMepPunkte(mepPunkte);
}
