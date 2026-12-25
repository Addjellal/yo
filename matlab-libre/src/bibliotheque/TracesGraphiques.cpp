// TracesGraphiques.cpp — les fonctions de tracé du langage.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <mutex>
#include <set>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "AspectTextes.h"
#include "Mosaiques.h"
#include "ObjetsTraces.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/Toile.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

std::string couleurDeLettre(char c) {
    switch (c) {
        // Les lettres de MATLAB sont des couleurs pures : 'r' vaut [1 0 0],
        // et non le rouge orangé de la palette par défaut.
        case 'r': return "#FF0000";
        case 'g': return "#00FF00";
        case 'b': return "#0000FF";
        case 'c': return "#00FFFF";
        case 'm': return "#FF00FF";
        case 'y': return "#FFFF00";
        case 'k': return "#000000";
        case 'w': return "#FFFFFF";
        default: return "";
    }
}

}  // namespace

// Une couleur écrite comme MATLAB l'accepte : la lettre 'r', le nom
// « red », le code « #D95319 », ou le triplet [0.85 0.55 0]. Rendue sous
// la forme hexadécimale, seule que garde une Serie.
std::vector<double> bordsImage(const std::vector<double>& centres, int n) {
    if (centres.empty()) return {0.5, n + 0.5};
    const double a = centres.front();
    // « Center C(1,1) at this location and each following element one unit
    // apart. »
    if (centres.size() == 1) return {a - 0.5, a + n - 0.5};
    const double b = centres.back();
    // Un seul pixel : la page ne dit pas sa largeur ; il couvre l'étendue,
    // ou une unité si les deux centres sont au même endroit.
    if (n < 2) return a == b ? std::vector<double>{a - 0.5, a + 0.5} : std::vector<double>{a, b};
    const double demi = (b - a) / (n - 1) / 2;
    return {a - demi, b + demi};
}

void poserCouleursImage(Serie& s, const Valeur& z) {
    if (!(z.estNumerique() || z.classe == Classe::Logique))
        erreur("MATLAB:image:InvalidCData", "Image data must be numeric or logical.");
    if (z.dims.size() > 2 && !(z.dims.size() == 3 && z.dims[2] == 3))
        erreur("MATLAB:image:InvalidCData",
               "Image data must be an m-by-n matrix or an m-by-n-by-3 array.");
    s.hauteurImage = z.nlignes();
    // « ncolonnes » compte les colonnes de toutes les pages : la largeur
    // de l'image est la deuxième dimension seule.
    s.largeurImage = z.dims[1];
    s.z.assign(z.re.begin(), z.re.end());
    s.z.resize(z.nelem(), 0.0);
    // Un tableau m x n x 3 est une image en couleurs vraies : ses valeurs
    // sont des intensités, dans [0,1] pour un double, sur toute l'étendue
    // du type pour un entier.
    s.imageRvb = z.dims.size() == 3;
    s.classeImage = z.classe;
    s.echelleImage = 1.0;
    if (s.imageRvb && z.classe == Classe::UInt8) s.echelleImage = 255.0;
    if (s.imageRvb && z.classe == Classe::UInt16) s.echelleImage = 65535.0;
    if (s.echelleImage != 1.0)
        for (auto& v : s.z) v /= s.echelleImage;
    s.imageEntiere = classeEntiere(z.classe);
}

std::vector<double> centresImage(const std::vector<double>& bords, int n) {
    if (bords.size() < 2 || n < 1) return bords;
    const double demi = (bords[1] - bords[0]) / n / 2;
    if (n == 1) return {bords[0] + demi};
    return {bords[0] + demi, bords[1] - demi};
}

std::string texteEnLignes(const Valeur& v, bool& enLignes) {
    std::vector<std::string> lignes;
    enLignes = true;
    if (v.classe == Classe::Cellule)
        for (const auto& c : v.cellules) lignes.push_back(c.versTexte());
    else if (v.estChaine() && v.nelem() > 1)
        lignes.assign(v.chaines.begin(), v.chaines.end());
    else if (v.estTexte() && v.nlignes() > 1)
        for (int i = 0; i < v.nlignes(); ++i) {
            std::string ligne;
            for (int j = 0; j < v.ncolonnes(); ++j)
                ligne += (char)v.re[(std::size_t)i + (std::size_t)j * (std::size_t)v.nlignes()];
            lignes.push_back(ligne);
        }
    else {
        enLignes = false;
        if (!v.estNumerique() || v.classe == Classe::Logique || v.estTexte()) return v.versTexte();
        // Un nombre passe par sprintf('%g',valeur) (page Text Properties).
        std::string nombres;
        for (const double x : v.re) {
            char tampon[32];
            std::snprintf(tampon, sizeof tampon, "%g", x);
            nombres += std::isnan(x) ? "NaN" : std::isinf(x) ? (x > 0 ? "Inf" : "-Inf") : tampon;
        }
        return nombres;
    }
    std::string t;
    for (std::size_t k = 0; k < lignes.size(); ++k) t += (k ? "\n" : "") + lignes[k];
    return t;
}

Valeur lignesDuTexte(const std::string& texte, bool enLignes) {
    if (!enLignes) return Valeur::texte(texte);
    std::vector<Valeur> lignes;
    std::size_t debut = 0;
    while (true) {
        const std::size_t fin = texte.find('\n', debut);
        lignes.push_back(Valeur::texte(texte.substr(debut, fin - debut)));
        if (fin == std::string::npos) break;
        debut = fin + 1;
    }
    Valeur c;
    c.classe = Classe::Cellule;
    c.dims = {(int)lignes.size(), 1};
    c.cellules = std::move(lignes);
    return c;
}

char alignementVertical(const Valeur& v) {
    const std::string nom = v.versTexte();
    static const std::map<std::string, char> valeurs = {
        {"middle", 'm'}, {"top", 't'}, {"cap", 'c'}, {"bottom", 'b'}, {"baseline", 'l'}};
    std::string bas = nom;
    for (auto& c : bas) c = (char)std::tolower((unsigned char)c);
    auto trouve = valeurs.find(bas);
    if (trouve == valeurs.end())
        erreur("MATLAB:hg:InvalidProperty",
               "'" + nom + "' is not a valid value. Use one of these values: 'top' | 'cap' | "
               "'middle' | 'baseline' | 'bottom'.");
    return trouve->second;
}

std::string couleurDepuisValeur(const Valeur& v) {
    if (v.estTexte() || v.estChaine()) {
        std::string t = v.versTexte();
        if (t.empty()) return "";
        // Un code hexadécimal : '#' et trois ou six chiffres, sinon refusé
        // (vide), comme MATLAB refuse '#G00000'.
        if (t[0] == '#') {
            bool valide = t.size() == 4 || t.size() == 7;
            for (std::size_t k = 1; k < t.size() && valide; ++k)
                valide = std::isxdigit((unsigned char)t[k]) != 0;
            return valide ? t : "";
        }
        std::string bas = t;
        for (auto& c : bas) c = (char)std::tolower((unsigned char)c);
        if (bas == "red") return "#FF0000";
        if (bas == "green") return "#00FF00";
        if (bas == "blue") return "#0000FF";
        if (bas == "cyan") return "#00FFFF";
        if (bas == "magenta") return "#FF00FF";
        if (bas == "yellow") return "#FFFF00";
        if (bas == "black") return "#000000";
        if (bas == "white") return "#FFFFFF";
        if (bas == "none") return "none";
        if (t.size() == 1) return couleurDeLettre(t[0]);
        return "";
    }
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Objet || v.classe == Classe::Fonction)
        return "";
    if (v.nelem() != 3) return "";
    char tampon[8];
    int composantes[3];
    for (int k = 0; k < 3; ++k) {
        double x = v.re[(std::size_t)k];
        if (x < 0) x = 0;
        if (x > 1) x = 1;
        composantes[k] = (int)(x * 255.0 + 0.5);
    }
    std::snprintf(tampon, sizeof tampon, "#%02X%02X%02X", composantes[0], composantes[1],
                  composantes[2]);
    return tampon;
}

