// PoigneesGraphiques.cpp — « ax.XTick = [...] », set(gca,…), get(gcf,…).
//
// MATLAB donne à ses figures et à ses axes des poignées dont on écrit les
// propriétés au point : « ax = gca; ax.XTick = [15 40 60] ». Une poignée
// n'est pas un objet de classe MATLAB : c'est une référence vers une
// figure et un axe, dont les propriétés vivent dans la figure. On la
// représente donc par un objet portant le nom de classe de MATLAB et deux
// champs cachés, et les crochets de l'interpréteur routent la lecture et
// l'écriture vers la figure elle-même.
#include <algorithm>
#include <array>
#include <map>
#include <mutex>
#include <cmath>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Creux.h"
#include "matlibre/Erreur.h"
#include "ControlesInternes.h"
#include "AspectTextes.h"
#include "Mosaiques.h"
#include "ObjetsTraces.h"
#include "matlibre/Controles.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Toile.h"

namespace matlibre {
namespace {

const char* CLASSE_AXES = "matlab.graphics.axis.Axes";
const char* CLASSE_FIGURE = "matlab.ui.Figure";
// Le titre et les etiquettes d'un axe sont des objets, dans MATLAB : on
// leur donne une poignee, avec le nom du texte qu'elle designe.
const char* CLASSE_TEXTE = "matlab.graphics.primitive.Text";
// Une courbe : ce que rend « h = plot(x,y) ». Elle designe sa figure, son
// axe et son identifiant de serie.
const char* CLASSE_LIGNE = "matlab.graphics.chart.primitive.Line";
// La legende et la barre de couleurs sont des objets a part dans MATLAB,
// et il le faut : leur chaine n'est pas celle du titre. Confondues avec
// un texte d'axe, « set(l,'String',...) » ecrasait le titre de l'axe.
const char* CLASSE_LEGENDE = "matlab.graphics.illustration.Legend";
const char* CLASSE_BARRE = "matlab.graphics.illustration.ColorBar";
// Une source de lumière (« light », « camlight ») : rangée comme une série
// de son axe, sous sa classe de MATLAB.
const char* CLASSE_LUMIERE = "matlab.graphics.primitive.Light";
// La racine de l'arbre graphique : « groot », ou le numéro 0.
const char* CLASSE_RACINE = "matlab.ui.Root";

bool lireMarche(const Valeur& v, const std::string& nom);

// Une valeur de NextPlot, sans casse, parmi celles que l'objet accepte.
std::string suiteTraceDepuis(const Valeur& v, std::initializer_list<const char*> permises) {
    std::string s = v.estTexte() || v.estChaine() ? v.versTexte() : std::string();
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    std::string liste;
    for (const char* p : permises) {
        if (s == p) return s;
        liste += std::string(liste.empty() ? "'" : ", '") + p + "'";
    }
    erreur("MATLAB:datatypes:InvalidEnumValueFor",
           "Error setting property 'NextPlot'. Value must be one of: " + liste + ".");
}

Valeur poignee(const char* classe, int figure, int axe) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(figure));
    // Le champ porte l'identifiant de l'axe, pas son rang : « subplot » qui
    // efface une case ne doit pas faire pointer une poignee ailleurs.
    v.poserChamp("NumeroAxe", Valeur::scalaire(axe));
    v.classe = Classe::Objet;
    v.nomObjet = classe;
    return v;
}

// Aucun objet : « an empty GraphicsPlaceholder array ».
Valeur aucunObjet() {
    Valeur v = Valeur::structureVide();
    v.classe = Classe::Objet;
    v.nomObjet = "matlab.graphics.GraphicsPlaceholder";
    v.dims = {0, 0};
    return v;
}

Valeur poigneeTexte(int figure, int axe, const char* cible) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(figure));
    v.poserChamp("NumeroAxe", Valeur::scalaire(axe));
    v.poserChamp("Cible", Valeur::texte(cible));
    v.classe = Classe::Objet;
    if (std::string(cible) == "legend") {
        v.nomObjet = CLASSE_LEGENDE;
    } else if (std::string(cible) == "colorbar") {
        v.nomObjet = CLASSE_BARRE;
    } else {
        v.nomObjet = CLASSE_TEXTE;
    }
    return v;
}

const char* CLASSE_MELEE = "matlab.graphics.Graphics";

const SorteTrace* sorteDansAxe(const Axes& a, int serie) {
    for (const auto& s : a.series)
        if (s.identifiant == serie) return &sorteTrace(s);
    return nullptr;
}

// Plusieurs courbes : « h = plot(x, Y) » rend un tableau de poignees en
// colonne, comme MATLAB, et non une cellule — « h(2) » doit designer une
// courbe, non une cellule qui en contient une. Des objets de sortes
// différentes font un tableau mêlé, chaque élément sous sa classe.
Valeur poigneesDansAxe(int figure, const Axes& a, const std::vector<int>& series) {
    Valeur v = Valeur::structureVide();
    v.dims = {(int)series.size(), 1};
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_LIGNE;
    bool melees = false;
    std::vector<std::string> classes;
    for (std::size_t k = 0; k < series.size(); ++k) {
        v.poserChamp("NumeroFigure", Valeur::scalaire(figure), k);
        v.poserChamp("NumeroAxe", Valeur::scalaire(a.identifiant), k);
        v.poserChamp("NumeroSerie", Valeur::scalaire(series[k]), k);
        const SorteTrace* sorte = sorteDansAxe(a, series[k]);
        classes.push_back(sorte ? sorte->classe : CLASSE_LIGNE);
        melees = melees || classes.back() != classes.front();
    }
    if (melees) {
        v.nomObjet = CLASSE_MELEE;
        for (std::size_t k = 0; k < classes.size(); ++k)
            v.poserChamp("ClasseElement", Valeur::texte(classes[k]), k);
    } else if (!classes.empty()) {
        v.nomObjet = classes.front();
    }
    return v;
}

bool estPoignee(const Valeur& v, const char* classe) {
    // Un axe d'« uiaxes » se lit et s'écrit comme un autre.
    if (classe == CLASSE_AXES) return v.classe == Classe::Objet && estClasseAxes(v.nomObjet);
    return v.classe == Classe::Objet && v.nomObjet == classe;
}

// La poignée de l'axe AXE, sous sa classe : Axes ou UIAxes.
Valeur poigneeAxe(Interpreteur& it, int figure, int axe) {
    auto f = it.figures.find(figure);
    const bool la = f != it.figures.end() && f->second;
    return poignee(la ? classeAxes(*f->second, axe) : CLASSE_AXES, figure, axe);
}

// Deux sortes de poignees portent le nom de classe d'un texte : celle
// d'un titre ou d'une etiquette d'axe, qui designe sa cible par un nom,
// et celle d'un texte pose dans l'axe, qui est range comme une serie et
// porte donc un numero. C'est ce champ qui les distingue — le nom de
// classe, lui, est le meme sous MATLAB, et doit l'etre ici aussi.
bool estPoigneeSerie(const Valeur& v) {
    return v.classe == Classe::Objet && v.aChamp("NumeroSerie") && estClasseTrace(v.nomObjet);
}

bool estPoigneeEtiquette(const Valeur& v) {
    return estPoignee(v, CLASSE_TEXTE) && !v.aChamp("NumeroSerie");
}

bool estPoigneeLegende(const Valeur& v) {
    return estPoignee(v, CLASSE_LEGENDE);
}

bool estPoigneeBarre(const Valeur& v) {
    return estPoignee(v, CLASSE_BARRE);
}

Valeur poigneeRacine() {
    Valeur v = Valeur::structureVide();
    v.poserChamp("Racine", Valeur::scalaire(1));
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_RACINE;
    return v;
}

// '#RRGGBB' (ou '#RGB') -> [r g b] dans [0, 1], comme MATLAB rend une
// couleur.
Valeur tripletDe(const std::string& hex) {
    unsigned r = 0, g = 0, b = 0;
    if (hex.size() == 7 && std::sscanf(hex.c_str() + 1, "%2x%2x%2x", &r, &g, &b) == 3)
        return Valeur::ligne({r / 255.0, g / 255.0, b / 255.0});
    if (hex.size() == 4 && std::sscanf(hex.c_str() + 1, "%1x%1x%1x", &r, &g, &b) == 3)
        return Valeur::ligne({r * 17 / 255.0, g * 17 / 255.0, b * 17 / 255.0});
    return Valeur::ligne({1.0, 1.0, 1.0});
}

// Une propriété de couleur telle que GET la rend : le triplet RVB d'une
// couleur, quelle que soit la façon dont on l'a donnée ('r', 'red',
// '#FF0000'), et le mot-clé tel quel ('none', 'auto', 'flat', 'interp').
// C'est ce que montrent les exemples des pages get et findobj de
// MathWorks : plot(1:10,"Color","red") se relit 1 0 0, MarkerFaceColor
// 'none'.
}  // namespace

Valeur couleurLue(const std::string& c) {
    if (!c.empty() && c[0] == '#') return tripletDe(c);
    return Valeur::texte(c);
}

