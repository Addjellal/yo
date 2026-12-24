// LignesAnimees.cpp — animatedline, addpoints, clearpoints, getpoints : une
// courbe qui grandit point par point.
//
// Une ligne animée est une série de son axe, comme une courbe : le dessin
// est le même. S'en distinguent sa classe (AnimatedLine), ses défauts, et
// la limite MaximumNumPoints au-delà de laquelle les plus vieux points
// tombent.
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

std::string minuscules(std::string t) {
    for (auto& c : t) c = (char)std::tolower((unsigned char)c);
    return t;
}

std::vector<double> valeursDe(const Valeur& v, const char* fonction) {
    if (!v.estNumerique() && v.classe != Classe::Logique)
        erreur(std::string("MATLAB:") + fonction + ":InvalidData",
               "Data must be numeric. MatLibre does not draw animated lines on datetime or "
               "duration axes.");
    std::vector<double> r(v.nelem());
    for (std::size_t k = 0; k < r.size(); ++k) r[k] = v.re[k];
    return r;
}

// Ajoute des points à la fin ; Z peut manquer.
void ajouter(Serie& s, const std::vector<double>& x, const std::vector<double>& y,
             const std::vector<double>* z, const char* fonction) {
    if (x.size() != y.size() || (z && z->size() != x.size()))
        erreur(std::string("MATLAB:") + fonction + ":LengthMismatch",
               "Vectors must be the same length.");
    // La première troisième coordonnée fait de la ligne une ligne de
    // l'espace : les points d'avant y sont à zéro, comme ceux d'après qui
    // n'en ont pas.
    if (z && s.z.empty()) s.z.assign(s.x.size(), 0.0);
    s.x.insert(s.x.end(), x.begin(), x.end());
    s.y.insert(s.y.end(), y.begin(), y.end());
    if (z) s.z.insert(s.z.end(), z->begin(), z->end());
    else if (!s.z.empty()) s.z.resize(s.x.size(), 0.0);
    bornerLigneAnimee(s);
}

