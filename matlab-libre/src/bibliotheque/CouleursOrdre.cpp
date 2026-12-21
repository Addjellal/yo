// CouleursOrdre.cpp — colororder : l'ordre dans lequel les courbes d'un axe
// prennent leurs couleurs, et la propriété ColorOrder qui le porte.
//
// Page « colororder » de MathWorks : l'ordre donné à une figure vaut pour
// tous ses axes ; les courbes déjà tracées qui ont pris leur couleur dans
// l'ordre changent de couleur ; une couleur donnée au tracé reste, et ne
// consomme pas de rang.
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

std::string hexaDe(const double* rvb) {
    int c[3];
    for (int k = 0; k < 3; ++k)
        c[k] = (int)(std::fmin(1.0, std::fmax(0.0, rvb[k])) * 255.0 + 0.5);
    char tampon[8];
    std::snprintf(tampon, sizeof tampon, "#%02X%02X%02X", c[0], c[1], c[2]);
    return tampon;
}

const std::vector<double>& ordreDe(const Axes& a) {
    return a.ordreCouleurs.size() >= 3 ? a.ordreCouleurs : ordreCouleursParDefaut();
}

}  // namespace

// La palette « gem » de la page, dans ses valeurs d'avant R2025a.
const std::vector<double>& ordreCouleursParDefaut() {
    static const std::vector<double> gem = {
        0.0000, 0.4470, 0.7410, 0.8500, 0.3250, 0.0980, 0.9290, 0.6940, 0.1250, 0.4940, 0.1840,
        0.5560, 0.4660, 0.6740, 0.1880, 0.3010, 0.7450, 0.9330, 0.6350, 0.0780, 0.1840};
    return gem;
}

std::string couleurOrdre(const Axes& a, std::size_t rang) {
    const auto& ordre = ordreDe(a);
    return hexaDe(&ordre[3 * (rang % (ordre.size() / 3))]);
}

std::string couleurCote(const Axes& a, int cote) { return couleurOrdre(a, cote == 1 ? 1 : 0); }

std::size_t rangCouleurSuivant(const Axes& a) {
    if (a.rangCouleurImpose > 0) return (std::size_t)a.rangCouleurImpose - 1;
    std::size_t n = 0;
    for (const auto& s : a.series)
        if (s.rangCouleur > 0) ++n;
    return n;
}

void couleurAutomatique(Axes& a, Serie& s) {
    const std::size_t rang = rangCouleurSuivant(a);
    s.couleur = couleurOrdre(a, rang);
    // Une fois ColorOrderIndex écrit, les séries ne suivent plus l'ordre
    // (page Axes Properties, NextSeriesIndex).
    if (a.rangCouleurImpose > 0) ++a.rangCouleurImpose;
    else s.rangCouleur = (int)rang + 1;
}

void poserOrdreCouleurs(Axes& a, const std::vector<double>& ordre) {
    a.ordreCouleurs = ordre;
    // Écrire ColorOrderIndex d'abord garde leurs couleurs aux tracés.
    if (a.rangCouleurImpose > 0) return;
    for (auto& s : a.series)
        if (s.rangCouleur > 0)
            s.couleur = a.deuxOrdonnees ? couleurCote(a, s.cote)
                                        : couleurOrdre(a, (std::size_t)s.rangCouleur - 1);
}

