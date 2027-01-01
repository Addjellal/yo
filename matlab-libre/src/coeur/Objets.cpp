// Objets.cpp — classes définies par l'utilisateur et tables associatives.
//
// Trois mécanismes du langage sont regroupés ici :
//   - la résolution des méthodes et des accesseurs d'une classe ;
//   - la construction de la structure « substruct » que reçoivent subsref
//     et subsasgn, telle que la documente MathWorks ;
//   - les tables « containers.Map », dont l'objet tient l'état
//     pour leur donner la sémantique de poignée.
#include <functional>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <memory>
#include <system_error>

#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/Unites.h"

namespace matlibre {

namespace fs = std::filesystem;

static bool contient(const std::vector<std::string>& liste, const std::string& nom);

static bool observee(const std::shared_ptr<DefinitionClasse>& def, const Valeur& objet,
                     const std::string& nom, bool ecriture);

std::shared_ptr<DefinitionClasse> Interpreteur::classeDe(const Valeur& v) {
    if (v.classe != Classe::Objet || v.nomObjet.empty()) return nullptr;
    return classeDefinie(v.nomObjet);
}

bool Interpreteur::classePossede(const Valeur& v, const std::string& methode) {
    auto def = classeDe(v);
    return def && def->aMethode(methode);
}

// Une méthode de la classe, ou héritée d'une classe mère : dedans, l'indexation
// d'un objet de la classe est celle du langage, sans passer par SUBSREF.
bool Interpreteur::dansMethodeDe(const std::string& classe) const {
    if (classe.empty()) return false;
    for (auto it = piles_.rbegin(); it != piles_.rend(); ++it) {
        const auto& p = *it;
        if (!p || !p->fonction) continue;
        const auto& proprietaire = p->fonction->classeProprietaire;
        if (proprietaire == classe || proprietaire.empty()) return !proprietaire.empty();
        const auto def = cacheClasses_.find(classe);
        return def != cacheClasses_.end() && def->second &&
               contient(def->second->ancetres, proprietaire);
    }
    return false;
}

// Dans son propre accesseur, une propriété se lit et s'écrit directement :
// « obj.X = v » dans set.X ne rappelle pas set.X, « obj.X » dans get.X ne
// rappelle pas get.X — sans quoi l'accesseur s'appellerait sans fin. Cela ne
// vaut que pour l'objet de l'accesseur : dans get.X, « autre.X » appelle
// get.X pour cet autre objet, comme un nœud qui interroge ses enfants. Une
// poignée se reconnaît à ses données, partagées ; un objet valeur se recopie
// dès qu'on le change, et tout objet y passe pour celui de l'accesseur.
bool Interpreteur::dansAccesseur(const std::string& accesseur, const Valeur& objet) const {
    for (auto it = piles_.rbegin(); it != piles_.rend(); ++it) {
        const auto& p = *it;
        if (!p || !p->fonction) continue;
        if (p->fonction->nom != accesseur) return false;
        if (!objet.poigneeObjet || p->fonction->entrees.empty()) return true;
        const auto lui = p->variables.find(p->fonction->entrees[0]);
        return lui == p->variables.end() || !lui->second.poigneeObjet ||
               lui->second.st == objet.st;
    }
    return false;
}

// Lire ou écrire une propriété d'un objet supprimé (page Handle Object
// Behavior).
static void exigerValide(const Valeur& objet) {
    if (objet.poigneeObjet && objet.st &&
        objet.st->suppression == ChampsStructure::Suppression::Faite)
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
}

static bool contient(const std::vector<std::string>& liste, const std::string& nom) {
    return std::find(liste.begin(), liste.end(), nom) != liste.end();
}

void Interpreteur::conclureHeritage(DefinitionClasse& def,
                                    const std::vector<std::string>& propresProprietes,
                                    const std::vector<std::string>& propresMethodes) {
    for (auto& kv : def.attributsProprietes) kv.second.definisseur = def.nom;
    def.definitAbstraits = !def.methodesAbstraites.empty();
    for (const auto& kv : def.attributsProprietes)
        if (kv.second.abstraite) def.definitAbstraits = true;
    for (const auto& nomParent : def.parents) {
        auto parent = classeDefinie(nomParent);
        if (!parent || parent.get() == &def) continue;
        // « Sealed : this class cannot be subclassed. »
        if (parent->scellee)
            erreur("MatLibre:classe:superclasseScellee",
                   "Class '" + parent->nom + "' is Sealed and may not be used as a superclass.");
        for (const auto& nomMethode : propresMethodes) {
            auto heritee = parent->methodes.find(nomMethode);
            if (heritee == parent->methodes.end() || nomMethode == parent->nom) continue;
            const FonctionUtilisateur& m = *heritee->second;
            // « If true, the method cannot be redefined in a subclass. »
            if (m.scellee)
                erreur("MatLibre:classe:methodeScellee",
                       "Class '" + def.nom + "' cannot override the method '" + nomMethode +
                           "' because it is Sealed in class '" + m.classeProprietaire + "'.");
            // Une liste d'accès qui ne nomme ni la classe ni ses ancêtres
            // interdit de redéfinir la méthode (page Class Members Access).
            if (m.acces.genre == Visibilite::Liste) {
                // Ses superclasses : tous ses parents, pas seulement celui-ci.
                bool permis = contient(m.acces.classes, def.nom);
                for (const auto& a : def.ancetres) permis = permis || contient(m.acces.classes, a);
                if (!permis)
                    erreur("MatLibre:classe:redefinitionInterdite",
                           "Class '" + def.nom + "' is not allowed to override the method '" +
                               nomMethode + "' because neither it nor its superclasses have "
                               "been granted access to the method by class '" +
                               m.classeProprietaire + "'.");
            }
        }
        // Une propriété héritée garde les attributs de la classe qui la
        // déclare ; redéclarée, elle prend ceux de la sous-classe.
        for (const auto& kv : parent->attributsProprietes)
            if (!contient(propresProprietes, kv.first) && !def.attributsProprietes.count(kv.first))
                def.attributsProprietes[kv.first] = kv.second;
        for (const auto& kv : parent->validations)
            if (!contient(propresProprietes, kv.first)) def.validations.insert(kv);
        for (const auto& kv : parent->methodesAbstraites)
            if (!def.methodesAbstraites.count(kv.first))
                def.methodesAbstraites[kv.first] = kv.second;
    }
    // Ses destructeurs, de sa méthode delete à celles des plus lointains
    // ancêtres. « MATLAB will not call a noncompliant delete method when
    // destroying objects of the class » : un seul argument, sans sortie ni
    // bloc « arguments », ni Sealed, ni Static.
    def.destructeurs.clear();
    auto propre = def.methodes.find("delete");
    if (def.poignee && propre != def.methodes.end() && contient(propresMethodes, "delete")) {
        const FonctionUtilisateur& d = *propre->second;
        if (d.entrees.size() == 1 && !d.variadiqueEntree() && d.sorties.empty() && !d.scellee &&
            !contient(def.statiques, "delete") &&
            !(d.validation && d.validation->entreesDeclarees))
            def.destructeurs.push_back({0, propre->second});
    }
    for (const auto& nomParent : def.parents) {
        auto parent = classeDefinie(nomParent);
        if (!parent || parent.get() == &def) continue;
        for (const auto& d : parent->destructeurs)
            if (std::none_of(def.destructeurs.begin(), def.destructeurs.end(),
                             [&](const auto& x) { return x.second == d.second; }))
                def.destructeurs.push_back({d.first + 1, d.second});
    }
    std::stable_sort(def.destructeurs.begin(), def.destructeurs.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });
    // Une méthode abstraite qu'un parent ou la classe implémente ne l'est
    // plus.
    // Une liste d'accès réserve l'implémentation aux classes qu'elle nomme
    // et à leurs sous-classes : « a subclass outside the list cannot
    // implement the abstract method so that subclass is itself abstract ».
    std::vector<std::string> refusees;
    for (auto it = def.methodesAbstraites.begin(); it != def.methodesAbstraites.end();) {
        auto m = def.methodes.find(it->first);
        bool implementee = m != def.methodes.end();
        if (implementee && it->second->acces.genre == Visibilite::Liste) {
            const std::string& c = m->second->classeProprietaire;
            auto kc = c == def.nom ? nullptr : classeDefinie(c);
            const auto& ancetres = kc ? kc->ancetres : def.ancetres;
            const auto& liste = it->second->acces.classes;
            bool permis = contient(liste, c);
            for (const auto& a : ancetres) permis = permis || contient(liste, a);
            if (!permis) refusees.push_back(it->first);
            implementee = permis;
        }
        it = implementee ? def.methodesAbstraites.erase(it) : std::next(it);
    }
    // Ce qui reste d'abstrait et que la classe n'a pas déclaré elle-même :
    // hérité, non implémenté.
    def.aImplementer.clear();
    for (const auto& kv : def.methodesAbstraites)
        if (!contient(propresMethodes, kv.first) || contient(refusees, kv.first))
            def.aImplementer.push_back(kv.first);
    for (const auto& kv : def.attributsProprietes)
        if (kv.second.abstraite && kv.second.definisseur != def.nom)
            def.aImplementer.push_back(kv.first);
    def.lecturesControlees = def.ecrituresControlees = def.membresMasques = false;
    def.proprietesObservees = false;
    for (const auto& kv : def.attributsProprietes) {
        if (kv.second.observable || kv.second.observableLecture) def.proprietesObservees = true;
        if (!def.proprieteVisible(kv.first)) def.membresMasques = true;
        if (!kv.second.lecture.publique()) def.lecturesControlees = true;
        if (!kv.second.ecriture.publique() || kv.second.constante) def.ecrituresControlees = true;
    }
}

