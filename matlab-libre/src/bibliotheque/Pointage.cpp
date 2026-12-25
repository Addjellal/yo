// Pointage.cpp — ginput, datatip, datacursormode, getCursorInfo.
//
// Ce qui se montre du doigt dans une figure. « ginput » attend des clics
// dans la fenêtre du bureau (page ginput de MathWorks : n points, Entrée
// qui termine, le bouton ou la touche de chacun) ; sans bureau, personne
// ne peut cliquer, et il le dit. Une bulle de données (page DataTip) est
// un enfant de la série qu'elle désigne : elle disparaît avec elle, se
// dessine avec la figure (Bulles.cpp) et se lit par sa poignée. Le
// curseur de données (page datacursormode) est l'outil de la fenêtre qui
// en pose d'un clic ; son objet DataCursorManager règle comment.
#include <algorithm>
#include <cctype>
#include <cmath>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Controles.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

const char* CLASSE_BULLE = "matlab.graphics.datatip.DataTip";
const char* CLASSE_CURSEUR = "matlab.graphics.shape.internal.DataCursorManager";
const char* CLASSE_FIGURE = "matlab.ui.Figure";

std::string minuscules(std::string t) {
    for (auto& c : t) c = (char)std::tolower((unsigned char)c);
    return t;
}

bool estTexte(const Valeur& v) { return v.estTexte() || v.estChaine(); }

bool memeNom(const std::string& a, const char* b) { return minuscules(a) == minuscules(b); }

[[noreturn]] void objetPerime() {
    erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

Valeur poigneeDeFigure(int numero) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(numero));
    v.poserChamp("NumeroAxe", Valeur::scalaire(0));
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_FIGURE;
    return v;
}

Valeur poigneeCurseur(int figure) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(figure));
    v.poserChamp("Curseur", Valeur::scalaire(1));
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_CURSEUR;
    return v;
}

bool estBulle(const Valeur& v) {
    return v.classe == Classe::Objet && v.nomObjet == CLASSE_BULLE && v.aChamp("NumeroBulle");
}

bool estCurseur(const Valeur& v) {
    return v.classe == Classe::Objet && v.nomObjet == CLASSE_CURSEUR && v.aChamp("Curseur");
}

std::shared_ptr<Figure> figureNumero(Interpreteur& it, int numero) {
    auto f = it.figures.find(numero);
    if (f == it.figures.end() || !f->second) objetPerime();
    return f->second;
}

// Ce qu'une poignée de série ou de bulle désigne.
struct Designe {
    int figure = 0;
    std::shared_ptr<Axes> axe;
    Serie* serie = nullptr;
    BulleDonnees* bulle = nullptr;
};

Designe designer(Interpreteur& it, const Valeur& p, std::size_t e = 0) {
    Designe d;
    d.figure = (int)p.champ("NumeroFigure", e).scal();
    auto f = figureNumero(it, d.figure);
    const int axe = (int)p.champ("NumeroAxe", e).scal();
    for (const auto& a : f->axes)
        if (a && a->identifiant == axe) d.axe = a;
    if (!d.axe) objetPerime();
    const int serie = (int)p.champ("NumeroSerie", e).scal();
    for (auto& s : d.axe->series)
        if (s.identifiant == serie) d.serie = &s;
    if (!d.serie) objetPerime();
    if (p.aChamp("NumeroBulle")) {
        const int bulle = (int)p.champ("NumeroBulle", e).scal();
        for (auto& b : d.serie->bulles)
            if (b.identifiant == bulle) d.bulle = &b;
        if (!d.bulle) objetPerime();
    }
    return d;
}

// Les séries qui prennent des bulles : celles qui ont un DataTipTemplate
// dans MATLAB — courbes, nuages, tiges, escaliers, barres, surfaces.
bool porteBulles(const Serie& s) {
    // « Animated lines do not support data tips. » (page animatedline)
    if (s.animee) return false;
    switch (s.genre) {
        case GenreTrace::Ligne:
        case GenreTrace::Points:
        case GenreTrace::Escalier:
        case GenreTrace::Tige:
        case GenreTrace::Barres:
        case GenreTrace::Surface: return true;
        default: return false;
    }
}

// Une cible de datatip : une poignée de série unique qui porte des points.
Designe cibleBulle(Interpreteur& it, const Valeur& p) {
    if (p.classe != Classe::Objet || p.nelem() != 1 || !p.aChamp("NumeroSerie") ||
        estBulle(p))
        erreur("MATLAB:datatip:InvalidTarget",
               "Target must be a graphics object with a DataTipTemplate property, such as a "
               "Line, Scatter, Bar, Stem, Stair or Surface object.");
    Designe d = designer(it, p);
    if (!porteBulles(*d.serie))
        erreur("MATLAB:datatip:InvalidTarget",
               "Target must be a graphics object with a DataTipTemplate property, such as a "
               "Line, Scatter, Bar, Stem, Stair or Surface object.");
    return d;
}

