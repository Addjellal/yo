// Toile.h — ce sur quoi une figure se dessine.
//
// Une figure se dessine deux fois : en SVG, pour « print », « saveas » et
// les captures, et dans la fenêtre du bureau. Les deux rendus étaient deux
// copies du même dessin, écrites l'une à côté de l'autre, et s'écartaient :
// la fenêtre plaçait la légende, les marges et la barre de couleurs à sa
// façon, et chaque nouveauté — un texte incliné, une barre de couleurs en
// bas — était à écrire deux fois.
//
// Le dessin est donc fait une seule fois, par « dessinerFigure », sur une
// Toile : quelques primitives — traits, polygones, rectangles, cercles,
// textes, découpe. ToileSVG les écrit en SVG ; la toile du bureau les
// peint avec QPainter. La mise en page, les graduations, la légende ne
// connaissent que la Toile.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "matlibre/Graphique.h"

namespace matlibre {

// Un trait : sa couleur (« #RRGGBB », un nom SVG), son épaisseur en
// pixels, son motif — « - », « -- », « : », « -. » — et, pour le SVG, une
// classe de la feuille de style (« axe », « grille ») qui remplace alors
// couleur et épaisseur.
struct Trait {
    std::string couleur = "#222";
    double epaisseur = 1;
    std::string motif = "-";
    std::string classe;
    double opacite = 1;
};

// Un morceau de texte. L'interpréteur TeX coupe un texte en morceaux :
// un indice, un exposant, une lettre grecque en italique… NIVEAU compte
// les exposants (positif) et les indices (négatif) ; ECHELLE est la taille
// relative à celle du texte.
struct Morceau {
    std::string texte;
    int niveau = 0;
    bool italique = false;
    bool gras = false;
    double echelle = 1.0;
    // Vide : la couleur du texte ; sinon celle de « \color{...} ».
    std::string couleur;
};

struct StyleTexte {
    // La taille en pixels. EXPLICITE : imposée par le programme — le SVG ne
    // l'écrit qu'alors, la feuille de style donnant celle par défaut.
    double taille = 12;
    bool tailleExplicite = false;
    // Vide : la couleur par défaut des textes.
    std::string couleur;
    // Le point d'ancrage, sur la ligne de base : à gauche, au centre, à
    // droite (« l », « c », « r »).
    char ancre = 'l';
    // En degrés, dans le sens trigonométrique, autour du point d'ancrage :
    // 90 écrit de bas en haut, comme une étiquette d'ordonnées.
    double angle = 0;
    bool gras = false, italique = false;
    std::string police;   // vide : Helvetica
    // Une classe de la feuille de style du SVG (« titre »).
    std::string classe;
    // La boîte du texte (dessin::ecrireTexte) : son fond, son bord et sa
    // marge, en pixels.
    std::string fond = "none";
    bool borde = false;
    Trait bord;
    double marge = 0;
};

// Où le dessin a posé un axe, et ce qu'il y montre : la boîte en pixels,
// les bornes réellement tracées (après l'arrondi automatique et « axis
// equal »), les échelles. La fenêtre de figure s'en sert pour traduire la
// souris en coordonnées — zoom, déplacement, rotation.
struct CadreAxe {
    int identifiant = 0;
    double gauche = 0, haut = 0, droite = 0, bas = 0;
    double xmin = 0, xmax = 1, ymin = 0, ymax = 1;
    bool logX = false, logY = false, xInverse = false, yInverse = false;
    // Le second axe des ordonnées (« yyaxis »), quand il y en a un.
    bool deuxOrdonnees = false, logYDroite = false;
    double yminDroite = 0, ymaxDroite = 1;
    // En perspective, seule la boîte compte : la souris y tourne la vue.
    bool espace = false;
    double azimut = 0, elevation = 90;
    // En perspective, la projection telle que le dessin l'a faite : les
    // bornes et le sens de chaque axe, la demi-longueur de la boîte, les
    // lignes de viewmtx, l'échelle et le centre en pixels. C'est ce qui
    // ramène un clic aux données.
    double bornes[3][2] = {{0, 1}, {0, 1}, {0, 1}};
    bool inverse[3] = {false, false, false};
    double demi[3] = {0.5, 0.5, 0.5};
    double vue[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    double echelleX = 1, echelleY = 1, cx = 0, cy = 0;
};

// Un point des données vers les pixels de l'axe que le cadre décrit (à
// droite : l'échelle de droite de « yyaxis »). Faux pour un point non fini
// ou hors d'une échelle logarithmique.
bool pixelDuPoint(const CadreAxe& c, double x, double y, double z, double& px, double& py,
                  bool droite = false);
// Le point des données sous un pixel, comme le rend « ginput » : pour un
// axe plan, l'abscisse et l'ordonnée, prolongées hors des bornes ; en
// perspective, le point avant de la boîte sur la ligne de visée (la
// première ligne de CurrentPoint), son plan médian hors de la boîte.
void pointDuPixel(const CadreAxe& c, double px, double py, double sortie[3]);
// Le point de données le plus proche d'un clic, parmi les séries de
// l'axe qui portent des bulles (courbes, nuages, tiges, escaliers, barres,
// surfaces) : la série, par son identifiant, et le rang du point. Faux si
// rien n'est à moins de quelques pixels.
bool pointVise(const Axes& a, const CadreAxe& c, double px, double py, int& serie,
               std::size_t& indice);

class Toile {
public:
    virtual ~Toile() = default;