namespace {

// Vrai si la chaine ne porte que des caracteres de style : « r--o » oui,
// « Color » non, « LineWidth » non plus.
bool estSpecificationStyle(const std::string& spec) {
    static const char* permis = "-:.+o*xsd^v><phrgbcmykw";
    if (spec.empty() || spec.size() > 4) return false;
    for (char c : spec)
        if (std::strchr(permis, c) == nullptr) return false;
    return true;
}

// Décode une spécification « r--o » comme le fait plot.
void decoderStyle(const std::string& spec, Serie& s) {
    std::string style;
    for (std::size_t k = 0; k < spec.size(); ++k) {
        char c = spec[k];
        std::string couleur = couleurDeLettre(c);
        if (!couleur.empty()) {
            s.couleur = couleur;
            continue;
        }
        // Le point n'appartient au style que dans le tiret-point « -. » ;
        // ailleurs, « .- » compris, c'est le marqueur point, comme MATLAB.
        if (c == '.') {
            if (k > 0 && spec[k - 1] == '-' && style == "-") style += c;
            else s.marqueur = ".";
            continue;
        }
        if (c == '-' || c == ':') {
            style += c;
            continue;
        }
        if (std::strchr("o+*xsd^v><ph", c)) s.marqueur = std::string(1, c);
    }
    if (!style.empty()) s.style = style;
    else if (!s.marqueur.empty()) s.style = "none";
}

std::vector<double> valeursDe(const Valeur& v) {
    std::vector<double> x;
    for (std::size_t k = 0; k < v.nelem(); ++k) x.push_back(v.re.empty() ? 0.0 : v.re[k]);
    return x;
}

// Les courbes d'un « plot(X, Y) » (X nul : « plot(Y) »), comme MATLAB :
// deux vecteurs font une courbe ; une matrice Y, une courbe par colonne,
// ou par ligne quand c'est le nombre de ses colonnes qui égale la longueur
// de X ; deux matrices de même taille, une courbe par paire de colonnes ;
// une matrice X et un vecteur Y, une courbe par colonne de X.
std::vector<std::pair<std::vector<double>, std::vector<double>>> courbesDe(const Valeur* X,
                                                                          const Valeur& Y) {
    std::vector<std::pair<std::vector<double>, std::vector<double>>> courbes;
    auto colonne = [](const Valeur& m, int c) {
        std::vector<double> v((std::size_t)m.nlignes());
        for (int i = 0; i < m.nlignes(); ++i)
            v[(std::size_t)i] = m.re[(std::size_t)i + (std::size_t)c * (std::size_t)m.nlignes()];
        return v;
    };
    auto ligne = [](const Valeur& m, int i) {
        std::vector<double> v((std::size_t)m.ncolonnes());
        for (int c = 0; c < m.ncolonnes(); ++c)
            v[(std::size_t)c] = m.re[(std::size_t)i + (std::size_t)c * (std::size_t)m.nlignes()];
        return v;
    };
    auto rang = [](std::size_t n) {
        std::vector<double> v(n);
        for (std::size_t i = 0; i < n; ++i) v[i] = (double)(i + 1);
        return v;
    };
    const bool matriceY = Y.dims.size() == 2 && Y.nlignes() > 1 && Y.ncolonnes() > 1 &&
                          Y.im.empty();
    const bool matriceX = X && X->dims.size() == 2 && X->nlignes() > 1 && X->ncolonnes() > 1;
    if (!X) {
        if (!matriceY) {
            std::vector<double> y = valeursDe(Y);
            courbes.push_back({rang(y.size()), y});
        } else {
            for (int c = 0; c < Y.ncolonnes(); ++c)
                courbes.push_back({rang((std::size_t)Y.nlignes()), colonne(Y, c)});
        }
        return courbes;
    }
    if (matriceY && matriceX && X->nlignes() == Y.nlignes() && X->ncolonnes() == Y.ncolonnes()) {
        for (int c = 0; c < Y.ncolonnes(); ++c) courbes.push_back({colonne(*X, c), colonne(Y, c)});
    } else if (matriceY && !matriceX) {
        const std::vector<double> x = valeursDe(*X);
        if ((int)x.size() != Y.nlignes() && (int)x.size() == Y.ncolonnes()) {
            for (int i = 0; i < Y.nlignes(); ++i) courbes.push_back({x, ligne(Y, i)});
        } else {
            for (int c = 0; c < Y.ncolonnes(); ++c) courbes.push_back({x, colonne(Y, c)});
        }
    } else if (matriceX && !matriceY) {
        const std::vector<double> y = valeursDe(Y);
        if ((int)y.size() != X->nlignes() && (int)y.size() == X->ncolonnes()) {
            for (int i = 0; i < X->nlignes(); ++i) courbes.push_back({ligne(*X, i), y});
        } else {
            for (int c = 0; c < X->ncolonnes(); ++c) courbes.push_back({colonne(*X, c), y});
        }
    } else {
        courbes.push_back({valeursDe(*X), valeursDe(Y)});
    }
    return courbes;
}

std::shared_ptr<Axes> axesDeLaPoignee(Interpreteur& it, const Valeur& p, std::size_t e = 0) {
    if (p.classe != Classe::Objet || !p.aChamp("NumeroFigure") || !p.aChamp("NumeroAxe"))
        return nullptr;
    int numero = (int)p.champ("NumeroFigure", e).scal();
    auto trouve = it.figures.find(numero);
    if (trouve == it.figures.end() || !trouve->second)
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    int identifiant = (int)p.champ("NumeroAxe", e).scal();
    for (const auto& a : trouve->second->axes)
        if (a && a->identifiant == identifiant) return a;
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

bool estPoigneeAxes(const Valeur& p) {
    return p.classe == Classe::Objet && estClasseAxes(p.nomObjet);
}

// L'axe que vise « f(ax, ...) » : celui de la poignée en tête, sinon
// l'axe courant, que gca crée s'il manque. La poignée se lit d'abord : une
// figure courante vide ne reçoit pas d'axe pour une commande qui en vise un
// autre (E67).
std::shared_ptr<Axes> axeVise(Interpreteur& it, const std::vector<Valeur>& args) {
    if (!args.empty() && estPoigneeAxes(args[0])) return axesDeLaPoignee(it, args[0]);
    return axesCourants(it);
}

bool estPoigneeFigure(const Valeur& p) {
    return p.classe == Classe::Objet && p.nomObjet == "matlab.ui.Figure";
}

std::string enMinuscules(std::string t) {
    for (auto& c : t) c = (char)std::tolower((unsigned char)c);
    return t;
}

// Le côté des ordonnées que vise un tracé : celui de la poignée qui le
// nomme (« plotyy » rend une poignée par côté), sinon le côté actif de
// « yyaxis », sinon la gauche.
int coteVise(const Axes& a, const Valeur* poignee) {
    if (poignee && poignee->aChamp("Cote")) return (int)poignee->champ("Cote", 0).scal();
    return a.deuxOrdonnees ? a.coteActif : 0;
}

// Vrai si la couleur de la série vient de l'ordre des couleurs de l'axe et
// non du programme.
bool couleurDOffice(const Axes& a, const Serie& s) {
    if (s.rangCouleur > 0) return true;
    for (std::size_t k = 0; k < 7; ++k)
        if (s.couleur == couleurOrdre(a, k)) return true;
    return false;
}

int ajouterSerie(Interpreteur& it, Serie s) {
    auto a = axesCourants(it);
    if (s.couleur.empty()) couleurAutomatique(*a, s);
    // Sous « yyaxis », la série va du côté actif, et en prend la couleur
    // tant qu'aucune ne lui a été imposée : une couleur de la palette par
    // défaut est celle que le tracé a choisie d'office.
    if (a->deuxOrdonnees) {
        s.cote = a->coteActif;
        if (couleurDOffice(*a, s)) s.couleur = couleurCote(*a, s.cote);
    }
    s.identifiant = ++a->prochaineSerie;
    int identifiant = s.identifiant;
    a->series.push_back(std::move(s));
    return identifiant;
}

// Des propriétés données à la création, qui s'écrivent sur l'objet fait.
using Paires = std::vector<std::pair<std::string, Valeur>>;

// Écrit PAIRES sur les tracés IDENTIFIANTS qu'on vient d'ajouter à l'axe
// courant, puis rend leurs poignées. Un nom inconnu ou une valeur refusée
// retire ces tracés. CreateFcn part en dernier, une fois l'objet réglé.
std::vector<Valeur> finirTrace(Interpreteur& it, const std::vector<int>& identifiants,
                               const Paires& paires, int nargout) {
    auto axes = axesCourants(it);
    const int figure = figureCourante(it)->numero;
    if (!paires.empty()) {
        try {
            for (int identifiant : identifiants) {
                const Valeur p = poigneeTrace(figure, *axes, identifiant);
                for (const auto& paire : paires)
                    if (!crochetEcrirePropriete(it, p, paire.first, paire.second))
                        erreur("MATLAB:hg:InvalidProperty",
                               "Unrecognized property '" + paire.first + "'.");
            }
        } catch (...) {
            auto& series = axes->series;
            series.erase(std::remove_if(series.begin(), series.end(),
                                        [&](const Serie& s) {
                                            return std::count(identifiants.begin(),
                                                              identifiants.end(),
                                                              s.maitre ? s.maitre
                                                                       : s.identifiant) > 0;
                                        }),
                         series.end());
            throw;
        }
        lancerCreation(it, figure, axes, identifiants);
    }
    if (nargout <= 0) return {};
    if (identifiants.size() == 1) return {poigneeTrace(figure, *axes, identifiants[0])};
    return {poigneeTraces(figure, *axes, identifiants)};
}

// Une paire de fin d'appel : ARGS[K] est son nom.
void prendrePaire(const std::vector<Valeur>& args, std::size_t k, Paires& paires) {
    if (!args[k].estTexte() && !args[k].estChaine())
        erreur("MATLAB:hg:InvalidArgument", "Expected a property name.");
    if (k + 1 >= args.size())
        erreur("MATLAB:hg:InvalidArgument",
               "Property '" + args[k].versTexte() + "' requires a value.");
    paires.push_back({args[k].versTexte(), args[k + 1]});
}

// Vrai tant qu'un tracé vise un axe donné, « plot(ax, ...) » : la figure de
// cet axe n'a pas à être vidée ni remplacée d'après son NextPlot.
int axesVises = 0;

// Lance les DeleteFcn de ce que « cla », « cla reset » ou un nouveau tracé
// vont effacer.
void prevenirEffacement(Interpreteur& it, const Figure& f, const std::shared_ptr<Axes>& a,
                        bool caches) {
    std::vector<int> partent;
    for (const auto& s : a->series)
        if (s.communes.autres.count("deletefcn") && (!caches || estDecouvrable(s.communes)))
            partent.push_back(s.identifiant);
    if (!partent.empty()) prevenirSuppression(it, f.numero, a, &partent);
}

// Prépare la figure et l'axe courants à un nouveau tracé, comme le dit la
// page newplot : NextPlot de la figure d'abord, celui de l'axe ensuite.
void nouveauTrace(Interpreteur& it) {
    if (!axesVises) {
        const std::string suite = figureCourante(it)->suiteTrace;
        if (suite == "new") it.appeler("figure", {}, 0);
        else if (suite == "replacechildren") it.appeler("clf", {}, 0);
        else if (suite == "replace") it.appeler("clf", {Valeur::texte("reset")}, 0);
        if (suite != "add" && suite != "new") figureCourante(it)->suiteTrace = "add";
    }
    auto f = figureCourante(it);
    auto a = axesCourants(it);
    if (a->tenir) return;
    prevenirEffacement(it, *f, a, a->suiteTrace == "replacechildren");
    if (a->suiteTrace == "replacechildren") {
        effacerTraces(*a);
    } else if (a->deuxOrdonnees && a->suiteTrace == "replace") {
        // « replace » ne touche que le côté actif ; « replaceall », les deux.
        effacerTraces(*a);
        if (a->coteActif == 1) {
            a->limitesManuellesYDroite = false;
            a->logYDroite = false;
            a->graduationsYDroite = Graduations();
            a->etiquetteYDroite.clear();
        } else {
            a->limitesManuellesY = false;
            a->logY = false;
            a->graduationsY = Graduations();
            a->etiquetteY.clear();
        }
    } else {
        remettreAxe(*a, *f);
    }
}

// Un tracé de l'espace (« plot3 », « surf »…) sur un axe neuf prend la vue
// par défaut de MATLAB — azimut -37,5, élévation 30 — et sa grille, comme
// le font view(3) et grid on dans surf.m. Sous « hold on », l'axe garde
// sa vue.
void passerEnEspace(Interpreteur& it) {
    auto a = axesCourants(it);
    bool seul = true;
    for (const auto& s : a->series)
        if (!serieEspace(s) && s.genre != GenreTrace::Lumiere) seul = false;
    if (a->tenir && !a->series.empty() && !seul) return;
    if (a->tenir && vueEspace(*a)) return;
    a->azimut = -37.5;
    a->elevation = 30;
    a->grille = true;
    // L'axe neuf a ses sens ordinaires : une image avant lui avait pu
    // retourner les ordonnées.
    if (!a->tenir) {
        a->xInverse = false;
        a->yInverse = false;
    }
}

// La couleur de face ou de bord d'un marqueur : « none », « auto », ou une
// couleur que MATLAB accepte.
std::string couleurMarqueurDepuis(const Valeur& v) {
    if (v.estTexte() || v.estChaine()) {
        std::string t = v.versTexte();
        for (auto& c : t) c = (char)std::tolower((unsigned char)c);
        if (t == "none" || t == "auto") return t;
    }
    std::string couleur = couleurDepuisValeur(v);
    return couleur.empty() ? std::string("none") : couleur;
}

std::vector<Valeur> tracer(Interpreteur& it, std::vector<Valeur>& args, GenreTrace genre,
                           bool logX, bool logY, int nargout) {
    exigerArguments(args, 1, 0, "plot");
    nouveauTrace(it);
    auto axes = axesCourants(it);
    // Un axe remis à zéro est linéaire ; sous « hold on », un plot garde
    // l'échelle de l'axe : semilogy puis plot restait sinon en linéaire.
    axes->logX = axes->logX || logX;
    // L'échelle logarithmique d'un tracé de droite est celle de droite.
    bool& logYActif = axes->deuxOrdonnees && axes->coteActif == 1 ? axes->logYDroite : axes->logY;
    logYActif = logYActif || logY;
    std::size_t k = 0;
    // « h = plot(x,y) » rend une poignee par courbe tracee.
    std::vector<int> identifiants;
    Paires paires;
    // Un marqueur seul ôte la ligne d'une courbe, non les tiges d'un STEM.
    auto styler = [&](const std::string& spec, Serie& s) {
        decoderStyle(spec, s);
        if (genre == GenreTrace::Tige && spec.find_first_of("-:") == std::string::npos)
            s.style = "-";
    };
    while (k < args.size()) {
        Serie s;
        s.genre = genre;
        if (genre == GenreTrace::Tige) s.marqueur = "o";
        // La couleur est prise dans la palette au moment d'ajouter la
        // serie, non ici : la branche « une courbe par colonne » abandonne
        // ce « s », et lui reserver une couleur decalait toutes les
        // autres — « plot(x,Y) » commencait au deuxieme ton.
        s.couleur.clear();
        const Valeur& premier = args[k];
        if (premier.estTexte() || premier.estChaine()) break;
        // Les courbes que tracent ces données, comme MATLAB les découpe :
        // une matrice en donne une par colonne — ou par ligne, quand c'est
        // sa largeur qui égale la longueur du vecteur des abscisses.
        std::vector<std::pair<std::vector<double>, std::vector<double>>> courbes;
        if (k + 1 < args.size() && args[k + 1].estNumerique() && !args[k + 1].estVide()) {
            courbes = courbesDe(&args[k], args[k + 1]);
            k += 2;
        } else {
            courbes = courbesDe(nullptr, premier);
            k += 1;
        }
        if (k < args.size() && (args[k].estTexte() || args[k].estChaine())) {
            std::string spec = args[k].versTexte();
            // Une specification de style n'est faite que de caracteres de
            // style : il ne suffit pas qu'elle en contienne un. « Color »
            // en porte trois — 'o', 'o', 'r' — et etait pris pour un
            // style rouge a marqueurs ronds, au lieu d'ouvrir la paire
            // « 'Color', [r g b] ».
            if (estSpecificationStyle(spec)) {
                styler(spec, s);
                ++k;
            }
        }
        // « stem(___,'filled') » : les cercles pleins, à la couleur des tiges.
        if (genre == GenreTrace::Tige && k < args.size() &&
            (args[k].estTexte() || args[k].estChaine()) &&
            enMinuscules(args[k].versTexte()) == "filled") {
            s.couleurFaceMarqueur = "auto";
            ++k;
            if (k < args.size() && (args[k].estTexte() || args[k].estChaine()) &&
                estSpecificationStyle(args[k].versTexte()))
                styler(args[k++].versTexte(), s);
        }
        // Paires nom/valeur ; celles que ce tri ne connaît pas s'écrivent
        // sur la courbe faite, qui refuse un nom inconnu.
        while (k + 1 < args.size() && (args[k].estTexte() || args[k].estChaine())) {
            std::string nom = args[k].versTexte();
            for (auto& c : nom) c = (char)std::tolower((unsigned char)c);
            if (nom == "linewidth") s.epaisseur = args[k + 1].scal();
            else if (nom == "color") {
                std::string couleur = couleurDepuisValeur(args[k + 1]);
                if (!couleur.empty()) s.couleur = couleur;
            } else if (nom == "displayname") {
                s.etiquette = args[k + 1].versTexte();
            } else if (nom == "linestyle") {
                s.style = args[k + 1].versTexte();
            } else if (nom == "marker") {
                s.marqueur = args[k + 1].versTexte();
            } else if (nom == "markersize") {
                s.tailleMarqueur = args[k + 1].scal();
            } else if (nom == "markerfacecolor") {
                s.couleurFaceMarqueur = couleurMarqueurDepuis(args[k + 1]);
            } else if (nom == "markeredgecolor") {
                s.couleurBordMarqueur = couleurMarqueurDepuis(args[k + 1]);
            } else {
                prendrePaire(args, k, paires);
            }
            k += 2;
        }
        // Le style et les paires valent pour chaque courbe ; la couleur,
        // si on ne l'a pas donnée, avance d'une courbe à l'autre.
        for (auto& courbe : courbes) {
            Serie sc = s;
            sc.x = std::move(courbe.first);
            sc.y = std::move(courbe.second);
            identifiants.push_back(ajouterSerie(it, sc));
        }
    }
    if (identifiants.empty()) return {};
    return finirTrace(it, identifiants, paires, nargout);
}

FONCTION(fnPlot) { INUTILISE return tracer(it, args, GenreTrace::Ligne, false, false, nargout); }
FONCTION(fnSemilogx) { INUTILISE return tracer(it, args, GenreTrace::Ligne, true, false, nargout); }
FONCTION(fnSemilogy) { INUTILISE return tracer(it, args, GenreTrace::Ligne, false, true, nargout); }
FONCTION(fnLoglog) { INUTILISE return tracer(it, args, GenreTrace::Ligne, true, true, nargout); }
// bar(y), bar(x,y), bar(...,largeur), bar(...,'grouped'|'stacked'),
// bar(...,couleur), et les propriétés d'un Bar par paires. Une matrice Y
// fait une série par colonne : groupées côte à côte autour de chaque
// abscisse, ou empilées. Chaque série est un objet Bar, qui garde ce qu'on
// lui a donné ; disposerBarres place les barres.
FONCTION(fnBar) {
    INUTILISE
    exigerArguments(args, 1, 0, "bar");
    std::size_t k = 0;
    std::vector<const Valeur*> nombres;
    while (k < args.size() && args[k].estNumerique() && nombres.size() < 3)
        nombres.push_back(&args[k++]);
    if (nombres.empty())
        erreur("MATLAB:bar:InvalidData", "Input arguments must be numeric.");
    double largeur = 0.8;
    Valeur X, Y;
    bool xDonne = false;
    if (nombres.size() == 1) {
        Y = *nombres[0];
    } else if (nombres.size() == 2) {
        if (nombres[1]->estScalaire() && !nombres[0]->estScalaire()) {
            Y = *nombres[0];
            largeur = nombres[1]->scal();
        } else {
            X = *nombres[0];
            Y = *nombres[1];
            xDonne = true;
        }
    } else {
        X = *nombres[0];
        Y = *nombres[1];
        largeur = nombres[2]->scal();
        xDonne = true;
    }
    bool empile = false;
    std::string couleurFace;
    Paires paires;
    while (k < args.size()) {
        if (!args[k].estTexte() && !args[k].estChaine())
            erreur("MATLAB:bar:InvalidArgument", "Argument de bar inattendu.");
        const std::string nom = args[k].versTexte(), bas = enMinuscules(nom);
        if (bas == "grouped" || bas == "stacked") {
            empile = bas == "stacked";
            ++k;
            continue;
        }
        if (bas == "hist" || bas == "histc")
            erreur("MatLibre:bar:Hist",
                   "bar(...,'" + nom +
                       "') n'est pas fait : employez histogram, ou bar sans style.");
        if (estSpecificationStyle(nom)) {
            Serie temporaire;
            temporaire.couleur.clear();
            decoderStyle(nom, temporaire);
            if (!temporaire.couleur.empty()) couleurFace = temporaire.couleur;
            ++k;
            continue;
        }
        prendrePaire(args, k, paires);
        k += 2;
    }
    // Les séries : une par colonne d'une matrice, une seule pour un vecteur.
    int lignes = Y.nlignes(), colonnes = Y.ncolonnes();
    const bool matrice = lignes > 1 && colonnes > 1;
    if (!matrice) {
        lignes = (int)Y.nelem();
        colonnes = 1;
    }
    std::vector<double> positions;
    if (xDonne) {
        positions = valeursDe(X);
        if ((int)positions.size() != lignes)
            erreur("MATLAB:bar:XYSizeMismatch",
                   "The length of X must match the number of rows of Y.");
    } else {
        for (int i = 0; i < lignes; ++i) positions.push_back((double)(i + 1));
    }
    const std::vector<double> valeurs = valeursDe(Y);
    nouveauTrace(it);
    auto axes = axesCourants(it);
    std::vector<int> identifiants;
    for (int c = 0; c < colonnes; ++c) {
        Serie s;
        s.genre = GenreTrace::Barres;
        s.couleur = couleurFace;
        s.couleurBord = "#000000";
        s.epaisseur = 0.5;
        s.largeurVoulue = largeur;
        s.empilees = empile;
        s.xVraies = positions;
        const auto debut = valeurs.begin() + (std::ptrdiff_t)c * lignes;
        s.yVraies.assign(debut, debut + lignes);
        s.lotBarres = c ? identifiants[0] : axes->prochaineSerie + 1;
        identifiants.push_back(ajouterSerie(it, s));
    }
    if (identifiants.empty()) return {};
    disposerBarres(*axes, identifiants[0]);
    return finirTrace(it, identifiants, paires, nargout);
}
FONCTION(fnStairs) { INUTILISE return tracer(it, args, GenreTrace::Escalier, false, false, nargout); }
FONCTION(fnStem) { INUTILISE return tracer(it, args, GenreTrace::Tige, false, false, nargout); }
// plot3(X,Y,Z), plot3(X,Y,Z,style), plusieurs triplets, et les paires
// LineWidth, Color, DisplayName, LineStyle, Marker, MarkerSize,
// MarkerFaceColor, MarkerEdgeColor. Des matrices tracent une courbe par
// colonne, comme plot. Les coordonnées sont gardées telles quelles : le
// dessin les projette selon la vue de l'axe.
FONCTION(fnPlot3) {
    INUTILISE
    exigerArguments(args, 3, 0, "plot3");
    nouveauTrace(it);
    std::vector<int> identifiants;
    Paires paires;
    std::size_t k = 0;
    while (k + 2 < args.size() && args[k].estNumerique() && args[k + 1].estNumerique() &&
           args[k + 2].estNumerique()) {
        const Valeur& X = args[k];
        const Valeur& Y = args[k + 1];
        const Valeur& Z = args[k + 2];
        k += 3;
        Serie modele;
        modele.genre = GenreTrace::Ligne;
        modele.couleur.clear();
        if (k < args.size() && (args[k].estTexte() || args[k].estChaine()) &&
            estSpecificationStyle(args[k].versTexte())) {
            decoderStyle(args[k].versTexte(), modele);
            ++k;
        }
        while (k + 1 < args.size() && (args[k].estTexte() || args[k].estChaine())) {
            std::string nom = enMinuscules(args[k].versTexte());
            const Valeur& v = args[k + 1];
            if (nom == "linewidth") modele.epaisseur = v.scal();
            else if (nom == "color") {
                std::string couleur = couleurDepuisValeur(v);
                if (!couleur.empty()) modele.couleur = couleur;
            } else if (nom == "displayname") modele.etiquette = v.versTexte();
            else if (nom == "linestyle") modele.style = v.versTexte();
            else if (nom == "marker") modele.marqueur = v.versTexte();
            else if (nom == "markersize") modele.tailleMarqueur = v.scal();
            else if (nom == "markerfacecolor")
                modele.couleurFaceMarqueur = couleurMarqueurDepuis(v);
            else if (nom == "markeredgecolor")
                modele.couleurBordMarqueur = couleurMarqueurDepuis(v);
            else
                prendrePaire(args, k, paires);
            k += 2;
        }
        // Une courbe par colonne quand les trois sont des matrices de même
        // forme ; sinon une seule, sur tous les éléments.
        bool colonnes = X.nlignes() > 1 && X.ncolonnes() > 1 && X.dims == Y.dims &&
                        X.dims == Z.dims;
        int nb = colonnes ? X.ncolonnes() : 1;
        std::size_t hauteur = colonnes ? (std::size_t)X.nlignes() : 0;
        for (int c = 0; c < nb; ++c) {
            Serie s = modele;
            if (colonnes) {
                for (std::size_t i = 0; i < hauteur; ++i) {
                    std::size_t rang = i + (std::size_t)c * hauteur;
                    s.x.push_back(X.re[rang]);
                    s.y.push_back(Y.re[rang]);
                    s.z.push_back(Z.re[rang]);
                }
            } else {
                s.x = valeursDe(X);
                s.y = valeursDe(Y);
                s.z = valeursDe(Z);
                if (s.x.size() != s.y.size() || s.x.size() != s.z.size())
                    erreur("MATLAB:plot3:XYZLengthMismatch",
                           "Vectors must be the same length.");
            }
            identifiants.push_back(ajouterSerie(it, s));
        }
    }
    if (identifiants.empty())
        erreur("MATLAB:plot3:Arguments", "PLOT3 requires at least X, Y and Z.");
    passerEnEspace(it);
    return finirTrace(it, identifiants, paires, nargout);
}

// histogram(X), histogram(X,nb), histogram(X,bords),
// histogram('BinEdges',b,'BinCounts',n), et les propriétés d'un Histogram
// par paires. L'objet garde ses données : changer NumBins, BinWidth ou
// Normalization recompte (ProprietesTraces.cpp).
FONCTION(fnHistogramme) {
    INUTILISE
    exigerArguments(args, 1, 0, "histogram");
    std::size_t k = 0;
    const bool donnees = !args[0].estTexte() && !args[0].estChaine();
    Serie s;
    s.genre = GenreTrace::Barres;
    s.sorte = "histogram";
    s.histogramme = true;
    s.couleur.clear();
    s.couleurBord = "#000000";
    s.epaisseur = 0.5;
    s.opacite = 0.6;
    if (donnees) {
        if (args[0].classe != Classe::Logique) exigerNumerique(args[0], "histogram");
        ++k;
        if (args.size() > 1 && !args[1].estTexte() && !args[1].estChaine()) {
            exigerNumerique(args[1], "histogram");
            const bool nombre = args[1].nelem() == 1;
            s.propres["regle"] =
                Valeur::celluleLigne({Valeur::texte(nombre ? "NumBins" : "BinEdges"), args[1]});
            s.propres["binmethod"] = Valeur::texte("manual");
            if (!nombre) s.propres["binlimitsmode"] = Valeur::texte("manual");
            ++k;
        }
    }
    // Les réglages des classes d'abord, d'une traite ; le reste s'écrit sur
    // l'objet. De NumBins, BinWidth, BinMethod et BinEdges, le dernier compte.
    Paires paires;
    Valeur effectifs, bords;
    for (; k < args.size(); k += 2) {
        prendrePaire(args, k, paires);
        const std::string nom = enMinuscules(paires.back().first);
        const Valeur v = paires.back().second;
        if (!donnees && (nom == "bincounts" || nom == "binedges")) {
            (nom == "bincounts" ? effectifs : bords) = v;
            paires.pop_back();
        } else if (nom == "numbins" || nom == "binwidth" || nom == "binmethod" ||
                   nom == "binedges") {
            s.propres["regle"] = Valeur::celluleLigne({Valeur::texte(paires.back().first), v});
            s.propres["binmethod"] = nom == "binmethod" ? Valeur::texte(enMinuscules(v.versTexte()))
                                                        : Valeur::texte("manual");
            if (nom == "binedges") {
                s.propres.erase("binlimits");
                s.propres["binlimitsmode"] = Valeur::texte("manual");
            }
            paires.pop_back();
        } else if (nom == "binlimits") {
            s.propres["binlimits"] = v;
            s.propres["binlimitsmode"] = Valeur::texte("manual");
            s.propres["binmethod"] = Valeur::texte("manual");
            paires.pop_back();
        }
    }
    if (donnees) {
        remplirHistogramme(it, s, args[0]);
    } else {
        const std::vector<double> b = valeursDe(bords), n = valeursDe(effectifs);
        if (b.size() < 2 || n.size() + 1 != b.size())
            erreur("MATLAB:histogram:InvalidBinCounts",
                   "Specify data, or BinEdges and BinCounts with one more edge than counts.");
        s.bordsClasses = b;
        paires.insert(paires.begin(), {"BinCounts", effectifs});
        s.propres["binlimitsmode"] = Valeur::texte("manual");
        s.propres["binmethod"] = Valeur::texte("manual");
    }
    nouveauTrace(it);
    return finirTrace(it, {ajouterSerie(it, s)}, paires, nargout);
}

// Les couples nom-valeur qui terminent l'appel d'une surface ou d'une
// image, retirés. Le tracé est ici une image vue de dessus : les arêtes,
// la transparence, l'éclairage n'y changent rien, si bien que ces
// propriétés sont acceptées sans effet. Un nom inconnu est refusé. Sans
// ce tri, « surf(Z,'EdgeColor','none') » prenait 'none' pour les données,
// et en dessinait les codes de caractères.
// Celles que tout objet a (Tag, Visible, DeleteFcn...) vont dans PAIRES.
std::vector<Valeur> sansProprietes(Arguments args, const char* fonction, Paires& paires) {
    static const std::set<std::string> connues = {
        "edgecolor", "facecolor", "facealpha", "edgealpha", "linestyle", "linewidth",
        "alphadata", "alphadatamapping", "cdatamapping", "facelighting", "meshstyle", "marker"};
    std::size_t fin = args.size();
    while (fin >= 3 && (args[fin - 2].estTexte() || args[fin - 2].estChaine())) {
        std::string nom = args[fin - 2].versTexte();
        for (auto& c : nom) c = (char)std::tolower((unsigned char)c);
        if (estProprieteCommune(nom)) paires.insert(paires.begin(), {nom, args[fin - 1]});
        else if (!connues.count(nom))
            erreur("MATLAB:hg:InvalidProperty",
                   formater("%s: unrecognized property '%s'.", fonction,
                            args[fin - 2].versTexte().c_str()));
        fin -= 2;
    }
    return std::vector<Valeur>(args.begin(), args.begin() + (long)fin);
}

// Le corps commun de « imagesc », « image », « pcolor » et « surf ».
// « sensMatrice » dit si la premiere ligne va en haut — c'est le cas
// d'une image, ce ne l'est pas d'une surface, dont les ordonnees montent.
std::vector<Valeur> traceImage(Interpreteur& it, Arguments argsBruts, int nargout,
                               bool sensMatrice, bool direct, const Paires& paires,
                               bool basNiveau = false) {
    std::vector<Valeur> args(argsBruts.begin(), argsBruts.end());
    // « imagesc(C, clims) » et « imagesc(x, y, C, clims) » : les bornes de
    // couleur viennent en dernier, deux nombres.
    std::vector<double> bornesCouleur;
    if (!direct && (args.size() == 2 || args.size() == 4) && args.back().nelem() == 2 &&
        args.back().estNumerique() && args[args.size() - 2].nelem() > 2) {
        bornesCouleur = valeursDe(args.back());
        args.pop_back();
    }
    exigerArguments(args, 1, 3, "imagesc");
    const Valeur& z = args[args.size() - 1];
    Serie s;
    s.genre = GenreTrace::Image;
    poserCouleursImage(s, z);
    // La forme de bas niveau — image('CData',C) — « adds the image to the
    // current axes without replacing existing plots », et ne touche pas aux
    // réglages de l'axe.
    if (!basNiveau) nouveauTrace(it);
    s.imageDirecte = direct;
    s.sommetsImage = !sensMatrice;
    if (!bornesCouleur.empty()) {
        auto a = axesCourants(it);
        if (!(bornesCouleur[1] > bornesCouleur[0]))
            erreur("MATLAB:imagesc:InvalidCLim", "CLim must be increasing.");
        a->climManuelle = true;
        a->cmin = bornesCouleur[0];
        a->cmax = bornesCouleur[1];
    }
    // « imagesc(x,y,Z) » : le premier et le dernier élément de X et de Y
    // donnent le centre des pixels des coins, et non les bords.
    std::vector<double> centresX, centresY;
    if (args.size() >= 3) {
        exigerNumerique(args[0], "imagesc");
        exigerNumerique(args[1], "imagesc");
        centresX = valeursDe(args[0]);
        centresY = valeursDe(args[1]);
    }
    s.x = bordsImage(centresX, s.largeurImage);
    s.y = bordsImage(centresY, s.hauteurImage);
    // pcolor donne les sommets de ses mailles, non le centre de pixels.
    if (!sensMatrice && centresX.size() > 1) s.x = {centresX.front(), centresX.back()};
    if (!sensMatrice && centresY.size() > 1) s.y = {centresY.front(), centresY.back()};
    // MATLAB : une image se lit comme une matrice, la premiere ligne en
    // haut. C'est l'axe qui est retourne, pas l'image.
    if (!basNiveau) axesCourants(it)->yInverse = sensMatrice;
    return finirTrace(it, {ajouterSerie(it, s)}, paires, nargout);
}

// « image(C) » : comme dans MATLAB, les valeurs de C sont des rangs dans la
// palette (CDataMapping 'direct'), à partir de 1 pour un double et de 0
// pour un entier ; « 'CDataMapping','scaled' » les met à l'échelle comme
// imagesc. Un tableau m x n x 3 est en couleurs vraies.
std::vector<Valeur> image(Interpreteur& it, Arguments args, int nargout, bool direct) {
    std::vector<Valeur> restants;
    Valeur couleurs, x, y;
    bool basNiveau = false, xDonne = false, yDonne = false;
    for (std::size_t k = 0; k < args.size(); ++k) {
        if ((args[k].estTexte() || args[k].estChaine()) && k + 1 < args.size()) {
            std::string nom = args[k].versTexte();
            for (auto& c : nom) c = (char)std::tolower((unsigned char)c);
            if (nom == "cdatamapping") {
                std::string mode = args[k + 1].versTexte();
                for (auto& c : mode) c = (char)std::tolower((unsigned char)c);
                direct = mode != "scaled";
                ++k;
                continue;
            }
            if (nom == "cdata") { couleurs = args[++k]; basNiveau = true; continue; }
            if (nom == "xdata") { x = args[++k]; xDonne = true; continue; }
            if (nom == "ydata") { y = args[++k]; yDonne = true; continue; }
        }
        restants.push_back(args[k]);
    }
    Paires paires;
    std::vector<Valeur> donnees =
        sansProprietes(restants, direct ? "image" : "imagesc", paires);
    // « imagesc(___,clims) » : les bornes suivent les données, où que celles-ci
    // se donnent.
    Valeur bornes;
    const bool borne = !direct && !donnees.empty() && donnees.back().nelem() == 2 &&
                       donnees.back().estNumerique() &&
                       (basNiveau ? donnees.size() % 2 == 1
                                  : donnees.size() % 2 == 0 &&
                                        donnees[donnees.size() - 2].nelem() > 2);
    if (borne) {
        bornes = donnees.back();
        donnees.pop_back();
    }
    // « If you use image with 'CData' as an input argument, then you are using
    // the low-level version. »
    if (basNiveau) donnees = {couleurs};
    if ((xDonne || yDonne) && !donnees.empty()) {
        const Valeur c = donnees.size() >= 3 ? donnees[2] : donnees[0];
        donnees = {xDonne ? x : Valeur::scalaire(1), yDonne ? y : Valeur::scalaire(1), c};
    }
    if (borne) donnees.push_back(bornes);
    return traceImage(it, donnees, nargout, true, direct, paires, basNiveau);
}

FONCTION(fnImage) {
    INUTILISE
    return image(it, args, nargout, true);
}

FONCTION(fnImagesc) {
    INUTILISE
    return image(it, args, nargout, false);
}

// « pcolor » suit les ordonnees croissantes vers le haut, comme une
// surface vue de dessus, et non comme une image.
FONCTION(fnPcolor) {
    INUTILISE
    Paires paires;
    std::vector<Valeur> donnees = sansProprietes(args, "pcolor", paires);
    return traceImage(it, donnees, nargout, false, false, paires);
}

// surf(Z), surf(Z,C), surf(X,Y,Z), surf(X,Y,Z,C), surf(ax,...) et les
// paires FaceColor, EdgeColor, FaceAlpha, LineStyle, LineWidth,
// DisplayName ; mesh de même. X et Y sont des vecteurs (colonnes et
// lignes de la grille) ou des matrices de la forme de Z ; C donne la
// couleur de chaque sommet, Z par défaut. surf remplit les mailles de la
// couleur de leur premier sommet, bordées de noir ; mesh les laisse
// blanches et colore les arêtes.
std::vector<Valeur> surface(Interpreteur& it, Arguments args, int nargout, bool maillage) {
    const char* nom = maillage ? "mesh" : "surf";
    std::size_t k = 0;
    std::shared_ptr<Axes> cible;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        cible = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    std::vector<const Valeur*> nombres;
    while (k < args.size() && nombres.size() < 4 && !args[k].estTexte() && !args[k].estChaine())
        nombres.push_back(&args[k++]);
    if (nombres.empty()) erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    for (const Valeur* v : nombres) exigerNumerique(*v, nom);
    const Valeur* Z = nullptr;
    const Valeur* X = nullptr;
    const Valeur* Y = nullptr;
    const Valeur* C = nullptr;
    if (nombres.size() <= 2) {
        Z = nombres[0];
        if (nombres.size() == 2) C = nombres[1];
    } else {
        X = nombres[0];
        Y = nombres[1];
        Z = nombres[2];
        if (nombres.size() == 4) C = nombres[3];
    }
    const int m = Z->nlignes(), n = Z->ncolonnes();
    if (m < 2 || n < 2)
        erreur("MATLAB:" + std::string(nom) + ":NonMatrixData",
               "Z must be a matrix, not a scalar or vector.");
    Serie s;
    s.genre = GenreTrace::Surface;
    s.lignesGrille = m;
    s.colonnesGrille = n;
    s.epaisseur = 0.5;
    s.couleur = "#000000";
    s.modeFaces = maillage ? "#FFFFFF" : "flat";
    s.modeAretes = maillage ? "flat" : "#000000";
    const std::size_t total = (std::size_t)m * (std::size_t)n;
    s.x.resize(total);
    s.y.resize(total);
    s.z.assign(Z->re.begin(), Z->re.begin() + (std::ptrdiff_t)total);
    auto coordonnee = [&](const Valeur* V, bool enX, std::vector<double>& sortie) {
        if (!V) {
            for (int j = 0; j < n; ++j)
                for (int i = 0; i < m; ++i)
                    sortie[(std::size_t)i + (std::size_t)j * (std::size_t)m] = enX ? j + 1 : i + 1;
            return;
        }
        if (V->nlignes() == m && V->ncolonnes() == n) {
            sortie.assign(V->re.begin(), V->re.begin() + (std::ptrdiff_t)total);
            return;
        }
        std::size_t attendu = enX ? (std::size_t)n : (std::size_t)m;
        if (V->nelem() != attendu)
            erreur("MATLAB:" + std::string(nom) + ":InvalidDimensions",
                   std::string("Data dimensions must agree: the length of ") +
                       (enX ? "X" : "Y") + " must match the number of " +
                       (enX ? "columns of Z." : "rows of Z."));
        for (int j = 0; j < n; ++j)
            for (int i = 0; i < m; ++i)
                sortie[(std::size_t)i + (std::size_t)j * (std::size_t)m] =
                    V->re[enX ? (std::size_t)j : (std::size_t)i];
    };
    coordonnee(X, true, s.x);
    coordonnee(Y, false, s.y);
    if (C) {
        if (C->nlignes() != m || C->ncolonnes() != n)
            erreur("MATLAB:" + std::string(nom) + ":InvalidCData",
                   "C must be the same size as Z.");
        s.valeursCouleurPoints.assign(C->re.begin(), C->re.begin() + (std::ptrdiff_t)total);
    } else {
        s.valeursCouleurPoints = s.z;
    }
    Paires paires;
    while (k < args.size()) {
        if (!args[k].estTexte() && !args[k].estChaine())
            erreur("MATLAB:" + std::string(nom) + ":InvalidArgument",
                   std::string("Argument de ") + nom + " inattendu.");
        std::string propriete = enMinuscules(args[k].versTexte());
        if (k + 1 >= args.size())
            erreur("MATLAB:" + std::string(nom) + ":InvalidArgument",
                   "Option " + args[k].versTexte() + " requires a value.");
        const Valeur& v = args[k + 1];
        auto mode = [&](const Valeur& valeur) {
            if (valeur.estTexte() || valeur.estChaine()) {
                std::string t = enMinuscules(valeur.versTexte());
                if (t == "flat" || t == "interp" || t == "none") return t;
                if (t == "texturemap") return std::string("interp");
            }
            std::string couleur = couleurDepuisValeur(valeur);
            if (couleur.empty())
                erreur("MATLAB:" + std::string(nom) + ":InvalidColor",
                       "Couleur inconnue : " + valeur.versTexte() + ".");
            return couleur;
        };
        if (propriete == "facecolor") s.modeFaces = mode(v);
        else if (propriete == "edgecolor") s.modeAretes = mode(v);
        else if (propriete == "facealpha") s.opacite = v.scal();
        else if (propriete == "linestyle") s.style = v.versTexte();
        else if (propriete == "linewidth") s.epaisseur = v.scal();
        else if (propriete == "displayname") s.etiquette = v.versTexte();
        else if (propriete == "userdata") s.donneesUtilisateur = v;
        else if (ecrireEclairageSerie(s, args[k].versTexte(), v, &it)) {
            // FaceLighting, AmbientStrength, VertexNormals… (Facettes.cpp).
        } else if (propriete == "edgealpha" || propriete == "meshstyle" ||
                   propriete == "cdatamapping") {
            // Acceptés sans effet.
        } else if (estProprieteCommune(propriete)) {
            prendrePaire(args, k, paires);
        } else {
            erreur("MATLAB:hg:InvalidProperty",
                   "Unrecognized property '" + args[k].versTexte() + "' for class 'Surface'.");
        }
        k += 2;
    }
    if (cible) {
        auto f = figureCourante(it);
        for (std::size_t i = 0; i < f->axes.size(); ++i)
            if (f->axes[i] == cible) f->axeCourant = (int)i;
    }
    nouveauTrace(it);
    const int identifiant = ajouterSerie(it, s);
    passerEnEspace(it);
    return finirTrace(it, {identifiant}, paires, nargout);
}

FONCTION(fnSurf) { return surface(it, args, nargout, false); }
FONCTION(fnMesh) { return surface(it, args, nargout, true); }

// ---------------------------------------------------------- contours
//
// Marching squares : dans chaque maille, la ligne de niveau coupe les
// aretes ou Z passe de part et d'autre du niveau. On interpole
// lineairement le point de coupe, on relie les deux points de la maille,
// puis on chaine les segments bout a bout pour en faire des polylignes —
// c'est ce chainage qui permet un trait pointille continu et une
// etiquette posee au milieu d'une courbe.

struct Segment {
    double x1, y1, x2, y2;
};

// Le point ou le niveau coupe l'arete entre (xa,za) et (xb,zb).
double interpoler(double a, double b, double za, double zb, double niveau) {
    double d = zb - za;
    if (d == 0) return a;
    double t = (niveau - za) / d;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return a + t * (b - a);
}

std::vector<Segment> segmentsNiveau(const std::vector<double>& x,
                                    const std::vector<double>& y, const Valeur& Z,
                                    double niveau) {
    std::vector<Segment> segments;
    int lignes = Z.nlignes(), colonnes = Z.ncolonnes();
    auto valeur = [&](int i, int j) {
        return Z.re[(std::size_t)i + (std::size_t)j * lignes];
    };
    for (int i = 0; i + 1 < lignes; ++i) {
        for (int j = 0; j + 1 < colonnes; ++j) {
            double z00 = valeur(i, j), z10 = valeur(i + 1, j);
            double z01 = valeur(i, j + 1), z11 = valeur(i + 1, j + 1);
            if (std::isnan(z00) || std::isnan(z10) || std::isnan(z01) || std::isnan(z11))
                continue;
            double x0 = x[(std::size_t)j], x1 = x[(std::size_t)j + 1];
            double y0 = y[(std::size_t)i], y1 = y[(std::size_t)i + 1];
            // Le code de la maille : un bit par sommet au-dessus du niveau.
            int code = (z00 >= niveau ? 1 : 0) | (z01 >= niveau ? 2 : 0) |
                       (z11 >= niveau ? 4 : 0) | (z10 >= niveau ? 8 : 0);
            if (code == 0 || code == 15) continue;
            // Les quatre points de coupe possibles, un par arete.
            double hautX = interpoler(x0, x1, z00, z01, niveau), hautY = y0;
            double droiteX = x1, droiteY = interpoler(y0, y1, z01, z11, niveau);
            double basX = interpoler(x0, x1, z10, z11, niveau), basY = y1;
            double gaucheX = x0, gaucheY = interpoler(y0, y1, z00, z10, niveau);
            // Un sommet pose exactement sur le niveau fait coincider les
            // deux points de coupe : le segment est de longueur nulle et
            // n'appartient a aucune courbe. On l'ecarte, faute de quoi il
            // ressort comme une courbe a deux points confondus.
            double maille = std::max(std::fabs(x1 - x0), std::fabs(y1 - y0));
            double minuscule = 1e-12 * std::max(maille, 1.0);
            auto ajouter = [&](double ax, double ay, double bx, double by) {
                if (std::fabs(ax - bx) <= minuscule && std::fabs(ay - by) <= minuscule)
                    return;
                segments.push_back({ax, ay, bx, by});
            };
            switch (code) {
                case 1: case 14: ajouter(gaucheX, gaucheY, hautX, hautY); break;
                case 2: case 13: ajouter(hautX, hautY, droiteX, droiteY); break;
                case 3: case 12: ajouter(gaucheX, gaucheY, droiteX, droiteY); break;
                case 4: case 11: ajouter(droiteX, droiteY, basX, basY); break;
                case 6: case 9: ajouter(hautX, hautY, basX, basY); break;
                case 8: case 7: ajouter(gaucheX, gaucheY, basX, basY); break;
                case 5:
                    // Point-selle : on tranche par la moyenne de la maille.
                    if ((z00 + z01 + z11 + z10) / 4 >= niveau) {
                        ajouter(gaucheX, gaucheY, hautX, hautY);
                        ajouter(droiteX, droiteY, basX, basY);
                    } else {
                        ajouter(gaucheX, gaucheY, basX, basY);
                        ajouter(hautX, hautY, droiteX, droiteY);
                    }
                    break;
                case 10:
                    if ((z00 + z01 + z11 + z10) / 4 >= niveau) {
                        ajouter(hautX, hautY, gaucheX, gaucheY);
                        ajouter(basX, basY, droiteX, droiteY);
                    } else {
                        ajouter(hautX, hautY, droiteX, droiteY);
                        ajouter(gaucheX, gaucheY, basX, basY);
                    }
                    break;
                default: break;
            }
        }
    }
    return segments;
}

// Les segments chaines bout a bout : chaque polyligne suit la ligne de
// niveau aussi loin qu'elle va.
std::vector<std::pair<std::vector<double>, std::vector<double>>> chainer(
    std::vector<Segment> segments, double tolerance) {
    std::vector<std::pair<std::vector<double>, std::vector<double>>> courbes;
    std::vector<bool> pris(segments.size(), false);
    auto proche = [tolerance](double ax, double ay, double bx, double by) {
        return std::fabs(ax - bx) <= tolerance && std::fabs(ay - by) <= tolerance;
    };
    for (std::size_t depart = 0; depart < segments.size(); ++depart) {
        if (pris[depart]) continue;
        pris[depart] = true;
        std::vector<double> px = {segments[depart].x1, segments[depart].x2};
        std::vector<double> py = {segments[depart].y1, segments[depart].y2};
        bool avance = true;
        while (avance) {
            avance = false;
            for (std::size_t k = 0; k < segments.size(); ++k) {
                if (pris[k]) continue;
                const Segment& t = segments[k];
                if (proche(px.back(), py.back(), t.x1, t.y1)) {
                    px.push_back(t.x2); py.push_back(t.y2);
                } else if (proche(px.back(), py.back(), t.x2, t.y2)) {
                    px.push_back(t.x1); py.push_back(t.y1);
                } else if (proche(px.front(), py.front(), t.x1, t.y1)) {
                    px.insert(px.begin(), t.x2); py.insert(py.begin(), t.y2);
                } else if (proche(px.front(), py.front(), t.x2, t.y2)) {
                    px.insert(px.begin(), t.x1); py.insert(py.begin(), t.y1);
                } else {
                    continue;
                }
                pris[k] = true;
                avance = true;
            }
        }
        if (px.size() >= 2) courbes.push_back({px, py});
    }
    return courbes;
}

// Les niveaux choisis d'office : MATLAB en prend une dizaine, arrondis.
std::vector<double> niveauxAutomatiques(const Valeur& Z, int combien) {
    double bas = INFINITY, haut = -INFINITY;
    for (double v : Z.re) {
        if (!std::isfinite(v)) continue;
        bas = std::min(bas, v);
        haut = std::max(haut, v);
    }
    if (!std::isfinite(bas) || haut <= bas) return {};
    std::vector<double> niveaux;
    if (combien > 0) {
        for (int k = 1; k <= combien; ++k)
            niveaux.push_back(bas + (haut - bas) * k / (combien + 1.0));
        return niveaux;
    }
    // Sans nombre : les multiples du plus petit pas rond (1, 2 ou 5 fois une
    // puissance de dix) qui fasse au moins le dixième de l'étendue. C'est
    // une lecture des seuls exemples chiffrés : 5 est le premier niveau de
    // hauteurs de 0 à 50 (page contourc), et 0,2:0,2:1,4 ceux de hauteurs de
    // 0,004 à 1,43 (page fcontour).
    const double dixieme = (haut - bas) / 10;
    const double puissance = std::pow(10.0, std::floor(std::log10(dixieme) + 1e-9));
    double pas = 10 * puissance;
    for (double f : {5.0, 2.0, 1.0})
        if (f * puissance >= dixieme * (1 - 1e-9)) pas = f * puissance;
    // Des hauteurs que les doubles ne séparent pas en dix.
    if (pas < pasMinimal(bas, haut)) return {};
    // Diviser par l'inverse d'un pas décimal donne le décimal le plus
    // proche : 0,6 et non 3 * 0,2.
    const double inverse = std::round(1 / pas);
    const double premier = std::floor(bas / pas);
    const int combienDe = (int)(std::ceil(haut / pas) - premier);
    for (int i = 0; i <= combienDe; ++i) {
        const double k = premier + i;
        const double n = pas < 1 ? k / inverse : k * pas;
        if (n > bas && n < haut) niveaux.push_back(n);
    }
    return niveaux;
}

// Les arguments communs a contour, contourf, contour3 et contourc.
void lireArgumentsContour(Interpreteur& it, std::vector<Valeur>& args, const char* nom,
                          std::vector<double>& x, std::vector<double>& y, Valeur& Z,
                          std::vector<double>& niveaux, std::string& style, Paires* paires) {
    (void)it;
    exigerArguments(args, 1, 0, nom);
    // Les nombres, puis un style de trait, puis les paires. ARGS ne garde
    // que les nombres : leur compte dit si les niveaux sont donnés.
    std::size_t k = 0;
    while (k < args.size() && !args[k].estTexte() && !args[k].estChaine()) ++k;
    const std::vector<Valeur> suite(args.begin() + (std::ptrdiff_t)k, args.end());
    args.resize(k);
    exigerArguments(args, 1, 4, nom);
    k = 0;
    if (!suite.empty() && estSpecificationStyle(suite[0].versTexte()))
        style = suite[k++].versTexte();
    for (; k < suite.size(); k += 2) {
        if (!paires)
            erreur("MATLAB:contour:InvalidArgument", "Unexpected argument '" +
                                                         suite[k].versTexte() + "'.");
        prendrePaire(suite, k, *paires);
    }
    k = 0;
    const std::size_t fin = args.size();
    if (fin >= 3 && !args[2].estVide() && args[2].nlignes() > 1) {
        exigerNumerique(args[0], nom);
        exigerNumerique(args[1], nom);
        exigerNumerique(args[2], nom);
        // contour(X,Y,Z) : X et Y sont des vecteurs ou des grilles.
        Z = versDouble(args[2]);
        const Valeur& X = args[0];
        const Valeur& Y = args[1];
        if (X.nlignes() > 1 && X.ncolonnes() > 1)
            for (int j = 0; j < X.ncolonnes(); ++j)
                x.push_back(X.re[(std::size_t)j * X.nlignes()]);
        else
            for (double v : X.re) x.push_back(v);
        if (Y.nlignes() > 1 && Y.ncolonnes() > 1)
            for (int i = 0; i < Y.nlignes(); ++i) y.push_back(Y.re[(std::size_t)i]);
        else
            for (double v : Y.re) y.push_back(v);
        k = 3;
    } else {
        exigerNumerique(args[0], nom);
        Z = versDouble(args[0]);
        for (int j = 0; j < Z.ncolonnes(); ++j) x.push_back(j + 1);
        for (int i = 0; i < Z.nlignes(); ++i) y.push_back(i + 1);
        k = 1;
    }
    if ((int)x.size() != Z.ncolonnes() || (int)y.size() != Z.nlignes())
        erreur("MATLAB:contour:SizeMismatch",
               "X and Y must match the size of Z.");
    // MATLAB veut au moins deux lignes et deux colonnes : une maille ne
    // se decoupe pas autrement. Sans ce controle, « contourf([]) »
    // lisait le premier element d'un vecteur vide et tombait.
    if (Z.nlignes() < 2 || Z.ncolonnes() < 2)
        erreur("MATLAB:contour:ZMustBeAtLeast2x2",
               "Z must be at least a 2x2 matrix.");
    if (k < fin && args[k].estNumerique() && !args[k].estVide()) {
        if (args[k].nelem() == 1) {
            int combien = (int)args[k].scal();
            if (combien < 1) combien = 1;
            niveaux = niveauxAutomatiques(Z, combien);
        } else {
            for (double v : args[k].re) niveaux.push_back(v);
        }
    }
    if (niveaux.empty()) niveaux = niveauxAutomatiques(Z, 0);
    // [v v], c'est le seul niveau v.
    std::sort(niveaux.begin(), niveaux.end());
    niveaux.erase(std::unique(niveaux.begin(), niveaux.end()), niveaux.end());
}

// La matrice de contours de MATLAB : pour chaque courbe, une colonne
// [niveau ; nombre de points] puis les points, en x sur la premiere
// ligne et en y sur la seconde.
using Courbes = std::vector<
    std::pair<double, std::pair<std::vector<double>, std::vector<double>>>>;

Valeur matriceContours(const Courbes& courbes) {
    std::vector<double> ligne1, ligne2;
    for (const auto& c : courbes) {
        ligne1.push_back(c.first);
        ligne2.push_back((double)c.second.first.size());
        for (std::size_t k = 0; k < c.second.first.size(); ++k) {
            ligne1.push_back(c.second.first[k]);
            ligne2.push_back(c.second.second[k]);
        }
    }
    Valeur r = Valeur::matrice(2, (int)ligne1.size());
    for (std::size_t k = 0; k < ligne1.size(); ++k) {
        r.re[(std::size_t)0 + k * 2] = ligne1[k];
        r.re[(std::size_t)1 + k * 2] = ligne2[k];
    }
    return r;
}

// Les lignes de niveau de Z aux NIVEAUX, dans l'ordre des niveaux.
Courbes courbesNiveau(const std::vector<double>& x, const std::vector<double>& y,
                      const Valeur& Z, const std::vector<double>& niveaux) {
    // La tolerance de chainage : bien plus petite qu'une maille.
    const double pasX = x.size() > 1 ? std::fabs(x[1] - x[0]) : 1.0;
    const double pasY = y.size() > 1 ? std::fabs(y[1] - y[0]) : 1.0;
    const double tolerance = 1e-9 * std::max(1.0, std::max(pasX, pasY));
    Courbes courbes;
    for (double niveau : niveaux) {
        auto segments = segmentsNiveau(x, y, Z, niveau);
        if (segments.empty()) continue;
        for (auto& courbe : chainer(segments, tolerance)) courbes.push_back({niveau, courbe});
    }
    return courbes;
}

std::vector<Valeur> tracerContours(Interpreteur& it, std::vector<Valeur>& args,
                                   const char* nom, bool remplir, int nargout) {
    std::vector<double> x, y, niveaux;
    Valeur Z;
    std::string style;
    Paires paires;
    lireArgumentsContour(it, args, nom, x, y, Z, niveaux, style, &paires);
    const bool espace = std::string(nom) == "contour3";
    bool couleurImposee = remplir;
    Serie tete;   // l'objet Contour ; ses autres lignes sont ses membres
    tete.genre = GenreTrace::Ligne;
    tete.sorte = "contour";
    tete.couleur = "#000000";
    tete.epaisseur = 0.5;
    if (!style.empty()) decoderStyle(style, tete);
    for (char c : style)
        if (!couleurDeLettre(c).empty()) couleurImposee = true;
    tete.couleurIndexee = !couleurImposee;
    // Un style qui nomme une couleur (« 'k' ») l'impose à tous les niveaux ;
    // sinon chacun prend la sienne dans la palette ; contourf trace ses
    // lignes en noir sur le fond coloré.
    tete.propres["edgecolor"] = Valeur::texte(couleurImposee ? tete.couleur : "flat");
    tete.propres["facecolor"] = Valeur::texte(remplir ? "flat" : "none");
    tete.propres["xdata"] = Valeur::ligne(x);
    tete.propres["ydata"] = Valeur::ligne(y);
    tete.propres["zdata"] = Z;
    tete.propres["levellist"] = Valeur::ligne(niveaux);
    tete.propres["levellistmode"] = Valeur::texte(args.size() == 2 || args.size() == 4
                                                      ? "manual" : "auto");
    tete.propres["zlocation"] = Valeur::scalaire(0);
    // contour3 pose chaque ligne à sa hauteur.
    if (espace) tete.propres["matlibre_hauteurs"] = Valeur::booleen(true);
    nouveauTrace(it);
    auto axes = axesCourants(it);
    const int identifiant = ajouterSerie(it, tete);
    retracerContour(it, *axes, identifiant);
    if (espace) passerEnEspace(it);
    // « M = contour(...) », « [M,c] = contour(...) ».
    std::vector<Valeur> poignee = finirTrace(it, {identifiant}, paires, 2);
    if (nargout <= 0) return {};
    Valeur C = Valeur::matrice(2, 0);
    for (const auto& s : axes->series)
        if (s.identifiant == identifiant) C = s.propres.at("contourmatrix");
    if (nargout == 1) return {C};
    return {C, poignee[0]};
}

FONCTION(fnContour) {
    INUTILISE
    return tracerContours(it, args, "contour", false, nargout);
}

FONCTION(fnContourf) {
    INUTILISE
    return tracerContours(it, args, "contourf", true, nargout);
}

// « contour3 » dessine les memes lignes, chacune a la hauteur de son
// niveau, en perspective.
FONCTION(fnContour3) {
    INUTILISE
    return tracerContours(it, args, "contour3", false, nargout);
}

// « contourc » calcule sans tracer : il rend la seule matrice C.
FONCTION(fnContourc) {
    INUTILISE
    std::vector<double> x, y, niveaux;
    Valeur Z;
    std::string style;
    lireArgumentsContour(it, args, "contourc", x, y, Z, niveaux, style, nullptr);
    return {matriceContours(courbesNiveau(x, y, Z, niveaux))};
}

// matlibre_lire_trace(entrees) : ce que les tracés écrits en MATLAB
// (errorbar, quiver, stem3...) lisent tous. Rend les données en tête, le
// style de ligne ou '', si 'filled' est donné, et le reste, des paires.
FONCTION(fnLireTrace) {
    INUTILISE
    exigerArguments(args, 1, 2, "matlibre_lire_trace");
    const std::vector<Valeur> entrees(args[0].cellules.begin(), args[0].cellules.end());
    auto texte = [&](std::size_t k) { return entrees[k].estTexte() || entrees[k].estChaine(); };
    // Des mots que la fonction appelante lit elle-même, avec les données.
    std::set<std::string> mots;
    if (args.size() > 1)
        for (const auto& m : args[1].cellules) mots.insert(m.versTexte());
    std::vector<Valeur> donnees, paires;
    std::string style;
    bool rempli = false;
    std::size_t k = 0;
    for (; k < entrees.size(); ++k) {
        if (!texte(k) || mots.count(enMinuscules(entrees[k].versTexte())))
            donnees.push_back(entrees[k]);
        else if (enMinuscules(entrees[k].versTexte()) == "filled")
            rempli = true;
        else if (estSpecificationStyle(entrees[k].versTexte()))
            style = entrees[k].versTexte();
        else
            break;
    }
    for (; k < entrees.size(); k += 2) {
        if (!texte(k) || k + 1 >= entrees.size())
            erreur("MATLAB:hg:InvalidArgument", "Expected property names followed by values.");
        paires.push_back(entrees[k]);
        paires.push_back(entrees[k + 1]);
    }
    return {Valeur::celluleLigne(donnees), Valeur::texte(style), Valeur::booleen(rempli),
            Valeur::celluleLigne(paires)};
}

// matlibre_objet(sorte, style, rempli, paires) : crée dans l'axe courant un
// ErrorBar, un Quiver, un Rectangle, un Histogram2 ou un Stem (de l'espace),
// lui écrit ces propriétés et rend sa poignée.
FONCTION(fnObjetTrace) {
    INUTILISE
    exigerArguments(args, 4, 4, "matlibre_objet");
    Serie s;
    s.sorte = args[0].versTexte();
    if (!estSorteTrace(s.sorte)) erreur("MatLibre:objet:Sorte", "Unknown object '" + s.sorte + "'.");
    s.genre = s.sorte == "rectangle" || s.sorte == "histogram2" ? GenreTrace::Polygone
              : s.sorte == "stem"                               ? GenreTrace::Tige
                                                                : GenreTrace::Ligne;
    s.couleur.clear();
    if (s.genre == GenreTrace::Tige) s.marqueur = "o";
    if (s.sorte == "rectangle") {
        s.couleur = s.modeFaces = "none";
        s.couleurBord = "#000000";
        s.epaisseur = 0.5;
    } else if (s.sorte == "histogram2") {
        // Le bord que la page histogram2 imprime : 0.1294 0.1294 0.1294.
        s.modeFaces = "flat";
        s.modeAretes = "#212121";
        s.epaisseur = 0.5;
    }
    const std::string style = args[1].versTexte();
    if (!style.empty()) decoderStyle(style, s);
    // Une LineSpec avec un marqueur pose celui-ci au départ des flèches, et
    // en retire les pointes (page quiver).
    if (s.sorte == "quiver" && !s.marqueur.empty()) {
        s.propres["showarrowhead"] = Valeur::texte("off");
        if (s.style == "none") s.style = "-";
    }
    if (args[2].versTexte() == "true" || (args[2].nelem() == 1 && args[2].scal() != 0))
        s.couleurFaceMarqueur = "auto";
    Paires paires;
    for (std::size_t k = 0; k + 1 < args[3].cellules.size(); k += 2) {
        paires.push_back({args[3].cellules[k].versTexte(), args[3].cellules[k + 1]});
        // Une couleur donnée ne prend pas de rang dans l'ordre des couleurs.
        if (enMinuscules(paires.back().first) == "color" && s.couleur.empty())
            s.couleur = "#000000";
    }
    // Rectangle : « adds the rectangle », l'axe garde le reste.
    if (s.sorte != "rectangle") nouveauTrace(it);
    else retracerObjet(s);
    const int identifiant = ajouterSerie(it, s);
    std::vector<Valeur> r = finirTrace(it, {identifiant}, paires, 1);
    for (const auto& faite : axesCourants(it)->series)
        if (faite.identifiant == identifiant && !faite.z.empty()) {
            passerEnEspace(it);
            break;
        }
    return r;
}

// matlibre_sorte(H, sorte, nom, valeur, ...) : un tracé fait par PLOT ou
// PATCH devient l'objet de cette sorte, avec ces propriétés en lecture.
FONCTION(fnSorteTrace) {
    INUTILISE
    exigerArguments(args, 2, 0, "matlibre_sorte");
    auto a = axesDeLaPoignee(it, args[0]);
    const std::string sorte = args[1].versTexte();
    if (!estSorteTrace(sorte)) erreur("MatLibre:objet:Sorte", "Unknown object '" + sorte + "'.");
    const int identifiant = (int)args[0].champ("NumeroSerie").scal();
    for (auto& s : a->series) {
        if (s.identifiant != identifiant) continue;
        s.sorte = sorte;
        for (std::size_t k = 2; k + 1 < args.size(); k += 2)
            s.propres[enMinuscules(args[k].versTexte())] = args[k + 1];
        return {poigneeTrace((int)args[0].champ("NumeroFigure").scal(), *a, identifiant)};
    }
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

FONCTION(fnFigure) {
    INUTILISE
    int numero = 0;
    std::size_t premierCouple = 0;
    if (!args.empty() && args[0].estNumerique() && !args[0].estVide()) {
        numero = (int)args[0].scal();
        premierCouple = 1;
    } else if (!args.empty() && estPoigneeFigure(args[0])) {
        // « f = gcf; ... figure(f) » ramène la figure f, comme dans MATLAB
        // (l'objet était refusé comme une paire nom-valeur).
        numero = (int)args[0].champ("NumeroFigure").scal();
        premierCouple = 1;
    }
    if (numero == 0) {
        numero = 1;
        while (it.figures.count(numero)) ++numero;
    }
    // Une figure neuve n'a pas d'axe (« figure; get(gcf,'Children') » est
    // vide dans MATLAB) : le premier tracé, gca, axes ou hold le crée.
    if (!it.figures.count(numero)) {
        auto f = std::make_shared<Figure>();
        f->numero = numero;
        it.figures[numero] = f;
    }
    it.figureCourante = numero;
    // Les couples nom-valeur etaient lus puis jetes : « figure('Position',
    // [0 0 1200 400]) » rendait une toile de huit cents pixels sur six
    // cents, sans rien dire. Ils sont desormais appliques, et un nom que
    // la figure ne porte pas est refuse plutot qu'ignore.
    auto& fig = *it.figures[numero];
    for (std::size_t k = premierCouple; k < args.size(); k += 2) {
        // un nom en chaîne vaut un nom en char : c'est ainsi qu'arrive
        // « figure(Position=[...]) »
        if (!args[k].estTexte() && !args[k].estChaine())
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid parameter/value pair arguments.");
        std::string nom = args[k].versTexte();
        for (auto& c : nom) c = (char)std::tolower((unsigned char)c);
        if (k + 1 >= args.size())
            erreur("MATLAB:hg:PairedArgs",
                   "Value missing for property '" + nom + "'.");
        const Valeur& v = args[k + 1];
        if (nom == "position" || nom == "outerposition") {
            if (v.re.size() != 4)
                erreur("MATLAB:hg:shaped_arrays", "Position must have four elements.");
            double largeur = v.re[2], hauteur = v.re[3];
            if (!(largeur > 0) || !(hauteur > 0))
                erreur("MATLAB:hg:shaped_arrays",
                       "Position must have positive width and height.");
            placerFigure(fig, {v.re[0], v.re[1], largeur, hauteur});
        } else if (nom == "units") {
            std::string unite = v.versTexte();
            for (auto& c : unite) c = (char)std::tolower((unsigned char)c);
            if (unite != "pixels")
                erreur("MATLAB:hg:InvalidProperty",
                       "MatLibre measures figures in pixels only: unit '" +
                           v.versTexte() + "' would have no effect.");
        } else {
            // Name, Color, NumberTitle, Visible, Tag… : la règle de
            // « f.Nom = valeur », qui refuse un nom inconnu.
            ecrireProprieteFigure(it, numero, args[k].versTexte(), v);
        }
    }
    // Un objet figure, comme MATLAB depuis R2014b : « f.Name = ... »,
    // « f.Number » ; « double(f) » rend encore le numéro.
    if (nargout > 0) return {poigneeFigureCourante(it)};
    return {};
}

FONCTION(fnClf) {
    INUTILISE
    // clf retire tous les enfants de la figure, ses axes compris : la
    // figure reste sans axe jusqu'au tracé suivant (page clf de MathWorks).
    auto f = figureCourante(it);
    for (const auto& a : tousLesCadres(*f)) prevenirSuppression(it, f->numero, a);
    f->axes.clear();
    f->mosaiques.clear();
    f->titresCommuns.clear();
    f->axeCourant = 0;
    // « clf reset » rend aussi à la figure ses réglages par défaut, sauf sa
    // place et son unité.
    if (!args.empty() && enMinuscules(args.back().versTexte()) == "reset") {
        const Figure neuve;
        f->donneesUtilisateur = neuve.donneesUtilisateur;
        f->nom = neuve.nom;
        f->palette = neuve.palette;
        f->ordreCouleurs = neuve.ordreCouleurs;
        f->couleur = neuve.couleur;
        f->titreNumero = neuve.titreNumero;
        f->etiquette = neuve.etiquette;
        f->outilSouris = neuve.outilSouris;
        f->suiteTrace = neuve.suiteTrace;
        f->sansMenu = neuve.sansMenu;
        f->sansOutils = neuve.sansOutils;
    }
    return {};
}

int numeroDeFigure(const Valeur& v);

// La liste des figures ouvertes. ISHANDLE en a besoin pour dire si un
// numero designe encore quelque chose, et rien d'autre ne l'expose.
FONCTION(fnFiguresOuvertes) {
    INUTILISE
    std::vector<double> numeros;
    for (const auto& f : it.figures)
        if (f.second) numeros.push_back((double)f.first);
    return {Valeur::ligne(numeros)};
}

FONCTION(fnClose) {
    INUTILISE
    if (args.empty()) {
        it.figures.erase(it.figureCourante);
        it.figureCourante = figureSuivante(it);
        return {};
    }
    if ((args[0].estTexte() || args[0].estChaine()) && args[0].versTexte() == "all") {
        it.figures.clear();
        it.figureCourante = 0;
        return {};
    }
    it.figures.erase(numeroDeFigure(args[0]));
    if (!it.figures.count(it.figureCourante))
        it.figureCourante = figureSuivante(it);
    return {};
}

// « close(gcf) » est l'ecriture la plus courante, et GCF rend une poignee,
// non un numero. Lire le numero dans la poignee evite d'avoir a ecrire
// « close(get(gcf,'Number')) », que personne n'ecrit.
int numeroDeFigure(const Valeur& v) {
    if (v.classe == Classe::Objet && v.aChamp("NumeroFigure"))
        return (int)v.champ("NumeroFigure", 0).scal();
    return (int)v.scal();
}

std::vector<Valeur> fnAxes(Interpreteur& it, Arguments args, int nargout);

// Les propriétés données par paires à AXES ou SUBPLOT, à partir du rang K,
// posées sur l'axe POIGNEE ; Parent, déjà lu, est sauté.
void poserProprietesAxe(Interpreteur& it, const Valeur& poignee, Arguments args,
                        std::size_t debut) {
    for (std::size_t k = debut; k + 1 < args.size(); k += 2) {
        const std::string nom = enMinuscules(args[k].versTexte());
        if (nom == "parent") continue;
        // Des propriétés d'un axe que MatLibre n'a pas : un programme
        // qui les donne tourne, sans leur effet.
        // La liste est celle de la page Axes Properties : une propriété gérée
        // qui s'y trouve prend effet quand même.
        static const std::set<std::string> sansEffet = {
            "fontname", "fontweight", "fontsize", "fontsizemode", "fontangle",
            "labelfontsizemultiplier", "titlefontsizemultiplier", "titlefontweight",
            "subtitlefontweight", "fontunits", "xtick", "ytick", "ztick", "xtickmode",
            "ytickmode", "ztickmode", "xticklabel", "yticklabel", "zticklabel",
            "xticklabelmode", "yticklabelmode", "zticklabelmode", "ticklabelinterpreter",
            "xticklabelrotation", "yticklabelrotation", "zticklabelrotation",
            "xticklabelrotationmode", "yticklabelrotationmode", "zticklabelrotationmode",
            "xminortick", "yminortick", "zminortick", "tickdir", "tickdirmode", "ticklength",
            "xlimmode", "ylimmode", "zlimmode", "xlimitmethod", "ylimitmethod",
            "zlimitmethod", "xaxislocation", "yaxislocation", "xcolor", "ycolor", "zcolor",
            "xcolormode", "ycolormode", "zcolormode", "xdir", "ydir", "zdir", "xscale",
            "yscale", "zscale", "xgrid", "ygrid", "zgrid", "layer", "gridlinestyle",
            "gridlinewidth", "gridlinewidthmode", "gridcolor", "gridcolormode", "gridalpha",
            "gridalphamode", "xminorgrid", "yminorgrid", "zminorgrid", "minorgridlinestyle",
            "minorgridlinewidth", "minorgridlinewidthmode", "minorgridcolor",
            "minorgridcolormode", "minorgridalpha", "minorgridalphamode",
            "titlehorizontalalignment", "colororder", "linestyleorder",
            "linestylecyclingmethod", "nextseriesindex", "sortmethod",
            "colororderindex", "linestyleorderindex", "colorscale", "climmode", "alphamap",
            "alphascale", "alim", "alimmode", "color", "linewidth", "box", "boxstyle",
            "clipping", "clippingstyle", "ambientlightcolor", "innerposition",
            "positionconstraint", "dataaspectratio", "dataaspectratiomode",
            "plotboxaspectratio", "plotboxaspectratiomode", "layout", "projection",
            "cameraposition", "camerapositionmode", "cameratarget", "cameratargetmode",
            "cameraupvector", "cameraupvectormode", "cameraviewangle", "cameraviewanglemode",
            "interactionoptions", "toolbar", "toolbarlocation", "toolbarlocationmode",
            "interactions", "visible", "contextmenu", "selected", "selectionhighlight",
            "buttondownfcn", "createfcn", "deletefcn", "interruptible", "busyaction",
            "pickableparts", "hittest", "handlevisibility", "tag", "activepositionproperty",
            "uicontextmenu", "fontsmoothing"};
        try {
            it.ecrireProprieteObjet(poignee, args[k].versTexte(), args[k + 1]);
        } catch (const ErreurMatlab& e) {
            if (e.identifiant != "MATLAB:hg:InvalidProperty" || !sansEffet.count(nom)) throw;
        }
    }
}

// Pose l'axe A dans la figure, au-dessus des autres, avec les propriétés
// données par paires ; un axe mal décrit n'existe pas.
void poserAxe(Interpreteur& it, const std::shared_ptr<Figure>& f, const std::shared_ptr<Axes>& a,
              Arguments args, std::size_t debut) {
    const int courantAvant = f->axeCourant;
    f->axes.push_back(a);
    f->axeCourant = (int)f->axes.size() - 1;
    try {
        poserProprietesAxe(it, poigneeAxesCourants(it), args, debut);
    } catch (...) {
        f->axes.erase(std::remove(f->axes.begin(), f->axes.end(), a), f->axes.end());
        f->axeCourant = courantAvant;
        throw;
    }
}

// Le parent donné par paires à partir du rang DEBUT devient courant ; rend
// le conteneur, zéro pour la figure. MOSAIQUE reçoit la disposition en tuiles,
// quand c'est elle.
int parentDemande(Interpreteur& it, Arguments args, std::size_t debut,
                  int* mosaique = nullptr) {
    int conteneur = 0;
    for (std::size_t k = debut; k + 1 < args.size(); k += 2)
        if (enMinuscules(args[k].versTexte()) == "parent") {
            const Valeur& p = args[k + 1];
            if (p.classe == Classe::Objet && !p.aChamp("NumeroFigure")) continue;
            it.figureCourante = conteneurDonne(it, p, conteneur, mosaique)->numero;
        }
    return conteneur;
}

// Vrai si la case NEUF recouvre l'axe A, que sa disposition en tuiles place.
bool couvreTuile(const Figure& f, const Axes& a, const Axes& neuf) {
    if (a.conteneur != neuf.conteneur) return false;
    double b[4], contour[4];
    placeDemandee(neuf, b, contour);
    const PlaceAxe place = placeAxe(f, a);
    const double *p = place.boite, marge = 1e-6;
    return p[0] < b[0] + b[2] - marge && b[0] < p[0] + p[2] - marge &&
           p[1] < b[1] + b[3] - marge && b[1] < p[1] + p[3] - marge;
}

// « subplot » : l'axe d'une case d'un découpage de la figure.
//
//   subplot(m,n,p), subplot(mnp)     la case P, ou celles de P à la fois
//   subplot(m,n,p,'replace')         un axe neuf, même s'il y en a un là
//   subplot(m,n,p,'align')           le comportement d'office
//   subplot(m,n,p,ax)                y met l'axe AX
//   subplot('Position',[g b l h])    un axe à l'endroit qu'on veut
//   subplot(...,Nom,Valeur,...)      règle l'axe
//   subplot(ax)                      rend courant l'axe AX
FONCTION(fnSubplot) {
    if (args.empty()) erreur("MATLAB:minrhs", "Not enough input arguments.");
    if (args.size() == 1 && estPoigneeAxes(args[0])) return fnAxes(it, args, nargout);
    auto cible = std::make_shared<Axes>();
    std::size_t k = 0;
    if (args[0].estTexte() || args[0].estChaine()) {
        if (enMinuscules(args[0].versTexte()) != "position" || args.size() < 2)
            erreur("MATLAB:subplot:InvalidSyntax",
                   "Specify the grid and the position, or 'Position' and a four-element vector.");
        const std::vector<double>& p = args[1].re;
        if (!args[1].estNumerique() || p.size() != 4)
            erreur("MATLAB:hg:shaped_arrays", "Position must have four elements.");
        cible->positionManuelle = cible->boiteImposee = true;
        cible->posGauche = p[0];
        cible->posBas = p[1];
        cible->posLargeur = p[2];
        cible->posHauteur = p[3];
        k = 2;
    } else {
        int lignes, colonnes;
        std::vector<int> cases;
        if (args.size() >= 3 && args[1].estNumerique()) {
            lignes = (int)args[0].scal();
            colonnes = (int)args[1].scal();
            for (double v : args[2].re) cases.push_back((int)v);
            k = 3;
        } else {
            const int code = (int)args[0].scal();
            lignes = code / 100;
            colonnes = (code / 10) % 10;
            cases.push_back(code % 10);
            k = 1;
        }
        if (lignes < 1 || colonnes < 1)
            erreur("MATLAB:subplot:InvalidGridSpec",
                   "The number of rows and columns must be positive integers.");
        if (cases.empty()) erreur("MATLAB:minrhs", "Not enough input arguments.");
        std::sort(cases.begin(), cases.end());
        if (cases.front() < 1 || cases.back() > lignes * colonnes)
            erreur("MATLAB:subplot:SubplotIndexTooLarge",
                   "Index exceeds number of subplots.");
        cible->rangee = lignes;
        cible->colonne = colonnes;
        cible->position = cases.front();
        cible->positionFin = cases.back();
    }
    bool remplacer = false;
    Valeur deplace;
    if (k < args.size() && estPoigneeAxes(args[k])) {
        deplace = args[k++];
    } else if (k < args.size() && (args[k].estTexte() || args[k].estChaine())) {
        const std::string mode = enMinuscules(args[k].versTexte());
        remplacer = mode == "replace";
        if (remplacer || mode == "align") ++k;
    }
    if ((args.size() - k) % 2)
        erreur("MATLAB:subplot:InvalidSyntax",
               "Name and value arguments must come in pairs.");
    std::shared_ptr<Axes> pose;   // l'axe qu'on déplace
    if (deplace.nelem() == 1 && deplace.classe == Classe::Objet) {
        pose = axesDeLaPoignee(it, deplace);
        if (pose->application)
            erreur("MATLAB:subplot:InvalidAxes", "A UIAxes object cannot become a subplot.");
        it.figureCourante = (int)deplace.champ("NumeroFigure").scal();
        cible->conteneur = pose->conteneur;
    } else {
        cible->conteneur = parentDemande(it, args, k);
    }

    auto f = figureCourante(it);
    // « If axes exist in the specified position, then this command makes the
    // axes the current axes » (page subplot). Le découpage compte :
    // « subplot(2,1,1) » n'atterrit pas dans la première case d'un découpage
    // en quatre.
    if (!remplacer && !pose)
        for (std::size_t q = f->axes.size(); q-- > 0;)
            if (f->axes[q] && !f->axes[q]->application && memePlace(*f->axes[q], *cible)) {
                f->axeCourant = (int)q;
                const Valeur poignee = poigneeAxesCourants(it);
                poserProprietesAxe(it, poignee, args, k);
                return nargout > 0 ? std::vector<Valeur>{poignee} : std::vector<Valeur>{};
            }
    // « The subplot function deletes existing axes that overlap new axes » :
    // un découpage en deux remplace ainsi celui en quatre qu'il chevauche.
    std::vector<std::shared_ptr<Axes>> partent;
    for (const auto& autre : f->axes) {
        if (!autre || autre == pose || autre->application) continue;
        if (autre->mosaique ? couvreTuile(*f, *autre, *cible) : axesSeRecouvrent(*autre, *cible))
            partent.push_back(autre);
    }
    for (const auto& autre : partent) prevenirSuppression(it, f->numero, autre);
    f->axes.erase(std::remove_if(f->axes.begin(), f->axes.end(),
                                 [&](const std::shared_ptr<Axes>& a) {
                                     return a == pose ||
                                            std::count(partent.begin(), partent.end(), a);
                                 }),
                  f->axes.end());
    f->axeCourant = 0;
    if (pose) {
        pose->rangee = cible->rangee;
        pose->colonne = cible->colonne;
        pose->position = cible->position;
        pose->positionFin = cible->positionFin;
        pose->positionManuelle = cible->positionManuelle;
        pose->boiteImposee = cible->boiteImposee;
        pose->posGauche = cible->posGauche;
        pose->posBas = cible->posBas;
        pose->posLargeur = cible->posLargeur;
        pose->posHauteur = cible->posHauteur;
        pose->mosaique = 0;   // il quitte sa disposition en tuiles
        f->axes.push_back(pose);
        f->axeCourant = (int)f->axes.size() - 1;
        poserProprietesAxe(it, poigneeAxesCourants(it), args, k);
    } else {
        cible->identifiant = f->prochainIdentifiant++;
        cible->ordreCouleurs = f->ordreCouleurs;
        poserAxe(it, f, cible, args, k);
    }
    return nargout > 0 ? std::vector<Valeur>{poigneeAxesCourants(it)}
                       : std::vector<Valeur>{};
}

// « axes » : creer un axe, ou en designer un.
//
//   axes                         un axe neuf, occupant toute la figure
//   axes('Position',[g b l h])   un axe dont la boite est a l'endroit donne
//   axes(parent,...)             dans une figure, un panneau, un onglet, ou
//                                la première tuile d'une disposition
//   axes(h)                      rend courant l'axe de la poignee h
//
// La position est celle de MATLAB : gauche, bas, largeur, hauteur, en
// fractions du parent, l'origine en bas a gauche.
std::vector<Valeur> fnAxes(Interpreteur& it, Arguments args, int nargout) {
    if (!args.empty() && args[0].classe == Classe::Objet &&
        (!args[0].aChamp("NumeroAxe") || args[0].champ("NumeroAxe", 0).scal() == 0 ||
         estPoigneeMosaique(args[0]))) {
        const Valeur parent = args[0];
        std::vector<Valeur> suite(args.begin() + 1, args.end());
        suite.push_back(Valeur::texte("Parent"));
        suite.push_back(parent);
        return fnAxes(it, suite, nargout);
    }
    if (!args.empty() && args[0].classe == Classe::Objet) {
        const Valeur& p = args[0];
        int numero = (int)p.champ("NumeroFigure", 0).scal();
        int identifiant = (int)p.champ("NumeroAxe", 0).scal();
        auto trouve = it.figures.find(numero);
        if (trouve == it.figures.end() || !trouve->second)
            erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
        auto& liste = trouve->second->axes;
        for (std::size_t k = 0; k < liste.size(); ++k)
            if (liste[k] && liste[k]->identifiant == identifiant) {
                it.figureCourante = numero;
                // Il passe devant les autres, premier de Children.
                std::rotate(liste.begin() + (std::ptrdiff_t)k,
                            liste.begin() + (std::ptrdiff_t)k + 1, liste.end());
                trouve->second->axeCourant = (int)liste.size() - 1;
                return nargout > 0 ? std::vector<Valeur>{poigneeAxesCourants(it)}
                                   : std::vector<Valeur>{};
            }
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    }
    int mosaique = 0;
    const int conteneur = parentDemande(it, args, 0, &mosaique);
    auto f = figureCourante(it);
    auto a = std::make_shared<Axes>();
    a->mosaique = mosaique;
    a->identifiant = f->prochainIdentifiant++;
    a->ordreCouleurs = f->ordreCouleurs;
    a->conteneur = conteneur;
    // L'axe se pose par-dessus ceux qu'il recouvre et les laisse : c'est
    // SUBPLOT qui les supprime, non AXES.
    poserAxe(it, f, a, args, 0);
    const Valeur p = poigneeAxesCourants(it);
    if (mosaique) annoncerGrilles(it, f->numero);
    return nargout > 0 ? std::vector<Valeur>{p} : std::vector<Valeur>{};
}

// title, subtitle, xlabel, ylabel, zlabel : TITLE(TEXTE), TITLE(CIBLE,TEXTE),
// TITLE(TEXTE,SOUS-TITRE), et les propriétés du texte par paires, qui valent
// aussi pour le sous-titre. La cible est un axe ou une disposition en tuiles.
// Rend la poignée du texte : « z = title(...) ; set(z,...) », et celle du
// sous-titre.
std::vector<Valeur> texteAxe(Interpreteur& it, Arguments args, int nargout,
                             const std::string& cible) {
    std::size_t k = 0;
    std::shared_ptr<Axes> a;
    if (!args.empty() && cible != "zlabel" && estPoigneeMosaique(args[0])) {
        a = mosaiqueDesignee(it, args[0]);
        k = 1;
    } else {
        a = axeVise(it, args);
        if (!args.empty() && estPoigneeAxes(args[0])) k = 1;
    }
    if (k >= args.size())
        erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    const bool droite = cible == "ylabel" && coteVise(*a, k == 1 ? &args[0] : nullptr) == 1;
    std::vector<std::string> textes{droite ? "ylabeldroite" : cible};
    auto poser = [&](const std::string& ou, const Valeur& v) {
        bool enLignes = false;
        const std::string texte = texteEnLignes(v, enLignes);
        chaineTexteAxe(*a, ou) = texte;
        a->enLignes[ou] = enLignes;
    };
    poser(textes[0], args[k++]);
    // « title(titletext,subtitletext) » : un texte de trop pour des paires.
    if (cible == "title" && k < args.size() && (args.size() - k) % 2) {
        textes.push_back("subtitle");
        poser("subtitle", args[k++]);
    } else if (cible == "title" && nargout > 1) {
        textes.push_back("subtitle");
    }
    if (nargout <= 0 && k + 1 >= args.size()) return {};
    std::vector<Valeur> poignees;
    for (const std::string& ou : textes) poignees.push_back(poigneeTexteDe(it, *a, ou));
    for (; k + 1 < args.size(); k += 2)
        for (const Valeur& p : poignees)
            crochetEcrirePropriete(it, p, args[k].versTexte(), args[k + 1]);
    if (nargout <= 0) return {};
    return poignees;
}

FONCTION(fnXlabel) { return texteAxe(it, args, nargout, "xlabel"); }
FONCTION(fnYlabel) { return texteAxe(it, args, nargout, "ylabel"); }
FONCTION(fnZlabel) { return texteAxe(it, args, nargout, "zlabel"); }
FONCTION(fnTitle) { return texteAxe(it, args, nargout, "title"); }
FONCTION(fnSubtitle) { return texteAxe(it, args, nargout, "subtitle"); }

// Les axes que désigne une poignée graphique : celle d'un axe, ou d'une
// courbe (son axe). Nul si la valeur n'est pas une poignée graphique.

// Les positions qu'accepte « legend(...,'Location',L) ».
bool positionLegendeConnue(const std::string& p) {
    static const std::set<std::string> connues = {
        "north", "south", "east", "west", "northeast", "northwest", "southeast", "southwest",
        "northoutside", "southoutside", "eastoutside", "westoutside", "northeastoutside",
        "northwestoutside", "southeastoutside", "southwestoutside", "best", "bestoutside",
        "layout", "none"};
    return connues.count(p) > 0;
}

// legend(étiquettes...), legend(h, ...), legend(ax, ...), suivies de
// propriétés — 'Location', 'Orientation', 'Box' et celles, sans effet sur
// le rendu, que les scripts posent couramment. Les commandes 'off',
// 'show', 'hide', 'toggle', 'boxoff' et 'boxon'.
FONCTION(fnLegend) {
    INUTILISE
    // « legend(p, ...) » : l'axe des courbes données, même dans une autre
    // figure, sans passer par gca.
    auto a = !args.empty() && args[0].classe == Classe::Objet && args[0].aChamp("NumeroSerie")
                 ? axesDeLaPoignee(it, args[0])
                 : axeVise(it, args);
    std::size_t k = 0;
    std::vector<int> designees;
    if (k < args.size() && args[k].classe == Classe::Objet && args[k].aChamp("NumeroFigure")) {
        if (estPoigneeAxes(args[k])) {
            a = axesDeLaPoignee(it, args[k]);
        } else if (args[k].aChamp("NumeroSerie")) {
            a = axesDeLaPoignee(it, args[k]);
            for (std::size_t e = 0; e < std::max<std::size_t>(args[k].nelem(), 1); ++e)
                designees.push_back((int)args[k].champ("NumeroSerie", e).scal());
        }
        ++k;
    }
    if (k + 1 == args.size() && (args[k].estTexte() || args[k].estChaine())) {
        std::string commande = enMinuscules(args[k].versTexte());
        if (commande == "off" || commande == "hide") {
            a->legendeVisible = false;
            return {};
        }
        if (commande == "show" || commande == "toggle") {
            a->legendeVisible = commande == "show" ? true : !a->legendeVisible;
            if (nargout > 0) return {poigneeTexteDe(it, *a, "legend")};
            return {};
        }
        if (commande == "boxoff" || commande == "boxon") {
            a->boiteLegende = commande == "boxon";
            a->legendeVisible = true;
            return {};
        }
    }
    static const std::set<std::string> proprietes = {
        "location", "orientation", "box", "fontsize", "textcolor", "color", "edgecolor",
        "interpreter", "autoupdate", "numcolumns", "title", "fontname", "fontweight",
        "fontangle", "linewidth", "visible", "position", "units", "direction", "itemhitfcn",
        "contextmenu", "iconcolumnwidth", "string"};
    std::vector<std::string> etiquettes;
    bool etiquettesDonnees = false;
    for (; k < args.size(); ++k) {
        const Valeur& arg = args[k];
        if ((arg.estTexte() || (arg.estChaine() && arg.nelem() == 1)) && k + 1 < args.size() &&
            proprietes.count(enMinuscules(arg.versTexte())))
            break;
        if (arg.classe == Classe::Cellule) {
            for (const auto& c : arg.cellules) etiquettes.push_back(c.versTexte());
            etiquettesDonnees = true;
        } else if (arg.estChaine()) {
            for (const auto& c : arg.chaines) etiquettes.push_back(c);
            etiquettesDonnees = true;
        } else if (arg.estTexte()) {
            // Un tableau de caractères à plusieurs lignes : une étiquette par ligne.
            if (arg.nlignes() > 1) {
                int l = arg.nlignes(), c = arg.ncolonnes();
                for (int i = 0; i < l; ++i) {
                    std::string ligne;
                    for (int j = 0; j < c; ++j)
                        ligne += (char)(int)arg.re[(std::size_t)i + (std::size_t)j * l];
                    while (!ligne.empty() && ligne.back() == ' ') ligne.pop_back();
                    etiquettes.push_back(ligne);
                }
            } else {
                etiquettes.push_back(arg.versTexte());
            }
            etiquettesDonnees = true;
        } else {
            erreur("MATLAB:legend:InvalidInput",
                   "Labels must be character vectors, a cell array, or a string "
                   "array.");
        }
    }
    for (; k + 1 < args.size(); k += 2) {
        std::string nom = enMinuscules(args[k].versTexte());
        const Valeur& valeur = args[k + 1];
        if (nom == "location") {
            std::string position = enMinuscules(valeur.versTexte());
            if (!positionLegendeConnue(position))
                erreur("MATLAB:legend:InvalidLocation",
                       "'" + valeur.versTexte() + "' is not a valid legend location.");
            a->positionLegende = position == "none" || (position == "layout" && !a->mosaique)
                                     ? "northeast" : position;
        } else if (nom == "orientation") {
            a->legendeHorizontale = enMinuscules(valeur.versTexte()) == "horizontal";
        } else if (nom == "box") {
            a->boiteLegende = enMinuscules(valeur.versTexte()) != "off";
        } else if (nom == "visible") {
            a->legendeVisible = enMinuscules(valeur.versTexte()) != "off";
        } else if (nom == "interpreter") {
            a->interpretes["legend"] = interpreteValide(valeur);
        } else if (nom == "string") {
            etiquettes.clear();
            if (valeur.classe == Classe::Cellule)
                for (const auto& c : valeur.cellules) etiquettes.push_back(c.versTexte());
            else
                etiquettes.push_back(valeur.versTexte());
            etiquettesDonnees = true;
        } else if (!proprietes.count(nom)) {
            erreur("MATLAB:legend:UnknownParameter",
                   "Unrecognized legend property '" + args[k].versTexte() + "'.");
        }
    }
    if (etiquettesDonnees || !designees.empty()) a->legende = etiquettes;
    a->seriesLegende = designees;
    a->legendeVisible = true;
    // MATLAB rend la poignee de la legende : « l = legend(...) » sert a
    // la deplacer ou a la masquer ensuite.
    if (nargout > 0) return {poigneeTexteDe(it, *a, "legend")};
    return {};
}

FONCTION(fnGrid) {
    INUTILISE
    auto a = axesCourants(it);
    if (args.empty()) {
        a->grille = !a->grille;
        return {};
    }
    std::string s = args[0].versTexte();
    a->grille = (s != "off");
    return {};
}

// « ishold » : l'etat de « hold », pour qu'une fonction qui trace par
// dessus puisse le rendre comme elle l'a trouve. Sans figure, MATLAB en
// crée une et rend faux (page ishold) ; il ne crée pas d'axe pour autant.
FONCTION(fnIshold) {
    INUTILISE
    // Un axeCourant hors bornes (après delete d'un axe) revient au premier,
    // comme le fait axesCourants : c'est l'axe que le tracé suivant vise.
    auto f = figureCourante(it);
    if (f->axes.empty()) return {Valeur::booleen(false)};
    if (f->axeCourant < 0 || f->axeCourant >= (int)f->axes.size()) f->axeCourant = 0;
    const auto& a = f->axes[(std::size_t)f->axeCourant];
    return {Valeur::booleen(a && a->tenir)};
}

FONCTION(fnHold) {
    INUTILISE
    auto a = axesCourants(it);
    const std::string s = args.empty() ? std::string() : args[0].versTexte();
    a->tenir = s == "on" || (s != "off" && !a->tenir);
    // « hold » pose NextPlot : 'add' ou 'replace' pour l'axe, 'add' pour la
    // figure (page hold). Une fonction de toolbox/ qui tient l'axe le temps
    // de son tracé rend, elle, celui qu'elle a trouvé.
    if (it.racineToolbox().empty() || it.fichierExecute().rfind(it.racineToolbox(), 0) != 0) {
        if (!a->tenir) a->suiteTrace = "replace";
        figureCourante(it)->suiteTrace = "add";
    }
    return {};
}

// Bornes qu'on verrait a l'ecran : celles qu'on a fixees, sinon celles des
// donnees. C'est ce que rend « v = axis », et ce que fige « axis manual ».
static void bornesAffichees(const Axes& a, double& xmin, double& xmax, double& ymin,
                            double& ymax) {
    limitesAxe(a, xmin, xmax, ymin, ymax);
}

FONCTION(fnAxis) {
    INUTILISE
    auto a = axesCourants(it);
    // « v = axis » rend [xmin xmax ymin ymax], comme sous MATLAB.
    // En perspective, six bornes : [xmin xmax ymin ymax zmin zmax].
    auto rendreBornes = [&]() -> std::vector<Valeur> {
        double xmin, xmax, ymin, ymax;
        bornesAffichees(*a, xmin, xmax, ymin, ymax);
        std::vector<double> v = {xmin, xmax, ymin, ymax};
        if (vueEspace(*a)) {
            double zmin, zmax;
            limitesAxeZ(*a, zmin, zmax);
            v.push_back(zmin);
            v.push_back(zmax);
        }
        return {Valeur::ligne(v)};
    };
    if (args.empty()) return nargout > 0 ? rendreBornes() : std::vector<Valeur>{};
    // axis(false), axis(0) cachent l'axe, axis(true), axis(1) le montrent
    // (page axis, R2024a).
    if (args[0].estScalaire() && (args[0].classe == Classe::Logique || args[0].estNumerique()) &&
        (args[0].scal() == 0 || args[0].scal() == 1)) {
        a->axesVisibles = args[0].scal() != 0;
        return nargout > 0 ? rendreBornes() : std::vector<Valeur>{};
    }
    if (args[0].estTexte() || args[0].estChaine()) {
        std::string s = args[0].versTexte();
        for (auto& c : s) c = (char)std::tolower((unsigned char)c);
        if (s == "auto") {
            a->limitesManuellesX = false;
            a->limitesManuellesY = false;
            a->limitesManuellesZ = false;
        } else if (s == "manual" || s == "tight" || s == "image") {
            // En perspective, la troisième dimension suit.
            if (vueEspace(*a) && s != "image") {
                double zmin = INFINITY, zmax = -INFINITY;
                if (s == "manual") {
                    limitesAxeZ(*a, zmin, zmax);
                } else {
                    for (const auto& serie : a->series)
                        if (serieEspace(serie) && serie.genre != GenreTrace::Texte)
                            for (double v : serie.z)
                                if (std::isfinite(v)) {
                                    zmin = std::min(zmin, v);
                                    zmax = std::max(zmax, v);
                                }
                }
                if (std::isfinite(zmin) && zmax > zmin) {
                    a->zmin = zmin;
                    a->zmax = zmax;
                    a->limitesManuellesZ = true;
                }
            }
            // « tight » serre sur les donnees et fige ; « manual » fige ce
            // qui est affiche ; « image » y ajoute des echelles egales.
            double xmin, xmax, ymin, ymax;
            if (s == "manual") bornesAffichees(*a, xmin, xmax, ymin, ymax);
            else etendueDonnees(*a, xmin, xmax, ymin, ymax);
            a->xmin = xmin;
            a->xmax = xmax;
            a->ymin = ymin;
            a->ymax = ymax;
            a->limitesManuellesX = true;
            a->limitesManuellesY = true;
            if (s == "image") a->proportions = Axes::Proportions::Egales;
        } else if (s == "equal") {
            a->proportions = Axes::Proportions::Egales;
        } else if (s == "square") {
            a->proportions = Axes::Proportions::Carre;
        } else if (s == "normal") {
            a->proportions = Axes::Proportions::Auto;
        } else if (s == "xy") {
            a->yInverse = false;
        } else if (s == "ij") {
            // MATLAB : « axis ij » met l'origine en haut a gauche, comme
            // les lignes et colonnes d'une matrice.
            a->yInverse = true;
        } else if (s == "off") {
            a->axesVisibles = false;
        } else if (s == "on") {
            a->axesVisibles = true;
        } else {
            erreur("MATLAB:axis:InvalidOption",
                   "Unknown command option '" + args[0].versTexte() + "'.");
        }
        // MATLAB accepte « axis equal tight » : on traite les mots
        // suivants de la meme facon.
        if (args.size() > 1) {
            std::vector<Valeur> reste(args.begin() + 1, args.end());
            fnAxis(it, reste, 0);
        }
        return nargout > 0 ? rendreBornes() : std::vector<Valeur>{};
    }
    if (args[0].nelem() >= 4) {
        a->xmin = args[0].re[0];
        a->xmax = args[0].re[1];
        a->ymin = args[0].re[2];
        a->ymax = args[0].re[3];
        a->limitesManuellesX = true;
        a->limitesManuellesY = true;
    }
    if (args[0].nelem() >= 6) {
        a->zmin = args[0].re[4];
        a->zmax = args[0].re[5];
        a->limitesManuellesZ = true;
    }
    return nargout > 0 ? rendreBornes() : std::vector<Valeur>{};
}

// « xline(3) », « yline(0, '--r', 'seuil') » : une droite qui traverse
// tout l'axe. Elle ne fixe pas les bornes — c'est ce qui la distingue
// d'un plot a deux points — et porte au besoin une etiquette.
std::vector<Valeur> droiteConstante(Interpreteur& it, Arguments args, int nargout,
                                    char axe) {
    exigerArguments(args, 1, 0, axe == 'x' ? "xline" : "yline");
    exigerNumerique(args[0], axe == 'x' ? "xline" : "yline");
    // xline(x), xline(x,LineSpec), xline(x,LineSpec,labels), puis les paires.
    std::string style = "-", etiquette;
    std::vector<std::string> etiquettes;
    std::size_t k = 1;
    Paires paires;
    if (k < args.size() && (args[k].estTexte() || args[k].estChaine()) &&
        (args[k].nelem() == 0 || args.size() % 2 == 1 ||
         estSpecificationStyle(args[k].versTexte()))) {
        if (args[k].nelem() == 0 || estSpecificationStyle(args[k].versTexte())) {
            style = args[k++].versTexte();
            if (k < args.size() && (args.size() - k) % 2 == 1) {
                if (args[k].estCellule())
                    for (const auto& c : args[k].cellules) etiquettes.push_back(c.versTexte());
                else if (args[k].estChaine())
                    etiquettes.assign(args[k].chaines.begin(), args[k].chaines.end());
                else
                    etiquettes.push_back(args[k].versTexte());
                ++k;
            }
        }
    }
    for (; k < args.size(); k += 2) prendrePaire(args, k, paires);
    auto a = axesCourants(it);
    std::vector<int> identifiants;
    for (double v : args[0].re) {
        Serie s;
        s.genre = GenreTrace::Constante;
        s.axeConstante = axe;
        s.x = {v};
        if (!etiquettes.empty())
            etiquette = etiquettes[etiquettes.size() == 1
                                       ? 0
                                       : std::min(identifiants.size(), etiquettes.size() - 1)];
        s.legendeConstante = etiquette;
        s.couleur = "#404040";
        s.opacite = 0.7;   // Alpha et LineWidth, page ConstantLine Properties
        s.epaisseur = 0.5;
        s.style = "-";
        decoderStyle(style, s);
        if (s.couleur.empty()) s.couleur = "#404040";
        s.identifiant = ++a->prochaineSerie;
        identifiants.push_back(s.identifiant);
        a->series.push_back(s);
    }
    if (identifiants.empty()) return {};
    return finirTrace(it, identifiants, paires, nargout);
}

// area(Y), area(X,Y), area(...,base) : une aire par colonne de Y, posée sur
// la précédente ; la première part de la ligne de base. « If the values in X
// are not increasing, then area sorts the values before plotting » (page
// area).
FONCTION(fnArea) {
    INUTILISE
    exigerArguments(args, 1, 0, "area");
    std::size_t k = 0;
    std::vector<Valeur> donnees;
    while (k < args.size() && !args[k].estTexte() && !args[k].estChaine()) {
        exigerNumerique(args[k], "area");
        donnees.push_back(args[k++]);
    }
    if (donnees.empty() || donnees.size() > 3)
        erreur("MATLAB:area:InvalidArguments", "Invalid input arguments.");
    double base = 0;
    if (donnees.size() == 3 || (donnees.size() == 2 && donnees[1].nelem() == 1 &&
                                donnees[0].nelem() != 1)) {
        if (donnees.back().nelem() != 1)
            erreur("MATLAB:area:InvalidBaseValue", "The base value must be a numeric scalar.");
        base = donnees.back().scal();
        donnees.pop_back();
    }
    Serie modele;
    modele.genre = GenreTrace::Aire;
    modele.couleur.clear();   // la suivante dans l'ordre des couleurs
    modele.epaisseur = 0.5;
    modele.pied = base;
    if (k < args.size() && estSpecificationStyle(args[k].versTexte()))
        decoderStyle(args[k++].versTexte(), modele);
    Paires paires;
    for (; k < args.size(); k += 2) prendrePaire(args, k, paires);
    const Valeur* X = donnees.size() == 2 ? &donnees[0] : nullptr;
    const auto courbes = courbesDe(X, donnees.back());
    for (const auto& c : courbes)
        if (c.first.size() != c.second.size())
            erreur("MATLAB:area:XYSizeMismatch",
                   "The length of X must match the number of rows of Y.");
    nouveauTrace(it);
    auto axes = axesCourants(it);
    std::vector<int> identifiants;
    for (const auto& c : courbes) {
        Serie s = modele;
        std::vector<std::size_t> ordre(c.first.size());
        for (std::size_t p = 0; p < ordre.size(); ++p) ordre[p] = p;
        std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t a, std::size_t b) {
            return c.first[a] < c.first[b];
        });
        for (std::size_t p : ordre) {
            s.xVraies.push_back(c.first[p]);
            s.yVraies.push_back(c.second[p]);
        }
        s.lotBarres = identifiants.empty() ? axes->prochaineSerie + 1 : identifiants[0];
        identifiants.push_back(ajouterSerie(it, s));
    }
    if (identifiants.empty()) return {};
    disposerAires(*axes, identifiants[0]);
    return finirTrace(it, identifiants, paires, nargout);
}

// fill(X,Y,C), fill(X1,Y1,C1,...) : un polygone rempli par colonne. C est un
// nom de couleur ou un triplet RVB pour tous, une valeur par polygone ou une
// valeur par sommet, qui passent par la palette (page fill).
FONCTION(fnFill) {
    INUTILISE
    exigerArguments(args, 2, 0, "fill");
    nouveauTrace(it);
    std::size_t k = 0;
    std::vector<int> identifiants;
    Paires paires;
    while (k < args.size()) {
        if (args[k].estTexte() || args[k].estChaine()) {
            prendrePaire(args, k, paires);
            k += 2;
            continue;
        }
        if (k + 1 >= args.size())
            erreur("MATLAB:fill:InvalidArguments", "Invalid input arguments.");
        exigerNumerique(args[k], "fill");
        exigerNumerique(args[k + 1], "fill");
        const auto polygones = courbesDe(&args[k], args[k + 1]);
        k += 2;
        for (const auto& p : polygones)
            if (p.first.size() != p.second.size())
                erreur("MATLAB:fill:XYSizeMismatch", "Vectors must be the same length.");
        Serie modele;
        modele.genre = GenreTrace::Polygone;
        modele.epaisseur = 0.5;
        const Valeur* C = nullptr;
        if (k < args.size() && (args[k].estTexte() || args[k].estChaine())) {
            const std::string texte = args[k].versTexte();
            const std::string couleur = couleurDepuisValeur(args[k]);
            if (estSpecificationStyle(texte)) {
                decoderStyle(texte, modele);
                ++k;
            } else if (!couleur.empty()) {
                modele.couleur = couleur;
                ++k;
            }
        } else if (k < args.size() && args[k].estNumerique() && !args[k].estVide()) {
            if (args[k].nelem() == 3 && args[k].nlignes() == 1)
                modele.couleur = couleurDepuisValeur(args[k]);
            else
                C = &args[k];
            ++k;
        }
        std::size_t rang = 0;
        for (const auto& p : polygones) {
            Serie s = modele;
            s.x = p.first;
            s.y = p.second;
            if (C) {
                // Une couleur par sommet n'est pas fondue : le polygone prend
                // celle de leur moyenne.
                const std::vector<double> c = valeursDe(*C);
                const std::size_t n = p.first.size();
                std::size_t debut = 0, fin = c.size();
                if (polygones.size() > 1 && c.size() == polygones.size()) {
                    debut = rang;
                    fin = rang + 1;
                } else if (polygones.size() > 1 && c.size() == n * polygones.size()) {
                    debut = rang * n;
                    fin = debut + n;
                } else if (c.size() != 1 && (polygones.size() > 1 || c.size() != n)) {
                    erreur("MATLAB:fill:InvalidCData",
                           "C must have one element per region or the size of X and Y.");
                }
                double somme = 0;
                std::size_t compte = 0;
                for (std::size_t q = debut; q < fin; ++q)
                    if (std::isfinite(c[q])) {
                        somme += c[q];
                        ++compte;
                    }
                s.couleurIndexee = true;
                s.valeurCouleur = compte ? somme / (double)compte : NAN;
                s.couleur = "#000000";
            }
            ++rang;
            identifiants.push_back(ajouterSerie(it, s));
        }
    }
    if (identifiants.empty()) return {};
    return finirTrace(it, identifiants, paires, nargout);
}

// « line(x,y) » ajoute une courbe sans effacer ce qui est déjà tracé et
// sans toucher au titre : c'est le tracé de bas niveau de MATLAB.
// La page line : « line(x,y) », « line(x,y,z) », une courbe par colonne
// quand x ou y est une matrice ; « line » seul va de (0,0) à (1,1) ; les
// données peuvent venir par « line('XData',x,'YData',y) ».
FONCTION(fnLine) {
    INUTILISE
    std::size_t k = 0;
    std::vector<Valeur> donnees;
    while (k < args.size() && !args[k].estTexte() && !args[k].estChaine()) {
        exigerNumerique(args[k], "line");
        donnees.push_back(args[k++]);
    }
    if (donnees.size() == 1 || donnees.size() > 3 || (args.size() - k) % 2 != 0)
        erreur("MATLAB:line:InvalidArguments", "Invalid input arguments.");
    Paires paires;
    Valeur parPaire[3];
    bool donnee[3] = {false, false, false};
    for (; k + 1 < args.size(); k += 2) {
        if (!args[k].estTexte() && !args[k].estChaine())
            erreur("MATLAB:line:InvalidArguments", "Invalid input arguments.");
        const std::string nom = enMinuscules(args[k].versTexte());
        if (nom.size() == 5 && nom.compare(1, 4, "data") == 0 && nom[0] >= 'x' && nom[0] <= 'z') {
            exigerNumerique(args[k + 1], "line");
            parPaire[nom[0] - 'x'] = args[k + 1];
            donnee[nom[0] - 'x'] = true;
        } else {
            prendrePaire(args, k, paires);
        }
    }
    if (donnees.empty()) {
        if (donnee[0] || donnee[1]) {
            // Un seul des deux donné, l'autre compte les points.
            const std::size_t n = donnee[0] ? parPaire[0].nelem() : parPaire[1].nelem();
            for (int d = 0; d < 2; ++d) {
                if (donnee[d]) continue;
                std::vector<double> rangs(n);
                for (std::size_t p = 0; p < n; ++p) rangs[p] = (double)(p + 1);
                parPaire[d] = Valeur::ligne(rangs);
            }
            donnees = {parPaire[0], parPaire[1]};
            if (donnee[2]) donnees.push_back(parPaire[2]);
        } else {
            donnees = {Valeur::ligne({0, 1}), Valeur::ligne({0, 1})};
        }
    }
    auto courbes = courbesDe(&donnees[0], donnees[1]);
    std::vector<std::vector<double>> cotes(courbes.size());
    if (donnees.size() == 3) {
        const auto enZ = courbesDe(&donnees[0], donnees[2]);
        if (enZ.size() != courbes.size() && enZ.size() != 1)
            erreur("MATLAB:line:XYZLengthMismatch", "Vectors must be the same length.");
        for (std::size_t c = 0; c < courbes.size(); ++c)
            cotes[c] = enZ[enZ.size() == 1 ? 0 : c].second;
    }
    for (std::size_t c = 0; c < courbes.size(); ++c)
        if (courbes[c].first.size() != courbes[c].second.size() ||
            (donnees.size() == 3 && cotes[c].size() != courbes[c].first.size()))
            erreur("MATLAB:line:XYZLengthMismatch", "Vectors must be the same length.");
    std::vector<int> identifiants;
    for (std::size_t c = 0; c < courbes.size(); ++c) {
        Serie s;
        s.genre = GenreTrace::Ligne;
        s.sorte = "primitiveline";
        s.x = courbes[c].first;
        s.y = courbes[c].second;
        s.z = cotes[c];
        identifiants.push_back(ajouterSerie(it, s));
    }
    return finirTrace(it, identifiants, paires, nargout);
}

// zlim([bas haut]), zlim('auto'), zlim() : les bornes de la troisième
// dimension.
FONCTION(fnZlim) {
    INUTILISE
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    if (k >= args.size()) {
        double bas, haut;
        limitesAxeZ(*a, bas, haut);
        return {Valeur::ligne({bas, haut})};
    }
    if (args[k].estTexte() || args[k].estChaine()) {
        std::string mode = enMinuscules(args[k].versTexte());
        if (mode == "mode") return {Valeur::texte(a->limitesManuellesZ ? "manual" : "auto")};
        if (mode == "auto") a->limitesManuellesZ = false;
        else if (mode == "manual") {
            double bas, haut;
            limitesAxeZ(*a, bas, haut);
            a->zmin = bas;
            a->zmax = haut;
            a->limitesManuellesZ = true;
        } else {
            erreur("MATLAB:zlim:InvalidMode", "Specify 'auto', 'manual' or 'mode'.");
        }
        return {};
    }
    exigerNumerique(args[k], "zlim");
    if (args[k].nelem() != 2 || !(args[k].re[1] > args[k].re[0]))
        erreur("MATLAB:zlim:InvalidLimits",
               "Limits must be a 2-element vector of increasing numeric values.");
    a->zmin = args[k].re[0];
    a->zmax = args[k].re[1];
    a->limitesManuellesZ = true;
    return {};
}

// view(az,el), view([az el]), view(2) — la vue de dessus —, view(3) — la
// vue par défaut de l'espace, azimut -37,5, élévation 30 —, view(ax,...),
// et [az,el] = view : la vue de l'axe.
FONCTION(fnView) {
    INUTILISE
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    if (k < args.size()) {
        exigerNumerique(args[k], "view");
        std::vector<double> v = valeursDe(args[k]);
        if (k + 1 < args.size()) {
            exigerNumerique(args[k + 1], "view");
            v = {args[k].scal(), args[k + 1].scal()};
        }
        if (v.size() == 1 && (v[0] == 2 || v[0] == 3)) {
            a->azimut = v[0] == 2 ? 0 : -37.5;
            a->elevation = v[0] == 2 ? 90 : 30;
        } else if (v.size() == 2 && std::isfinite(v[0]) && std::isfinite(v[1])) {
            a->azimut = v[0];
            a->elevation = v[1];
        } else if (v.size() == 3) {
            // Une direction d'observation [x y z], comme MATLAB.
            double r = std::hypot(v[0], v[1]);
            a->azimut = std::atan2(v[0], -v[1]) * 180 / 3.14159265358979323846;
            a->elevation = std::atan2(v[2], r) * 180 / 3.14159265358979323846;
        } else {
            erreur("MATLAB:view:InvalidInput",
                   "View must be 2, 3, [az el], az and el, or a direction [x y z].");
        }
        if (nargout <= 0) return {};
    }
    if (nargout >= 2) return {Valeur::scalaire(a->azimut), Valeur::scalaire(a->elevation)};
    return {Valeur::ligne({a->azimut, a->elevation})};
}

// H = MATLIBRE_REGION(AXE, X1, X2) : une bande de X1 à X2, d'un bord à
// l'autre de l'axe ; AXE vaut 'x' ou 'y'. X1 et X2, de même taille, font
// une bande par élément. Une droite constante de deux valeurs, dans la série.
FONCTION(fnRegion) {
    INUTILISE
    exigerArguments(args, 3, 3, "matlibre_region");
    auto a = axesCourants(it);
    std::vector<int> identifiants;
    for (std::size_t k = 0; k < std::min(args[1].re.size(), args[2].re.size()); ++k) {
        Serie s;
        s.genre = GenreTrace::Constante;
        s.axeConstante = args[0].versTexte() == "y" ? 'y' : 'x';
        s.x = {args[1].re[k], args[2].re[k]};
        s.couleur = "#262626";
        s.couleurBord = "none";
        s.style = "-";
        s.opacite = 0.3;
        s.identifiant = ++a->prochaineSerie;
        identifiants.push_back(s.identifiant);
        a->series.push_back(s);
    }
    if (identifiants.size() == 1)
        return {poigneeTrace(figureCourante(it)->numero, *a, identifiants[0])};
    return {poigneeTraces(figureCourante(it)->numero, *a, identifiants)};
}

FONCTION(fnXline) { return droiteConstante(it, args, nargout, 'x'); }
FONCTION(fnYline) { return droiteConstante(it, args, nargout, 'y'); }

// xticks et xticklabels, avec leurs sœurs de y et de z : sans argument,
// les graduations montrées, même choisies d'office, ou leurs étiquettes ;
// 'mode' rend le mode, 'auto' et 'manual' le changent.
std::vector<Valeur> graduationsAxe(Interpreteur& it, Arguments args, char axe, bool textes) {
    auto a = axesCourants(it);
    const std::string nom =
        std::string(1, (char)std::toupper((unsigned char)axe)) + (textes ? "TickLabel" : "Tick");
    if (axe == 'y' && a->deuxOrdonnees && a->coteActif == 1) axe = 'd';
    const std::string fonction = std::string(1, axe == 'd' ? 'y' : axe) +
                                 (textes ? "ticklabels" : "ticks");
    exigerArguments(args, 0, 1, fonction.c_str());
    if (args.empty()) {
        Valeur r;
        lireGraduations(*a, axe, nom, r);
        return {r};
    }
    const std::string mot = args[0].estTexte() || args[0].estChaine()
                                ? enMinuscules(args[0].versTexte()) : std::string();
    if (mot == "mode") {
        Valeur r;
        lireGraduations(*a, axe, nom + "Mode", r);
        return {r};
    }
    if (mot == "auto" || mot == "manual") {
        ecrireGraduations(*a, axe, nom + "Mode", args[0]);
        return {};
    }
    if (!textes) exigerNumerique(args[0], fonction.c_str());
    ecrireGraduations(*a, axe, nom, args[0]);
    if (textes) {
        // La page xticklabels : les deux modes passent à 'manual', et les
        // graduations sans étiquette en ont une vide.
        ecrireGraduations(*a, axe, nom.substr(0, 5) + "Mode", Valeur::texte("manual"));
        Graduations& g = const_cast<Graduations&>(graduationsDe(*a, axe));
        if (!g.textes.empty() && g.textes.size() < g.places.size())
            g.textes.resize(g.places.size());
    }
    return {};
}

FONCTION(fnXticks) { INUTILISE return graduationsAxe(it, args, 'x', false); }
FONCTION(fnYticks) { INUTILISE return graduationsAxe(it, args, 'y', false); }
FONCTION(fnZticks) { INUTILISE return graduationsAxe(it, args, 'z', false); }

FONCTION(fnXticklabels) { INUTILISE return graduationsAxe(it, args, 'x', true); }
FONCTION(fnYticklabels) { INUTILISE return graduationsAxe(it, args, 'y', true); }
FONCTION(fnZticklabels) { INUTILISE return graduationsAxe(it, args, 'z', true); }

// « cla » vide l'axe courant sans toucher aux autres.
// « cla » efface les tracés et garde les réglages ; « cla reset » rend l'axe
// neuf, sauf sa place et son unité (page cla).
FONCTION(fnCla) {
    INUTILISE
    exigerArguments(args, 0, 1, "cla");
    if (!args.empty() && enMinuscules(args[0].versTexte()) != "reset")
        erreur("MATLAB:cla:UnknownOption", "Unknown command option.");
    auto a = axesCourants(it);
    prevenirEffacement(it, *figureCourante(it), a, args.empty());
    if (args.empty()) effacerTraces(*a);
    else remettreAxe(*a, *figureCourante(it));
    return {};
}

// matlibre_nouveau_trace() : ce que fait NEWPLOT avant un tracé.
FONCTION(fnNouveauTrace) {
    INUTILISE
    nouveauTrace(it);
    return {};
}

// matlibre_outil_souris(outil) : l'outil de la souris dans la fenêtre de
// la figure courante — 'zoom', 'pan', 'rotate3d' ou '' — ; sans argument,
// le rend. C'est ce que posent « zoom on », « pan on », « rotate3d on ».
FONCTION(fnOutilSouris) {
    INUTILISE
    exigerArguments(args, 0, 1, "matlibre_outil_souris");
    auto f = figureCourante(it);
    if (args.empty()) return {Valeur::texte(f->outilSouris)};
    const std::string outil = args[0].versTexte();
    if (outil != "" && outil != "zoom" && outil != "pan" && outil != "rotate3d")
        erreur("MatLibre:matlibre_outil_souris:Outil",
               "L'outil est 'zoom', 'pan', 'rotate3d' ou ''.");
    f->outilSouris = outil;
    return {};
}

FONCTION(fnXlim) {
    INUTILISE
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    // 'auto', 'manual', 'mode' : comme MATLAB. « xlim('auto') » posait les
    // codes des lettres pour bornes (97 et 117), et « zoom out » avec lui.
    if (k < args.size() && (args[k].estTexte() || args[k].estChaine())) {
        const std::string mode = enMinuscules(args[k].versTexte());
        if (mode == "mode")
            return {Valeur::texte(a->limitesManuellesX ? "manual" : "auto")};
        if (mode == "auto") {
            a->limitesManuellesX = false;
        } else if (mode == "manual") {
            double xmin, xmax, ymin, ymax;
            limitesAxe(*a, xmin, xmax, ymin, ymax);
            a->xmin = xmin;
            a->xmax = xmax;
            a->limitesManuellesX = true;
        } else {
            erreur("MATLAB:xlim:InvalidMode", "Specify 'auto', 'manual' or 'mode'.");
        }
        return {};
    }
    if (k < args.size()) exigerNumerique(args[k], "xlim");
    if (k >= args.size() || args[k].nelem() < 2) {
        double xmin, xmax, ymin, ymax;
        limitesAxe(*a, xmin, xmax, ymin, ymax);
        return {Valeur::ligne({xmin, xmax})};
    }
    a->xmin = args[k].re[0];
    a->xmax = args[k].re[1];
    a->limitesManuellesX = true;
    return {};
}

FONCTION(fnYlim) {
    INUTILISE
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    // Sous « yyaxis », les bornes du côté visé.
    const int cote = coteVise(*a, k == 1 ? &args[0] : nullptr);
    if (k < args.size() && (args[k].estTexte() || args[k].estChaine())) {
        const std::string mode = enMinuscules(args[k].versTexte());
        bool& manuel = cote == 1 ? a->limitesManuellesYDroite : a->limitesManuellesY;
        if (mode == "mode") return {Valeur::texte(manuel ? "manual" : "auto")};
        if (mode == "auto") {
            manuel = false;
        } else if (mode == "manual") {
            double xmin, xmax, ymin, ymax;
            if (cote == 1) {
                limitesAxeDroite(*a, ymin, ymax);
                a->yminDroite = ymin;
                a->ymaxDroite = ymax;
            } else {
                limitesAxe(*a, xmin, xmax, ymin, ymax);
                a->ymin = ymin;
                a->ymax = ymax;
            }
            manuel = true;
        } else {
            erreur("MATLAB:ylim:InvalidMode", "Specify 'auto', 'manual' or 'mode'.");
        }
        return {};
    }
    if (k < args.size()) exigerNumerique(args[k], "ylim");
    if (k >= args.size() || args[k].nelem() < 2) {
        double xmin, xmax, ymin, ymax;
        if (cote == 1) limitesAxeDroite(*a, ymin, ymax);
        else limitesAxe(*a, xmin, xmax, ymin, ymax);
        return {Valeur::ligne({ymin, ymax})};
    }
    if (cote == 1) {
        a->yminDroite = args[k].re[0];
        a->ymaxDroite = args[k].re[1];
        a->limitesManuellesYDroite = true;
    } else {
        a->ymin = args[k].re[0];
        a->ymax = args[k].re[1];
        a->limitesManuellesY = true;
    }
    return {};
}

// matlibre_cote_axe(ax, cote) : la poignée de l'axe AX qui vise un côté
// de ses ordonnées (0 à gauche, 1 à droite). « plotyy » rend ses deux
// axes ainsi : ylim(AX(2), ...) et ylabel(AX(2), ...) visent la droite.
FONCTION(fnCoteAxe) {
    INUTILISE
    exigerArguments(args, 2, 2, "matlibre_cote_axe");
    if (!estPoigneeAxes(args[0]))
        erreur("MATLAB:matlibre_cote_axe:InvalidAxes", "First argument must be an axes.");
    Valeur p = args[0];
    p.poserChamp("Cote", Valeur::scalaire(args[1].scal() != 0 ? 1.0 : 0.0));
    return {p};
}

// yyaxis left, yyaxis right, yyaxis(ax, ...) : un second axe des
// ordonnées, à droite. Le premier appel range à gauche ce qui est déjà
// tracé ; ensuite, les tracés, ylim, ylabel et yticks visent le côté
// actif. Chaque côté prend sa couleur : la première de MATLAB à gauche,
// la deuxième à droite.
FONCTION(fnYyaxis) {
    INUTILISE
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    if (k >= args.size()) erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    std::string cote = enMinuscules(args[k].versTexte());
    if (cote != "left" && cote != "right")
        erreur("MATLAB:yyaxis:InvalidSide", "Specify 'left' or 'right'.");
    if (!a->deuxOrdonnees) {
        a->deuxOrdonnees = true;
        for (auto& s : a->series) {
            s.cote = 0;
            if (couleurDOffice(*a, s)) s.couleur = couleurCote(*a, 0);
        }
    }
    a->coteActif = cote == "right" ? 1 : 0;
    return {};
}

FONCTION(fnGcf) {
    INUTILISE
    return {poigneeFigureCourante(it)};
}
FONCTION(fnGca) {
    INUTILISE
    return {poigneeAxesCourants(it)};
}

FONCTION(fnDrawnow) {
    INUTILISE
    const char* dossier = std::getenv("MATLIBRE_FIGURES");
    if (!dossier) return {};
    auto f = figureCourante(it);
    std::string fichier = std::string(dossier) + "/figure" + std::to_string(f->numero) + ".svg";
    std::ofstream out(fichier);
    out << rendreSVG(*f);
    return {};
}

// Une palette donnée par son nom — « gray », « jet » : une fonction qu'on
// appelle — ou par une matrice m x 3 de valeurs dans [0,1]. « default »
// rend la palette vide : celle par défaut.
std::vector<double> paletteDepuis(Interpreteur& it, const Valeur& v) {
    Valeur carte = v;
    if (v.estTexte() || v.estChaine()) {
        std::string nom = enMinuscules(v.versTexte());
        if (nom == "default") return {};
        if (nom == "parula")
            erreur("MatLibre:colormap:parula",
                   "parula est propre à MathWorks ; MatLibre emploie viridis par défaut "
                   "(colormap('default')).");
        auto r = it.appeler(nom, {}, 1);
        if (r.empty()) erreur("MATLAB:colormap:InvalidColormap", "Palette inconnue : " + nom + ".");
        carte = r[0];
    }
    if (!carte.estNumerique() || carte.dims.size() != 2 || carte.ncolonnes() != 3 ||
        carte.nlignes() < 1)
        erreur("MATLAB:colormap:InvalidColormap", "Colormap must have 3 columns: [R,G,B].");
    std::vector<double> palette;
    int m = carte.nlignes();
    palette.reserve((std::size_t)m * 3);
    for (int i = 0; i < m; ++i)
        for (int j = 0; j < 3; ++j) {
            double c = carte.re[(std::size_t)i + (std::size_t)j * (std::size_t)m];
            if (!(c >= 0 && c <= 1))
                erreur("MATLAB:colormap:InvalidColormap",
                       "Colormap values must be between 0 and 1.");
            palette.push_back(c);
        }
    return palette;
}

Valeur paletteEnValeur(const std::vector<double>& palette) {
    int m = (int)(palette.size() / 3);
    Valeur v = Valeur::matrice(m, 3);
    for (int i = 0; i < m; ++i)
        for (int j = 0; j < 3; ++j)
            v.re[(std::size_t)i + (std::size_t)j * (std::size_t)m] =
                palette[3 * (std::size_t)i + j];
    return v;
}

// colormap(map), colormap(nom), colormap(cible, map), cmap = colormap(...).
// Sans cible, la palette est celle de la figure ; une cible axe lui donne
// sa propre palette, comme « imshow » le fait.
FONCTION(fnColormap) {
    INUTILISE
    std::shared_ptr<Figure> figure;
    std::shared_ptr<Axes> axe;
    std::size_t k = 0;
    if (!args.empty() && args[0].classe == Classe::Objet && args[0].aChamp("NumeroFigure")) {
        if (estPoigneeFigure(args[0])) {
            int numero = (int)args[0].champ("NumeroFigure").scal();
            auto trouve = it.figures.find(numero);
            if (trouve == it.figures.end() || !trouve->second)
                erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
            figure = trouve->second;
        } else {
            axe = axesDeLaPoignee(it, args[0]);
            int numero = (int)args[0].champ("NumeroFigure").scal();
            figure = it.figures[numero];
        }
        k = 1;
    }
    // La figure courante seulement si l'on n'a rien désigné : la demander
    // en crée une quand il n'y en a pas.
    if (!figure) figure = figureCourante(it);
    if (k < args.size()) {
        std::vector<double> palette = paletteDepuis(it, args[k]);
        if (axe) axe->palette = palette;
        else figure->palette = palette;
    }
    if (nargout > 0 || k >= args.size()) {
        if (axe) return {paletteEnValeur(paletteEnVigueur(*figure, *axe))};
        return {paletteEnValeur(figure->palette.size() >= 3 ? figure->palette
                                                            : paletteParDefaut())};
    }
    return {};
}

// clim([bas haut]), clim('auto'), clim('manual'), clim(ax, ...), et
// « lims = clim » : les bornes de couleur de l'axe, que la palette suit.
// caxis est le nom ancien.
std::vector<Valeur> bornesCouleur(Interpreteur& it, const Arguments& args, int nargout,
                                  const char* nom) {
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    if (k < args.size()) {
        const Valeur& v = args[k];
        if (v.estTexte() || v.estChaine()) {
            std::string mode = enMinuscules(v.versTexte());
            if (mode == "auto") {
                a->climManuelle = false;
            } else if (mode == "manual") {
                double bas, haut;
                limitesCouleur(*a, bas, haut);
                a->climManuelle = true;
                a->cmin = bas;
                a->cmax = haut;
            } else if (mode == "mode") {
                return {Valeur::texte(a->climManuelle ? "manual" : "auto")};
            } else {
                erreur(formater("MATLAB:%s:InvalidInput", nom),
                       formater("%s : 'auto', 'manual', ou deux bornes croissantes.", nom));
            }
        } else {
            if (!v.estNumerique() || v.nelem() != 2 || !(v.re[1] > v.re[0]))
                erreur(formater("MATLAB:%s:InvalidLimits", nom),
                       "Color limits must be a 2-element vector of increasing values.");
            a->climManuelle = true;
            a->cmin = v.re[0];
            a->cmax = v.re[1];
        }
        if (nargout <= 0) return {};
    }
    double bas, haut;
    limitesCouleur(*a, bas, haut);
    return {Valeur::ligne({bas, haut})};
}

FONCTION(fnClim) {
    INUTILISE
    return bornesCouleur(it, args, nargout, "clim");
}

FONCTION(fnCaxis) {
    INUTILISE
    return bornesCouleur(it, args, nargout, "caxis");
}
// colorbar, colorbar(ax), colorbar('off'), colorbar(position) et les
// paires Location, Ticks, TickLabels. Les huit positions de MATLAB : hors
// de la boîte (« eastoutside », le défaut, « westoutside »,
// « northoutside », « southoutside ») ou dedans (« east »…).
FONCTION(fnColorbar) {
    INUTILISE
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    bool visible = true;
    auto position = [&](const std::string& mot) {
        static const char* permises[] = {"east",         "west",        "north",
                                         "south",        "eastoutside", "westoutside",
                                         "northoutside", "southoutside"};
        for (const char* p : permises)
            if (mot == p) {
                a->positionBarre = mot;
                return;
            }
        if (mot == "layout" && a->mosaique) {
            a->positionBarre = mot;
            return;
        }
        erreur("MATLAB:colorbar:InvalidLocation",
               "Invalid location '" + mot + "' for a colorbar.");
    };
    for (; k < args.size(); ++k) {
        if (!(args[k].estTexte() || args[k].estChaine()))
            erreur("MATLAB:colorbar:InvalidInput",
                   "Expected a location, 'off', or name-value arguments.");
        std::string mot = enMinuscules(args[k].versTexte());
        if (mot == "off" || mot == "delete" || mot == "hide") {
            visible = false;
        } else if (mot == "on" || mot == "show") {
            visible = true;
        } else if (mot == "location" || mot == "ticks" || mot == "ticklabels" ||
                   mot == "fontsize") {
            if (k + 1 >= args.size())
                erreur("MATLAB:colorbar:InvalidInput",
                       "Value missing for colorbar property '" + args[k].versTexte() + "'.");
            const Valeur& v = args[++k];
            if (mot == "location") {
                position(enMinuscules(v.versTexte()));
            } else if (mot == "ticks") {
                exigerNumerique(v, "colorbar");
                a->ticksBarre = valeursDe(v);
            } else if (mot == "ticklabels") {
                a->etiquettesTicksBarre.clear();
                if (v.classe == Classe::Cellule)
                    for (const auto& c : v.cellules)
                        a->etiquettesTicksBarre.push_back(c.versTexte());
                else if (v.estChaine())
                    for (const auto& c : v.chaines) a->etiquettesTicksBarre.push_back(c);
                else
                    a->etiquettesTicksBarre.push_back(v.versTexte());
            }
        } else {
            position(mot);
        }
    }
    a->barreCouleurs = visible;
    if (nargout > 0 && visible) return {poigneeTexteDe(it, *a, "colorbar")};
    return {};
}
// scatter(x,y), scatter(x,y,sz), scatter(x,y,sz,c), scatter(...,'filled'),
// scatter(...,marqueur), scatter(ax,...) et les paires MarkerEdgeColor,
// MarkerFaceColor, LineWidth, DisplayName, SizeData, CData. SZ est l'aire
// des marqueurs en points carrés (36 par défaut : un marqueur de taille
// 6), un nombre ou un par point ; C une couleur, un triplet, une valeur
// par point que la palette met à l'échelle, ou une ligne RVB par point.
// Les marqueurs sont creux, comme dans MATLAB, sauf sous 'filled'. Le
// tracé générique de plot lisait SZ comme une seconde courbe.
std::vector<Valeur> nuage(Interpreteur& it, Arguments args, int nargout, bool espace) {
    const std::size_t premiers = espace ? 3 : 2;
    std::size_t k = 0;
    std::shared_ptr<Axes> cible;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        cible = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    std::vector<const Valeur*> nombres;
    while (k < args.size() && nombres.size() < premiers + 2 && !args[k].estTexte() &&
           !args[k].estChaine())
        nombres.push_back(&args[k++]);
    if (nombres.size() < premiers)
        erreur("MATLAB:scatter:NotEnoughInputs",
               espace ? "scatter3 requires at least X, Y and Z." : "scatter requires at least X and Y.");
    for (const Valeur* v : nombres) exigerNumerique(*v, espace ? "scatter3" : "scatter");
    Serie s;
    s.genre = GenreTrace::Points;
    s.couleur.clear();
    s.marqueur = "o";
    s.style = "none";
    s.epaisseur = 0.5;
    s.x = valeursDe(*nombres[0]);
    s.y = valeursDe(*nombres[1]);
    if (espace) {
        s.z = valeursDe(*nombres[2]);
        if (s.z.size() != s.x.size())
            erreur("MATLAB:scatter3:InvalidData",
                   "X, Y and Z must be vectors of the same length.");
        // Les tailles et les couleurs suivent Z.
        nombres.erase(nombres.begin() + 2);
    }
    if (s.x.size() != s.y.size())
        erreur("MATLAB:scatter:InvalidXYData",
               "X and Y must be vectors of the same length.");
    const std::size_t n = s.x.size();
    auto lireAires = [&](const Valeur& v) {
        if (v.estVide()) return;
        std::vector<double> aires = valeursDe(v);
        if (aires.size() != 1 && aires.size() != n)
            erreur("MATLAB:scatter:InvalidSizeData",
                   "S must be a scalar or a vector of the same length as X.");
        for (double a : aires)
            if (!(a > 0))
                erreur("MATLAB:scatter:InvalidSizeData",
                       "Marker sizes must be positive.");
        s.airesPoints = aires;
    };
    auto lireCouleurs = [&](const Valeur& c) {
        if (c.estVide()) return;
        if (c.estTexte() || c.estChaine()) {
            std::string couleur = couleurDepuisValeur(c);
            if (couleur.empty() || couleur == "none")
                erreur("MATLAB:scatter:InvalidCData", "Couleur inconnue : " + c.versTexte() + ".");
            s.couleur = couleur;
            return;
        }
        // Un triplet : une seule couleur. Ambigu pour trois points, il est
        // lu comme couleur s'il tient dans [0,1], comme dans MATLAB.
        bool triplet = c.nlignes() == 1 && c.ncolonnes() == 3;
        if (triplet && n == 3)
            for (std::size_t i = 0; i < 3; ++i)
                if (c.re[i] < 0 || c.re[i] > 1) triplet = false;
        if (triplet) {
            s.couleur = couleurDepuisValeur(c);
            return;
        }
        if (c.ncolonnes() == 3 && (std::size_t)c.nlignes() == n && n != 1) {
            for (std::size_t i = 0; i < n; ++i) {
                Valeur ligne = Valeur::ligne({c.re[i], c.re[i + n], c.re[i + 2 * n]});
                s.couleursPoints.push_back(couleurDepuisValeur(ligne));
            }
            return;
        }
        if (c.nelem() == n) {
            s.valeursCouleurPoints = valeursDe(c);
            return;
        }
        erreur("MATLAB:scatter:InvalidCData",
               "Color must be a name, one RGB triplet, one value per point, or one RGB "
               "triplet per point.");
    };
    if (nombres.size() >= 3) lireAires(*nombres[2]);
    if (nombres.size() >= 4) lireCouleurs(*nombres[3]);
    Paires paires;
    while (k < args.size()) {
        if (!args[k].estTexte() && !args[k].estChaine())
            erreur("MATLAB:scatter:InvalidArgument", "Argument de scatter inattendu.");
        std::string mot = args[k].versTexte();
        std::string bas = enMinuscules(mot);
        if (bas == "filled") {
            s.pointsRemplis = true;
            ++k;
            continue;
        }
        bool paire = bas == "markeredgecolor" || bas == "markerfacecolor" || bas == "linewidth" ||
                     bas == "displayname" || bas == "sizedata" || bas == "cdata" ||
                     bas == "marker";
        if (!paire && estSpecificationStyle(mot)) {
            Serie style;
            style.couleur.clear();
            decoderStyle(mot, style);
            if (!style.marqueur.empty()) s.marqueur = style.marqueur;
            if (!style.couleur.empty()) s.couleur = style.couleur;
            ++k;
            continue;
        }
        if (k + 1 >= args.size())
            erreur("MATLAB:scatter:InvalidArgument", "Option " + mot + " requires a value.");
        const Valeur& v = args[k + 1];
        if (bas == "markeredgecolor") s.couleurBordMarqueur = couleurMarqueurDepuis(v);
        else if (bas == "markerfacecolor") s.couleurFaceMarqueur = couleurMarqueurDepuis(v);
        else if (bas == "linewidth") s.epaisseur = v.scal();
        else if (bas == "displayname") s.etiquette = v.versTexte();
        else if (bas == "sizedata") lireAires(v);
        else if (bas == "cdata") lireCouleurs(v);
        else if (bas == "marker") s.marqueur = v.versTexte();
        else
            prendrePaire(args, k, paires);
        k += 2;
    }
    // MarkerFaceColor 'flat' : la couleur du point, comme 'filled'.
    if (s.couleurFaceMarqueur == "flat") s.pointsRemplis = true;
    if (s.airesPoints.empty()) s.tailleMarqueur = 6;
    if (cible) {
        auto f = figureCourante(it);
        for (std::size_t i = 0; i < f->axes.size(); ++i)
            if (f->axes[i] == cible) f->axeCourant = (int)i;
    }
    nouveauTrace(it);
    const int identifiant = ajouterSerie(it, s);
    if (espace) passerEnEspace(it);
    return finirTrace(it, {identifiant}, paires, nargout);
}

FONCTION(fnScatter) { return nuage(it, args, nargout, false); }
FONCTION(fnScatter3) { return nuage(it, args, nargout, true); }

// Des faces : fill3(X,Y,Z,C) et le « patch » de bas niveau. X, Y et Z sont
// des vecteurs (une face) ou des matrices (une face par colonne) ; C une
// couleur, un triplet, une valeur (mise à l'échelle par CLim), une valeur
// ou un triplet par face, ou une valeur par sommet (la face prend leur
// moyenne). Les faces sont rangées dans une seule série, séparées par des
// NaN. HAUTNIVEAU : fill3 remplace le tracé (sauf « hold on ») et passe en
// perspective ; patch ajoute ses faces sans rien changer d'autre.
std::vector<Valeur> faces(Interpreteur& it, Arguments args, int nargout, bool hautNiveau,
                          const char* nom) {
    std::size_t k = 0;
    std::vector<const Valeur*> nombres;
    while (k < args.size() && nombres.size() < 4 && !args[k].estTexte() && !args[k].estChaine())
        nombres.push_back(&args[k++]);
    const Valeur* couleurTexte = nullptr;
    if (nombres.size() == 3 && k < args.size() && (args[k].estTexte() || args[k].estChaine()) &&
        (k + 1 >= args.size() || estSpecificationStyle(args[k].versTexte()) ||
         !couleurDepuisValeur(args[k]).empty())) {
        // fill3(X,Y,Z,'r') : la couleur écrite.
        std::string mot = enMinuscules(args[k].versTexte());
        static const std::set<std::string> proprietes = {"facecolor", "edgecolor", "facealpha",
                                                         "linewidth", "linestyle", "displayname"};
        if (!proprietes.count(mot)) couleurTexte = &args[k++];
    }
    if (nombres.size() < 3)
        erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    for (const Valeur* v : nombres) exigerNumerique(*v, nom);
    const Valeur& X = *nombres[0];
    const Valeur& Y = *nombres[1];
    const Valeur& Z = *nombres[2];
    const bool avecZ = !Z.estVide();
    const bool vecteur = X.nlignes() == 1 || X.ncolonnes() == 1;
    const std::size_t sommets = vecteur ? X.nelem() : (std::size_t)X.nlignes();
    const std::size_t nbFaces = vecteur ? 1 : (std::size_t)X.ncolonnes();
    if (Y.nelem() != X.nelem() || (avecZ && Z.nelem() != X.nelem()))
        erreur("MATLAB:" + std::string(nom) + ":InvalidDimensions",
               "X, Y and Z must be the same size.");
    Serie s;
    s.genre = GenreTrace::Polygone;
    s.couleur.clear();
    s.modeFaces = "flat";
    s.modeAretes = "#000000";
    s.epaisseur = 0.5;
    for (std::size_t f = 0; f < nbFaces; ++f) {
        if (f) {
            s.x.push_back(NAN);
            s.y.push_back(NAN);
            if (avecZ) s.z.push_back(NAN);
        }
        for (std::size_t i = 0; i < sommets; ++i) {
            std::size_t r = i + f * sommets;
            if (!std::isfinite(X.re[r]) || !std::isfinite(Y.re[r])) continue;
            s.x.push_back(X.re[r]);
            s.y.push_back(Y.re[r]);
            if (avecZ) s.z.push_back(Z.re[r]);
        }
    }
    auto lireCouleur = [&](const Valeur& C) {
        if (C.estVide()) return;
        if (C.estTexte() || C.estChaine()) {
            std::string couleur = couleurDepuisValeur(C);
            if (couleur.empty())
                erreur("MATLAB:" + std::string(nom) + ":InvalidColor",
                       "Couleur inconnue : " + C.versTexte() + ".");
            s.couleur = couleur;
            return;
        }
        if (C.nlignes() == 1 && C.ncolonnes() == 3 && nbFaces != 3) {
            s.couleur = couleurDepuisValeur(C);
            return;
        }
        if (C.nelem() == 1) {
            s.valeursCouleurPoints = {C.re[0]};
            return;
        }
        if ((std::size_t)C.nlignes() == nbFaces && C.ncolonnes() == 3 && nbFaces > 1) {
            for (std::size_t f = 0; f < nbFaces; ++f)
                s.couleursPoints.push_back(couleurDepuisValeur(
                    Valeur::ligne({C.re[f], C.re[f + nbFaces], C.re[f + 2 * nbFaces]})));
            return;
        }
        if (C.nelem() == nbFaces) {
            s.valeursCouleurPoints = valeursDe(C);
            return;
        }
        if (C.nelem() == X.nelem()) {
            // Une valeur par sommet : gardée, rangée comme les sommets (un
            // NaN entre deux faces), pour le dégradé de « interp » ; la face
            // prend leur moyenne pour « flat ».
            for (std::size_t f = 0; f < nbFaces; ++f) {
                if (f) s.valeursSommets.push_back(NAN);
                for (std::size_t i = 0; i < sommets; ++i) {
                    std::size_t r = i + f * sommets;
                    if (!std::isfinite(X.re[r]) || !std::isfinite(Y.re[r])) continue;
                    s.valeursSommets.push_back(C.re[r]);
                }
            }
            for (std::size_t f = 0; f < nbFaces; ++f) {
                double somme = 0;
                std::size_t compte = 0;
                for (std::size_t i = 0; i < sommets; ++i) {
                    double v = C.re[i + f * sommets];
                    if (std::isfinite(v)) {
                        somme += v;
                        ++compte;
                    }
                }
                s.valeursCouleurPoints.push_back(compte ? somme / (double)compte : NAN);
            }
            return;
        }
        erreur("MATLAB:" + std::string(nom) + ":InvalidColor",
               "Color must be a color, one value or RGB triplet per face, or one value "
               "per vertex.");
    };
    if (couleurTexte) lireCouleur(*couleurTexte);
    else if (nombres.size() == 4) lireCouleur(*nombres[3]);
    auto mode = [&](const Valeur& v) {
        if (v.estTexte() || v.estChaine()) {
            std::string t = enMinuscules(v.versTexte());
            if (t == "flat" || t == "interp" || t == "none") return t;
        }
        std::string couleur = couleurDepuisValeur(v);
        if (couleur.empty())
            erreur("MATLAB:" + std::string(nom) + ":InvalidColor",
                   "Couleur inconnue : " + v.versTexte() + ".");
        return couleur;
    };
    const Valeur* normalesDonnees = nullptr;
    const Valeur* numerosDonnes = nullptr;
    std::size_t nombreSommetsDonne = 0;
    Paires paires;
    while (k < args.size()) {
        if (!(args[k].estTexte() || args[k].estChaine()) || k + 1 >= args.size())
            erreur("MATLAB:" + std::string(nom) + ":InvalidArgument",
                   std::string("Argument de ") + nom + " inattendu.");
        std::string propriete = enMinuscules(args[k].versTexte());
        const Valeur& v = args[k + 1];
        if (propriete == "facecolor") {
            // Une couleur imposée aux faces garde les couleurs par face,
            // dont les arêtes peuvent se servir (« EdgeColor », 'flat').
            s.modeFaces = mode(v);
        } else if (propriete == "edgecolor") {
            s.modeAretes = mode(v);
        } else if (propriete == "facealpha") {
            s.opacite = v.scal();
        } else if (propriete == "linewidth") {
            s.epaisseur = v.scal();
        } else if (propriete == "linestyle") {
            s.style = v.versTexte();
            if (s.style == "none") s.modeAretes = "none";
        } else if (propriete == "displayname") {
            s.etiquette = v.versTexte();
        } else if (propriete == "vertexnormals") {
            // Les normales se lisent une fois les faces posées.
            normalesDonnees = &v;
        } else if (propriete == "matlibresommets") {
            // De patch.m : le numéro de sommet de chaque point de X, et le
            // nombre de lignes de Vertices.
            numerosDonnes = &v;
        } else if (propriete == "matlibrenombresommets") {
            nombreSommetsDonne = (std::size_t)v.scal();
        } else if (ecrireEclairageSerie(s, args[k].versTexte(), v, &it)) {
            // FaceLighting, AmbientStrength… (Facettes.cpp).
        } else if (propriete != "edgealpha") {   // accepté sans effet
            prendrePaire(args, k, paires);
        }
        k += 2;
    }
    if (numerosDonnes && numerosDonnes->nelem() == X.nelem() && nombreSommetsDonne > 0) {
        // Rangés comme x : un NaN entre deux faces, les points absents sautés.
        for (std::size_t f = 0; f < nbFaces; ++f) {
            if (f) s.numerosSommets.push_back(NAN);
            for (std::size_t i = 0; i < sommets; ++i) {
                std::size_t r = i + f * sommets;
                if (!std::isfinite(X.re[r]) || !std::isfinite(Y.re[r])) continue;
                s.numerosSommets.push_back(numerosDonnes->re[r]);
            }
        }
        s.nombreSommets = nombreSommetsDonne;
    }
    if (normalesDonnees) ecrireEclairageSerie(s, "VertexNormals", *normalesDonnees, &it);
    // Le tracé plan d'une face unie lit couleur et bord comme « fill ».
    if (s.modeFaces == "none") s.couleur = "none";
    else if (s.modeFaces != "flat" && s.modeFaces != "interp") s.couleur = s.modeFaces;
    if (s.modeAretes != "flat" && s.modeAretes != "interp") s.couleurBord = s.modeAretes;
    if (hautNiveau) nouveauTrace(it);
    auto axes = axesCourants(it);
    if (s.couleur.empty() && s.valeursCouleurPoints.empty() && s.couleursPoints.empty())
        couleurAutomatique(*axes, s);
    if (s.couleur.empty()) s.couleur = "#000000";
    const int identifiant = ajouterSerie(it, s);
    if (hautNiveau && avecZ) passerEnEspace(it);
    return finirTrace(it, {identifiant}, paires, nargout);
}

FONCTION(fnFill3) { return faces(it, args, nargout, true, "fill3"); }
FONCTION(fnPatchFaces) { return faces(it, args, nargout, false, "patch"); }

// box on|off : sans effet sur le dessin, mais elle vise l'axe courant, que
// gca crée s'il manque (E67) ; « box(ax, ...) » vise l'axe donné.
FONCTION(fnBox) {
    INUTILISE
    if (args.empty() || !estPoigneeAxes(args[0])) axesCourants(it);
    return {};
}
// shading faceted | flat | interp : le rendu des surfaces de l'axe
// courant — mailles bordées de noir, mailles sans bord, couleurs fondues.
FONCTION(fnShading) {
    INUTILISE
    auto a = axeVise(it, args);
    std::size_t k = 0;
    if (!args.empty() && estPoigneeAxes(args[0])) {
        a = axesDeLaPoignee(it, args[0]);
        k = 1;
    }
    if (k >= args.size()) erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    std::string mode = enMinuscules(args[k].versTexte());
    if (mode != "faceted" && mode != "flat" && mode != "interp")
        erreur("MATLAB:shading:InvalidInput",
               "Shading type must be 'flat', 'faceted', or 'interp'.");
    for (auto& s : a->series) {
        if (s.genre != GenreTrace::Surface && !(s.genre == GenreTrace::Polygone && !s.z.empty()))
            continue;
        bool maillage = s.modeFaces == "#FFFFFF" || s.modeFaces == "none";
        if (mode == "faceted") {
            if (!maillage) s.modeFaces = "flat";
            s.modeAretes = maillage ? "flat" : "#000000";
        } else {
            if (!maillage) s.modeFaces = mode;
            s.modeAretes = maillage ? mode : "none";
        }
    }
    return {};
}

// « text(x,y,'ici') » pose un texte dans l'axe, aux coordonnees des
// donnees. Il ne dilate pas les bornes — un mot n'est pas une donnee —
// et rend une poignee, sur laquelle on ecrit ensuite couleur et taille.
FONCTION(fnText) {
    INUTILISE
    exigerArguments(args, 3, 0, "text");
    exigerNumerique(args[0], "text");
    exigerNumerique(args[1], "text");
    std::vector<double> xs = valeursDe(args[0]);
    std::vector<double> ys = valeursDe(args[1]);
    // text(x,y,z,'texte') : un texte posé dans l'espace.
    std::size_t rangTexte = 2;
    std::vector<double> zs;
    if (args.size() >= 4 && args[2].estNumerique() && !args[2].estTexte()) {
        zs = valeursDe(args[2]);
        rangTexte = 3;
    }
    // Pour un seul point, une cellule, un tableau de string ou une matrice de
    // char donnent les lignes d'un même texte. Pour plusieurs, une cellule
    // donne le texte de chacun — « for multiline text, use nested cell
    // arrays » —, et un texte simple se répète.
    exigerArguments(args, (int)rangTexte + 1, 0, "text");
    if (xs.size() != ys.size() || (!zs.empty() && zs.size() != xs.size()))
        erreur("MATLAB:text:InvalidData", "Vectors must be the same length.");
    struct Contenu {
        std::string texte;
        bool enLignes = false;
    };
    std::vector<Contenu> textes;
    const Valeur& source = args[rangTexte];
    auto ajouterContenu = [&](const Valeur& v) {
        Contenu c;
        c.texte = texteEnLignes(v, c.enLignes);
        textes.push_back(std::move(c));
    };
    if (xs.size() == 1) ajouterContenu(source);
    else if (source.classe == Classe::Cellule)
        for (const auto& c : source.cellules) ajouterContenu(c);
    else if (source.estChaine() && source.nelem() > 1)
        for (const auto& c : source.chaines) textes.push_back({c});
    else
        ajouterContenu(source);
    if (textes.empty()) textes.push_back({});

    // X et Y sont dans l'unité que donne Units ; les autres propriétés se
    // posent sur chaque texte.
    std::string unites = "data";
    Paires paires;
    for (std::size_t k = rangTexte + 1; k < args.size(); k += 2) {
        prendrePaire(args, k, paires);
        if (enMinuscules(paires.back().first) != "units") continue;
        unites = enMinuscules(paires.back().second.versTexte());
    }

    auto axes = axesCourants(it);
    std::vector<int> identifiants;
    for (std::size_t k = 0; k < xs.size(); ++k) {
        Serie s;
        s.genre = GenreTrace::Texte;
        s.x = {xs[k]};
        s.y = {ys[k]};
        if (!zs.empty()) s.z = {zs[std::min(k, zs.size() - 1)]};
        const Contenu& contenu = textes[std::min(k, textes.size() - 1)];
        s.legendeConstante = contenu.texte;
        s.texteEnLignes = contenu.enLignes;
        s.couleur = "#000000";
        s.aspect.unites = unites;
        s.compteLimites = false;   // page Text Properties : AffectAutoLimits 'off'
        s.identifiant = ++axes->prochaineSerie;
        identifiants.push_back(s.identifiant);
        axes->series.push_back(s);
    }
    if (identifiants.empty()) return {};
    return finirTrace(it, identifiants, paires, nargout);
}

FONCTION(fnFigureSVG) {
    INUTILISE
    // matlibre_svg() rend le SVG de la figure courante sous forme de texte :
    // utile aux tests et à la documentation.
    return {Valeur::texte(rendreSVG(*figureCourante(it)))};
}

// E72 : « f(ax, ...) » agit sur AX, même quand AX est dans une autre
// figure que la courante. Pendant l'appel, la figure et l'axe courants sont
// ceux de AX — c'est là que la fonction trace, règle, efface ; ensuite,
// ils redeviennent ce qu'ils étaient. Les pages de plot, hold et cla
// disent « the target axes », « instead of the current axes », et aucune
// ne dit que AX devient l'axe courant.
struct AxeCourantGarde {
    Interpreteur& it;
    int figureAvant = 0;
    std::shared_ptr<Figure> figureCible;
    std::shared_ptr<Axes> axeCibleAvant;
    ~AxeCourantGarde() {
        if (figureCible) --axesVises;
        // Zéro : aucune figure courante, comme quand il n'y a que des
        // fenêtres d'UIFIGURE. Tracer dans leurs axes n'en crée pas une.
        if (figureAvant == 0 || it.figures.count(figureAvant)) it.figureCourante = figureAvant;
        if (!figureCible || !axeCibleAvant) return;
        for (std::size_t i = 0; i < figureCible->axes.size(); ++i)
            if (figureCible->axes[i] == axeCibleAvant) figureCible->axeCourant = (int)i;
    }
};

// Rend courant l'axe de la poignée P ; GARDE se souvient de celui d'avant.
void viserAxe(Interpreteur& it, const Valeur& p, AxeCourantGarde& garde) {
    auto cible = axesDeLaPoignee(it, p);
    const int numero = (int)p.champ("NumeroFigure").scal();
    auto figure = it.figures[numero];
    garde.figureAvant = it.figureCourante;
    garde.figureCible = figure;
    ++axesVises;
    if (figure->axeCourant >= 0 && figure->axeCourant < (int)figure->axes.size())
        garde.axeCibleAvant = figure->axes[(std::size_t)figure->axeCourant];
    it.figureCourante = numero;
    for (std::size_t i = 0; i < figure->axes.size(); ++i)
        if (figure->axes[i] == cible) figure->axeCourant = (int)i;
}

// Où un appel nomme l'axe où tracer : en tête, « f(ax, ...) », ou par la
// paire « 'Parent', ax » (page Line Properties, Parent). Rend le rang de
// l'axe et met dans PREMIER celui du premier argument à retirer ; -1 sans
// axe nommé. EN_TETE : la page de la fonction donne la forme f(ax, ...).
template <typename Liste>
int rangAxeNomme(const Liste& args, bool enTete, int& premier) {
    auto axe = [](const Valeur& v) { return estPoigneeAxes(v) && v.nelem() == 1; };
    const int n = (int)args.size();
    if (n > 0 && axe(args[0])) return enTete ? premier = 0 : -1;
    for (int k = 0; k + 1 < n; ++k)
        if (axe(args[(std::size_t)k + 1]) &&
            (args[(std::size_t)k].estTexte() || args[(std::size_t)k].estChaine()) &&
            args[(std::size_t)k].nelem() <= 6 &&
            enMinuscules(args[(std::size_t)k].versTexte()) == "parent") {
            premier = k;
            return k + 1;
        }
    return -1;
}

template <Builtin F>
std::vector<Valeur> dansAxeVise(Interpreteur& it, Arguments args, int nargout) {
    int premier = 0;
    const int rang = rangAxeNomme(args, true, premier);
    if (rang < 0) return F(it, args, nargout);
    AxeCourantGarde garde{it, it.figureCourante, nullptr, nullptr};
    viserAxe(it, args[(std::size_t)rang], garde);
    std::vector<Valeur> reste(args.begin(), args.end());
    reste.erase(reste.begin() + premier, reste.begin() + rang + 1);
    return F(it, reste, nargout);
}

// Les tracés écrits en langage MATLAB, dans toolbox/ : tous tracent dans
// l'axe courant, et n'ont donc rien à savoir de l'axe nommé. La page de
// MathWorks de ceux-ci donne une syntaxe f(ax, ...) ; 'Parent' vaut aussi.
const std::set<std::string>& tracesAxeEnTete() {
    static const std::set<std::string> noms{
        "alpha", "bar3", "bar3h", "barh", "boxchart", "bubblechart", "comet", "comet3",
        "compass", "errorbar", "ezcontour", "ezmesh", "ezplot", "ezsurf", "fcontour", "feather",
        "fimplicit", "fmesh", "fplot", "fplot3", "fsurf", "geoplot", "hist", "histogram2", "meshc",
        "meshz", "newplot", "pan", "pareto", "patch", "pie", "pie3", "plotmatrix", "plotyy",
        "polarplot", "quiver", "quiver3", "rectangle", "ribbon", "rose", "rotate3d", "slice",
        "stem3", "surfc", "surfl", "swarmchart", "waterfall", "zoom"};
    return noms;
}

// Ceux-ci n'ont que « 'Parent', ax », d'après leur page.
const std::set<std::string>& tracesParParent() {
    static const std::set<std::string> noms{"imshow", "trimesh", "trisurf"};
    return noms;
}

// Ceux-ci prennent en tête leur conteneur : « heatmap(parent, ...) ». Une
// figure seulement : MatLibre ne pose pas d'axe dans un panneau.
const std::set<std::string>& tracesEnFigure() {
    static const std::set<std::string> noms{"heatmap", "stackedplot", "wordcloud"};
    return noms;
}

std::shared_ptr<void> axeEnTete(Interpreteur& it, const FonctionUtilisateur& f,
                                std::vector<Valeur>& args) {
    const bool enTete = tracesAxeEnTete().count(f.nom) > 0;
    const bool enFigure = tracesEnFigure().count(f.nom) > 0;
    if (!enTete && !enFigure && !tracesParParent().count(f.nom)) return nullptr;
    if (it.racineToolbox().empty() || f.fichier.rfind(it.racineToolbox(), 0) != 0) return nullptr;
    std::shared_ptr<AxeCourantGarde> garde(
        new AxeCourantGarde{it, it.figureCourante, nullptr, nullptr});
    if (enFigure) {
        if (!estPoigneeFigure(args[0]) || args[0].nelem() != 1) return nullptr;
        const int numero = numeroDeFigure(args[0]);
        auto trouve = it.figures.find(numero);
        if (trouve == it.figures.end() || !trouve->second)
            erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
        it.figureCourante = numero;
        args.erase(args.begin());
        return garde;
    }
    int premier = 0;
    const int rang = rangAxeNomme(args, enTete, premier);
    if (rang < 0) return nullptr;
    viserAxe(it, args[(std::size_t)rang], *garde);
    args.erase(args.begin() + premier, args.begin() + rang + 1);
    return garde;
}

}  // namespace