std::size_t nombrePoints(const Serie& s) { return std::min(s.x.size(), s.y.size()); }

// Le point de la série le plus proche de (x, y[, z]) : la plus petite
// distance euclidienne, comme le dit la page datatip.
bool plusProche(const Serie& s, const double voulu[3], bool avecZ, std::size_t& indice) {
    double meilleur = INFINITY;
    bool trouve = false;
    for (std::size_t k = 0; k < nombrePoints(s); ++k) {
        double x, y, z;
        if (!pointBulle(s, k, x, y, z)) continue;
        double d = (x - voulu[0]) * (x - voulu[0]) + (y - voulu[1]) * (y - voulu[1]);
        if (avecZ) d += (z - voulu[2]) * (z - voulu[2]);
        if (d < meilleur) {
            meilleur = d;
            indice = k;
            trouve = true;
        }
    }
    return trouve;
}

bool premierPoint(const Serie& s, std::size_t& indice) {
    for (std::size_t k = 0; k < nombrePoints(s); ++k) {
        double x, y, z;
        if (pointBulle(s, k, x, y, z)) {
            indice = k;
            return true;
        }
    }
    return false;
}

Valeur poigneeBulle(int figure, int axe, int serie, int bulle) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(figure));
    v.poserChamp("NumeroAxe", Valeur::scalaire(axe));
    v.poserChamp("NumeroSerie", Valeur::scalaire(serie));
    v.poserChamp("NumeroBulle", Valeur::scalaire(bulle));
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_BULLE;
    return v;
}

bool valeurOnOff(const Valeur& v, const std::string& nom, const char* classe) {
    if (estTexte(v)) {
        const std::string t = minuscules(v.versTexte());
        if (t == "on") return true;
        if (t == "off") return false;
    } else if ((v.estNumerique() || v.classe == Classe::Logique) && v.nelem() == 1) {
        return v.scal() != 0;
    }
    erreur("MATLAB:datatypes:onoffboolean:IncorrectValue",
           "Invalid value for '" + nom + "' property of class '" + classe +
               "'. Value must be 'on' or 'off'.");
}

Valeur texteOnOff(bool b) { return Valeur::texte(b ? "on" : "off"); }

std::string choixParmi(const Valeur& v, const std::string& nom, const char* classe,
                       const std::vector<std::string>& admis) {
    if (estTexte(v)) {
        const std::string t = minuscules(v.versTexte());
        for (const auto& a : admis)
            if (t == a) return a;
    }
    std::string liste;
    for (std::size_t k = 0; k < admis.size(); ++k)
        liste += (k ? (k + 1 == admis.size() ? "', or '" : "', '") : "'") + admis[k];
    erreur("MATLAB:hg:InvalidProperty", "Invalid value for '" + nom + "' property of class '" +
                                            classe + "'. Value must be " + liste + "'.");
}

// Le texte qu'une fonction UpdateFcn a rendu : un texte, une chaîne
// (plusieurs lignes possibles), une cellule de lignes.
std::vector<std::string> lignesRendues(const Valeur& v) {
    std::vector<std::string> lignes;
    auto couper = [&](const std::string& t) {
        std::size_t debut = 0;
        for (;;) {
            const std::size_t fin = t.find('\n', debut);
            lignes.push_back(t.substr(debut, fin == std::string::npos ? fin : fin - debut));
            if (fin == std::string::npos) break;
            debut = fin + 1;
        }
    };
    if (v.estCellule()) {
        for (const auto& c : v.cellules) couper(c.versTexte());
    } else if (v.estChaine()) {
        for (std::size_t k = 0; k < v.nelem(); ++k) couper(v.chaines.at(k));
    } else if (v.estTexte()) {
        const int l = v.dims.empty() ? 0 : v.dims[0];
        if (l <= 1) {
            couper(v.versTexte());
        } else {
            // Un tableau de caractères : une ligne par rangée.
            const std::string t = v.versTexte();
            const std::size_t c = t.size() / (std::size_t)l;
            for (int i = 0; i < l; ++i) {
                std::string rangee;
                for (std::size_t j = 0; j < c; ++j)
                    rangee += t[(std::size_t)i + j * (std::size_t)l];
                while (!rangee.empty() && rangee.back() == ' ') rangee.pop_back();
                lignes.push_back(rangee);
            }
        }
    } else if (v.estNumerique() && !v.estVide()) {
        lignes.push_back(v.versTexte());
    }
    return lignes;
}

Valeur positionBulle(const Serie& s, const BulleDonnees& b) {
    double x, y, z;
    if (!pointBulle(s, b, x, y, z)) return Valeur::vide();
    if (serieEspace(s)) return Valeur::ligne({x, y, z});
    return Valeur::ligne({x, y});
}

