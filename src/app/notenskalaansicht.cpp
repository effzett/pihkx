#include "notenskalaansicht.h"

#include "pruefungstimer.h"

#include <QButtonGroup>
#include <QCoreApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace pihkx;
using namespace ansicht;

namespace notenskala {

const char *const Lila = "#7d52d9";

// Bänder des Notenschlüssels: hell, damit dunkle Schrift darauf in Hell und Dunkel lesbar bleibt
struct Band {
    int von, bis;
    const char *farbe;
};
const Band Baender[] = {{0, 29, "#e9b3ad"},  {30, 49, "#f2d3a6"},  {50, 66, "#cfe8c4"},
                        {67, 80, "#a9d79e"}, {81, 91, "#7fc08a"}, {92, 100, "#4c9f6a"}};

QColor bandFarbe(int punkte)
{
    for (const Band &b : Baender)
        if (punkte >= b.von && punkte <= b.bis)
            return QColor(QLatin1String(b.farbe));
    return QColor(QLatin1String(Baender[0].farbe));
}

// dunkle Schriftfarbe zur Note (auf den hellen Bändern lesbar)
QColor dunkel(int punkte)
{
    if (istUngenuegend(punkte))
        return QColor(0x9b, 0x1c, 0x1c);
    if (!istAusreichend(punkte))
        return QColor(0x8a, 0x4b, 0x00);
    return QColor(0x17, 0x63, 0x3a);
}

// gemeinsame Geometrie für Band und Achse: links/rechts etwas Rand für die Marke
constexpr int Rand = 6;

double xAus(const QRect &r, double punkte)
{
    return r.left() + Rand + (r.width() - 2 * Rand) * punkte / 100.0;
}

// Notenband 0–100 mit Marke beim Wert, optional zweite (graue) Marke beim Wert ohne MEP
class Notenband : public QWidget {
public:
    explicit Notenband(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumWidth(220);
        setMinimumHeight(fontMetrics().height() + 14);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setze(int wert, const QString &text, int roh = -1, bool mep = false)
    {
        m_wert = wert;
        m_text = text;
        m_roh = roh;
        m_mep = mep;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const int h = fontMetrics().height() + 4;
        const QRect r = rect();
        const int y = (height() - h) / 2;
        // Bänder
        QPainterPath form;
        form.addRoundedRect(QRectF(xAus(r, 0), y, xAus(r, 100) - xAus(r, 0), h), h / 2.0, h / 2.0);
        p.save();
        p.setClipPath(form);
        for (const Band &b : Baender) {
            const double x0 = xAus(r, b.von), x1 = b.bis == 100 ? xAus(r, 100) : xAus(r, b.bis + 1);
            p.fillRect(QRectF(x0, y, x1 - x0, h), QColor(QLatin1String(b.farbe)));
        }
        p.restore();

        if (m_wert < 0)
            return;
        QColor marke = m_mep ? QColor(QLatin1String(Lila)) : QColor(0x22, 0x22, 0x22);
        if (m_roh >= 0 && m_roh != m_wert)
            p.fillRect(QRectF(xAus(r, m_roh) - 1, y - 3, 3, h + 6), QColor(0x80, 0x80, 0x80));
        const double x = xAus(r, m_wert);
        p.fillRect(QRectF(x - 1.5, y - 4, 3.5, h + 8), marke);

        // Beschriftung rechts der Marke, am rechten Ende links davon
        QFont f = font();
        f.setBold(true);
        p.setFont(f);
        const QFontMetrics fm(f);
        const int breite = fm.horizontalAdvance(m_text);
        double tx = x + 6;
        if (tx + breite > xAus(r, 100) - 4)
            tx = x - 6 - breite;
        p.setPen(m_mep ? marke : dunkel(m_wert));
        p.drawText(QRectF(tx, y, breite + 2, h), Qt::AlignVCenter | Qt::AlignLeft, m_text);
    }

private:
    int m_wert = -1;
    int m_roh = -1;
    bool m_mep = false;
    QString m_text;
};

// Achse unter den Bändern: Grenzen des Notenschlüssels
class NotenAchse : public QWidget {
public:
    explicit NotenAchse(QWidget *parent = nullptr) : QWidget(parent)
    {
        QFont f = font();
        f.setPointSizeF(f.pointSizeF() * 0.85);
        setFont(f);
        setFixedHeight(fontMetrics().height() + 2);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        QColor c = palette().color(QPalette::Text);
        c.setAlpha(140);
        p.setPen(c);
        for (int w : {0, 30, 50, 67, 81, 92, 100}) {
            const QString t = QString::number(w);
            const int b = fontMetrics().horizontalAdvance(t);
            double x = xAus(rect(), w) - b / 2.0;
            x = std::clamp(x, 0.0, double(width() - b));
            p.drawText(QRectF(x, 0, b + 1, height()), Qt::AlignCenter, t);
        }
    }
};

// Schieber über einer Simulation: Bänder nach Bestehen/Note, Schwellen mit Zahlen,
// Knopf = Vorschauwert. Ziehen/Klicken/Pfeiltasten ändern nur die Vorschau;
// Doppelklick oder Eingabetaste übernimmt.
class SimSchieber : public QWidget {
public:
    std::function<void(int)> vorschau;
    std::function<void(int)> uebernehmen;

    explicit SimSchieber(QWidget *parent = nullptr) : QWidget(parent)
    {
        setFocusPolicy(Qt::StrongFocus);
        setMinimumHeight(fontMetrics().height() + 40);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
        setToolTip(QCoreApplication::translate("NotenskalaAnsicht",
                                           "Ziehen: Vorschau · Doppelklick oder Eingabetaste: Wert übernehmen"));
    }