// --------------------------------------------------- attributs d'accès (E3)

std::shared_ptr<DefinitionClasse> Interpreteur::classeAccesDe(const FonctionUtilisateur& f) {
    if (auto k = f.classeAcces.lock()) return k;
    if (f.nomClasseAcces.empty()) return nullptr;
    return classeDefinie(f.nomClasseAcces);
}

std::shared_ptr<DefinitionClasse> Interpreteur::classeDuCode() {
    if (piles_.empty() || !piles_.back() || !piles_.back()->fonction) return nullptr;
    return classeAccesDe(*piles_.back()->fonction);
}

// K est D, ou l'une de ses sous-classes.
static bool estOuDerive(const std::shared_ptr<DefinitionClasse>& k, const std::string& d) {
    return k && (k->nom == d || contient(k->ancetres, d));
}

// public : tous ; private : la classe qui déclare le membre, seule ;
// protected : elle et ses sous-classes ; une liste {?A, ?B} : elle, les
// classes nommées et leurs sous-classes. « immutable » ne vaut que pour
// l'écriture et se règle à part.
bool Interpreteur::accesPermis(const NiveauAcces& niveau, const std::string& d,
                               const std::shared_ptr<DefinitionClasse>& k) {
    switch (niveau.genre) {
        case Visibilite::Publique: return true;
        case Visibilite::Privee:
        case Visibilite::Immuable: return k && k->nom == d;
        case Visibilite::Protegee: return estOuDerive(k, d);
        case Visibilite::Liste:
            if (k && k->nom == d) return true;
            for (const auto& c : niveau.classes)
                if (estOuDerive(k, c)) return true;
            return false;
    }
    return false;
}

// Une propriété privée qu'une sous-classe redéclare : « methods that
// refer to this property access the property of the class defining the
// method ». MatLibre range les propriétés à plat ; on laisse au moins la
// classe qui déclare sa propre propriété privée y accéder.
static bool proprePrivee(const DefinitionClasse& def, const std::shared_ptr<DefinitionClasse>& k,
                         const std::string& nom, bool lecture) {
    // L'objet doit être de la classe K ou d'une sous-classe : une classe
    // sans lien qui déclare une privée du même nom n'y a pas accès.
    if (!k || (def.nom != k->nom && !contient(def.ancetres, k->nom))) return false;
    const AttributsPropriete* p = k->attributsDe(nom);
    if (!p || p->definisseur != k->nom) return false;
    return (lecture ? p->lecture : p->ecriture).genre == Visibilite::Privee;
}

void Interpreteur::verifierLecture(const DefinitionClasse& def, const std::string& nom) {
    const AttributsPropriete* a = def.attributsDe(nom);
    if (!a || a->lecture.publique()) return;
    auto k = classeDuCode();
    if (accesPermis(a->lecture, a->definisseur, k) || proprePrivee(def, k, nom, true)) return;
    erreur("MATLAB:class:GetProhibited",
           "Getting the '" + nom + "' property of the '" + a->definisseur +
               "' class is not allowed.");
}

void Interpreteur::verifierEcriture(const DefinitionClasse& def, const std::string& nom) {
    const AttributsPropriete* a = def.attributsDe(nom);
    if (!a) return;
    // Une constante ne s'écrit jamais, pas même dans sa classe.
    if (a->constante)
        erreur("MatLibre:classe:constante",
               "Unable to set the '" + nom + "' property of class '" + a->definisseur +
                   "' because it is read-only.");
    if (a->ecriture.publique()) return;
    bool permis;
    if (a->ecriture.genre == Visibilite::Immuable) {
        // « The property can be set only in the constructor » : celui de la
        // classe qui la déclare.
        const auto& f = piles_.empty() || !piles_.back() ? nullptr : piles_.back()->fonction;
        const auto k = f ? classeAccesDe(*f) : nullptr;
        permis = f && f->constructeur && k && k->nom == a->definisseur;
    } else {
        auto k = classeDuCode();
        permis = accesPermis(a->ecriture, a->definisseur, k) || proprePrivee(def, k, nom, false);
    }
    if (!permis)
        erreur("MATLAB:class:SetProhibited",
               "Setting the '" + nom + "' property of the '" + a->definisseur +
                   "' class is not allowed.");
}

void Interpreteur::verifierAppel(const FonctionUtilisateur& f,
                                const std::shared_ptr<DefinitionClasse>& k) {
    if (accesPermis(f.acces, f.classeProprietaire, k)) return;
    // Une méthode redéfinie garde l'accès de celle qu'elle remplace : le
    // code d'une superclasse qui déclare ou hérite la méthode l'appelle sur
    // un objet de la sous-classe (patron de la méthode gabarit, stepImpl
    // d'un matlab.System).
    if (k && (k->methodes.count(f.nom) || k->methodesAbstraites.count(f.nom))) {
        auto proprietaire = classeDefinie(f.classeProprietaire);
        if (proprietaire && contient(proprietaire->ancetres, k->nom)) return;
    }
    // Un constructeur porte le nom qualifié de sa classe ; MATLAB le nomme
    // par son nom court, comme la classe (« Cannot access method 'MyClass'
    // in class 'MyClass'. »).
    std::string methode = f.nom;
    erreur("MATLAB:class:MethodRestricted",
           "Cannot access method '" + methode + "' in class '" + f.classeProprietaire + "'.");
}

std::vector<Valeur> Interpreteur::appelerMethodeParente(const std::string& methode,
                                                        const std::string& parent,
                                                        std::vector<Valeur> args,
                                                        int nargout) {
    // « Subclass methods can call superclass methods if both methods have
    // the same name. » La page ne parle que de la superclasse ; un ancêtre
    // plus lointain est accepté aussi.
    const auto ici = classeDuCode();
    if (!ici || !contient(ici->ancetres, parent))
        erreur("MatLibre:classe:appelParent",
               "'" + parent + "' is not a superclass of the class that calls '" + methode + "@" +
                   parent + "'.");
    if (auto def = classeDefinie(parent)) {
        auto m = def->methodes.find(methode);
        if (m != def->methodes.end()) return appelerUtilisateur(m->second, args, nargout);
    }
    // Les classes du système — handle, matlab.mixin… — n'ont pas de code :
    // leur « delete » n'a rien à faire, leur « disp » est celui des objets.
    if (methode == "delete") return {};
    if ((methode == "disp" || methode == "display") && args.size() == 1) {
        ecrireValeur(sortie(), vueVisible(args[0]), (int)format, formatCompact);
        return {};
    }
    // Le « get » et le « set » de matlab.mixin.SetGet, qu'une classe redéfinit.
    if (parent.rfind("matlab.mixin.SetGet", 0) == 0 &&
        (methode == "get" || methode == "set" || methode == "getdisp" || methode == "setdisp"))
        if (const EntreeNative* e = natif(methode)) return e->fonction(*this, args, nargout);
    erreur("MatLibre:classe:appelParent",
           "The class '" + parent + "' has no method '" + methode + "'.");
}