// Le texte de la bulle selon UpdateFcn, s'il y en a une : elle reçoit un
// vide et une structure (Target, Position), et rend le texte. Une erreur
// s'écrit et laisse le texte par défaut.
void appliquerMiseAJour(Interpreteur& it, Figure& f, int axe, Serie& s, BulleDonnees& b) {
    b.lignes.clear();
    if (!f.valeursInterface) return;
    auto rappel = f.valeursInterface->autres.find("DataCursorUpdateFcn");
    if (rappel == f.valeursInterface->autres.end() || rappel->second.estVide()) return;
    Valeur info = Valeur::structureVide();
    for (const auto& a : f.axes)
        if (a && a->identifiant == axe)
            info.poserChamp("Target", poigneeTrace(f.numero, *a, s.identifiant));
    info.poserChamp("Position", positionBulle(s, b));
    const int identifiantSerie = s.identifiant, identifiantBulle = b.identifiant;
    const int numero = f.numero;
    std::vector<std::string> lignes;
    try {
        std::vector<Valeur> r;
        if (rappel->second.estCellule() && !rappel->second.cellules.empty()) {
            std::vector<Valeur> arguments = {Valeur::vide(), info};
            for (std::size_t k = 1; k < rappel->second.cellules.size(); ++k)
                arguments.push_back(rappel->second.cellules[k]);
            r = it.appelerValeur(rappel->second.cellules[0], arguments, 1);
        } else {
            r = it.appelerValeur(rappel->second, {Valeur::vide(), info}, 1);
        }
        if (!r.empty()) lignes = lignesRendues(r[0]);
    } catch (const ErreurMatlab& e) {
        it.sortie() << rapportErreur(e);
        it.sortie() << "Error in custom datatip string function.\n";
        it.sortie().flush();
        return;
    }
    // Le rappel a pu tout changer : on retrouve la bulle.
    auto fig = it.figures.find(numero);
    if (fig == it.figures.end() || !fig->second) return;
    for (auto& a : fig->second->axes)
        if (a && a->identifiant == axe)
            for (auto& serie : a->series)
                if (serie.identifiant == identifiantSerie)
                    for (auto& bulle : serie.bulles)
                        if (bulle.identifiant == identifiantBulle) bulle.lignes = lignes;
}

// --- les propriétés d'une bulle ---------------------------------------------

bool lireBulle(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    Designe d = designer(it, p);
    const Serie& s = *d.serie;
    const BulleDonnees& b = *d.bulle;
    double x = NAN, y = NAN, z = NAN;
    pointBulle(s, b, x, y, z);
    if (memeNom(nom, "DataIndex")) sortie = Valeur::scalaire((double)b.indice + 1);
    else if (memeNom(nom, "X")) sortie = Valeur::scalaire(x);
    else if (memeNom(nom, "Y")) sortie = Valeur::scalaire(y);
    else if (memeNom(nom, "Z")) sortie = serieEspace(s) ? Valeur::scalaire(z) : Valeur::vide();
    else if (memeNom(nom, "Location")) sortie = Valeur::texte(b.position);
    else if (memeNom(nom, "LocationMode"))
        sortie = Valeur::texte(b.positionImposee ? "manual" : "auto");
    else if (memeNom(nom, "SnapToDataVertex")) sortie = texteOnOff(b.accrochee);
    else if (memeNom(nom, "FontSize")) sortie = Valeur::scalaire(b.taillePolice);
    else if (memeNom(nom, "FontName")) sortie = Valeur::texte(b.nomPolice);
    else if (memeNom(nom, "FontAngle")) sortie = Valeur::texte(b.anglePolice);
    else if (memeNom(nom, "Interpreter")) sortie = Valeur::texte(b.interprete);
    else if (memeNom(nom, "Visible")) sortie = texteOnOff(b.visible);
    else if (memeNom(nom, "Type")) sortie = Valeur::texte("datatip");
    else if (memeNom(nom, "Tag")) sortie = Valeur::texte(b.etiquette);
    else if (memeNom(nom, "UserData")) sortie = b.donneesUtilisateur;
    else if (memeNom(nom, "Parent")) sortie = poigneeTrace(d.figure, *d.axe,
                                                           s.identifiant);
    else if (memeNom(nom, "Children")) sortie = Valeur::vide();
    else if (memeNom(nom, "Content")) {
        const std::vector<std::string> lignes = lignesBulle(s, b);
        Valeur c = Valeur::celluleDims({(int)lignes.size(), 1});
        for (std::size_t k = 0; k < lignes.size(); ++k) c.cellules[k] = Valeur::texte(lignes[k]);
        sortie = c;
    } else return false;
    return true;
}

