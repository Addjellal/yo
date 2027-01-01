// CoucheControles.h — les uicontrol d'une figure en vrais widgets Qt.
//
// La figure du moteur (Graphique.h, struct Controle) dit ce qu'il faut
// montrer ; cette couche crée les widgets correspondants par-dessus la
// vue qui peint les axes, les tient à jour, et renvoie les gestes de
// l'utilisateur (EvenementControle) sans rien écrire elle-même dans le
// modèle : c'est le fil de calcul qui les applique, puis lance le rappel.
//
// Le geste de l'utilisateur prévaut : un widget n'est réécrit que lorsque
// le programme a touché au contrôle (sa révision a changé), et jamais
// pendant qu'on le manipule — un curseur tenu, un champ en cours de frappe.
#pragma once

#include <QObject>
#include <QPointer>
#include <QSet>
#include <QWidget>
#include <cstdint>
#include <map>

#include "matlibre/Controles.h"

class QScrollBar;
class QWheelEvent;
class VueFigure;

class CoucheControles;

// Prend les clics droits des composants pour ContextMenu.
class GuetteurClicDroit : public QObject {
    Q_OBJECT
public:
    explicit GuetteurClicDroit(CoucheControles* couche);

protected:
    bool eventFilter(QObject* objet, QEvent* evenement) override;

private:
    CoucheControles* couche_;
};

class CoucheControles : public QObject {
    Q_OBJECT
public:
    CoucheControles(QWidget* hote, QObject* parent = nullptr);

    // Met les widgets d'accord avec la figure : crée, règle, retire.
    void appliquer(const matlibre::Figure& figure);
    // La boîte d'« uiprogressdlg » a avancé, sans que la figure soit renvoyée.
    void suivreProgres(const matlibre::Controle& c);
    // « focus(c) ». Une boîte modale garde le clavier ; il va au composant
    // quand elle s'en va.
    void donnerFocus(int controle);
    // Le widget d'un contrôle (les tests le cliquent), nul s'il n'y en a pas.
    QWidget* widget(int identifiant) const;
    bool vide() const { return entrees_.empty(); }
    // Un clic droit au point OU de W : dit au moteur ce qu'il a touché. Vrai
    // si le menu de Qt ne doit pas s'ouvrir.
    bool clicDroit(QWidget* w, const QPoint& ou);
    // Où se voit le point (X, Y) de la figure, compté comme CurrentPoint
    // depuis le coin inférieur gauche de ce qui défile.
    QPointF pointVu(double x, double y) const;
    // L'inverse : le point de la figure qui se voit en VU.
    QPointF pointFigure(const QPointF& vu) const;

signals:
    void evenement(const matlibre::EvenementControle& e);
    // La vue d'un « uiaxes », ou des axes d'un panneau, vient de naître : ses
    // gestes sont à brancher comme ceux de la vue de la figure.
    void vueCreee(VueFigure* vue);

protected:
    bool eventFilter(QObject* objet, QEvent* evenement) override;

private:
    struct Entree {
        QPointer<QWidget> widget;
        matlibre::Controle modele;
        std::uint64_t revisionVue = ~0ULL;
        // Un champ dont l'utilisateur a changé le texte sans le valider.
        bool modifie = false;
        // Le dernier « scroll » que ce composant a suivi.
        unsigned defilementSuivi = 0;
    };
    // Un conteneur qui défile : où l'utilisateur l'a mis, ce qu'on en voit,
    // et ses barres.
    struct Glisse {
        bool connue = false;
        matlibre::EtatDefilement etat;
        matlibre::VueDefilement vue;
        QPointer<QScrollBar> verticale, horizontale;
        // Ce que la molette a tourné sans faire un pixel.
        int reste = 0;
    };

    QWidget* creer(const matlibre::Controle& c, QWidget* parent);
    void brancher(int identifiant, QWidget* w, matlibre::GenreControle genre);
    void poserValeurs(Entree& e);
    void poserApparence(Entree& e);
    void disposer();
    // Les axes que portent un panneau, un groupe ou un onglet : une vue par
    // conteneur, sous les contrôles qu'il porte aussi.
    void poserAxesConteneurs(const matlibre::Figure& figure);
    void placerVuesConteneurs();
    QWidget* parentDe(const matlibre::Controle& c) const;
    void oublier(QWidget* w);
    QRect zoneInterieure(QWidget* conteneur) const;
    bool manipule(const Entree& e) const;
    void envoyerTexte(int identifiant);
    void envoyerValeur(int identifiant, const std::vector<double>& valeur,
                       bool doubleClic = false, bool enCours = false);

    // Les composants d'« uifigure » (CoucheApp.cpp).
    QWidget* creerApp(const matlibre::Controle& c, QWidget* parent);
    void poserValeursApp(Entree& e);
    void poserApparenceApp(Entree& e);
    void poserAxesApp(const matlibre::Figure& figure);
    std::string fondDe(const matlibre::Controle& c, const std::string& figure) const;
    void disposerApp();
    // Le défilement (Scrollable, scroll).
    matlibre::EtatDefilement defilementVu(int conteneur, const matlibre::EtatDefilement& modele);
    void poserBarres(int conteneur, QWidget* w, const QRect& zone);
    void glisser(int conteneur);
    bool rouler(QObject* objet, const QWheelEvent& e);
    void suivreDefilement(Entree& e);
    void poserOngletsApp(Entree& e);
    void foyerNombre(QObject* objet, bool entre);
    void envoyerPassage(int identifiant, const QString& texte);
    // Un geste sur la partie CIBLE d'un composant : un nœud d'arbre.
    void envoyerAction(int identifiant, const char* action, int cible,
                       const std::vector<double>& valeur = {}, const QString& texte = QString());
    // Le point OU du widget d'un composant, en pixels : [x y] depuis le coin
    // inférieur gauche de son parent, puis de l'écran principal.
    std::vector<double> lieuClic(int identifiant, const QPoint& ou) const;
    // La ligne, la case ou le nœud sous ce point, pour ce même événement.
    void detaillerClic(const Entree& e, const QPoint& ou,
                       matlibre::EvenementControle& clic) const;
    void guetter(Entree& e);

    bool boiteOuverte() const;
    void rendreFocus();

    QWidget* hote_;
    GuetteurClicDroit* guetteur_;
    int focusAttendu_ = 0;   // le composant à qui le clavier est promis
    int figure_ = 0;
    bool application_ = false;   // une fenêtre d'« uifigure »
    std::map<int, Entree> entrees_;
    std::map<int, Glisse> glisses_;   // la fenêtre porte le numéro 0
    matlibre::EtatDefilement defilementFigure_;
    // Les nœuds des arbres : ils n'ont pas de widget, leur arbre les montre.
    std::vector<matlibre::Controle> noeuds_;
    std::map<int, QPointer<VueFigure>> vuesConteneurs_;
    // Les widgets « inactive » : visibles, mais qui avalent souris et
    // clavier sans rien faire.
    QSet<QObject*> inactifs_;
};
