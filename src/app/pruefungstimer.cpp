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

PruefungsTimer::PruefungsTimer(pihkx::Pruefungsuhr *uhr, QWidget *parent, bool kompakt)
    : QWidget(parent), m_uhr(uhr), m_kompakt(kompakt)
{
    m_anzeige = new QLabel(this);
    QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setPointSizeF(font().pointSizeF() * (kompakt ? 2.4 : 1.8));
    f.setBold(true);
    m_anzeige->setFont(f);
    m_anzeige->setMinimumWidth(QFontMetrics(f).horizontalAdvance(QStringLiteral("000:00")) + 8);
    m_anzeige->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_ueberzogen = new QLabel(this);
    m_ueberzogen->setMinimumWidth(QFontMetrics(font()).horizontalAdvance(tr("+00:00 überzogen (Soll 00:00)")) + 8);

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
    connect(m_start, &QPushButton::clicked, this, [this] {
        if (m_uhr->laeuft())
            m_uhr->stopp();
        else
            m_uhr->start();
    });
    connect(m_reset, &QPushButton::clicked, m_uhr, &pihkx::Pruefungsuhr::zuruecksetzen);
    connect(m_uhr, &pihkx::Pruefungsuhr::zustandGeaendert, this, &PruefungsTimer::aktualisiere);
    aktualisiere();
}

void PruefungsTimer::stapeln()
{
    auto *lay = qobject_cast<QGridLayout *>(layout());
    for (QWidget *w : {static_cast<QWidget *>(m_anzeige), static_cast<QWidget *>(m_balken),
                       static_cast<QWidget *>(m_ueberzogen), static_cast<QWidget *>(m_start),
                       static_cast<QWidget *>(m_reset)})
        lay->removeWidget(w);
    for (int c = 0; c < 4; ++c)
        lay->setColumnStretch(c, 0);
    QFont f = m_anzeige->font();
    f.setPointSizeF(font().pointSizeF() * 3.2);
    m_anzeige->setFont(f);
    m_anzeige->setMinimumWidth(0);
    m_anzeige->setAlignment(Qt::AlignCenter);
    m_ueberzogen->setMinimumWidth(0);
    m_ueberzogen->setAlignment(Qt::AlignCenter);
    m_ueberzogen->setWordWrap(true);
    lay->addWidget(m_anzeige, 0, 0, 1, 4);
    lay->addWidget(m_balken, 1, 0, 1, 4);
    lay->addWidget(m_ueberzogen, 2, 0, 1, 4);
    lay->addWidget(m_start, 3, 1);
    lay->addWidget(m_reset, 3, 2);
    lay->setColumnStretch(0, 1);
    lay->setColumnStretch(3, 1);
}

void PruefungsTimer::changeEvent(QEvent *e)
{
    QWidget::changeEvent(e);
    if (e->type() == QEvent::PaletteChange)
        aktualisiere();   // Hell/Dunkel gewechselt
}

void PruefungsTimer::aktualisiere()
{
    const int s = m_uhr->sekunden();
    const int soll = m_uhr->sollSekunden();
    const int ueber = s - soll;
    if (m_uhr->laeuft() && !m_takt->isActive())
        m_takt->start();
    else if (!m_uhr->laeuft() && m_takt->isActive())
        m_takt->stop();

    m_balken->setRange(0, soll);
    m_balken->setValue(qMin(s, soll));
    const char *farbe = ueber >= 0 ? "#d63b3b" : (s >= soll * 8 / 10 ? "#d98a00" : "#1f9d55");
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
                                  .arg(mmss(ueber), mmss(soll)));
    else
        m_ueberzogen->setText(tr("Soll %1, noch %2").arg(mmss(soll), mmss(-ueber)));

    m_start->setText(m_uhr->laeuft() ? tr("Stopp") : (s > 0 ? tr("Weiter") : tr("Start")));
    m_reset->setEnabled(!m_uhr->laeuft() && s > 0);
}