bool ecrireBulle(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v) {
    Designe d = designer(it, p);
    Serie& s = *d.serie;
    BulleDonnees& b = *d.bulle;
    const char* classe = "DataTip";
    bool deplacee = false;
    if (memeNom(nom, "DataIndex")) {
        const double n = v.estNumerique() && v.nelem() == 1 ? v.scal() : NAN;
        if (!(n >= 1 && n == std::floor(n) && n <= (double)nombrePoints(s)))
            erreur("MATLAB:datatip:InvalidDataIndex",
                   "DataIndex must be a positive integer no greater than the number of data "
                   "points.");
        b.indice = (std::size_t)n - 1;
        b.accrochee = true;
        deplacee = true;
    } else if (memeNom(nom, "X") || memeNom(nom, "Y") || memeNom(nom, "Z")) {
        if (!(v.estNumerique() && v.nelem() == 1))
            erreur("MATLAB:hg:InvalidProperty", "Value must be a scalar.");
        const int axe = memeNom(nom, "X") ? 0 : memeNom(nom, "Y") ? 1 : 2;
        double voulu[3] = {0, 0, 0};
        pointBulle(s, b, voulu[0], voulu[1], voulu[2]);
        voulu[axe] = v.scal();
        if (b.accrochee) {
            std::size_t k = b.indice;
            if (plusProche(s, voulu, serieEspace(s), k)) b.indice = k;
        } else {
            for (int i = 0; i < 3; ++i) b.point[i] = voulu[i];
        }
        deplacee = true;
    } else if (memeNom(nom, "SnapToDataVertex")) {
        const bool accrochee = valeurOnOff(v, "SnapToDataVertex", classe);
        if (accrochee && !b.accrochee) {
            std::size_t k = b.indice;
            if (plusProche(s, b.point, serieEspace(s), k)) b.indice = k;
        } else if (!accrochee && b.accrochee) {
            pointBulle(s, b.indice, b.point[0], b.point[1], b.point[2]);
        }
        b.accrochee = accrochee;
        deplacee = true;
    } else if (memeNom(nom, "Location")) {
        b.position = choixParmi(v, "Location", classe,
                                {"northeast", "northwest", "southeast", "southwest"});
        b.positionImposee = true;
    } else if (memeNom(nom, "FontSize")) {
        if (!(v.estNumerique() && v.nelem() == 1 && v.scal() > 0))
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'FontSize' property of class 'DataTip'. Value must be a "
                   "scalar greater than zero.");
        b.taillePolice = v.scal();
    } else if (memeNom(nom, "FontName")) {
        b.nomPolice = v.versTexte();
    } else if (memeNom(nom, "FontAngle")) {
        b.anglePolice = choixParmi(v, "FontAngle", classe, {"normal", "italic"});
    } else if (memeNom(nom, "Interpreter")) {
        b.interprete = choixParmi(v, "Interpreter", classe, {"tex", "latex", "none"});
    } else if (memeNom(nom, "Visible")) {
        b.visible = valeurOnOff(v, "Visible", classe);
    } else if (memeNom(nom, "Tag")) {
        b.etiquette = v.versTexte();
    } else if (memeNom(nom, "UserData")) {
        b.donneesUtilisateur = v;
    } else if (memeNom(nom, "Type") || memeNom(nom, "Content") || memeNom(nom, "Children")) {
        erreur("MATLAB:class:SetProhibited",
               "Unable to set the '" + nom + "' property of class 'DataTip' because it is "
               "read-only.");
    } else {
        return false;
    }
    if (deplacee) {
        auto f = figureNumero(it, d.figure);
        appliquerMiseAJour(it, *f, d.axe->identifiant, s, b);
    }
    return true;
}

// --- l'objet DataCursorManager ----------------------------------------------

bool lireCurseur(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    auto f = figureNumero(it, (int)p.champ("NumeroFigure").scal());
    if (memeNom(nom, "Enable")) sortie = texteOnOff(f->outilSouris == "datacursor");
    else if (memeNom(nom, "SnapToDataVertex")) sortie = texteOnOff(f->curseurAccroche);
    else if (memeNom(nom, "DisplayStyle")) sortie = Valeur::texte(f->styleCurseur);
    else if (memeNom(nom, "Interpreter")) sortie = Valeur::texte(f->interpreteCurseur);
    else if (memeNom(nom, "Figure")) sortie = poigneeDeFigure(f->numero);
    else if (memeNom(nom, "UpdateFcn")) {
        sortie = Valeur::vide();
        if (f->valeursInterface) {
            auto r = f->valeursInterface->autres.find("DataCursorUpdateFcn");
            if (r != f->valeursInterface->autres.end()) sortie = r->second;
        }
    } else return false;
    return true;
}

