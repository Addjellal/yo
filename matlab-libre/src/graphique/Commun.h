// Commun.h — ce que partagent le dessin plan (Dessin.cpp) et celui de
// l'espace (Espace.cpp) : traits, textes, marqueurs, couleurs des points.
#pragma once

#include <array>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "matlibre/Toile.h"

namespace matlibre {
namespace dessin {

extern const double PI;

// Le trait des axes et des graduations, celui de la grille, et un trait
// quelconque.
Trait traitAxe();
Trait traitGrille();
Trait trait(const std::string& couleur, double epaisseur, const std::string& motif = "-");

// Un texte sans interprète, en un seul morceau.
std::vector<Morceau> simple(const std::string& texte);
// Un texte dont les lignes sont séparées par des sauts de ligne, ancré en
// (X, Y). VERTICAL dit où passe Y : 'm' au milieu du bloc, 't' au-dessus de
// la première ligne, 'c' au sommet de ses capitales, 'b' sous la dernière
// ligne, 'l' sur la ligne de base de la dernière, 'p' sur celle de la
// première.
void ecrireTexte(Toile& toile, double x, double y, const std::string& texte,
                 const std::string& interprete, const StyleTexte& style, char vertical);
int nombreLignes(const std::string& texte);
// Le rectangle qu'il occupe, tourné avec lui autour de (X, Y) : gauche,
// droite, haut et bas comptés depuis ce point, sans la marge.
using Mesure = std::function<double(const std::vector<Morceau>&, double taille, bool gras)>;
void etendueTexte(const Mesure& largeur, const std::string& texte,
                  const std::string& interprete, const StyleTexte& style, char vertical,
                  double boite[4]);
// Ce que l'aspect impose au style d'office, et à VERTICAL.
void appliquerAspect(const AspectTexte& a, StyleTexte& style, char& vertical);
// Le titre ou l'étiquette CIBLE de l'axe, s'il y en a : STYLE et VERTICAL
// sont ceux d'office, que son aspect complète.
void dessinerTexteAxe(Toile& toile, const Axes& a, const std::string& cible, double x, double y,
                    StyleTexte style, char vertical);
// Un texte posé par TEXT, ancré au pixel (X, Y), et son style.
void ecrireTextePose(Toile& toile, const Serie& s, double x, double y);
void styleTextePose(const Serie& s, StyleTexte& style, char& vertical);
// Les pixels de l'unité UNITES d'un texte, autre que 'data', en largeur et
// en hauteur ; et la position (X, Y) dans cette unité, en pixels de la
// figure. BOITE : gauche, haut, droite et bas de l'axe.
void pixelsParUnite(const std::string& unites, const double boite[4], double& enX, double& enY);
void placeEnUnites(const std::string& unites, double x, double y, const double boite[4],
                   double& px, double& py);
extern const double INTERLIGNE;   // en fraction de la taille
// La taille d'office du titre commun (« sgtitle »), que sa page laisse au
// système.
constexpr double TITRE_COMMUN = 17;
// L'étiquette d'une graduation : 10 puissance n sur un axe logarithmique.
std::vector<Morceau> etiquetteGraduation(double v, bool log);
// L'étiquette de la graduation V, de rang RANG sur l'axe : imposée, ou V.
std::vector<Morceau> texteGraduation(const Axes& a, char axe, std::size_t rang, double v,
                                     bool log);

// Un marqueur de MATLAB en (PX, PY) : BORD et FACE sont des couleurs, FACE
// pouvant valoir « none ».
void dessinerMarqueur(Toile& toile, const FormeMarqueur& f, double px, double py,
                      const std::string& bord, const std::string& face);
// Les couleurs de bord et de face des marqueurs d'une courbe.
void couleursMarqueur(const Serie& s, const std::string& couleur, std::string& bord,
                      std::string& face);
// Une couleur « rgb(r,v,b) ».
std::string rvb(int r, int v, int b);
// La couleur du point K d'un nuage, et le bord et la face de son marqueur.
std::string couleurPoint(const std::vector<double>& palette, double cmin, double cmax,
                         const Serie& s, std::size_t k);
void couleursPoint(const Serie& s, const std::string& couleur, std::string& bord,
                   std::string& face);

// Le repère de l'éclairage (Facettes.cpp) : les données ramenées à la
// boîte de l'axe — de -demi à +demi sur chaque axe, comme la projection de
// l'espace —, et la direction de l'observateur dans la boîte (la troisième
// ligne de viewmtx ; +z pour la vue de dessus).
struct Repere {
    double bas[3] = {0, 0, 0}, haut[3] = {1, 1, 1}, demi[3] = {0.5, 0.5, 0.5};
    bool inverse[3] = {false, false, false};
    double vue[3] = {0, 0, 1};
    // Le facteur qui mène une longueur des données dans la boîte.
    double echelle(int axe) const;
    double boite(int axe, double v) const;
};
// Un point des données vers l'écran, et sa profondeur.
using Projecteur = std::function<void(double x, double y, double z, double& sx, double& sy,
                                      double& profondeur)>;

// Une maille ou une face prête à peindre : des morceaux unis (un seul, ou
// le découpage d'un dégradé), et son bord — un contour d'une couleur, ou
// des segments de couleurs diverses.
struct Facette {
    struct Piece {
        std::vector<double> x, y;
        std::string couleur;
        bool joint = false;   // un morceau d'une face découpée
    };
    struct Segment {
        double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        std::string couleur;
    };
    double profondeur = 0;
    double opacite = 1, opaciteBord = 1;
    std::vector<Piece> pieces;
    std::vector<double> contourX, contourY;
    std::string couleurContour;
    std::vector<Segment> segments;
    double epaisseur = 0.5;
    std::string motif = "-";
};
// Les facettes d'une surface ou d'un patch : couleurs (flat, interp, une
// couleur), éclairage des lumières de l'axe.
void facettes(const Figure& figure, const Axes& a, const Serie& s, const Repere& rep,
              const Projecteur& ecran, std::vector<Facette>& sortie);
void dessinerFacette(Toile& toile, const Facette& f);
// Vrai si l'axe porte une lumière visible : les faces s'y éclairent.
bool axeEclaire(const Axes& a);

// Les bulles de données de la série S (Bulles.cpp), chacune au pixel que
// PIXEL donne à son point.
// CADRE : la boîte de l'axe (gauche, haut, droite, bas), dont une bulle
// sans Location imposée ne sort pas.
void dessinerBulles(Toile& toile, const Serie& s, const double cadre[4],
                    const std::function<bool(double, double, double, double&, double&)>& pixel);

// Un rectangle de la figure, en pixels, l'origine en haut.
struct Rectangle {
    double gauche = 0, haut = 0, droite = 0, bas = 0;
};
// Où les mosaïques de la figure posent ce qu'elles portent
// (PlaceMosaiques.cpp) : la boîte de chaque axe et de chaque mosaïque, sous
// son numéro, et celles des barres de couleurs et des légendes qui ont leur
// tuile, sous le numéro de leur axe. DEBORDS : ce qui déborde de la boîte d'une
// mosaïque, ses textes compris ; CACHEES : celles dont le conteneur ne se voit
// pas.
struct PlacesMosaiques {
    std::map<int, Rectangle> boites, barres, legendes;
    std::map<int, std::array<double, 4>> debords;
    std::set<int> cachees;
};
PlacesMosaiques placerMosaiques(const Figure& figure, const Toile& toile, double largeur,
                                double hauteur);

// Où un axe pose sa boîte et ce qui l'entoure (PlaceAxes.cpp), en pixels de
// la figure, l'origine en haut.
struct Disposition {
    bool visible = true;   // son conteneur se voit, et il a la place de se dessiner
    PlaceAxe place;
    double gauche = 0, haut = 0, droite = 0, bas = 0;   // la boîte
    double textes[4] = {0, 0, 0, 0};   // ce que ses textes prennent : gauche, bas, droite, haut
    double hautTitre = 0;              // le titre passe au-dessus
    double largeurEtiquettesY = 0, descenteX = 0;
    // Le second axe des ordonnées (« yyaxis ») : ses bornes et ses
    // graduations. DEHORSDROITE : ce que ses textes, ou ceux de l'espace,
    // prennent à droite de la boîte, avant la barre et la légende.
    double yminDroite = 0, ymaxDroite = 1, largeurDroite = 0, dehorsDroite = 0;
    std::vector<double> graduationsDroite;
    std::vector<EntreeLegende> entrees;
    std::vector<double> largeursEntrees;
    bool legendeDehors = false;
    double xLegende = 0, yLegende = 0, largeurLegende = 0, hauteurLegende = 0;
    BarreCouleurs barre;
    double largeurTextesBarre = 0;
    // La barre et la légende posées dans une tuile à elles (Layout.Tile), ou
    // sur un bord de la mosaïque : leur rectangle.
    const Rectangle* tuileBarre = nullptr;
    const Rectangle* tuileLegende = nullptr;
};
Disposition disposerAxe(const Figure& figure, const Axes& a, const Toile& toile, double largeur,
                        double hauteur, const PlacesMosaiques& mosaiques);
// Ce qui déborde de la boîte d'un axe — textes, légende et barre de couleurs
// posées dehors — à gauche, en bas, à droite et en haut, et la taille de sa
// barre (en travers) et de sa légende ; TUILE : la taille de la sienne.
struct Debords {
    double cotes[4] = {0, 0, 0, 0};
    double barreDebout = 0, barreCouchee = 0;
    double legende[2] = {0, 0};
};
Debords debordsAxe(const Figure& figure, const Axes& a, const Toile& toile,
                   const double tuile[2]);
// Ce que prend le titre commun d'un conteneur (« sgtitle »), en pixels.
double hauteurTitreCommun(const Figure& figure, int conteneur);
// La hauteur du sous-titre d'un axe, sous son titre.
double hauteurSousTitre(const Axes& a);
// Les textes des mosaïques et les titres communs.
void dessinerTextesMosaiques(const Figure& figure, Toile& toile, const PlacesMosaiques& places,
                             double largeur, double hauteur);

// Le dessin d'un axe en perspective (Espace.cpp), dans le cadre donné.
void dessinerEspace(const Figure& figure, const Axes& a, Toile& toile, int gauche, int droite,
                    int haut, int bas);

}  // namespace dessin
}  // namespace matlibre
