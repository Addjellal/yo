// Les propriétés propres à chaque sorte de tracé : BarWidth et XEndPoints
// d'une barre, BinWidth d'un histogramme, CapSize d'une barre d'erreur,
// UData d'un champ de flèches, Curvature d'un rectangle, LevelList de
// lignes de niveau... Chacun de ces objets garde ce qu'on lui a donné et en
// tire ce qui se dessine : changer une propriété refait le dessin.
#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <limits>

#include "ControlesInternes.h"
#include "ObjetsTraces.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

namespace {

const double kPi = 3.14159265358979323846;

std::string enMinuscules(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

[[noreturn]] void refuser(const std::string& nom, const std::string& permis) {
    erreur("MATLAB:hg:InvalidProperty",
           "Error setting property '" + nom + "'. Value must be " + permis + ".");
}

[[noreturn]] void lectureSeule(const std::string& nom) {
    erreur("MATLAB:class:SetProhibited",
           "Unable to set '" + nom + "', because it is read-only.");
}

Valeur marche(bool b) { return Valeur::texte(b ? "on" : "off"); }

bool lireMarche(const std::string& nom, const Valeur& v) {
    if (v.estTexte() || v.estChaine()) {
        const std::string t = enMinuscules(v.versTexte());
        if (t == "on" || t == "off") return t == "on";
    } else if ((v.estNumerique() || v.classe == Classe::Logique) && v.nelem() == 1) {
        return v.scal() != 0;
    }
    refuser(nom, "'on' or 'off'");
}

double nombre(const std::string& nom, const Valeur& v, double bas, double haut,
              const std::string& permis) {
    const double x = v.estNumerique() && v.nelem() == 1 ? v.scal() : NAN;
    if (!(x >= bas && x <= haut)) refuser(nom, permis);
    return x;
}

double fraction(const std::string& nom, const Valeur& v) {
    return nombre(nom, v, 0, 1, "a scalar from 0 to 1");
}

double fini(const std::string& nom, const Valeur& v) {
    const double grand = std::numeric_limits<double>::max();
    return nombre(nom, v, -grand, grand, "a finite scalar");
}

std::string mot(const std::string& nom, const Valeur& v,
                std::initializer_list<const char*> permis) {
    const std::string t =
        v.estTexte() || v.estChaine() ? enMinuscules(v.versTexte()) : std::string();
    std::string liste;
    for (const char* p : permis) {
        if (t == p) return t;
        liste += std::string(liste.empty() ? "one of: '" : ", '") + p + "'";
    }
    refuser(nom, liste);
}

// Un vecteur de nombres, en colonne ou en ligne.
std::vector<double> vecteurDe(const std::string& nom, const Valeur& v) {
    if (!v.estNumerique() && v.classe != Classe::Logique)
        refuser(nom, "a numeric vector or matrix");
    if (v.estCreux() || !v.im.empty()) refuser(nom, "a full real array");
    return std::vector<double>(v.re.begin(), v.re.end());
}

// Une couleur, ou l'un des mots permis.
std::string couleurOuMot(const std::string& nom, const Valeur& v,
                         std::initializer_list<const char*> mots) {
    std::string liste;
    if (v.estTexte() || v.estChaine()) {
        const std::string t = enMinuscules(v.versTexte());
        for (const char* m : mots)
            if (t == m) return t;
    }
    const std::string c = couleurDepuisValeur(v);
    if (!c.empty() && c != "none" && c != "auto" && c != "flat") return c;
    for (const char* m : mots) liste += std::string(", '") + m + "'";
    refuser(nom, "a color" + liste);
}

Valeur couleurLue(const std::string& c) {
    if (c.size() != 7 || c[0] != '#') return Valeur::texte(c);
    double t[3];
    for (int i = 0; i < 3; ++i)
        t[i] = (double)std::stoi(c.substr((std::size_t)(1 + 2 * i), 2), nullptr, 16) / 255.0;
    return Valeur::ligne({t[0], t[1], t[2]});
}

Valeur ligneDe(const std::vector<double>& v) {
    return v.empty() ? Valeur::matrice(1, 0) : Valeur::ligne(v);
}

const Valeur* propre(const Serie& s, const char* nom) {
    const auto trouve = s.propres.find(nom);
    return trouve == s.propres.end() ? nullptr : &trouve->second;
}

std::string texteDe(const Serie& s, const char* nom, const char* defaut) {
    const Valeur* v = propre(s, nom);
    return v ? v->versTexte() : std::string(defaut);
}

double scalaireDe(const Serie& s, const char* nom, double defaut) {
    const Valeur* v = propre(s, nom);
    return v && v->nelem() == 1 ? v->scal() : defaut;
}

std::vector<double> nombresDe(const Serie& s, const char* nom) {
    const Valeur* v = propre(s, nom);
    return v ? std::vector<double>(v->re.begin(), v->re.end()) : std::vector<double>();
}

// --- barres ---------------------------------------------------------------

// Les couleurs « flat » d'une barre, tirées de CData : une ligne par barre,
// un triplet, ou des valeurs que la palette met à l'échelle.
void colorerBarres(Serie& s) {
    s.couleursPoints.clear();
    s.valeursCouleurPoints.clear();
    if (texteDe(s, "facecolor", "") != "flat") return;
    const Valeur* c = propre(s, "cdata");
    if (!c || c->estVide()) return;
    const std::size_t m = (std::size_t)c->nlignes();
    if (c->ncolonnes() == 3) {
        for (std::size_t k = 0; k < m; ++k) {
            const std::string t = couleurDepuisValeur(
                Valeur::ligne({c->re[k], c->re[k + m], c->re[k + 2 * m]}));
            s.couleursPoints.push_back(t.empty() ? s.couleur : t);
        }
    } else {
        s.valeursCouleurPoints.assign(c->re.begin(), c->re.end());
    }
}

// Applique F à toutes les barres tracées ensemble, puis les redispose.
template <typename F>
void surLeLot(Axes& a, Serie& s, F f) {
    if (!s.lotBarres) {
        f(s);
        return;
    }
    for (auto& autre : a.series)
        if (autre.lotBarres == s.lotBarres) f(autre);
    disposerBarres(a, s.lotBarres);
}

bool lireBarres(const Serie& s, const std::string& n, Valeur& sortie) {
    if (n == "facecolor") {
        sortie = texteDe(s, "facecolor", "") == "flat" ? Valeur::texte("flat")
                                                       : couleurLue(s.couleur);
    } else if (n == "edgecolor") {
        sortie = couleurLue(s.couleurBord.empty() ? "#000000" : s.couleurBord);
    } else if (n == "facealpha") {
        sortie = Valeur::scalaire(s.opacite);
    } else if (n == "edgealpha") {
        sortie = Valeur::scalaire(scalaireDe(s, "edgealpha", 1));
    } else if (n == "barwidth") {
        sortie = Valeur::scalaire(s.largeurVoulue);
    } else if (n == "barlayout") {
        sortie = Valeur::texte(s.empilees ? "stacked" : "grouped");
    } else if (n == "horizontal") {
        sortie = marche(s.couchees);
    } else if (n == "basevalue") {
        sortie = Valeur::scalaire(s.pied);
    } else if (n == "xdata") {
        sortie = ligneDe(s.xVraies.empty() ? s.x : s.xVraies);
    } else if (n == "ydata") {
        sortie = ligneDe(s.yVraies.empty() ? s.y : s.yVraies);
    } else if (n == "xendpoints") {
        sortie = ligneDe(s.x);
    } else if (n == "yendpoints") {
        sortie = ligneDe(s.y);
    } else if (n == "cdata") {
        if (const Valeur* c = propre(s, "cdata")) {
            sortie = *c;
            return true;
        }
        // « prepopulated with a matrix of the default RGB color values ».
        const Valeur t = couleurLue(s.couleur);
        const int m = (int)s.x.size();
        sortie = Valeur::matrice(m, 3);
        if (t.nelem() == 3)
            for (int c = 0; c < 3; ++c)
                for (int k = 0; k < m; ++k)
                    sortie.re[(std::size_t)(k + c * m)] = t.re[(std::size_t)c];
    } else {
        return false;
    }
    return true;
}

bool ecrireBarres(Axes& a, Serie& s, const std::string& nom, const std::string& n,
                  const Valeur& v) {
    if (n == "facecolor") {
        const std::string c = couleurOuMot(nom, v, {"flat", "none"});
        if (c == "flat") {
            if (!propre(s, "cdata")) {
                Valeur defaut;
                lireBarres(s, "cdata", defaut);
                s.propres["cdata"] = defaut;
            }
            s.propres["facecolor"] = Valeur::texte("flat");
        } else {
            s.propres.erase("facecolor");
            s.couleur = c;
            s.rangCouleur = 0;
        }
        colorerBarres(s);
    } else if (n == "edgecolor") {
        const std::string c = couleurOuMot(nom, v, {"none", "flat"});
        s.couleurBord = c == "flat" ? s.couleur : c;
    } else if (n == "facealpha") {
        s.opacite = fraction(nom, v);
    } else if (n == "edgealpha") {
        s.propres["edgealpha"] = Valeur::scalaire(fraction(nom, v));
    } else if (n == "barwidth") {
        const double l = fini(nom, v);
        surLeLot(a, s, [&](Serie& b) { b.largeurVoulue = l; });
        if (!s.lotBarres) s.largeurBarre = l;
    } else if (n == "barlayout") {
        const bool pile = mot(nom, v, {"grouped", "stacked"}) == "stacked";
        surLeLot(a, s, [&](Serie& b) { b.empilees = pile; });
    } else if (n == "horizontal") {
        const bool couche = lireMarche(nom, v);
        surLeLot(a, s, [&](Serie& b) { b.couchees = couche; });
    } else if (n == "basevalue") {
        const double pied = fini(nom, v);
        surLeLot(a, s, [&](Serie& b) { b.pied = pied; });
    } else if (n == "xdata" || n == "ydata") {
        (n == "xdata" ? s.xVraies : s.yVraies) = vecteurDe(nom, v);
        if (s.lotBarres) disposerBarres(a, s.lotBarres);
    } else if (n == "xendpoints" || n == "yendpoints") {
        lectureSeule(nom);
    } else if (n == "cdata") {
        const std::vector<double> c = vecteurDe(nom, v);
        if (c.size() != 1 && c.size() != s.x.size() && v.ncolonnes() != 3)
            refuser(nom, "an RGB triplet, a three-column matrix, a scalar, or a vector with "
                         "one value per bar");
        s.propres["cdata"] = v;
        colorerBarres(s);
    } else {
        return false;
    }
    return true;
}

// --- histogramme -------------------------------------------------------------

// La hauteur de chaque barre : l'effectif, ou ce que dit Normalization (le
// tableau de la page Histogram Properties ; N compte toutes les données).
void normaliser(Serie& s) {
    const std::vector<double> c = nombresDe(s, "bincounts");
    const std::string mode = texteDe(s, "normalization", "count");
    double total = 0;
    const Valeur* donnees = propre(s, "data");
    if (donnees && texteDe(s, "bincountsmode", "auto") == "auto") total = (double)donnees->nelem();
    else
        for (double e : c) total += e;
    s.x.clear();
    s.y.clear();
    double cumul = 0;
    for (std::size_t k = 0; k < c.size() && k + 1 < s.bordsClasses.size(); ++k) {
        const double largeur = s.bordsClasses[k + 1] - s.bordsClasses[k];
        cumul += c[k];
        double h = c[k];
        if (mode == "probability") h = c[k] / total;
        else if (mode == "percentage") h = 100 * c[k] / total;
        else if (mode == "countdensity") h = c[k] / largeur;
        else if (mode == "pdf") h = c[k] / (total * largeur);
        else if (mode == "cumcount") h = cumul;
        else if (mode == "cdf") h = cumul / total;
        s.x.push_back(0.5 * (s.bordsClasses[k] + s.bordsClasses[k + 1]));
        s.y.push_back(h);
    }
}

// Compte les données dans leurs classes, comme le dit la dernière de
// NumBins, BinWidth, BinEdges et BinMethod qu'on a données.
void classer(Interpreteur& it, Serie& s) {
    const Valeur* donnees = propre(s, "data");
    if (!donnees) return;
    std::vector<Valeur> appel = {*donnees};
    const Valeur* regle = propre(s, "regle");
    const Valeur* limites = propre(s, "binlimits");
    if (regle)
        for (const auto& r : regle->cellules) appel.push_back(r);
    if (limites) {
        appel.push_back(Valeur::texte("BinLimits"));
        appel.push_back(*limites);
    }
    const auto r = it.appeler("histcounts", appel, 2);
    if (r.size() < 2) return;
    s.propres["bincounts"] = Valeur::ligne(std::vector<double>(r[0].re.begin(), r[0].re.end()));
    s.propres["bincountsmode"] = Valeur::texte("auto");
    s.bordsClasses.assign(r[1].re.begin(), r[1].re.end());
    normaliser(s);
}

bool lireHistogramme(const Serie& s, const std::string& n, Valeur& sortie) {
    const std::vector<double>& b = s.bordsClasses;
    if (n == "data") {
        const Valeur* d = propre(s, "data");
        sortie = d ? *d : Valeur::vide();
    } else if (n == "values") {
        sortie = ligneDe(s.y);
    } else if (n == "bincounts") {
        sortie = ligneDe(nombresDe(s, "bincounts"));
    } else if (n == "bincountsmode") {
        sortie = Valeur::texte(texteDe(s, "bincountsmode", "auto"));
    } else if (n == "binedges") {
        sortie = ligneDe(b);
    } else if (n == "numbins") {
        sortie = Valeur::scalaire(b.empty() ? 0.0 : (double)b.size() - 1);
    } else if (n == "binlimits") {
        sortie = b.empty() ? Valeur::vide() : Valeur::ligne({b.front(), b.back()});
    } else if (n == "binlimitsmode") {
        sortie = Valeur::texte(texteDe(s, "binlimitsmode", "auto"));
    } else if (n == "binmethod") {
        sortie = Valeur::texte(texteDe(s, "binmethod", "auto"));
    } else if (n == "binwidth") {
        if (b.size() < 2) {
            sortie = Valeur::vide();
            return true;
        }
        const double l = b[1] - b[0];
        bool regulier = true;
        for (std::size_t k = 1; k + 1 < b.size(); ++k)
            regulier = regulier && std::fabs(b[k + 1] - b[k] - l) <=
                                       1e-10 * (std::fabs(l) + std::fabs(b[k]));
        // La largeur donnée, plutôt que celle de deux bords arrondis.
        const Valeur* regle = propre(s, "regle");
        if (regulier && regle && regle->cellules.size() == 2 &&
            regle->cellules[0].versTexte() == "BinWidth")
            sortie = Valeur::scalaire(regle->cellules[1].scal());
        else
            sortie = regulier ? Valeur::scalaire((b.back() - b.front()) / (double)(b.size() - 1))
                              : Valeur::texte("nonuniform");
    } else if (n == "normalization") {
        sortie = Valeur::texte(texteDe(s, "normalization", "count"));
    } else if (n == "displaystyle") {
        sortie = Valeur::texte(s.contourSeul ? "stairs" : "bar");
    } else if (n == "orientation") {
        sortie = Valeur::texte(s.couchees ? "horizontal" : "vertical");
    } else if (n == "facecolor") {
        const std::string mode = texteDe(s, "facecolor", "auto");
        sortie = mode == "auto" || mode == "none" ? Valeur::texte(mode) : couleurLue(s.couleur);
    } else if (n == "edgecolor") {
        sortie = texteDe(s, "edgecolor", "") == "auto" ? Valeur::texte("auto")
                                                       : couleurLue(s.couleurBord);
    } else if (n == "facealpha") {
        sortie = Valeur::scalaire(s.opacite);
    } else if (n == "edgealpha") {
        sortie = Valeur::scalaire(scalaireDe(s, "edgealpha", 1));
    } else {
        return false;
    }
    return true;
}

bool ecrireHistogramme(Interpreteur& it, Serie& s, const std::string& nom, const std::string& n,
                       const Valeur& v) {
    auto regler = [&](const char* regle, const Valeur& valeur) {
        s.propres["regle"] = Valeur::celluleLigne({Valeur::texte(regle), valeur});
    };
    auto manuel = [&](const char* quoi) { s.propres[quoi] = Valeur::texte("manual"); };
    auto exigerDonnees = [&] {
        if (!propre(s, "data"))
            erreur("MATLAB:histogram:NoData",
                   "Unable to change the bins when BinCountsMode is 'manual' and there is no "
                   "data.");
    };
    if (n == "data") {
        vecteurDe(nom, v);
        s.propres["data"] = v;
        classer(it, s);
    } else if (n == "numbins") {
        exigerDonnees();
        const double k = nombre(nom, v, 1, 1e9, "a positive integer");
        if (k != std::floor(k)) refuser(nom, "a positive integer");
        regler("NumBins", v);
        manuel("binmethod");
        classer(it, s);
    } else if (n == "binwidth") {
        exigerDonnees();
        if (!(fini(nom, v) > 0)) refuser(nom, "a positive scalar");
        regler("BinWidth", v);
        manuel("binmethod");
        classer(it, s);
    } else if (n == "binedges") {
        const std::vector<double> b = vecteurDe(nom, v);
        for (std::size_t k = 1; k < b.size(); ++k)
            if (!(b[k] >= b[k - 1])) refuser(nom, "a vector of nondecreasing values");
        if (b.size() < 2) refuser(nom, "a vector with two or more elements");
        manuel("binmethod");
        manuel("binlimitsmode");
        if (texteDe(s, "bincountsmode", "auto") == "manual") {
            if (b.size() != nombresDe(s, "bincounts").size() + 1)
                refuser(nom, "a vector with one more element than BinCounts");
            s.bordsClasses = b;
            normaliser(s);
            return true;
        }
        s.propres.erase("binlimits");
        regler("BinEdges", v);
        classer(it, s);
    } else if (n == "binmethod") {
        exigerDonnees();
        const std::string m =
            mot(nom, v, {"auto", "scott", "fd", "integers", "sturges", "sqrt"});
        regler("BinMethod", Valeur::texte(m));
        s.propres["binmethod"] = Valeur::texte(m);
        classer(it, s);
    } else if (n == "binlimits") {
        exigerDonnees();
        const std::vector<double> b = vecteurDe(nom, v);
        if (b.size() != 2 || !(b[1] >= b[0]))
            refuser(nom, "a two-element vector of nondecreasing values");
        const Valeur* regle = propre(s, "regle");
        if (regle && regle->cellules[0].versTexte() == "BinEdges") s.propres.erase("regle");
        s.propres["binlimits"] = Valeur::ligne(b);
        manuel("binlimitsmode");
        manuel("binmethod");
        classer(it, s);
    } else if (n == "binlimitsmode") {
        const std::string m = mot(nom, v, {"auto", "manual"});
        s.propres["binlimitsmode"] = Valeur::texte(m);
        if (m == "manual" || !propre(s, "data")) return true;
        s.propres.erase("binlimits");
        classer(it, s);
    } else if (n == "bincounts") {
        const std::vector<double> c = vecteurDe(nom, v);
        if (c.size() + 1 != s.bordsClasses.size())
            refuser(nom, "a vector with one element per bin");
        s.propres["bincounts"] = Valeur::ligne(c);
        manuel("bincountsmode");
        normaliser(s);
    } else if (n == "bincountsmode") {
        const std::string m = mot(nom, v, {"auto", "manual"});
        if (m == "auto") exigerDonnees();
        s.propres["bincountsmode"] = Valeur::texte(m);
        if (m == "auto") classer(it, s);
    } else if (n == "normalization") {
        s.propres["normalization"] = Valeur::texte(
            mot(nom, v, {"count", "probability", "percentage", "countdensity", "cumcount", "pdf",
                         "cdf"}));
        normaliser(s);
    } else if (n == "values") {
        lectureSeule(nom);
    } else if (n == "displaystyle") {
        s.contourSeul = mot(nom, v, {"bar", "stairs"}) == "stairs";
    } else if (n == "orientation") {
        s.couchees = mot(nom, v, {"vertical", "horizontal"}) == "horizontal";
    } else if (n == "facecolor") {
        const std::string c = couleurOuMot(nom, v, {"auto", "none"});
        s.propres["facecolor"] = Valeur::texte(c);
        s.facesVides = c == "none";
        if (c != "auto") {
            if (c != "none") s.couleur = c;
            s.rangCouleur = c == "none" ? s.rangCouleur : 0;
        }
    } else if (n == "edgecolor") {
        const std::string c = couleurOuMot(nom, v, {"auto", "none"});
        s.propres["edgecolor"] = Valeur::texte(c);
        s.bordImpose = true;
        s.couleurBord = c == "auto" ? s.couleur : c;
    } else if (n == "facealpha") {
        s.opacite = fraction(nom, v);
    } else if (n == "edgealpha") {
        s.propres["edgealpha"] = Valeur::scalaire(fraction(nom, v));
    } else {
        return false;
    }
    return true;
}

// --- histogramme à deux dimensions ----------------------------------------------

// Les bords et les effectifs d'un Histogram2 : ses barres, une boîte par case
// occupée, ou ses tuiles, à plat.
void tracerPlan(Interpreteur& it, Serie& s) {
    const Valeur* comptes = propre(s, "bincounts");
    if (!comptes) return;
    const std::vector<double> bx = nombresDe(s, "xbinedges"), by = nombresDe(s, "ybinedges");
    const Valeur* donnees = propre(s, "data");
    double total = 0;
    if (donnees && texteDe(s, "bincountsmode", "auto") == "auto") total = donnees->nlignes();
    else
        for (double c : comptes->re) total += c;
    const Valeur hauteurs =
        it.appeler("matlibre_normaliser2",
                   {*comptes, Valeur::ligne(bx), Valeur::ligne(by), Valeur::scalaire(total),
                    Valeur::texte(texteDe(s, "normalization", "count"))},
                   1)
            .at(0);
    s.propres["values"] = hauteurs;
    const bool barres = texteDe(s, "displaystyle", "bar3") == "bar3";
    const bool vides = texteDe(s, "showemptybins", "off") == "on";
    const bool palette = texteDe(s, "facecolor", "auto") == "flat";
    s.x.clear();
    s.y.clear();
    s.z.clear();
    s.valeursCouleurPoints.clear();
    double valeur = 0;
    auto face = [&](std::initializer_list<double> x, std::initializer_list<double> y,
                    std::initializer_list<double> z) {
        if (!s.x.empty()) {
            s.x.push_back(NAN);
            s.y.push_back(NAN);
            if (barres) s.z.push_back(NAN);
        }
        s.x.insert(s.x.end(), x);
        s.y.insert(s.y.end(), y);
        if (barres) s.z.insert(s.z.end(), z);
        if (palette) s.valeursCouleurPoints.push_back(valeur);
    };
    // Une classe sans fin (un bord infini) se dessine à la largeur d'à côté.
    auto borner = [](std::vector<double> b) {
        const std::size_t n = b.size();
        if (n > 2 && std::isinf(b[0])) b[0] = b[1] - (n > 3 ? b[2] - b[1] : 1);
        if (n > 2 && std::isinf(b[n - 1]))
            b[n - 1] = b[n - 2] + (n > 3 ? b[n - 2] - b[n - 3] : 1);
        return b;
    };
    const std::vector<double> X = borner(bx), Y = borner(by);
    for (std::size_t j = 0; j + 1 < Y.size(); ++j)
        for (std::size_t i = 0; i + 1 < X.size(); ++i) {
            valeur = hauteurs.re[i + j * (X.size() - 1)];
            if (!vides && comptes->re[i + j * (X.size() - 1)] == 0) continue;
            const double a = X[i], b = X[i + 1], c = Y[j], d = Y[j + 1], h = valeur;
            face({a, b, b, a}, {c, c, d, d}, {h, h, h, h});
            if (!barres || h == 0) continue;
            face({a, b, b, a}, {c, c, d, d}, {0, 0, 0, 0});
            face({a, b, b, a}, {c, c, c, c}, {0, 0, h, h});
            face({a, b, b, a}, {d, d, d, d}, {0, 0, h, h});
            face({a, a, a, a}, {c, d, d, c}, {0, 0, h, h});
            face({b, b, b, b}, {c, d, d, c}, {0, 0, h, h});
        }
}

// Recompte les couples d'un Histogram2 dans les classes que disent ses
// réglages.
void compterPlan(Interpreteur& it, Serie& s) {
    const Valeur* donnees = propre(s, "data");
    if (!donnees) return;
    const auto milieu = donnees->re.begin() + donnees->nlignes();
    std::vector<Valeur> appel = {
        Valeur::ligne(std::vector<double>(donnees->re.begin(), milieu)),
        Valeur::ligne(std::vector<double>(milieu, donnees->re.end()))};
    for (const char* source : {"regle", "limites"})
        if (const Valeur* r = propre(s, source))
            for (const auto& c : r->cellules) appel.push_back(c);
    const auto r = it.appeler("histcounts2", appel, 3);
    s.propres["bincounts"] = r.at(0);
    s.propres["bincountsmode"] = Valeur::texte("auto");
    s.propres["xbinedges"] = r.at(1);
    s.propres["ybinedges"] = r.at(2);
    tracerPlan(it, s);
}

bool lirePlan(const Serie& s, const std::string& n, Valeur& sortie) {
    const std::vector<double> bords[2] = {nombresDe(s, "xbinedges"), nombresDe(s, "ybinedges")};
    if (n == "numbins") {
        sortie = Valeur::ligne({std::max(0.0, (double)bords[0].size() - 1),
                                std::max(0.0, (double)bords[1].size() - 1)});
    } else if (n == "binwidth") {
        double largeur[2] = {0, 0};
        for (int d = 0; d < 2; ++d) {
            const std::vector<double>& b = bords[d];
            if (b.size() < 2) {
                sortie = Valeur::vide();
                return true;
            }
            largeur[d] = (b.back() - b.front()) / (double)(b.size() - 1);
            for (std::size_t k = 0; k + 1 < b.size(); ++k)
                if (!(std::fabs(b[k + 1] - b[k] - largeur[d]) <=
                      1e-10 * (std::fabs(largeur[d]) + std::fabs(b[k])))) {
                    sortie = Valeur::texte("nonuniform");
                    return true;
                }
        }
        sortie = Valeur::ligne({largeur[0], largeur[1]});
    } else if (n == "xbinlimits" || n == "ybinlimits") {
        const std::vector<double>& b = bords[n[0] == 'x' ? 0 : 1];
        sortie = b.empty() ? Valeur::vide() : Valeur::ligne({b.front(), b.back()});
    } else if (n == "xbinlimitsmode" || n == "ybinlimitsmode" || n == "binmethod" ||
               n == "bincountsmode") {
        sortie = Valeur::texte(texteDe(s, n.c_str(), "auto"));
    } else if (n == "displaystyle") {
        sortie = Valeur::texte(texteDe(s, "displaystyle", "bar3"));
    } else if (n == "showemptybins") {
        sortie = Valeur::texte(texteDe(s, "showemptybins", "off"));
    } else if (n == "normalization") {
        sortie = Valeur::texte(texteDe(s, "normalization", "count"));
    } else if (n == "facecolor") {
        const std::string mode = texteDe(s, "facecolor", "auto");
        sortie = mode[0] == '#' ? couleurLue(mode) : Valeur::texte(mode);
    } else if (n == "edgecolor") {
        sortie = couleurLue(texteDe(s, "edgecolor", s.modeAretes.c_str()));
    } else if (n == "facealpha") {
        sortie = Valeur::scalaire(s.opacite);
    } else if (n == "edgealpha") {
        sortie = Valeur::scalaire(scalaireDe(s, "edgealpha", 1));
    } else if (n == "data" || n == "values" || n == "bincounts" || n == "xbinedges" ||
               n == "ybinedges") {
        const Valeur* v = propre(s, n.c_str());
        sortie = v ? *v : Valeur::vide();
    } else {
        return false;
    }
    return true;
}

bool ecrirePlan(Interpreteur& it, Serie& s, const std::string& nom, const std::string& n,
                const Valeur& v) {
    auto texte = [&](const char* cle, const std::string& valeur) {
        s.propres[cle] = Valeur::texte(valeur);
    };
    // Un réglage refusé par histcounts2 ne reste pas.
    auto recompter = [&](const std::function<void()>& regler) {
        const std::map<std::string, Valeur> avant = s.propres;
        regler();
        try {
            compterPlan(it, s);
        } catch (...) {
            s.propres = avant;
            throw;
        }
    };
    auto exigerDonnees = [&] {
        if (!propre(s, "data"))
            erreur("MATLAB:histogram2:NoData",
                   "Unable to change the bins when BinCountsMode is 'manual' and there is no "
                   "data.");
    };
    if (n == "data") {
        vecteurDe(nom, v);
        if (v.ncolonnes() != 2) refuser(nom, "a two-column matrix");
        recompter([&] { s.propres["data"] = v; });
    } else if (n == "numbins" || n == "binwidth" || n == "binmethod") {
        exigerDonnees();
        if (n == "binmethod") {
            const std::string m = mot(nom, v, {"auto", "scott", "fd", "integers"});
            recompter([&] {
                s.propres["regle"] = Valeur::celluleLigne({Valeur::texte(nom), Valeur::texte(m)});
                texte("binmethod", m);
            });
        } else {
            recompter([&] {
                s.propres["regle"] = Valeur::celluleLigne({Valeur::texte(nom), v});
                texte("binmethod", "manual");
            });
        }
    } else if (n == "xbinedges" || n == "ybinedges") {
        const std::vector<double> b = vecteurDe(nom, v);
        for (std::size_t k = 1; k < b.size(); ++k)
            if (!(b[k] >= b[k - 1])) refuser(nom, "a vector of nondecreasing values");
        if (b.size() < 2) refuser(nom, "a vector with two or more elements");
        texte("binmethod", "manual");
        texte(n[0] == 'x' ? "xbinlimitsmode" : "ybinlimitsmode", "manual");
        if (!propre(s, "data") || texteDe(s, "bincountsmode", "auto") == "manual") {
            const Valeur* c = propre(s, "bincounts");
            if (c && (int)b.size() != (n[0] == 'x' ? c->nlignes() : c->ncolonnes()) + 1)
                refuser(nom, "a vector with one more element than BinCounts in this dimension");
            s.propres[n] = Valeur::ligne(b);
            tracerPlan(it, s);
            return true;
        }
        recompter([&] {
            // L'autre dimension garde ses bords.
            const Valeur ligne = Valeur::ligne(b);
            const Valeur x = n[0] == 'x' ? ligne : s.propres["xbinedges"];
            const Valeur y = n[0] == 'x' ? s.propres["ybinedges"] : ligne;
            s.propres.erase("limites");
            s.propres["regle"] = Valeur::celluleLigne(
                {Valeur::texte("XBinEdges"), x, Valeur::texte("YBinEdges"), y});
        });
    } else if (n == "xbinlimits" || n == "ybinlimits" || n == "xbinlimitsmode" ||
               n == "ybinlimitsmode") {
        const std::string cle = n.substr(0, 10);
        const bool mode = n.size() > 10;
        const std::string m = mode ? mot(nom, v, {"auto", "manual"}) : "manual";
        texte((cle + "mode").c_str(), m);
        if (mode && m == "manual") return true;
        exigerDonnees();
        recompter([&] {
            std::vector<Valeur> garde;
            if (const Valeur* l = propre(s, "limites"))
                for (std::size_t k = 0; k + 1 < l->cellules.size(); k += 2)
                    if (enMinuscules(l->cellules[k].versTexte()) != cle) {
                        garde.push_back(l->cellules[k]);
                        garde.push_back(l->cellules[k + 1]);
                    }
            if (!mode) {
                garde.push_back(Valeur::texte(cle));
                garde.push_back(v);
                texte("binmethod", "manual");
            }
            const Valeur* regle = propre(s, "regle");
            if (regle && regle->cellules[0].versTexte() == "XBinEdges") s.propres.erase("regle");
            s.propres["limites"] = Valeur::celluleLigne(garde);
        });
    } else if (n == "bincounts") {
        const std::size_t l = nombresDe(s, "xbinedges").size(), c = nombresDe(s, "ybinedges").size();
        vecteurDe(nom, v);
        if (l < 2 || c < 2 || v.nlignes() + 1 != (int)l || v.ncolonnes() + 1 != (int)c)
            refuser(nom, "a matrix with one element per bin");
        s.propres["bincounts"] = v;
        texte("bincountsmode", "manual");
        tracerPlan(it, s);
    } else if (n == "bincountsmode") {
        const std::string m = mot(nom, v, {"auto", "manual"});
        if (m == "auto") exigerDonnees();
        texte("bincountsmode", m);
        if (m == "auto") compterPlan(it, s);
    } else if (n == "normalization") {
        texte("normalization", mot(nom, v, {"count", "probability", "percentage", "countdensity",
                                            "cumcount", "pdf", "cdf"}));
        tracerPlan(it, s);
    } else if (n == "displaystyle") {
        // « If you specify DisplayStyle as 'tile', then the FaceColor property
        // is set to 'flat' » (page histogram2).
        const std::string style = mot(nom, v, {"bar3", "tile"});
        texte("displaystyle", style);
        if (style == "tile") texte("facecolor", "flat");
        tracerPlan(it, s);
    } else if (n == "showemptybins") {
        texte("showemptybins", lireMarche(nom, v) ? "on" : "off");
        tracerPlan(it, s);
    } else if (n == "facecolor") {
        const std::string c = couleurOuMot(nom, v, {"auto", "flat", "none"});
        texte("facecolor", c);
        s.modeFaces = c == "auto" ? "flat" : c;
        tracerPlan(it, s);
    } else if (n == "edgecolor") {
        const std::string c = couleurOuMot(nom, v, {"auto", "none"});
        texte("edgecolor", c);
        s.modeAretes = c == "auto" ? "flat" : c;
    } else if (n == "facealpha") {
        s.opacite = fraction(nom, v);
    } else if (n == "edgealpha") {
        s.propres["edgealpha"] = Valeur::scalaire(fraction(nom, v));
    } else if (n == "values") {
        lectureSeule(nom);
    } else {
        return false;
    }
    return true;
}

// --- barres d'erreur ----------------------------------------------------------

std::vector<double>* ecartsDe(Serie& s, const std::string& n) {
    if (n == "ynegativedelta" || n == "ldata") return &s.ecarts[0];
    if (n == "ypositivedelta" || n == "udata") return &s.ecarts[1];
    if (n == "xnegativedelta") return &s.ecarts[2];
    if (n == "xpositivedelta") return &s.ecarts[3];
    return nullptr;
}

// --- champ de flèches ------------------------------------------------------------

// Les flèches d'un « quiver » ou d'un « quiver3 », chacune en sept points :
// la hampe, un vide, les deux barbes, un vide.
void tracerFleches(Serie& s) {
    const std::vector<double> x = nombresDe(s, "xdata"), y = nombresDe(s, "ydata"),
                              z = nombresDe(s, "zdata"), u = nombresDe(s, "udata"),
                              v = nombresDe(s, "vdata"), w = nombresDe(s, "wdata");
    const std::size_t n = std::min(std::min(x.size(), y.size()), std::min(u.size(), v.size()));
    const bool espace = !z.empty() && z.size() >= n && w.size() >= n;
    double plusLongue = 0;
    for (std::size_t k = 0; k < n; ++k) {
        const double l = std::sqrt(u[k] * u[k] + v[k] * v[k] + (espace ? w[k] * w[k] : 0));
        if (std::isfinite(l)) plusLongue = std::max(plusLongue, l);
    }
    // AutoScale : la plus longue flèche tient dans une maille de la grille,
    // à AutoScaleFactor près.
    double echelle = 1;
    if (texteDe(s, "autoscale", "on") == "on" && plusLongue > 0) {
        auto pas = [&](std::vector<double> c, double& etendue) {
            c.erase(std::remove_if(c.begin(), c.end(), [](double e) { return !std::isfinite(e); }),
                    c.end());
            std::sort(c.begin(), c.end());
            double p = INFINITY;
            for (std::size_t k = 1; k < c.size(); ++k)
                if (c[k] > c[k - 1]) p = std::min(p, c[k] - c[k - 1]);
            if (!c.empty()) etendue = std::max(etendue, c.back() - c.front());
            return p;
        };
        double etendue = 0;
        double maille = std::min(pas(x, etendue), pas(y, etendue));
        if (espace) maille = std::min(maille, pas(z, etendue));
        // Des points sans grille : la maille d'un carré qui en aurait autant.
        const double carre = etendue / std::max(1.0, std::sqrt((double)n));
        if (!std::isfinite(maille) || maille < 1e-6 * carre) maille = carre > 0 ? carre : 1;
        echelle = scalaireDe(s, "autoscalefactor", 0.9) * maille / plusLongue;
    }
    s.propres["scalefactor"] = Valeur::scalaire(echelle);
    const double tete = scalaireDe(s, "maxheadsize", 0.2);
    const bool barbes = texteDe(s, "showarrowhead", "on") == "on" && tete > 0;
    const std::string pose = texteDe(s, "alignment", "tail");
    const double recul = pose == "head" ? 1.0 : pose == "center" ? 0.5 : 0.0;
    s.x.clear();
    s.y.clear();
    s.z.clear();
    auto poser = [&](double px, double py, double pz) {
        s.x.push_back(px);
        s.y.push_back(py);
        if (espace) s.z.push_back(pz);
    };
    for (std::size_t k = 0; k < n; ++k) {
        const double d[3] = {u[k] * echelle, v[k] * echelle, espace ? w[k] * echelle : 0};
        const double o[3] = {x[k] - recul * d[0], y[k] - recul * d[1],
                             (espace ? z[k] : 0) - recul * d[2]};
        const double l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        poser(o[0], o[1], o[2]);
        poser(o[0] + d[0], o[1] + d[1], o[2] + d[2]);
        poser(NAN, NAN, NAN);
        if (barbes && l > 0) {
            // La normale à la flèche : dans le plan, ou à plat dans l'espace.
            double t[3] = {-d[1] / l, d[0] / l, 0};
            const double nt = std::hypot(t[0], t[1]);
            if (nt < 1e-6) {
                t[0] = 1;
                t[1] = 0;
            } else {
                t[0] /= nt;
                t[1] /= nt;
            }
            const double c = tete * std::cos(kPi / 7), e = tete * l * std::sin(kPi / 7);
            for (double signe : {1.0, -1.0}) {
                poser(o[0] + d[0] * (1 - c) + signe * e * t[0],
                      o[1] + d[1] * (1 - c) + signe * e * t[1], o[2] + d[2] * (1 - c));
                if (signe > 0) poser(o[0] + d[0], o[1] + d[1], o[2] + d[2]);
            }
        } else {
            for (int i = 0; i < 3; ++i) poser(NAN, NAN, NAN);
        }
        poser(NAN, NAN, NAN);
    }
}

bool ecrireFleches(Serie& s, const std::string& nom, const std::string& n, const Valeur& v) {
    if (n == "xdata" || n == "ydata" || n == "zdata" || n == "udata" || n == "vdata" ||
        n == "wdata") {
        vecteurDe(nom, v);
        s.propres[n] = v;
    } else if (n == "autoscale" || n == "showarrowhead") {
        s.propres[n] = marche(lireMarche(nom, v));
    } else if (n == "autoscalefactor" || n == "maxheadsize") {
        s.propres[n] = Valeur::scalaire(fini(nom, v));
    } else if (n == "alignment") {
        s.propres[n] = Valeur::texte(mot(nom, v, {"tail", "center", "head"}));
    } else if (n == "scalefactor") {
        lectureSeule(nom);
    } else {
        return false;
    }
    tracerFleches(s);
    return true;
}

// --- rectangle ----------------------------------------------------------------------

void tracerRectangle(Serie& s) {
    std::vector<double> p = nombresDe(s, "position"), c = nombresDe(s, "curvature");
    if (p.size() != 4) p = {0, 0, 1, 1};
    double cx = 0, cy = 0;
    if (c.size() == 1)   // la même longueur courbe sur tous les côtés
        cx = cy = c[0] * std::min(p[2], p[3]) / 2;
    else if (c.size() == 2) {
        cx = c[0] * p[2] / 2;
        cy = c[1] * p[3] / 2;
    }
    const double x0 = p[0], y0 = p[1], x1 = p[0] + p[2], y1 = p[1] + p[3];
    s.x.clear();
    s.y.clear();
    auto poser = [&](double x, double y) {
        s.x.push_back(x);
        s.y.push_back(y);
    };
    if (cx <= 0 || cy <= 0) {
        poser(x0, y0);
        poser(x1, y0);
        poser(x1, y1);
        poser(x0, y1);
        poser(x0, y0);
        return;
    }
    const double coins[4][2] = {{x1 - cx, y1 - cy}, {x0 + cx, y1 - cy}, {x0 + cx, y0 + cy},
                                {x1 - cx, y0 + cy}};
    for (int q = 0; q < 4; ++q)
        for (int k = 0; k < 20; ++k) {
            const double t = kPi / 2 * (q + k / 19.0);
            poser(coins[q][0] + cx * std::cos(t), coins[q][1] + cy * std::sin(t));
        }
    poser(s.x[0], s.y[0]);
}

bool lireRectangle(const Serie& s, const std::string& n, Valeur& sortie) {
    if (n == "position" || n == "curvature") {
        std::vector<double> v = nombresDe(s, n.c_str());
        if (v.empty()) v = n == "position" ? std::vector<double>{0, 0, 1, 1}
                                           : std::vector<double>{0, 0};
        if (v.size() == 1) v.push_back(v[0]);
        sortie = Valeur::ligne(v);
    } else if (n == "facecolor") {
        sortie = couleurLue(s.couleur);
    } else if (n == "edgecolor") {
        sortie = couleurLue(s.couleurBord);
    } else if (n == "facealpha") {
        sortie = Valeur::scalaire(s.opacite);
    } else {
        return false;
    }
    return true;
}

bool ecrireRectangle(Serie& s, const std::string& nom, const std::string& n, const Valeur& v) {
    if (n == "position") {
        const std::vector<double> p = vecteurDe(nom, v);
        if (p.size() != 4 || !(p[2] >= 0) || !(p[3] >= 0))
            refuser(nom, "a four-element vector [x y w h] with nonnegative width and height");
        s.propres[n] = Valeur::ligne(p);
    } else if (n == "curvature") {
        const std::vector<double> c = vecteurDe(nom, v);
        const bool bon = (c.size() == 1 || c.size() == 2) &&
                         std::all_of(c.begin(), c.end(), [](double e) { return e >= 0 && e <= 1; });
        if (!bon) refuser(nom, "a scalar or a two-element vector of values from 0 to 1");
        s.propres[n] = Valeur::ligne(c);
    } else if (n == "facecolor") {
        s.couleur = couleurOuMot(nom, v, {"none"});
        s.modeFaces = s.couleur;
        return true;
    } else if (n == "edgecolor") {
        s.couleurBord = s.modeAretes = couleurOuMot(nom, v, {"none"});
        return true;
    } else if (n == "facealpha") {
        s.opacite = fraction(nom, v);
        return true;
    } else {
        return false;
    }
    tracerRectangle(s);
    return true;
}

// --- lignes de niveau --------------------------------------------------------------------

bool ecrireContour(Interpreteur& it, Axes& a, Serie& s, const std::string& nom,
                   const std::string& n, const Valeur& v) {
    auto membres = [&](auto f) {
        const int maitre = s.identifiant;
        for (auto& autre : a.series)
            if ((autre.identifiant == maitre || autre.maitre == maitre) &&
                autre.genre == GenreTrace::Ligne)
                f(autre);
    };
    if (n == "linewidth") {
        const double l = fini(nom, v);
        if (!(l > 0)) refuser(nom, "a positive scalar");
        membres([&](Serie& m) { m.epaisseur = l; });
    } else if (n == "linestyle") {
        const std::string t = mot(nom, v, {"-", "--", ":", "-.", "none"});
        membres([&](Serie& m) { m.style = t; });
    } else if (n == "edgecolor" || n == "linecolor") {
        const std::string c = couleurOuMot(nom, v, {"flat", "none"});
        s.propres["edgecolor"] = Valeur::texte(c);
        membres([&](Serie& m) {
            m.couleurIndexee = c == "flat";
            if (c != "flat") m.couleur = c;
        });
    } else if (n == "facecolor") {
        const std::string c = mot(nom, v, {"flat", "none"});
        s.propres["facecolor"] = Valeur::texte(c);
        retracerContour(it, a, s.identifiant);
    } else if (n == "xdata" || n == "ydata" || n == "zdata") {
        vecteurDe(nom, v);
        if (n == "zdata" && (v.nlignes() < 2 || v.ncolonnes() < 2))
            refuser(nom, "at least a 2x2 matrix");
        s.propres[n] = v;
        if (texteDe(s, "levellistmode", "auto") == "auto") s.propres.erase("levellist");
        retracerContour(it, a, s.identifiant);
    } else if (n == "levellist") {
        std::vector<double> l = vecteurDe(nom, v);
        std::sort(l.begin(), l.end());
        s.propres["levellist"] = Valeur::ligne(l);
        s.propres["levellistmode"] = Valeur::texte("manual");
        retracerContour(it, a, s.identifiant);
    } else if (n == "showtext") {
        s.propres["showtext"] = Valeur::texte(mot(nom, v, {"on", "off"}));
        retracerContour(it, a, s.identifiant);
    } else if (n == "levellistmode") {
        s.propres["levellistmode"] = Valeur::texte(mot(nom, v, {"auto", "manual"}));
        if (texteDe(s, "levellistmode", "") == "auto") s.propres.erase("levellist");
        retracerContour(it, a, s.identifiant);
    } else if (n == "levelstep") {
        const double pas = fini(nom, v);
        if (!(pas >= 0)) refuser(nom, "a nonnegative scalar");
        if (pas == 0) {   // la valeur d'office : MatLibre choisit les niveaux
            s.propres.erase("levelstep");
            s.propres.erase("levellist");
            s.propres["levellistmode"] = Valeur::texte("auto");
            retracerContour(it, a, s.identifiant);
            return true;
        }
        // Les multiples du pas qui tombent entre le bas et le haut de ZData.
        double bas = INFINITY, haut = -INFINITY;
        for (double z : nombresDe(s, "zdata"))
            if (std::isfinite(z)) {
                bas = std::min(bas, z);
                haut = std::max(haut, z);
            }
        if ((haut - bas) / pas > 10000) refuser(nom, "large enough to give 10000 levels or fewer");
        std::vector<double> l;
        for (double k = std::ceil(bas / pas); k * pas <= haut; ++k) l.push_back(k * pas);
        s.propres["levelstep"] = Valeur::scalaire(pas);
        s.propres["levellist"] = Valeur::ligne(l);
        s.propres["levellistmode"] = Valeur::texte("manual");
        retracerContour(it, a, s.identifiant);
    } else if (n == "contourmatrix") {
        lectureSeule(nom);
    } else {
        return false;
    }
    return true;
}

// --- nuage, aire, tiges ------------------------------------------------------------------

bool lireNuage(const Serie& s, const std::string& n, Valeur& sortie) {
    if (n == "sizedata") {
        sortie = s.airesPoints.empty() ? Valeur::scalaire(s.tailleMarqueur * s.tailleMarqueur)
                                       : ligneDe(s.airesPoints);
        if (s.airesPoints.size() == 1) sortie = Valeur::scalaire(s.airesPoints[0]);
    } else if (n == "cdata") {
        if (!s.couleursPoints.empty()) {
            const int m = (int)s.couleursPoints.size();
            sortie = Valeur::matrice(m, 3);
            for (int k = 0; k < m; ++k) {
                const Valeur t = couleurLue(s.couleursPoints[(std::size_t)k]);
                for (int c = 0; c < 3 && t.nelem() == 3; ++c)
                    sortie.re[(std::size_t)(k + c * m)] = t.re[(std::size_t)c];
            }
        } else {
            sortie = s.valeursCouleurPoints.empty() ? couleurLue(s.couleur)
                                                    : ligneDe(s.valeursCouleurPoints);
        }
    } else if (n == "markeredgecolor" && s.couleurBordMarqueur.empty()) {
        sortie = Valeur::texte("flat");
    } else if (n == "markerfacecolor" && s.pointsRemplis &&
               (s.couleurFaceMarqueur == "none" || s.couleurFaceMarqueur == "flat")) {
        sortie = Valeur::texte("flat");
    } else if (n == "markerfacealpha" || n == "markeredgealpha") {
        sortie = Valeur::scalaire(scalaireDe(s, n.c_str(), 1));
    } else {
        return false;
    }
    return true;
}

bool ecrireNuage(Serie& s, const std::string& nom, const std::string& n, const Valeur& v) {
    if (n == "sizedata") {
        const std::vector<double> t = vecteurDe(nom, v);
        for (double e : t)
            if (!(e > 0)) refuser(nom, "positive");
        if (t.size() > 1 && t.size() != s.x.size())
            refuser(nom, "a scalar or a vector of the same length as XData");
        s.airesPoints = t;
    } else if (n == "cdata") {
        const std::vector<double> c = vecteurDe(nom, v);
        const std::size_t m = (std::size_t)v.nlignes();
        if (v.ncolonnes() == 3 && (m == 1 || m == s.x.size())) {
            std::vector<std::string> couleurs;
            for (std::size_t k = 0; k < m; ++k) {
                couleurs.push_back(
                    couleurDepuisValeur(Valeur::ligne({c[k], c[k + m], c[k + 2 * m]})));
                if (couleurs.back().empty()) refuser(nom, "RGB triplets with values from 0 to 1");
            }
            s.valeursCouleurPoints.clear();
            s.couleursPoints.clear();
            if (m == 1) {
                s.couleur = couleurs[0];
                s.rangCouleur = 0;
            } else {
                s.couleursPoints = couleurs;
            }
        } else if (c.size() == s.x.size()) {
            s.couleursPoints.clear();
            s.valeursCouleurPoints = c;
        } else {
            refuser(nom, "an RGB triplet, a matrix of RGB triplets, or a vector with one value "
                         "per point");
        }
    } else if (n == "markerfacecolor") {
        const std::string c = couleurOuMot(nom, v, {"none", "flat", "auto"});
        s.pointsRemplis = c == "flat";
        s.couleurFaceMarqueur = c;
    } else if (n == "markeredgecolor") {
        const std::string c = couleurOuMot(nom, v, {"flat", "none"});
        s.couleurBordMarqueur = c == "flat" ? std::string() : c;
    } else if (n == "markerfacealpha" || n == "markeredgealpha") {
        s.propres[n] = Valeur::scalaire(fraction(nom, v));
    } else {
        return false;
    }
    return true;
}

bool lireAire(const Serie& s, const std::string& n, Valeur& sortie) {
    if (n == "facecolor") sortie = couleurLue(s.couleur);
    else if (n == "edgecolor")
        sortie = couleurLue(s.couleurBord.empty() ? "#000000" : s.couleurBord);
    else if (n == "facealpha") sortie = Valeur::scalaire(s.opacite);
    else if (n == "edgealpha") sortie = Valeur::scalaire(scalaireDe(s, "edgealpha", 1));
    else if (n == "basevalue") sortie = Valeur::scalaire(s.pied);
    else return false;
    return true;
}

bool ecrireAire(Axes& a, Serie& s, const std::string& nom, const std::string& n,
                const Valeur& v) {
    if (n == "facecolor") {
        s.couleur = couleurOuMot(nom, v, {"none"});
        s.rangCouleur = 0;
    } else if (n == "edgecolor") {
        s.couleurBord = couleurOuMot(nom, v, {"none"});
    } else if (n == "facealpha") {
        s.opacite = fraction(nom, v);
    } else if (n == "edgealpha") {
        s.propres[n] = Valeur::scalaire(fraction(nom, v));
    } else if (n == "basevalue") {
        // Une seule ligne de base pour les aires tracées ensemble.
        const double pied = fini(nom, v);
        for (auto& autre : a.series)
            if (autre.genre == GenreTrace::Aire && autre.lotBarres == s.lotBarres) autre.pied = pied;
    } else if (n == "xdata" || n == "ydata") {
        (n == "xdata" ? s.xVraies : s.yVraies) = vecteurDe(nom, v);
        disposerAires(a, s.lotBarres);
    } else {
        return false;
    }
    return true;
}

}  // namespace

void disposerAires(Axes& a, int lot) {
    std::vector<double> haut;
    bool premiere = true;
    for (auto& s : a.series) {
        if (s.genre != GenreTrace::Aire || s.lotBarres != lot) continue;
        s.x = s.xVraies;
        s.y = s.yVraies;
        s.basesBarres.clear();
        if (!premiere) {
            haut.resize(std::max(haut.size(), s.y.size()), 0.0);
            s.basesBarres.assign(haut.begin(), haut.begin() + (std::ptrdiff_t)s.y.size());
            for (std::size_t k = 0; k < s.y.size(); ++k) s.y[k] += haut[k];
        }
        haut = s.y;
        for (double& h : haut)
            if (!std::isfinite(h)) h = 0;
        premiere = false;
    }
}

void disposerBarres(Axes& a, int lot) {
    std::vector<Serie*> barres;
    for (auto& s : a.series)
        if (s.genre == GenreTrace::Barres && s.lotBarres == lot) barres.push_back(&s);
    if (barres.empty()) return;
    const std::size_t n = barres.size();
    // Groupées : le groupe occupe min(0,8, n/(n+1,5)) de l'écart, partagé
    // entre ses n barres, comme le fait MATLAB.
    const double groupe =
        n > 1 && !barres[0]->empilees ? std::min(0.8, (double)n / ((double)n + 1.5)) : 0.0;
    std::vector<double> hautPositif, hautNegatif;
    for (std::size_t c = 0; c < n; ++c) {
        Serie& s = *barres[c];
        const std::size_t m = s.yVraies.size();
        const double ecart = ecartBarres(s.xVraies);
        double decalage = 0;
        s.largeurBarre = s.largeurVoulue;
        if (groupe > 0) {
            decalage = (-groupe / 2 + ((double)c + 0.5) * groupe / (double)n) * ecart;
            s.largeurBarre = groupe / (double)n * s.largeurVoulue / 0.8;
        }
        s.x = s.xVraies;
        for (double& x : s.x) x += decalage;
        s.y = s.yVraies;
        s.basesBarres.clear();
        if (!s.empilees) {
            if (s.pied != 0) s.basesBarres.assign(m, s.pied);
            continue;
        }
        hautPositif.resize(std::max(hautPositif.size(), m), s.pied);
        hautNegatif.resize(std::max(hautNegatif.size(), m), s.pied);
        for (std::size_t k = 0; k < m; ++k) {
            double& haut = s.yVraies[k] >= 0 ? hautPositif[k] : hautNegatif[k];
            s.basesBarres.push_back(haut);
            if (std::isfinite(s.yVraies[k])) haut += s.yVraies[k];
            s.y[k] = std::isfinite(s.yVraies[k]) ? haut : s.yVraies[k];
        }
    }
}

void remplirHistogramme(Interpreteur& it, Serie& s, const Valeur& donnees) {
    s.propres["data"] = donnees;
    classer(it, s);
}

void retracerObjet(Serie& s) {
    if (s.sorte == "quiver") tracerFleches(s);
    if (s.sorte == "rectangle") tracerRectangle(s);
}

namespace {
// Ce qu'un Quiver ou un Contour n'a pas encore écrit (pages « Quiver
// Properties » et « Contour Properties »).
bool parDefaut(const std::string& type, const std::string& n, Valeur& sortie) {
    static const std::map<std::string, const char*> textes{
        {"quiver.autoscale", "on"}, {"quiver.showarrowhead", "on"}, {"quiver.alignment", "tail"},
        {"contour.showtext", "off"}, {"functioncontour.showtext", "off"}};
    static const std::map<std::string, double> nombres{{"quiver.autoscalefactor", 0.9},
                                                       {"quiver.maxheadsize", 0.2},
                                                       {"contour.levelstep", 0},
                                                       {"functioncontour.levelstep", 0}};
    const std::string cle = type + "." + n;
    if (textes.count(cle)) sortie = Valeur::texte(textes.at(cle));
    else if (nombres.count(cle)) sortie = Valeur::scalaire(nombres.at(cle));
    else if (type == "quiver" && (n == "zdata" || n == "wdata")) sortie = Valeur::vide();
    else return false;
    return true;
}
}  // namespace

bool estTraceDeFonction(const std::string& type) {
    return type == "functionline" || type == "parameterizedfunctionline" ||
           type == "implicitfunctionline" || type == "functioncontour" ||
           type == "functionsurface" || type == "parameterizedfunctionsurface";
}

bool lirePropre(const Serie& s, const std::string& nom, Valeur& sortie) {
    const std::string type = sorteTrace(s).type, n = enMinuscules(nom);
    if (type == "bar") return lireBarres(s, n, sortie);
    if (type == "histogram") return lireHistogramme(s, n, sortie);
    if (type == "histogram2") return lirePlan(s, n, sortie);
    if (type == "scatter") return lireNuage(s, n, sortie);
    if (type == "area") return lireAire(s, n, sortie);
    if (type == "rectangle") return lireRectangle(s, n, sortie);
    if (type == "errorbar") {
        if (n == "capsize") {
            sortie = Valeur::scalaire(s.tailleCapuchon);
            return true;
        }
        const std::vector<double>* e = ecartsDe(const_cast<Serie&>(s), n);
        if (!e) return false;
        sortie = ligneDe(*e);
        return true;
    }
    if (type == "stem" && n == "basevalue") {
        sortie = Valeur::scalaire(s.pied);
        return true;
    }
    if ((type == "contour" && n == "edgecolor") ||
        ((type == "contour" || type == "functioncontour") && n == "linecolor")) {
        sortie = couleurLue(texteDe(s, "edgecolor", "flat"));
        return true;
    }
    if (type == "functioncontour") {
        if (n == "fill") {
            sortie = Valeur::texte(texteDe(s, "facecolor", "none") == "none" ? "off" : "on");
            return true;
        }
        if (n == "edgecolor" || n == "facecolor") return false;
        // Des matrices, à la différence d'un Contour.
        if (n == "xdata" || n == "ydata") {
            const std::vector<double> v = nombresDe(s, n.c_str());
            const auto z = s.propres.find("zdata");
            const int l = z == s.propres.end() ? 0 : z->second.nlignes();
            const int c = z == s.propres.end() ? 0 : z->second.ncolonnes();
            if ((int)v.size() == (n == "xdata" ? c : l)) {
                sortie = Valeur::matrice(l, c);
                for (int j = 0; j < c; ++j)
                    for (int i = 0; i < l; ++i)
                        sortie.re[(std::size_t)(i + j * l)] = v[(std::size_t)(n == "xdata" ? j : i)];
                return true;
            }
        }
    }
    if (type == "quiver" || type == "contour" || estTraceDeFonction(type)) {
        const auto trouve = s.propres.find(n);
        if (trouve == s.propres.end()) return parDefaut(type, n, sortie);
        sortie = trouve->second;
        return true;
    }
    return false;
}

bool ecrirePropre(Interpreteur& it, Axes& a, Serie& s, const std::string& nom,
                  const Valeur& v) {
    const std::string type = sorteTrace(s).type, n = enMinuscules(nom);
    if (type == "bar") return ecrireBarres(a, s, nom, n, v);
    if (type == "histogram") return ecrireHistogramme(it, s, nom, n, v);
    if (type == "histogram2") return ecrirePlan(it, s, nom, n, v);
    if (type == "scatter") return ecrireNuage(s, nom, n, v);
    if (type == "area") return ecrireAire(a, s, nom, n, v);
    if (type == "rectangle") return ecrireRectangle(s, nom, n, v);
    if (type == "quiver") return ecrireFleches(s, nom, n, v);
    if (type == "contour") return ecrireContour(it, a, s, nom, n, v);
    if (type == "functioncontour") {
        if (n == "xdata" || n == "ydata" || n == "zdata") lectureSeule(nom);
        if (n == "edgecolor" || n == "facecolor") return false;
        if (n == "fill")
            return ecrireContour(it, a, s, nom, "facecolor",
                                 Valeur::texte(mot(nom, v, {"on", "off"}) == "on" ? "flat" : "none"));
        if (ecrireContour(it, a, s, nom, n, v)) return true;
    }
    if (type == "errorbar") {
        if (n == "capsize") {
            const double t = fini(nom, v);
            if (!(t >= 0)) refuser(nom, "a nonnegative scalar");
            s.tailleCapuchon = t;
            return true;
        }
        std::vector<double>* e = ecartsDe(s, n);
        if (!e) return false;
        *e = vecteurDe(nom, v);
        return true;
    }
    if (type == "stem" && n == "basevalue") {
        s.pied = fini(nom, v);
        return true;
    }
    // Ce que ces objets ont calculé une fois pour toutes ici.
    if (s.propres.count(n) ||
        (estTraceDeFonction(type) && (n == "xdata" || n == "ydata" || n == "zdata")))
        lectureSeule(nom);
    return false;
}

// Des propriétés communes à presque tous les objets, celles que la page de
// certains n'a pas.
bool communeAbsente(const Serie& s, const std::string& nom) {
    static const std::map<std::string, std::string> absentes{
        {"constantline", " clipping affectautolimits "},
        {"constantregion", " clipping affectautolimits "},
        {"functionsurface", " clipping "},
        {"parameterizedfunctionsurface", " clipping "},
        {"light", " clipping affectautolimits annotation displayname seriesindex "},
        {"image", " annotation displayname seriesindex "},
        {"text", " annotation displayname "},
        {"rectangle", " annotation displayname "}};
    const auto liste = absentes.find(sorteTrace(s).type);
    return liste != absentes.end() &&
           liste->second.find(" " + enMinuscules(nom) + " ") != std::string::npos;
}

bool proprieteAdmise(const Serie& s, const std::string& nom) {
    // Les propriétés que ecrireLigne et lireLigne connaissent pour toutes
    // les séries, et les sortes d'objets qui n'en ont pas certaines (listes
    // des pages « ... Properties »).
    static const std::map<std::string, std::string> absentes{
        {"bar", " color marker markersize markerfacecolor markeredgecolor zdata string position "
                "horizontalalignment verticalalignment "},
        {"histogram", " color marker markersize markerfacecolor markeredgecolor xdata ydata zdata "
                      "string position interpreter fontsize horizontalalignment "
                      "verticalalignment "},
        {"histogram2", " color marker markersize markerfacecolor markeredgecolor cdata xdata "
                       "ydata zdata string position interpreter fontsize horizontalalignment "
                       "verticalalignment "},
        {"area", " color marker markersize markerfacecolor markeredgecolor zdata string position "
                 "interpreter fontsize horizontalalignment verticalalignment "},
        {"scatter", " color linestyle markersize string position interpreter fontsize "
                    "horizontalalignment verticalalignment "},
        {"errorbar", " zdata string position interpreter fontsize horizontalalignment "
                     "verticalalignment "},
        {"contour", " color marker markersize markerfacecolor markeredgecolor string position "
                    "interpreter fontsize horizontalalignment verticalalignment "},
        {"functioncontour", " color marker markersize markerfacecolor markeredgecolor edgecolor "
                            "facecolor facealpha edgealpha string position interpreter fontsize "
                            "horizontalalignment verticalalignment "}};
    // Pour d'autres sortes, ce qu'elles ont, d'après les mêmes pages.
    static const std::map<std::string, std::string> presentes{
        {"surface",
         " facecolor facealpha facelighting backfacelighting edgecolor "
         "edgealpha linestyle linewidth edgelighting marker markersize "
         "markeredgecolor markerfacecolor xdata ydata zdata cdata "
         "cdatamapping alphadata alphadatamapping vertexnormals "
         "vertexnormalsmode facenormals facenormalsmode ambientstrength "
         "diffusestrength specularstrength specularexponent "
         "specularcolorreflectance displayname "},
        {"image",
         " cdata cdatamapping alphadata alphadatamapping interpolation xdata "
         "ydata "},
        {"patch",
         " facecolor edgecolor cdata seriesindex facevertexcdata "
         "cdatamapping facealpha edgealpha facevertexalphadata "
         "alphadatamapping linestyle linewidth marker markersize "
         "markeredgecolor markerfacecolor faces vertices xdata ydata zdata "
         "vertexnormals vertexnormalsmode facenormals facenormalsmode "
         "facelighting backfacelighting edgelighting ambientstrength "
         "diffusestrength specularstrength specularexponent "
         "specularcolorreflectance displayname "},
        {"text",
         " string color interpreter seriesindex fontname fontsize fontweight "
         "fontangle fontunits rotation edgecolor backgroundcolor linestyle "
         "linewidth margin position extent units horizontalalignment "
         "verticalalignment "},
        {"constantline",
         " value interceptaxis layer label labelhorizontalalignment "
         "labelverticalalignment labelorientation interpreter labelcolor "
         "labelcolormode color linestyle linewidth alpha seriesindex "
         "fontname fontsize fontweight fontangle displayname "},
        {"constantregion",
         " value interceptaxis layer facecolor edgecolor facealpha edgealpha "
         "linestyle linewidth seriesindex displayname "},
        {"functionsurface",
         " facecolor facealpha linestyle linewidth edgecolor edgealpha "
         "marker markersize markeredgecolor markerfacecolor xdata ydata "
         "zdata ambientstrength diffusestrength specularcolorreflectance "
         "specularexponent specularstrength displayname "},
        {"parameterizedfunctionsurface",
         " facecolor facealpha linestyle linewidth edgecolor edgealpha "
         "marker markersize markeredgecolor markerfacecolor xdata ydata "
         "zdata ambientstrength diffusestrength specularcolorreflectance "
         "specularexponent specularstrength displayname "},
        {"animatedline",
         " color linestyle linewidth seriesindex maximumnumpoints marker "
         "markersize markeredgecolor markerfacecolor displayname "},
        {"rectangle",
         " facecolor edgecolor facealpha linestyle linewidth seriesindex "
         "curvature position "},
        {"light",
         " color style position "}};
    const std::string type = sorteTrace(s).type, cherche = " " + enMinuscules(nom) + " ";
    const auto propres = presentes.find(type);
    if (propres != presentes.end())
        return cherche == " userdata " || cherche == " parent " || cherche == " children " ||
               propres->second.find(cherche) != std::string::npos;
    const auto liste = absentes.find(type);
    if (liste != absentes.end())
        return liste->second.find(cherche) == std::string::npos;
    if (type == "line" || type == "stem" || type == "stair" || type == "quiver" ||
        (estTraceDeFonction(type) && s.genre == GenreTrace::Ligne)) {
        const std::string sans =
            " string position interpreter fontsize horizontalalignment verticalalignment ";
        return sans.find(cherche) == std::string::npos;
    }
    return true;
}

}  // namespace matlibre