void Interpreteur::verifierInstanciation(const DefinitionClasse& def) {
    // « When you define any abstract methods or properties, MATLAB
    // automatically sets the class Abstract attribute to true. »
    if (def.abstraite || def.definitAbstraits)
        erreur("MatLibre:classe:abstraite",
               "Abstract classes cannot be instantiated. Class '" + def.nom +
                   "' defines abstract methods and/or properties.");
    if (!def.aImplementer.empty())
        erreur("MatLibre:classe:abstraite",
               "Abstract classes cannot be instantiated. Class '" + def.nom +
                   "' inherits abstract methods or properties but does not implement them. "
                   "See the list of methods and properties that '" + def.nom +
                   "' must implement if you do not intend the class to be abstract.");
}

// --- les exceptions -----------------------------------------------------------

// Le nom de la fonction native qui a levé l'erreur (« Error using cat »). La
// pile de MATLAB ne le porte pas, et « rethrow » l'écrit pourtant encore :
// il se range à part, hors des propriétés visibles.
static const std::string champNative = "\x01native";

static Valeur pileEnStructure(const std::vector<CadreErreur>& suite) {
    Valeur pile = Valeur::structureVide();
    pile.st = std::make_shared<ChampsStructure>();
    pile.st->ordre = {"file", "name", "line"};
    pile.dims = {(int)suite.size(), 1};
    for (const auto& champ : pile.st->ordre)
        pile.st->champs[champ] = std::vector<Valeur>(suite.size(), Valeur::vide());
    for (std::size_t k = 0; k < suite.size(); ++k) {
        pile.st->champs["file"][k] = Valeur::texte(suite[k].fichier);
        pile.st->champs["name"][k] = Valeur::texte(suite[k].nom);
        pile.st->champs["line"][k] = Valeur::scalaire(suite[k].ligne);
    }
    return pile;
}

bool Interpreteur::estException(const Valeur& v) {
    if (v.classe != Classe::Objet || !v.st) return false;
    if (v.nomObjet == "MException") return true;
    auto def = classeDefinie(v.nomObjet);
    return def && contient(def->ancetres, "MException");
}

Valeur Interpreteur::objetErreur(const ErreurMatlab& e) const {
    Valeur err = e.objet ? *std::static_pointer_cast<const Valeur>(e.objet)
                         : Valeur::structureVide();
    err.poserChamp("identifier", Valeur::texte(e.identifiant));
    err.poserChamp("message", Valeur::texte(e.message));
    if (!err.aChamp("cause")) err.poserChamp("cause", Valeur::celluleDims({0, 0}));
    // « err.stack » : un cadre par appel, du plus profond au plus haut —
    // ceux que l'erreur a traversés, puis ceux qui tournent encore, à
    // commencer par la fonction du « try ». Une erreur relancée garde la
    // pile qu'elle avait.
    std::vector<CadreErreur> suite = e.pile;
    if (!e.pileFigee) {
        auto debut = cadres.rbegin();
        if (e.passerCadre && debut != cadres.rend()) ++debut;
        suite.insert(suite.end(), debut, cadres.rend());
    }
    suite.erase(std::remove_if(suite.begin(), suite.end(),
                               [](const CadreErreur& c) { return c.nom.empty(); }),
                suite.end());
    err.poserChamp("stack", pileEnStructure(suite));
    if (!err.aChamp("Correction")) err.poserChamp("Correction", Valeur::vide());
    err.classe = Classe::Objet;
    if (!e.objet) err.nomObjet = "MException";
    if (e.fonctionNative.empty()) err.st->champs.erase(champNative);
    else err.st->champs[champNative] = {Valeur::texte(e.fonctionNative)};
    return err;
}

ErreurMatlab Interpreteur::erreurDe(const Valeur& objet) {
    auto texteDe = [&](const char* nom) {
        return objet.aChamp(nom) ? objet.champ(nom).versTexte() : std::string();
    };
    ErreurMatlab e(texteDe("identifier"), texteDe("message"));
    if (objet.classe == Classe::Objet) {
        e.objet = std::make_shared<const Valeur>(objet);
        auto native = objet.st->champs.find(champNative);
        if (native != objet.st->champs.end() && !native->second.empty())
            e.fonctionNative = native->second[0].versTexte();
    }
    if (!objet.aChamp("stack")) return e;
    const Valeur pile = objet.champ("stack");
    if (!pile.estStructure()) return e;
    for (std::size_t k = 0; k < pile.nelem(); ++k) {
        CadreErreur c;
        if (pile.aChamp("name")) c.nom = pile.champ("name", k).versTexte();
        if (pile.aChamp("file")) c.fichier = pile.champ("file", k).versTexte();
        if (pile.aChamp("line")) {
            // « Invalid line values, such as NaN or Inf, become 0 »
            const Valeur ligne = pile.champ("line", k);
            const double l = ligne.nelem() > 0 ? ligne.scal() : 0.0;
            c.ligne = l > -1e9 && l < 1e9 ? (int)l : 0;
        }
        e.pile.push_back(c);
    }
    return e;
}

Valeur Interpreteur::vueVisible(const Valeur& v) {
    if (v.classe != Classe::Objet || !v.st) return v;
    if (v.poigneeObjet && v.st->suppression == ChampsStructure::Suppression::Faite) return v;
    // Un tableau hétérogène montre les propriétés de la classe commune, pas
    // celles que seul un de ses éléments possède.
    bool melange = false;
    for (const auto& e : v.cellules) melange = melange || e.nomObjet != v.nomObjet;
    auto def = melange ? classeDefinie(v.nomObjet) : classeDe(v);
    if (!def) return v;
    if (melange) {
        Valeur vue = v.enColonnes();
        vue.st = std::make_shared<ChampsStructure>();
        for (const auto& nom : def->ordreDeclaration) {
            if (!def->proprieteVisible(nom)) continue;
            vue.st->ordre.push_back(nom);
            vue.st->champs[nom] = std::vector<Valeur>(v.nelem(), Valeur::vide());
        }
        return vue;
    }
    // « When displaying an object, MATLAB calls any defined get methods for
    // the properties it displays » — les propriétés Dependent en sont —, et
    // « if a get method errors, MATLAB suppresses the error and omits that
    // property ». Un tableau ne montre que les noms.
    auto calculee = [&](const std::string& nom) {
        return contient(def->dependantes, nom) || def->aMethode("get." + nom);
    };
    bool accesseurs = false;
    for (const auto& nom : def->ordreDeclaration) accesseurs = accesseurs || calculee(nom);
    if (!def->membresMasques && !accesseurs) return v;
    // Une copie, qui ne partage rien avec l'objet : un objet poignée garde
    // ses champs.
    Valeur vue = v.enColonnes();
    if (accesseurs) {
        std::vector<std::string> ordre;
        for (const auto& nom : def->ordreDeclaration) {
            if (!def->proprieteVisible(nom)) continue;
            if (calculee(nom)) {
                std::vector<Valeur> valeurs(v.nelem(), Valeur::vide());
                if (v.nelem() == 1) {
                    try {
                        valeurs[0] = lireProprieteObjet(v, nom);
                    } catch (const ErreurMatlab&) {
                        vue.retirerChamp(nom);
                        continue;
                    }
                }
                vue.st->champs[nom] = std::move(valeurs);
            } else if (!vue.st->champs.count(nom)) {
                continue;
            }
            ordre.push_back(nom);
        }
        for (const auto& nom : vue.st->ordre)
            if (!contient(ordre, nom)) ordre.push_back(nom);
        vue.st->ordre = std::move(ordre);
    }
    for (const auto& kv : def->attributsProprietes)
        if (!def->proprieteVisible(kv.first)) vue.retirerChamp(kv.first);
    return vue;
}