bool ecrireCurseur(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v) {
    auto f = figureNumero(it, (int)p.champ("NumeroFigure").scal());
    const char* classe = "DataCursorManager";
    if (memeNom(nom, "Enable")) {
        const bool actif = valeurOnOff(v, "Enable", classe);
        if (actif) f->outilSouris = "datacursor";
        else if (f->outilSouris == "datacursor") f->outilSouris.clear();
    } else if (memeNom(nom, "SnapToDataVertex")) {
        f->curseurAccroche = valeurOnOff(v, "SnapToDataVertex", classe);
    } else if (memeNom(nom, "DisplayStyle")) {
        f->styleCurseur = choixParmi(v, "DisplayStyle", classe, {"datatip", "window"});
    } else if (memeNom(nom, "Interpreter")) {
        f->interpreteCurseur = choixParmi(v, "Interpreter", classe, {"tex", "latex", "none"});
        for (auto& a : f->axes)
            if (a)
                for (auto& s : a->series)
                    for (auto& b : s.bulles) b.interprete = f->interpreteCurseur;
    } else if (memeNom(nom, "UpdateFcn")) {
        if (!(v.estVide() || v.estFonction() || v.estCellule() || estTexte(v)))
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'UpdateFcn' property of class 'DataCursorManager'. "
                   "Value must be a function handle.");
        Valeur rappel = v;
        // Un nom de fonction en texte s'appelle comme sa poignée.
        if (estTexte(v) && !v.versTexte().empty()) {
            auto r = it.appeler("str2func", {v}, 1);
            if (!r.empty()) rappel = r[0];
        }
        if (!f->valeursInterface) f->valeursInterface = std::make_shared<ValeursInterface>();
        f->valeursInterface->autres["DataCursorUpdateFcn"] = rappel;
        // Les bulles déjà posées prennent le nouveau texte. Le rappel est du
        // code de l'utilisateur, qui peut ajouter une courbe ou supprimer une
        // bulle : on relève d'abord qui est là, puis on retrouve chacune.
        struct Repere { int axe, serie, bulle; };
        std::vector<Repere> reperes;
        for (const auto& a : f->axes)
            if (a)
                for (const auto& s : a->series)
                    for (const auto& b : s.bulles)
                        reperes.push_back({a->identifiant, s.identifiant, b.identifiant});
        const int numero = f->numero;
        for (const Repere& r : reperes) {
            auto fig = it.figures.find(numero);
            if (fig == it.figures.end() || !fig->second) break;
            Figure& figure = *fig->second;
            bool fait = false;
            for (auto& a : figure.axes) {
                if (!a || a->identifiant != r.axe) continue;
                for (auto& s : a->series) {
                    if (s.identifiant != r.serie) continue;
                    for (auto& b : s.bulles)
                        if (b.identifiant == r.bulle) {
                            appliquerMiseAJour(it, figure, r.axe, s, b);
                            fait = true;
                            break;
                        }
                    if (fait) break;
                }
                if (fait) break;
            }
        }
    } else if (memeNom(nom, "Figure")) {
        erreur("MATLAB:class:SetProhibited",
               "Unable to set the 'Figure' property of class 'DataCursorManager' because it "
               "is read-only.");
    } else {
        return false;
    }
    return true;
}

// Une poignée de figure ou d'axe en tête des arguments : la figure visée.
bool figureVisee(Interpreteur& it, const Valeur& v, int& numero) {
    if (v.classe != Classe::Objet || v.nelem() != 1 || !v.aChamp("NumeroFigure")) return false;
    if (v.nomObjet != CLASSE_FIGURE && !estClasseAxes(v.nomObjet)) return false;
    numero = (int)v.champ("NumeroFigure").scal();
    figureNumero(it, numero);
    return true;
}

// --- les fonctions ---------------------------------------------------------

// [x,y] = ginput(n), [x,y] = ginput, [x,y,button] = ginput(___).
FONCTION(fnGinput) {
    exigerArguments(args, 0, 1, "ginput");
    double n = INFINITY;
    if (!args.empty()) {
        const Valeur& a = args[0];
        n = a.estNumerique() && a.nelem() == 1 ? a.scal() : NAN;
        if (!(n >= 1 && n == std::floor(n)))
            erreur("MATLAB:ginput:InvalidN",
                   "Number of points to identify must be a positive integer.");
    }
    if (!it.crochetAttenteInterface)
        erreur("MATLAB:ginput:NoInteractiveFigure",
               "GINPUT needs an interactive figure; MatLibre figures are only clickable in "
               "the desktop. Give the coordinates directly instead.");
    // « If there are no axes, calling ginput creates a Cartesian axes
    // object. »
    auto f = figureCourante(it);
    if (f->axes.empty()) axesCourants(it);
    const int numero = f->numero;
    f->saisiePoints = true;
    f->saisieArretee = false;
    f->pointsSaisis.clear();
    // La figure rend la croix quoi qu'il arrive : Ctrl-C, une erreur.
    struct Garde {
        Interpreteur& it;
        int numero;
        ~Garde() {
            auto g = it.figures.find(numero);
            if (g != it.figures.end() && g->second) g->second->saisiePoints = false;
        }
    } garde{it, numero};
    auto fini = [&it, numero, n] {
        auto g = it.figures.find(numero);
        if (g == it.figures.end() || !g->second) return true;
        return g->second->saisieArretee || (double)(g->second->pointsSaisis.size() / 3) >= n;
    };
    it.crochetAttenteInterface(it, fini, -1);
    std::vector<double> x, y, bouton;
    auto g = it.figures.find(numero);
    if (g != it.figures.end() && g->second) {
        const std::vector<double>& p = g->second->pointsSaisis;
        for (std::size_t k = 0; k + 2 < p.size() && (double)x.size() < n; k += 3) {
            x.push_back(p[k]);
            y.push_back(p[k + 1]);
            bouton.push_back(p[k + 2]);
        }
        g->second->pointsSaisis.clear();
    }
    auto colonne = [](const std::vector<double>& v) {
        return v.empty() ? Valeur::vide() : Valeur::colonne(v);
    };
    std::vector<Valeur> sortie = {colonne(x)};
    if (nargout > 1) sortie.push_back(colonne(y));
    if (nargout > 2) sortie.push_back(colonne(bouton));
    return sortie;
}