// Le tracé d'un objet Contour est en plusieurs séries : la première ligne
// porte la poignée, les autres et le fond de couleurs sont ses membres. On
// les retire et on les refait d'après ses propriétés.
void retracerContour(Interpreteur& it, Axes& a, int identifiant) {
    (void)it;
    auto& series = a.series;
    std::size_t rang = 0;
    while (rang < series.size() && series[rang].identifiant != identifiant) ++rang;
    if (rang == series.size()) return;
    Serie tete = series[rang];
    const Valeur Z = versDouble(tete.propres["zdata"]);
    // Avant de retirer les anciennes lignes : un refus ne change rien.
    if (Z.nlignes() < 2 || Z.ncolonnes() < 2)
        erreur("MATLAB:contour:ZMustBeAtLeast2x2", "Z must be at least a 2x2 matrix.");
    series.erase(std::remove_if(series.begin(), series.end(),
                                [&](const Serie& s) { return s.maitre == identifiant; }),
                 series.end());
    for (rang = 0; series[rang].identifiant != identifiant;) ++rang;
    // XData et YData : des vecteurs, ou la grille dont ils viennent.
    auto axe = [&](const char* nom, int n, bool colonnes) {
        const Valeur& v = tete.propres[nom];
        std::vector<double> r;
        if (v.nlignes() > 1 && v.ncolonnes() > 1)
            for (int i = 0; i < (colonnes ? v.ncolonnes() : v.nlignes()); ++i)
                r.push_back(v.re[(std::size_t)i * (colonnes ? (std::size_t)v.nlignes() : 1)]);
        else
            r = valeursDe(v);
        if ((int)r.size() != n)
            for (r.clear(); (int)r.size() < n;) r.push_back((double)r.size() + 1);
        return r;
    };
    const std::vector<double> x = axe("xdata", Z.ncolonnes(), true);
    const std::vector<double> y = axe("ydata", Z.nlignes(), false);
    if (!tete.propres.count("levellist"))
        tete.propres["levellist"] = Valeur::ligne(niveauxAutomatiques(Z, 0));
    const std::vector<double> niveaux = valeursDe(tete.propres["levellist"]);
    const Courbes courbes = courbesNiveau(x, y, Z, niveaux);
    tete.propres["contourmatrix"] = matriceContours(courbes);
    const bool espace = tete.propres.count("matlibre_hauteurs") > 0;
    // Chaque niveau prend sa couleur par CLim : l'étendue de Z.
    tete.cBas = INFINITY;
    tete.cHaut = -INFINITY;
    for (double v : Z.re)
        if (std::isfinite(v)) {
            tete.cBas = std::min(tete.cBas, v);
            tete.cHaut = std::max(tete.cHaut, v);
        }
    auto poser = [&](Serie& s, std::size_t k) {
        s.x = courbes[k].second.first;
        s.y = courbes[k].second.second;
        s.z.clear();
        if (espace) s.z.assign(s.x.size(), courbes[k].first);
        s.valeurCouleur = courbes[k].first;
    };
    Serie membre = tete;
    membre.propres.clear();
    membre.communes = Communes();
    membre.maitre = identifiant;
    membre.horsLegende = true;
    membre.cBas = membre.cHaut = NAN;
    membre.bulles.clear();
    tete.x.clear();
    tete.y.clear();
    tete.z.clear();
    if (!courbes.empty()) poser(tete, 0);
    series[rang] = tete;
    std::vector<Serie> suite;
    for (std::size_t k = 1; k < courbes.size(); ++k) {
        poser(membre, k);
        membre.identifiant = ++a.prochaineSerie;
        suite.push_back(membre);
    }
    // « ShowText » : la hauteur de chaque ligne, écrite en son milieu.
    const auto textes = tete.propres.find("showtext");
    if (textes != tete.propres.end() && textes->second.versTexte() == "on")
        for (const auto& courbe : courbes) {
            Serie texte;
            texte.genre = GenreTrace::Texte;
            const std::size_t milieu = courbe.second.first.size() / 2;
            texte.x = {courbe.second.first[milieu]};
            texte.y = {courbe.second.second[milieu]};
            if (espace) texte.z = {courbe.first};
            texte.legendeConstante = nombreCourt(courbe.first);
            texte.alignement = 'c';
            texte.couleur = "#000000";
            texte.maitre = identifiant;
            texte.horsLegende = true;
            texte.visible = tete.visible;
            texte.cote = tete.cote;
            texte.identifiant = ++a.prochaineSerie;
            suite.push_back(texte);
        }
    series.insert(series.begin() + (std::ptrdiff_t)rang + 1, suite.begin(), suite.end());
    if (tete.propres["facecolor"].versTexte() != "flat") return;
    // Le fond coloré, sous les traits : c'est ce que contourf montre.
    // MatLibre ne découpe pas de polygones par bande.
    Serie fond;
    fond.genre = GenreTrace::Image;
    fond.hauteurImage = Z.nlignes();
    fond.largeurImage = Z.ncolonnes();
    fond.z = valeursDe(Z);
    fond.x = {x.front(), x.back()};
    fond.y = {y.front(), y.back()};
    fond.maitre = identifiant;
    fond.horsLegende = true;
    fond.visible = tete.visible;
    fond.cote = tete.cote;
    fond.identifiant = ++a.prochaineSerie;
    series.insert(series.begin() + (std::ptrdiff_t)rang, fond);
}

