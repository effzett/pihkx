#include "pruefungstimer.h"

#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>

namespace {

QString mmss(int sekunden)
{
    return QStringLiteral("%1:%2").arg(sekunden / 60).arg(sekunden % 60, 2, 10, QLatin1Char('0'));
}

} // namespace

PruefungsTimer::PruefungsTimer(QWidget *parent) : QWidget(parent)
{
    m_anzeige = new QLabel(this);
    QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setPointSizeF(font().pointSizeF() * 1.8);
    f.setBold(true);
    m_anzeige->setFont(f);
    m_anzeige->setMinimumWidth(QFontMetrics(f).horizontalAdvance(QStringLiteral("000:00")) + 8);
    m_anzeige->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_ueberzogen = new QLabel(this);
    m_ueberzogen->setMinimumWidth(QFontMetrics(font()).horizontalAdvance(tr("+00:00 überzogen")) + 16);

    m_balken = new QProgressBar(this);
    m_balken->setTextVisible(false);
    m_balken->setFixedHeight(10);

    m_start = new QPushButton(tr("Start"), this);
    m_reset = new QPushButton(tr("Zurücksetzen"), this);
    // feste Breite, damit „Start“/„Stopp“/„Weiter“ nichts verschiebt
    int breite = 0;
    for (const QString &t : {tr("Start"), tr("Stopp"), tr("Weiter")})
        breite = qMax(breite, m_start->fontMetrics().horizontalAdvance(t));
    m_start->setMinimumWidth(breite + 32);

    auto *lay = new QGridLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(m_anzeige, 0, 0, 2, 1);
    lay->addWidget(m_balken, 0, 1);
    lay->addWidget(m_ueberzogen, 1, 1);
    lay->addWidget(m_start, 0, 2, 2, 1);
    lay->addWidget(m_reset, 0, 3, 2, 1);
    lay->setColumnStretch(1, 1);

    m_takt = new QTimer(this);
    m_takt->setInterval(250);
    connect(m_takt, &QTimer::timeout, this, &PruefungsTimer::aktualisiere);
    connect(m_start, &QPushButton::clicked, this, &PruefungsTimer::startStopp);
    connect(m_reset, &QPushButton::clicked, this, &PruefungsTimer::zuruecksetzen);
    aktualisiere();
}

void PruefungsTimer::setzeSollzeit(int minuten)
{
    m_sollSekunden = qMax(1, minuten) * 60;
    aktualisiere();
}

int PruefungsTimer::sekunden() const
{
    return m_bisher + (m_laeuft ? static_cast<int>(m_uhr.elapsed() / 1000) : 0);
}

void PruefungsTimer::setzeSekunden(int sekunden)
{
    m_takt->stop();
    m_laeuft = false;
    m_bisher = qMax(0, sekunden);
    aktualisiere();
}

void PruefungsTimer::startStopp()
{
    if (m_laeuft) {
        m_bisher = sekunden();
        m_laeuft = false;
        m_takt->stop();
    } else {
        m_uhr.start();
        m_laeuft = true;
        m_takt->start();
    }
    aktualisiere();
    emit zeitGeaendert(sekunden());
}

void PruefungsTimer::zuruecksetzen()
{
    setzeSekunden(0);
    emit zeitGeaendert(0);
}

void PruefungsTimer::changeEvent(QEvent *e)
{
    QWidget::changeEvent(e);
    if (e->type() == QEvent::PaletteChange)
        aktualisiere();   // Hell/Dunkel gewechselt
}

void PruefungsTimer::aktualisiere()
{
    const int s = sekunden();
    const int ueber = s - m_sollSekunden;

    m_balken->setRange(0, m_sollSekunden);
    m_balken->setValue(qMin(s, m_sollSekunden));
    const char *farbe = ueber >= 0 ? "#d63b3b" : (s >= m_sollSekunden * 8 / 10 ? "#d98a00" : "#1f9d55");
    // eigener Stil: der native macOS-Balken ist im Dunkelmodus kaum sichtbar
    m_balken->setStyleSheet(
        QStringLiteral("QProgressBar { border: 1px solid palette(mid); border-radius: 3px;"
                       " background: palette(base); }"
                       "QProgressBar::chunk { background-color: %1; border-radius: 2px; }")
            .arg(QLatin1String(farbe)));

    m_anzeige->setText(mmss(s));
    QPalette p = m_anzeige->palette();
    p.setColor(QPalette::WindowText, ueber >= 0 ? QColor(0xd6, 0x3b, 0x3b) : palette().color(QPalette::WindowText));
    m_anzeige->setPalette(p);

    if (ueber > 0)
        m_ueberzogen->setText(QStringLiteral("<span style='color:#d63b3b'><b>+%1 überzogen</b></span> (Soll %2)")
                                  .arg(mmss(ueber), mmss(m_sollSekunden)));
    else
        m_ueberzogen->setText(tr("Soll %1, noch %2").arg(mmss(m_sollSekunden), mmss(-ueber)));

    m_start->setText(m_laeuft ? tr("Stopp") : (s > 0 ? tr("Weiter") : tr("Start")));
    m_reset->setEnabled(!m_laeuft && s > 0);
}