    void setze(const std::vector<SimZeile> &zeilen, int wert, int bestandenAb, const QColor &knopf)
    {
        m_zeilen = zeilen;
        m_wert = std::clamp(wert, 0, 100);
        m_bestandenAb = bestandenAb;
        m_knopf = knopf;
        update();
    }
    int wert() const { return m_wert; }

protected:
    QRectF bandRect() const
    {
        const int oben = fontMetrics().height() + 8;
        return QRectF(14, oben + 6, width() - 28, 14);
    }
    double xAus(double punkte) const
    {
        const QRectF b = bandRect();
        return b.left() + b.width() * punkte / 100.0;
    }
    int punkteAus(double x) const
    {
        const QRectF b = bandRect();
        return std::clamp(int(std::lround((x - b.left()) / b.width() * 100.0)), 0, 100);
    }
    void setzeVorschau(int w)
    {
        w = std::clamp(w, 0, 100);
        if (w == m_wert)
            return;
        m_wert = w;
        update();
        if (vorschau)
            vorschau(w);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF b = bandRect();
        QPainterPath form;
        form.addRoundedRect(b, b.height() / 2, b.height() / 2);
        p.save();
        p.setClipPath(form);
        p.fillRect(b, QColor(QLatin1String(Baender[0].farbe)));
        for (size_t i = 0; i < m_zeilen.size(); ++i) {
            const SimZeile &z = m_zeilen[i];
            const int bis = i + 1 < m_zeilen.size() ? m_zeilen[i + 1].ab : 101;
            QColor c = z.bestanden ? bandFarbe(std::max(z.bereich, 50)) : QColor(QLatin1String(Baender[0].farbe));
            p.fillRect(QRectF(xAus(z.ab), b.top(), xAus(std::min(bis, 100)) - xAus(z.ab) + (bis > 100 ? b.height() : 0),
                              b.height()),
                       c);
        }
        p.restore();

        // Schwellen: Strich und Zahl darüber; die Bestehensgrenze hat Vorrang, Überlappungen entfallen
        QFont f = font();
        f.setBold(true);
        f.setPointSizeF(f.pointSizeF() * 0.9);
        p.setFont(f);
        const QFontMetrics fm(f);
        QColor strich = palette().color(QPalette::Text);
        strich.setAlpha(110);
        std::vector<int> werte;
        for (const SimZeile &z : m_zeilen)
            if (z.ab > 0)
                werte.push_back(z.ab);
        std::stable_sort(werte.begin(), werte.end(), [this](int a, int c) {
            return (a == m_bestandenAb) > (c == m_bestandenAb);
        });
        QList<QRectF> belegt;
        for (int w : werte) {
            const double x = xAus(w);
            p.setPen(QPen(strich, 1));
            p.drawLine(QPointF(x, b.top() - 2), QPointF(x, b.bottom() + 2));
            const QString t = QString::number(w);
            const int breite = fm.horizontalAdvance(t);
            QRectF tr(x - breite / 2.0 - 2, b.top() - fm.height() - 6, breite + 4, fm.height());
            bool frei = true;
            for (const QRectF &o : belegt)
                frei = frei && !o.intersects(tr);
            if (!frei)
                continue;
            belegt.append(tr);
            p.setPen(palette().color(QPalette::Text));
            p.drawText(tr, Qt::AlignCenter, t);
        }

        // Knopf
        const double kx = xAus(m_wert);
        const double r = b.height() / 2 + 6;
        // Knopf: Rand in Schriftfarbe (bzw. lila bei MEP), Füllung wie der Hintergrund – hell und dunkel sichtbar
        p.setPen(QPen(m_knopf.isValid() ? m_knopf : palette().color(QPalette::WindowText), 3));
        p.setBrush(palette().color(QPalette::Base));
        p.drawEllipse(QPointF(kx, b.center().y()), r, r);
        if (hasFocus()) {
            QColor fokus = palette().color(QPalette::Highlight);
            fokus.setAlpha(90);
            p.setPen(QPen(fokus, 2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(kx, b.center().y()), r + 3, r + 3);
        }
    }
    void mousePressEvent(QMouseEvent *e) override { setzeVorschau(punkteAus(e->position().x())); }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (e->buttons() & Qt::LeftButton)
            setzeVorschau(punkteAus(e->position().x()));
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        setzeVorschau(punkteAus(e->position().x()));
        if (uebernehmen)
            uebernehmen(m_wert);
    }
    void keyPressEvent(QKeyEvent *e) override
    {
        switch (e->key()) {
        case Qt::Key_Left: setzeVorschau(m_wert - 1); break;
        case Qt::Key_Right: setzeVorschau(m_wert + 1); break;
        case Qt::Key_PageDown: setzeVorschau(m_wert - 10); break;
        case Qt::Key_PageUp: setzeVorschau(m_wert + 10); break;
        case Qt::Key_Home: setzeVorschau(0); break;
        case Qt::Key_End: setzeVorschau(100); break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (uebernehmen)
                uebernehmen(m_wert);
            break;
        default: QWidget::keyPressEvent(e);
        }
    }

private:
    std::vector<SimZeile> m_zeilen;
    int m_wert = 0;
    int m_bestandenAb = -1;
    QColor m_knopf;   // ungültig: Schriftfarbe der Palette
};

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
    w->setStyleSheet(stil);
}

void setzeStil(QWidget *w, const QString &vorlage)
{
    w->setProperty("stilVorlage", vorlage);
    wendeStilAn(w);
}

// Kachel: kleine Überschrift, darunter ein Wert
struct Kachel {
    QFrame *rahmen = nullptr;
    QLabel *kopf = nullptr;
    QLabel *wert = nullptr;

