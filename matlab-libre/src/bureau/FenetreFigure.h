// FenetreFigure.h — une figure dans sa propre fenêtre, comme MATLAB.
//
// MATLAB n'affiche pas ses figures dans un onglet du bureau : chaque
// « figure » est une fenêtre à part, qu'on déplace, redimensionne, met
// côte à côte et ferme indépendamment. C'est ce qu'on fait ici.
#pragma once

#include <QMainWindow>

class QToolBar;
class QTimer;

#include "Moteur.h"
#include "VueFigure.h"

class CoucheControles;
class BarresFigure;
class MenusFigure;
class QMenu;

class FenetreFigure : public QMainWindow {
    Q_OBJECT
public:
    explicit FenetreFigure(int numero, QWidget* parent = nullptr);

    void definirFigure(const FigureCopiee& figure);
    int numero() const { return numero_; }
    VueFigure* vue() const { return vue_; }
    CoucheControles* controles() const { return couche_; }
    MenusFigure* menus() const { return menus_; }
    BarresFigure* barres() const { return barres_; }

signals:
    void fermee(int numero);
    // Un zoom, un déplacement ou une rotation faits à la souris.
    void vueReglee(const ReglageVue& reglage);
    // Un point pour ginput, une bulle de données posée d'un clic.
    void pointSaisi(const PointSaisi& point);
    void bulleDemandee(const DemandeBulle& demande);
    // Un geste sur un uicontrol, que le fil de calcul appliquera.
    void evenementControle(const matlibre::EvenementControle& e);
    // La croix d'une figure dont CloseRequestFcn est posé : la fenêtre
    // reste, le programme décide.
    void fermetureDemandee(int numero);

protected:
    void showEvent(QShowEvent* evenement) override;
    void closeEvent(QCloseEvent* evenement) override;
    bool eventFilter(QObject* objet, QEvent* evenement) override;

private slots:
    void enregistrerImage();
    void copierImage();

private:
    int numero_;
    VueFigure* vue_;
    CoucheControles* couche_;
    // Les menus du programme, et celui d'office, que MenuBar montre.
    MenusFigure* menus_;
    QMenu* fichier_;
    void poserMenus(const matlibre::Figure& f);
    BarresFigure* barres_;   // les barres d'outils du programme
    void poserBarres(const matlibre::Figure& f);
    // La fenêtre grandit de PIXELS : une barre se prend hors de Position.
    void grandir(int pixels);
    VueFigure::Outil outil_ = VueFigure::Outil::Aucun;   // celui qui est coché
    QToolBar* barre_ = nullptr;
    QToolBar* outils_ = nullptr;
    bool fermetureGeree_ = false;
    // La fenêtre a pris la taille que la figure demande (Position) : une
    // fois, à la première copie qui porte des contrôles.
    bool tailleAjustee_ = false;
    void placer();
    QList<VueFigure*> vues() const;
    void brancherVue(VueFigure* vue);
    bool application_ = false;   // une fenêtre d'« uifigure »
    std::string etatFenetre_ = "normal";
    bool aPlacer_ = false;
    QRect place_;   // la dernière Position qu'un programme a donnée
    // La taille d'une fenêtre d'application, dite au programme quand elle
    // s'est posée : « Position », la grille et SizeChangedFcn la suivent.
    void direTaille();
    QTimer* repos_;
    unsigned revisionPlace_ = 0;
    QSize tailleDite_;
    unsigned revisionDite_ = 0;
    // L'outil que le programme a choisi (« zoom on ») la dernière fois
    // qu'on l'a lu : la barre ne suit que ses changements, pour ne pas
    // défaire un outil choisi à la main.
    std::string outilProgramme_;
};
