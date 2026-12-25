// Ce que chaque tracé est pour un programme MATLAB : la classe et la
// propriété Type de l'objet que rend « h = bar(...) », et les propriétés
// que tous les objets graphiques partagent (Visible, Tag, HandleVisibility,
// DeleteFcn...). Les pages « ... Properties » de MathWorks donnent les
// noms, les valeurs permises et les défauts.
#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <map>

#include "ObjetsTraces.h"
#include "matlibre/Controles.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

namespace {

std::string enMinuscules(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// La clé est ce que porte Serie::sorte, ou le mot du genre.
const std::map<std::string, SorteTrace>& sortes() {
#define PRIMITIVE "matlab.graphics.primitive."
#define TRACE "matlab.graphics.chart.primitive."
    static const std::map<std::string, SorteTrace> table{
        {"line", {"line", TRACE "Line", "Line"}},
        {"primitiveline", {"line", PRIMITIVE "Line", "Line"}},
        {"bar", {"bar", TRACE "Bar", "Bar"}},
        {"area", {"area", TRACE "Area", "Area"}},
        {"scatter", {"scatter", TRACE "Scatter", "Scatter"}},
        {"stem", {"stem", TRACE "Stem", "Stem"}},
        {"stair", {"stair", TRACE "Stair", "Stair"}},
        {"errorbar", {"errorbar", TRACE "ErrorBar", "ErrorBar"}},
        {"histogram", {"histogram", TRACE "Histogram", "Histogram"}},
        {"histogram2", {"histogram2", TRACE "Histogram2", "Histogram2"}},
        {"quiver", {"quiver", TRACE "Quiver", "Quiver"}},
        {"contour", {"contour", TRACE "Contour", "Contour"}},
        {"surface", {"surface", TRACE "Surface", "Surface"}},
        {"image", {"image", PRIMITIVE "Image", "Image"}},
        {"patch", {"patch", PRIMITIVE "Patch", "Patch"}},
        {"text", {"text", PRIMITIVE "Text", "Text"}},
        {"rectangle", {"rectangle", PRIMITIVE "Rectangle", "Rectangle"}},
        {"light", {"light", PRIMITIVE "Light", "Light"}},
        {"animatedline", {"animatedline", CLASSE_LIGNE_ANIMEE, "AnimatedLine"}},
        {"constantline",
         {"constantline", "matlab.graphics.chart.decoration.ConstantLine", "ConstantLine"}},
        {"constantregion",
         {"constantregion", "matlab.graphics.chart.decoration.ConstantRegion",
          "ConstantRegion"}},
        {"functionline",
         {"functionline", "matlab.graphics.function.FunctionLine", "FunctionLine"}},
        {"parameterizedfunctionline",
         {"parameterizedfunctionline", "matlab.graphics.function.ParameterizedFunctionLine",
          "ParameterizedFunctionLine"}},
        {"bubblechart", {"bubblechart", TRACE "BubbleChart", "BubbleChart"}},
        {"implicitfunctionline",
         {"implicitfunctionline", "matlab.graphics.function.ImplicitFunctionLine",
          "ImplicitFunctionLine"}},
        {"functioncontour",
         {"functioncontour", "matlab.graphics.function.FunctionContour", "FunctionContour"}},
        {"functionsurface",
         {"functionsurface", "matlab.graphics.function.FunctionSurface", "FunctionSurface"}},
        {"parameterizedfunctionsurface",
         {"parameterizedfunctionsurface", "matlab.graphics.function.ParameterizedFunctionSurface",
          "ParameterizedFunctionSurface"}}};
#undef PRIMITIVE
#undef TRACE
    return table;
}

const char* cleDuGenre(const Serie& s) {
    if (s.animee) return "animatedline";
    switch (s.genre) {
        case GenreTrace::Barres: return "bar";
        case GenreTrace::Points: return "scatter";
        case GenreTrace::Escalier: return "stair";
        case GenreTrace::Tige: return "stem";
        case GenreTrace::Aire: return "area";
        case GenreTrace::Image: return "image";
        case GenreTrace::Contour: return "contour";
        case GenreTrace::Surface: return "surface";
        case GenreTrace::Polygone: return "patch";
        case GenreTrace::Constante: return s.x.size() >= 2 ? "constantregion" : "constantline";
        case GenreTrace::Texte: return "text";
        case GenreTrace::Lumiere: return "light";
        case GenreTrace::Ligne: break;
    }
    return "line";
}

[[noreturn]] void refuserValeur(const std::string& nom, const std::string& permis) {
    erreur("MATLAB:datatypes:InvalidEnumValueFor",
           "Error setting property '" + nom + "'. Value must be " + permis + ".");
}

// Une valeur parmi des mots, sans casse.
std::string motPermis(const std::string& nom, const Valeur& v,
                      std::initializer_list<const char*> permis) {
    std::string liste;
    const std::string s = v.estTexte() || v.estChaine() ? enMinuscules(v.versTexte())
                                                        : std::string();
    for (const char* p : permis) {
        if (s == p) return s;
        liste += std::string(liste.empty() ? "one of: '" : ", '") + p + "'";
    }
    refuserValeur(nom, liste);
}

// 'on' ou 'off', vrai ou faux.
bool marchePermise(const std::string& nom, const Valeur& v) {
    if (v.estTexte() || v.estChaine()) return motPermis(nom, v, {"on", "off"}) == "on";
    if ((v.estNumerique() || v.classe == Classe::Logique) && v.nelem() == 1 && !v.estCreux())
        return v.re[0] != 0;
    refuserValeur(nom, "'on' or 'off'");
}

// Un rappel : une fonction, un texte, ou une cellule qui commence par l'un
// d'eux ; vide, aucun.
void exigerRappel(const std::string& nom, const Valeur& v) {
    const Valeur* tete = v.estCellule() && !v.cellules.empty() ? &v.cellules[0] : &v;
    if (v.nelem() == 0 || tete->estFonction() || tete->estTexte() ||
        tete->estChaine())
        return;
    refuserValeur(nom, "a function handle, a cell array, or text");
}

struct Defaut {
    const char* nom;      // en minuscules
    const char* ecrit;    // le nom de MATLAB
    const char* valeur;   // le défaut
    char genre;           // m : on/off ; r : rappel ; p, b : une liste ; l : lecture seule
};
const Defaut DEFAUTS[] = {
    {"hittest", "HitTest", "on", 'm'},
    {"pickableparts", "PickableParts", "visible", 'p'},
    {"buttondownfcn", "ButtonDownFcn", "", 'r'},
    {"createfcn", "CreateFcn", "", 'r'},
    {"deletefcn", "DeleteFcn", "", 'r'},
    {"busyaction", "BusyAction", "queue", 'b'},
    {"interruptible", "Interruptible", "on", 'm'},
    {"selected", "Selected", "off", 'm'},
    {"selectionhighlight", "SelectionHighlight", "on", 'm'},
    {"clipping", "Clipping", "on", 'm'},
    {"beingdeleted", "BeingDeleted", "off", 'l'},
};

const Defaut* defautDe(const std::string& nom) {
    const std::string n = enMinuscules(nom);
    for (const auto& d : DEFAUTS)
        if (n == d.nom) return &d;
    return nullptr;
}

}  // namespace

Valeur poigneeVide() {
    Valeur v = Valeur::structureVide();
    v.classe = Classe::Objet;
    v.nomObjet = "matlab.graphics.GraphicsPlaceholder";
    v.dims = {0, 0};
    return v;
}

const SorteTrace& sorteTrace(const Serie& s) {
    const auto& table = sortes();
    const auto trouve = table.find(s.sorte.empty() ? cleDuGenre(s) : s.sorte);
    return trouve == table.end() ? table.at("line") : trouve->second;
}

bool estSorteTrace(const std::string& cle) {
    return sortes().count(cle) > 0;
}

bool estClasseTrace(const std::string& classe) {
    for (const auto& kv : sortes())
        if (classe == kv.second.classe) return true;
    return false;
}

const char* nomCourtTrace(const std::string& classe) {
    for (const auto& kv : sortes())
        if (classe == kv.second.classe) return kv.second.nom;
    return "Line";
}

bool lireCommune(const Communes& c, const std::string& nom, Valeur& sortie) {
    const std::string n = enMinuscules(nom);
    if (n == "tag") { sortie = Valeur::texte(c.marque); return true; }
    if (n == "handlevisibility") { sortie = Valeur::texte(c.visibilitePoignee); return true; }
    if (n == "contextmenu" || n == "uicontextmenu") {
        const auto trouve = c.autres.find("contextmenu");
        sortie = trouve == c.autres.end() ? poigneeVide() : trouve->second;
        return true;
    }
    if (const Defaut* d = defautDe(nom)) {
        const auto trouve = c.autres.find(d->nom);
        sortie = trouve == c.autres.end() ? Valeur::texte(d->valeur) : trouve->second;
        return true;
    }
    return false;
}

bool ecrireCommune(Communes& c, const std::string& nom, const Valeur& v) {
    const std::string n = enMinuscules(nom);
    if (n == "tag") {
        if (!v.estTexte() && !v.estChaine() && v.nelem() != 0)
            refuserValeur("Tag", "a character vector or string scalar");
        c.marque = v.nelem() == 0 ? std::string() : v.versTexte();
        return true;
    }
    if (n == "handlevisibility") {
        c.visibilitePoignee = motPermis("HandleVisibility", v, {"on", "off", "callback"});
        return true;
    }
    if (n == "contextmenu" || n == "uicontextmenu") {
        c.autres["contextmenu"] = menuContexteOuErreur(v);
        return true;
    }
    const Defaut* d = defautDe(nom);
    if (!d) return false;
    switch (d->genre) {
        case 'm':
            c.autres[d->nom] = Valeur::texte(marchePermise(d->ecrit, v) ? "on" : "off");
            break;
        case 'p':
            c.autres[d->nom] =
                Valeur::texte(motPermis(d->ecrit, v, {"visible", "all", "none"}));
            break;
        case 'b':
            c.autres[d->nom] = Valeur::texte(motPermis(d->ecrit, v, {"queue", "cancel"}));
            break;
        case 'r':
            exigerRappel(d->ecrit, v);
            c.autres[d->nom] = v;
            break;
        default:
            erreur("MATLAB:class:SetProhibited",
                   "Unable to set '" + std::string(d->ecrit) + "', because it is read-only.");
    }
    return true;
}

bool estProprieteCommune(const std::string& nom) {
    const std::string n = enMinuscules(nom);
    for (const char* autre : {"tag", "handlevisibility", "contextmenu", "uicontextmenu", "visible",
                              "affectautolimits", "annotation", "userdata", "displayname",
                              "seriesindex"})
        if (n == autre) return true;
    return defautDe(nom) != nullptr;
}

bool estDecouvrable(const Communes& c) {
    return c.visibilitePoignee == "on";
}

}  // namespace matlibre