namespace {

// Un numéro tient lieu de poignée, comme dans MATLAB : 0 est la racine,
// le numéro d'une figure ouverte, cette figure. Le reste passe tel quel.
Valeur poigneeDepuisNombre(Interpreteur& it, const Valeur& v) {
    if (!v.estNumerique() || !v.estScalaire() || v.re[0] != std::floor(v.re[0])) return v;
    const int n = (int)v.re[0];
    if (n == 0) return poigneeRacine();
    auto trouve = it.figures.find(n);
    if (trouve != it.figures.end() && trouve->second) return poignee(CLASSE_FIGURE, n, 0);
    return v;
}

std::shared_ptr<Figure> figureDe(Interpreteur& it, const Valeur& p) {
    int numero = (int)p.champ("NumeroFigure", 0).scal();
    auto trouve = it.figures.find(numero);
    if (trouve == it.figures.end() || !trouve->second)
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    return trouve->second;
}

std::shared_ptr<Axes> axesDe(Interpreteur& it, const Valeur& p) {
    // Un axe, une mosaïque ou un titre commun : les textes des trois se
    // règlent par la même voie.
    if (auto a = cadreDe(*figureDe(it, p), (int)p.champ("NumeroAxe", 0).scal())) return a;
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

Serie* serieDe(Interpreteur& it, const Valeur& p) {
    auto a = axesDe(it, p);
    int identifiant = (int)p.champ("NumeroSerie", 0).scal();
    for (auto& s : a->series)
        if (s.identifiant == identifiant) return &s;
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

// Comparaison sans égard à la casse : MATLAB accepte « xtick », « XTick »
// et « XTICK » indifféremment.
bool memeNom(const std::string& a, const char* b) {
    std::string q = b;
    if (a.size() != q.size()) return false;
    for (std::size_t k = 0; k < a.size(); ++k)
        if (std::tolower((unsigned char)a[k]) != std::tolower((unsigned char)q[k])) return false;
    return true;
}

std::vector<double> versVecteur(const Valeur& v) {
    std::vector<double> r;
    r.reserve(v.re.size());
    for (double x : v.re) r.push_back(x);
    return r;
}

Valeur depuisVecteur(const std::vector<double>& v) {
    Valeur r = Valeur::ligne(v);
    return r;
}

bool vraiDe(const Valeur& v) {
    if (v.estTexte() || v.estChaine()) {
        std::string s = v.versTexte();
        for (auto& c : s) c = (char)std::tolower((unsigned char)c);
        return s == "on" || s == "true" || s == "1";
    }
    return v.scal() != 0;
}

std::string enBas(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

Valeur marche(bool actif) { return Valeur::texte(actif ? "on" : "off"); }

// Le côté des ordonnées que vise une poignée d'axe : celui qu'elle porte
// (« plotyy »), sinon le côté actif de « yyaxis », sinon la gauche.
int coteDe(const Axes& a, const Valeur& p) {
    if (p.aChamp("Cote")) return (int)p.champ("Cote", 0).scal();
    return a.deuxOrdonnees ? a.coteActif : 0;
}

void tripletCouleur(const Valeur& v, double sortie[3], const std::string& nom);

// --- écriture -----------------------------------------------------------

// Combien d'unités de Position font la largeur et la hauteur de la figure,
// à 96 pixels par pouce.
void parUnite(const Axes& a, const Figure& f, double& enX, double& enY) {
    double pixels = 0;   // la taille d'une unité
    if (a.unites == "pixels") pixels = 1;
    else if (a.unites == "points") pixels = 96.0 / 72;
    else if (a.unites == "inches") pixels = 96;
    else if (a.unites == "centimeters") pixels = 96 / 2.54;
    double taille[2];
    tailleConteneur(f, a, taille);
    enX = pixels > 0 ? taille[0] / pixels : 1;
    enY = pixels > 0 ? taille[1] / pixels : 1;
}

// Donne à l'axe la place P : celle de sa boîte, ou celle de son contour.
void imposerPlace(Axes& a, const double p[4], bool boite) {
    a.positionManuelle = true;
    a.boiteImposee = boite;
    a.posGauche = p[0];
    a.posBas = p[1];
    a.posLargeur = p[2];
    a.posHauteur = p[3];
}

// Ce qui sépare la boîte B du contour C, en parts de ce dernier.
void poserMarges(Axes& a, const double b[4], const double c[4]) {
    for (int k = 0; k < 2; ++k)
        if (c[k + 2] > 0) {
            a.marges[k] = (b[k] - c[k]) / c[k + 2];
            a.marges[k + 2] = (c[k] + c[k + 2] - b[k] - b[k + 2]) / c[k + 2];
        }
}

// Celle qu'il a, du côté BOITE : rien ne bouge, seul change ce qui se garde
// quand les textes grandissent.
void figerPlace(Axes& a, const Figure& f, bool boite) {
    if (boite) {
        const PlaceAxe p = placeAxe(f, a);
        poserMarges(a, p.boite, p.contour);
        imposerPlace(a, p.boite, true);
        return;
    }
    double b[4], c[4];
    const bool imposee = a.positionManuelle && a.boiteImposee;
    placeDemandee(a, b, c);
    if (imposee) {
        const PlaceAxe p = placeAxe(f, a);
        std::copy(p.contour, p.contour + 4, c);
    }
    poserMarges(a, b, c);
    imposerPlace(a, c, false);
    if (!imposee) return;
    // Une légende ou une barre posées dehors se prennent en plus des marges.
    const PlaceAxe p = placeAxe(f, a);
    for (int k = 0; k < 2; ++k)
        if (c[k + 2] > 0) {
            const double fin = b[k] + b[k + 2] - p.boite[k] - p.boite[k + 2];
            a.marges[k] = std::max(0.0, a.marges[k] - (p.boite[k] - b[k]) / c[k + 2]);
            a.marges[k + 2] = std::max(0.0, a.marges[k + 2] - fin / c[k + 2]);
        }
}

// DataAspectRatio et PlotBoxAspectRatio : le rapport fixé, sinon celui que
// donnent les bornes et l'autre rapport. « surf » de x et y entre -2 et 2 et
// de z entre -0.5 et 0.5 rend [4 4 1] (page daspect).
static void rapportsAffiches(const Axes& a, bool donnees, double r[3]) {
    if (donnees ? a.donneesManuelles : a.boiteManuelle) {
        std::copy(donnees ? a.rapportDonnees : a.rapportBoite,
                  (donnees ? a.rapportDonnees : a.rapportBoite) + 3, r);
        return;
    }
    double b[3][2];
    limitesAxe(a, b[0][0], b[0][1], b[1][0], b[1][1]);
    limitesAxeZ(a, b[2][0], b[2][1]);
    double petit = INFINITY, grand = 0;
    for (int k = 0; k < 3; ++k) {
        const double e = b[k][1] - b[k][0];
        r[k] = donnees ? e / a.rapportBoite[k] : (a.donneesManuelles ? e / a.rapportDonnees[k] : 1);
        petit = std::min(petit, r[k]);
        grand = std::max(grand, r[k]);
    }
    const double unite = donnees ? petit : grand;
    for (int k = 0; k < 3; ++k) r[k] = unite > 0 ? r[k] / unite : 1;
}

bool ecrireAxes(Interpreteur& it, const Valeur& p, const std::string& nom,
                const Valeur& v) {
    {
        auto axe = axesDe(it, p);
        if (memeNom(nom, "CLim")) {
            auto b = versVecteur(v);
            if (b.size() != 2 || !(b[1] > b[0]))
                erreur("MATLAB:hg:InvalidCLim", "CLim must be a 2-element increasing vector.");
            axe->climManuelle = true;
            axe->cmin = b[0];
            axe->cmax = b[1];
            return true;
        }
        if (memeNom(nom, "CLimMode")) {
            axe->climManuelle = v.versTexte() == "manual";
            return true;
        }
        if (memeNom(nom, "ColorOrder")) {
            poserOrdreCouleurs(*axe, ordreCouleursDepuis(v));
            return true;
        }
        if (memeNom(nom, "ColorOrderIndex")) {
            const double rang = v.estScalaire() ? v.scal() : 0;
            if (!(rang >= 1) || rang != std::floor(rang) || rang > 1e9)
                erreur("MATLAB:hg:InvalidColorOrderIndex",
                       "ColorOrderIndex must be a positive integer.");
            axe->rangCouleurImpose = (int)rang;
            return true;
        }
        if (memeNom(nom, "AmbientLightColor")) {
            tripletCouleur(v, axe->couleurAmbiante, "AmbientLightColor");
            return true;
        }
        if (memeNom(nom, "Colormap")) {
            if (!v.estNumerique() || v.ncolonnes() != 3)
                erreur("MATLAB:hg:InvalidColormap", "Colormap must have 3 columns: [R,G,B].");
            int m = v.nlignes();
            axe->palette.clear();
            for (int r = 0; r < m; ++r)
                for (int c = 0; c < 3; ++c)
                    axe->palette.push_back(v.re[(std::size_t)r + (std::size_t)c * (std::size_t)m]);
            return true;
        }
    }
    auto a = axesDe(it, p);
    if (ecrireGraduations(*a, coteDe(*a, p) == 1 ? 'd' : 'y', nom, v)) return true;
    if (coteDe(*a, p) == 1) {
        // Le côté droit d'un axe à deux ordonnées.
        if (memeNom(nom, "YScale")) { a->logYDroite = v.versTexte() == "log"; return true; }
        if (memeNom(nom, "YLabel")) { a->etiquetteYDroite = v.versTexte(); return true; }
        if (memeNom(nom, "YLim")) {
            auto b = versVecteur(v);
            if (b.size() != 2) erreur("MATLAB:hg:shaped_arrays", "YLim must have two elements.");
            a->yminDroite = b[0];
            a->ymaxDroite = b[1];
            a->limitesManuellesYDroite = true;
            return true;
        }
    }
    if (memeNom(nom, "XTickLabelRotation")) { a->angleTicksX = v.scal(); return true; }
    if (memeNom(nom, "ZTickLabelRotation")) { a->angleTicksZ = v.scal(); return true; }
    if (memeNom(nom, "TickLabelInterpreter")) {
        a->interpretes["ticks"] = interpreteValide(v);
        return true;
    }
    if (memeNom(nom, "View")) {
        auto b = versVecteur(v);
        if (b.size() != 2) erreur("MATLAB:hg:shaped_arrays", "View must have two elements.");
        a->azimut = b[0];
        a->elevation = b[1];
        return true;
    }
    if (memeNom(nom, "ZLim")) {
        auto b = versVecteur(v);
        if (b.size() != 2 || !(b[1] > b[0]))
            erreur("MATLAB:hg:shaped_arrays", "ZLim must be a 2-element increasing vector.");
        a->zmin = b[0];
        a->zmax = b[1];
        a->limitesManuellesZ = true;
        return true;
    }
    if (memeNom(nom, "DataAspectRatio") || memeNom(nom, "PlotBoxAspectRatio")) {
        auto r = versVecteur(v);
        bool bon = r.size() == 3;
        for (double x : r) bon = bon && x > 0 && std::isfinite(x);
        if (!bon)
            erreur("MATLAB:hg:shaped_arrays",
                   "Error setting property '" + nom +
                       "' of class 'Axes'. Value must be a 1x3 vector of positive values.");
        const bool donnees = memeNom(nom, "DataAspectRatio");
        for (std::size_t k = 0; k < 3; ++k)
            (donnees ? a->rapportDonnees : a->rapportBoite)[k] = r[k];
        (donnees ? a->donneesManuelles : a->boiteManuelle) = true;
        return true;
    }
    if (memeNom(nom, "DataAspectRatioMode") || memeNom(nom, "PlotBoxAspectRatioMode")) {
        std::string mode = v.versTexte();
        for (auto& c : mode) c = (char)std::tolower((unsigned char)c);
        if (mode != "auto" && mode != "manual")
            erreur("MATLAB:datatypes:InvalidEnumValueFor",
                   "Error setting property '" + nom + "'. Value must be one of: 'auto', 'manual'.");
        // 'manual' garde le rapport montré.
        const bool donnees = memeNom(nom, "DataAspectRatioMode");
        if (mode == "manual") {
            double r[3];
            rapportsAffiches(*a, donnees, r);
            std::copy(r, r + 3, donnees ? a->rapportDonnees : a->rapportBoite);
        }
        (donnees ? a->donneesManuelles : a->boiteManuelle) = mode == "manual";
        return true;
    }
    if (memeNom(nom, "XLimMode") || memeNom(nom, "YLimMode") || memeNom(nom, "ZLimMode")) {
        std::string mode = v.versTexte();
        for (auto& c : mode) c = (char)std::tolower((unsigned char)c);
        if (mode != "auto" && mode != "manual")
            erreur("MATLAB:datatypes:InvalidEnumValueFor",
                   "Error setting property '" + nom + "'. Value must be one of: 'auto', 'manual'.");
        const bool manuel = mode == "manual";
        // 'manual' garde les bornes montrées.
        if (memeNom(nom, "ZLimMode")) {
            if (manuel) limitesAxeZ(*a, a->zmin, a->zmax);
            a->limitesManuellesZ = manuel;
        } else if (memeNom(nom, "YLimMode") && coteDe(*a, p) == 1) {
            if (manuel) limitesAxeDroite(*a, a->yminDroite, a->ymaxDroite);
            a->limitesManuellesYDroite = manuel;
        } else {
            double xmin, xmax, ymin, ymax;
            limitesAxe(*a, xmin, xmax, ymin, ymax);
            if (memeNom(nom, "XLimMode")) {
                if (manuel) { a->xmin = xmin; a->xmax = xmax; }
                a->limitesManuellesX = manuel;
            } else {
                if (manuel) { a->ymin = ymin; a->ymax = ymax; }
                a->limitesManuellesY = manuel;
            }
        }
        return true;
    }
    if (memeNom(nom, "ZLabel")) { a->etiquetteZ = v.versTexte(); return true; }
    if (memeNom(nom, "ZGrid")) { a->grille = vraiDe(v); return true; }
    if (memeNom(nom, "YTickLabelRotation")) { a->angleTicksY = v.scal(); return true; }
    if (memeNom(nom, "XLim")) {
        auto b = versVecteur(v);
        if (b.size() != 2) erreur("MATLAB:hg:shaped_arrays", "XLim must have two elements.");
        a->xmin = b[0]; a->xmax = b[1]; a->limitesManuellesX = true;
        return true;
    }
    if (memeNom(nom, "YLim")) {
        auto b = versVecteur(v);
        if (b.size() != 2) erreur("MATLAB:hg:shaped_arrays", "YLim must have two elements.");
        a->ymin = b[0]; a->ymax = b[1]; a->limitesManuellesY = true;
        return true;
    }
    if (memeNom(nom, "XScale")) { a->logX = v.versTexte() == "log"; return true; }
    if (memeNom(nom, "YScale")) { a->logY = v.versTexte() == "log"; return true; }
    if (memeNom(nom, "XDir")) { a->xInverse = v.versTexte() == "reverse"; return true; }
    if (memeNom(nom, "YDir")) { a->yInverse = v.versTexte() == "reverse"; return true; }
    if (memeNom(nom, "XGrid") || memeNom(nom, "YGrid")) { a->grille = vraiDe(v); return true; }
    if (memeNom(nom, "Box")) { a->boite = vraiDe(v); return true; }
    if (memeNom(nom, "Visible")) { a->axesVisibles = lireMarche(v, "Visible"); return true; }
    if (memeNom(nom, "NextPlot")) {
        const std::string suite =
            suiteTraceDepuis(v, {"add", "replace", "replaceall", "replacechildren"});
        a->tenir = suite == "add";
        if (!a->tenir) a->suiteTrace = suite;
        return true;
    }
    if (memeNom(nom, "FontSize")) { a->taillePolice = v.scal(); return true; }
    if (memeNom(nom, "Color")) {   // le fond de la boîte
        const std::string c = couleurDepuisValeur(v);
        if (c.empty())
            erreur("MATLAB:hg:ColorSpec_InvalidSpec",
                   "Invalid color specification for property 'Color'.");
        a->fond = c;
        return true;
    }
    // Position est celle de la boîte du tracé, InnerPosition la même. La page
    // ne dit pas si l'écrire règle PositionConstraint : ce qu'on a écrit se
    // garde, sinon il se relirait autrement.
    const bool contour = memeNom(nom, "OuterPosition");
    if (contour || memeNom(nom, "Position") || memeNom(nom, "InnerPosition")) {
        auto b = versVecteur(v);
        if (b.size() != 4)
            erreur("MATLAB:hg:shaped_arrays", "Position must have four elements.");
        double enX, enY;
        parUnite(*a, *figureDe(it, p), enX, enY);
        const double place[4] = {b[0] / enX, b[1] / enY, b[2] / enX, b[3] / enY};
        // « Setting this property has no effect when the parent container is a
        // TiledChartLayout object. »
        if (!a->mosaique) imposerPlace(*a, place, !contour);
        return true;
    }
    if (memeNom(nom, "PositionConstraint")) {
        std::string c = v.versTexte();
        for (auto& x : c) x = (char)std::tolower((unsigned char)x);
        if (c != "outerposition" && c != "innerposition")
            erreur("MATLAB:datatypes:InvalidEnumValueFor",
                   "Invalid value for 'PositionConstraint' property. Specify 'outerposition' "
                   "or 'innerposition'.");
        const bool boite = c == "innerposition";
        if (a->mosaique) return true;   // sans effet, comme Position
        if (a->application) {
            a->boiteImposee = boite;   // retenue : sa Position reste le contour
            return true;
        }
        if (boite != (a->positionManuelle && a->boiteImposee))
            figerPlace(*a, *figureDe(it, p), boite);
        return true;
    }
    if (memeNom(nom, "TightInset"))
        erreur("MATLAB:hg:propswch:PropertyReadOnly",
               "Unable to set the 'TightInset' property: it is read-only.");
    if (memeNom(nom, "Units")) {
        std::string u = v.versTexte();
        for (auto& c : u) c = (char)std::tolower((unsigned char)c);
        if (u != "normalized" && u != "pixels" && u != "points" && u != "inches" &&
            u != "centimeters")
            erreur("MATLAB:hg:InvalidProperty",
                   "Units must be 'normalized', 'pixels', 'points', 'inches' or 'centimeters'.");
        if (u != "normalized" && !a->positionManuelle && !a->mosaique) {
            // La case du découpage suit la figure ; en pixels, l'axe garde
            // la place qu'il a.
            figerPlace(*a, *figureDe(it, p), false);
        }
        a->unites = u;
        return true;
    }
    if (memeNom(nom, "Title")) {
        a->titre = texteEnLignes(v, a->enLignes["title"]);
        return true;
    }
    if (memeNom(nom, "Subtitle")) {
        a->sousTitre = texteEnLignes(v, a->enLignes["subtitle"]);
        return true;
    }
    if (memeNom(nom, "TitleHorizontalAlignment")) {
        const std::string cote = enBas(v.versTexte());
        if (cote != "center" && cote != "left" && cote != "right")
            erreur("MATLAB:datatypes:InvalidEnumValueFor",
                   "Error setting property 'TitleHorizontalAlignment'. Value must be one of: "
                   "'center', 'left', 'right'.");
        a->alignementTitre = cote[0];
        return true;
    }
    if (memeNom(nom, "Layout")) {
        const auto f = figureDe(it, p);
        ecrireTuile(*f, a->mosaique, a->tuile, v, true);
        annoncerGrilles(it, f->numero);
        return true;
    }
    if (memeNom(nom, "XLabel")) {
        a->etiquetteX = texteEnLignes(v, a->enLignes["xlabel"]);
        return true;
    }
    if (memeNom(nom, "YLabel")) {
        a->etiquetteY = texteEnLignes(v, a->enLignes["ylabel"]);
        return true;
    }
    if (memeNom(nom, "TitleFontSize"))
        return ecrireTexteAxe(*figureDe(it, p), *a, "title", "FontSize", v);
    if (memeNom(nom, "UserData")) { a->donneesUtilisateur = v; return true; }
    if (ecrireCommune(a->communes, nom, v)) return true;
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class 'Axes'.");
}

// Le titre et les étiquettes d'un axe : leurs propriétés sont celles d'un
// texte (AspectTextes.cpp).
bool ecrireTexte(Interpreteur& it, const Valeur& p, const std::string& nom,
                 const Valeur& v) {
    if (memeNom(nom, "Type") || memeNom(nom, "Children"))
        erreur("MATLAB:class:SetProhibited",
               "Unable to set '" + nom + "', because it is read-only.");
    if (ecrireTexteAxe(*figureDe(it, p), *axesDe(it, p), p.champ("Cible", 0).versTexte(), nom, v))
        return true;
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class 'Text'.");
}

bool lireTexte(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    auto a = axesDe(it, p);
    const auto figure = figureDe(it, p);
    const std::string cible = p.champ("Cible", 0).versTexte();
    if (memeNom(nom, "Type")) {
        sortie = Valeur::texte("text");
        return true;
    }
    if (memeNom(nom, "Parent")) {
        sortie = cible == "colorbarlabel"
                     ? poigneeTexte(figure->numero, a->identifiant, "colorbar")
                     : poigneeAxe(it, figure->numero, a->identifiant);
        return true;
    }
    if (memeNom(nom, "Children")) {
        sortie = aucunObjet();
        return true;
    }
    return lireTexteAxe(*figure, *a, cible, nom, sortie);
}

// Une courbe : ce que « set(h,'LineWidth',2) » et « h.Color = 'r' »
// atteignent. Les donnees elles-memes — XData, YData — s'ecrivent aussi,
// ce dont se servent les animations.
// Les données d'une surface, en matrice de la forme de sa grille.
Valeur matriceGrille(const Serie& s, const std::vector<double>& v) {
    Valeur m = Valeur::matrice(s.lignesGrille, s.colonnesGrille);
    for (std::size_t k = 0; k < m.nelem() && k < v.size(); ++k) m.re[k] = v[k];
    return m;
}

// Un mode de face ou d'arête : 'flat', 'interp', 'none' ou une couleur.
std::string modeDepuis(const Valeur& v) {
    if (v.estTexte() || v.estChaine()) {
        std::string t = v.versTexte();
        for (auto& c : t) c = (char)std::tolower((unsigned char)c);
        if (t == "flat" || t == "interp" || t == "none") return t;
    }
    std::string couleur = couleurDepuisValeur(v);
    if (couleur.empty())
        erreur("MATLAB:hg:InvalidColor", "Couleur inconnue : " + v.versTexte() + ".");
    return couleur;
}

// Une couleur de lumière ou d'ambiance : un triplet gardé tel quel (0,5
// se relit 0,5), ou un nom, une lettre, un code.
void tripletCouleur(const Valeur& v, double sortie[3], const std::string& nom) {
    if (v.estNumerique() && v.nelem() == 3) {
        for (int k = 0; k < 3; ++k) {
            double x = v.re[(std::size_t)k];
            if (!(x >= 0 && x <= 1))
                erreur("MATLAB:hg:ColorSpec_InvalidSpec",
                       "Invalid value for '" + nom + "' property. Color values must be in "
                       "the range [0 1].");
            sortie[k] = x;
        }
        return;
    }
    std::string c = couleurDepuisValeur(v);
    if (c.empty() || c == "none")
        erreur("MATLAB:hg:ColorSpec_InvalidSpec",
               "Invalid value for '" + nom + "' property. Specify an RGB triplet, a hexadecimal "
               "color code, a color name, or a short name.");
    Valeur t = tripletDe(c);
    for (int k = 0; k < 3; ++k) sortie[k] = t.re[(std::size_t)k];
}

bool ecrireLumiere(Serie& s, const std::string& nom, const Valeur& v) {
    if (memeNom(nom, "Position")) {
        auto b = versVecteur(v);
        if (b.size() != 3 || !v.estNumerique())
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'Position' property. Specify a 3-element vector.");
        s.x = {b[0]};
        s.y = {b[1]};
        s.z = {b[2]};
        return true;
    }
    if (memeNom(nom, "Color")) { tripletCouleur(v, s.couleurLumiere, "Color"); return true; }
    if (memeNom(nom, "Style")) {
        std::string t = v.versTexte();
        for (auto& c : t) c = (char)std::tolower((unsigned char)c);
        if (t != "infinite" && t != "local")
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'Style' property. Specify 'infinite' or 'local'.");
        s.lumiereLocale = t == "local";
        return true;
    }
    if (memeNom(nom, "Visible")) { s.visible = lireMarche(v, "Visible"); return true; }
    if (memeNom(nom, "UserData")) { s.donneesUtilisateur = v; return true; }
    if (memeNom(nom, "Tag")) { s.etiquette = v.versTexte(); return true; }
    erreur("MATLAB:hg:InvalidProperty", "Unrecognized property '" + nom + "' for class 'Light'.");
}

bool lireLumiere(Interpreteur& it, const Valeur& p, const Serie& s, const std::string& nom,
                 Valeur& sortie) {
    if (memeNom(nom, "Position")) {
        sortie = Valeur::ligne({s.x.empty() ? 0.0 : s.x[0], s.y.empty() ? 0.0 : s.y[0],
                                s.z.empty() ? 0.0 : s.z[0]});
        return true;
    }
    if (memeNom(nom, "Color")) {
        sortie = Valeur::ligne({s.couleurLumiere[0], s.couleurLumiere[1], s.couleurLumiere[2]});
        return true;
    }
    if (memeNom(nom, "Style")) {
        sortie = Valeur::texte(s.lumiereLocale ? "local" : "infinite");
        return true;
    }
    if (memeNom(nom, "Visible")) { sortie = marche(s.visible); return true; }
    if (memeNom(nom, "Type")) { sortie = Valeur::texte("light"); return true; }
    if (memeNom(nom, "UserData")) { sortie = s.donneesUtilisateur; return true; }
    if (memeNom(nom, "Tag")) { sortie = Valeur::texte(s.etiquette); return true; }
    if (memeNom(nom, "Parent")) {
        sortie = poigneeAxe(it, (int)p.champ("NumeroFigure", 0).scal(),
                            (int)p.champ("NumeroAxe", 0).scal());
        return true;
    }
    return false;
}

}  // namespace

// Les propriétés d'éclairage d'une surface ou d'un patch (pages Surface
// Properties et Patch Properties) : à l'écriture par set et aux paires
// nom/valeur de surf, mesh, patch et fill3.
namespace {
// Un patch venu de Faces et Vertices, dont x n'a pas changé depuis.
bool patchParSommets(const Serie& s) {
    return s.genre != GenreTrace::Surface && s.nombreSommets > 0 &&
           s.numerosSommets.size() == s.x.size() && s.x.size() <= s.y.size();
}
}  // namespace

void avertirPhong(Interpreteur& it) {
    it.appeler("warning", {Valeur::texte("MatLibre:lighting:Phong"),
                           Valeur::texte("The 'phong' value has been removed. Use 'gouraud' "
                                         "instead.")},
               0);
}

bool ecrireEclairageSerie(Serie& s, const std::string& nom, const Valeur& v,
                          Interpreteur* it) {
    auto mot = [&](std::initializer_list<const char*> permis) {
        std::string t = (v.estTexte() || v.estChaine()) ? v.versTexte() : std::string();
        for (auto& c : t) c = (char)std::tolower((unsigned char)c);
        for (const char* m : permis)
            if (t == m) return t;
        std::string liste;
        for (const char* m : permis) liste += std::string(liste.empty() ? "'" : ", '") + m + "'";
        erreur("MATLAB:hg:InvalidProperty",
               "Invalid value for '" + nom + "' property. Specify one of " + liste + ".");
    };
    auto force = [&](double& champ, double bas, double haut) {
        if (!v.estNumerique() || v.nelem() != 1 || !(v.re[0] >= bas && v.re[0] <= haut))
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for '" + nom + "' property. Specify a scalar in the range [" +
                       nombreCourt(bas) + "," + nombreCourt(haut) + "].");
        champ = v.re[0];
        return true;
    };
    // 'phong' a été accepté jusqu'ici ; MATLAB l'a retiré au profit de
    // 'gouraud' : un ancien script tourne, averti.
    auto phong = [&] {
        std::string t = (v.estTexte() || v.estChaine()) ? v.versTexte() : std::string();
        for (auto& c : t) c = (char)std::tolower((unsigned char)c);
        if (t != "phong") return false;
        if (it) avertirPhong(*it);
        return true;
    };
    if (memeNom(nom, "FaceLighting")) {
        s.eclairageFaces = phong() ? "gouraud" : mot({"flat", "gouraud", "none"});
        return true;
    }
    if (memeNom(nom, "EdgeLighting")) {
        s.eclairageAretes = phong() ? "gouraud" : mot({"none", "flat", "gouraud"});
        return true;
    }
    if (memeNom(nom, "BackFaceLighting")) {
        s.eclairageDos = mot({"reverselit", "unlit", "lit"});
        return true;
    }
    if (memeNom(nom, "AmbientStrength")) return force(s.forceAmbiante, 0, 1);
    if (memeNom(nom, "DiffuseStrength")) return force(s.forceDiffuse, 0, 1);
    if (memeNom(nom, "SpecularStrength")) return force(s.forceSpeculaire, 0, 1);
    if (memeNom(nom, "SpecularColorReflectance")) return force(s.reflexionSpeculaire, 0, 1);
    if (memeNom(nom, "SpecularExponent")) {
        if (!v.estNumerique() || v.nelem() != 1 || !(v.re[0] > 0) || !std::isfinite(v.re[0]))
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'SpecularExponent' property. Specify a positive scalar.");
        s.exposantSpeculaire = v.re[0];
        return true;
    }
    if (memeNom(nom, "VertexNormalsMode")) {
        if (mot({"auto", "manual"}) == "auto") {
            s.normalesSommets.clear();
            s.normalesParSommet.clear();
        } else if (s.normalesSommets.empty()) {
            // Celles que MatLibre calculait restent, quoi que deviennent les
            // données.
            Valeur n;
            if (lireEclairageSerie(s, "VertexNormals", n) && n.nelem() > 0)
                return ecrireEclairageSerie(s, "VertexNormals", n, it);
        }
        return true;
    }
    if (memeNom(nom, "VertexNormals") && patchParSommets(s)) {
        // Une ligne par ligne de Vertices (page Patch Properties), dépliée
        // ensuite sur les points des faces pour le dessin.
        const std::size_t nv = s.nombreSommets, m = s.x.size();
        if (!v.estNumerique() || v.nelem() != 3 * nv)
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'VertexNormals' property. Specify one normal vector per "
                   "vertex.");
        s.normalesParSommet.assign(v.re.begin(), v.re.begin() + (std::ptrdiff_t)(3 * nv));
        s.normalesSommets.assign(3 * m, 0.0);
        for (std::size_t k = 0; k < m; ++k) {
            const double numero = s.numerosSommets[k];
            if (!std::isfinite(numero) || numero < 1 || numero > (double)nv) continue;
            const std::size_t i = (std::size_t)numero - 1;
            for (std::size_t q = 0; q < 3; ++q)
                s.normalesSommets[k + q * m] = s.normalesParSommet[i + q * nv];
        }
        return true;
    }
    if (memeNom(nom, "VertexNormals")) {
        // Surface : m×n×3 ; patch : une ligne [nx ny nz] par sommet.
        const std::size_t sommets =
            s.genre == GenreTrace::Surface
                ? (std::size_t)s.lignesGrille * (std::size_t)s.colonnesGrille
                : std::min(s.x.size(), s.y.size());
        if (!v.estNumerique() || v.nelem() != 3 * sommets)
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'VertexNormals' property. Specify one normal vector per "
                   "vertex.");
        s.normalesSommets.assign(v.re.begin(), v.re.begin() + (std::ptrdiff_t)(3 * sommets));
        return true;
    }
    return false;
}

// Faces et Vertices d'un patch. Donné par X et Y, chaque point est un sommet.
// Un sommet qu'aucune face n'emploie n'a pas été gardé : il se lit NaN.
static bool lireFacesEtSommets(const Serie& s, const std::string& nom, Valeur& sortie) {
    const bool faces = memeNom(nom, "Faces");
    if (!faces && !memeNom(nom, "Vertices")) return false;
    const auto ecrite = s.propres.find(faces ? "facesdonnees" : "sommetsdonnes");
    if (ecrite != s.propres.end()) {
        sortie = ecrite->second;
        return true;
    }
    const std::size_t m = std::min(s.x.size(), s.y.size());
    const bool donnes = patchParSommets(s);
    std::vector<double> numeros(m, NAN);
    std::size_t nombre = 0;
    for (std::size_t k = 0; k < m; ++k)
        if (donnes) numeros[k] = s.numerosSommets[k];
        else if (std::isfinite(s.x[k]) && std::isfinite(s.y[k])) numeros[k] = (double)++nombre;
    if (donnes) nombre = s.nombreSommets;
    if (!faces) {
        const int colonnes = serieEspace(s) && s.z.size() >= m ? 3 : 2;
        sortie = Valeur::matrice((int)nombre, colonnes);
        std::fill(sortie.re.begin(), sortie.re.end(), NAN);
        for (std::size_t k = 0; k < m; ++k) {
            if (!(numeros[k] >= 1 && numeros[k] <= (double)nombre)) continue;
            const std::size_t i = (std::size_t)numeros[k] - 1;
            sortie.re[i] = s.x[k];
            sortie.re[i + nombre] = s.y[k];
            if (colonnes == 3) sortie.re[i + 2 * nombre] = s.z[k];
        }
        return true;
    }
    std::vector<std::vector<double>> lignes(1);
    for (double numero : numeros) {
        if (std::isfinite(numero)) lignes.back().push_back(numero);
        else if (!lignes.back().empty()) lignes.emplace_back();
    }
    if (lignes.back().empty()) lignes.pop_back();
    std::size_t cotes = 0;
    for (const auto& l : lignes) cotes = std::max(cotes, l.size());
    sortie = Valeur::matrice((int)lignes.size(), (int)cotes);
    for (std::size_t f = 0; f < lignes.size(); ++f)
        for (std::size_t c = 0; c < cotes; ++c)
            sortie.re[f + c * lignes.size()] = c < lignes[f].size() ? lignes[f][c] : NAN;
    return true;
}

// set(p,'Faces',F) et set(p,'Vertices',V) : l'autre propriété reste. Tant que F
// nomme un sommet que V n'a pas encore, comme entre les deux écritures de
// « set(p,'Faces',F,'Vertices',V) », le tracé garde ses points.
static void ecrireFacesOuSommets(Serie& s, const std::string& nom, const Valeur& v) {
    const bool enFaces = memeNom(nom, "Faces");
    const Valeur neuve = convertirValeurVers(assurerDense(v), Classe::Double);
    bool bon = v.dims.size() == 2 && neuve.im.empty();
    for (double x : neuve.re)
        bon = bon && (!enFaces || std::isnan(x) || (x >= 1 && x == std::floor(x)));
    if (!bon || (!enFaces && v.nelem() > 0 && v.ncolonnes() != 2 && v.ncolonnes() != 3))
        erreur("MATLAB:hg:InvalidData",
               enFaces ? "Faces must be a matrix of vertex numbers, one row per face."
                       : "Vertices must be a matrix with two or three columns.");
    Valeur faces, sommets;
    lireFacesEtSommets(s, "Faces", faces);
    lireFacesEtSommets(s, "Vertices", sommets);
    (enFaces ? faces : sommets) = neuve;
    s.propres["facesdonnees"] = faces;
    s.propres["sommetsdonnes"] = sommets;
    const std::size_t nf = (std::size_t)faces.nlignes(), nc = (std::size_t)faces.ncolonnes();
    const std::size_t nv = (std::size_t)sommets.nlignes();
    for (double x : faces.re)
        if (x > (double)nv) return;
    // La couleur de chaque sommet le suit sous son numéro.
    std::vector<double> couleurs;
    if (!s.valeursSommets.empty()) {
        couleurs.assign(nv, NAN);
        std::size_t rang = 0;
        for (std::size_t k = 0; k < s.x.size() && k < s.valeursSommets.size(); ++k) {
            if (!std::isfinite(s.x[k]) || !std::isfinite(s.y[k])) continue;
            const std::size_t i =
                patchParSommets(s) ? (std::size_t)s.numerosSommets[k] : ++rang;
            if (i >= 1 && i <= nv) couleurs[i - 1] = s.valeursSommets[k];
        }
    }
    const bool espace = sommets.ncolonnes() == 3;
    const std::vector<double> avant = s.numerosSommets;
    for (auto* liste : {&s.x, &s.y, &s.z, &s.numerosSommets, &s.valeursSommets}) liste->clear();
    std::vector<double> moyennes;
    for (std::size_t f = 0; f < nf; ++f) {
        if (f) {
            for (auto* liste : {&s.x, &s.y, &s.numerosSommets}) liste->push_back(NAN);
            if (espace) s.z.push_back(NAN);
            if (!couleurs.empty()) s.valeursSommets.push_back(NAN);
        }
        double somme = 0;
        std::size_t compte = 0;
        for (std::size_t c = 0; c < nc; ++c) {
            const double numero = faces.re[f + c * nf];
            if (std::isnan(numero)) continue;
            const std::size_t i = (std::size_t)numero - 1;
            if (!std::isfinite(sommets.re[i]) || !std::isfinite(sommets.re[i + nv])) continue;
            s.x.push_back(sommets.re[i]);
            s.y.push_back(sommets.re[i + nv]);
            if (espace) s.z.push_back(sommets.re[i + 2 * nv]);
            s.numerosSommets.push_back(numero);
            if (couleurs.empty()) continue;
            s.valeursSommets.push_back(couleurs[i]);
            if (std::isfinite(couleurs[i])) somme += couleurs[i], ++compte;
        }
        moyennes.push_back(compte ? somme / (double)compte : NAN);
    }
    s.nombreSommets = nv;
    if (!couleurs.empty()) s.valeursCouleurPoints = moyennes;
    // Une couleur par face : les faces ajoutées prennent la dernière.
    else if (!s.valeursCouleurPoints.empty())
        s.valeursCouleurPoints.resize(nf, s.valeursCouleurPoints.back());
    if (!s.couleursPoints.empty())
        s.couleursPoints.resize(nf, std::string(s.couleursPoints.back()));
    if (s.numerosSommets.size() != avant.size()) s.normalesSommets.clear();
}

bool lireEclairageSerie(const Serie& s, const std::string& nom, Valeur& sortie) {
    if (memeNom(nom, "FaceLighting")) { sortie = Valeur::texte(s.eclairageFaces); return true; }
    if (memeNom(nom, "EdgeLighting")) { sortie = Valeur::texte(s.eclairageAretes); return true; }
    if (memeNom(nom, "BackFaceLighting")) { sortie = Valeur::texte(s.eclairageDos); return true; }
    if (memeNom(nom, "AmbientStrength")) {
        sortie = Valeur::scalaire(s.forceAmbiante);
        return true;
    }
    if (memeNom(nom, "DiffuseStrength")) { sortie = Valeur::scalaire(s.forceDiffuse); return true; }
    if (memeNom(nom, "SpecularStrength")) {
        sortie = Valeur::scalaire(s.forceSpeculaire);
        return true;
    }
    if (memeNom(nom, "SpecularExponent")) {
        sortie = Valeur::scalaire(s.exposantSpeculaire);
        return true;
    }
    if (memeNom(nom, "SpecularColorReflectance")) {
        sortie = Valeur::scalaire(s.reflexionSpeculaire);
        return true;
    }
    if (memeNom(nom, "VertexNormalsMode")) {
        sortie = Valeur::texte(s.normalesSommets.empty() ? "auto" : "manual");
        return true;
    }
    if (memeNom(nom, "VertexNormals")) {
        // Imposées, ou calculées sur les données mêmes.
        const double un[3] = {1, 1, 1};
        std::vector<double> n = s.normalesSommets;
        if (s.genre == GenreTrace::Surface) {
            if (n.empty()) normalesSurface(s, un, n);
            sortie = Valeur::matrice(s.lignesGrille, s.colonnesGrille);
            sortie.dims = {s.lignesGrille, s.colonnesGrille, 3};
            sortie.re.assign(n.begin(), n.end());
        } else if (patchParSommets(s)) {
            // Une ligne par ligne de Vertices : celles données, ou la normale
            // calculée au premier point qui emploie le sommet.
            const std::size_t nv = s.nombreSommets, m = s.x.size();
            sortie = Valeur::matrice((int)nv, 3);
            if (!s.normalesParSommet.empty()) {
                sortie.re.assign(s.normalesParSommet.begin(), s.normalesParSommet.end());
            } else {
                std::vector<double> faces, parSommet;
                normalesPolygone(s, un, faces, parSommet);
                std::vector<bool> vu(nv, false);
                for (std::size_t k = 0; k < m; ++k) {
                    const double numero = s.numerosSommets[k];
                    if (!std::isfinite(numero) || numero < 1 || numero > (double)nv) continue;
                    const std::size_t i = (std::size_t)numero - 1;
                    if (vu[i]) continue;
                    vu[i] = true;
                    for (std::size_t q = 0; q < 3; ++q)
                        sortie.re[i + q * nv] = parSommet[k * 3 + q];
                }
            }
        } else {
            const std::size_t m = std::min(s.x.size(), s.y.size());
            if (n.empty()) {
                std::vector<double> faces, parSommet;
                normalesPolygone(s, un, faces, parSommet);
                n.assign(3 * m, 0.0);
                for (std::size_t k = 0; k < m; ++k)
                    for (std::size_t q = 0; q < 3; ++q) n[k + q * m] = parSommet[k * 3 + q];
            }
            sortie = Valeur::matrice((int)m, 3);
            sortie.re.assign(n.begin(), n.end());
        }
        return true;
    }
    return false;
}

namespace {

// XData ou YData d'une surface de L sur C : la matrice, ou le vecteur répété ;
// vide si la taille n'est pas la bonne.
std::vector<double> grilleSurface(const Valeur& v, int l, int c, bool x) {
    if (v.nlignes() == l && v.ncolonnes() == c) return versVecteur(v);
    std::vector<double> r;
    if ((v.nlignes() != 1 && v.ncolonnes() != 1) || (int)v.nelem() != (x ? c : l)) return r;
    for (int j = 0; j < c; ++j)
        for (int i = 0; i < l; ++i) r.push_back(v.re[(std::size_t)(x ? j : i)]);
    return r;
}

// La fonction, un intervalle ou la finesse d'un tracé de fonction : ses
// données sont recalculées, par matlibre_refaire_fonction.
bool reglerFonction(Interpreteur& it, const Valeur& p, Serie& s, const std::string& nom,
                    const Valeur& v) {
    if (!estTraceDeFonction(sorteTrace(s).type)) return false;
    std::string n = nom;
    for (auto& c : n) c = (char)std::tolower((unsigned char)c);
    auto finit = [&](const std::string& fin) {
        return n.size() >= fin.size() && n.compare(n.size() - fin.size(), fin.size(), fin) == 0;
    };
    const bool intervalle = finit("range"), mode = finit("rangemode");
    if (!s.propres.count(n) ||
        !(intervalle || mode || finit("function") || n == "meshdensity"))
        return false;
    const std::map<std::string, Valeur> avant = s.propres;
    if (mode) {
        const bool office = memeNom(v.versTexte(), "auto");
        if (!office && !memeNom(v.versTexte(), "manual"))
            erreur("MATLAB:datatypes:InvalidEnumValueFor",
                   "Error setting property '" + nom + "'. Value must be one of: 'auto', 'manual'.");
        s.propres[n] = Valeur::texte(office ? "auto" : "manual");
        if (office) s.propres[n.substr(0, n.size() - 4)] = Valeur::ligne({-5, 5});
    } else {
        s.propres[n] = v;
        if (intervalle) s.propres[n + "mode"] = Valeur::texte("manual");
    }
    try {
        it.appeler("matlibre_refaire_fonction", {p}, 0);
    } catch (...) {
        serieDe(it, p)->propres = avant;
        throw;
    }
    return true;
}

bool ecrireLigne(Interpreteur& it, const Valeur& p, const std::string& nom,
                 const Valeur& v) {
    Serie* s = serieDe(it, p);
    if (communeAbsente(*s, nom))
        erreur("MATLAB:hg:InvalidProperty",
               "Unrecognized property '" + nom + "' for class '" + sorteTrace(*s).nom + "'.");
    if (memeNom(nom, "Visible")) {
        const bool vu = lireMarche(v, "Visible");
        for (auto& autre : axesDe(it, p)->series)
            if (autre.maitre == s->identifiant) autre.visible = vu;
        s->visible = vu;
        return true;
    }
    if (memeNom(nom, "AffectAutoLimits")) {
        s->compteLimites = lireMarche(v, "AffectAutoLimits");
        return true;
    }
    if (memeNom(nom, "Annotation")) {
        // h.Annotation.LegendInformation.IconDisplayStyle = 'off'
        if (v.aChamp("LegendInformation") &&
            v.champ("LegendInformation").aChamp("IconDisplayStyle"))
            s->horsLegende = !lireMarche(v.champ("LegendInformation").champ("IconDisplayStyle"),
                                         "IconDisplayStyle");
        return true;
    }
    if (memeNom(nom, "Type") || memeNom(nom, "Children"))
        erreur("MATLAB:class:SetProhibited",
               "Unable to set '" + nom + "', because it is read-only.");
    if (memeNom(nom, "UserData")) { s->donneesUtilisateur = v; return true; }
    if (ecrireCommune(s->communes, nom, v)) return true;
    if (reglerFonction(it, p, *s, nom, v)) return true;
    if (ecrirePropre(it, *axesDe(it, p), *s, nom, v)) return true;
    if (!proprieteAdmise(*s, nom))
        erreur("MATLAB:hg:InvalidProperty",
               "Unrecognized property '" + nom + "' for class '" + sorteTrace(*s).nom + "'.");
    if (s->genre == GenreTrace::Lumiere) return ecrireLumiere(*s, nom, v);
    if (s->genre == GenreTrace::Texte &&
        ecrireTextePose(*figureDe(it, p), *axesDe(it, p), *s, nom, v))
        return true;
    if (s->genre == GenreTrace::Constante && ecrireConstante(*s, nom, v)) return true;
    if (s->animee) {
        if (memeNom(nom, "MaximumNumPoints")) {
            const double n = v.estScalaire() ? v.scal() : 0;
            if (!(n >= 1)) erreur("MATLAB:hg:InvalidProperty",
                                  "MaximumNumPoints must be a positive value or Inf.");
            s->pointsMax = std::floor(n);
            bornerLigneAnimee(*s);
            return true;
        }
        // Ses points passent par addpoints et getpoints.
        for (const char* absente : {"XData", "YData", "ZData", "String", "Position"})
            if (memeNom(nom, absente))
                erreur("MATLAB:hg:InvalidProperty",
                       "Unrecognized property '" + nom + "' for class 'AnimatedLine'.");
    }
    if (memeNom(nom, "SeriesIndex")) {
        if (v.estTexte() || v.estChaine()) {
            if (!memeNom(v.versTexte(), "none"))
                erreur("MATLAB:hg:InvalidProperty",
                       "SeriesIndex must be a positive integer or 'none'.");
            s->rangCouleur = 0;
            return true;
        }
        const double rang = v.estScalaire() ? v.scal() : -1;
        if (!(rang >= 0) || rang != std::floor(rang) || rang > 1e9)
            erreur("MATLAB:hg:InvalidProperty", "SeriesIndex must be a positive integer or 'none'.");
        s->rangCouleur = (int)rang;
        if (rang > 0) s->couleur = couleurOrdre(*axesDe(it, p), (std::size_t)rang - 1);
        return true;
    }
    if ((s->genre == GenreTrace::Surface || s->genre == GenreTrace::Polygone) &&
        ecrireEclairageSerie(*s, nom, v, &it))
        return true;
    if (s->genre == GenreTrace::Surface || s->genre == GenreTrace::Polygone) {
        if (memeNom(nom, "FaceColor")) {
            s->modeFaces = modeDepuis(v);
            if (s->genre == GenreTrace::Polygone && s->modeFaces != "flat" &&
                s->modeFaces != "interp")
                s->couleur = s->modeFaces;
            return true;
        }
        if (memeNom(nom, "EdgeColor")) {
            s->modeAretes = modeDepuis(v);
            if (s->modeAretes != "flat" && s->modeAretes != "interp")
                s->couleurBord = s->modeAretes;
            return true;
        }
        for (const char* opacite : {"FaceAlpha", "EdgeAlpha"})
            if (memeNom(nom, opacite)) {
                if (v.estTexte() || v.estChaine()) return true;   // 'flat', 'interp', 'texturemap'
                if (!v.estScalaire() || !(v.scal() >= 0 && v.scal() <= 1))
                    erreur("MATLAB:hg:InvalidProperty", nom + " must be a number from 0 to 1.");
                if (opacite[0] == 'F') s->opacite = v.scal();
                else s->propres["edgealpha"] = Valeur::scalaire(v.scal());
                return true;
            }
    }
    if (s->genre == GenreTrace::Constante && s->x.size() >= 2) {   // une bande
        if (memeNom(nom, "FaceColor") || memeNom(nom, "EdgeColor")) {
            const std::string couleur = couleurDepuisValeur(v);
            if (couleur.empty())
                erreur("MATLAB:hg:InvalidProperty", nom + " must be a color or 'none'.");
            (memeNom(nom, "FaceColor") ? s->couleur : s->couleurBord) = couleur;
            return true;
        }
        for (const char* opacite : {"FaceAlpha", "EdgeAlpha"})
            if (memeNom(nom, opacite)) {
                if (!v.estScalaire() || !(v.scal() >= 0 && v.scal() <= 1))
                    erreur("MATLAB:hg:InvalidProperty", nom + " must be a number from 0 to 1.");
                if (opacite[0] == 'F') s->opacite = v.scal();
                else s->propres["edgealpha"] = Valeur::scalaire(v.scal());
                return true;
            }
    }
    if (s->genre == GenreTrace::Surface && (memeNom(nom, "ZData") || memeNom(nom, "CData"))) {
        std::vector<double> valeurs = versVecteur(v);
        const bool z = memeNom(nom, "ZData");
        if (z && (v.nlignes() != s->lignesGrille || v.ncolonnes() != s->colonnesGrille)) {
            if (v.nlignes() < 2 || v.ncolonnes() < 2)
                erreur("MATLAB:hg:InvalidData", "ZData must be at least a 2x2 matrix.");
            // Une autre grille. XData et YData sont les siens s'ils ont déjà
            // été donnés à cette taille ; sinon, ses rangs.
            const int l = v.nlignes(), c = v.ncolonnes();
            s->lignesGrille = l;
            s->colonnesGrille = c;
            for (const bool x : {true, false}) {
                std::vector<double> places;
                const auto attente = s->propres.find(x ? "xdata" : "ydata");
                if (attente != s->propres.end())
                    places = grilleSurface(attente->second, l, c, x);
                if (places.empty())
                    for (int k = 0; k < l * c; ++k) places.push_back(x ? k / l + 1 : k % l + 1);
                (x ? s->x : s->y) = places;
            }
            s->propres.erase("xdata");
            s->propres.erase("ydata");
            s->valeursCouleurPoints = valeurs;
            s->normalesSommets.clear();
        }
        if (valeurs.size() != s->z.size() && !z)
            erreur("MATLAB:hg:InvalidData", "CData must have the size of ZData.");
        // Sans CData donnée, la couleur est la hauteur.
        const bool hauteur = s->valeursCouleurPoints == s->z;
        if (z) s->z = valeurs;
        if (!z || hauteur) s->valeursCouleurPoints = valeurs;
        return true;
    }
    if (s->genre == GenreTrace::Surface && (memeNom(nom, "XData") || memeNom(nom, "YData"))) {
        const bool x = memeNom(nom, "XData");
        const std::vector<double> places =
            grilleSurface(v, s->lignesGrille, s->colonnesGrille, x);
        // D'une autre taille, elle attend le ZData qui ira avec.
        if (places.empty()) s->propres[x ? "xdata" : "ydata"] = v;
        else (x ? s->x : s->y) = places;
        return true;
    }
    if (s->genre == GenreTrace::Image && (memeNom(nom, "XData") || memeNom(nom, "YData"))) {
        const bool x = memeNom(nom, "XData");
        const std::vector<double> places = versVecteur(v);
        const int n = x ? s->largeurImage : s->hauteurImage;
        std::vector<double>& bords = x ? s->x : s->y;
        if (s->sommetsImage && places.size() > 1)
            bords = {places.front(), places.back()};
        else
            bords = bordsImage(places, n);
        return true;
    }
    if (s->genre == GenreTrace::Image && memeNom(nom, "CDataMapping")) {
        const std::string mode = v.estTexte() || v.estChaine() ? enBas(v.versTexte()) : "";
        if (mode != "direct" && mode != "scaled")
            erreur("MATLAB:datatypes:InvalidEnumValueFor",
                   "Error setting property 'CDataMapping'. Value must be one of: 'direct', "
                   "'scaled'.");
        s->imageDirecte = mode == "direct";
        return true;
    }
    if (s->genre == GenreTrace::Image && memeNom(nom, "CData")) {
        const int largeur = s->largeurImage, hauteur = s->hauteurImage;
        poserCouleursImage(*s, v);
        // d'autres dimensions : la place par défaut suit, une place donnée reste
        auto suivre = [&](std::vector<double>& bords, int avant, int apres) {
            if (avant == apres || s->sommetsImage) return;
            bords = bordsImage(bords == bordsImage({}, avant) ? std::vector<double>{}
                                                              : centresImage(bords, avant),
                               apres);
        };
        suivre(s->x, largeur, s->largeurImage);
        suivre(s->y, hauteur, s->hauteurImage);
        return true;
    }
    if (sorteTrace(*s).nom == std::string("Patch")) {
        if (memeNom(nom, "Faces") || memeNom(nom, "Vertices")) {
            ecrireFacesOuSommets(*s, nom, v);
            return true;
        }
        if (memeNom(nom, "XData") || memeNom(nom, "YData") || memeNom(nom, "ZData")) {
            s->propres.erase("facesdonnees");
            s->propres.erase("sommetsdonnes");
        }
    }
    if (memeNom(nom, "XData")) {
        s->x = versVecteur(v);
        if (!s->xVraies.empty()) s->xVraies = s->x;
        return true;
    }
    if (memeNom(nom, "YData")) {
        s->y = versVecteur(v);
        if (!s->yVraies.empty()) s->yVraies = s->y;
        return true;
    }
    // Le Z d'une image, ce sont ses couleurs : CData.
    if (memeNom(nom, "ZData") && s->genre != GenreTrace::Image) {
        s->z = versVecteur(v);
        return true;
    }
    if (memeNom(nom, "Color")) {
        std::string couleur = couleurDepuisValeur(v);
        if (!couleur.empty()) {
            s->couleur = couleur;
            s->rangCouleur = 0;
        }
        return true;
    }
    if (memeNom(nom, "LineWidth")) { s->epaisseur = v.scal(); return true; }
    if (memeNom(nom, "LineStyle")) { s->style = v.versTexte(); return true; }
    if (memeNom(nom, "Marker")) { s->marqueur = v.versTexte(); return true; }
    if (memeNom(nom, "DisplayName")) { s->etiquette = v.versTexte(); return true; }
    // Un texte pose par « text(x,y,'ici') » : sa chaine, sa taille, son
    // interprete.
    if (memeNom(nom, "String")) {
        s->legendeConstante = texteEnLignes(v, s->texteEnLignes);
        return true;
    }
    if (memeNom(nom, "Interpreter")) { s->interprete = interpreteValide(v); return true; }
    if (memeNom(nom, "MarkerSize")) { s->tailleMarqueur = v.scal(); return true; }
    if (memeNom(nom, "MarkerFaceColor") || memeNom(nom, "MarkerEdgeColor")) {
        std::string couleur;
        std::string texte = (v.estTexte() || v.estChaine()) ? v.versTexte() : std::string();
        for (auto& c : texte) c = (char)std::tolower((unsigned char)c);
        if (texte == "none" || texte == "auto") couleur = texte;
        else couleur = couleurDepuisValeur(v);
        if (couleur.empty()) couleur = "none";
        if (memeNom(nom, "MarkerFaceColor")) s->couleurFaceMarqueur = couleur;
        else s->couleurBordMarqueur = couleur;
        return true;
    }
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class '" + sorteTrace(*s).nom + "'.");
}

bool lireLigne(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    Serie* s = serieDe(it, p);
    if (communeAbsente(*s, nom)) return false;
    if (memeNom(nom, "Type")) { sortie = Valeur::texte(sorteTrace(*s).type); return true; }
    if (memeNom(nom, "Visible")) { sortie = marche(s->visible); return true; }
    if (memeNom(nom, "AffectAutoLimits")) { sortie = marche(s->compteLimites); return true; }
    if (memeNom(nom, "Annotation")) {
        Valeur legende = Valeur::structureVide();
        legende.poserChamp("IconDisplayStyle", marche(!s->horsLegende));
        sortie = Valeur::structureVide();
        sortie.poserChamp("LegendInformation", legende);
        return true;
    }
    if (memeNom(nom, "Children") && s->bulles.empty()) {
        sortie = aucunObjet();
        return true;
    }
    if (s->genre == GenreTrace::Texte && memeNom(nom, "Clipping") &&
        !s->communes.autres.count("clipping")) {
        sortie = Valeur::texte("off");   // page Text Properties
        return true;
    }
    if (lireCommune(s->communes, nom, sortie)) return true;
    if (lirePropre(*s, nom, sortie)) return true;
    if (!proprieteAdmise(*s, nom)) return false;
    if (s->genre == GenreTrace::Texte &&
        lireTextePose(*figureDe(it, p), *axesDe(it, p), *s, nom, sortie))
        return true;
    if (s->genre == GenreTrace::Lumiere) return lireLumiere(it, p, *s, nom, sortie);
    if (s->animee) {
        if (memeNom(nom, "MaximumNumPoints")) {
            sortie = Valeur::scalaire(s->pointsMax);
            return true;
        }
        for (const char* absente : {"XData", "YData", "ZData", "String", "Position"})
            if (memeNom(nom, absente)) return false;
    }
    if (memeNom(nom, "SeriesIndex")) {
        // Une droite, une bande et un texte n'ont pas de rang d'office.
        const bool sansRang = s->rangCouleur == 0 && (s->genre == GenreTrace::Constante ||
                                                      s->genre == GenreTrace::Texte);
        sortie = sansRang ? Valeur::texte("none") : Valeur::scalaire(s->rangCouleur);
        return true;
    }
    // Les bulles de données posées sur la série sont ses enfants.
    if (memeNom(nom, "Children") && !s->bulles.empty()) {
        sortie = poigneesBulles((int)p.champ("NumeroFigure").scal(),
                                (int)p.champ("NumeroAxe").scal(), *s);
        return true;
    }
    if ((s->genre == GenreTrace::Surface || s->genre == GenreTrace::Polygone) &&
        lireEclairageSerie(*s, nom, sortie))
        return true;
    if (sorteTrace(*s).nom == std::string("Patch") && lireFacesEtSommets(*s, nom, sortie))
        return true;
    if (s->genre == GenreTrace::Surface) {
        if (memeNom(nom, "XData")) { sortie = matriceGrille(*s, s->x); return true; }
        if (memeNom(nom, "YData")) { sortie = matriceGrille(*s, s->y); return true; }
        if (memeNom(nom, "ZData")) { sortie = matriceGrille(*s, s->z); return true; }
        if (memeNom(nom, "CData")) {
            sortie = matriceGrille(*s, s->valeursCouleurPoints);
            return true;
        }
    }
    if (s->genre == GenreTrace::Surface || s->genre == GenreTrace::Polygone) {
        if (memeNom(nom, "FaceColor")) {
            sortie = couleurLue(s->modeFaces);
            return true;
        }
        if (memeNom(nom, "EdgeColor")) {
            sortie = couleurLue(s->modeAretes);
            return true;
        }
        if (memeNom(nom, "FaceAlpha")) { sortie = Valeur::scalaire(s->opacite); return true; }
        if (memeNom(nom, "EdgeAlpha")) { sortie = Valeur::scalaire(opaciteBord(*s)); return true; }
    }
    if (s->genre == GenreTrace::Image) {
        if (memeNom(nom, "XData") || memeNom(nom, "YData")) {
            const bool x = memeNom(nom, "XData");
            const std::vector<double>& bords = x ? s->x : s->y;
            const int n = x ? s->largeurImage : s->hauteurImage;
            if (!s->sommetsImage || bords.size() < 2 || n < 2) {
                sortie = Valeur::ligne(centresImage(bords, n));
                return true;
            }
            sortie = Valeur::matrice(1, n);  // un sommet par colonne, ou par ligne
            const bool defaut = bords == bordsImage({}, n);
            const double a = defaut ? 1 : bords[0], b = defaut ? n : bords[1];
            for (int k = 0; k < n; ++k) sortie.re[(std::size_t)k] = a + (b - a) * k / (n - 1);
            return true;
        }
        if (memeNom(nom, "CData")) {
            sortie = Valeur::matrice(s->hauteurImage, s->largeurImage);
            if (s->imageRvb) sortie.dims = {s->hauteurImage, s->largeurImage, 3};
            sortie.re.assign(s->z.begin(), s->z.end());
            sortie.classe = s->classeImage;
            if (s->echelleImage != 1.0)
                for (auto& valeur : sortie.re) valeur = std::round(valeur * s->echelleImage);
            return true;
        }
        if (memeNom(nom, "CDataMapping")) {
            sortie = Valeur::texte(s->imageDirecte ? "direct" : "scaled");
            return true;
        }
    }
    if (s->genre == GenreTrace::Constante && lireConstante(*axesDe(it, p), *s, nom, sortie))
        return true;
    if (s->genre == GenreTrace::Constante && s->x.size() >= 2) {
        if (memeNom(nom, "FaceColor")) { sortie = couleurLue(s->couleur); return true; }
        if (memeNom(nom, "EdgeColor")) { sortie = couleurLue(s->couleurBord); return true; }
        if (memeNom(nom, "FaceAlpha")) { sortie = Valeur::scalaire(s->opacite); return true; }
        if (memeNom(nom, "EdgeAlpha")) { sortie = Valeur::scalaire(opaciteBord(*s)); return true; }
    }
    if (memeNom(nom, "MarkerSize")) { sortie = Valeur::scalaire(s->tailleMarqueur); return true; }
    if (memeNom(nom, "MarkerFaceColor")) {
        sortie = couleurLue(s->couleurFaceMarqueur.empty() ? "none" : s->couleurFaceMarqueur);
        return true;
    }
    if (memeNom(nom, "MarkerEdgeColor")) {
        sortie = couleurLue(s->couleurBordMarqueur.empty() ? "auto" : s->couleurBordMarqueur);
        return true;
    }
    // Une courbe de l'espace garde ses vraies coordonnees a cote de la
    // projection : ce sont elles qu'on rend.
    if (memeNom(nom, "XData")) {
        sortie = depuisVecteur(s->xVraies.empty() ? s->x : s->xVraies);
        return true;
    }
    if (memeNom(nom, "YData")) {
        sortie = depuisVecteur(s->yVraies.empty() ? s->y : s->yVraies);
        return true;
    }
    if (memeNom(nom, "ZData") && s->genre != GenreTrace::Image) {
        sortie = depuisVecteur(s->z);
        return true;
    }
    if (memeNom(nom, "Color")) { sortie = couleurLue(s->couleur); return true; }
    if (memeNom(nom, "LineWidth")) { sortie = Valeur::scalaire(s->epaisseur); return true; }
    if (memeNom(nom, "LineStyle")) { sortie = Valeur::texte(s->style); return true; }
    if (memeNom(nom, "Marker")) {
        sortie = Valeur::texte(s->marqueur.empty() ? "none" : s->marqueur);
        return true;
    }
    if (memeNom(nom, "DisplayName")) { sortie = Valeur::texte(s->etiquette); return true; }
    if (memeNom(nom, "UserData")) { sortie = s->donneesUtilisateur; return true; }
    if (memeNom(nom, "String")) {
        sortie = lignesDuTexte(s->legendeConstante, s->texteEnLignes);
        return true;
    }
    if (memeNom(nom, "Interpreter")) { sortie = Valeur::texte(s->interprete); return true; }
    if (memeNom(nom, "Parent")) {
        sortie = poigneeAxe(it, (int)p.champ("NumeroFigure", 0).scal(),
                            (int)p.champ("NumeroAxe", 0).scal());
        return true;
    }
    return false;
}

// 'on' ou 'off', vrai ou faux, comme MATLAB les accepte.
bool lireMarche(const Valeur& v, const std::string& nom) {
    if (v.estTexte() || v.estChaine()) {
        std::string t = v.versTexte();
        for (auto& c : t) c = (char)std::tolower((unsigned char)c);
        if (t == "on") return true;
        if (t == "off") return false;
    } else if ((v.estNumerique() || v.classe == Classe::Logique) && v.estScalaire()) {
        return v.re[0] != 0;
    }
    erreur("MATLAB:datatypes:onoffboolean:IncorrectValue",
           "Invalid value for '" + nom + "' property. Specify 'on' or 'off'.");
}

bool ecrireFigure(Interpreteur& it, const Valeur& p, const std::string& nom,
                  const Valeur& v) {
    auto f = figureDe(it, p);
    if (memeNom(nom, "Name")) { f->nom = v.versTexte(); return true; }
    if (memeNom(nom, "Position") || memeNom(nom, "OuterPosition")) {
        auto b = versVecteur(v);
        if (b.size() == 4) placerFigure(*f, {b[0], b[1], b[2], b[3]});
        return true;
    }
    if (memeNom(nom, "Color")) {
        std::string c = couleurDepuisValeur(v);
        if (c.empty() || c == "none")
            erreur("MATLAB:hg:ColorSpec_InvalidSpec",
                   "Invalid color specification for property 'Color'.");
        f->couleur = c;
        return true;
    }
    // L'axe courant de la figure (page Figure Properties, CurrentAxes).
    if (memeNom(nom, "CurrentAxes")) {
        if (v.nelem() == 0 && f->axes.empty()) return true;
        const bool axe = v.classe == Classe::Objet && v.nelem() == 1 &&
                         estClasseAxes(v.nomObjet) && !v.aChamp("NumeroSerie") &&
                         (int)v.champ("NumeroFigure").scal() == f->numero;
        for (std::size_t k = 0; axe && k < f->axes.size(); ++k)
            if (f->axes[k] && f->axes[k]->identifiant == (int)v.champ("NumeroAxe").scal()) {
                f->axeCourant = (int)k;
                return true;
            }
        erreur("MATLAB:hg:InvalidProperty",
               "Invalid value for 'CurrentAxes' property. Specify an axes of the figure.");
    }
    if (memeNom(nom, "NumberTitle")) { f->titreNumero = lireMarche(v, nom); return true; }
    if (memeNom(nom, "NextPlot")) {
        f->suiteTrace = suiteTraceDepuis(v, {"add", "new", "replace", "replacechildren"});
        return true;
    }
    if (memeNom(nom, "Visible")) { f->visible = lireMarche(v, nom); return true; }
    if (memeNom(nom, "Tag")) { f->etiquette = v.versTexte(); return true; }
    if (memeNom(nom, "UserData")) { f->donneesUtilisateur = v; return true; }
    if (memeNom(nom, "Units")) {
        std::string unite = v.versTexte();
        for (auto& c : unite) c = (char)std::tolower((unsigned char)c);
        if (unite != "pixels")
            erreur("MATLAB:hg:InvalidProperty",
                   "MatLibre measures figures in pixels only: unit '" + v.versTexte() +
                       "' would have no effect.");
        return true;
    }
    // Le menu et la barre de la fenêtre : celle du bureau a toujours les
    // siens ; les accepter laisse tourner les programmes, sans mentir sur
    // ce qu'on voit des tracés.
    if (memeNom(nom, "MenuBar") || memeNom(nom, "ToolBar") ||
        memeNom(nom, "DockControls") || memeNom(nom, "Resize"))
        return true;
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class 'Figure'.");
}

// --- lecture -------------------------------------------------------------

// Le parent d'un axe, qui est aussi celui de sa légende et de sa barre : une
// disposition en tuiles, un panneau ou un onglet, sinon la figure.
Valeur parentDeLAxe(const Figure& f, const Axes& a) {
    if (a.mosaique) return poigneeMosaique(f.numero, a.mosaique);
    const Controle* c = a.conteneur ? trouverControle(f, a.conteneur) : nullptr;
    return c ? controles::poigneeControle(f.numero, *c) : poignee(CLASSE_FIGURE, f.numero, 0);
}

bool lireAxes(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    auto a = axesDe(it, p);
    if (memeNom(nom, "CLim")) {
        double bas, haut;
        limitesCouleur(*a, bas, haut);
        sortie = Valeur::ligne({bas, haut});
        return true;
    }
    if (memeNom(nom, "CLimMode")) {
        sortie = Valeur::texte(a->climManuelle ? "manual" : "auto");
        return true;
    }
    if (memeNom(nom, "ColorOrder")) {
        sortie = ordreCouleursEnValeur(a->ordreCouleurs.size() >= 3 ? a->ordreCouleurs
                                                                    : ordreCouleursParDefaut());
        return true;
    }
    if (memeNom(nom, "ColorOrderIndex")) {
        const std::size_t n = (a->ordreCouleurs.size() >= 3 ? a->ordreCouleurs.size()
                                                            : ordreCouleursParDefaut().size()) / 3;
        sortie = Valeur::scalaire((double)(rangCouleurSuivant(*a) % n) + 1);
        return true;
    }
    if (memeNom(nom, "NextSeriesIndex")) {
        sortie = Valeur::scalaire(a->rangCouleurImpose > 0
                                      ? 0.0 : (double)rangCouleurSuivant(*a) + 1);
        return true;
    }
    if (memeNom(nom, "AmbientLightColor")) {
        sortie = Valeur::ligne({a->couleurAmbiante[0], a->couleurAmbiante[1],
                                a->couleurAmbiante[2]});
        return true;
    }
    if (memeNom(nom, "Colormap")) {
        const auto& palette = paletteEnVigueur(*figureDe(it, p), *a);
        int m = (int)(palette.size() / 3);
        sortie = Valeur::matrice(m, 3);
        for (int i = 0; i < m; ++i)
            for (int j = 0; j < 3; ++j)
                sortie.re[(std::size_t)i + (std::size_t)j * (std::size_t)m] =
                    palette[3 * (std::size_t)i + (std::size_t)j];
        return true;
    }
    if (memeNom(nom, "UserData")) {
        sortie = a->donneesUtilisateur;
        return true;
    }
    if (memeNom(nom, "Color")) { sortie = couleurLue(a->fond); return true; }
    if (lireGraduations(*a, coteDe(*a, p) == 1 ? 'd' : 'y', nom, sortie)) return true;
    if (memeNom(nom, "DataAspectRatio") || memeNom(nom, "PlotBoxAspectRatio")) {
        double r[3];
        rapportsAffiches(*a, memeNom(nom, "DataAspectRatio"), r);
        sortie = Valeur::ligne({r[0], r[1], r[2]});
        return true;
    }
    if (memeNom(nom, "DataAspectRatioMode") || memeNom(nom, "PlotBoxAspectRatioMode")) {
        const bool manuel =
            memeNom(nom, "DataAspectRatioMode") ? a->donneesManuelles : a->boiteManuelle;
        sortie = Valeur::texte(manuel ? "manual" : "auto");
        return true;
    }
    if (memeNom(nom, "XLimMode") || memeNom(nom, "YLimMode") || memeNom(nom, "ZLimMode")) {
        const bool manuel = memeNom(nom, "XLimMode")   ? a->limitesManuellesX
                            : memeNom(nom, "ZLimMode") ? a->limitesManuellesZ
                            : coteDe(*a, p) == 1       ? a->limitesManuellesYDroite
                                                       : a->limitesManuellesY;
        sortie = Valeur::texte(manuel ? "manual" : "auto");
        return true;
    }
    if (coteDe(*a, p) == 1) {
        if (memeNom(nom, "YLim")) {
            double ymin, ymax;
            limitesAxeDroite(*a, ymin, ymax);
            sortie = Valeur::ligne({ymin, ymax});
            return true;
        }
        if (memeNom(nom, "YScale")) {
            sortie = Valeur::texte(a->logYDroite ? "log" : "linear");
            return true;
        }
        if (memeNom(nom, "YLabel")) {
            sortie = poigneeTexte((int)p.champ("NumeroFigure", 0).scal(),
                                  (int)p.champ("NumeroAxe", 0).scal(), "ylabeldroite");
            return true;
        }
    }
    if (memeNom(nom, "ZLim")) {
        double zmin, zmax;
        limitesAxeZ(*a, zmin, zmax);
        sortie = Valeur::ligne({zmin, zmax});
        return true;
    }
    if (memeNom(nom, "View")) {
        sortie = Valeur::ligne({a->azimut, a->elevation});
        return true;
    }
    if (memeNom(nom, "TickLabelInterpreter")) {
        sortie = Valeur::texte(interpreteDe(*a, "ticks"));
        return true;
    }
    if (memeNom(nom, "ZTickLabelRotation")) {
        sortie = Valeur::scalaire(a->angleTicksZ);
        return true;
    }
    if (memeNom(nom, "XTickLabelRotation") || memeNom(nom, "YTickLabelRotation")) {
        sortie = Valeur::scalaire(memeNom(nom, "XTickLabelRotation") ? a->angleTicksX
                                                                      : a->angleTicksY);
        return true;
    }
    if (memeNom(nom, "XLim") || memeNom(nom, "YLim")) {
        // Une borne donnée se lit sans parcourir les courbes : des axes
        // liés relisent les leurs à chaque commande.
        if (memeNom(nom, "XLim") && a->limitesManuellesX) {
            sortie = Valeur::ligne({a->xmin, a->xmax});
            return true;
        }
        if (memeNom(nom, "YLim") && a->limitesManuellesY) {
            sortie = Valeur::ligne({a->ymin, a->ymax});
            return true;
        }
        double xmin, xmax, ymin, ymax;
        limitesAxe(*a, xmin, xmax, ymin, ymax);
        sortie = memeNom(nom, "XLim") ? Valeur::ligne({xmin, xmax})
                                      : Valeur::ligne({ymin, ymax});
        return true;
    }
    if (memeNom(nom, "XScale")) {
        sortie = Valeur::texte(a->logX ? "log" : "linear");
        return true;
    }
    if (memeNom(nom, "YScale")) {
        sortie = Valeur::texte(a->logY ? "log" : "linear");
        return true;
    }
    if (memeNom(nom, "XDir")) {
        sortie = Valeur::texte(a->xInverse ? "reverse" : "normal");
        return true;
    }
    if (memeNom(nom, "YDir")) {
        sortie = Valeur::texte(a->yInverse ? "reverse" : "normal");
        return true;
    }
    if (memeNom(nom, "XGrid") || memeNom(nom, "YGrid")) { sortie = marche(a->grille); return true; }
    if (memeNom(nom, "Box")) { sortie = marche(a->boite); return true; }
    if (memeNom(nom, "Visible")) { sortie = marche(a->axesVisibles); return true; }
    if (memeNom(nom, "NextPlot")) {
        sortie = Valeur::texte(a->tenir ? "add" : a->suiteTrace);
        return true;
    }
    if (memeNom(nom, "FontSize")) { sortie = Valeur::scalaire(a->taillePolice); return true; }
    // Gauche, bas, largeur, hauteur, l'origine en bas a gauche du conteneur ;
    // TightInset : ce que les textes prennent a gauche, en bas, a droite et
    // en haut de la boite.
    const bool contour = memeNom(nom, "OuterPosition"), textes = memeNom(nom, "TightInset");
    if (contour || textes || memeNom(nom, "Position") || memeNom(nom, "InnerPosition")) {
        const auto f = figureDe(it, p);
        const PlaceAxe place = placeAxe(*f, *a);
        const double* r = textes ? place.textes : contour ? place.contour : place.boite;
        double enX, enY;
        parUnite(*a, *f, enX, enY);
        sortie = Valeur::ligne({r[0] * enX, r[1] * enY, r[2] * enX, r[3] * enY});
        return true;
    }
    if (memeNom(nom, "PositionConstraint")) {
        sortie = Valeur::texte(a->positionManuelle && a->boiteImposee ? "innerposition"
                                                                      : "outerposition");
        return true;
    }
    if (memeNom(nom, "Units")) { sortie = Valeur::texte(a->unites); return true; }
    // « get(gca,'Title') » rend la poignee du texte, comme MATLAB : c'est
    // sur elle qu'on ecrit ensuite la taille de police.
    if (memeNom(nom, "Title") || memeNom(nom, "XLabel") || memeNom(nom, "YLabel") ||
        memeNom(nom, "ZLabel") || memeNom(nom, "Subtitle")) {
        const char* cible = memeNom(nom, "Subtitle") ? "subtitle"
                            : memeNom(nom, "XLabel") ? "xlabel"
                            : memeNom(nom, "YLabel") ? "ylabel"
                            : memeNom(nom, "ZLabel") ? "zlabel"
                                                     : "title";
        sortie = poigneeTexte((int)p.champ("NumeroFigure", 0).scal(),
                              (int)p.champ("NumeroAxe", 0).scal(), cible);
        return true;
    }
    if (memeNom(nom, "TitleHorizontalAlignment")) {
        sortie = Valeur::texte(a->alignementTitre == 'l'   ? "left"
                               : a->alignementTitre == 'r' ? "right"
                                                           : "center");
        return true;
    }
    if (memeNom(nom, "Layout")) {
        sortie = lireTuile(a->mosaique, a->tuile, true);
        return true;
    }
    if (memeNom(nom, "Type")) { sortie = Valeur::texte("axes"); return true; }
    if (memeNom(nom, "PickableParts") && !a->communes.autres.count("pickableparts")) {
        sortie = Valeur::texte("all");   // page Axes Properties
        return true;
    }
    if (lireCommune(a->communes, nom, sortie)) return true;
    // Le parent d'un axe est sa figure, et une figure est une poignee :
    // rendre son numero obligeait a savoir de quel cote de l'arbre on se
    // trouvait pour lire la suite.
    if (memeNom(nom, "Parent")) {
        sortie = parentDeLAxe(*figureDe(it, p), *a);
        return true;
    }
    // « get(gca,'Children') » : les courbes de l'axe, la derniere tracee
    // en tete, comme MATLAB les empile.
    if (memeNom(nom, "Children")) {
        std::vector<int> series;
        for (auto s = a->series.rbegin(); s != a->series.rend(); ++s)
            if (!s->maitre && estDecouvrable(s->communes))
                series.push_back(s->identifiant);
        sortie = poigneesDansAxe((int)p.champ("NumeroFigure", 0).scal(), *a, series);
        return true;
    }
    return false;
}

bool lireFigure(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    auto f = figureDe(it, p);
    if (memeNom(nom, "Name")) { sortie = Valeur::texte(f->nom); return true; }
    if (memeNom(nom, "Number")) { sortie = Valeur::scalaire(f->numero); return true; }
    if (memeNom(nom, "Position")) {
        const std::array<double, 4> b = positionFigure(*f);
        sortie = Valeur::ligne({b[0], b[1], b[2], b[3]});
        return true;
    }
    if (memeNom(nom, "Type")) { sortie = Valeur::texte("figure"); return true; }
    if (memeNom(nom, "Color")) {
        sortie = tripletDe(f->couleur.empty() ? std::string("#FFFFFF") : f->couleur);
        return true;
    }
    if (memeNom(nom, "NumberTitle")) { sortie = marche(f->titreNumero); return true; }
    if (memeNom(nom, "NextPlot")) { sortie = Valeur::texte(f->suiteTrace); return true; }
    if (memeNom(nom, "Visible")) { sortie = marche(f->visible); return true; }
    if (memeNom(nom, "Tag")) { sortie = Valeur::texte(f->etiquette); return true; }
    if (memeNom(nom, "UserData")) { sortie = f->donneesUtilisateur; return true; }
    if (memeNom(nom, "Units")) { sortie = Valeur::texte("pixels"); return true; }
    if (memeNom(nom, "CurrentAxes")) {
        sortie = Valeur::vide();
        if (f->axeCourant >= 0 && f->axeCourant < (int)f->axes.size() &&
            f->axes[(std::size_t)f->axeCourant])
            sortie = poigneeAxe(it, f->numero,
                                f->axes[(std::size_t)f->axeCourant]->identifiant);
        return true;
    }
    if (memeNom(nom, "Parent")) { sortie = poigneeRacine(); return true; }
    // « get(gcf,'Children') » : les axes de la figure, le dernier cree en
    // tete, comme MATLAB les empile. Sans eux, un parcours de l'arbre
    // graphique s'arretait a la figure.
    if (memeNom(nom, "Children")) {
        std::vector<int> identifiants;
        for (auto axe = f->axes.rbegin(); axe != f->axes.rend(); ++axe)
            if (*axe && !(*axe)->mosaique) identifiants.push_back((*axe)->identifiant);
        // Une mosaïque et un titre commun, à leur rang de création.
        std::vector<int> cadres;
        for (const auto& c : tousLesCadres(*f))
            if (c->cadre && !c->mosaique) cadres.push_back(c->identifiant);
        std::sort(cadres.begin(), cadres.end());
        for (int c : cadres)
            identifiants.insert(std::find_if(identifiants.begin(), identifiants.end(),
                                             [&](int autre) { return autre < c; }),
                                c);
        std::vector<Valeur> enfants;
        for (int e : identifiants) enfants.push_back(poigneeAxe(it, f->numero, e));
        sortie = controles::tableauPoignees(enfants);
        if (enfants.empty()) {
            sortie = Valeur::structureVide();
            sortie.dims = {0, 1};
            sortie.classe = Classe::Objet;
            sortie.nomObjet = CLASSE_AXES;
        }
        return true;
    }
    return false;
}

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

// Les figures ouvertes, la courante en tête puis les autres de la plus
// récente à la plus ancienne : l'ordre d'empilement de MATLAB.
Valeur figuresOuvertes(Interpreteur& it) {
    std::vector<int> numeros;
    auto courante = it.figures.find(it.figureCourante);
    if (courante != it.figures.end() && courante->second && poigneeVisible(*courante->second))
        numeros.push_back(it.figureCourante);
    for (auto f = it.figures.rbegin(); f != it.figures.rend(); ++f)
        if (f->second && f->first != it.figureCourante && poigneeVisible(*f->second))
            numeros.push_back(f->first);
    Valeur v = Valeur::structureVide();
    v.dims = {(int)numeros.size(), 1};
    for (std::size_t k = 0; k < numeros.size(); ++k) {
        v.poserChamp("NumeroFigure", Valeur::scalaire(numeros[k]), k);
        v.poserChamp("NumeroAxe", Valeur::scalaire(0), k);
    }
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_FIGURE;
    if (numeros.empty()) v = Valeur::vide();
    return v;
}

// L'écran : MatLibre n'en interroge aucun (la console n'en a pas), et
// rend celui d'un écran courant, 1920 sur 1080 à 96 points par pouce.
bool lireRacine(Interpreteur& it, const std::string& nom, Valeur& sortie) {
    if (memeNom(nom, "CurrentFigure")) {
        auto f = it.figures.find(it.figureCourante);
        sortie = f != it.figures.end() && f->second && poigneeVisible(*f->second)
                     ? poignee(CLASSE_FIGURE, it.figureCourante, 0)
                     : Valeur::vide();
        return true;
    }
    if (memeNom(nom, "Children")) { sortie = figuresOuvertes(it); return true; }
    if (memeNom(nom, "ScreenSize") || memeNom(nom, "MonitorPositions")) {
        sortie = Valeur::ligne(
            {1, 1, (double)ecranDesFigures().largeur, (double)ecranDesFigures().hauteur});
        return true;
    }
    if (memeNom(nom, "ScreenPixelsPerInch")) { sortie = Valeur::scalaire(96); return true; }
    if (memeNom(nom, "Units")) { sortie = Valeur::texte("pixels"); return true; }
    if (memeNom(nom, "Type")) { sortie = Valeur::texte("root"); return true; }
    if (memeNom(nom, "Tag")) { sortie = Valeur::texte(""); return true; }
    if (memeNom(nom, "Parent")) { sortie = Valeur::vide(); return true; }
    if (memeNom(nom, "RecursionLimit")) {
        sortie = Valeur::scalaire(it.limiteRecursion);
        return true;
    }
    // La page de « diary » : get(0,'Diary') rend 'on' ou 'off', et
    // get(0,'DiaryFile') le nom du journal.
    if (memeNom(nom, "Diary")) {
        sortie = Valeur::texte(it.affichage.journalOuvert() ? "on" : "off");
        return true;
    }
    if (memeNom(nom, "DiaryFile")) {
        sortie = Valeur::texte(it.affichage.nomJournal);
        return true;
    }
    return false;
}

bool ecrireRacine(Interpreteur& it, const std::string& nom, const Valeur& v) {
    if (memeNom(nom, "CurrentFigure")) {
        const int numero = v.classe == Classe::Objet && v.aChamp("NumeroFigure")
                               ? (int)v.champ("NumeroFigure", 0).scal()
                               : (int)v.scal();
        if (!it.figures.count(numero))
            erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
        it.figureCourante = numero;
        return true;
    }
    if (memeNom(nom, "Units")) {
        if (enBas(v.versTexte()) == "pixels") return true;
        erreur("MATLAB:hg:InvalidProperty", "The Units of the root object can only be 'pixels'.");
    }
    if (memeNom(nom, "Tag") && v.nelem() == 0) return true;
    if (memeNom(nom, "RecursionLimit")) {
        const double n = v.estNumerique() && v.nelem() == 1 && v.im.empty() ? v.scal() : 0;
        if (!(n >= 1 && n <= 2147483647.0 && n == std::floor(n)))
            erreur("MATLAB:hg:InvalidProperty",
                   "Error setting property 'RecursionLimit'. Value must be a positive integer.");
        it.limiteRecursion = (int)n;
        return true;
    }
    // « set(groot, 'defaultLineLineWidth', 2) » : les valeurs par défaut ne
    // sont pas tenues. On le dit, sans arrêter un programme qui ne fait
    // qu'embellir ses tracés.
    if (nom.size() > 7 && (nom.compare(0, 7, "default") == 0 || nom.compare(0, 7, "Default") == 0)) {
        const std::string id = "MatLibre:graphics:DefaultsIgnored";
        const std::string message =
            "Graphics defaults are not supported: '" + nom + "' has no effect.";
        it.avertir(message, id);
        return true;
    }
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class 'Root'.");
}

// set(poignee, 'Nom', valeur, ...) — la forme historique, toujours en usage.
// Déclarées ici : SET les appelle avant que le fichier ne les définisse.
bool lireLegende(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie);
bool ecrireLegende(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v);
bool lireBarre(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie);
bool ecrireBarre(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v);
bool ecrireParente(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v);
bool estPoigneeCadre(const Valeur& p);
bool lireCadre(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie);
bool ecrireCadre(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v);

// L'élément E d'un tableau de poignées d'une même classe.
Valeur unElement(const Valeur& p, std::size_t e) {
    if (p.nelem() == 1) return p;
    Valeur v = Valeur::structureVide();
    for (const auto& nom : p.champs()) v.poserChamp(nom, p.champ(nom, e));
    v.classe = Classe::Objet;
    v.nomObjet = p.nomObjet;
    return v;
}

FONCTION(fnSetPoignee) {
    (void)nargout;
    if (args.empty()) return {};
    const Valeur p = poigneeDepuisNombre(it, args[0]);
    if (estPoigneePointage(p)) {
        for (std::size_t e = 0; e < p.nelem(); ++e)
            for (std::size_t k = 1; k + 1 < args.size(); k += 2) {
                const std::string nom = args[k].versTexte();
                if (!ecrirePointage(it, unElement(p, e), nom, args[k + 1]))
                    erreur("MATLAB:hg:InvalidProperty",
                           "Unrecognized property '" + nom + "' for class '" +
                               (p.nomObjet.find("DataTip") != std::string::npos
                                    ? "DataTip"
                                    : "DataCursorManager") +
                               "'.");
            }
        return {};
    }
    if (estPoignee(p, CLASSE_RACINE)) {
        for (std::size_t k = 1; k + 1 < args.size(); k += 2)
            if (!ecrireParente(it, p, args[k].versTexte(), args[k + 1]))
                ecrireRacine(it, args[k].versTexte(), args[k + 1]);
        return {};
    }
    bool axes = estPoignee(p, CLASSE_AXES);
    bool figure = estPoignee(p, CLASSE_FIGURE);
    // Une poignee de texte pose dans l'axe porte le nom de classe d'un
    // texte mais se traite comme une serie : c'est « NumeroSerie » qui
    // tranche, non le nom.
    bool texte = estPoigneeEtiquette(p);
    bool ligne = estPoigneeSerie(p);
    bool legende = estPoigneeLegende(p);
    bool barre = estPoigneeBarre(p);
    const bool cadre = estPoigneeCadre(p);
    if (!axes && !figure && !texte && !ligne && !legende && !barre && !cadre) return {};
    // « set(h, ...) » sur un tableau de poignees ecrit sur chacune.
    std::size_t combien = ligne ? std::max<std::size_t>(1, p.nelem()) : 1;
    for (std::size_t e = 0; e < combien; ++e) {
        Valeur cible = p;
        if (ligne && combien > 1) {
            cible = Valeur::structureVide();
            cible.poserChamp("NumeroFigure", p.champ("NumeroFigure", e));
            cible.poserChamp("NumeroAxe", p.champ("NumeroAxe", e));
            cible.poserChamp("NumeroSerie", p.champ("NumeroSerie", e));
            cible.classe = Classe::Objet;
            cible.nomObjet = p.nomObjet;
        }
        for (std::size_t k = 1; k + 1 < args.size(); k += 2) {
            std::string nom = args[k].versTexte();
            if (cadre) {
                ecrireCadre(it, cible, nom, args[k + 1]);
                continue;
            }
            if (ecrireParente(it, cible, nom, args[k + 1])) continue;
            if (axes) ecrireAxes(it, cible, nom, args[k + 1]);
            else if (texte) ecrireTexte(it, cible, nom, args[k + 1]);
            else if (legende) ecrireLegende(it, cible, nom, args[k + 1]);
            else if (barre) ecrireBarre(it, cible, nom, args[k + 1]);
            else if (ligne) ecrireLigne(it, cible, nom, args[k + 1]);
            else ecrireFigure(it, cible, nom, args[k + 1]);
        }
    }
    return {};
}

// Une mosaïque a ses propriétés, et la place et les textes d'un axe ; un titre
// commun, celles d'un texte.
bool estPoigneeCadre(const Valeur& p) {
    return p.nelem() == 1 && (estPoigneeMosaique(p) || estPoigneeTitreCommun(p));
}

bool lireCadre(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    if (estPoigneeTitreCommun(p)) return lireTitreCommun(it, p, nom, sortie);
    return lireMosaique(it, p, nom, sortie) ||
           (proprieteDeCadre(nom) && lireAxes(it, p, nom, sortie));
}

bool ecrireCadre(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v) {
    const bool titre = estPoigneeTitreCommun(p);
    if (titre ? ecrireTitreCommun(it, p, nom, v)
              : ecrireMosaique(it, p, nom, v) ||
                    (proprieteDeCadre(nom) && ecrireAxes(it, p, nom, v)))
        return true;
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class '" +
               (titre ? "Text" : "TiledChartLayout") + "'.");
}

// La legende a ses propres proprietes : sa chaine est la liste de ses
// entrees, non le titre de l'axe. « String » y rend une cellule quand il
// y a plusieurs entrees, comme dans MATLAB.
bool lireLegende(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    auto a = axesDe(it, p);
    if (memeNom(nom, "Type")) { sortie = Valeur::texte("legend"); return true; }
    if (memeNom(nom, "Parent")) {
        sortie = parentDeLAxe(*figureDe(it, p), *a);
        return true;
    }
    if (memeNom(nom, "Children")) {
        sortie = aucunObjet();
        return true;
    }
    if (memeNom(nom, "String")) {
        if (a->legende.size() == 1) {
            sortie = Valeur::texte(a->legende[0]);
        } else {
            sortie = Valeur::celluleDims({1, (int)a->legende.size()});
            for (std::size_t k = 0; k < a->legende.size(); ++k)
                sortie.cellules[k] = Valeur::texte(a->legende[k]);
        }
        return true;
    }
    if (memeNom(nom, "Visible")) {
        sortie = Valeur::texte(a->legendeVisible ? "on" : "off");
        return true;
    }
    if (memeNom(nom, "FontSize")) {
        sortie = Valeur::scalaire(a->taillePolice);
        return true;
    }
    if (memeNom(nom, "Location")) {
        sortie = Valeur::texte(a->positionLegende);
        return true;
    }
    if (memeNom(nom, "Layout")) {
        sortie = lireTuile(a->mosaique, a->tuileLegende, false);
        return true;
    }
    if (memeNom(nom, "Orientation")) {
        sortie = Valeur::texte(a->legendeHorizontale ? "horizontal" : "vertical");
        return true;
    }
    if (memeNom(nom, "Box")) {
        sortie = Valeur::texte(a->boiteLegende ? "on" : "off");
        return true;
    }
    if (memeNom(nom, "Interpreter")) {
        sortie = Valeur::texte(interpreteDe(*a, "legend"));
        return true;
    }
    return false;
}

bool ecrireLegende(Interpreteur& it, const Valeur& p, const std::string& nom,
                   const Valeur& v) {
    auto a = axesDe(it, p);
    if (memeNom(nom, "String")) {
        a->legende.clear();
        if (v.classe == Classe::Cellule) {
            for (const auto& c : v.cellules) a->legende.push_back(c.versTexte());
        } else if (v.classe == Classe::Chaine && v.nelem() > 1) {
            for (const auto& s : v.chaines) a->legende.push_back(s);
        } else {
            a->legende.push_back(v.versTexte());
        }
        return true;
    }
    if (memeNom(nom, "Visible")) {
        a->legendeVisible = v.versTexte() != "off";
        return true;
    }
    if (memeNom(nom, "FontSize")) {
        a->taillePolice = v.scal();
        return true;
    }
    if (memeNom(nom, "Location")) {
        std::string position = v.versTexte();
        for (auto& c : position) c = (char)std::tolower((unsigned char)c);
        a->positionLegende = position == "none" || (position == "layout" && !a->mosaique)
                                 ? "northeast" : position;
        return true;
    }
    if (memeNom(nom, "Layout")) {
        const auto f = figureDe(it, p);
        ecrireTuile(*f, a->mosaique, a->tuileLegende, v, false);
        if (a->mosaique) a->positionLegende = "layout";
        annoncerGrilles(it, f->numero);
        return true;
    }
    if (memeNom(nom, "Orientation")) {
        std::string o = v.versTexte();
        a->legendeHorizontale = !o.empty() && (o[0] == 'h' || o[0] == 'H');
        return true;
    }
    if (memeNom(nom, "Box")) {
        a->boiteLegende = v.versTexte() != "off";
        return true;
    }
    if (memeNom(nom, "Interpreter")) {
        axesDe(it, p)->interpretes["legend"] = interpreteValide(v);
        return true;
    }
    // Les autres proprietes sont acceptees sans effet : le rendu n'en a
    // pas l'usage, et un programme qui les pose ne doit pas s'arreter.
    if (memeNom(nom, "Color") || memeNom(nom, "Position") ||
        memeNom(nom, "NumColumns") || memeNom(nom, "AutoUpdate"))
        return true;
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class 'Legend'.");
}

// La barre de couleurs : sa position, son etiquette, ses graduations et
// leurs textes se lisent et s'ecrivent, et le trace les suit.
bool lireBarre(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    // La poignee designe bien un axe existant : le verifier ici fait que
    // lire une propriete d'une barre supprimee echoue comme il se doit.
    auto a = axesDe(it, p);
    if (memeNom(nom, "Type")) { sortie = Valeur::texte("colorbar"); return true; }
    if (memeNom(nom, "Parent")) {
        sortie = parentDeLAxe(*figureDe(it, p), *a);
        return true;
    }
    if (memeNom(nom, "Children")) {
        sortie = aucunObjet();
        return true;
    }
    if (memeNom(nom, "Visible")) {
        sortie = marche(a->barreCouleurs);
        return true;
    }
    if (memeNom(nom, "Location")) {
        sortie = Valeur::texte(a->positionBarre);
        return true;
    }
    if (memeNom(nom, "Layout")) {
        sortie = lireTuile(a->mosaique, a->tuileBarre, false);
        return true;
    }
    // L'etiquette est un texte, comme dans MATLAB : « cb.Label.String = 'T' »
    // lit la poignee, puis ecrit sa chaine.
    if (memeNom(nom, "Label")) {
        sortie = poigneeTexte((int)p.champ("NumeroFigure", 0).scal(),
                              (int)p.champ("NumeroAxe", 0).scal(), "colorbarlabel");
        return true;
    }
    if (memeNom(nom, "Ticks")) {
        sortie = depuisVecteur(barreCouleurs(*figureDe(it, p), *a).valeurs);
        return true;
    }
    if (memeNom(nom, "TickLabels")) {
        BarreCouleurs barre = barreCouleurs(*figureDe(it, p), *a);
        sortie = Valeur::celluleDims({(int)barre.textes.size(), 1});
        for (std::size_t k = 0; k < barre.textes.size(); ++k)
            sortie.cellules[k] = Valeur::texte(barre.textes[k]);
        return true;
    }
    if (memeNom(nom, "Limits")) {
        double bas, haut;
        limitesCouleur(*a, bas, haut);
        sortie = Valeur::ligne({bas, haut});
        return true;
    }
    if (memeNom(nom, "Type")) {
        sortie = Valeur::texte("colorbar");
        return true;
    }
    return false;
}

bool ecrireBarre(Interpreteur& it, const Valeur& p, const std::string& nom,
                 const Valeur& v) {
    auto a = axesDe(it, p);
    if (memeNom(nom, "Visible")) {
        a->barreCouleurs = vraiDe(v);
        return true;
    }
    if (memeNom(nom, "Location")) {
        std::string ou = v.versTexte();
        for (auto& c : ou) c = (char)std::tolower((unsigned char)c);
        static const char* permises[] = {"east",         "west",        "north",
                                         "south",        "eastoutside", "westoutside",
                                         "northoutside", "southoutside"};
        for (const char* permise : permises)
            if (ou == permise) {
                a->positionBarre = ou;
                return true;
            }
        if (ou == "layout" && a->mosaique) {
            a->positionBarre = ou;
            return true;
        }
        erreur("MATLAB:colorbar:InvalidLocation",
               "Invalid location '" + v.versTexte() + "' for a colorbar.");
    }
    if (memeNom(nom, "Layout")) {
        // « cb.Layout.Tile = 'east' » : la barre quitte son axe pour sa tuile,
        // et Location dit « A tile in a tiled chart layout ».
        const auto f = figureDe(it, p);
        ecrireTuile(*f, a->mosaique, a->tuileBarre, v, false);
        if (a->mosaique) a->positionBarre = "layout";
        annoncerGrilles(it, f->numero);
        return true;
    }
    if (memeNom(nom, "Label")) {
        // « cb.Label = 'T' », ou la poignee relue apres « cb.Label.String ».
        if (v.estTexte() || v.estChaine()) a->etiquetteBarre = v.versTexte();
        return true;
    }
    if (memeNom(nom, "Ticks")) {
        a->ticksBarre = versVecteur(v);
        return true;
    }
    if (memeNom(nom, "TickLabels")) {
        a->etiquettesTicksBarre = textesGraduations(nom, v);
        return true;
    }
    if (memeNom(nom, "FontSize")) return true;
    erreur("MATLAB:hg:InvalidProperty",
           "Unrecognized property '" + nom + "' for class 'ColorBar'.");
}

// gobjects(N), gobjects(S1,...,SN), gobjects(V) : « Initialized graphics
// object array of type GraphicsPlaceholder ».
FONCTION(fnGobjects) {
    (void)it;
    (void)nargout;
    Valeur v = Valeur::structureVide();
    v.classe = Classe::Objet;
    v.nomObjet = "matlab.graphics.GraphicsPlaceholder";
    v.dims = dimsDepuisArguments(args, 0, args.size());
    return {v};
}

FONCTION(fnGetPoignee) {
    (void)nargout;
    if (args.size() < 2) return {Valeur::vide()};
    const Valeur p = poigneeDepuisNombre(it, args[0]);
    std::string nom = args[1].versTexte();
    Valeur sortie;
    if (estPoignee(p, CLASSE_RACINE)) {
        if (lireRacine(it, nom, sortie)) return {sortie};
        erreur("MATLAB:hg:InvalidProperty",
               "Unrecognized property '" + nom + "' for class 'Root'.");
    }
    if (estPoigneePointage(p)) {
        if (p.nelem() == 1 && lirePointage(it, p, nom, sortie)) return {sortie};
        if (p.nelem() == 1)
            erreur("MATLAB:hg:InvalidProperty",
                   "Unrecognized property '" + nom + "' for class '" +
                       (p.nomObjet.find("DataTip") != std::string::npos ? "DataTip"
                                                                        : "DataCursorManager") +
                       "'.");
        Valeur c = Valeur::celluleDims({(int)p.nelem(), 1});
        for (std::size_t e = 0; e < p.nelem(); ++e)
            lirePointage(it, unElement(p, e), nom, c.cellules[e]);
        return {c};
    }
    if (estPoignee(p, CLASSE_AXES) && lireAxes(it, p, nom, sortie)) return {sortie};
    if (estPoigneeCadre(p) && lireCadre(it, p, nom, sortie)) return {sortie};
    if (estPoigneeEtiquette(p) && lireTexte(it, p, nom, sortie)) return {sortie};
    if (estPoigneeLegende(p) && lireLegende(it, p, nom, sortie)) return {sortie};
    if (estPoigneeBarre(p) && lireBarre(it, p, nom, sortie)) return {sortie};
    if (estPoigneeSerie(p) && lireLigne(it, p, nom, sortie)) return {sortie};
    if (estPoignee(p, CLASSE_FIGURE) && lireFigure(it, p, nom, sortie)) return {sortie};
    if (estPoigneeGraphique(p) && p.nelem() == 1)
        erreur("MATLAB:hg:InvalidProperty",
               "Unrecognized property '" + nom + "' for class '" + p.nomObjet + "'.");
    return {Valeur::vide()};
}

// groot : la racine, d'où partent les figures (« get(groot,'Children') »,
// « groot().CurrentFigure »).
FONCTION(fnGroot) {
    (void)it;
    (void)nargout;
    if (!args.empty()) erreur("MATLAB:TooManyInputs", "Too many input arguments.");
    return {poigneeRacine()};
}

// matlibre_copier(OBJET, PARENT, RAPPELS) : un axe dans une figure, la légende
// ou la barre de couleurs d'un axe sur sa copie ; ou, en cellule, des tracés
// dans un axe, d'un coup, pour que les barres d'un groupe le restent.
// Avec 'axe' pour troisième argument, dit si la légende OBJET est celle de
// l'axe PARENT ; avec 'permis', lève l'erreur que ferait la copie.
FONCTION(fnCopier) {
    (void)nargout;
    exigerArguments(args, 3, 3, "matlibre_copier");
    const bool question = args[2].estTexte();
    if (question && args[2].versTexte() == "axe")
        return {Valeur::booleen(estPoignee(args[1], CLASSE_AXES) &&
                                axesDe(it, args[0]) == axesDe(it, args[1]))};
    const std::vector<Valeur> traces = args[0].estCellule() ? args[0].cellules
                                                            : std::vector<Valeur>{args[0]};
    const Valeur source = traces.empty() ? Valeur::vide() : traces.front();
    const Valeur parent = poigneeDepuisNombre(it, args[1]);
    const bool rappels = !question && args[2].scal() != 0;
    auto sansRappels = [&](Communes& c) {
        if (!rappels)
            for (const char* nom : {"createfcn", "deletefcn", "buttondownfcn"})
                c.autres.erase(nom);
    };
    const bool versAxe = estPoignee(parent, CLASSE_AXES);
    if (estPoigneeSerie(source) && versAxe) {
        const auto vers = axesDe(it, parent);
        if (question) return {};
        // Les copies s'empilent comme les originaux, quel que soit l'ordre où
        // on les donne : « Children » met le dernier tracé en tête, et l'ordre
        // des séries range les barres d'un groupe.
        std::vector<int> neufs(traces.size());
        std::vector<const Axes*> sources;
        std::map<std::pair<std::size_t, std::size_t>, std::size_t> ordre;
        for (std::size_t k = 0; k < traces.size(); ++k) {
            const auto de = axesDe(it, traces[k]);
            const int ancien = serieDe(it, traces[k])->identifiant;
            std::size_t rang = 0, axe = 0;
            while (axe < sources.size() && sources[axe] != de.get()) ++axe;
            if (axe == sources.size()) sources.push_back(de.get());
            while (rang < de->series.size() && de->series[rang].identifiant != ancien) ++rang;
            ordre[{axe, rang}] = k;
        }
        // Les barres et les aires d'un même appel restent un même lot.
        std::map<std::pair<const Axes*, int>, int> lots;
        for (const auto& suivant : ordre) {
            const Valeur& un = traces[suivant.second];
            const auto de = axesDe(it, un);
            const int ancien = serieDe(it, un)->identifiant;
            std::vector<Serie> copies;
            for (const Serie& s : de->series)
                if (s.identifiant == ancien || s.maitre == ancien) copies.push_back(s);
            const int neuf = ++vers->prochaineSerie;
            for (Serie& s : copies) {
                s.identifiant = s.maitre ? ++vers->prochaineSerie : neuf;
                if (s.maitre) s.maitre = neuf;
                if (s.lotBarres)
                    s.lotBarres = lots.emplace(std::pair(de.get(), s.lotBarres), neuf)
                                      .first->second;
                s.cote = vers->deuxOrdonnees ? vers->coteActif : 0;
                sansRappels(s.communes);
                vers->series.push_back(std::move(s));
            }
            neufs[suivant.second] = neuf;
        }
        const int figure = figureDe(it, parent)->numero;
        lancerCreation(it, figure, vers, neufs);
        return {poigneeTraces(figure, *vers, neufs)};
    }
    const bool versConteneur = estPoignee(parent, CLASSE_FIGURE) ||
                               parent.aChamp("NumeroControle") || estPoigneeMosaique(parent);
    if (estPoigneeMosaique(source) && versConteneur) {
        int conteneur = 0, mere = 0;
        const auto f = conteneurDonne(it, parent, conteneur, &mere);
        const auto de = mosaiqueDesignee(it, source);
        for (const auto& a : figureDe(it, source)->axes)
            if (a && a->application && a->mosaique == de->identifiant)
                erreur("MATLAB:copyobj:Unsupported",
                       "Copying a UIAxes object is not supported.");
        if (question) return {};
        const int numero =
            copierMosaique(*figureDe(it, source), *de, *f, conteneur, mere, rappels);
        return {poigneeMosaique(f->numero, numero)};
    }
    if (estPoigneeTitreCommun(source) && versConteneur && !estPoigneeMosaique(parent)) {
        int conteneur = 0;
        const auto f = conteneurDonne(it, parent, conteneur);
        const auto de = axesDe(it, source);
        if (question) return {};
        auto copie = std::make_shared<Axes>(*de);
        copie->identifiant = f->prochainIdentifiant++;
        copie->conteneur = conteneur;
        sansRappels(copie->communes);
        // Un conteneur n'a qu'un titre commun.
        if (const auto ancien = titreCommun(*f, conteneur))
            f->titresCommuns.erase(
                std::find(f->titresCommuns.begin(), f->titresCommuns.end(), ancien));
        f->titresCommuns.push_back(copie);
        return {poigneeTitreCommun(f->numero, copie->identifiant)};
    }
    if (estPoignee(source, CLASSE_AXES) && versConteneur) {
        const auto de = axesDe(it, source);
        int conteneur = 0, mere = 0;
        const auto f = conteneurDonne(it, parent, conteneur, &mere);
        if (de->application)
            erreur("MATLAB:copyobj:Unsupported", "Copying a UIAxes object is not supported.");
        if (question) return {};
        auto copie = std::make_shared<Axes>(*de);
        copie->identifiant = f->prochainIdentifiant++;
        copie->conteneur = conteneur;
        // Deux figures donnent les mêmes numéros à leurs dispositions.
        if (mere != de->mosaique || f != figureDe(it, source)) quitterMosaique(*copie);
        copie->mosaique = mere;
        // Hors de sa disposition en tuiles, l'axe garde la boîte qu'il y avait.
        if (de->mosaique && !mere)
            imposerPlace(*copie, placeAxe(*figureDe(it, source), *de).boite, true);
        if (!mere && !de->mosaique && de->positionManuelle && de->unites != "normalized") {
            // Mesurée en pixels, sa place ne change pas avec celle du parent.
            double avant[2], apres[2];
            tailleConteneur(*figureDe(it, source), *de, avant);
            tailleConteneur(*f, *copie, apres);
            copie->posGauche *= avant[0] / apres[0];
            copie->posLargeur *= avant[0] / apres[0];
            copie->posBas *= avant[1] / apres[1];
            copie->posHauteur *= avant[1] / apres[1];
        }
        // La légende et la barre de couleurs se copient avec leur axe quand on
        // les donne aussi (page copyobj).
        copie->legendeVisible = false;
        copie->barreCouleurs = false;
        sansRappels(copie->communes);
        for (Serie& s : copie->series) sansRappels(s.communes);
        // L'axe courant d'une figure qui en a un reste le sien.
        if (f->axes.empty()) f->axeCourant = 0;
        f->axes.push_back(copie);
        return {poigneeAxe(it, f->numero, copie->identifiant)};
    }
    const bool legende = estPoigneeLegende(source);
    if ((legende || estPoigneeBarre(source)) && versAxe && !question) {
        const auto de = axesDe(it, source), vers = axesDe(it, parent);
        if (legende) vers->legendeVisible = de->legendeVisible;
        else vers->barreCouleurs = de->barreCouleurs;
        return {poigneeTexte(figureDe(it, parent)->numero, vers->identifiant,
                             legende ? "legend" : "colorbar")};
    }
    erreur("MATLAB:copyobj:InvalidParent",
           "The parent is not appropriate for the copied object, or copying this object is "
           "not supported.");
}

// Les propriétés que montre l'affichage d'un tracé, selon sa sorte. Les
// pages errorbar, histogram, surf et rectangle impriment les leurs ; pour les
// autres, ce sont les premières de la page « ... Properties ».
const std::map<std::string, std::vector<const char*>> NOMS_VUE{
    {"errorbar", {"Color", "LineStyle", "LineWidth", "Marker", "XData", "YData",
                  "XNegativeDelta", "XPositiveDelta", "YNegativeDelta", "YPositiveDelta"}},
    {"histogram", {"Data", "Values", "NumBins", "BinEdges", "BinWidth", "BinLimits",
                   "Normalization", "FaceColor", "EdgeColor"}},
    {"histogram2", {"Data", "Values", "NumBins", "XBinEdges", "YBinEdges", "BinWidth",
                    "Normalization", "FaceColor", "EdgeColor"}},
    {"surface", {"EdgeColor", "LineStyle", "FaceColor", "FaceLighting", "FaceAlpha", "XData",
                 "YData", "ZData", "CData"}},
    {"rectangle", {"FaceColor", "EdgeColor", "LineWidth", "LineStyle", "Curvature", "Position"}},
    {"bar", {"BarLayout", "BarWidth", "FaceColor", "EdgeColor", "BaseValue", "XData", "YData"}},
    {"area", {"FaceColor", "EdgeColor", "LineStyle", "LineWidth", "BaseValue", "XData",
              "YData"}},
    {"scatter", {"Marker", "MarkerEdgeColor", "MarkerFaceColor", "SizeData", "LineWidth",
                 "XData", "YData", "ZData", "CData"}},
    {"contour", {"EdgeColor", "LineStyle", "LineWidth", "FaceColor", "LevelList", "XData",
                 "YData", "ZData"}},
    {"quiver", {"Color", "LineStyle", "LineWidth", "XData", "YData", "ZData", "UData", "VData",
                "WData"}},
    {"functionline", {"Function", "Color", "LineStyle", "LineWidth"}},
    {"parameterizedfunctionline", {"XFunction", "YFunction", "ZFunction", "Color", "LineStyle",
                                   "LineWidth"}},
    {"implicitfunctionline", {"Function", "Color", "LineStyle", "LineWidth"}},
    {"functioncontour", {"Function", "LineColor", "LineStyle", "LineWidth", "Fill",
                         "LevelList"}},
    {"functionsurface", {"Function", "EdgeColor", "LineStyle", "FaceColor"}},
    {"parameterizedfunctionsurface", {"XFunction", "YFunction", "ZFunction", "EdgeColor",
                                      "LineStyle", "FaceColor"}},
    {"constantline", {"InterceptAxis", "Value", "Color", "LineStyle", "LineWidth", "Label",
                      "DisplayName"}},
    {"constantregion", {"InterceptAxis", "Value", "FaceColor", "FaceAlpha"}}};

// Ce que MATLAB montre d'une poignée : ses propriétés principales, dans
// son ordre, sous « Figure (1) with properties: ». Une propriété que la
// poignée ne sait pas lire est sautée.
bool vueGraphique(Interpreteur& it, const Valeur& p, Valeur& vue) {
    if (p.classe != Classe::Objet) return false;
    std::string classe;
    std::vector<const char*> noms;
    bool (*lire)(Interpreteur&, const Valeur&, const std::string&, Valeur&) = nullptr;
    if (estPoignee(p, CLASSE_FIGURE)) {
        classe = "Figure";
        noms = {"Number", "Name", "Color", "Position", "Units"};
        lire = lireFigure;
    } else if (estPoignee(p, CLASSE_AXES)) {
        classe = "Axes";
        noms = {"XLim", "YLim", "XScale", "YScale", "GridLineStyle", "Position", "Units"};
        lire = lireAxes;
    } else if (estPoignee(p, CLASSE_LUMIERE) && p.aChamp("NumeroSerie")) {
        classe = "Light";
        noms = {"Color", "Style", "Position", "Visible"};
        lire = lireLigne;
    } else if (p.nomObjet == CLASSE_LIGNE_ANIMEE && estPoigneeSerie(p)) {
        classe = "AnimatedLine";
        noms = {"Color", "LineStyle", "LineWidth", "Marker", "MarkerSize", "MarkerFaceColor",
                "MaximumNumPoints"};
        lire = lireLigne;
    } else if (estPoigneeSerie(p)) {
        classe = nomCourtTrace(p.nomObjet);
        if (p.nomObjet == CLASSE_TEXTE)
            noms = {"String", "FontSize", "FontWeight", "FontName", "Color",
                    "HorizontalAlignment", "VerticalAlignment", "Position", "Units"};
        else if (serieDe(it, p)->genre == GenreTrace::Image) {
            classe = "Image";
            noms = {"CData", "CDataMapping", "XData", "YData", "Type"};
        } else if (const auto propres = NOMS_VUE.find(sorteTrace(*serieDe(it, p)).type);
                   propres != NOMS_VUE.end())
            noms = propres->second;
        else
            noms = {"Color", "LineStyle", "LineWidth", "Marker", "MarkerSize",
                    "MarkerFaceColor", "XData", "YData", "ZData"};
        lire = lireLigne;
    } else if (estPoigneeEtiquette(p)) {
        classe = "Text";
        noms = {"String", "FontSize", "FontWeight", "FontName", "Color",
                "HorizontalAlignment", "Position", "Units"};
        lire = lireTexte;
    } else if (estPoigneeMosaique(p)) {
        classe = "TiledChartLayout";
        noms = {"TileArrangement", "GridSize", "Padding", "TileSpacing"};
        lire = lireCadre;
    } else if (estPoigneeTitreCommun(p)) {
        classe = "Text";
        noms = {"String", "FontSize", "FontWeight", "FontName", "Color", "Interpreter"};
        lire = lireCadre;
    } else if (estPoigneeLegende(p)) {
        classe = "Legend";
        noms = {"String", "Location", "Orientation", "FontSize", "Position", "Units"};
        lire = lireLegende;
    } else if (estPoigneeBarre(p)) {
        classe = "ColorBar";
        noms = {"Location", "Limits", "FontSize", "Position", "Units"};
        lire = lireBarre;
    } else if (estPoignee(p, CLASSE_RACINE)) {
        classe = "Graphics Root";
        noms = {"CurrentFigure", "ScreenPixelsPerInch", "ScreenSize", "MonitorPositions",
                "Units"};
    } else {
        return false;
    }
    vue = Valeur::structureVide();
    vue.classe = Classe::Objet;
    vue.nomObjet = classe;
    // Un tableau de poignées : ses dimensions et les noms des propriétés.
    if (p.nelem() != 1) {
        vue.dims = p.dims;
        for (const char* nom : noms)
            for (std::size_t k = 0; k < p.nelem(); ++k) vue.poserChamp(nom, Valeur::vide(), k);
        return true;
    }
    for (const char* nom : noms) {
        Valeur valeur;
        bool lu = false;
        try {
            lu = lire ? lire(it, p, nom, valeur) : lireRacine(it, nom, valeur);
        } catch (const ErreurMatlab&) {
            lu = false;
        }
        if (lu) vue.poserChamp(nom, valeur);
    }
    // L'en-tête nomme l'objet comme MATLAB : « Figure (1: Mesures) »,
    // « Line (sinus) ». Un nom qui porte un point tromperait l'affichage,
    // qui ôte le paquet d'un nom de classe : il est omis.
    std::string precision;
    if (classe == "Figure") {
        auto f = figureDe(it, p);
        precision = std::to_string(f->numero) + (f->nom.empty() ? "" : ": " + f->nom);
    } else {
        Valeur nom;
        try {
            const char* champ = classe == "Line" ? "DisplayName"
                                : classe == "Axes" ? nullptr
                                                   : nullptr;
            if (champ && lire && lire(it, p, champ, nom)) precision = nom.versTexte();
            if (classe == "Text" && vue.aChamp("String"))
                precision = vue.champ("String").estTexte() ? vue.champ("String").versTexte()
                                                            : std::string();
        } catch (const ErreurMatlab&) {
        }
    }
    if (!precision.empty() && precision.find('.') == std::string::npos &&
        precision.find('\n') == std::string::npos)
        vue.nomObjet = classe + " (" + precision + ")";
    return true;
}

}  // namespace