void enregistrerGraphique(Interpreteur& it) {
    // Commun au processus, et chaque travailleur d'un parfor passe ici.
    static std::once_flag pose;
    std::call_once(pose, [] { crochetAxeVise = axeEnTete; });
    it.enregistrer("plot", dansAxeVise<fnPlot>, "graphique", "plot  Trace des courbes 2-D.");
    it.enregistrer("plot3", dansAxeVise<fnPlot3>, "graphique",
                   "plot3  Trace une courbe de l'espace.");
    it.enregistrer("semilogx", dansAxeVise<fnSemilogx>, "graphique",
                   "semilogx  Axe des x logarithmique.");
    it.enregistrer("semilogy", dansAxeVise<fnSemilogy>, "graphique",
                   "semilogy  Axe des y logarithmique.");
    it.enregistrer("loglog", dansAxeVise<fnLoglog>, "graphique",
                   "loglog  Deux axes logarithmiques.");
    it.enregistrer("bar", dansAxeVise<fnBar>, "graphique", "bar  Diagramme en barres.");
    it.enregistrer("scatter", dansAxeVise<fnScatter>, "graphique", "scatter  Nuage de points.");
    it.enregistrer("scatter3", dansAxeVise<fnScatter3>, "graphique",
                   "scatter3  Nuage de points de l'espace.");
    it.enregistrer("fill3", dansAxeVise<fnFill3>, "graphique",
                   "fill3  Polygones remplis de l'espace.");
    it.enregistrer("matlibre_patch", fnPatchFaces, "graphique",
                   "matlibre_patch  Faces d'un patch, sans effacer le trace.");
    it.enregistrer("stairs", dansAxeVise<fnStairs>, "graphique", "stairs  Trace en escalier.");
    it.enregistrer("stem", dansAxeVise<fnStem>, "graphique", "stem  Trace en tiges.");
    it.enregistrer("histogram", dansAxeVise<fnHistogramme>, "graphique", "histogram  Histogramme.");
    it.enregistrer("matlibre_lire_trace", fnLireTrace, "graphique",
                   "matlibre_lire_trace  Donnees, style et paires d'un trace.");
    it.enregistrer("matlibre_objet", fnObjetTrace, "graphique",
                   "matlibre_objet  Cree un ErrorBar, un Quiver, un Rectangle ou un Stem.");
    it.enregistrer("matlibre_sorte", fnSorteTrace, "graphique",
                   "matlibre_sorte  Donne sa classe a un objet trace.");
    it.enregistrer("imagesc", dansAxeVise<fnImagesc>, "graphique",
                   "imagesc  Image en fausses couleurs.");
    it.enregistrer("image", dansAxeVise<fnImage>, "graphique",
                   "image  Affiche une image : indices de palette, ou couleurs vraies.");
    it.enregistrer("surf", dansAxeVise<fnSurf>, "graphique", "surf  Surface en trois dimensions.");
    it.enregistrer("mesh", dansAxeVise<fnMesh>, "graphique", "mesh  Maillage en trois dimensions.");
    it.enregistrer("contourf", dansAxeVise<fnContourf>, "graphique",
                   "contourf  Lignes de niveau, sur fond colore.");
    it.enregistrer("contour3", dansAxeVise<fnContour3>, "graphique",
                   "contour3  Lignes de niveau (rendu plan).");
    it.enregistrer("contourc", fnContourc, "graphique",
                   "contourc  Matrice des lignes de niveau, sans tracer.");
    it.enregistrer("contour", dansAxeVise<fnContour>, "graphique", "contour  Lignes de niveau.");
    it.enregistrer("pcolor", dansAxeVise<fnPcolor>, "graphique", "pcolor  Damier colore.");
    it.enregistrer("figure", fnFigure, "graphique", "figure  Cree ou choisit une figure.");
    it.enregistrer("clf", fnClf, "graphique", "clf  Vide la figure courante.");
    it.enregistrer("close", fnClose, "graphique", "close  Ferme une figure.");
    it.enregistrer("matlibre_figures_ouvertes", fnFiguresOuvertes, "graphique",
                   "matlibre_figures_ouvertes  Numeros des figures ouvertes.");
    it.enregistrer("subplot", fnSubplot, "graphique", "subplot  Decoupe la figure en cases.");
    it.enregistrer("matlibre_region", dansAxeVise<fnRegion>, "graphique",
                   "matlibre_region  Une bande a travers l'axe (interne a XREGION et YREGION).");
    it.enregistrer("xline", dansAxeVise<fnXline>, "graphique", "xline  Droite verticale.");
    it.enregistrer("yline", dansAxeVise<fnYline>, "graphique", "yline  Droite horizontale.");
    it.enregistrer("xticks", dansAxeVise<fnXticks>, "graphique",
                   "xticks  Graduations de l'axe des x.");
    it.enregistrer("yticks", dansAxeVise<fnYticks>, "graphique",
                   "yticks  Graduations de l'axe des y.");
    it.enregistrer("xticklabels", dansAxeVise<fnXticklabels>, "graphique",
                   "xticklabels  Etiquettes des graduations en x.");
    it.enregistrer("yticklabels", dansAxeVise<fnYticklabels>, "graphique",
                   "yticklabels  Etiquettes des graduations en y.");
    it.enregistrer("zticks", dansAxeVise<fnZticks>, "graphique",
                   "zticks  Graduations de l'axe des z.");
    it.enregistrer("zticklabels", dansAxeVise<fnZticklabels>, "graphique",
                   "zticklabels  Textes des graduations de l'axe des z.");
    it.enregistrer("cla", dansAxeVise<fnCla>, "graphique", "cla  Vide l'axe courant.");
    it.enregistrer("matlibre_nouveau_trace", fnNouveauTrace, "graphique",
                   "matlibre_nouveau_trace  Prepare l'axe courant a un trace.");
    it.enregistrer("area", dansAxeVise<fnArea>, "graphique", "area  Trace une aire remplie.");
    it.enregistrer("fill", dansAxeVise<fnFill>, "graphique", "fill  Remplit un polygone.");
    it.enregistrer("line", dansAxeVise<fnLine>, "graphique",
                   "line  Ajoute une courbe sans effacer.");
    it.enregistrer("zlim", fnZlim, "graphique", "zlim  Bornes de l'axe des z.");
    it.enregistrer("view", fnView, "graphique", "view  Point de vue d'un trace 3D.");
    it.enregistrer("axes", fnAxes, "graphique", "axes  Cree un axe ou en designe un.");
    it.enregistrer("xlabel", fnXlabel, "graphique", "xlabel  Etiquette de l'axe des x.");
    it.enregistrer("ylabel", fnYlabel, "graphique", "ylabel  Etiquette de l'axe des y.");
    it.enregistrer("zlabel", fnZlabel, "graphique", "zlabel  Etiquette de l'axe des z.");
    it.enregistrer("title", fnTitle, "graphique", "title  Titre des axes.");
    it.enregistrer("subtitle", fnSubtitle, "graphique", "subtitle  Sous-titre des axes.");
    it.enregistrer("legend", fnLegend, "graphique", "legend  Legende des courbes.");
    it.enregistrer("grid", dansAxeVise<fnGrid>, "graphique", "grid  Affiche la grille.");
    it.enregistrer("hold", dansAxeVise<fnHold>, "graphique",
                   "hold  Conserve les traces precedents.");
    it.enregistrer("ishold", dansAxeVise<fnIshold>, "graphique", "ishold  L'etat de hold.");
    it.enregistrer("axis", dansAxeVise<fnAxis>, "graphique", "axis  Regle les limites des axes.");
    it.enregistrer("xlim", fnXlim, "graphique", "xlim  Limites en x.");
    it.enregistrer("matlibre_outil_souris", fnOutilSouris, "graphique",
                   "matlibre_outil_souris  Outil de la souris dans la fenetre d'une figure.");
    it.enregistrer("ylim", fnYlim, "graphique", "ylim  Limites en y.");
    it.enregistrer("yyaxis", fnYyaxis, "graphique",
                   "yyaxis  Second axe des ordonnees, a droite.");
    it.enregistrer("matlibre_cote_axe", fnCoteAxe, "graphique",
                   "matlibre_cote_axe  Poignee d'un cote d'un axe a deux ordonnees.");
    it.enregistrer("gcf", fnGcf, "graphique", "gcf  Numero de la figure courante.");
    it.enregistrer("gca", fnGca, "graphique", "gca  Axes courants.");
    it.enregistrer("drawnow", fnDrawnow, "graphique", "drawnow  Rafraichit l'affichage.");
    it.enregistrer("colormap", fnColormap, "graphique", "colormap  Palette de couleurs.");
    it.enregistrer("clim", fnClim, "graphique", "clim  Bornes de couleur de l'axe.");
    it.enregistrer("caxis", fnCaxis, "graphique", "caxis  Bornes de couleur (nom ancien de clim).");
    it.enregistrer("colorbar", fnColorbar, "graphique", "colorbar  Barre de couleurs.");
    it.enregistrer("box", dansAxeVise<fnBox>, "graphique", "box  Cadre autour des axes.");
    it.enregistrer("shading", dansAxeVise<fnShading>, "graphique", "shading  Mode d'ombrage.");
    it.enregistrer("text", dansAxeVise<fnText>, "graphique", "text  Texte dans les axes.");
    it.enregistrer("matlibre_svg", fnFigureSVG, "graphique",
                   "matlibre_svg  Rend la figure courante en SVG (texte).");
}

}  // namespace matlibre
