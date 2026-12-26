// MenusFigure.h — les menus qu'un programme pose dans une figure : ceux
// d'« uimenu » dans la barre de sa fenêtre, ceux d'« uicontextmenu » là où le
// modèle dit de les ouvrir (MenusApp.cpp).
//
// Les propriétés d'un menu qui change se posent sur place, même pendant
// qu'il est déplié ; un menu ajouté, retiré ou rangé autrement refait tout.
#pragma once

#include <QMenu>
#include <QMenuBar>
#include <QObject>
#include <QPointF>
#include <functional>
#include <map>
#include <utility>
#include <vector>

#include "matlibre/Controles.h"

// Un menu dont chaque ligne peut avoir sa couleur et son infobulle.
class MenuApp : public QMenu {
    Q_OBJECT
public:
    using QMenu::QMenu;

protected:
    void initStyleOption(QStyleOptionMenuItem* option, const QAction* action) const override;
    bool event(QEvent* e) override;
};

class BarreMenus : public QMenuBar {
    Q_OBJECT
public:
    using QMenuBar::QMenuBar;

protected:
    void initStyleOption(QStyleOptionMenuItem* option, const QAction* action) const override;
    bool event(QEvent* e) override;
};

class MenusFigure : public QObject {
    Q_OBJECT
public:
    // Les menus vont dans BARRE ; un menu contextuel s'ouvre dans HOTE, la
    // zone de dessin de la figure.
    MenusFigure(QMenuBar* barre, QWidget* hote, QObject* parent);

    // PRIS : les lettres que les menus d'office gardent pour eux.
    void appliquer(const matlibre::Figure& figure, const QString& pris);
    // OU dit où se voit, dans HOTE, un point de la figure : elle défile.
    void situer(std::function<QPointF(double, double)> ou) { ou_ = std::move(ou); }
    // Vrai si la barre montre au moins un menu du programme.
    bool dansLaBarre() const;
    // L'action d'un menu, et le menu contextuel (les tests les essaient).
    QAction* action(int identifiant) const;
    QMenu* menuContexte(int identifiant) const;

signals:
    void evenement(const matlibre::EvenementControle& e);

private:
    struct Ligne {
        QAction* action = nullptr;
        QAction* trait = nullptr;    // le séparateur au-dessus
        QMenu* menu = nullptr;       // ce qu'elle déplie
        int parent = 0;
    };
    void construire(const std::vector<const matlibre::Controle*>& menus);
    Ligne creerLigne(int identifiant, int parent, QMenu* porteur, bool deplie);
    void retirer(Ligne& ligne);
    void regler(const matlibre::Controle& c, QString& pris);
    void ouvrir(const matlibre::Controle& c);
    void dire(int identifiant, const char* action);

    QMenuBar* barre_;
    QWidget* hote_;
    std::function<QPointF(double, double)> ou_;
    int figure_ = 0;
    std::vector<std::vector<int>> structure_;
    std::map<int, Ligne> lignes_;
    std::map<int, QMenu*> contextes_;
    std::map<int, int> ouvertures_;   // le nombre déjà montré
};
