#include "pdfausgabe.h"

#include <QAbstractTextDocumentLayout>
#include <QFileInfo>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QTextDocument>

namespace pihkx {

int schreibeAusgabeblattPdf(AusgabeblattArt art, const Pruefling &p, const QString &programmVersion,
                            const QString &pfad, double *schriftPt)
{
    QPdfWriter pdf(pfad);
    pdf.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Portrait, QMarginsF(12, 10, 12, 10),
                                  QPageLayout::Millimeter));
    pdf.setResolution(300);
    pdf.setTitle(QFileInfo(pfad).completeBaseName());
    pdf.setCreator(QStringLiteral("PIHKX %1").arg(programmVersion));

    // Dokument direkt auf das PDF-Gerät layouten: dann stimmt die Seitenzahl
    // schon vor dem Drucken, und es kommen keine Seitenzahlen hinzu.
    QTextDocument doc;
    doc.documentLayout()->setPaintDevice(&pdf);
    doc.setDocumentMargin(0);
    doc.setPageSize(pdf.pageLayout().paintRectPixels(pdf.resolution()).size());

    // Von der Normalgröße schrittweise verkleinern, bis das Blatt auf eine Seite passt
    const double groessen[] = {9.0, 8.5, 8.0, 7.5, 7.0, 6.5};
    double gewaehlt = groessen[0];
    for (double pt : groessen) {
        gewaehlt = pt;
        doc.setHtml(ausgabeblattHtml(art, p, programmVersion, pt));
        if (doc.pageCount() <= 1)
            break;
    }
    if (schriftPt)
        *schriftPt = gewaehlt;
    doc.print(&pdf);
    return QFileInfo::exists(pfad) ? doc.pageCount() : 0;
}

int schreibeBerichtPdf(const BerichtDaten &daten, const QString &programmVersion, const QString &pfad)
{
    QPdfWriter pdf(pfad);
    pdf.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Landscape, QMarginsF(12, 10, 12, 10),
                                  QPageLayout::Millimeter));
    pdf.setResolution(300);
    pdf.setTitle(QFileInfo(pfad).completeBaseName());
    pdf.setCreator(QStringLiteral("PIHKX %1").arg(programmVersion));
    QTextDocument doc;
    doc.setHtml(berichtHtml(daten, programmVersion));
    // ohne eigene Seitengröße: print() bricht selbst um, wiederholt den Tabellenkopf
    // (thead) und setzt Seitenzahlen
    doc.print(&pdf);
    if (!QFileInfo::exists(pfad))
        return 0;
    return 1;
}

} // namespace pihkx
