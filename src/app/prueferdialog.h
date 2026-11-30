// PIHKX – Dialog „Prüfer und Ausschüsse“
//
// Arbeitet auf einer Kopie der Prüferliste: „Abbrechen“ verwirft alle
// Änderungen, erst „OK“ übernimmt sie.
#pragma once

#include "pruefer.h"

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class QPushButton;

class PrueferDialog : public QDialog {
    Q_OBJECT
public:
    PrueferDialog(const pihkx::PrueferListe &liste, const QString &regelwerkVorauswahl, QWidget *parent = nullptr);

    const pihkx::PrueferListe &liste() const { return m_liste; }

    void reject() override;
    void accept() override;

private:
    QWidget *baueSeitePruefer();
    QWidget *baueSeiteAusschuesse();

    void fuellePrueferListe(const QString &auswahlId = QString());
    void zeigePruefer();
    void prueferGeaendert();
    void neuerPruefer();
    void loeschePruefer();

    void fuelleAusschussListe(const QString &auswahlId = QString());
    void zeigeAusschuss();
    void ausschussGeaendert();
    void fuelleMitglieder();
    void mitgliedUmgeschaltet(const QString &id, bool an);
    void verschiebeMitglied(int richtung);
    void neuerAusschuss();
    void loescheAusschuss();

    QString aktuellePrueferId() const;
    QString aktuelleAusschussId() const;

    pihkx::PrueferListe m_liste;
    QString m_regelwerkVorauswahl;
    bool m_geaendert = false;
    bool m_fuelle = false;

    // Seite Prüfer
    QListWidget *m_prueferListe = nullptr;
    QLineEdit *m_name = nullptr;
    QComboBox *m_gruppe = nullptr;
    QLineEdit *m_telFirma = nullptr;
    QLineEdit *m_telPrivat = nullptr;
    QLineEdit *m_email = nullptr;
    QPlainTextEdit *m_bemerkung = nullptr;
    QLabel *m_inAusschuessen = nullptr;
    QWidget *m_prueferFormular = nullptr;
    QPushButton *m_prueferLoeschen = nullptr;

    // Seite Ausschüsse
    QListWidget *m_ausschussListe = nullptr;
    QLineEdit *m_ausschussName = nullptr;
    QComboBox *m_ausschussRegelwerk = nullptr;
    QListWidget *m_mitglieder = nullptr;
    QWidget *m_ausschussFormular = nullptr;
    QPushButton *m_ausschussLoeschen = nullptr;
};
