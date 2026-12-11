// Evenements.cpp — événements et écouteurs des classes poignées (E4).
//
// Une classe « handle » déclare des événements dans un bloc « events » ;
// « notify(obj, 'Ev') » appelle les écouteurs inscrits sur cet objet,
// qu'« addlistener » ou « listener » ont créés. Les propriétés
// SetObservable et GetObservable signalent en plus PreSet, PostSet,
// PreGet et PostGet.
//
// Les écouteurs sont des objets de la classe event.listener (ou
// event.proplistener), écrite en langage MATLAB dans toolbox/matlab/+event.
// Le registre qui suit dit, pour chaque objet source, quels écouteurs
// l'écoutent. Un écouteur d'« addlistener » vit autant que sa source : le
// registre le garde. Celui de « listener » vit tant qu'on garde une
// référence vers lui : le registre ne le retient que faiblement.
#include <algorithm>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

struct Inscription {
    const ChampsStructure* source = nullptr;   // l'identité de l'objet source
    std::string evenement;                     // « Ev », ou « PostSet:Prop »
    std::weak_ptr<ChampsStructure> ecouteur;   // l'objet event.listener
    Valeur garde;                              // addlistener : la source le retient
};

std::mutex& verrou() {
    static std::mutex v;
    return v;
}

std::vector<Inscription>& registre() {
    static std::vector<Inscription> r;
    return r;
}

// Les écouteurs dont le rappel est en cours : sans « Recursive », un rappel
// qui déclenche son propre événement ne se rappelle pas.
std::set<const ChampsStructure*>& enCours() {
    static std::set<const ChampsStructure*> e;
    return e;
}

bool estPoignee(const Valeur& v) {
    return v.classe == Classe::Objet && v.poigneeObjet && v.st;
}

void exigerSourceScalaire(const Valeur& v, const char* fonction) {
    if (!estPoignee(v))
        erreur(std::string("MatLibre:") + fonction + ":source",
               "Only objects of handle classes can be the source of events.");
    if (v.nelem() != 1)
        erreur(std::string("MatLibre:") + fonction + ":tableau",
               "MatLibre supports events on scalar handle objects only.");
}

// L'événement doit être déclaré par la classe de la source (ou ses
// parents) : « All of the objects in H must define the named event ».
void exigerEvenement(Interpreteur& it, const Valeur& source, const std::string& nom,
                     const char* fonction) {
    auto def = it.classeDe(source);
    if (def && std::find(def->evenements.begin(), def->evenements.end(), nom) !=
                   def->evenements.end())
        return;
    erreur(std::string("MatLibre:") + fonction + ":evenementInconnu",
           "Event '" + nom + "' is not defined for class '" + source.nomObjet + "'.");
}

bool estEvenementPropriete(const std::string& e) {
    return e == "PreSet" || e == "PostSet" || e == "PreGet" || e == "PostGet";
}

// Les propriétés nommées : un texte, une cellule de textes, des chaînes.
std::vector<std::string> nomsProprietes(const Valeur& v) {
    std::vector<std::string> noms;
    if (v.classe == Classe::Cellule)
        for (const auto& c : v.cellules) noms.push_back(c.versTexte());
    else if (v.classe == Classe::Chaine)
        noms = v.chaines;
    else
        noms.push_back(v.versTexte());
    return noms;
}

void exigerObservable(Interpreteur& it, const Valeur& source, const std::string& propriete,
                      const std::string& evenement, const char* fonction) {
    auto def = it.classeDe(source);
    const AttributsPropriete* a = def ? def->attributsDe(propriete) : nullptr;
    const bool ecriture = evenement == "PreSet" || evenement == "PostSet";
    if (a && (ecriture ? a->observable : a->observableLecture)) return;
    erreur(std::string("MatLibre:") + fonction + ":nonObservable",
           "The '" + propriete + "' property of class '" + source.nomObjet + "' is not " +
               (ecriture ? "SetObservable" : "GetObservable") + ".");
}