namespace {

// Vrai pour une expression faite de littéraux seuls — « 0 », « 'abc' »,
// « [1 2 3] », « -1 » — : elle ne nomme rien, son contexte ne change rien
// à sa valeur, et la construction d'un objet s'épargne une portée.
bool litteralPur(const NoeudPtr& n) {
    if (!n) return true;
    if (n->chaine > CHAINE_LONGUE) {
        std::vector<const Noeud*> maillons;
        if (!litteralPur(descendreChaine(n, maillons))) return false;
        for (const Noeud* m : maillons)
            if (m->enfants.size() > 1 && !litteralPur(m->enfants[1])) return false;
        return true;
    }
    switch (n->type) {
    case TypeN::Nombre: case TypeN::Litteral: case TypeN::LitteralChaine:
        return true;
    case TypeN::OpBinaire: case TypeN::OpUnaire: case TypeN::OpPostfixe:
    case TypeN::Plage: case TypeN::Matrice: case TypeN::Cellule:
        break;
    default:
        return false;
    }
    if (!n->acces.empty() || !n->cibles.empty()) return false;
    for (const auto& e : n->enfants)
        if (!litteralPur(e)) return false;
    for (const auto& rangee : n->rangees)
        for (const auto& e : rangee)
            if (!litteralPur(e)) return false;
    return true;
}

// La valeur des fonctions sans argument qu'une valeur par défaut écrit le
// plus souvent seules.
bool valeurNommee(const std::string& nom, Valeur& v) {
    if (nom == "true" || nom == "false") v = Valeur::booleen(nom == "true");
    else if (nom == "pi") v = Valeur::scalaire(M_PI);
    else if (nom == "Inf" || nom == "inf") v = Valeur::scalaire(INFINITY);
    else if (nom == "NaN" || nom == "nan") v = Valeur::scalaire(NAN);
    else if (nom == "eps") v = Valeur::scalaire(std::ldexp(1.0, -52));
    else return false;
    return true;
}

// Vrai si la classe redéfinit NOM : une fonction locale de son fichier, ou
// une fonction de son dossier private/ (cherchée une fois par classe).
bool nomMasque(DefinitionClasse& def, const std::string& nom) {
    if (def.fonctionsLocales.count(nom)) return true;
    auto deja = def.nomsMasques.find(nom);
    if (deja != def.nomsMasques.end()) return deja->second;
    bool masque = false;
    if (!def.fichier.empty() && def.fichier[0] != '<') {
        std::error_code ec;
        const fs::path prive = fs::path(def.fichier).parent_path() / "private" / (nom + ".m");
        masque = fs::exists(prive, ec);
    }
    def.nomsMasques[nom] = masque;
    return masque;
}

}  // namespace

Valeur Interpreteur::evaluerDansClasse(DefinitionClasse& def, const NoeudPtr& expression) {
    // « evaluated in the context of the class file », toujours : jamais dans
    // le cadre de l'appelant, dont les droits, le dossier private/ et les
    // variables ne regardent pas la classe. Une valeur par défaut appelle
    // ainsi une méthode statique privée de sa classe, une fonction locale
    // du fichier ou une fonction de private/, et lit une constante d'une
    // autre classe avec les droits de sa classe, d'où qu'on la construise.
    if (litteralPur(expression)) return evaluer(expression);
    // « true », « pi »... seuls : leur valeur, sans portée ni recherche, à
    // moins que la classe ne les redéfinisse (fonction locale, private/).
    // Évalués dans le cadre de l'appelant, ils y liraient ses variables.
    if (expression->type == TypeN::Ident && expression->acces.empty()) {
        Valeur v;
        if (valeurNommee(expression->texte, v) && !nomMasque(def, expression->texte))
            return v;
    }
    auto portee = std::make_shared<Portee>();
    portee->nomFonction = def.nom;
    portee->fonction = contexteDeClasse(def);
    GardePortee garde(*this, portee);
    return evaluer(expression);
}

std::shared_ptr<FonctionUtilisateur> Interpreteur::contexteDeClasse(DefinitionClasse& def) {
    if (!def.contexteDefauts) {
        def.contexteDefauts = std::make_shared<FonctionUtilisateur>();
        def.contexteDefauts->nom = def.nom;
        def.contexteDefauts->classeAcces = classeDefinie(def.nom);
        def.contexteDefauts->nomClasseAcces = def.nom;
        // Son fichier et ses fonctions locales : le dossier private/ de la
        // classe et les fonctions écrites après le classdef restent visibles.
        def.contexteDefauts->fichier = def.fichier;
        def.contexteDefauts->voisines = def.fonctionsLocales;
    }
    return def.contexteDefauts;
}

Valeur Interpreteur::evaluerDefaut(DefinitionClasse& def, const std::string& nom,
                                   const NoeudPtr& expression) {
    // Une valeur par défaut, constante ou non, s'évalue une fois par classe,
    // puis se relit : « MATLAB evaluates a default expression when the
    // property value is first needed », « The same default value is then
    // used for all instances of a class », « MATLAB does not reevaluate the
    // default expression unless the class definition is cleared from
    // memory » (page « Initialize Property Values »). « x = rand » vaut
    // donc la même chose dans chaque objet, et une poignée par défaut
    // (« m = containers.Map() », un objet d'une classe handle) est la même
    // pour tous : « uses the same object handle as the default for the
    // property in all instances ». Une valeur, elle, se copie à l'écriture
    // (Tampon.h, detacherStructure) : un objet qui modifie sa structure ou
    // son tableau par défaut ne touche ni les autres ni celle-ci.
    //
    // La valeur se range dans la classe qui déclare la propriété, où elle
    // s'évalue : une sous-classe lit celle de son parent, comme un objet
    // du parent. Le contrôle des droits d'une constante se fait, lui, à
    // chaque lecture (lireConstante). Une évaluation qui échoue ne laisse
    // rien : la suivante la refait.
    auto origine = def.origineDefauts.find(nom);
    auto declarante = origine != def.origineDefauts.end() ? classeDefinie(origine->second)
                                                          : nullptr;
    DefinitionClasse& classe = declarante ? *declarante : def;
    auto deja = classe.defautsEvalues.find(nom);
    if (deja != classe.defautsEvalues.end()) return deja->second;
    // L'expression est celle de la classe déclarante, non la copie que la
    // sous-classe en a reçue : rangée là, la valeur doit être la sienne.
    auto propre = classe.defauts.find(nom);
    const NoeudPtr ecrite =
        propre != classe.defauts.end() && propre->second ? propre->second : expression;
    // Sans valeur écrite, celle que donnent la classe et la taille
    // déclarées ; l'une et l'autre passent la validation de la propriété.
    Valeur valeur;
    auto declaree = classe.validations.find(nom);
    if (ecrite) valeur = evaluerDansClasse(classe, ecrite);
    else if (declaree != classe.validations.end()) valeur = defautImplicite(*declaree->second);
    // Une classe sans valeur vide ici (un composant graphique, handle,
    // function_handle) : la propriété reste vide jusqu'à sa première écriture.
    const bool enAttente = !ecrite && valeur.classe == Classe::Double && valeur.estVide() &&
                           declaree != classe.validations.end() &&
                           !declaree->second->classe.empty() &&
                           declaree->second->classe != "double";
    if (declaree != classe.validations.end() && !enAttente) {
        const std::string situation = std::string("Error using ") + (ecrite ? "" : "implicit ") +
                                      "default value of property '" + nom + "' of class '" +
                                      classe.nom + "'. ";
        valeur = validerPropriete(classe, nom, valeur, situation, situation);
    }
    // Une évaluation qui en a fait une autre de la même propriété (une
    // valeur par défaut qui construit sa classe) garde la première rangée.
    auto rangee = classe.defautsEvalues.emplace(nom, std::move(valeur));
    return rangee.first->second;
}

Valeur Interpreteur::lireConstante(DefinitionClasse& def, const std::string& nom,
                                   const NoeudPtr& expression) {
    if (def.lecturesControlees) verifierLecture(def, nom);
    return evaluerDefaut(def, nom, expression);
}

std::vector<Valeur> Interpreteur::appelerMethode(const Valeur& objet,
                                                 const std::string& methode,
                                                 std::vector<Valeur> args, int nargout) {
    auto def = classeDe(objet);
    if (!def || !def->aMethode(methode))
        erreur("MATLAB:noSuchMethodOrField",
               "Unrecognized method '" + methode + "' for class '" + objet.nomObjet + "'.");
    std::vector<Valeur> complet;
    if (!def->estStatique(methode)) complet.push_back(objet);
    for (auto& a : args) complet.push_back(a);
    const auto& f = def->methodes[methode];
    // Un appel que l'interpréteur fait de lui-même (subsref, accesseurs,
    // end, disp...) : l'accès de la méthode n'y est pas contrôlé.
    if (f->acces.genre != Visibilite::Publique) appelImplicite_ = true;
    return appelerUtilisateur(f, complet, nargout);
}