Valeur poigneeAxesCourants(Interpreteur& it) {
    auto a = axesCourants(it);
    return poigneeAxe(it, figureCourante(it)->numero, a->identifiant);
}

Valeur poigneeTexteCourant(Interpreteur& it, const std::string& cible) {
    auto a = axesCourants(it);
    return poigneeTexte(figureCourante(it)->numero, a->identifiant, cible.c_str());
}

Valeur poigneeTexteDe(Interpreteur& it, const Axes& a, const std::string& cible) {
    // La figure qui porte l'axe : « title(ax1,...) » rend le titre de ax1,
    // même quand l'axe courant est ailleurs.
    for (const auto& kv : it.figures)
        if (kv.second && cadreDe(*kv.second, a.identifiant).get() == &a)
            return poigneeTexte(kv.first, a.identifiant, cible.c_str());
    return poigneeTexteCourant(it, cible);
}

Valeur poigneeFigureCourante(Interpreteur& it) {
    auto f = figureCourante(it);
    return poignee(CLASSE_FIGURE, f->numero, 0);
}

void ecrireProprieteFigure(Interpreteur& it, int numero, const std::string& nom,
                           const Valeur& valeur) {
    ecrireFigure(it, poignee(CLASSE_FIGURE, numero, 0), nom, valeur);
}