// L'inscription d'un écouteur déjà construit : il porte sa source, son
// événement et, pour un écouteur de propriété, ses propriétés.
void inscrire(const Valeur& ecouteur, bool lieALaSource) {
    const Valeur source = ecouteur.champ("Source", 0);
    const Valeur s = source.classe == Classe::Cellule && !source.cellules.empty()
                         ? source.cellules[0]
                         : source;
    const std::string evenement = ecouteur.champ("EventName", 0).versTexte();
    std::vector<std::string> cles;
    if (ecouteur.aChamp("PropertyNames")) {
        for (const auto& p : nomsProprietes(ecouteur.champ("PropertyNames", 0)))
            cles.push_back(evenement + ":" + p);
    } else {
        cles.push_back(evenement);
    }
    std::lock_guard<std::mutex> g(verrou());
    for (const auto& cle : cles) {
        Inscription i;
        i.source = s.st.get();
        i.evenement = cle;
        i.ecouteur = ecouteur.st;
        if (lieALaSource) i.garde = ecouteur;
        registre().push_back(i);
    }
}

// Appelle les écouteurs de l'événement CLE de la source, dans l'ordre où
// ils ont été inscrits. Une erreur dans un rappel n'empêche pas les autres
// (« errors in the execution of a listener callback do not prevent the
// execution of other listeners »).
void diffuser(Interpreteur& it, const Valeur& source, const std::string& cle,
              const std::vector<Valeur>& arguments) {
    std::vector<Valeur> ecouteurs;
    {
        std::lock_guard<std::mutex> g(verrou());
        auto& r = registre();
        r.erase(std::remove_if(r.begin(), r.end(),
                               [](const Inscription& i) { return i.ecouteur.expired(); }),
                r.end());
        for (const auto& i : r) {
            if (i.source != source.st.get() || i.evenement != cle) continue;
            auto e = i.ecouteur.lock();
            Valeur v;
            v.classe = Classe::Objet;
            v.poigneeObjet = true;
            v.dims = {1, 1};
            v.st = e;
            ecouteurs.push_back(v);
        }
    }
    for (Valeur& e : ecouteurs) {
        if (!e.champ("Enabled", 0).vrai()) continue;
        const bool recursif = e.champ("Recursive", 0).vrai();
        const ChampsStructure* cle_e = e.st.get();
        {
            std::lock_guard<std::mutex> g(verrou());
            if (!recursif && enCours().count(cle_e)) continue;
            enCours().insert(cle_e);
        }
        try {
            it.appelerValeur(e.champ("Callback", 0), arguments, 0);
        } catch (const ErreurMatlab& err) {
            const std::string id = "MatLibre:notify:rappel";
            const std::string message = "Error occurred while executing the listener callback "
                                        "for event " + cle + ": " + err.message;
            it.dernierAvertissement = message;
            it.dernierAvertissementId = id;
            if (it.avertissementsActifs && !it.avertissementsEteints.count(id))
                it.erreurSortie() << "Warning: " << message << "\n";
        }
        std::lock_guard<std::mutex> g(verrou());
        enCours().erase(cle_e);
    }
}

// Un écouteur, construit par la classe event.listener ou event.proplistener.
Valeur creerEcouteur(Interpreteur& it, Arguments& args, const char* fonction) {
    exigerArguments(args, 3, 4, fonction);
    exigerSourceScalaire(args[0], fonction);
    if (args.size() == 3) {
        const std::string evenement = args[1].versTexte();
        exigerEvenement(it, args[0], evenement, fonction);
        auto r = it.appeler("event.listener", {args[0], args[1], args[2]}, 1);
        return r.empty() ? Valeur::vide() : r[0];
    }
    const std::string evenement = args[2].versTexte();
    if (!estEvenementPropriete(evenement))
        erreur(std::string("MatLibre:") + fonction + ":evenementPropriete",
               "The property event must be 'PreSet', 'PostSet', 'PreGet' or 'PostGet'.");
    for (const auto& p : nomsProprietes(args[1]))
        exigerObservable(it, args[0], p, evenement, fonction);
    auto r = it.appeler("event.proplistener", {args[0], args[1], args[2], args[3]}, 1);
    return r.empty() ? Valeur::vide() : r[0];
}

// el = addlistener(src, 'Ev', rappel) ; el = addlistener(src, 'Prop',
// 'PostSet', rappel) : l'écouteur vit autant que la source.
FONCTION(fnAddlistener) {
    INUTILISE
    Valeur e = creerEcouteur(it, args, "addlistener");
    // La source le retient : effacer la variable ne le détruit pas.
    {
        std::lock_guard<std::mutex> g(verrou());
        for (auto& i : registre())
            if (i.ecouteur.lock() == e.st) i.garde = e;
    }
    if (nargout > 0) return {e};
    return {};
}

// el = listener(...) : l'écouteur vit tant qu'on le garde.
FONCTION(fnListener) {
    INUTILISE
    return {creerEcouteur(it, args, "listener")};
}

