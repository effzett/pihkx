// PIHKX – Ankreuzfeld ohne Text für Tabellen und Listen
#pragma once

#include <QCheckBox>
#include <QSize>

// Der Windows-11-Stil von Qt 6.8 zeichnet das Kästchen einer QCheckBox ohne Text
// breiter als ihre sizeHint(): im Layout auf genau diese Größe gesetzt, wird es
// rechts abgeschnitten. Etwas Luft ringsum verhindert das; auf anderen Systemen
// bleibt das Kästchen nur minimal weiter vom Rand entfernt.
inline QCheckBox *ankreuzfeld(QWidget *parent)
{
    auto *box = new QCheckBox(parent);
    box->ensurePolished();
    box->setMinimumSize(box->sizeHint() + QSize(10, 4));
    return box;
}
