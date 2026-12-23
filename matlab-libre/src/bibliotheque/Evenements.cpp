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
// l'écoutent. Il ne retient la source que faiblement : quand elle meurt,
// ses inscriptions tombent. Un écouteur d'« addlistener » vit autant que sa
// source : son inscription le retient. Celui de « listener » vit tant
// qu'on garde une référence vers lui : le registre ne le retient que
// faiblement. Un écouteur ne retient pas sa source non plus : sa propriété
// Source se lit dans le registre.
//
// Chaque interpréteur a ses inscriptions : les travailleurs d'un parfor,
// qui partagent les objets poignées du client, n'en appellent pas les
// rappels.
#include <algorithm>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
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
    const Interpreteur* interpreteur = nullptr;
    std::weak_ptr<ChampsStructure> source;     // l'objet source, sans le retenir
    // Celle qui dure jusqu'à la fin de sa méthode delete (Destructeur) : un
    // écouteur d'ObjectBeingDestroyed est appelé juste avant.
    std::weak_ptr<ChampsStructure> fond;
    std::string classeSource;                  // sa classe, pour le rendre
    std::string evenement;                     // « Ev », ou « PostSet:Prop »
    std::weak_ptr<ChampsStructure> ecouteur;   // l'objet event.listener
    std::shared_ptr<ChampsStructure> garde;    // addlistener : la source le retient
};

// Rangées par adresse de la source. Une adresse peut resservir à un autre
// objet après la mort du premier : une inscription ne vaut que si sa
// source, encore vivante, est bien à cette adresse.
using Registre = std::unordered_map<const ChampsStructure*, std::vector<Inscription>>;

std::mutex& verrou() {
    static std::mutex v;
    return v;
}

Registre& registre() {
    static Registre r;
    return r;
}

// Inscriptions faites depuis le dernier nettoyage complet du registre.
std::size_t& depuisNettoyage() {
    static std::size_t n = 0;
    return n;
}

std::shared_ptr<ChampsStructure> sourceDe(const Inscription& i) {
    auto s = i.source.lock();
    return s ? s : i.fond.lock();
}

bool vivante(const Inscription& i, const ChampsStructure* adresse) {
    auto s = sourceDe(i);
    return s && s.get() == adresse && !i.ecouteur.expired();
}

// Ôte les inscriptions mortes (source ou écouteur disparus) de la case de
// l'adresse A. Appelé sous le verrou.
void nettoyer(Registre& r, Registre::iterator case_) {
    auto& v = case_->second;
    const ChampsStructure* a = case_->first;
    v.erase(std::remove_if(v.begin(), v.end(),
                           [a](const Inscription& i) { return !vivante(i, a); }),
            v.end());
    if (v.empty()) r.erase(case_);
}