// notify(src, 'Ev') ; notify(src, 'Ev', donnees) : appelle les écouteurs ;
// DONNEES, un event.EventData ou une sous-classe, reçoit Source et
// EventName.
FONCTION(fnNotify) {
    INUTILISE
    exigerArguments(args, 2, 3, "notify");
    exigerSourceScalaire(args[0], "notify");
    const std::string evenement = args[1].versTexte();
    exigerEvenement(it, args[0], evenement, "notify");
    Valeur donnees;
    if (args.size() > 2) {
        donnees = args[2];
        auto def = it.classeDe(donnees);
        const bool derivee = def && std::find(def->ancetres.begin(), def->ancetres.end(),
                                              "event.EventData") != def->ancetres.end();
        if (donnees.classe != Classe::Objet ||
            (donnees.nomObjet != "event.EventData" && !derivee))
            erreur("MatLibre:notify:donnees",
                   "Event data must be an object of a subclass of event.EventData.");
    } else {
        auto r = it.appeler("event.EventData", {}, 1);
        donnees = r.empty() ? Valeur::vide() : r[0];
    }
    donnees.poserChamp("Source", args[0], 0);
    donnees.poserChamp("EventName", Valeur::texte(evenement), 0);
    diffuser(it, args[0], evenement, {args[0], donnees});
    return {};
}

// matlibre_ecouteur('inscrire', el) : inscrit un écouteur construit
// (constructeur d'event.listener) ; 'retirer' le retire (son delete) ;
// 'valide' dit s'il l'est encore.
FONCTION(fnEcouteur) {
    INUTILISE
    exigerArguments(args, 2, 2, "matlibre_ecouteur");
    const std::string action = args[0].versTexte();
    const Valeur& e = args[1];
    if (!estPoignee(e))
        erreur("MatLibre:matlibre_ecouteur:objet", "A listener object is expected.");
    if (action == "inscrire") {
        inscrire(e, false);
        return {};
    }
    if (action == "retirer") {
        std::lock_guard<std::mutex> g(verrou());
        auto& r = registre();
        r.erase(std::remove_if(r.begin(), r.end(),
                               [&](const Inscription& i) {
                                   return i.ecouteur.expired() || i.ecouteur.lock() == e.st;
                               }),
                r.end());
        return {};
    }
    erreur("MatLibre:matlibre_ecouteur:action", "Unknown action '" + action + "'.");
}

// Le crochet des événements de propriété, appelé par la lecture et
// l'écriture des propriétés observables.
void signalerPropriete(Interpreteur& it, const Valeur& objet, const std::string& nom,
                       const char* evenement) {
    const std::string cle = std::string(evenement) + ":" + nom;
    {
        std::lock_guard<std::mutex> g(verrou());
        bool present = false;
        for (const auto& i : registre())
            if (i.source == objet.st.get() && i.evenement == cle) present = true;
        if (!present) return;
    }
    // La source d'un événement de propriété est la propriété elle-même (un
    // matlab.metadata.Property dans MATLAB ; ici une structure qui en porte
    // le nom et la classe), et ses données un event.PropertyEvent.
    Valeur propriete = Valeur::structureVide();
    propriete.poserChamp("Name", Valeur::texte(nom));
    propriete.poserChamp("DefiningClass", Valeur::texte(objet.nomObjet));
    auto r = it.appeler("event.PropertyEvent", {}, 1);
    Valeur donnees = r.empty() ? Valeur::vide() : r[0];
    donnees.poserChamp("AffectedObject", objet, 0);
    donnees.poserChamp("Source", propriete, 0);
    donnees.poserChamp("EventName", Valeur::texte(evenement), 0);
    diffuser(it, objet, cle, {propriete, donnees});
}

}  // namespace

void enregistrerEvenements(Interpreteur& it) {
    it.enregistrer("addlistener", fnAddlistener, "evenements",
                   "addlistener  Ecouteur d'un evenement, lie a la source.");
    it.enregistrer("listener", fnListener, "evenements",
                   "listener  Ecouteur d'un evenement, non lie a la source.");
    it.enregistrer("notify", fnNotify, "evenements",
                   "notify  Declenche un evenement et appelle ses ecouteurs.");
    it.enregistrer("matlibre_ecouteur", fnEcouteur, "evenements",
                   "matlibre_ecouteur  Inscrit ou retire un ecouteur (interne).");
    crochetEvenementPropriete = signalerPropriete;
}

}  // namespace matlibre
