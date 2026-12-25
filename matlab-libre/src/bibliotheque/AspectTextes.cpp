// AspectTextes.cpp — voir AspectTextes.h. Les noms, les valeurs permises et
// les valeurs d'office sont ceux des pages Text Properties, title, xlabel,
// ConstantLine Properties et ConstantRegion Properties de MathWorks.
#include "AspectTextes.h"

#include <cctype>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <map>

#include "matlibre/Erreur.h"
#include "matlibre/Toile.h"

namespace matlibre {
namespace {

std::string minuscules(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

[[noreturn]] void refuser(const std::string& nom, const std::string& permis) {
    erreur("MATLAB:datatypes:InvalidEnumValueFor",
           "Error setting property '" + nom + "'. Value must be " + permis + ".");
}

// Un mot parmi d'autres : sa lettre, son mot entier.
struct Mot {
    char lettre;
    const char* mot;
};
using Mots = std::initializer_list<Mot>;
const Mots HORIZONTAUX = {{'l', "left"}, {'c', "center"}, {'r', "right"}};
const Mots VERTICAUX = {{'m', "middle"}, {'t', "top"}, {'b', "bottom"}, {'l', "baseline"},
                        {'c', "cap"}};
const Mots VERTICAUX_DROITE = {{'t', "top"}, {'m', "middle"}, {'b', "bottom"}};

char lettreDe(const std::string& nom, const Valeur& v, Mots mots) {
    const std::string s = v.estTexte() || v.estChaine() ? minuscules(v.versTexte()) : "";
    std::string liste;
    for (const Mot& m : mots) {
        if (s == m.mot) return m.lettre;
        liste += std::string(liste.empty() ? "one of: '" : ", '") + m.mot + "'";
    }
    refuser(nom, liste);
}

Valeur motDe(char lettre, Mots mots) {
    for (const Mot& m : mots)
        if (m.lettre == lettre) return Valeur::texte(m.mot);
    return Valeur::texte(mots.begin()->mot);
}

std::string motParmi(const std::string& nom, const Valeur& v,
                     std::initializer_list<const char*> permis) {
    const std::string s = v.estTexte() || v.estChaine() ? minuscules(v.versTexte()) : "";
    std::string liste;
    for (const char* p : permis) {
        if (s == p) return s;
        liste += std::string(liste.empty() ? "one of: '" : ", '") + p + "'";
    }
    refuser(nom, liste);
}

double nombre(const std::string& nom, const Valeur& v, bool nul) {
    const double x = v.estNumerique() && v.nelem() == 1 ? v.scal() : NAN;
    if (!std::isfinite(x) || x < 0 || (!nul && x == 0))
        refuser(nom, nul ? "a nonnegative scalar" : "a positive scalar");
    return x;
}

double fini(const std::string& nom, const Valeur& v) {
    const double x = v.estNumerique() && v.nelem() == 1 ? v.scal() : NAN;
    if (!std::isfinite(x)) refuser(nom, "a finite scalar");
    return x;
}

std::string couleur(const std::string& nom, const Valeur& v) {
    const std::string c = couleurDepuisValeur(v);
    if (c.empty()) refuser(nom, "an RGB triplet, a color name, or 'none'");
    return c;
}

bool commence(const std::string& s, const char* debut) { return s.rfind(debut, 0) == 0; }

}  // namespace

// Les points d'une unité de FontUnits ; « normalized » : la hauteur de la
// boîte de l'axe ou de la disposition, celle du conteneur pour « sgtitle ».
double pointsParUnite(const std::string& unite, const Figure& f, const Axes& a) {
    if (unite == "inches") return 72;
    if (unite == "centimeters") return 72 / 2.54;
    if (unite == "pixels") return 0.75;
    if (unite == "normalized" && a.cadre) {
        const PlaceAxe place = placeAxe(f, a);
        const double hauteur = place.hauteur * (place.boite[3] > 0 ? place.boite[3] : 1);
        if (hauteur > 0) return 0.75 * hauteur;
    }
    CadreAxe cadre;
    if (unite == "normalized" && cadreDeLAxe(f, a, cadre) && cadre.bas > cadre.haut)
        return 0.75 * (cadre.bas - cadre.haut);
    return 1;
}

namespace {

bool lireAspect(const Figure& f, const Axes& axe, const AspectTexte& a, const OfficeTexte& o,
                const std::string& n, Valeur& sortie) {
    if (n == "color") sortie = couleurLue(a.couleur.empty() ? o.couleur : a.couleur);
    else if (n == "fontname") sortie = Valeur::texte(a.police.empty() ? "Helvetica" : a.police);
    else if (n == "fontweight")
        sortie = Valeur::texte(!a.graisse.empty() ? a.graisse : o.gras ? "bold" : "normal");
    else if (n == "fontangle") sortie = Valeur::texte(a.italique ? "italic" : "normal");
    else if (n == "fontunits") sortie = Valeur::texte(a.unitesPolice);
    else if (n == "fontsize")
        sortie = Valeur::scalaire((a.taille > 0 ? a.taille : o.taille) /
                                  pointsParUnite(a.unitesPolice, f, axe));
    else if (n == "rotation") sortie = Valeur::scalaire(a.angleDonne ? a.angle : o.angle);
    else if (n == "horizontalalignment")
        sortie = motDe(a.horizontal ? a.horizontal : o.horizontal, HORIZONTAUX);
    else if (n == "verticalalignment")
        sortie = motDe(a.vertical ? a.vertical : o.vertical, VERTICAUX);
    else if (n == "backgroundcolor") sortie = couleurLue(a.fond);
    else if (n == "edgecolor") sortie = couleurLue(a.bord);
    else if (n == "linestyle") sortie = Valeur::texte(a.trait);
    else if (n == "linewidth") sortie = Valeur::scalaire(a.epaisseur);
    else if (n == "margin") sortie = Valeur::scalaire(a.marge);
    else return false;
    return true;
}

bool ecrirePolice(const Figure* f, const Axes* axe, AspectTexte& a, const std::string& nom,
                  const Valeur& v) {
    const std::string n = minuscules(nom);
    if (n == "fontname") {
        if (!v.estTexte() && !v.estChaine()) refuser(nom, "a font name");
        a.police = v.versTexte();
    } else if (n == "fontweight") {
        a.graisse = motParmi(nom, v, {"normal", "bold"});
    } else if (n == "fontangle") {
        a.italique = motParmi(nom, v, {"normal", "italic"}) == "italic";
    } else if (n == "fontsize") {
        a.taille = nombre(nom, v, false) * (f ? pointsParUnite(a.unitesPolice, *f, *axe) : 1);
    } else {
        return false;
    }
    return true;
}

bool ecrireAspect(const Figure& f, const Axes& axe, AspectTexte& a, const std::string& nom,
                  const Valeur& v) {
    const std::string n = minuscules(nom);
    if (ecrirePolice(&f, &axe, a, nom, v)) return true;
    if (n == "color") a.couleur = couleur(nom, v);
    else if (n == "fontunits")
        a.unitesPolice =
            motParmi(nom, v, {"points", "inches", "centimeters", "normalized", "pixels"});
    else if (n == "rotation") {
        a.angle = fini(nom, v);
        a.angleDonne = true;
    }
    else if (n == "horizontalalignment") a.horizontal = lettreDe(nom, v, HORIZONTAUX);
    else if (n == "verticalalignment") a.vertical = lettreDe(nom, v, VERTICAUX);
    else if (n == "backgroundcolor") a.fond = couleur(nom, v);
    else if (n == "edgecolor") a.bord = couleur(nom, v);
    else if (n == "linestyle") a.trait = motParmi(nom, v, {"-", "--", ":", "-.", "none"});
    else if (n == "linewidth") a.epaisseur = nombre(nom, v, false);
    else if (n == "margin") a.marge = nombre(nom, v, true);
    else return false;
    return true;
}

}  // namespace

std::string interpreteValide(const Valeur& v) {
    const std::string mode = minuscules(v.versTexte());
    if (mode != "tex" && mode != "latex" && mode != "none")
        erreur("MATLAB:hg:InvalidInterpreter", "Interpreter must be 'tex', 'latex', or 'none'.");
    return mode;
}

bool lireTexteAxe(const Figure& f, const Axes& a, const std::string& cible,
                  const std::string& nom, Valeur& sortie) {
    const TexteAxe& t = texteAxeDe(a, cible);
    const std::string n = minuscules(nom);
    if (n == "string") {
        const auto lignes = a.enLignes.find(cible);
        sortie = lignesDuTexte(chaineTexteAxe(const_cast<Axes&>(a), cible),
                               lignes != a.enLignes.end() && lignes->second);
        return true;
    }
    if (n == "interpreter") { sortie = Valeur::texte(interpreteDe(a, cible)); return true; }
    if (n == "visible") { sortie = Valeur::texte(t.visible ? "on" : "off"); return true; }
    if (n == "userdata") { sortie = t.donneesUtilisateur; return true; }
    if (lireCommune(t.communes, nom, sortie)) {
        // Un texte n'est pas découpé (Clipping 'off').
        if (n == "clipping" && !t.communes.autres.count(n)) sortie = Valeur::texte("off");
        return true;
    }
    // Pages title, subtitle et xlabel : 11 points, 1,1 fois la police de l'axe ;
    // le titre d'un axe est gras et noir, son sous-titre ('normal') et le titre
    // commun de « sgtitle » ne sont pas gras.
    OfficeTexte o;
    const bool sousTitre = cible == "subtitle", titre = cible == "title" || sousTitre;
    const bool debout = commence(cible, "ylabel");
    o.couleur = titre ? "#000000" : "#262626";
    o.taille = 1.1 * a.taillePolice;
    o.gras = titre && !sousTitre && !a.cadre;
    o.angle = debout ? 90 : 0;
    o.horizontal = titre ? a.alignementTitre : 'c';
    o.vertical = titre || cible == "ylabel" ? 'b' : 't';
    return lireAspect(f, a, t.aspect, o, n, sortie);
}

bool ecrireTexteAxe(const Figure& f, Axes& a, const std::string& cible, const std::string& nom,
                    const Valeur& v) {
    const std::string n = minuscules(nom);
    if (n == "string") {
        chaineTexteAxe(a, cible) = texteEnLignes(v, a.enLignes[cible]);
        return true;
    }
    if (n == "interpreter") {
        a.interpretes[cible] = interpreteValide(v);
        return true;
    }
    // La place d'une étiquette reste celle que le dessin lui donne.
    if (n == "position" || n == "units") return true;
    TexteAxe& t = a.textes[cible];
    if (n == "visible") {
        const bool nombre = v.classe == Classe::Logique || v.estNumerique();
        t.visible = nombre && v.nelem() == 1 ? v.scal() != 0
                                             : motParmi(nom, v, {"on", "off"}) == "on";
        return true;
    }
    if (n == "userdata") { t.donneesUtilisateur = v; return true; }
    return ecrireCommune(t.communes, nom, v) || ecrireAspect(f, a, t.aspect, nom, v);
}

bool lireTextePose(const Figure& f, const Axes& a, const Serie& s, const std::string& nom,
                   Valeur& sortie) {
    const std::string n = minuscules(nom);
    if (n == "position") {
        sortie = Valeur::ligne({s.x.empty() ? 0 : s.x[0], s.y.empty() ? 0 : s.y[0],
                                s.z.empty() ? 0 : s.z[0]});
        return true;
    }
    if (n == "units") { sortie = Valeur::texte(s.aspect.unites); return true; }
    if (n == "extent") {
        double e[4];
        if (!etendueTextePose(f, a, s, e)) std::fill(e, e + 4, 0.0);
        sortie = Valeur::ligne({e[0], e[1], e[2], e[3]});
        return true;
    }
    OfficeTexte o;
    o.couleur = s.couleur;
    o.taille = 11;
    o.horizontal = s.alignement;
    o.vertical = s.alignementVertical;
    return lireAspect(f, a, s.aspect, o, n, sortie);
}

bool ecrireTextePose(const Figure& f, const Axes& a, Serie& s, const std::string& nom,
                     const Valeur& v) {
    const std::string n = minuscules(nom);
    if (n == "position") {
        if (!v.estNumerique() || (v.nelem() != 2 && v.nelem() != 3))
            refuser(nom, "a two-element or three-element vector");
        s.x = {v.re[0]};
        s.y = {v.re[1]};
        // « If you omit the third element, z, then MATLAB sets it to 0. »
        if (v.nelem() == 3 && v.re[2] != 0) s.z = {v.re[2]};
        else if (!s.z.empty()) s.z = {0.0};
        return true;
    }
    if (n == "units") {
        changerUniteTexte(f, a, s,
                          motParmi(nom, v, {"data", "normalized", "inches", "centimeters",
                                            "characters", "points", "pixels"}));
        return true;
    }
    if (n == "extent")
        erreur("MATLAB:class:SetProhibited",
               "Unable to set '" + nom + "', because it is read-only.");
    return ecrireAspect(f, a, s.aspect, nom, v);
}

bool lireConstante(const Axes& a, const Serie& s, const std::string& nom, Valeur& sortie) {
    const std::string n = minuscules(nom);
    const bool droite = s.x.size() < 2;
    if (n == "value") sortie = Valeur::ligne(s.x);
    else if (n == "interceptaxis") sortie = Valeur::texte(std::string(1, s.axeConstante));
    else if (n == "layer") sortie = Valeur::texte(s.auDessus ? "top" : "bottom");
    else if (!droite) return false;
    else if (n == "label") sortie = lignesDuTexte(s.legendeConstante, s.texteEnLignes);
    else if (n == "labelhorizontalalignment")
        sortie = motDe(s.aspect.horizontal ? s.aspect.horizontal : 'r', HORIZONTAUX);
    else if (n == "labelverticalalignment")
        sortie = motDe(s.aspect.vertical ? s.aspect.vertical : 't', VERTICAUX_DROITE);
    else if (n == "labelorientation")
        sortie = Valeur::texte(s.etiquetteHorizontale ? "horizontal" : "aligned");
    else if (n == "labelcolor")
        sortie = couleurLue(s.aspect.couleur.empty() ? s.couleur : s.aspect.couleur);
    else if (n == "labelcolormode")
        sortie = Valeur::texte(s.aspect.couleur.empty() ? "auto" : "manual");
    else if (n == "alpha") sortie = Valeur::scalaire(s.opacite);
    else if (n == "fontname" || n == "fontsize" || n == "fontweight" || n == "fontangle")
        return lireAspect(Figure(), a, s.aspect, OfficeTexte(), n, sortie);
    else return false;
    return true;
}

bool ecrireConstante(Serie& s, const std::string& nom, const Valeur& v) {
    const std::string n = minuscules(nom);
    const bool droite = s.x.size() < 2;
    if (n == "layer") s.auDessus = motParmi(nom, v, {"bottom", "top"}) == "top";
    else if (n == "interceptaxis") s.axeConstante = motParmi(nom, v, {"x", "y"})[0];
    else if (n == "value") {
        if (!v.estNumerique() || v.nelem() != (droite ? 1u : 2u))
            refuser(nom, droite ? "a scalar" : "a two-element vector");
        s.x.assign(v.re.begin(), v.re.end());
    }
    else if (!droite) return false;
    else if (n == "label") s.legendeConstante = texteEnLignes(v, s.texteEnLignes);
    else if (n == "labelhorizontalalignment")
        s.aspect.horizontal = lettreDe(nom, v, HORIZONTAUX);
    else if (n == "labelverticalalignment")
        s.aspect.vertical = lettreDe(nom, v, VERTICAUX_DROITE);
    else if (n == "labelorientation")
        s.etiquetteHorizontale = motParmi(nom, v, {"aligned", "horizontal"}) == "horizontal";
    else if (n == "labelcolor") s.aspect.couleur = couleur(nom, v);
    else if (n == "labelcolormode") {
        if (motParmi(nom, v, {"auto", "manual"}) == "auto") s.aspect.couleur.clear();
        else if (s.aspect.couleur.empty()) s.aspect.couleur = s.couleur;
    }
    else if (n == "alpha") {
        const double x = v.estNumerique() && v.nelem() == 1 ? v.scal() : NAN;
        if (!(x >= 0 && x <= 1)) refuser(nom, "a scalar in the range [0, 1]");
        s.opacite = x;
    }
    else return ecrirePolice(nullptr, nullptr, s.aspect, nom, v);
    return true;
}

}  // namespace matlibre
