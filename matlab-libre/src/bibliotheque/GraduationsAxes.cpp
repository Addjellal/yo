// GraduationsAxes.cpp — les graduations d'un axe et leurs étiquettes, vues
// des poignées (« ax.XTick ») et des fonctions (« xticks »).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "ObjetsTraces.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

namespace {

// « XTickLabelMode » : l'axe, s'il s'agit des étiquettes, et du mode.
bool decouper(const std::string& nom, char cote, char& axe, bool& textes, bool& mode) {
    std::string n = nom;
    for (auto& c : n) c = (char)std::tolower((unsigned char)c);
    if (n.empty() || (n[0] != 'x' && n[0] != 'y' && n[0] != 'z')) return false;
    axe = n[0] == 'y' ? cote : n[0];
    n.erase(0, 1);
    textes = n == "ticklabel" || n == "ticklabelmode";
    mode = n == "tickmode" || n == "ticklabelmode";
    return textes || mode || n == "tick";
}

Graduations& modifiables(Axes& a, char axe) {
    return const_cast<Graduations&>(graduationsDe(a, axe));
}

std::string nombre(double v) {
    char tampon[32];
    std::snprintf(tampon, sizeof(tampon), "%g", v);
    return tampon;
}

}  // namespace

std::vector<std::string> textesGraduations(const std::string& nom, const Valeur& v) {
    std::vector<std::string> r;
    if (v.classe == Classe::Cellule) {
        for (const auto& c : v.cellules) r.push_back(c.versTexte());
    } else if (v.estChaine()) {
        r.assign(v.chaines.begin(), v.chaines.end());
    } else if (v.estTexte()) {
        // Rangé par colonnes ; les blancs de remplissage s'en vont.
        const std::string t = v.versTexte();
        const std::size_t l = (std::size_t)v.nlignes(), c = l ? t.size() / l : 0;
        for (std::size_t i = 0; i < l; ++i) {
            std::string ligne;
            for (std::size_t j = 0; j < c; ++j) ligne += l == 1 ? t[j] : t[i + j * l];
            if (l > 1) ligne.erase(ligne.find_last_not_of(' ') + 1);
            r.push_back(ligne);
        }
    } else if (v.estNumerique()) {
        for (double x : v.re) r.push_back(nombre(x));
    } else {
        erreur("MATLAB:hg:InvalidProperty",
               nom + " must be a cell array of character vectors, a string array, or numbers.");
    }
    return r;
}

bool lireGraduations(const Axes& a, char cote, const std::string& nom, Valeur& sortie) {
    char axe;
    bool textes, mode;
    if (!decouper(nom, cote, axe, textes, mode)) return false;
    const Graduations& g = graduationsDe(a, axe);
    if (mode) {
        sortie = Valeur::texte((textes ? g.textesImposes : g.placesImposees) ? "manual" : "auto");
    } else if (textes) {
        std::vector<Valeur> c;
        for (const std::string& t : etiquettesMontrees(a, axe)) c.push_back(Valeur::texte(t));
        sortie = Valeur::celluleDims({(int)c.size(), c.empty() ? 0 : 1});
        for (std::size_t k = 0; k < c.size(); ++k) sortie.cellules[k] = c[k];
    } else {
        const std::vector<double> places = graduationsMontrees(a, axe);
        sortie = places.empty() ? Valeur::vide() : Valeur::ligne(places);
    }
    return true;
}

bool ecrireGraduations(Axes& a, char cote, const std::string& nom, const Valeur& v) {
    char axe;
    bool textes, mode;
    if (!decouper(nom, cote, axe, textes, mode)) return false;
    Graduations& g = modifiables(a, axe);
    if (mode) {
        std::string m = v.estTexte() || v.estChaine() ? v.versTexte() : std::string();
        for (auto& c : m) c = (char)std::tolower((unsigned char)c);
        if (m != "auto" && m != "manual")
            erreur("MATLAB:datatypes:InvalidEnumValueFor",
                   "Error setting property '" + nom + "'. Value must be one of: 'auto', 'manual'.");
        // 'manual' fige ce que l'axe montre.
        if (m == "manual") {
            if (textes) g.textes = etiquettesMontrees(a, axe);
            else g.places = graduationsMontrees(a, axe);
        } else if (textes) {
            g.textes.clear();
        } else {
            g.places.clear();
        }
        (textes ? g.textesImposes : g.placesImposees) = m == "manual";
    } else if (textes) {
        g.textes = textesGraduations(nom, v);
        g.textesImposes = true;
    } else {
        std::vector<double> places;
        if (!v.estVide()) {
            if (!v.estNumerique() || (v.nlignes() != 1 && v.ncolonnes() != 1))
                erreur("MATLAB:hg:InvalidProperty", nom + " must be a vector of increasing values.");
            places.assign(v.re.begin(), v.re.end());
        }
        for (std::size_t k = 0; k < places.size(); ++k)
            if (std::isnan(places[k]) || (k > 0 && !(places[k] > places[k - 1])))
                erreur("MATLAB:hg:InvalidProperty", nom + " must be a vector of increasing values.");
        g.places = places;
        g.placesImposees = true;
    }
    return true;
}

}  // namespace matlibre