// Vrai si l'expression porte un « end » quelque part : c'est la seule
// raison de refaire le chemin d'accès pour trouver le contexte.
static bool contientFin(const NoeudPtr& racine) {
    // le premier enfant en boucle : une longue somme penche toute de ce côté
    for (const Noeud* n = racine.get(); n;
         n = n->enfants.empty() ? nullptr : n->enfants[0].get()) {
        if (n->type == TypeN::FinIndice) return true;
        for (std::size_t k = 1; k < n->enfants.size(); ++k)
            if (contientFin(n->enfants[k])) return true;
        for (const ElementAcces& e : n->acces)
            for (const NoeudPtr& a : e.args)
                if (contientFin(a)) return true;
    }
    return false;
}

static bool contientFin(const std::vector<NoeudPtr>& args) {
    for (const NoeudPtr& a : args)
        if (contientFin(a)) return true;
    return false;
}

// Ce que vaut la chaîne d'accès jusqu'à un certain rang, en indexation par
// défaut. Rend faux si le chemin ne se refait pas — une méthode au point,
// par exemple : « end » retombe alors sur ce qu'il avait avant.
bool Interpreteur::valeurIntermediaire(const Valeur& base,
                                       const std::vector<ElementAcces>& chaine,
                                       std::size_t debut, std::size_t fin, Valeur& sortie) {
    Valeur courant = base;
    try {
        for (std::size_t k = debut; k < fin; ++k) {
            const ElementAcces& e = chaine[k];
            if (e.genre == '.' || e.genre == '?') {
                std::string nom = e.nom;
                if (e.genre == '?') {
                    auto args = evaluerListe(e.args);
                    if (args.empty()) return false;
                    nom = args[0].versTexte();
                }
                if (courant.classe == Classe::Objet) {
                    // Une classe qui définit subsref décide elle-même de
                    // ce que « .nom » désigne : timetable rend ses
                    // instants sous « .Time » sans porter de propriété de
                    // ce nom. Sans passer par là, « S.Time(end) » ne
                    // trouvait pas la bonne longueur et « end » retombait
                    // sur la taille de l'objet entier.
                    auto def = classeDefinie(courant.nomObjet);
                    if (def && def->aMethode("subsref") && !dansMethodeDe(courant.nomObjet)) {
                        std::vector<ElementAcces> pas(1);
                        pas[0].genre = '.';
                        pas[0].nom = nom;
                        Valeur s = substruct(pas, 0, &courant);
                        auto r = appelerMethode(courant, "subsref", {s}, 1);
                        if (r.empty()) return false;
                        courant = r[0];
                    } else {
                        courant = lireProprieteObjet(courant, nom);
                    }
                } else if (courant.estStructure())
                    courant = courant.champ(nom);
                else
                    return false;
                continue;
            }
            if (courant.classe == Classe::Objet) {
                // De même pour « {k} » et « (k) » : la classe qui définit
                // subsref dit ce qu'ils rendent. Dans
                // « out.yout{1}.Values.Data(end) », le Dataset rend son
                // premier signal par subsref ; l'indexation par défaut
                // d'un objet échouait là, et « end » ne trouvait rien.
                auto def = classeDefinie(courant.nomObjet);
                if (def && def->aMethode("subsref") && !dansMethodeDe(courant.nomObjet)) {
                    std::vector<ElementAcces> pas(1, e);
                    Valeur s = substruct(pas, 0, &courant);
                    auto r = appelerMethode(courant, "subsref", {s}, 1);
                    if (r.empty()) return false;
                    courant = r[0];
                    continue;
                }
            }
            auto idx = evaluerIndices(e.args, &courant, 0, (int)e.args.size());
            courant = indexer(courant, idx, e.genre);
        }
    } catch (...) {
        return false;
    }
    sortie = courant;
    return true;
}

// La structure attendue par subsref : un tableau 1xN de champs « type » et
// « subs ». type vaut '()', '{}' ou '.', subs une cellule d'indices ou le
// nom du champ.
Valeur Interpreteur::substruct(const std::vector<ElementAcces>& chaine, std::size_t debut,
                               const Valeur* base) {
    std::size_t n = chaine.size() - debut;
    Valeur s;
    s.classe = Classe::Structure;
    s.dims = {1, (int)n};
    s.st = std::make_shared<ChampsStructure>();
    s.st->ordre = {"type", "subs"};
    s.st->champs["type"] = std::vector<Valeur>(n, Valeur::vide());
    s.st->champs["subs"] = std::vector<Valeur>(n, Valeur::vide());
    for (std::size_t k = 0; k < n; ++k) {
        const ElementAcces& e = chaine[debut + k];
        if (e.genre == '.' || e.genre == '?') {
            std::string nom = e.nom;
            if (e.genre == '?') {
                auto args = evaluerListe(e.args);
                if (!args.empty()) nom = args[0].versTexte();
            }
            s.st->champs["type"][k] = Valeur::texte(".");
            s.st->champs["subs"][k] = Valeur::texte(nom);
        } else {
            // « end » se résout sur ce que vaut la chaîne à cet endroit :
            // dans « P.D(1:end) », c'est la taille de D, non celle de P.
            // Le premier élément a la base ; pour les suivants, on refait
            // le chemin en indexation par défaut, ce qui ne coûte que
            // lorsqu'un « end » l'exige.
            const Valeur* contexte = k == 0 ? base : nullptr;
            Valeur intermediaire;
            if (k > 0 && base && contientFin(e.args) &&
                valeurIntermediaire(*base, chaine, debut, debut + k, intermediaire))
                contexte = &intermediaire;
            auto idx = evaluerIndices(e.args, contexte, 0, (int)e.args.size());
            Valeur cellule = Valeur::celluleLigne(idx);
            s.st->champs["type"][k] = Valeur::texte(e.genre == '(' ? "()" : "{}");
            s.st->champs["subs"][k] = cellule;
        }
    }
    return s;
}

Valeur Interpreteur::lireProprieteObjet(const Valeur& objet, const std::string& nom) {
    if (crochetLirePropriete) {
        Valeur resultat;
        if (crochetLirePropriete(*this, objet, nom, resultat)) return resultat;
    }
    if (estCarte(objet)) {
        auto table = carteDe(objet);
        if (nom == "Count") return Valeur::scalaire((double)table->ordre.size());
        if (nom == "KeyType") return Valeur::texte(table->typeCle);
        if (nom == "ValueType") return Valeur::texte(table->typeValeur);
        if (nom == "keys" || nom == "values" || nom == "length") {
            std::vector<Valeur> args = {objet};
            auto r = appeler(nom, args, 1);
            return r.empty() ? Valeur::vide() : r[0];
        }
        erreur("MATLAB:noSuchMethodOrField",
               "Unrecognized property '" + nom + "' for class 'containers.Map'.");
    }
    auto def = classeDe(objet);
    Valeur valeur;
    bool lue = false;
    bool signaler = false;
    if (def) {
        exigerValide(objet);
        if (def->lecturesControlees) verifierLecture(*def, nom);
        // GetObservable : PreGet avant l'accesseur, PostGet après — une
        // fois, pas de nouveau pour la lecture que fait l'accesseur
        // lui-même, et seulement pour une lecture permise.
        std::string accesseur = "get." + nom;
        signaler = observee(def, objet, nom, false) && !dansAccesseur(accesseur, objet);
        if (signaler) crochetEvenementPropriete(*this, objet, nom, "PreGet");
        // Une propriété dépendante passe par son accesseur get.
        if (def->aMethode(accesseur) && !dansAccesseur(accesseur, objet)) {
            auto r = appelerMethode(objet, accesseur, {}, 1);
            valeur = r.empty() ? Valeur::vide() : r[0];
            lue = true;
        }
    }
    if (!lue) {
        if (!objet.aChamp(nom))
            erreur("MATLAB:noSuchMethodOrField",
                   "Unrecognized property '" + nom + "' for class '" + objet.nomObjet + "'.");
        valeur = objet.champ(nom, 0);
    }
    if (signaler) crochetEvenementPropriete(*this, objet, nom, "PostGet");
    return valeur;
}

