// ChampDate.h — le widget d'« uidatepicker » : un champ de texte, et le
// calendrier que son bouton déplie.
#pragma once

#include <QLineEdit>

#include "matlibre/Graphique.h"

class QCalendarWidget;
class QToolButton;

class ChampDate : public QLineEdit {
    Q_OBJECT
public:
    explicit ChampDate(QWidget* parent);
    void montrer(const matlibre::Controle& c);
    // Le calendrier et le bouton qui le déplie (les tests les cliquent).
    QCalendarWidget* calendrier() const { return calendrier_; }
    QToolButton* bouton() const { return bouton_; }
    // On ne peut pas choisir ce jour-là.
    bool exclu(const QDate& jour) const;

signals:
    // Un jour pris dans le calendrier, compté comme datenum.
    void choisi(double jour);

protected:
    void resizeEvent(QResizeEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    void deplier();
    void prendre(const QDate& jour);
    matlibre::Controle c_;
    QToolButton* bouton_;
    QCalendarWidget* calendrier_;
};