Valeur poigneeTrace(int figure, const Axes& axe, int serie) {
    return poigneesDansAxe(figure, axe, {serie});
}

Valeur poigneeTraces(int figure, const Axes& axe, const std::vector<int>& series) {
    return poigneesDansAxe(figure, axe, series);
}

std::shared_ptr<Figure> conteneurDonne(Interpreteur& it, const Valeur& parent, int& conteneur,
                                       int* mosaique) {
    std::shared_ptr<Figure> f;
    if (mosaique && estPoigneeMosaique(parent)) {
        const auto m = mosaiqueDesignee(it, parent);
        *mosaique = m->identifiant;
        conteneur = m->conteneur;
        return figureDe(it, parent);
    }
    if (!controles::lireParent(it, parent, f, conteneur))
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    return f;
}

void prevenirSuppression(Interpreteur& it, int figure, const std::shared_ptr<Axes>& a,
                         const std::vector<int>* seuls) {
    // Un rappel peut changer l'axe : les identifiants d'abord, puis chacun
    // est relu. Le rappel ne sert qu'une fois.
    auto prendre = [](Communes& c) {
        const auto rappel = c.autres.find("deletefcn");
        if (rappel == c.autres.end()) return Valeur::vide();
        const Valeur r = rappel->second;
        c.autres.erase(rappel);
        c.autres["beingdeleted"] = Valeur::texte("on");
        return r;
    };
    std::vector<int> series;
    for (auto s = a->series.rbegin(); s != a->series.rend(); ++s)
        if (s->communes.autres.count("deletefcn") &&
            (!seuls || std::count(seuls->begin(), seuls->end(), s->identifiant)))
            series.push_back(s->identifiant);
    for (int identifiant : series)
        for (std::size_t k = 0; k < a->series.size(); ++k) {
            if (a->series[k].identifiant != identifiant) continue;
            const Valeur rappel = prendre(a->series[k].communes);
            if (!rappel.estVide())
                controles::lancerRappel(it, rappel, poigneeTrace(figure, *a, identifiant),
                                        Valeur::vide(), figure, "DeleteFcn");
            break;
        }
    if (seuls || !a->communes.autres.count("deletefcn")) return;
    const Valeur rappel = prendre(a->communes);
    if (rappel.estVide()) return;
    if (const auto f = it.figures.find(figure); f != it.figures.end() && f->second)
        controles::lancerRappel(
            it, rappel, poignee(classeAxes(*f->second, a->identifiant), figure, a->identifiant),
            Valeur::vide(), figure, "Axes DeleteFcn");
}