// Poignées graphiques : « ax.XTick = [...] », « f.Name = '...' ». Elles ne
// sont pas des objets de classe MATLAB mais des références vers une figure
// et un axe, et leurs propriétés vivent dans la figure. Les deux crochets
// ci-dessous sont posés par la bibliothèque graphique.
std::function<bool(Interpreteur&, const Valeur&, const std::string&, const Valeur&)>
    crochetEcrirePropriete;
std::function<bool(Interpreteur&, const Valeur&, const std::string&, Valeur&)>
    crochetLirePropriete;
std::function<bool(Interpreteur&, const Valeur&)> crochetSupprimerGraphique;
std::function<void(Interpreteur&, const Valeur&)> crochetDestruction;
std::shared_ptr<void> (*crochetAxeVise)(Interpreteur&, const FonctionUtilisateur&,
                                        std::vector<Valeur>&) = nullptr;
std::function<bool(Interpreteur&, const Valeur&, Valeur&)> crochetVueGraphique;
std::function<void(Interpreteur&, const Valeur&, const std::string&, const char*)>
    crochetEvenementPropriete;

// La propriété NOM d'un objet poignée de la classe DEF est-elle observée
// pour l'écriture (SetObservable) ou la lecture (GetObservable) ?
static bool observee(const std::shared_ptr<DefinitionClasse>& def, const Valeur& objet,
                     const std::string& nom, bool ecriture) {
    if (!def || !def->proprietesObservees || !objet.poigneeObjet || !crochetEvenementPropriete)
        return false;
    const AttributsPropriete* a = def->attributsDe(nom);
    return a && (ecriture ? a->observable : a->observableLecture);
}

static bool contientNom(const std::vector<std::string>& liste, const std::string& nom) {
    for (const auto& n : liste)
        if (n == nom) return true;
    return false;
}

Valeur Interpreteur::ecrireProprieteObjet(Valeur objet, const std::string& nom,
                                          const Valeur& valeur) {
    if (crochetEcrirePropriete && crochetEcrirePropriete(*this, objet, nom, valeur))
        return objet;
    auto def = classeDe(objet);
    if (def) {
        exigerValide(objet);
        if (def->ecrituresControlees) verifierEcriture(*def, nom);
        // Une classe dit quelles propriétés elle porte. En écrire une
        // autre ne la crée pas : elle serait posée sur l'objet et lue par
        // personne — le réglage aurait l'air pris et ne vaudrait rien.
        // C'est ainsi qu'« InputDelay » se posait sur un modèle LTI qui
        // l'ignorait. On refuse, en nommant la propriété et la classe.
        if (!estCarte(objet) && !def->ordreProprietes.empty() &&
            !contientNom(def->ordreProprietes, nom) &&
            !contientNom(def->dependantes, nom) && !def->aMethode("set." + nom)) {
            std::string liste;
            for (const auto& p : def->ordreProprietes) {
                if (!def->proprieteVisible(p)) continue;   // rien de caché ne fuit
                if (!liste.empty()) liste += ", ";
                liste += p;
            }
            erreur("MATLAB:noPublicFieldForClass",
                   "Unrecognized property '" + nom + "' for class '" + objet.nomObjet +
                       "'. Declared properties: " + liste + ".");
        }
        // SetObservable : PreSet avant l'accesseur set, PostSet après — une
        // fois, pas de nouveau pour l'écriture que fait l'accesseur.
        std::string accesseur = "set." + nom;
        const bool signaler = observee(def, objet, nom, true) && !dansAccesseur(accesseur, objet);
        // La validation précède l'accesseur : il reçoit la valeur convertie.
        Valeur validee;
        const bool controlee = !def->validations.empty() && def->validations.count(nom);
        if (controlee) {
            const std::string situation =
                "Error setting property '" + nom + "' of class '" + objet.nomObjet + "'";
            validee = validerPropriete(*def, nom, valeur, situation + ":\n", situation + ". ");
        }
        const Valeur& ecrite = controlee ? validee : valeur;
        if (signaler) crochetEvenementPropriete(*this, objet, nom, "PreSet");
        if (def->aMethode(accesseur) && !dansAccesseur(accesseur, objet)) {
            auto r = appelerMethode(objet, accesseur, {ecrite}, 1);
            if (!r.empty()) {
                Valeur o = r[0];
                o.classe = Classe::Objet;
                o.nomObjet = objet.nomObjet;
                o.poigneeObjet = objet.poigneeObjet;
                objet = o;
            }
        } else {
            objet.poserChamp(nom, ecrite, 0);
        }
        if (signaler) crochetEvenementPropriete(*this, objet, nom, "PostSet");
        return objet;
    }
    objet.poserChamp(nom, valeur, 0);
    return objet;
}

// ------------------------------------------------------- containers.Map

bool Interpreteur::estCarte(const Valeur& v) const {
    return v.classe == Classe::Objet && v.nomObjet == "containers.Map";
}

std::shared_ptr<CarteAssociative> Interpreteur::carteDe(const Valeur& v) {
    if (!estCarte(v)) erreur("MATLAB:Map:invalidHandle", "Not a containers.Map object.");
    if (!v.st || !v.st->carte)
        erreur("MATLAB:Map:invalidHandle", "This containers.Map handle is no longer valid.");
    return v.st->carte;
}

// Une clé de containers.Map est un texte ou un nombre ; on la ramène à une
// chaîne pour l'ordre, en gardant la valeur d'origine pour « keys ».
std::string Interpreteur::cleCanonique(const Valeur& cle) {
    if (cle.estTexte() || cle.estChaine()) return "s:" + cle.versTexte();
    if (cle.estNumerique() || cle.classe == Classe::Logique)
        return "n:" + formater("%.17g", cle.scal());
    erreur("MATLAB:Map:invalidKeyType",
           "Keys must be a character vector, a string, or a numeric scalar.");
}

Valeur Interpreteur::lireCarte(const Valeur& carte, const Valeur& cle) {
    auto table = carteDe(carte);
    std::string k = cleCanonique(cle);
    auto it = table->valeurs.find(k);
    if (it == table->valeurs.end())
        erreur("MATLAB:Containers:Map:NoKey",
               "The given key is not present in the container.");
    return it->second;
}

void Interpreteur::ecrireCarte(const Valeur& carte, const Valeur& cle, const Valeur& valeur) {
    auto table = carteDe(carte);
    std::string k = cleCanonique(cle);
    if (!table->valeurs.count(k)) {
        // À sa place parmi les clés triées : les textes dans l'ordre des
        // caractères, les nombres dans le leur (9 avant 10).
        auto avant = [](const std::string& x, const std::string& y) {
            if (x.compare(0, 2, "n:") != 0 || y.compare(0, 2, "n:") != 0) return x < y;
            return std::strtod(x.c_str() + 2, nullptr) < std::strtod(y.c_str() + 2, nullptr);
        };
        table->ordre.insert(std::upper_bound(table->ordre.begin(), table->ordre.end(), k, avant),
                            k);
        table->clesOriginales[k] = cle;
    }
    table->valeurs[k] = valeur;
}

Valeur Interpreteur::creerCarte(std::shared_ptr<CarteAssociative> carte) {
    Valeur v = Valeur::structureVide();
    v.classe = Classe::Objet;
    v.nomObjet = "containers.Map";
    v.poigneeObjet = true;
    v.st->carte = std::move(carte);
    inscrireCarte(v);
    return v;
}

void Interpreteur::inscrireCarte(Valeur& objet) {
    objet.st->ordre = {"__id"};
    objet.st->champs["__id"] = {Valeur::scalaire((double)prochaineCarte_++)};
    if (cartes_.size() >= menageCartes_) {
        cartes_.erase(std::remove_if(cartes_.begin(), cartes_.end(),
                                     [](const auto& c) { return c.expired(); }),
                      cartes_.end());
        menageCartes_ = std::max<std::size_t>(64, 2 * cartes_.size());
    }
    cartes_.push_back(objet.st->carte);
}


// --- les énumérations ---------------------------------------------------------

