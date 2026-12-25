// ProprietesObjets.cpp — « get » et « set » sur les objets d'une classe
// d'utilisateur qui dérive de matlab.mixin.SetGet ou de
// matlab.mixin.SetGetExactNames (pages matlab.mixin.SetGet, get et set de
// cette classe). Les objets graphiques restent à ListeProprietes.cpp, qu'on
// enveloppe ici.
#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

#include "matlibre/Arbre.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "ControlesInternes.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

Builtin precedentGet = nullptr, precedentSet = nullptr;

using Definition = std::shared_ptr<DefinitionClasse>;

const char MIXIN[] = "matlab.mixin.SetGet";
const char MIXIN_EXACT[] = "matlab.mixin.SetGetExactNames";

bool derive(const DefinitionClasse& def, const char* ancetre) {
    return std::find(def.ancetres.begin(), def.ancetres.end(), ancetre) != def.ancetres.end();
}

// La classe de l'objet si elle vient d'un classdef et porte ce get et ce
// set ; rien pour un objet graphique ou une autre valeur. Un objet d'une
// classe qui ne dérive que de handle n'a ni l'un ni l'autre (« Provides set
// and get methods to access property values », dit la page de cette seule
// superclasse) : on le dit, plutôt que de ne rien faire.
Definition classeReglable(Interpreteur& it, const Valeur& v, const char* fonction) {
    if (v.classe != Classe::Objet || estPoigneeGraphique(v)) return nullptr;
    Definition def = it.classeDefinie(v.nomObjet);
    if (!def) return nullptr;
    if (derive(*def, MIXIN)) return def;
    erreur("MATLAB:UndefinedFunction",
           std::string("Undefined function '") + fonction + "' for input arguments of type '" +
               v.nomObjet + "'.");
}

bool texte(const Valeur& v) { return v.estTexte() || v.estChaine(); }

bool lisible(const DefinitionClasse& def, const std::string& nom) {
    return def.proprieteVisible(nom);
}

bool reglable(const DefinitionClasse& def, const std::string& nom) {
    const AttributsPropriete* a = def.attributsDe(nom);
    return !a || (!a->cachee && !a->constante && a->ecriture.publique());
}

// Le nom entier de la propriété que désigne NOM. « Inexact name matching »
// ne regarde ni la casse ni la fin du nom ; un nom entier l'emporte sur un
// début de nom, puis la plus petite priorité (PartialMatchPriority). Les
// propriétés qu'on ne peut pas atteindre d'ici ne comptent qu'en entier.
std::string proprieteDesignee(const DefinitionClasse& def, const std::string& nom,
                              bool ecriture) {
    const std::vector<std::string>& noms = def.ordreDeclaration;
    if (std::find(noms.begin(), noms.end(), nom) != noms.end()) return nom;
    if (!derive(def, MIXIN_EXACT) && !nom.empty()) {
        const std::string cherche = controles::minuscules(nom);
        for (const bool entier : {true, false}) {
            std::vector<std::string> trouves;
            int meilleure = 0;
            for (const auto& p : noms) {
                const std::string candidat = controles::minuscules(p);
                if (entier ? candidat != cherche
                           : candidat.compare(0, cherche.size(), cherche) != 0)
                    continue;
                if (!entier && !(ecriture ? reglable(def, p) : lisible(def, p))) continue;
                const AttributsPropriete* a = def.attributsDe(p);
                const int priorite = a ? a->prioritePartielle : 1;
                if (trouves.empty() || priorite < meilleure) {
                    trouves.assign(1, p);
                    meilleure = priorite;
                } else if (priorite == meilleure) {
                    trouves.push_back(p);
                }
            }
            if (trouves.size() == 1) return trouves[0];
            if (trouves.size() > 1) {
                std::string liste;
                for (const auto& p : trouves) liste += (liste.empty() ? "'" : ", '") + p + "'";
                erreur("MATLAB:class:AmbiguousProperty",
                       "The name '" + nom + "' is ambiguous for class '" + def.nom +
                           "'. It matches " + liste + ".");
            }
        }
    }
    erreur("MATLAB:class:InvalidProperty",
           "The name '" + nom + "' is not an accessible property for an instance of class '" +
               def.nom + "'.");
}