// datatip(target), datatip(target,x,y), datatip(target,x,y,z),
// datatip(___,Name,Value), dt = datatip(___).
FONCTION(fnDatatip) {
    if (args.empty()) erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    Designe d = cibleBulle(it, args[0]);
    std::size_t k = 1;
    std::vector<double> coordonnees;
    while (k < args.size() && !estTexte(args[k])) {
        if (!(args[k].estNumerique() && args[k].nelem() == 1))
            erreur("MATLAB:datatip:InvalidCoordinates",
                   "Data tip coordinates must be numeric scalars.");
        coordonnees.push_back(args[k].scal());
        ++k;
    }
    if (!coordonnees.empty() && coordonnees.size() != 2 && coordonnees.size() != 3)
        erreur("MATLAB:datatip:InvalidCoordinates",
               "Specify the data tip location as x and y, or x, y and z.");
    if ((args.size() - k) % 2 != 0)
        erreur("MATLAB:datatip:InvalidNameValue", "Name-value arguments must come in pairs.");
    Serie& s = *d.serie;
    // SnapToDataVertex et DataIndex décident du point : ils se lisent
    // d'abord.
    bool accrochee = true, indexe = false;
    std::size_t indice = 0;
    for (std::size_t j = k; j + 1 < args.size(); j += 2) {
        const std::string nom = args[j].versTexte();
        if (memeNom(nom, "SnapToDataVertex"))
            accrochee = valeurOnOff(args[j + 1], "SnapToDataVertex", "DataTip");
        if (memeNom(nom, "DataIndex")) {
            if (!coordonnees.empty())
                erreur("MATLAB:datatip:DataIndexWithCoordinates",
                       "When you create a data tip using DataIndex, do not specify the x, y, "
                       "or z arguments.");
            const Valeur& v = args[j + 1];
            const double n = v.estNumerique() && v.nelem() == 1 ? v.scal() : NAN;
            if (!(n >= 1 && n == std::floor(n) && n <= (double)nombrePoints(s)))
                erreur("MATLAB:datatip:InvalidDataIndex",
                       "DataIndex must be a positive integer no greater than the number of "
                       "data points.");
            indice = (std::size_t)n - 1;
            indexe = true;
        }
    }
    BulleDonnees b;
    b.identifiant = s.prochaineBulle++;
    auto f = figureNumero(it, d.figure);
    b.interprete = f->interpreteCurseur;
    if (!coordonnees.empty()) {
        double voulu[3] = {coordonnees[0], coordonnees[1],
                           coordonnees.size() > 2 ? coordonnees[2] : 0.0};
        if (accrochee) {
            if (!plusProche(s, voulu, coordonnees.size() > 2, indice))
                erreur("MATLAB:datatip:NoData", "The target has no data points.");
        } else {
            for (int i = 0; i < 3; ++i) b.point[i] = voulu[i];
            if (coordonnees.size() < 3) {
                std::size_t proche = 0;
                double x, y, z;
                if (plusProche(s, voulu, false, proche) && pointBulle(s, proche, x, y, z))
                    b.point[2] = z;
            }
        }
    } else if (!indexe && !premierPoint(s, indice)) {
        erreur("MATLAB:datatip:NoData", "The target has no data points.");
    }
    b.indice = indice;
    b.accrochee = accrochee;
    s.bulles.push_back(b);
    const Valeur poignee = poigneeBulle(d.figure, d.axe->identifiant, s.identifiant,
                                        b.identifiant);
    try {
        for (std::size_t j = k; j + 1 < args.size(); j += 2) {
            const std::string nom = args[j].versTexte();
            if (memeNom(nom, "SnapToDataVertex") || memeNom(nom, "DataIndex")) continue;
            if (!ecrireBulle(it, poignee, nom, args[j + 1]))
                erreur("MATLAB:hg:InvalidProperty",
                       "Unrecognized property '" + nom + "' for class 'DataTip'.");
        }
    } catch (...) {
        Designe e = designer(it, poignee);
        auto& liste = e.serie->bulles;
        liste.erase(std::remove_if(liste.begin(), liste.end(),
                                   [&](const BulleDonnees& c) {
                                       return c.identifiant == b.identifiant;
                                   }),
                    liste.end());
        throw;
    }
    Designe e = designer(it, poignee);
    appliquerMiseAJour(it, *f, e.axe->identifiant, *e.serie, *e.bulle);
    if (nargout > 0) return {poignee};
    return {};
}