const std::string Interpreteur::champMembre = "\x01membre";
const std::string Interpreteur::champValeurEnum = "\x01valeur";

bool Interpreteur::estEnumeration(const Valeur& v) const {
    return v.classe == Classe::Objet && v.st && v.st->champs.count(champMembre) > 0;
}

// La classe numérique dont dérive une énumération : un parent fondamental
// — int32, uint8, double... —, ou celui d'un parent défini, comme
// Simulink.IntEnumType l'est d'int32.
bool Interpreteur::baseEnumeration(const std::shared_ptr<DefinitionClasse>& def, Classe& base) {
    for (const auto& nomParent : def->parents) {
        bool fondamentale = false;
        Classe c = classeDepuisNom(nomParent, &fondamentale);
        if (fondamentale && (classeNumerique(c) || c == Classe::Logique)) {
            base = c;
            return true;
        }
        auto parent = classeDefinie(nomParent);
        if (parent && parent.get() != def.get() && baseEnumeration(parent, base)) return true;
    }
    return false;
}

Valeur Interpreteur::membreEnumeration(const std::shared_ptr<DefinitionClasse>& def,
                                       const std::string& nom) {
    const std::string cle = def->nom + "." + nom;
    auto itc = cacheEnumerations_.find(cle);
    if (itc != cacheEnumerations_.end()) return itc->second;
    std::size_t i = 0;
    while (i < def->enumerations.size() && def->enumerations[i] != nom) ++i;
    if (i == def->enumerations.size())
        erreur("MATLAB:noSuchMethodOrField",
               "Unrecognized method or property '" + nom + "' for class '" + def->nom + "'.");
    std::vector<Valeur> args;
    if (i < def->argumentsEnumeration.size())
        for (const auto& a : def->argumentsEnumeration[i]) args.push_back(evaluer(a));
    Classe base = Classe::Double;
    Valeur membre;
    if (baseEnumeration(def, base)) {
        // une énumération entière : sa valeur est son seul argument
        if (args.size() != 1 || args[0].nelem() != 1 || !(args[0].estNumerique() ||
                                                           args[0].classe == Classe::Logique))
            erreur("MATLAB:class:InvalidEnumerationValue",
                   "Enumeration member '" + nom + "' of '" + def->nom +
                       "' needs a numeric value in parentheses: the class "
                       "derives from " + nomClasse(base) + ".");
        membre = Valeur::structureVide();
        membre.classe = Classe::Objet;
        membre.nomObjet = def->nom;
        membre.poserChamp(champMembre, Valeur::texte(nom));
        membre.poserChamp(champValeurEnum, convertirValeurVers(args[0], base));
        for (const auto& p : def->ordreProprietes) {
            membre.poserChamp(p, valeurInitiale(*def, p));
        }
    } else {
        // les arguments vont au constructeur, qui pose les propriétés
        bool avant = enConstructionEnumeration;
        enConstructionEnumeration = true;
        try {
            membre = construireObjet(*this, def, args);
        } catch (...) {
            enConstructionEnumeration = avant;
            throw;
        }
        enConstructionEnumeration = avant;
        membre.classe = Classe::Objet;
        membre.nomObjet = def->nom;
        membre.poserChamp(champMembre, Valeur::texte(nom));
    }
    cacheEnumerations_[cle] = membre;
    return membre;
}

// Un tableau d'énumération agrandi par une écriture au-delà de sa fin :
// MATLAB comble les cases nouvelles du membre par défaut, le premier de la
// classe (« j = Jour.Mardi; j(3) = Jour.Lundi »).
void Interpreteur::completerEnumeration(Valeur& v) {
    if (!v.st) return;
    auto itm = v.st->champs.find(champMembre);
    if (itm == v.st->champs.end()) return;
    bool trou = false;
    for (const auto& x : itm->second) trou = trou || x.estVide();
    if (!trou) return;
    auto def = classeDefinie(v.nomObjet);
    if (!def || def->enumerations.empty()) return;
    const Valeur defaut = membreEnumeration(def, def->enumerations[0]);
    v.detacherStructure();
    const std::size_t n = v.st->champs[champMembre].size();
    for (std::size_t k = 0; k < n; ++k) {
        if (!v.st->champs[champMembre][k].estVide()) continue;
        for (auto& kv : v.st->champs) {
            if (k >= kv.second.size()) continue;
            auto itd = defaut.st->champs.find(kv.first);
            if (itd != defaut.st->champs.end() && !itd->second.empty())
                kv.second[k] = itd->second[0];
        }
    }
}

Valeur Interpreteur::membresEnumeration(const std::shared_ptr<DefinitionClasse>& def) {
    std::vector<Valeur> membres;
    for (const auto& nom : def->enumerations) membres.push_back(membreEnumeration(def, nom));
    if (membres.empty()) return valeurVideDeClasse(def->nom, {0, 1});
    return concatener(membres, 0);
}

std::vector<std::string> Interpreteur::nomsMembres(const Valeur& v) const {
    std::vector<std::string> noms;
    for (std::size_t k = 0; k < v.nelem(); ++k) noms.push_back(v.champ(champMembre, k).versTexte());
    return noms;
}

// Les valeurs d'une énumération entière, dans sa classe de base.
Valeur Interpreteur::valeursEnumeration(const Valeur& v, const char* operation) {
    auto def = classeDefinie(v.nomObjet);
    Classe base = Classe::Double;
    if (!def || !baseEnumeration(def, base))
        erreur("MATLAB:UndefinedFunction",
               std::string("Undefined function '") + operation +
                   "' for input arguments of type '" + v.nomObjet + "'.");
    Valeur r = Valeur::matriceDims(v.dims);
    r.classe = base;
    for (std::size_t k = 0; k < v.nelem(); ++k) r.re[k] = v.champ(champValeurEnum, k).scal();
    return r;
}

Valeur Interpreteur::convertirEnEnumeration(const std::shared_ptr<DefinitionClasse>& def,
                                            const Valeur& v) {
    if (estEnumeration(v) && v.nomObjet == def->nom) return v;
    Classe base = Classe::Double;
    bool entiere = baseEnumeration(def, base);
    std::vector<Valeur> membres;
    Dims d = v.dims;
    if (v.classe == Classe::Caractere || v.classe == Classe::Chaine ||
        v.classe == Classe::Cellule) {
        std::vector<std::string> noms;
        if (v.classe == Classe::Caractere) {
            noms.push_back(v.versTexte());
            d = {1, 1};
        } else if (v.classe == Classe::Chaine) {
            noms = v.chaines;
        } else {
            for (const auto& c : v.cellules) noms.push_back(c.versTexte());
        }
        for (const auto& nom : noms) {
            bool connu = false;
            for (const auto& m : def->enumerations) connu = connu || m == nom;
            if (!connu)
                erreur("MATLAB:class:CannotConvert",
                       "'" + nom + "' is not a member of enumeration '" + def->nom + "'.");
            membres.push_back(membreEnumeration(def, nom));
        }
    } else if (entiere && (v.estNumerique() || v.classe == Classe::Logique)) {
        for (std::size_t k = 0; k < v.nelem(); ++k) {
            double x = v.re[k];
            bool trouve = false;
            for (const auto& nom : def->enumerations) {
                Valeur m = membreEnumeration(def, nom);
                if (m.champ(champValeurEnum).scal() == x) {
                    membres.push_back(m);
                    trouve = true;
                    break;
                }
            }
            if (!trouve)
                erreur("MATLAB:class:CannotConvert",
                       formater("No member of enumeration '%s' has the value %g.",
                                def->nom.c_str(), x));
        }
    } else {
        erreur("MATLAB:class:CannotConvert",
               "Cannot convert a value of class '" + v.classeNom() +
                   "' to a member of enumeration '" + def->nom + "'.");
    }
    if (membres.empty()) return valeurVideDeClasse(def->nom, d);
    Valeur r = concatener(membres, 1);
    r.dims = d;
    return r;
}