    // La largeur qu'occupera un texte : ce qui dimensionne une légende,
    // une marge d'étiquettes.
    virtual double largeur(const std::vector<Morceau>& texte, double taille,
                           bool gras = false) const = 0;

    virtual void ligne(double x1, double y1, double x2, double y2, const Trait& trait) = 0;
    // Une ligne brisée ; un point non fini la coupe.
    virtual void polyligne(const std::vector<double>& x, const std::vector<double>& y,
                           const Trait& trait) = 0;
    // Un polygone fermé, rempli de FOND (« none » : creux), d'opacité
    // OPACITE, bordé de BORD (nul : sans bord).
    virtual void polygone(const std::vector<double>& x, const std::vector<double>& y,
                          const std::string& fond, double opacite, const Trait* bord) = 0;
    virtual void rectangle(double x, double y, double largeur, double hauteur,
                           const std::string& fond, double opacite, const Trait* bord) = 0;
    virtual void cercle(double cx, double cy, double rayon, const std::string& fond,
                        const Trait* bord) = 0;
    virtual void texte(double x, double y, const std::vector<Morceau>& texte,
                       const StyleTexte& style) = 0;

    // Ce qui suit est découpé au rectangle, jusqu'à finDecoupe.
    virtual void decouper(double x, double y, double largeur, double hauteur) = 0;
    virtual void finDecoupe() = 0;
    // Un groupe nommé : le SVG l'écrit, la fenêtre l'ignore.
    virtual void groupe(const std::string& classe) { (void)classe; }
    virtual void finGroupe() {}
    // Un axe vient d'être posé : le SVG l'ignore, la fenêtre le retient, et
    // la toile tramée le donne à qui le demande (getframe).
    virtual void cadreAxe(const CadreAxe& cadre) {
        if (cadres) cadres->push_back(cadre);
    }
    std::vector<CadreAxe>* cadres = nullptr;
};

// Une toile tramée de LARGEUR × HAUTEUR pixels de figure, ECHELLE pixels
// d'image par pixel de figure (ToileImage.cpp) : DESSIN y peint, l'image
// est rendue. C'est ce que fait tramerFigure ; les tests du tramage
// passent par là.
ImageRVB tramer(int largeur, int hauteur, double echelle,
                const std::function<void(Toile&)>& dessin);

// Où le dessin pose chaque axe de la figure, sans rien peindre.
std::vector<CadreAxe> cadresFigure(const Figure& figure);
// Le cadre d'un axe, même dans un panneau caché ou un onglet qu'on ne voit pas :
// celui qu'il aura une fois montré. Faux si l'axe n'a pas la place d'un dessin.
bool cadreDeLAxe(const Figure& figure, const Axes& a, CadreAxe& cadre);

// La place d'un axe telle que ses textes, sa légende et sa barre de couleurs
// la laissent (page Axes Properties), en fractions de son conteneur, dont la
// taille est donnée en pixels.
struct PlaceAxe {
    double boite[4] = {0, 0, 1, 1};     // InnerPosition : gauche, bas, largeur, hauteur
    double contour[4] = {0, 0, 1, 1};   // OuterPosition
    double textes[4] = {0, 0, 0, 0};    // TightInset : gauche, bas, droite, haut
    double largeur = 0, hauteur = 0;
};
PlaceAxe placeAxe(const Figure& figure, const Axes& a);

// Le rectangle [gauche bas largeur hauteur] d'un texte posé par TEXT, sans
// sa marge, dans l'unité de sa Position ; faux si l'axe n'a pas de place.
bool etendueTextePose(const Figure& figure, const Axes& a, const Serie& s, double sortie[4]);
// Donne à un texte posé une autre unité (« Units ») : il reste où il est.
void changerUniteTexte(const Figure& figure, const Axes& a, Serie& s, const std::string& unite);

// Dessine la figure sur la toile, à la taille donnée en pixels.
void dessinerFigure(const Figure& figure, Toile& toile, int largeur, int hauteur);

// Les morceaux d'un texte : un seul morceau sans interprète, ceux que
// donne le TeX de MATLAB sinon (Tex.cpp).
std::vector<Morceau> morceauxTexte(const std::string& texte, bool tex = true);
// Selon la propriété « Interpreter » de MATLAB : 'tex' (le défaut),
// 'none' (le texte tel quel) ou 'latex' (lu comme du TeX, sans dollars).
std::vector<Morceau> morceauxInterpretes(const std::string& texte,
                                         const std::string& interprete);

// La chasse d'un texte en Helvetica (Arial et Liberation Sans ont les
// mêmes), d'après les métriques AFM : ce que mesure la toile SVG.
double largeurHelvetica(const std::string& texte, double taille, bool gras = false);
double largeurMorceaux(const std::vector<Morceau>& texte, double taille, bool gras);

}  // namespace matlibre