    Kachel(QWidget *parent, const QString &kopfText, double groesse)
    {
        rahmen = new QFrame(parent);
        rahmen->setObjectName(QStringLiteral("kachel"));
        auto *v = new QVBoxLayout(rahmen);
        v->setContentsMargins(12, 6, 12, 6);
        v->setSpacing(0);
        kopf = new QLabel(kopfText, rahmen);
        QFont fk = kopf->font();
        fk.setPointSizeF(fk.pointSizeF() * 0.8);
        fk.setLetterSpacing(QFont::PercentageSpacing, 108);
        kopf->setFont(fk);
        wert = new QLabel(rahmen);
        QFont fw = wert->font();
        fw.setBold(true);
        fw.setPointSizeF(fw.pointSizeF() * groesse);
        wert->setFont(fw);
        v->addWidget(kopf);
        v->addWidget(wert);
        stil(QString(), QString());
    }
    // hg/vg leer: neutrale Kachel
    void stil(const QString &hg, const QString &vg)
    {
        if (hg.isEmpty()) {
            rahmen->setStyleSheet(QStringLiteral("QFrame#kachel { background: palette(window); border-radius: 8px; }"));
            setzeStil(kopf, QStringLiteral("color: %G%;"));
        } else {
            rahmen->setStyleSheet(QStringLiteral("QFrame#kachel { background: %1; border-radius: 8px; }").arg(hg));
            setzeStil(kopf, QStringLiteral("color: %1;").arg(vg));
            wert->setStyleSheet(QStringLiteral("color: %1;").arg(vg));
        }
    }
    void setze(const QString &text, const QString &farbe)
    {
        wert->setText(text);
        if (!farbe.isEmpty())
            wert->setStyleSheet(QStringLiteral("color: %1;").arg(farbe));
    }
};

} // namespace notenskala

using namespace notenskala;