// get et set voient l'objet du dehors, même appelés par une méthode de sa
// classe — celle qui redéfinit set et passe la main à
// set@matlab.mixin.SetGet(...) ne doit pas ouvrir les propriétés privées à
// tout le monde. Une portée vide n'est celle d'aucune classe.
struct DuDehors : GardePortee {
    explicit DuDehors(Interpreteur& it) : GardePortee(it, std::make_shared<Portee>()) {}
};

Valeur lire(Interpreteur& it, const DefinitionClasse& def, const Valeur& objet,
            const std::string& nom) {
    const DuDehors dehors(it);
    return it.lireProprieteObjet(objet, proprieteDesignee(def, nom, false));
}

void ecrire(Interpreteur& it, const DefinitionClasse& def, const Valeur& objet,
            const std::string& nom, const Valeur& v) {
    const DuDehors dehors(it);
    it.ecrireProprieteObjet(objet, proprieteDesignee(def, nom, true), v);
}

// S = get(H) : un champ par propriété lisible, une structure par objet.
Valeur lireToutes(Interpreteur& it, const DefinitionClasse& def, const Valeur& h) {
    const std::size_t m = h.nelem();
    Valeur s = Valeur::structureVide();
    s.dims = {(int)m, 1};
    for (const auto& nom : def.ordreDeclaration) {
        if (!lisible(def, nom)) continue;
        for (std::size_t e = 0; e < m; ++e)
            s.poserChamp(nom, it.lireProprieteObjet(h.poigneeA(e), nom), e);
    }
    return s;
}

// S = set(H) : un champ par propriété réglable. La valeur est la cellule des
// valeurs possibles, vide quand elles ne se comptent pas ; les pages
// n'en montrent pas d'autre pour une classe d'utilisateur, et la
// vérification faite par une méthode set.Nom n'en donne pas.
Valeur valeursPossibles(const DefinitionClasse& def) {
    Valeur s = Valeur::structureVide();
    s.dims = {1, 1};
    for (const auto& nom : def.ordreDeclaration)
        if (reglable(def, nom)) s.poserChamp(nom, Valeur::celluleDims({0, 0}));
    return s;
}

[[noreturn]] void refuserPlusieurs() {
    erreur("MATLAB:class:RequireScalar", "H must be a single object when there is no output.");
}

// « get(H) » et « set(H) » sans sortie appellent getdisp et setdisp, qu'une
// classe peut redéfinir.
void montrer(Interpreteur& it, const Definition& def, const Valeur& h, const char* methode) {
    if (h.nelem() != 1) refuserPlusieurs();
    if (def->aMethode(methode)) {
        it.appelerMethode(h, methode, {}, 0);
        return;
    }
    const Valeur s = methode[0] == 'g' ? lireToutes(it, *def, h) : valeursPossibles(*def);
    it.appeler("disp", {s}, 0);
}

FONCTION(fnGetdisp) {
    exigerArguments(args, 1, 1, "getdisp");
    const Definition def = classeReglable(it, args[0], "getdisp");
    if (!def) return precedentGet(it, args, 0);
    (void)nargout;
    if (args[0].nelem() != 1) refuserPlusieurs();
    it.appeler("disp", {lireToutes(it, *def, args[0])}, 0);
    return {};
}

FONCTION(fnSetdisp) {
    exigerArguments(args, 1, 1, "setdisp");
    const Definition def = classeReglable(it, args[0], "setdisp");
    if (!def) return precedentSet(it, args, 0);
    (void)nargout;
    if (args[0].nelem() != 1) refuserPlusieurs();
    it.appeler("disp", {valeursPossibles(*def)}, 0);
    return {};
}