// datacursormode option, datacursormode, datacursormode(fig,option),
// datacursormode(ax,option), dcm = datacursormode, dcm = datacursormode(fig).
FONCTION(fnDatacursormode) {
    exigerArguments(args, 0, 2, "datacursormode");
    std::size_t k = 0;
    int numero = 0;
    if (!args.empty() && figureVisee(it, args[0], numero)) k = 1;
    else if (!args.empty() && args[0].estNumerique() && args[0].nelem() == 1 &&
             it.figures.count((int)args[0].scal())) {
        numero = (int)args[0].scal();
        k = 1;
    }
    if (numero == 0) numero = figureCourante(it)->numero;
    auto f = figureNumero(it, numero);
    if (k < args.size()) {
        const std::string option = estTexte(args[k]) ? minuscules(args[k].versTexte()) : "";
        bool actif;
        if (option == "on") actif = true;
        else if (option == "off") actif = false;
        else if (option == "toggle") actif = f->outilSouris != "datacursor";
        else
            erreur("MATLAB:datacursormode:BadMode",
                   "DATACURSORMODE takes 'on', 'off' or 'toggle'.");
        if (actif) f->outilSouris = "datacursor";
        else if (f->outilSouris == "datacursor") f->outilSouris.clear();
    } else if (nargout == 0) {
        // Sans option, il bascule.
        if (f->outilSouris == "datacursor") f->outilSouris.clear();
        else f->outilSouris = "datacursor";
    }
    if (nargout > 0) return {poigneeCurseur(numero)};
    return {};
}

// info = getCursorInfo(dcm) : Target, Position et DataIndex de chaque
// bulle de la figure.
FONCTION(fnGetCursorInfo) {
    (void)nargout;
    exigerArguments(args, 1, 1, "getCursorInfo");
    if (!estCurseur(args[0]))
        erreur("MATLAB:UndefinedFunction",
               "Undefined function 'getCursorInfo' for input arguments of type '" +
                   std::string(args[0].classe == Classe::Objet ? args[0].nomObjet
                                                               : nomClasse(args[0].classe)) +
                   "'.");
    auto f = figureNumero(it, (int)args[0].champ("NumeroFigure").scal());
    struct Element {
        Valeur cible, position;
        double indice;
    };
    std::vector<Element> elements;
    for (const auto& a : f->axes)
        if (a)
            for (const auto& s : a->series)
                for (const auto& b : s.bulles)
                    elements.push_back({poigneeTrace(f->numero, *a, s.identifiant),
                                        positionBulle(s, b), (double)b.indice + 1});
    Valeur info = Valeur::structureVide();
    if (elements.empty()) {
        info.dims = {0, 0};
        return {info};
    }
    info.dims = {(int)elements.size(), 1};
    for (std::size_t k = 0; k < elements.size(); ++k) {
        info.poserChamp("Target", elements[k].cible, k);
        info.poserChamp("Position", elements[k].position, k);
        info.poserChamp("DataIndex", Valeur::scalaire(elements[k].indice), k);
    }
    return {info};
}

}  // namespace

bool estPoigneePointage(const Valeur& v) { return estBulle(v) || estCurseur(v); }

bool lirePointage(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie) {
    if (estBulle(p)) return lireBulle(it, p, nom, sortie);
    if (estCurseur(p)) return lireCurseur(it, p, nom, sortie);
    return false;
}

bool ecrirePointage(Interpreteur& it, const Valeur& p, const std::string& nom,
                    const Valeur& v) {
    if (estBulle(p)) return ecrireBulle(it, p, nom, v);
    if (estCurseur(p)) return ecrireCurseur(it, p, nom, v);
    return false;
}