namespace {

QLabel *abschnitt(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setBold(true);
    f.setPointSizeF(f.pointSizeF() * 0.85);
    f.setLetterSpacing(QFont::PercentageSpacing, 110);
    l->setFont(f);
    setzeStil(l, QStringLiteral("color: %G%; margin-top: 6px;"));
    return l;
}

QFrame *karte(QWidget *parent)
{
    auto *f = new QFrame(parent);
    f->setObjectName(QStringLiteral("karte"));
    setzeStil(f, QStringLiteral("QFrame#karte { background: palette(base); border: 1px solid %R%;"
                                    " border-radius: 10px; }"));
    return f;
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

const SimZeile *zeileFuer(const std::vector<SimZeile> &zeilen, int wert)
{
    const SimZeile *z = nullptr;
    for (const SimZeile &x : zeilen)
        if (x.ab <= wert)
            z = &x;
    return z;
}

} // namespace

QString NotenskalaAnsicht::schwellenText(const std::vector<SimZeile> &zeilen, const QString &kurz)
{
    // erst Abschnitte mit Text bilden, gleiche nicht bestandene Nachbarn zusammenfassen
    struct Abschnitt {
        int von, bis;
        bool bestanden;
        QString text;
    };
    std::vector<Abschnitt> abschnitte;
    for (size_t i = 0; i < zeilen.size(); ++i) {
        const SimZeile &z = zeilen[i];
        const int bis = i + 1 < zeilen.size() ? zeilen[i + 1].ab - 1 : 100;
        QString text;
        if (!z.bestanden) {
            if (istUngenuegend(z.bereich))
                text = tr("%1 ungenügend").arg(kurz);
            else if (!istAusreichend(z.bereich))
                text = tr("%1 mangelhaft").arg(kurz);
            else if (!istAusreichend(z.teil2))
                text = tr("Teil 2 %1").arg(notenWort(z.teil2));
            else if (!istAusreichend(z.gesamt))
                text = tr("Gesamt %1").arg(notenWort(z.gesamt));
            else
                text = tr("nicht bestanden");
            if (!abschnitte.empty() && !abschnitte.back().bestanden && abschnitte.back().text == text) {
                abschnitte.back().bis = bis;
                continue;
            }
        } else {
            const SimZeile *vorher = i > 0 ? &zeilen[i - 1] : nullptr;
            if (!vorher || !vorher->bestanden)
                text = tr("bestanden");
            else if (vorher->noteBereich() != z.noteBereich())
                text = tr("%1 %2").arg(kurz, notenWort(z.bereich));
            else if (vorher->noteTeil2() != z.noteTeil2())
                text = tr("Teil 2 %1").arg(notenWort(z.teil2));
            else
                text = tr("Gesamt %1").arg(notenWort(z.gesamt));
        }
        abschnitte.push_back({z.ab, bis, z.bestanden, text});
    }
    QStringList teile;
    bool ersterFehler = true;
    for (const Abschnitt &a : abschnitte) {
        QString bereich;
        QString text = a.text;
        if (a.bestanden) {
            bereich = tr("ab %1").arg(a.von);
        } else {
            bereich = a.von == a.bis ? QString::number(a.von) : QStringLiteral("%1–%2").arg(a.von).arg(a.bis);
            if (ersterFehler && text != tr("nicht bestanden"))
                text += tr(" → nicht bestanden");
            ersterFehler = false;
        }
        teile << QStringLiteral("<span style='color:%1'><b>%2</b></span> %3")
                     .arg(QLatin1String(a.bestanden ? Gruen : Rot), bereich, text.toHtmlEscaped());
    }
    return teile.join(QStringLiteral(" · "));
}

NotenskalaAnsicht::~NotenskalaAnsicht()
{
    delete m_kTeil1;
    delete m_kTeil2;
    delete m_kGesamt;
    for (SimKarte *k : {&m_simPraes, &m_simMep})
        for (Kachel *ka : k->kacheln)
            delete ka;
}

NotenskalaAnsicht::SimKarte NotenskalaAnsicht::baueKarte()
{
    SimKarte k;
    k.rahmen = karte(this);
    auto *v = new QVBoxLayout(k.rahmen);
    v->setContentsMargins(16, 12, 16, 12);
    auto *kopf = new QHBoxLayout;
    k.titel = new QLabel(k.rahmen);
    QFont ft = k.titel->font();
    ft.setBold(true);
    ft.setPointSizeF(ft.pointSizeF() * 1.2);
    k.titel->setFont(ft);
    k.untertitel = new QLabel(k.rahmen);
    setzeStil(k.untertitel, QStringLiteral("color: %G%;"));
    kopf->addWidget(k.titel, 1);
    kopf->addWidget(k.untertitel);
    v->addLayout(kopf);
    k.schieber = new SimSchieber(k.rahmen);
    v->addWidget(k.schieber);
    auto *kacheln = new QHBoxLayout;
    for (int i = 0; i < 3; ++i) {
        k.kacheln[i] = new Kachel(k.rahmen, QString(), 1.15);
        kacheln->addWidget(k.kacheln[i]->rahmen, 1);
    }
    v->addLayout(kacheln);
    k.schwellen = new QLabel(k.rahmen);
    k.schwellen->setWordWrap(true);
    k.schwellen->setTextFormat(Qt::RichText);
    k.schwellen->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    v->addWidget(k.schwellen);
    k.leer = new QLabel(k.rahmen);
    k.leer->setWordWrap(true);
    setzeStil(k.leer, QStringLiteral("color: %G%;"));
    v->addWidget(k.leer);
    return k;
}

NotenskalaAnsicht::NotenskalaAnsicht(Sitzung *sitzung, QWidget *parent) : Ansicht(sitzung, parent)
{
    auto *aussen = new QVBoxLayout(this);
    aussen->setContentsMargins(0, 0, 0, 0);

    // ---------------- Kopf ----------------
    auto *kopf = new QHBoxLayout;
    auto *person = new QVBoxLayout;
    person->setSpacing(2);
    m_name = new QLineEdit(this);
    m_name->setPlaceholderText(tr("Name des Prüflings"));
    m_name->setFrame(false);
    QFont fn = m_name->font();
    fn.setBold(true);
    fn.setPointSizeF(fn.pointSizeF() * 1.6);
    m_name->setFont(fn);
    m_name->setStyleSheet(QStringLiteral("QLineEdit { background: transparent; }"));
    person->addWidget(m_name);
    auto *details = new QHBoxLayout;
    m_nummer = new QLineEdit(this);
    m_nummer->setPlaceholderText(tr("Prüflingsnummer"));
    m_nummer->setMinimumWidth(110);
    m_nummer->setMaximumWidth(140);
    m_datum = new QDateEdit(QDate::currentDate(), this);
    m_datum->setCalendarPopup(true);
    m_datum->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    m_regelwerk = new QComboBox(this);
    for (const auto &rw : Regelwerk::alle())
        m_regelwerk->addItem(QString::fromStdString("FI " + rw.fachrichtung), QString::fromStdString(rw.id));
    m_ausschuss = new QComboBox(this);
    m_ausschuss->setMinimumContentsLength(8);
    m_wiederholung = new QCheckBox(tr("Wiederholung"), this);
    m_wiederholung->setToolTip(tr("Wiederholungsprüfung: Bereiche aus früherer Prüfung übernehmen (B)"));
    details->addWidget(m_nummer);
    details->addWidget(m_datum);
    details->addWidget(m_regelwerk);
    details->addWidget(m_ausschuss);
    details->addWidget(m_wiederholung);
    details->addStretch(1);
    person->addLayout(details);
    kopf->addLayout(person, 1);

    m_kTeil1 = new Kachel(this, tr("TEIL 1"), 1.7);
    m_kTeil2 = new Kachel(this, tr("TEIL 2"), 1.7);
    m_kGesamt = new Kachel(this, tr("GESAMT"), 1.7);
    for (Kachel *k : {m_kTeil1, m_kTeil2, m_kGesamt}) {
        k->rahmen->setMinimumWidth(86);
        k->kopf->setAlignment(Qt::AlignCenter);
        k->wert->setAlignment(Qt::AlignCenter);
        kopf->addWidget(k->rahmen);
    }
    aussen->addLayout(kopf);

    // ---------------- Hauptteil ----------------
    auto *haupt = new QHBoxLayout;
    aussen->addLayout(haupt, 1);
    auto *links = new QVBoxLayout;
    auto *rechts = new QVBoxLayout;
    haupt->addLayout(links, 11);
    haupt->addSpacing(8);
    haupt->addLayout(rechts, 9);

    auto *raster = new QGridLayout;
    raster->setHorizontalSpacing(10);
    raster->setVerticalSpacing(2);
    raster->setColumnStretch(3, 1);
    links->addLayout(raster);
    int zeile = 0;
    m_bKopf = new QLabel(tr("B"), this);
    m_bKopf->setToolTip(tr("aus früherer Prüfung übernommen"));
    setzeStil(m_bKopf, QStringLiteral("color: %G%;"));
    raster->addWidget(abschnitt(tr("TEIL 1"), this), zeile, 0, 1, 2);
    raster->addWidget(m_bKopf, zeile++, 2, Qt::AlignCenter | Qt::AlignBottom);

    auto neueZeile = [&](Zeile z, Sitzung::Feld f, bool mitB) {
        m_titel[z] = new QLabel(this);
        m_titel[z]->setTextFormat(Qt::RichText);
        m_punkte[z] = new QSpinBox(this);
        m_punkte[z]->setRange(0, 100);
        m_punkte[z]->setAlignment(Qt::AlignRight);
        m_punkte[z]->setAccelerated(true);
        m_punkte[z]->setMinimumWidth(70);
        m_band[z] = new Notenband(this);
        raster->addWidget(m_titel[z], zeile, 0);
        raster->addWidget(m_punkte[z], zeile, 1);
        if (mitB) {
            m_b[z] = new QCheckBox(this);
            raster->addWidget(m_b[z], zeile, 2, Qt::AlignCenter);
        }
        raster->addWidget(m_band[z], zeile++, 3);
        connect(m_punkte[z], &QSpinBox::valueChanged, this, [this, f](int v) {
            if (!m_fuelle)
                m_sitzung->setzePunkte(f, v);
        });
    };
    neueZeile(ZT1, Sitzung::Feld::Teil1, true);
    m_kopfProjekt = abschnitt(QString(), this);
    raster->addWidget(m_kopfProjekt, zeile++, 0, 1, 4);
    neueZeile(ZT21a, Sitzung::Feld::Doku, false);
    neueZeile(ZT21b, Sitzung::Feld::Praesentation, false);
    auto *linie = new QFrame(this);
    linie->setFrameShape(QFrame::HLine);
    linie->setFrameShadow(QFrame::Plain);
    setzeStil(linie, QStringLiteral("color: %R%;"));
    raster->addWidget(linie, zeile++, 0, 1, 4);
    m_t21Titel = new QLabel(this);
    m_t21Wert = new QLabel(this);
    m_t21Note = new QLabel(this);
    QFont fb = m_t21Titel->font();
    fb.setBold(true);
    m_t21Titel->setFont(fb);
    QFont fw = fb;
    fw.setPointSizeF(fw.pointSizeF() * 1.25);
    m_t21Wert->setFont(fw);
    m_t21Note->setFont(fb);
    m_t21Wert->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_bProjekt = new QCheckBox(this);
    raster->addWidget(m_t21Titel, zeile, 0);
    raster->addWidget(m_t21Wert, zeile, 1);
    raster->addWidget(m_bProjekt, zeile, 2, Qt::AlignCenter);
    raster->addWidget(m_t21Note, zeile++, 3);
    m_kopfSchrift = abschnitt(QString(), this);
    raster->addWidget(m_kopfSchrift, zeile++, 0, 1, 4);
    neueZeile(ZT22, Sitzung::Feld::Schrift1, true);
    neueZeile(ZT23, Sitzung::Feld::Schrift2, true);
    neueZeile(ZT24, Sitzung::Feld::Wiso, true);
    raster->addWidget(new NotenAchse(this), zeile++, 3);

    // Ergänzungsprüfung
    auto *mep = new QHBoxLayout;
    auto *mepTitel = new QLabel(tr("MEP in:"), this);
    mepTitel->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(Lila)));
    mep->addWidget(mepTitel);
    m_mepGruppe = new QButtonGroup(this);
    m_mepGruppe->setExclusive(true);
    const QString knopfStil = QStringLiteral(
        "QToolButton { border: 1px solid %R%; padding: 3px 12px; background: palette(base); color: palette(text); }"
        "QToolButton:checked { background: %1; color: white; border-color: %1; }"
        "QToolButton:disabled { color: %D%; }").arg(QLatin1String(Lila));
    for (int i = 0; i < 4; ++i) {
        m_mepKnopf[i] = new QToolButton(this);
        m_mepKnopf[i]->setCheckable(true);
        setzeStil(m_mepKnopf[i], knopfStil);
        m_mepGruppe->addButton(m_mepKnopf[i], i);
        mep->addWidget(m_mepKnopf[i]);
    }
    mep->setSpacing(0);
    mep->addSpacing(10);
    auto *mepPunkteTitel = new QLabel(tr("Punkte"), this);
    mepPunkteTitel->setStyleSheet(mepTitel->styleSheet());
    mep->addWidget(mepPunkteTitel);
    mep->addSpacing(6);
    m_mepPunkte = new QSpinBox(this);
    m_mepPunkte->setRange(-1, 100);
    m_mepPunkte->setSpecialValueText(tr("offen"));
    m_mepPunkte->setAlignment(Qt::AlignRight);
    m_mepPunkte->setMinimumWidth(76);
    mep->addWidget(m_mepPunkte);
    mep->addStretch(1);
    links->addSpacing(6);
    links->addLayout(mep);
    m_mepHinweis = new QLabel(this);
    m_mepHinweis->setWordWrap(true);
    setzeStil(m_mepHinweis, QStringLiteral("color: %G%;"));
    links->addWidget(m_mepHinweis);

    // Ausschuss
    m_ausschussTitel = abschnitt(QString(), this);
    links->addWidget(m_ausschussTitel);
    m_chipRaster = new QGridLayout;
    m_chipRaster->setHorizontalSpacing(8);
    m_chipRaster->setVerticalSpacing(6);
    links->addLayout(m_chipRaster);
    m_besetzung = new QLabel(this);
    m_besetzung->setWordWrap(true);
    links->addWidget(m_besetzung);
    links->addStretch(1);

    // rechts: Zeitmessung und Simulationen
    auto *uhrRahmen = karte(this);
    auto *uhrL = new QVBoxLayout(uhrRahmen);
    uhrL->setContentsMargins(16, 8, 16, 8);
    auto *uhrTitel = new QLabel(tr("Präsentation und Fachgespräch"), uhrRahmen);
    setzeStil(uhrTitel, QStringLiteral("color: %G%;"));
    uhrL->addWidget(uhrTitel);
    uhrL->addWidget(new PruefungsTimer(sitzung->uhr(), uhrRahmen, true));
    rechts->addWidget(uhrRahmen);
    m_simPraes = baueKarte();
    m_simMep = baueKarte();
    rechts->addWidget(m_simPraes.rahmen);
    rechts->addWidget(m_simMep.rahmen);
    auto *hilfe = new QLabel(tr("Der Schieber verändert nur die Vorschau – die eingetragenen Werte links bleiben "
                                "unberührt. Doppelklick oder Eingabetaste übernimmt den Wert."),
                             this);
    hilfe->setWordWrap(true);
    setzeStil(hilfe, QStringLiteral("color: %G%;"));
    rechts->addWidget(hilfe);
    rechts->addStretch(1);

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
    connect(m_mepGruppe, &QButtonGroup::idClicked, this, [this](int id) {
        const Mep m = id == 0 ? Mep::Keine : AlleMep[id - 1];
        if (m != m_sitzung->mepBereich() && !m_sitzung->setzeMepBereich(m))
            aktualisiere();   // nicht zulässig
    });
    connect(m_mepPunkte, &QSpinBox::valueChanged, this, [this](int v) {
        if (!m_fuelle)
            m_sitzung->setzeMepPunkte(v);
    });

    m_simPraes.schieber->vorschau = [this](int w) { zeigeVorschau(m_simPraes, w); };
    m_simPraes.schieber->uebernehmen = [this](int w) { m_sitzung->setzePunkte(Sitzung::Feld::Praesentation, w); };
    m_simMep.schieber->vorschau = [this](int w) { zeigeVorschau(m_simMep, w); };
    m_simMep.schieber->uebernehmen = [this](int w) {
        if (m_simMepBereich == Mep::Keine)
            return;
        if (m_sitzung->mepBereich() == m_simMepBereich || m_sitzung->setzeMepBereich(m_simMepBereich))
            m_sitzung->setzeMepPunkte(w);
    };

    // ---------------- Sitzung → Anzeige ----------------
    connect(m_sitzung, &Sitzung::regelwerkGeaendert, this, &NotenskalaAnsicht::aktualisiereBeschriftungen);
    connect(m_sitzung, &Sitzung::ausschussGeaendert, this, &NotenskalaAnsicht::baueAusschuss);
    connect(m_sitzung, &Sitzung::geaendert, this, &NotenskalaAnsicht::aktualisiere);

    aktualisiereBeschriftungen();
    baueAusschuss();
    aktualisiere();
}

