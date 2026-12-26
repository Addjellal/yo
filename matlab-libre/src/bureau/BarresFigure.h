// BarresFigure.h — les barres d'outils qu'un programme pose dans une figure
// (« uitoolbar », BarresApp.cpp), sous celles de la fenêtre.
//
// Les propriétés d'un outil qui change se posent sur place ; un outil ajouté,
// retiré ou rangé autrement refait les barres.
#pragma once

#include <QObject>
#include <QPixmap>
#include <QPointF>
#include <functional>
#include <map>
#include <vector>

#include "matlibre/Controles.h"

class QAction;
class QMainWindow;
class QToolBar;

class BarresFigure : public QObject {
    Q_OBJECT
public:
    // Les barres vont en haut de FENETRE ; HOTE est la zone de dessin de la
    // figure, où s'ouvrent les menus contextuels.
    BarresFigure(QMainWindow* fenetre, QWidget* hote);

    void appliquer(const matlibre::Figure& figure);
    // OU dit quel point de la figure se voit en un point de HOTE : elle défile.
    void situer(std::function<QPointF(const QPointF&)> ou) { ou_ = std::move(ou); }
    // Ce que toutes prennent en haut de la fenêtre, en pixels.
    int hauteur() const;
    // La barre et l'action d'un outil (les tests les essaient).
    QToolBar* barre(int identifiant) const;
    QAction* action(int identifiant) const;
    // L'image d'un outil, dans un carré de 16 pixels de côté.
    static QPixmap image(const matlibre::Controle& c);

signals:
    void evenement(const matlibre::EvenementControle& e);

protected:
    bool eventFilter(QObject* objet, QEvent* evenement) override;

private:
    struct Outil {
        QAction* action = nullptr;
        QAction* trait = nullptr;   // le séparateur à sa gauche
        bool connu = false;
        std::uint64_t revision = 0;
    };
    void construire(const std::vector<const matlibre::Controle*>& tous);
    void regler(const matlibre::Controle& c);

    QMainWindow* fenetre_;
    QWidget* hote_;
    std::function<QPointF(const QPointF&)> ou_;
    int figure_ = 0;
    std::vector<std::vector<int>> structure_;
    std::map<int, QToolBar*> barres_;
    std::map<int, Outil> outils_;
};