void lancerCreation(Interpreteur& it, int figure, const std::shared_ptr<Axes>& a,
                    const std::vector<int>& identifiants) {
    for (int identifiant : identifiants)
        for (std::size_t k = 0; k < a->series.size(); ++k) {
            if (a->series[k].identifiant != identifiant) continue;
            const auto trouve = a->series[k].communes.autres.find("createfcn");
            if (trouve != a->series[k].communes.autres.end() && !trouve->second.estVide()) {
                const Valeur rappel = trouve->second;
                controles::lancerRappel(it, rappel, poigneeTrace(figure, *a, identifiant),
                                        Valeur::vide(), figure, "CreateFcn");
            }
            break;
        }
}

// Supprimer une poignee, c'est retirer du trace ce qu'elle designe : une
// serie de son axe, un axe de sa figure, une figure de la liste. Rendre
// faux laisse DELETE chercher un fichier, ce qu'il faut pour « delete
// ('vieux.txt') ».
bool supprimerGraphique(Interpreteur& moteur, const Valeur& p) {
    if (p.classe != Classe::Objet) return false;
    if (!p.aChamp("NumeroFigure")) return false;
    for (std::size_t e = 0; e < std::max<std::size_t>(p.nelem(), 1); ++e) {
        int numeroFigure = (int)p.champ("NumeroFigure", e).scal();
        auto trouve = moteur.figures.find(numeroFigure);
        if (trouve == moteur.figures.end() || !trouve->second) continue;
        auto f = trouve->second;
        if (!p.aChamp("NumeroAxe") || estPoignee(p, CLASSE_FIGURE)) {
            moteur.figures.erase(numeroFigure);
            if (!moteur.figures.count(moteur.figureCourante))
                moteur.figureCourante = figureSuivante(moteur);
            continue;
        }
        int identifiantAxe = (int)p.champ("NumeroAxe", e).scal();
        if (const auto cadre = cadreDe(*f, identifiantAxe); cadre && cadre->cadre) {
            if (!p.aChamp("Cible")) supprimerCadre(moteur, numeroFigure, identifiantAxe);
            continue;
        }
        std::shared_ptr<Axes> a;
        for (const auto& candidat : f->axes)
            if (candidat && candidat->identifiant == identifiantAxe) a = candidat;
        if (!a) continue;
        if (!p.aChamp("NumeroSerie")) prevenirSuppression(moteur, numeroFigure, a);
        if (p.aChamp("NumeroSerie")) {
            const int serie = (int)p.champ("NumeroSerie", e).scal();
            const std::vector<int> seul{serie};
            prevenirSuppression(moteur, numeroFigure, a, &seul);
            a->series.erase(std::remove_if(a->series.begin(), a->series.end(),
                                           [&](const Serie& s) {
                                               return s.identifiant == serie ||
                                                      s.maitre == serie;
                                           }),
                            a->series.end());
            continue;
        }
        for (std::size_t k = 0; k < f->axes.size(); ++k)
            if (f->axes[k] && f->axes[k]->identifiant == identifiantAxe) {
                f->axes.erase(f->axes.begin() + (long)k);
                // L'axe courant garde son objet : un axe effacé avant lui
                // décale son rang. S'il est effacé lui-même, la figure en
                // garde un (« there is always a current axes », page
                // Figure, CurrentAxes) : le dernier créé, celui du dessus.
                if ((int)k < f->axeCourant) --f->axeCourant;
                else if ((int)k == f->axeCourant)
                    f->axeCourant = f->axes.empty() ? 0 : (int)f->axes.size() - 1;
                break;
            }
        if (a->mosaique) annoncerGrilles(moteur, numeroFigure);
    }
    return true;
}