void NotenskalaAnsicht::changeEvent(QEvent *e)
{
    Ansicht::changeEvent(e);
    if (e->type() == QEvent::PaletteChange || e->type() == QEvent::ApplicationPaletteChange
        || e->type() == QEvent::StyleChange) {
        if (m_stilWechsel)
            return;
        m_stilWechsel = true;   // setStyleSheet löst selbst StyleChange aus
        for (QWidget *w : findChildren<QWidget *>())
            wendeStilAn(w);
        m_stilWechsel = false;
    }
}

void NotenskalaAnsicht::fokusAufName()
{
    m_name->setFocus();
}

void NotenskalaAnsicht::aktualisiereBeschriftungen()
{
    const Regelwerk &rw = m_sitzung->regelwerk();
    auto titel = [](const QString &kurz, const QString &unter) {
        return QStringLiteral("<b>%1</b><br><span style='color:gray; font-size:small'>%2</span>")
            .arg(kurz.toHtmlEscaped(), unter.toHtmlEscaped());
    };
    auto setze = [&](Zeile z, Bereich b, const QString &zusatz = QString()) {
        const BereichInfo &i = rw.info(b);
        QString unter = QString::fromStdString(i.name);
        if (!zusatz.isEmpty())
            unter = zusatz;
        m_titel[z]->setText(titel(QString::fromStdString(i.kurz), unter));
        m_titel[z]->setToolTip(QString::fromStdString(i.name));
    };
    setze(ZT1, Bereich::Teil1, tr("Teil 1 · %1 %").arg(rw.info(Bereich::Teil1).gewicht));
    m_titel[ZT1]->setToolTip(QString::fromStdString(rw.info(Bereich::Teil1).name));
    m_titel[ZT21a]->setText(titel(QStringLiteral("T21a"), tr("Dokumentation")));
    m_titel[ZT21b]->setText(titel(QStringLiteral("T21b"), tr("Präsentation + Fachgespräch")));
    setze(ZT22, Bereich::Schrift1);
    setze(ZT23, Bereich::Schrift2);
    setze(ZT24, Bereich::Wiso);
    for (Zeile z : {ZT22, ZT23, ZT24})
        m_titel[z]->setWordWrap(true);
    for (int z = 0; z < ZAnzahl; ++z)
        m_titel[z]->setMaximumWidth(260);
    m_kopfProjekt->setText(tr("TEIL 2 – BETRIEBLICHE PROJEKTARBEIT (%1 %)").arg(rw.info(Bereich::Projekt).gewicht));
    m_kopfSchrift->setText(tr("TEIL 2 – SCHRIFTLICHE BEREICHE (JE %1 %)").arg(rw.info(Bereich::Schrift1).gewicht));
    m_t21Titel->setText(tr("%1 gesamt").arg(kurzVon(rw, Bereich::Projekt)));
    m_t21Titel->setToolTip(QString::fromStdString(rw.info(Bereich::Projekt).name));
    m_mepKnopf[0]->setText(tr("keine"));
    for (int i = 0; i < 3; ++i) {
        m_mepKnopf[i + 1]->setText(kurzVon(rw, bereichVon(AlleMep[i])));
        m_mepKnopf[i + 1]->setToolTip(QString::fromStdString(rw.info(bereichVon(AlleMep[i])).name));
    }
    aktualisiere();
}