std::vector<double> ordreCouleursDepuis(const Valeur& v) {
    std::vector<std::string> noms;
    if (v.classe == Classe::Cellule) {
        for (const auto& c : v.cellules) noms.push_back(c.versTexte());
    } else if (v.estChaine()) {
        noms = v.chaines;
    } else if (v.estTexte()) {
        noms.push_back(v.versTexte());
    } else {
        const int m = v.nlignes();
        bool valide = v.estNumerique() && v.dims.size() == 2 && v.ncolonnes() == 3 && m > 0;
        std::vector<double> r;
        for (int l = 0; valide && l < m; ++l)
            for (int c = 0; c < 3; ++c) {
                const double x = v.re[(std::size_t)l + (std::size_t)c * (std::size_t)m];
                valide = valide && x >= 0 && x <= 1;
                r.push_back(x);
            }
        if (!valide)
            erreur("MATLAB:colororder:InvalidColorOrder",
                   "Color order must be a matrix of RGB triplets with values between 0 and 1, "
                   "a palette name, or color names and hexadecimal codes.");
        return r;
    }
    if (noms.size() == 1) {
        std::string nom = noms[0];
        for (auto& c : nom) c = (char)std::tolower((unsigned char)c);
        if (nom == "default" || nom == "gem") return ordreCouleursParDefaut();
        // Les valeurs de « reef » sont un exemple de la page orderedcolors.
        if (nom == "reef")
            return {0.8660, 0.3290, 0,      0.3290, 0.7130, 1.0000, 0.0660, 0.4430, 0.7450,
                    0.9960, 0.5640, 0.2620, 0.4540, 0.9210, 0.8540, 0,      0.6390, 0.6390};
        // Les pages montrent les autres palettes en image, sans leurs valeurs.
        for (const char* autre : {"gem12", "glow", "glow12", "sail", "meadow", "dye", "earth"})
            if (nom == autre)
                erreur("MatLibre:colororder:palette",
                       "The '" + nom + "' palette is not available in MatLibre: its colors are "
                       "not documented. Specify an RGB matrix instead.");
    }
    std::vector<double> r;
    for (const auto& nom : noms) {
        const std::string hexa = couleurDepuisValeur(Valeur::texte(nom));
        unsigned c[3] = {0, 0, 0};
        const bool lu =
            hexa.size() == 7 && std::sscanf(hexa.c_str() + 1, "%2x%2x%2x", &c[0], &c[1], &c[2]) == 3;
        if (lu) {
            for (unsigned x : c) r.push_back(x / 255.0);
        } else if (hexa.size() == 4 &&
                   std::sscanf(hexa.c_str() + 1, "%1x%1x%1x", &c[0], &c[1], &c[2]) == 3) {
            for (unsigned x : c) r.push_back(x / 15.0);
        } else {
            erreur("MATLAB:colororder:InvalidColorOrder", "Invalid color name '" + nom + "'.");
        }
    }
    if (r.empty())
        erreur("MATLAB:colororder:InvalidColorOrder", "Color order must not be empty.");
    return r;
}

Valeur ordreCouleursEnValeur(const std::vector<double>& ordre) {
    const int m = (int)(ordre.size() / 3);
    Valeur v = Valeur::matrice(m, 3);
    for (int l = 0; l < m; ++l)
        for (int c = 0; c < 3; ++c)
            v.re[(std::size_t)l + (std::size_t)c * (std::size_t)m] =
                ordre[3 * (std::size_t)l + (std::size_t)c];
    return v;
}

namespace {

std::vector<Valeur> fnColororder(Interpreteur& it, Arguments args, int nargout) {
    exigerArguments(args, 0, 2, "colororder");
    std::shared_ptr<Figure> figure;
    std::shared_ptr<Axes> axe;
    std::size_t k = 0;
    if (!args.empty() && args[0].classe == Classe::Objet) {
        const Valeur& p = args[0];
        if (!p.aChamp("NumeroFigure") || p.nelem() != 1 || p.aChamp("NumeroSerie"))
            erreur("MATLAB:colororder:InvalidTarget", "Target must be a figure or an axes.");
        const auto trouve = it.figures.find((int)p.champ("NumeroFigure").scal());
        if (trouve == it.figures.end() || !trouve->second)
            erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
        figure = trouve->second;
        const int identifiant = p.aChamp("NumeroAxe") ? (int)p.champ("NumeroAxe").scal() : 0;
        if (p.nomObjet != "matlab.ui.Figure") {
            for (const auto& a : figure->axes)
                if (a && a->identifiant == identifiant) axe = a;
            if (!axe) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
        }
        k = 1;
    } else if (args.size() == 2) {
        erreur("MATLAB:colororder:InvalidTarget", "Target must be a figure or an axes.");
    }
    if (!figure) figure = figureCourante(it);
    if (k < args.size()) {
        const auto ordre = ordreCouleursDepuis(args[k]);
        if (axe) {
            poserOrdreCouleurs(*axe, ordre);
        } else {
            figure->ordreCouleurs = ordre;
            for (auto& a : figure->axes)
                if (a) poserOrdreCouleurs(*a, ordre);
        }
        if (nargout == 0) return {};
    }
    if (axe) return {ordreCouleursEnValeur(ordreDe(*axe))};
    return {ordreCouleursEnValeur(figure->ordreCouleurs.size() >= 3 ? figure->ordreCouleurs
                                                                    : ordreCouleursParDefaut())};
}

}  // namespace

// orderedcolors(nom) : les couleurs d'une palette, une par ligne.
static std::vector<Valeur> fnOrderedcolors(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 1, 1, "orderedcolors");
    if ((!args[0].estTexte() && !args[0].estChaine()) ||
        !couleurDepuisValeur(args[0]).empty())
        erreur("MATLAB:orderedcolors:InvalidName", "Specify a palette name, such as \"gem\".");
    return {ordreCouleursEnValeur(ordreCouleursDepuis(args[0]))};
}

void enregistrerCouleursOrdre(Interpreteur& it) {
    it.enregistrer("orderedcolors", fnOrderedcolors, "graphique",
                   "orderedcolors  Couleurs d'une palette nommee.");
    it.enregistrer("colororder", fnColororder, "graphique",
                   "colororder  Ordre des couleurs des courbes.");
}

}  // namespace matlibre