namespace {

// Parent et Children. Un objet reste chez son parent ; l'ordre des tracés
// d'un axe est celui de ses enfants, le dernier tracé en tête. Faux pour une
// autre propriété, ou si l'objet la règle lui-même.
bool ecrireParente(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v) {
    const bool enfants = memeNom(nom, "Children");
    if (!enfants && !memeNom(nom, "Parent")) return false;
    Valeur actuelle;
    if (!crochetLirePropriete(it, p, nom, actuelle)) return false;
    // Des objets se comparent par leurs numéros, dans l'ordre ou non.
    auto numeros = [](const Valeur& objets) {
        std::vector<std::array<int, 4>> r;
        for (std::size_t e = 0; e < objets.nelem(); ++e) {
            std::array<int, 4> n{0, 0, 0, 0};
            const char* champs[] = {"NumeroFigure", "NumeroAxe", "NumeroSerie",
                                    "NumeroControle"};
            for (std::size_t q = 0; q < 4; ++q)
                if (objets.aChamp(champs[q])) n[q] = (int)objets.champ(champs[q], e).scal();
            r.push_back(n);
        }
        return r;
    };
    if (v.nelem() > 0 && v.classe != Classe::Objet) return false;
    auto avant = numeros(actuelle), apres = numeros(v);
    const bool axe = estPoignee(p, CLASSE_AXES);
    if (avant == apres && (!enfants || axe || estPoignee(p, CLASSE_FIGURE))) return true;
    if (!enfants && axe && v.nelem() == 1) {
        // Une autre place dans la même figure : l'axe garde sa Position, qui se
        // compte dans son nouveau parent.
        int conteneur = 0, mere = 0;
        const auto f = conteneurDonne(it, v, conteneur, &mere);
        if (f == figureDe(it, p)) {
            const auto a = axesDe(it, p);
            const auto avantTailles = taillesConteneurs(*f);
            // « To add one: set the Parent property of the child graphics
            // object to the TiledChartLayout object » : il y prend la première
            // tuile ; et il quitte la mosaïque avec la boîte qu'il y avait.
            if (a->mosaique && !mere) {
                const PlaceAxe place = placeAxe(*f, *a);
                imposerPlace(*a, place.boite, true);
            }
            if (mere != a->mosaique) quitterMosaique(*a);
            a->conteneur = conteneur;
            a->mosaique = mere;
            garderPlacesFixes(*f, avantTailles);
            annoncerGrilles(it, f->numero);
            return true;
        }
    }
    if (!enfants)
        erreur("MATLAB:hg:InvalidProperty",
               axe ? "Moving axes to another figure is not supported. Use COPYOBJ, then DELETE."
                   : "Changing the parent of an object is not supported. Use COPYOBJ, then "
                     "DELETE.");
    if (!axe) return false;
    std::vector<std::array<int, 4>> triAvant = avant, triApres = apres;
    std::sort(triAvant.begin(), triAvant.end());
    std::sort(triApres.begin(), triApres.end());
    if (triAvant != triApres)
        erreur("MATLAB:hg:InvalidProperty",
               "Children can only be set to a permutation of itself.");
    // Les tracés nommés échangent leurs places, chacun avec ceux qui
    // dépendent de lui ; les autres gardent la leur.
    auto a = axesDe(it, p);
    std::vector<std::vector<Serie>> groupes;
    std::vector<std::size_t> places;
    // Un dépendant suit ou précède : le fond d'un contour est sous ses traits.
    std::map<int, std::size_t> ou;
    for (auto& s : a->series) {
        const auto g = ou.emplace(s.maitre ? s.maitre : s.identifiant, groupes.size());
        if (g.second) groupes.emplace_back();
        groupes[g.first->second].push_back(std::move(s));
    }
    for (const auto& n : avant) places.push_back(ou.at(n[2]));
    std::sort(places.begin(), places.end());
    std::vector<std::size_t> ordre(groupes.size());
    for (std::size_t g = 0; g < ordre.size(); ++g) ordre[g] = g;
    for (std::size_t k = 0; k < places.size(); ++k)
        ordre[places[k]] = ou.at(apres[apres.size() - 1 - k][2]);
    a->series.clear();
    for (std::size_t g : ordre)
        for (auto& s : groupes[g]) a->series.push_back(std::move(s));
    return true;
}

}  // namespace