bool supprimerPointage(Interpreteur& it, const Valeur& p) {
    if (estCurseur(p)) return true;
    if (!estBulle(p)) return false;
    for (std::size_t e = 0; e < std::max<std::size_t>(p.nelem(), 1); ++e) {
        try {
            Designe d = designer(it, p, e);
            auto& liste = d.serie->bulles;
            const int identifiant = d.bulle->identifiant;
            liste.erase(std::remove_if(liste.begin(), liste.end(),
                                       [&](const BulleDonnees& b) {
                                           return b.identifiant == identifiant;
                                       }),
                        liste.end());
        } catch (const ErreurMatlab&) {
            // Déjà supprimée : delete n'a rien à faire.
        }
    }
    return true;
}

bool vuePointage(Interpreteur& it, const Valeur& p, Valeur& vue) {
    std::vector<const char*> noms;
    std::string classe;
    if (estBulle(p)) {
        classe = "DataTip";
        noms = {"X", "Y", "Z", "DataIndex", "Location", "FontSize", "Interpreter", "Visible"};
    } else if (estCurseur(p)) {
        classe = "DataCursorManager";
        noms = {"Enable", "SnapToDataVertex", "DisplayStyle", "Interpreter", "UpdateFcn",
                "Figure"};
    } else {
        return false;
    }
    vue = Valeur::structureVide();
    vue.classe = Classe::Objet;
    vue.nomObjet = classe;
    if (p.nelem() != 1) {
        vue.dims = p.dims;
        for (const char* nom : noms)
            for (std::size_t k = 0; k < p.nelem(); ++k) vue.poserChamp(nom, Valeur::vide(), k);
        return true;
    }
    for (const char* nom : noms) {
        Valeur valeur;
        try {
            if (lirePointage(it, p, nom, valeur)) {
                if (std::string(nom) == "Z" && valeur.estVide()) continue;
                vue.poserChamp(nom, valeur);
            }
        } catch (const ErreurMatlab&) {
        }
    }
    return true;
}

void enfantsBulles(const Figure& f, const Axes& a, const Serie& s, std::vector<Valeur>& sortie) {
    for (auto b = s.bulles.rbegin(); b != s.bulles.rend(); ++b)
        sortie.push_back(poigneeBulle(f.numero, a.identifiant, s.identifiant, b->identifiant));
}

Valeur poigneesBulles(int figure, int axe, const Serie& s) {
    Valeur v = Valeur::structureVide();
    v.dims = {(int)s.bulles.size(), 1};
    std::size_t k = 0;
    for (auto b = s.bulles.rbegin(); b != s.bulles.rend(); ++b, ++k) {
        v.poserChamp("NumeroFigure", Valeur::scalaire(figure), k);
        v.poserChamp("NumeroAxe", Valeur::scalaire(axe), k);
        v.poserChamp("NumeroSerie", Valeur::scalaire(s.identifiant), k);
        v.poserChamp("NumeroBulle", Valeur::scalaire(b->identifiant), k);
    }
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_BULLE;
    return v;
}

void poserBulleDonnees(Interpreteur& it, int figure, int axe, int serie, std::size_t indice,
                       const double point[3], bool ajouter) {
    auto trouve = it.figures.find(figure);
    if (trouve == it.figures.end() || !trouve->second) return;
    Figure& f = *trouve->second;
    std::shared_ptr<Axes> cible;
    for (const auto& a : f.axes)
        if (a && a->identifiant == axe) cible = a;
    if (!cible) return;
    Serie* s = nullptr;
    for (auto& candidate : cible->series)
        if (candidate.identifiant == serie) s = &candidate;
    if (!s || !porteBulles(*s) || indice >= nombrePoints(*s)) return;
    // « To create multiple data tips, hold the Shift key » ; une seule
    // bulle à la fois dans le style 'window'.
    if (!ajouter || f.styleCurseur == "window")
        for (auto& a : f.axes)
            if (a)
                for (auto& autre : a->series) autre.bulles.clear();
    BulleDonnees b;
    b.identifiant = s->prochaineBulle++;
    b.indice = indice;
    b.interprete = f.interpreteCurseur;
    b.accrochee = f.curseurAccroche;
    if (!b.accrochee)
        for (int k = 0; k < 3; ++k) b.point[k] = point[k];
    if (!b.accrochee && !serieEspace(*s)) b.point[2] = 0;
    s->bulles.push_back(b);
    appliquerMiseAJour(it, f, axe, *s, s->bulles.back());
}

void enregistrerPointage(Interpreteur& it) {
    it.enregistrer("ginput", fnGinput, "graphique",
                   "ginput  Lit des points cliques dans la figure.");
    it.enregistrer("datatip", fnDatatip, "graphique",
                   "datatip  Pose une bulle de donnees sur un point d'une courbe.");
    it.enregistrer("datacursormode", fnDatacursormode, "graphique",
                   "datacursormode  Le curseur de donnees de la figure.");
    it.enregistrer("getCursorInfo", fnGetCursorInfo, "graphique",
                   "getCursorInfo  Les bulles de donnees d'une figure.");
}

}  // namespace matlibre