void NotenskalaAnsicht::baueAusschuss()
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
    m_ausschussTitel->setText(tr("PRÜFER – %1").arg(m_ausschuss->currentText().toUpper()));

    // Schaltflächen je Prüfer mit Menü K1 / K2 / anwesend, zuletzt „Bearbeiten …“
    while (QLayoutItem *it = m_chipRaster->takeAt(0)) {
        delete it->widget();
        delete it;
    }
    m_chips.clear();
    const auto &pruefer = m_sitzung->pruefer();
    const int spalten = 3;
    int n = 0;
    for (int i = 0; i < pruefer.size(); ++i, ++n) {
        auto *chip = new QToolButton(this);
        chip->setPopupMode(QToolButton::InstantPopup);
        chip->setToolButtonStyle(Qt::ToolButtonTextOnly);
        chip->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        auto *menue = new QMenu(chip);
        const struct {
            QString text;
            Sitzung::Rolle r;
        } rollen[] = {{tr("Erstkorrektur (K1)"), Sitzung::Rolle::Erstkorrektur},
                      {tr("Zweitkorrektur (K2)"), Sitzung::Rolle::Zweitkorrektur},
                      {tr("anwesend"), Sitzung::Rolle::Anwesend}};
        for (const auto &r : rollen) {
            QAction *a = menue->addAction(r.text);
            a->setCheckable(true);
            a->setData(static_cast<int>(r.r));
            const Sitzung::Rolle rolle = r.r;
            connect(a, &QAction::toggled, this, [this, i, rolle](bool an) {
                if (!m_fuelle)
                    m_sitzung->setzeRolle(i, rolle, an);
            });
        }
        chip->setMenu(menue);
        m_chips.append(chip);
        m_chipRaster->addWidget(chip, n / spalten, n % spalten);
    }
    auto *bearbeiten = new QToolButton(this);
    bearbeiten->setText(tr("Bearbeiten …"));
    bearbeiten->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setzeStil(bearbeiten, QStringLiteral("QToolButton { border: 1px dashed %R%; border-radius: 6px;"
                                             " padding: 5px 12px; }"));
    connect(bearbeiten, &QToolButton::clicked, this, &Ansicht::prueferVerwaltenGewuenscht);
    m_chipRaster->addWidget(bearbeiten, n / spalten, n % spalten);
    for (int c = 0; c < spalten; ++c)
        m_chipRaster->setColumnStretch(c, 1);
    m_fuelle = false;
    aktualisiereChips();
}

