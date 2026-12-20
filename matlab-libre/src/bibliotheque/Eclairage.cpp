// Eclairage.cpp — light, lighting, material, camlight.
//
// Une lumière est un enfant de son axe, comme dans MATLAB : rangée parmi
// les séries (GenreTrace::Lumiere), elle a une poignée de classe
// matlab.graphics.primitive.Light, disparaît avec « cla » ou un nouveau
// tracé, et éclaire les surfaces et les patchs de l'axe (Facettes.cpp).
// Les valeurs suivent les pages light, Light Properties, lighting,
// material et camlight de MathWorks.
#include <algorithm>
#include <cctype>
#include <cmath>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

const char* CLASSE_AXES = "matlab.graphics.axis.Axes";
const char* CLASSE_LUMIERE = "matlab.graphics.primitive.Light";

std::string minuscules(std::string t) {
    for (auto& c : t) c = (char)std::tolower((unsigned char)c);
    return t;
}

bool estTexte(const Valeur& v) { return v.estTexte() || v.estChaine(); }

bool estAxe(const Valeur& v) {
    return v.classe == Classe::Objet && v.nomObjet == CLASSE_AXES && v.nelem() == 1 &&
           v.aChamp("NumeroFigure") && v.aChamp("NumeroAxe");
}

bool estLumiere(const Valeur& v) {
    return v.classe == Classe::Objet && v.nomObjet == CLASSE_LUMIERE && v.nelem() == 1 &&
           v.aChamp("NumeroSerie");
}