// Les écouteurs dont le rappel est en cours, par interpréteur : sans
// « Recursive », un rappel qui déclenche son propre événement ne se
// rappelle pas.
std::set<std::pair<const Interpreteur*, const ChampsStructure*>>& enCours() {
    static std::set<std::pair<const Interpreteur*, const ChampsStructure*>> e;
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
    // « All handle objects define this event » (page « Handle Class ») ;
    // notify, lui, ne peut pas le déclencher : son NotifyAccess est privé.
    if (nom == "ObjectBeingDestroyed" && std::string(fonction) != "notify") return;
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

// L'inscription d'un écouteur déjà construit, sur la source SOURCE : il
// porte son événement et, pour un écouteur de propriété, ses propriétés.
void inscrire(Interpreteur& it, const Valeur& ecouteur, const Valeur& source) {
    const std::string evenement = ecouteur.champ("EventName", 0).versTexte();
    std::vector<std::string> cles;
    if (ecouteur.aChamp("PropertyNames")) {
        for (const auto& p : nomsProprietes(ecouteur.champ("PropertyNames", 0)))
            cles.push_back(evenement + ":" + p);
    } else {
        cles.push_back(evenement);
    }
    std::lock_guard<std::mutex> g(verrou());
    Registre& r = registre();
    // De temps en temps, tout le registre : les sources mortes sans qu'on
    // les ait relues n'y restent pas.
    if (++depuisNettoyage() > std::max<std::size_t>(64, r.size())) {
        depuisNettoyage() = 0;
        for (auto c = r.begin(); c != r.end();) {
            auto suivante = std::next(c);
            nettoyer(r, c);
            c = suivante;
        }
    }
    auto& v = r[source.st.get()];
    for (const auto& cle : cles) {
        Inscription i;
        i.interpreteur = &it;
        i.source = source.st;
        if (const auto* d = std::get_deleter<Destructeur>(source.st)) i.fond = d->fond;
        i.classeSource = source.nomObjet;
        i.evenement = cle;
        i.ecouteur = ecouteur.st;
        v.push_back(i);
    }
}

// Les inscriptions de l'événement CLE sur SOURCE, pour cet interpréteur ;
// les mortes sont ôtées au passage. Appelé sous le verrou.
std::vector<std::shared_ptr<ChampsStructure>> ecouteursDe(Interpreteur& it,
                                                          const Valeur& source,
                                                          const std::string& cle) {
    std::vector<std::shared_ptr<ChampsStructure>> liste;
    Registre& r = registre();
    auto c = r.find(source.st.get());
    if (c == r.end()) return liste;
    nettoyer(r, c);
    c = r.find(source.st.get());
    if (c == r.end()) return liste;
    for (const auto& i : c->second)
        if (i.interpreteur == &it && i.evenement == cle)
            if (auto e = i.ecouteur.lock()) liste.push_back(e);
    return liste;
}

// La profondeur des diffusions imbriquées : un rappel Recursive qui
// redéclenche son événement finit sur l'erreur de MATLAB (« ends when the
// MATLAB recursion limit eventually throws an error »), pas sur un
// débordement de pile.
thread_local int profondeurDiffusion = 0;

// Appelle les écouteurs de l'événement CLE de la source, dans l'ordre où
// ils ont été inscrits. Une erreur dans un rappel n'empêche pas les autres
// (« errors in the execution of a listener callback do not prevent the
// execution of other listeners »).
void diffuser(Interpreteur& it, const Valeur& source, const std::string& cle,
              const std::vector<Valeur>& arguments) {
    std::vector<Valeur> ecouteurs;
    {
        std::lock_guard<std::mutex> g(verrou());
        for (auto& e : ecouteursDe(it, source, cle)) {
            Valeur v;
            v.classe = Classe::Objet;
            v.poigneeObjet = true;
            v.dims = {1, 1};
            v.st = e;
            ecouteurs.push_back(v);
        }
    }
    if (ecouteurs.empty()) return;
    if (profondeurDiffusion >= 400)
        erreur("MATLAB:recursionLimit",
               "Maximum recursion limit of 400 reached. Use set(0,'RecursionLimit',N) to "
               "change the limit.");
    struct Profondeur {
        Profondeur() { ++profondeurDiffusion; }
        ~Profondeur() { --profondeurDiffusion; }
    } profondeur;
    for (Valeur& e : ecouteurs) {
        // Relus à chaque appel : un rappel précédent a pu suspendre cet
        // écouteur, ou le détruire (« Calling delete on a listener object
        // destroys it and permanently removes the listener »).
        if (!e.champ("Enabled", 0).vrai()) continue;
        if (e.aChamp("Retire") && e.champ("Retire", 0).vrai()) continue;
        const bool recursif = e.champ("Recursive", 0).vrai();
        const auto cle_e = std::make_pair(static_cast<const Interpreteur*>(&it),
                                          static_cast<const ChampsStructure*>(e.st.get()));
        // Un écouteur non récursif est noté « en cours » le temps de son
        // rappel ; un écouteur récursif ne l'est jamais.
        bool note = false;
        {
            std::lock_guard<std::mutex> g(verrou());
            if (!recursif) {
                if (enCours().count(cle_e)) continue;
                note = enCours().insert(cle_e).second;
            }
        }
        // L'entrée tombe quoi qu'il arrive : erreur, Ctrl-C, sortie.
        struct Sortie {
            std::pair<const Interpreteur*, const ChampsStructure*> cle;
            bool note;
            ~Sortie() {
                if (!note) return;
                std::lock_guard<std::mutex> g(verrou());
                enCours().erase(cle);
            }
        } sortie{cle_e, note};
        try {
            it.appelerValeur(e.champ("Callback", 0), arguments, 0);
        } catch (const ErreurMatlab& err) {
            if (err.identifiant == "MATLAB:recursionLimit") throw;
            const std::string id = "MatLibre:notify:rappel";
            const std::string message = "Error occurred while executing the listener callback "
                                        "for event " + cle + ": " + err.message;
            it.avertir(message, id);
        }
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
    // La source le retient : effacer la variable ne le détruit pas ; il
    // meurt avec elle.
    {
        std::lock_guard<std::mutex> g(verrou());
        auto c = registre().find(args[0].st.get());
        if (c != registre().end())
            for (auto& i : c->second)
                if (i.ecouteur.lock() == e.st) i.garde = e.st;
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

// matlibre_ecouteur('inscrire', el, source) : inscrit un écouteur
// construit (constructeur d'event.listener) ; 'retirer' le retire (son
// delete) ; 'source' rend sa source dans une cellule, vide si elle est
// morte ou l'écouteur retiré. matlibre_ecouteur('ecoute', source, 'Ev') dit
// si un écouteur actif attend l'événement.
FONCTION(fnEcouteur) {
    INUTILISE
    exigerArguments(args, 2, 3, "matlibre_ecouteur");
    const std::string action = args[0].versTexte();
    const Valeur& e = args[1];
    if (action == "ecoute") {
        exigerArguments(args, 3, 3, "matlibre_ecouteur");
        std::lock_guard<std::mutex> g(verrou());
        for (const auto& ecouteur : ecouteursDe(it, e, args[2].versTexte())) {
            Valeur v;
            v.classe = Classe::Objet;
            v.st = ecouteur;
            v.dims = {1, 1};
            if (v.champ("Enabled", 0).vrai()) return {Valeur::booleen(true)};
        }
        return {Valeur::booleen(false)};
    }
    if (!estPoignee(e))
        erreur("MatLibre:matlibre_ecouteur:objet", "A listener object is expected.");
    if (action == "inscrire") {
        exigerArguments(args, 3, 3, "matlibre_ecouteur");
        exigerSourceScalaire(args[2], "matlibre_ecouteur");
        // « All source objects must define the specified event » : un
        // écouteur construit directement (event.listener(s, 'Inconnu',
        // f)) passe les mêmes contrôles qu'addlistener, sinon il attend
        // un événement qui ne viendra jamais.
        const std::string evenement = e.champ("EventName", 0).versTexte();
        if (e.aChamp("PropertyNames")) {
            if (!estEvenementPropriete(evenement))
                erreur("MatLibre:proplistener:evenementPropriete",
                       "The property event must be 'PreSet', 'PostSet', 'PreGet' or "
                       "'PostGet'.");
            for (const auto& p : nomsProprietes(e.champ("PropertyNames", 0)))
                exigerObservable(it, args[2], p, evenement, "proplistener");
        } else {
            exigerEvenement(it, args[2], evenement, "listener");
        }
        inscrire(it, e, args[2]);
        return {};
    }
    if (action == "retirer" || action == "source") {
        std::lock_guard<std::mutex> g(verrou());
        Registre& r = registre();
        Valeur source;
        for (auto c = r.begin(); c != r.end();) {
            auto& v = c->second;
            for (auto i = v.begin(); i != v.end();) {
                if (i->ecouteur.lock() != e.st) {
                    ++i;
                    continue;
                }
                if (action == "source") {
                    if (auto s = sourceDe(*i)) {
                        source.classe = Classe::Objet;
                        source.poigneeObjet = true;
                        source.dims = {1, 1};
                        source.st = s;
                        source.nomObjet = i->classeSource;
                    }
                    break;
                }
                i = v.erase(i);
            }
            auto suivante = std::next(c);
            if (v.empty()) r.erase(c);
            c = suivante;
            if (action == "source" && source.st) break;
        }
        if (action == "retirer") return {};
        if (!source.st) return {Valeur::celluleDims({1, 0})};
        return {Valeur::celluleLigne({source})};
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
        if (ecouteursDe(it, objet, cle).empty()) return;
    }
    // La source d'un événement de propriété est la propriété elle-même (un
    // matlab.metadata.Property dans MATLAB ; ici une structure qui en porte
    // le nom et la classe), et ses données un event.PropertyEvent.
    Valeur propriete = Valeur::structureVide();
    propriete.poserChamp("Name", Valeur::texte(nom));
    // La classe qui déclare la propriété, non celle de l'objet.
    std::string definisseur = objet.nomObjet;
    if (auto def = it.classeDe(objet))
        if (const AttributsPropriete* a = def->attributsDe(nom)) definisseur = a->definisseur;
    propriete.poserChamp("DefiningClass", Valeur::texte(definisseur));
    auto r = it.appeler("event.PropertyEvent", {}, 1);
    Valeur donnees = r.empty() ? Valeur::vide() : r[0];
    donnees.poserChamp("AffectedObject", objet, 0);
    donnees.poserChamp("Source", propriete, 0);
    donnees.poserChamp("EventName", Valeur::texte(evenement), 0);
    diffuser(it, objet, cle, {propriete, donnees});
}

// « Triggered when a handle object is about to be destroyed, but before
// calling the delete method ».
void signalerDestruction(Interpreteur& it, const Valeur& objet) {
    static const std::string evenement = "ObjectBeingDestroyed";
    {
        std::lock_guard<std::mutex> g(verrou());
        if (ecouteursDe(it, objet, evenement).empty()) return;
    }
    auto r = it.appeler("event.EventData", {}, 1);
    Valeur donnees = r.empty() ? Valeur::vide() : r[0];
    donnees.poserChamp("Source", objet, 0);
    donnees.poserChamp("EventName", Valeur::texte(evenement), 0);
    diffuser(it, objet, evenement, {objet, donnees});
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
    // Chaque interpréteur (les travailleurs d'un parfor aussi) passe ici :
    // le crochet, global, ne s'écrit qu'une fois, avant qu'aucun ne le lise.
    static std::once_flag pose;
    std::call_once(pose, [] {
        crochetEvenementPropriete = signalerPropriete;
        crochetDestruction = signalerDestruction;
    });
}

}  // namespace matlibre