void NotenskalaAnsicht::aktualisiereChips()
{
    const auto &pruefer = m_sitzung->pruefer();
    m_fuelle = true;
    for (int i = 0; i < m_chips.size() && i < pruefer.size(); ++i) {
        const PrueferEintrag &p = pruefer[i];
        QStringList teile{p.name};
        if (p.k1)
            teile << QStringLiteral("K1");
        if (p.k2)
            teile << QStringLiteral("K2");
        if (p.anwesend)
            teile << tr("anw.");
        QToolButton *chip = m_chips[i];
        chip->setText(teile.join(QStringLiteral(" · ")));
        const bool aktiv = p.k1 || p.k2 || p.anwesend;
        setzeStil(chip, QStringLiteral("QToolButton { border: 1px solid %R%; border-radius: 6px;"
                                           " padding: 5px 12px; background: palette(base); %1 }"
                                           "QToolButton::menu-indicator { image: none; width: 0; }")
                                .arg(aktiv ? QStringLiteral("color: palette(text);") : QStringLiteral("color: %G%;")));
        chip->setToolTip(tr("Klicken: Rollen von %1 setzen").arg(p.name));
        for (QAction *a : chip->menu()->actions()) {
            const auto r = static_cast<Sitzung::Rolle>(a->data().toInt());
            a->setChecked(r == Sitzung::Rolle::Erstkorrektur ? p.k1 : r == Sitzung::Rolle::Zweitkorrektur ? p.k2
                                                                                                          : p.anwesend);
        }
    }
    m_fuelle = false;
    m_besetzung->setText(besetzungsText(m_sitzung->besetzung(), pruefer.isEmpty()));
}

void NotenskalaAnsicht::zeigeVorschau(SimKarte &k, int wert)
{
    const SimZeile *z = zeileFuer(k.zeilen, wert);
    if (!z)
        return;
    k.kacheln[0]->setze(notenWort(z->bereich), QLatin1String(farbe(z->bereich)));
    k.kacheln[1]->setze(notenWort(z->teil2), QLatin1String(farbe(z->teil2)));
    k.kacheln[2]->setze(z->bestanden ? tr("✓ bestanden") : tr("✗ nicht bestanden"),
                        QLatin1String(z->bestanden ? Gruen : Rot));
    // Noten und Bestehen sind im ganzen Abschnitt einer Zeile gleich (Punkte nicht: sie gelten nur am Anfang)
    k.kacheln[0]->kopf->setText(k.kurz);
    k.kacheln[1]->kopf->setText(tr("TEIL 2"));
    k.kacheln[2]->kopf->setText(tr("GESAMT"));
}

