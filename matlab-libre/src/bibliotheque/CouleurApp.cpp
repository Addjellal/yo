// CouleurApp.cpp — « uicolorpicker » : un choix de couleur, replié en un petit
// bouton. Sa couleur est dans « valeur », trois nombres de 0 à 1, gardés tels
// qu'on les a donnés.
//
// Les propriétés suivent la page ColorPicker de MathWorks.
#include <cmath>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Erreur.h"

namespace matlibre {
namespace controles {

void preparerCouleur(Controle& c) { c.valeur = {1, 0, 0}; }

std::vector<double> tripletApp(const Valeur& v, const std::string& nom) {
    if (v.estNumerique()) {
        bool bonne = v.nelem() == 3 && !v.estComplexe();
        for (std::size_t k = 0; bonne && k < 3; ++k) bonne = v.re[k] >= 0 && v.re[k] <= 1;
        if (!bonne)
            erreur("MATLAB:hg:ColorSpec_InvalidSpec",
                   "Invalid color specification for property '" + nom + "'.");
        return {v.re[0], v.re[1], v.re[2]};
    }
    const std::string hex = couleurOuErreur(v, nom);
    static const double rouge[3] = {1, 0, 0};
    const Valeur t = tripletDe(hex, rouge);
    return {t.re[0], t.re[1], t.re[2]};
}

bool lireCouleur(const Controle& c, const std::string& nom, Valeur& sortie) {
    if (nom != "Value") return false;
    sortie = Valeur::ligne(c.valeur);
    return true;
}

bool ecrireCouleur(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                   const Valeur& v) {
    if (nom == "Value") {
        c.valeur = tripletApp(v, nom);
        return true;
    }
    if (nom != "Icon") return false;
    if (v.estTexte() || v.estChaine() || v.estVide()) {
        std::string source = v.estVide() ? std::string() : v.versTexte();
        std::string icone;
        for (const char* p : {"fill", "line", "text"})
            if (memeNom(source, p)) source = icone = p;
        if (!source.empty() && icone.empty()) icone = fichierImage(it, source);
        if (!source.empty() && icone.empty())
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'Icon' property: specify 'fill', 'line', 'text', an "
                   "image file, or an image array.");
        c.icone = icone;
        c.app.pixels.reset();
        valeursDe(f, c.identifiant).autres[nom] = Valeur::texte(source);
        return true;
    }
    c.app.pixels = pixelsOuErreur(v, nom);
    c.icone.clear();
    valeursDe(f, c.identifiant).autres[nom] = v;
    return true;
}

bool gesteCouleur(Controle& c, const EvenementControle& e) {
    std::vector<double> neuve = e.valeur;
    if (neuve.size() != 3) return false;
    // « does not execute when the user re-selects the currently selected
    // color » : l'écran n'a que 256 nuances de chaque, c'est à cela près.
    bool change = false;
    for (std::size_t k = 0; k < 3; ++k) {
        if (!(neuve[k] >= 0 && neuve[k] <= 1)) return false;
        change = change || std::lround(255 * neuve[k]) != std::lround(255 * c.valeur[k]);
    }
    if (change) c.valeur = neuve;
    return change;
}

}  // namespace controles
}  // namespace matlibre