Serie& ligneDe(Interpreteur& it, const Valeur& p) {
    if (p.classe != Classe::Objet || p.nomObjet != CLASSE_LIGNE_ANIMEE || p.nelem() != 1)
        erreur("MATLAB:animatedline:InvalidHandle",
               "First argument must be an AnimatedLine object.");
    const auto f = it.figures.find((int)p.champ("NumeroFigure").scal());
    if (f != it.figures.end() && f->second)
        for (auto& a : f->second->axes)
            if (a && a->identifiant == (int)p.champ("NumeroAxe").scal())
                for (auto& s : a->series)
                    if (s.identifiant == (int)p.champ("NumeroSerie").scal()) return s;
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

std::vector<Valeur> fnAnimatedline(Interpreteur& it, Arguments donnes, int) {
    // « animatedline(..., 'Parent', ax) » vaut « animatedline(ax, ...) ».
    std::vector<Valeur> args(donnes.begin(), donnes.end());
    for (std::size_t j = 0; j + 1 < args.size(); ++j)
        if ((args[j].estTexte() || args[j].estChaine()) && args[j].nelem() <= 6 &&
            minuscules(args[j].versTexte()) == "parent" && args[j + 1].classe == Classe::Objet &&
            estClasseAxes(args[j + 1].nomObjet)) {
            const Valeur parent = args[j + 1];
            args.erase(args.begin() + (std::ptrdiff_t)j, args.begin() + (std::ptrdiff_t)j + 2);
            args.insert(args.begin(), parent);
            break;
        }
    std::size_t k = 0;
    std::shared_ptr<Axes> axe;
    int figure = 0;
    if (!args.empty() && args[0].classe == Classe::Objet &&
        estClasseAxes(args[0].nomObjet)) {
        figure = (int)args[0].champ("NumeroFigure").scal();
        const auto f = it.figures.find(figure);
        if (f != it.figures.end() && f->second)
            for (auto& a : f->second->axes)
                if (a && a->identifiant == (int)args[0].champ("NumeroAxe").scal()) axe = a;
        if (!axe) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
        k = 1;
    }
    std::vector<std::vector<double>> donnees;
    while (k < args.size() && !args[k].estTexte() && !args[k].estChaine())
        donnees.push_back(valeursDe(args[k++], "animatedline"));
    if (donnees.size() == 1 || donnees.size() > 3 || (args.size() - k) % 2 != 0)
        erreur("MATLAB:animatedline:InvalidArguments", "Invalid input arguments.");
    // Une ligne animée s'ajoute à l'axe : elle n'efface rien.
    if (!axe) {
        axe = axesCourants(it);
        figure = figureCourante(it)->numero;
    }
    Serie s;
    s.genre = GenreTrace::Ligne;
    s.animee = true;
    couleurAutomatique(*axe, s);
    s.epaisseur = 0.5;
    s.identifiant = ++axe->prochaineSerie;
    if (axe->deuxOrdonnees) s.cote = axe->coteActif;
    if (!donnees.empty())
        ajouter(s, donnees[0], donnees[1], donnees.size() == 3 ? &donnees[2] : nullptr,
                "animatedline");
    const int identifiant = s.identifiant;
    axe->series.push_back(std::move(s));
    const Valeur p = poigneeAnimee(figure, axe->identifiant, identifiant);
    try {
        for (; k + 1 < args.size(); k += 2)
            crochetEcrirePropriete(it, p, args[k].versTexte(), args[k + 1]);
    } catch (...) {
        axe->series.pop_back();
        throw;
    }
    return {p};
}

std::vector<Valeur> fnAddpoints(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 3, 4, "addpoints");
    Serie& s = ligneDe(it, args[0]);
    const auto x = valeursDe(args[1], "addpoints"), y = valeursDe(args[2], "addpoints");
    std::vector<double> z;
    if (args.size() == 4) z = valeursDe(args[3], "addpoints");
    ajouter(s, x, y, args.size() == 4 ? &z : nullptr, "addpoints");
    return {};
}

std::vector<Valeur> fnClearpoints(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 1, 1, "clearpoints");
    Serie& s = ligneDe(it, args[0]);
    s.x.clear();
    s.y.clear();
    s.z.clear();
    return {};
}

std::vector<Valeur> fnGetpoints(Interpreteur& it, Arguments args, int nargout) {
    exigerArguments(args, 1, 1, "getpoints");
    const Serie& s = ligneDe(it, args[0]);
    std::vector<Valeur> r = {Valeur::ligne(s.x)};
    if (nargout > 1) r.push_back(Valeur::ligne(s.y));
    if (nargout > 2)
        r.push_back(Valeur::ligne(s.z.empty() ? std::vector<double>(s.x.size(), 0.0) : s.z));
    return r;
}

}  // namespace

Valeur poigneeAnimee(int figure, int axe, int serie) {
    Valeur p = poigneeLigne(figure, axe, serie);
    p.nomObjet = CLASSE_LIGNE_ANIMEE;
    return p;
}

void bornerLigneAnimee(Serie& s) {
    if (!((double)s.x.size() > s.pointsMax)) return;
    const std::size_t trop = s.x.size() - (std::size_t)s.pointsMax;
    for (auto* v : {&s.x, &s.y, &s.z})
        if (!v->empty()) v->erase(v->begin(), v->begin() + (long)trop);
}

void enregistrerLignesAnimees(Interpreteur& it) {
    it.enregistrer("animatedline", fnAnimatedline, "graphique",
                   "animatedline  Courbe qui grandit point par point.");
    it.enregistrer("addpoints", fnAddpoints, "graphique",
                   "addpoints  Ajoute des points a une ligne animee.");
    it.enregistrer("clearpoints", fnClearpoints, "graphique",
                   "clearpoints  Vide une ligne animee.");
    it.enregistrer("getpoints", fnGetpoints, "graphique",
                   "getpoints  Les points d'une ligne animee.");
}

}  // namespace matlibre