void enregistrerPoigneesGraphiques(Interpreteur& it) {
    // Les crochets sont communs au processus, et chaque interpréteur —
    // chaque travailleur d'un parfor — installe sa bibliothèque : ils
    // étaient réécrits pendant qu'un autre fil pouvait les appeler, une
    // course que ThreadSanitizer signale. Ils ne changent jamais : on les
    // pose une fois.
    static std::once_flag pose;
    std::call_once(pose, [] {
    crochetEcrirePropriete = [](Interpreteur& moteur, const Valeur& objet,
                                const std::string& nom, const Valeur& valeur) {
        const bool ecrite = [&] {
            if (estPoigneeCadre(objet)) return ecrireCadre(moteur, objet, nom, valeur);
            if (ecrireParente(moteur, objet, nom, valeur)) return true;
            if (estPoigneePointage(objet)) return ecrirePointage(moteur, objet, nom, valeur);
            if (estPoignee(objet, CLASSE_AXES)) return ecrireAxes(moteur, objet, nom, valeur);
            if (estPoigneeEtiquette(objet)) return ecrireTexte(moteur, objet, nom, valeur);
            if (estPoigneeLegende(objet)) return ecrireLegende(moteur, objet, nom, valeur);
            if (estPoigneeBarre(objet)) return ecrireBarre(moteur, objet, nom, valeur);
            if (estPoigneeSerie(objet)) return ecrireLigne(moteur, objet, nom, valeur);
            if (estPoignee(objet, CLASSE_FIGURE)) return ecrireFigure(moteur, objet, nom, valeur);
            if (estPoignee(objet, CLASSE_RACINE)) return ecrireRacine(moteur, nom, valeur);
            return false;
        }();
        if (ecrite && moteur.liensGraphiques) synchroniserLiens(moteur);
        return ecrite;
    };
    crochetLirePropriete = [](Interpreteur& moteur, const Valeur& objet,
                              const std::string& nom, Valeur& sortie) {
        if (estPoigneePointage(objet)) return lirePointage(moteur, objet, nom, sortie);
        if (estPoignee(objet, CLASSE_AXES)) return lireAxes(moteur, objet, nom, sortie);
        if (estPoigneeCadre(objet)) return lireCadre(moteur, objet, nom, sortie);
        if (estPoigneeEtiquette(objet)) return lireTexte(moteur, objet, nom, sortie);
        if (estPoigneeLegende(objet)) return lireLegende(moteur, objet, nom, sortie);
        if (estPoigneeBarre(objet)) return lireBarre(moteur, objet, nom, sortie);
        if (estPoigneeSerie(objet)) return lireLigne(moteur, objet, nom, sortie);
        if (estPoignee(objet, CLASSE_FIGURE)) return lireFigure(moteur, objet, nom, sortie);
        if (estPoignee(objet, CLASSE_RACINE)) return lireRacine(moteur, nom, sortie);
        return false;
    };
    crochetSupprimerGraphique = [](Interpreteur& moteur, const Valeur& objet) {
        if (supprimerPointage(moteur, objet)) return true;
        return supprimerGraphique(moteur, objet);
    };
    crochetVueGraphique = [](Interpreteur& moteur, const Valeur& objet, Valeur& vue) {
        if (vuePointage(moteur, objet, vue)) return true;
        return vueGraphique(moteur, objet, vue);
    };
    });
    it.enregistrer("set", fnSetPoignee, "graphique",
                   "set  Ecrit une propriete d'une poignee graphique.");
    it.enregistrer("get", fnGetPoignee, "graphique",
                   "get  Lit une propriete d'une poignee graphique.");
    it.enregistrer("matlibre_copier", fnCopier, "graphique",
                   "matlibre_copier  Copie un objet graphique dans un parent.");
    it.enregistrer("groot", fnGroot, "graphique",
                   "groot  La racine de l'arbre graphique.");
    it.enregistrer("gobjects", fnGobjects, "graphique",
                   "gobjects  Prepare un tableau d'objets graphiques.");
}

}  // namespace matlibre