FONCTION(fnGet) {
    const Definition def = args.empty() ? nullptr : classeReglable(it, args[0], "get");
    if (!def) return precedentGet(it, args, nargout);
    exigerArguments(args, 1, 2, "get");
    const Valeur h = args[0];
    const std::size_t m = h.nelem();
    if (args.size() == 1) {
        if (nargout > 0) return {lireToutes(it, *def, h)};
        montrer(it, def, h, "getdisp");
        return {};
    }
    if (args[1].estCellule()) {
        // Une ligne par objet, une colonne par nom.
        const Valeur noms = args[1];
        const std::size_t n = noms.nelem();
        Valeur c = Valeur::celluleDims({(int)m, (int)n});
        for (std::size_t e = 0; e < m; ++e)
            for (std::size_t k = 0; k < n; ++k)
                c.cellules[e + k * m] = lire(it, *def, h.poigneeA(e), noms.cellules[k].versTexte());
        return {c};
    }
    const std::string nom = args[1].versTexte();
    if (m == 1) return {lire(it, *def, h, nom)};
    Valeur c = Valeur::celluleDims({(int)m, 1});
    for (std::size_t e = 0; e < m; ++e) c.cellules[e] = lire(it, *def, h.poigneeA(e), nom);
    return {c};
}

FONCTION(fnSet) {
    const Definition def = args.empty() ? nullptr : classeReglable(it, args[0], "set");
    if (!def) return precedentSet(it, args, nargout);
    const Valeur h = args[0];
    const std::size_t m = h.nelem();
    if (args.size() == 1) {
        if (nargout > 0) {
            if (m != 1) refuserPlusieurs();
            return {valeursPossibles(*def)};
        }
        montrer(it, def, h, "setdisp");
        return {};
    }
    if (args.size() == 2 && texte(args[1])) {   // les valeurs d'une propriété
        proprieteDesignee(*def, args[1].versTexte(), true);
        return {Valeur::celluleDims({0, 0})};
    }
    for (std::size_t k = 1; k < args.size();) {
        const Valeur a = args[k];
        if (a.classe == Classe::Structure) {
            if (a.nelem() != 1)
                erreur("MATLAB:class:InvalidStructure", "S must be a single structure.");
            for (const auto& nom : a.champs())
                for (std::size_t e = 0; e < m; ++e)
                    ecrire(it, *def, h.poigneeA(e), nom, a.champ(nom));
            ++k;
            continue;
        }
        if (k + 1 >= args.size() || !(a.estCellule() || texte(a)))
            erreur("MATLAB:class:PairedArgs", "Invalid parameter/value pair arguments.");
        const Valeur v = args[k + 1];
        k += 2;
        if (!a.estCellule()) {
            const std::string nom = a.versTexte();
            for (std::size_t e = 0; e < m; ++e) ecrire(it, *def, h.poigneeA(e), nom, v);
            continue;
        }
        const std::size_t n = a.nelem();
        const bool commune = v.estCellule() && v.nelem() == n && (m == 1 || v.nlignes() == 1);
        const bool chacun = v.estCellule() && (std::size_t)v.nlignes() == m && v.nelem() == m * n;
        if (!commune && !chacun)
            erreur("MATLAB:class:ValueArraySize",
                   "The cell array of values must have one row per object and one column per "
                   "property name.");
        for (std::size_t e = 0; e < m; ++e)
            for (std::size_t j = 0; j < n; ++j)
                ecrire(it, *def, h.poigneeA(e), a.cellules[j].versTexte(),
                       v.cellules[chacun ? e + j * m : j]);
    }
    return {};
}

}  // namespace

void enregistrerProprietesObjets(Interpreteur& it) {
    // Après ListeProprietes, dont on enveloppe les « get » et « set ».
    static std::once_flag pose;
    std::call_once(pose, [&it] {
        if (const EntreeNative* e = it.natif("get")) precedentGet = e->fonction;
        if (const EntreeNative* e = it.natif("set")) precedentSet = e->fonction;
    });
    for (const char* nom : {"get", "set"}) {
        const EntreeNative* e = it.natif(nom);
        const std::string aide = e ? e->aide : std::string();
        it.enregistrer(nom, nom[0] == 'g' ? fnGet : fnSet, "graphique", aide);
    }
    it.enregistrer("getdisp", fnGetdisp, "graphique",
                   "getdisp  Affiche les proprietes d'un objet, pour get.");
    it.enregistrer("setdisp", fnSetdisp, "graphique",
                   "setdisp  Affiche les proprietes reglables d'un objet, pour set.");
}

}  // namespace matlibre