void NotenskalaAnsicht::aktualisiere()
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
    const bool ok = erg.bestehen.bestanden();
    m_kTeil1->setze(QString::number(w.teil1), QString());
    m_kTeil2->setze(QString::number(erg.teil2), QString());
    m_kGesamt->kopf->setText(ok ? tr("GESAMT ✓") : tr("GESAMT ✗"));
    m_kGesamt->wert->setText(QString::number(erg.gesamt));
    m_kGesamt->stil(QLatin1String(ok ? "#2e7d4f" : "#b83a3a"), QStringLiteral("white"));
    m_kGesamt->rahmen->setToolTip(ok ? tr("bestanden") : tr("nicht bestanden"));

    // ---- Punkte und Bänder
    setzeWert(m_punkte[ZT1], p.teil1);
    setzeWert(m_punkte[ZT21a], p.doku);
    setzeWert(m_punkte[ZT21b], p.praesentation);
    setzeWert(m_punkte[ZT22], p.schrift1);
    setzeWert(m_punkte[ZT23], p.schrift2);
    setzeWert(m_punkte[ZT24], p.wiso);

    auto mitNote = [](int v) { return QStringLiteral("%1 %2").arg(v).arg(notenWort(v)); };
    m_band[ZT1]->setze(w.teil1, mitNote(w.teil1));
    m_band[ZT21a]->setze(p.doku, QString::number(p.doku));
    m_band[ZT21b]->setze(p.praesentation, QString::number(p.praesentation));
    const struct {
        Zeile z;
        Mep m;
        int roh;
        int wert;
    } schrift[] = {{ZT22, Mep::Schrift1, p.schrift1, w.schrift1},
                   {ZT23, Mep::Schrift2, p.schrift2, w.schrift2},
                   {ZT24, Mep::Wiso, p.wiso, w.wiso}};
    for (const auto &x : schrift) {
        if (s.mepBereich() == x.m && erg.mepAngewendet)
            m_band[x.z]->setze(x.wert, tr("→ %1 mit MEP").arg(x.wert), x.roh, true);
        else if (s.mepBereich() == x.m)
            m_band[x.z]->setze(x.wert, tr("%1 · MEP geplant").arg(mitNote(x.wert)), -1, true);
        else
            m_band[x.z]->setze(x.wert, mitNote(x.wert));
    }
    m_t21Wert->setText(QString::number(w.projekt));
    m_t21Wert->setStyleSheet(QStringLiteral("color: %1;").arg(QLatin1String(farbe(w.projekt))));
    m_t21Note->setText(notenWort(w.projekt));
    m_t21Note->setStyleSheet(m_t21Wert->styleSheet());

    // ---- übernommen
    const bool wdh = s.wiederholung();
    m_bKopf->setVisible(wdh);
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

    // ---- Ergänzungsprüfung
    const int gewaehlt = s.mepBereich() == Mep::Keine ? 0 : static_cast<int>(s.mepBereich());
    m_mepKnopf[gewaehlt]->setChecked(true);
    for (int i = 0; i < 3; ++i)
        m_mepKnopf[i + 1]->setEnabled(erg.mepZulaessig[i] || gewaehlt == i + 1);
    m_mepPunkte->setEnabled(gewaehlt != 0);
    setzeWert(m_mepPunkte, gewaehlt != 0 && !s.mepOffen() ? p.mepPunkte : -1);
    if (gewaehlt != 0) {
        const QString kurz = kurzVon(rw, bereichVon(s.mepBereich()));
        m_mepHinweis->setText(s.mepOffen() ? tr("MEP in %1 geplant – Punkte noch offen, nicht eingerechnet.").arg(kurz)
                                           : tr("MEP in %1 eingerechnet (2:1).").arg(kurz));
    } else if (erg.mepMoeglich()) {
        m_mepHinweis->setText(tr("Ergänzungsprüfung zulässig – Bereich wählen."));
    } else {
        m_mepHinweis->setText(tr("Ergänzungsprüfung nur in einem schriftlichen Bereich und nur, wenn sie das "
                                 "Bestehen bewirken kann."));
    }

    // ---- Simulation T21b
    const Eingabe e = s.rechenEingabe();
    {
        SimKarte &k = m_simPraes;
        k.kurz = kurzVon(rw, Bereich::Projekt);
        k.zeilen = s.rechner().simulierePraesentation(e);
        k.titel->setText(tr("Was wäre, wenn … T21b"));
        k.untertitel->setText(tr("Präsentation + Fachgespräch"));
        k.schieber->setze(k.zeilen, e.praesentation, Rechner::bestandenAb(k.zeilen), QColor());
        k.schwellen->setText(Rechner::bestandenAb(k.zeilen) < 0
                                 ? tr("Mit den übrigen Punkten ist kein Bestehen möglich.") + QStringLiteral("<br>")
                                       + schwellenText(k.zeilen, k.kurz)
                                 : schwellenText(k.zeilen, k.kurz));
        k.leer->hide();
        zeigeVorschau(k, e.praesentation);
    }

    // ---- Simulation MEP (gewählter Bereich, sonst der erste zulässige als Vorschau)
    {
        SimKarte &k = m_simMep;
        Mep simMep = s.mepBereich();
        bool vorschau = false;
        if (simMep == Mep::Keine)
            for (int i = 0; i < 3; ++i)
                if (erg.mepZulaessig[i]) {
                    simMep = AlleMep[i];
                    vorschau = true;
                    break;
                }
        m_simMepBereich = simMep;
        k.titel->setText(tr("Was wäre, wenn … MEP"));
        const bool da = simMep != Mep::Keine;
        k.schieber->setVisible(da);
        k.schwellen->setVisible(da);
        for (Kachel *ka : k.kacheln)
            ka->rahmen->setVisible(da);
        k.leer->setVisible(!da);
        if (!da) {
            k.zeilen.clear();
            k.untertitel->setText(QString());
            k.leer->setText(tr("Keine mündliche Ergänzungsprüfung zulässig."));
        } else {
            k.kurz = kurzVon(rw, bereichVon(simMep));
            k.zeilen = s.rechner().simuliereMep(e, simMep);
            k.untertitel->setText(vorschau ? tr("MEP in %1 – noch nicht gewählt").arg(k.kurz)
                                           : tr("Mündliche Ergänzungsprüfung %1").arg(k.kurz));
            const int ab = Rechner::bestandenAb(k.zeilen);
            const int wert = (!vorschau && !s.mepOffen()) ? p.mepPunkte : std::max(ab, 0);
            k.schieber->setze(k.zeilen, wert, ab, QColor(QLatin1String(Lila)));
            k.schwellen->setText(schwellenText(k.zeilen, k.kurz));
            zeigeVorschau(k, wert);
        }
    }

    m_fuelle = false;
    aktualisiereChips();
}