// Deux opérandes dont l'un au moins est un membre d'énumération. Deux
// membres d'une même classe se comparent par leur nom, un membre et un
// texte aussi ; une énumération entière calcule sur ses valeurs.
Valeur Interpreteur::operationEnumeration(const std::string& op, const Valeur& a,
                                          const Valeur& b) {
    const Valeur& e = estEnumeration(a) ? a : b;
    const Valeur& autre = estEnumeration(a) ? b : a;
    auto def = classeDefinie(e.nomObjet);
    const bool egalite = op == "==" || op == "~=" || op == "!=";
    auto estTexte = [](const Valeur& v) {
        return v.classe == Classe::Caractere || v.classe == Classe::Chaine ||
               v.classe == Classe::Cellule;
    };
    if (def && egalite && (estEnumeration(autre) || estTexte(autre))) {
        if (estEnumeration(autre) && autre.nomObjet != e.nomObjet)
            erreur("MATLAB:UndefinedFunction",
                   "Undefined function 'eq' for input arguments of type '" + a.nomObjet +
                       "' and '" + b.nomObjet + "'.");
        Valeur ea = estEnumeration(a) ? a : convertirEnEnumeration(def, a);
        Valeur eb = estEnumeration(b) ? b : convertirEnEnumeration(def, b);
        auto na = nomsMembres(ea), nb = nomsMembres(eb);
        std::size_t n = std::max(na.size(), nb.size());
        if (na.size() != nb.size() && na.size() != 1 && nb.size() != 1)
            erreur("MATLAB:dimagree", "Matrix dimensions must agree.");
        Valeur r = Valeur::matriceDims(na.size() >= nb.size() ? ea.dims : eb.dims);
        r.classe = Classe::Logique;
        for (std::size_t k = 0; k < n; ++k) {
            bool pareil = na[na.size() == 1 ? 0 : k] == nb[nb.size() == 1 ? 0 : k];
            r.re[k] = (pareil == (op == "==")) ? 1.0 : 0.0;
        }
        return r;
    }
    Valeur va = estEnumeration(a) ? valeursEnumeration(a, nomMethodeOperateur(op).c_str()) : a;
    Valeur vb = estEnumeration(b) ? valeursEnumeration(b, nomMethodeOperateur(op).c_str()) : b;
    if (va.classe == Classe::Objet || vb.classe == Classe::Objet)
        erreur("MATLAB:UndefinedFunction",
               "Undefined function '" + nomMethodeOperateur(op) +
                   "' for input arguments of type '" + e.nomObjet + "'.");
    return operationBinaire(op, va, vb);
}


bool Interpreteur::fonctionEnumeration(const std::string& nom, const std::vector<Valeur>& args,
                                       std::vector<Valeur>& resultat) {
    if (args.empty()) return false;
    const Valeur& e = args[0];
    if (nom == "isenum") {
        resultat = {Valeur::booleen(estEnumeration(e))};
        return true;
    }
    if (!estEnumeration(e)) {
        if (nom == "ismember" && args.size() >= 2 && estEnumeration(args[1])) {
            // un texte cherché parmi des membres : il devient membre
            auto def = classeDefinie(args[1].nomObjet);
            if (!def) return false;
            std::vector<Valeur> converti = args;
            converti[0] = convertirEnEnumeration(def, e);
            return fonctionEnumeration(nom, converti, resultat);
        }
        return false;
    }
    auto def = classeDefinie(e.nomObjet);
    if (!def) return false;
    const std::vector<std::string> noms = nomsMembres(e);
    if (nom == "char") {
        if (noms.size() == 1) {
            resultat = {Valeur::texte(noms[0])};
            return true;
        }
        resultat = {matriceTexte(noms)};
        return true;
    }
    if (nom == "string") {
        Valeur r;
        r.classe = Classe::Chaine;
        r.dims = e.dims;
        r.chaines = noms;
        resultat = {r};
        return true;
    }
    if (nom == "cellstr") {
        Valeur r = Valeur::celluleDims(e.dims);
        for (std::size_t k = 0; k < noms.size(); ++k) r.cellules[k] = Valeur::texte(noms[k]);
        resultat = {r};
        return true;
    }
    bool fondamentale = false;
    Classe cible = classeDepuisNom(nom, &fondamentale);
    if (fondamentale && (classeNumerique(cible) || cible == Classe::Logique)) {
        Classe base = Classe::Double;
        if (!baseEnumeration(def, base))
            erreur("MATLAB:invalidConversion",
                   "Conversion to " + nom + " from " + e.nomObjet + " is not possible.");
        resultat = {convertirValeurVers(valeursEnumeration(e, nom.c_str()), cible)};
        return true;
    }
    if (nom == "isa" && args.size() >= 2) {
        const std::string demandee = args[1].versTexte();
        bool oui = demandee == e.nomObjet;
        for (const auto& a : def->ancetres) oui = oui || a == demandee;
        Classe base = Classe::Double;
        if (baseEnumeration(def, base)) {
            oui = oui || demandee == nomClasse(base) || demandee == "numeric" ||
                  (classeEntiere(base) && demandee == "integer") ||
                  ((base == Classe::Double || base == Classe::Simple) && demandee == "float");
            for (const auto& p : def->parents) oui = oui || p == demandee;
        }
        resultat = {Valeur::booleen(oui)};
        return true;
    }
    // sort, unique, max, min, flip... calculent sur les valeurs d'une
    // énumération entière — ou sur le rang des membres, pour UNIQUE et les
    // retournements d'une énumération sans valeurs —, puis les rendent membres
    static const std::map<std::string, int> parValeurs = {
        {"sort", 2}, {"unique", 3}, {"max", 2}, {"min", 2},
        {"flip", 1}, {"fliplr", 1}, {"flipud", 1}};
    auto itv = parValeurs.find(nom);
    if (itv != parValeurs.end()) {
        Classe base = Classe::Double;
        const bool entiere = baseEnumeration(def, base);
        const bool parRang = !entiere && (nom == "unique" || nom.rfind("flip", 0) == 0);
        if (!entiere && !parRang)
            erreur("MATLAB:UndefinedFunction",
                   "Undefined function '" + nom + "' for input arguments of type '" +
                       e.nomObjet + "'.");
        auto codes = [&](const Valeur& v) {
            if (entiere) return valeursEnumeration(v, nom.c_str());
            Valeur r = Valeur::matriceDims(v.dims);
            const auto n = nomsMembres(v);
            for (std::size_t k = 0; k < n.size(); ++k)
                r.re[k] = (double)(std::find(def->enumerations.begin(), def->enumerations.end(),
                                             n[k]) - def->enumerations.begin() + 1);
            return r;
        };
        std::vector<Valeur> calcul = args;
        for (auto& a : calcul)
            if (estEnumeration(a)) {
                if (a.nomObjet != e.nomObjet)
                    erreur("MATLAB:UndefinedFunction",
                           "Undefined function '" + nom + "' for input arguments of type '" +
                               e.nomObjet + "' and '" + a.nomObjet + "'.");
                a = codes(a);
            }
        resultat = appeler(nom, calcul, itv->second);
        if (!resultat.empty()) {
            if (entiere) {
                resultat[0] = convertirEnEnumeration(def, resultat[0]);
            } else {
                Valeur noms = Valeur::celluleDims(resultat[0].dims);
                for (std::size_t k = 0; k < resultat[0].nelem(); ++k)
                    noms.cellules[k] =
                        Valeur::texte(def->enumerations[(std::size_t)resultat[0].re[k] - 1]);
                resultat[0] = convertirEnEnumeration(def, noms);
            }
        }
        return true;
    }
    if (nom == "ismember" && args.size() >= 2) {
        Valeur ensemble = estEnumeration(args[1]) ? args[1] : convertirEnEnumeration(def, args[1]);
        if (ensemble.nomObjet != e.nomObjet) {
            Valeur faux = Valeur::matriceDims(e.dims);
            faux.classe = Classe::Logique;
            resultat = {faux, Valeur::matriceDims(e.dims)};
            return true;
        }
        const std::vector<std::string> parmi = nomsMembres(ensemble);
        Valeur tf = Valeur::matriceDims(e.dims);
        tf.classe = Classe::Logique;
        Valeur ou = Valeur::matriceDims(e.dims);
        for (std::size_t k = 0; k < noms.size(); ++k)
            for (std::size_t j = 0; j < parmi.size(); ++j)
                if (parmi[j] == noms[k]) {
                    tf.re[k] = 1.0;
                    ou.re[k] = (double)(j + 1);
                    break;
                }
        resultat = {tf, ou};
        return true;
    }
    return false;
}

}  // namespace matlibre