// Une poignée d'axe, ou de ce qui vit dans un axe : la figure et l'axe.
std::pair<int, std::shared_ptr<Axes>> axeDe(Interpreteur& it, const Valeur& p, std::size_t e = 0) {
    int numero = (int)p.champ("NumeroFigure", e).scal();
    auto trouve = it.figures.find(numero);
    if (trouve == it.figures.end() || !trouve->second)
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    int identifiant = (int)p.champ("NumeroAxe", e).scal();
    for (const auto& a : trouve->second->axes)
        if (a && a->identifiant == identifiant) return {numero, a};
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

Serie* serieDe(Axes& a, int identifiant) {
    for (auto& s : a.series)
        if (s.identifiant == identifiant) return &s;
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

// L'axe courant et le numéro de sa figure ; gca le crée s'il manque.
std::pair<int, std::shared_ptr<Axes>> axeCourant(Interpreteur& it) {
    auto a = axesCourants(it);
    return {figureCourante(it)->numero, a};
}

bool estFaceEclairable(const Serie& s) {
    return s.genre == GenreTrace::Surface || s.genre == GenreTrace::Polygone;
}

// light, light(Name,Value), light(ax,…), lt = light(…).
FONCTION(fnLight) {
    std::size_t k = 0;
    std::pair<int, std::shared_ptr<Axes>> cible{0, nullptr};
    if (!args.empty() && estAxe(args[0])) {
        cible = axeDe(it, args[0]);
        k = 1;
    }
    if ((args.size() - k) % 2 != 0)
        erreur("MATLAB:light:InvalidArguments", "Name-value arguments must come in pairs.");
    // 'Parent' choisit l'axe avant que la lumière y naisse.
    for (std::size_t i = k; i + 1 < args.size(); i += 2)
        if (estTexte(args[i]) && minuscules(args[i].versTexte()) == "parent") {
            if (!estAxe(args[i + 1]))
                erreur("MATLAB:hg:InvalidParent", "Light objects must be children of axes.");
            cible = axeDe(it, args[i + 1]);
        }
    if (!cible.second) cible = axeCourant(it);
    Serie s;
    s.genre = GenreTrace::Lumiere;
    // Les défauts de la page Light Properties : [1 0 1], blanc, à l'infini.
    s.x = {1};
    s.y = {0};
    s.z = {1};
    s.horsLegende = true;
    s.identifiant = ++cible.second->prochaineSerie;
    const int identifiant = s.identifiant;
    cible.second->series.push_back(s);
    Valeur h = poigneeLumiere(cible.first, cible.second->identifiant, identifiant);
    try {
        for (std::size_t i = k; i + 1 < args.size(); i += 2) {
            if (!estTexte(args[i]))
                erreur("MATLAB:light:InvalidArguments", "Expected a property name.");
            std::string nom = args[i].versTexte();
            if (minuscules(nom) == "parent") continue;
            if (!crochetEcrirePropriete || !crochetEcrirePropriete(it, h, nom, args[i + 1]))
                erreur("MATLAB:hg:InvalidProperty",
                       "Unrecognized property '" + nom + "' for class 'Light'.");
        }
    } catch (...) {
        auto& series = cible.second->series;
        series.erase(std::remove_if(series.begin(), series.end(),
                                    [&](const Serie& x) { return x.identifiant == identifiant; }),
                     series.end());
        throw;
    }
    if (nargout <= 0) return {};
    return {h};
}

// lighting flat|gouraud|none, lighting(ax, …) : FaceLighting et
// EdgeLighting des surfaces et des patchs de l'axe (page lighting).
FONCTION(fnLighting) {
    (void)nargout;
    std::size_t k = 0;
    std::shared_ptr<Axes> a;
    if (!args.empty() && estAxe(args[0])) {
        a = axeDe(it, args[0]).second;
        k = 1;
    }
    if (k >= args.size()) erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    if (args.size() > k + 1) erreur("MATLAB:TooManyInputs", "Too many input arguments.");
    std::string mode = estTexte(args[k]) ? minuscules(args[k].versTexte()) : std::string();
    // « lighting phong » passait avant ; MATLAB a retiré 'phong' au profit
    // de 'gouraud' (pages Surface et Patch Properties).
    if (mode == "phong") {
        avertirPhong(it);
        mode = "gouraud";
    }
    if (mode != "flat" && mode != "gouraud" && mode != "none")
        erreur("MATLAB:lighting:BadMode", "The lighting must be 'flat', 'gouraud' or 'none'.");
    if (!a) a = axesCourants(it);
    for (auto& s : a->series)
        if (estFaceEclairable(s)) {
            s.eclairageFaces = mode;
            s.eclairageAretes = mode;
        }
    return {};
}

// Les réglages nommés de la page material : ambiante, diffuse,
// spéculaire, exposant, couleur de la tache.
bool reglageMateriau(const std::string& nom, double v[5]) {
    if (nom == "shiny") { v[0] = 0.3; v[1] = 0.6; v[2] = 0.9; v[3] = 20; v[4] = 1.0; return true; }
    if (nom == "dull") { v[0] = 0.3; v[1] = 0.8; v[2] = 0.0; v[3] = 10; v[4] = 1.0; return true; }
    if (nom == "metal") { v[0] = 0.3; v[1] = 0.3; v[2] = 1.0; v[3] = 25; v[4] = 0.5; return true; }
    if (nom == "default") {
        v[0] = 0.3; v[1] = 0.6; v[2] = 0.9; v[3] = 10; v[4] = 1.0;
        return true;
    }
    return false;
}

// material shiny|dull|metal|default, material([ka kd ks]), ([… n]),
// ([… n sc]), material(cible, …) : les surfaces et les patchs de la
// figure courante, ou ceux de la cible (des axes, des surfaces, des
// patchs).
FONCTION(fnMaterial) {
    (void)nargout;
    std::size_t k = 0;
    std::vector<Serie*> series;
    bool cibleDonnee = false;
    if (!args.empty() && args[0].classe == Classe::Objet) {
        cibleDonnee = true;
        k = 1;
        const Valeur& c = args[0];
        for (std::size_t e = 0; e < c.nelem(); ++e) {
            if (!c.aChamp("NumeroFigure") || !c.aChamp("NumeroAxe"))
                erreur("MATLAB:material:InvalidTarget",
                       "The target must be axes, surface or patch objects.");
            auto a = axeDe(it, c, e).second;
            const Valeur numero = c.aChamp("NumeroSerie") ? c.champ("NumeroSerie", e)
                                                          : Valeur::vide();
            if (numero.estVide()) {
                for (auto& s : a->series)
                    if (estFaceEclairable(s)) series.push_back(&s);
            } else {
                Serie* s = serieDe(*a, (int)numero.scal());
                if (!estFaceEclairable(*s))
                    erreur("MATLAB:material:InvalidTarget",
                           "The target must be axes, surface or patch objects.");
                series.push_back(s);
            }
        }
    }
    if (k >= args.size()) erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    if (args.size() > k + 1) erreur("MATLAB:TooManyInputs", "Too many input arguments.");
    double v[5];
    std::size_t combien = 5;
    const Valeur& m = args[k];
    if (estTexte(m)) {
        if (!reglageMateriau(minuscules(m.versTexte()), v))
            erreur("MATLAB:material:BadMode",
                   "The material must be 'shiny', 'dull', 'metal' or 'default'.");
    } else {
        if (!m.estNumerique() || m.nelem() < 3 || m.nelem() > 5)
            erreur("MATLAB:material:BadMode",
                   "The material must be a style or a vector [ka kd ks], [ka kd ks n] or "
                   "[ka kd ks n sc].");
        combien = m.nelem();
        for (std::size_t i = 0; i < combien; ++i) v[i] = m.re[i];
        for (std::size_t i : {std::size_t{0}, std::size_t{1}, std::size_t{2}, std::size_t{4}})
            if (i < combien && !(v[i] >= 0 && v[i] <= 1))
                erreur("MATLAB:material:BadMode",
                       "Material strengths and specular color reflectance must be in the "
                       "range [0,1].");
        if (combien >= 4 && !(v[3] > 0))
            erreur("MATLAB:material:BadMode", "The specular exponent must be positive.");
    }
    if (!cibleDonnee) {
        // La figure courante : son axe courant naît s'il manque, comme
        // le faisait l'ancienne material.m (E67).
        axesCourants(it);
        for (auto& a : figureCourante(it)->axes)
            if (a)
                for (auto& s : a->series)
                    if (estFaceEclairable(s)) series.push_back(&s);
    }
    for (Serie* s : series) {
        s->forceAmbiante = v[0];
        s->forceDiffuse = v[1];
        s->forceSpeculaire = v[2];
        if (combien >= 4) s->exposantSpeculaire = v[3];
        if (combien >= 5) s->reflexionSpeculaire = v[4];
    }
    return {};
}

// camlight, camlight right|left|headlight, camlight(az,el),
// camlight(…, 'local'|'infinite'), camlight(lt, …), camlight(ax, …).
FONCTION(fnCamlight) {
    std::size_t k = 0;
    std::pair<int, std::shared_ptr<Axes>> cible{0, nullptr};
    int lumiere = 0;
    if (!args.empty() && estLumiere(args[0])) {
        cible = axeDe(it, args[0]);
        lumiere = (int)args[0].champ("NumeroSerie").scal();
        serieDe(*cible.second, lumiere);
        k = 1;
    } else if (!args.empty() && estAxe(args[0])) {
        cible = axeDe(it, args[0]);
        k = 1;
    }
    // La position : « right » par défaut ; « right » et « left » sont à
    // droite (à gauche) et au-dessus de la caméra — la page ne dit pas de
    // combien : MatLibre prend 30 degrés dans chaque sens.
    double az = 30, el = 30;
    bool locale = true;   // 'local' par défaut (page camlight)
    bool positionLue = false;
    while (k < args.size()) {
        const Valeur& v = args[k];
        if (estTexte(v)) {
            std::string mot = minuscules(v.versTexte());
            if (mot == "local" || mot == "infinite") {
                locale = mot == "local";
            } else if (!positionLue && (mot == "right" || mot == "left" || mot == "headlight")) {
                az = mot == "right" ? 30 : mot == "left" ? -30 : 0;
                el = mot == "headlight" ? 0 : 30;
                positionLue = true;
            } else {
                erreur("MATLAB:camlight:InvalidArgument",
                       "Invalid argument '" + v.versTexte() + "'.");
            }
            ++k;
        } else if (!positionLue && v.estNumerique() && v.nelem() == 1 && k + 1 < args.size() &&
                   args[k + 1].estNumerique() && args[k + 1].nelem() == 1) {
            az = v.re[0];
            el = args[k + 1].re[0];
            positionLue = true;
            k += 2;
        } else {
            erreur("MATLAB:camlight:InvalidArgument",
                   "Invalid arguments. Specify a position or azimuth and elevation.");
        }
    }
    if (!cible.second) cible = axeCourant(it);
    if (!lumiere) {
        Serie s;
        s.genre = GenreTrace::Lumiere;
        s.horsLegende = true;
        s.identifiant = ++cible.second->prochaineSerie;
        lumiere = s.identifiant;
        cible.second->series.push_back(s);
    }
    Serie* s = serieDe(*cible.second, lumiere);
    double p[3];
    positionCamlight(*cible.second, az, el, locale, p);
    s->x = {p[0]};
    s->y = {p[1]};
    s->z = {p[2]};
    s->lumiereLocale = locale;
    if (nargout <= 0) return {};
    return {poigneeLumiere(cible.first, cible.second->identifiant, lumiere)};
}

}  // namespace

void enregistrerEclairage(Interpreteur& it) {
    it.enregistrer("light", fnLight, "graphique", "light  Cree une source de lumiere.");
    it.enregistrer("lighting", fnLighting, "graphique", "lighting  Methode d'eclairage.");
    it.enregistrer("material", fnMaterial, "graphique",
                   "material  Reflexion des surfaces et des patchs.");
    it.enregistrer("camlight", fnCamlight, "graphique",
                   "camlight  Lumiere placee par rapport a la camera.");
}

}  // namespace matlibre
