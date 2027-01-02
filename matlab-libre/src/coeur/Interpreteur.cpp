#include <set>

#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Parallele.h"

#include <algorithm>
#include <new>
#include <stdexcept>
#include <string_view>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <unordered_set>

#include "matlibre/Affichage.h"
#include "matlibre/Analyseur.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Creux.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Operations.h"
#include "matlibre/Unites.h"
#include "matlibre/Pile.h"

namespace fs = std::filesystem;

namespace matlibre {

// Les méthodes d'une classe voient les fonctions locales écrites après le
// bloc classdef ; elles ne se voient pas entre elles par leur nom : comme
// dans MATLAB, un appel de méthode se résout sur la classe du premier
// argument, sans quoi « numel(d.Secondes) » écrit dans la méthode numel
// rappellerait cette méthode au lieu de la fonction du langage.
// Les fonctions locales d'un fichier sont visibles de toutes les autres,
// y compris depuis une fonction imbriquee : « voisines » descend donc
// jusqu'au fond. Sans cela, une fonction imbriquee ne pouvait appeler
// aucune des fonctions locales ecrites apres le « end » de sa parente.
static void propagerVoisines(
    const std::shared_ptr<FonctionUtilisateur>& f,
    const std::map<std::string, std::shared_ptr<FonctionUtilisateur>>& voisines) {
    if (!f) return;
    f->voisines.clear();
    for (const auto& kv : voisines) f->voisines[kv.first] = kv.second;
    for (auto& kv : f->imbriquees) {
        // Une imbriquée appelée d'ailleurs, par sa poignée, doit dire de quel
        // fichier elle vient : MFILENAME y répondait par celui de l'appelant.
        if (kv.second->fichier.empty()) kv.second->fichier = f->fichier;
        kv.second->englobante = nomDansLaPile(*f);
        propagerVoisines(kv.second, voisines);
    }
}

// Les fonctions d'un fichier vivent ensemble : un groupe les possède, et
// chaque pointeur vers l'une d'elles qui sort du fichier partage le compte
// du groupe. Ainsi rien ne se tient en cycle, et le fichier entier se
// libère quand plus personne n'en tient une fonction.
using GroupeFonctions = std::vector<std::shared_ptr<FonctionUtilisateur>>;

static void marquerGroupe(const std::shared_ptr<FonctionUtilisateur>& f,
                          const std::shared_ptr<void>& groupe) {
    f->groupe = groupe;
    for (auto& kv : f->imbriquees) marquerGroupe(kv.second, groupe);
}

// Rend le groupe, et range dans VOISINES un pointeur partagé par fonction.
static std::shared_ptr<void> grouper(
    const GroupeFonctions& fonctions,
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>>& voisines) {
    std::shared_ptr<void> groupe = std::make_shared<GroupeFonctions>(fonctions);
    for (const auto& f : fonctions) {
        marquerGroupe(f, groupe);
        voisines[f->nom] = std::shared_ptr<FonctionUtilisateur>(groupe, f.get());
    }
    return groupe;
}

// Un pointeur vers F qui fait vivre tout son fichier : c'est celui qu'on
// donne à une portée ou à une poignée.
static std::shared_ptr<FonctionUtilisateur> partager(
    const std::shared_ptr<FonctionUtilisateur>& f) {
    if (!f) return f;
    if (auto groupe = f->groupe.lock()) return std::shared_ptr<FonctionUtilisateur>(groupe, f.get());
    return f;
}

static void relierClasse(const std::shared_ptr<DefinitionClasse>& def,
                         const std::vector<std::shared_ptr<FonctionUtilisateur>>& locales,
                         const std::string& fichier) {
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> voisines;
    GroupeFonctions membres = locales;
    for (auto& kv : def->methodes) membres.push_back(kv.second);
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> tous;
    def->groupe = grouper(membres, tous);
    for (const auto& f : locales) voisines[f->nom] = tous[f->nom];
    def->fonctionsLocales.clear();
    for (const auto& kv : voisines) def->fonctionsLocales[kv.first] = kv.second;
    // Le code de la classe — méthodes, accesseurs, fonctions locales du
    // fichier et leurs fonctions imbriquées — a accès à ses membres
    // restreints.
    std::function<void(const std::shared_ptr<FonctionUtilisateur>&)> donnerAcces =
        [&](const std::shared_ptr<FonctionUtilisateur>& f) {
            f->classeAcces = def;
            f->nomClasseAcces = def->nom;
            if (f->fichier.empty()) f->fichier = fichier;
            for (auto& kv : f->imbriquees) donnerAcces(kv.second);
        };
    for (auto& kv : def->methodes) {
        propagerVoisines(kv.second, voisines);
        kv.second->classeProprietaire = def->nom;
        kv.second->constructeur = kv.first == def->nom;
        donnerAcces(kv.second);
    }
    for (auto& kv : def->methodesAbstraites) kv.second->classeProprietaire = def->nom;
    for (const auto& f : locales) {
        propagerVoisines(f, voisines);
        donnerAcces(f);
    }
}


// Ce que le message d'erreur nomme : le nom de la fonction, ou celui du
// fichier quand la fonction n'en a pas (un script).
std::string nomCourt(const std::string& nom, const std::string& fichier) {
    std::string base;
    if (!fichier.empty()) {
        std::size_t barre = fichier.find_last_of("/\\");
        base = barre == std::string::npos ? fichier : fichier.substr(barre + 1);
        std::size_t point = base.find_last_of('.');
        if (point != std::string::npos) base = base.substr(0, point);
    }
    // Un script, ou l'enveloppe posee autour : c'est le fichier qui nomme.
    if (nom.empty() || nom[0] == '<') return base;
    // Une sous-fonction se nomme « fichier>fonction », comme sous MATLAB ; une
    // imbriquée de la fonction principale, « principale/imbriquee ».
    if (!base.empty() && base != nom.substr(0, nom.find('/'))) return base + ">" + nom;
    return nom;
}

std::string nomDansLaPile(const FonctionUtilisateur& f) {
    return f.englobante.empty() ? f.nom : f.englobante + "/" + f.nom;
}

// Les méthodes de MException, qui n'a pas de classdef où les lire :
// « e.getReport », « e.throw() ».
static bool methodeDException(const std::string& nom) {
    return nom == "throw" || nom == "rethrow" || nom == "throwAsCaller" ||
           nom == "getReport" || nom == "addCause";
}

// PROFONDEUR appels sont en cours, l'espace de base compris : la limite de
// MATLAB d'abord, puis la pile du programme. Quand il n'en reste pas assez
// pour un appel de plus (une limite relevée très haut, une petite pile, un
// cadre grossi par un assainisseur), une erreur plutôt qu'un plantage.
void Interpreteur::exigerProfondeur(std::size_t profondeur) const {
    if (profondeur > (std::size_t)limiteRecursion) refuserRecursion();
    exigerPile((int)profondeur);
}

void Interpreteur::refuserRecursion() const {
    erreur("MATLAB:recursionLimit",
           "Maximum recursion limit of " + std::to_string(limiteRecursion) +
               " reached. Use set(0,'RecursionLimit',N) to change the limit.");
}

GardePortee::GardePortee(Interpreteur& i, std::shared_ptr<Portee> p) : it(i) {
    // Toute portée empilée — fonction, fonction anonyme, constructeur,
    // valeur par défaut, evalin — compte pour la limite de récursion, et
    // la pile du programme doit pouvoir la porter. Rien n'est empilé quand
    // l'erreur part : le destructeur, qui dépile, ne sera pas appelé.
    it.exigerProfondeur(it.piles_.size());
    it.piles_.push_back(std::move(p));
}
// Un objet onCleanup, ou une cellule, une structure, qui en contient un.
static bool porteNettoyage(const Valeur& v) {
    if (v.classe == Classe::Cellule)
        return std::any_of(v.cellules.begin(), v.cellules.end(), porteNettoyage);
    if (v.classe != Classe::Structure && v.classe != Classe::Objet) return false;
    if (!v.st) return false;
    if (v.st->veilleur) return true;
    if (v.poigneeObjet) return false;   // un objet « handle » vit ailleurs
    for (const auto& champ : v.st->champs)
        if (std::any_of(champ.second.begin(), champ.second.end(), porteNettoyage)) return true;
    return false;
}

GardePortee::~GardePortee() {
    std::shared_ptr<Portee> portee = std::move(it.piles_.back());
    it.piles_.pop_back();
    const bool partagee = portee->fonction && !portee->fonction->imbriquees.empty();
    if ((partagee || it.nettoyages_->vivants.load(std::memory_order_relaxed) > 0) &&
        std::find(it.piles_.begin(), it.piles_.end(), portee) == it.piles_.end()) {
        // Un objet vit, qui a une tâche à sa fin : les variables s'effacent
        // dès maintenant, avant que l'appelant ne reprenne. Une portée que ses
        // fonctions imbriquées partagent peut survivre dans une poignée rendue
        // à l'appelant : elle garde ce que ces fonctions citent (« Variables
        // in the parent workspace that are referenced by nested functions are
        // cleared once the last nested function handle created by that call to
        // the parent function has been cleared », page « Nested Functions »),
        // sauf ses objets onCleanup, et ce qui en contient.
        if (!partagee || !porteeRetenue(portee)) {
            portee->variables.clear();
        } else {
            const auto& cites = portee->fonction->nomsDesImbriquees;
            for (auto v = portee->variables.begin(); v != portee->variables.end();)
                v = !cites.count(v->first) || porteNettoyage(v->second)
                        ? portee->variables.erase(v)
                        : std::next(v);
        }
    }
    portee.reset();
    it.executerNettoyages();
}

std::shared_ptr<void> Interpreteur::veillerNettoyage(const Valeur& tache) {
    struct Veilleur {
        std::shared_ptr<FileNettoyages> file;
        unsigned long rang;
        Valeur tache;
        Veilleur(std::shared_ptr<FileNettoyages> f, const Valeur& t)
            : file(std::move(f)), rang(file->rang.fetch_add(1)), tache(t) {
            file->vivants.fetch_add(1);
        }
        ~Veilleur() {
            file->vivants.fetch_sub(1);
            const std::lock_guard<std::mutex> garde(file->verrou);
            file->taches.push_back({rang, std::move(tache)});
            file->enAttente.store(true);
        }
    };
    return std::make_shared<Veilleur>(nettoyages_, tache);
}

void Destructeur::operator()(ChampsStructure*) {
    file->vivants.fetch_sub(1);
    // Déjà supprimé par un « delete » explicite, plus personne pour
    // l'appeler, ou une copie prêtée : l'état s'en va simplement, hors du
    // verrou.
    if (fond->suppression != ChampsStructure::Suppression::Non || file->fermee.load() ||
        (muet && muet->load())) {
        fond.reset();
        return;
    }
    Valeur objet;
    objet.classe = Classe::Objet;
    objet.nomObjet = classe;
    objet.poigneeObjet = true;
    objet.dims = {1, 1};
    objet.st = std::move(fond);
    const std::lock_guard<std::mutex> garde(file->verrou);
    file->taches.push_back({rang, std::move(objet)});
    file->enAttente.store(true);
}

void Interpreteur::veillerDestruction(Valeur& objet,
                                      std::shared_ptr<const std::atomic<bool>> muet) {
    if (objet.classe != Classe::Objet || !objet.poigneeObjet || !objet.st) return;
    if (std::get_deleter<Destructeur>(objet.st)) return;
    auto def = classeDefinie(objet.nomObjet);
    if (!def || def->destructeurs.empty()) return;
    ChampsStructure* etat = objet.st.get();
    nettoyages_->vivants.fetch_add(1);
    objet.st = std::shared_ptr<ChampsStructure>(
        etat, Destructeur{nettoyages_, objet.st, objet.nomObjet, nettoyages_->rang.fetch_add(1),
                          std::move(muet)});
}

// Une erreur dans un nettoyage n'empeche pas les autres — sinon le
// premier qui echoue laisserait tout le reste en plan, ce qui est
// exactement ce qu'ONCLEANUP existe pour eviter. Un objet detruit en
// libere d'autres, ceux de ses proprietes : on recommence tant qu'il en
// vient.
void Interpreteur::viderNettoyages() {
    // « dbquit » dans une méthode delete, ou à l'arrêt sur son avertissement :
    // les autres objets se détruisent, puis le programme s'arrête.
    std::exception_ptr arret;
    while (nettoyages_->enAttente.load()) {
        std::vector<std::pair<unsigned long, Valeur>> taches;
        {
            const std::lock_guard<std::mutex> garde(nettoyages_->verrou);
            taches.swap(nettoyages_->taches);
            nettoyages_->enAttente.store(false);
        }
        std::sort(taches.begin(), taches.end(),
                  [](const auto& a, const auto& b) { return a.first > b.first; });
        for (auto& t : taches) {
            const bool objet = t.second.classe == Classe::Objet;
            try {
                try {
                    std::vector<Valeur> sansArgument;
                    if (objet) detruireObjet(t.second, nullptr, sansArgument);
                    else appelerValeur(t.second, sansArgument, 0);
                } catch (const ErreurMatlab& e) {
                    if (objet)
                        avertir("Error occurred while executing the delete method of class " +
                                    t.second.nomObjet + ": " + e.message,
                                "MatLibre:delete:erreur");
                }
            } catch (const InterruptionUtilisateur&) {
                arret = std::current_exception();
            } catch (const DemandeSortie&) {
                arret = std::current_exception();
            } catch (...) {
            }
            t.second = Valeur();
        }
    }
    if (arret) arretReporte_ = arret;
}

// La méthode delete de la classe d'abord, puis celles de ses superclasses
// immédiates, et ainsi jusqu'à la plus générale (page « Handle Class
// Destructor »). Une erreur n'arrête rien (« Once called, a delete method
// cannot abort or prevent object destruction ») : la première ressort à la
// fin.
void Interpreteur::detruireObjet(Valeur objet, const std::shared_ptr<FonctionUtilisateur>& premiere,
                                 std::vector<Valeur>& args) {
    using Suppression = ChampsStructure::Suppression;
    const std::shared_ptr<ChampsStructure> etat = objet.st;
    if (etat->suppression != Suppression::Non) return;
    if (crochetDestruction) crochetDestruction(*this, objet);
    if (etat->suppression != Suppression::Non) return;   // un rappel l'a supprimé
    etat->suppression = Suppression::EnCours;
    destructions_[etat.get()];
    struct Fin {
        Interpreteur& it;
        const std::shared_ptr<ChampsStructure>& etat;
        ~Fin() {
            etat->suppression = Suppression::Faite;
            it.destructions_.erase(etat.get());
        }
    } fin{*this, etat};
    auto def = classeDe(objet);
    std::exception_ptr erreurPremiere;
    auto lancer = [&](const std::shared_ptr<FonctionUtilisateur>& f, std::vector<Valeur>& a) {
        try {
            if (&a != &args && f->acces.genre != Visibilite::Publique) appelImplicite_ = true;
            appelerUtilisateur(f, a, 0);
        } catch (const ErreurMatlab&) {
            if (!erreurPremiere) erreurPremiere = std::current_exception();
        } catch (...) {   // « dbquit », Ctrl-C : l'arrêt passe avant une erreur
            erreurPremiere = std::current_exception();
        }
    };
    if (premiere) lancer(premiere, args);
    if (def) {
        const auto destructeurs = def->destructeurs;
        for (const auto& d : destructeurs) {
            std::vector<Valeur> seul = {objet};
            lancer(d.second, seul);
        }
    }
    if (erreurPremiere) std::rethrow_exception(erreurPremiere);
}

// Empile un cadre d'exécution pour la durée d'un appel. Le cadre reste
// lisible pendant le déroulement de la pile : c'est là que l'erreur va
// chercher le nom du fichier et la ligne.
GardeCadre::GardeCadre(Interpreteur& i, const std::string& nom, const std::string& fichier)
    : it(i) {
    it.cadres.push_back(CadreErreur{nomCourt(nom, fichier), fichier, 0});
}

GardeCadre::~GardeCadre() {
    if (!it.cadres.empty()) it.cadres.pop_back();
}

Interpreteur::Interpreteur() {
    piles_.push_back(std::make_shared<Portee>());
    piles_.back()->nomFonction = "base";
}

// Le fil garde l'adresse du drapeau d'interruption : un interpréteur qui
// disparaît la retire, sinon la vérification suivante, sous un autre
// interpréteur, lirait une mémoire rendue — et s'interromprait au hasard.
Interpreteur::~Interpreteur() {
    if (drapeauInterruption() == &interruption) poserDrapeauInterruption(nullptr);
    // Les objets qui restent s'en vont sans leur delete : il n'y a plus
    // d'interpréteur pour l'exécuter, et une file qui les retiendrait les
    // retiendrait pour toujours, puisqu'ils la tiennent.
    std::vector<std::pair<unsigned long, Valeur>> perdues;
    {
        const std::lock_guard<std::mutex> garde(nettoyages_->verrou);
        nettoyages_->fermee.store(true);
        perdues.swap(nettoyages_->taches);
    }
    // Une carte qui se contient, ou un objet qui y revient, se tient en vie
    // lui-même : vider les tables défait ces boucles.
    for (const auto& faible : cartes_)
        if (const auto carte = faible.lock()) {
            const auto valeurs = std::move(carte->valeurs);
            carte->valeurs.clear();
            carte->ordre.clear();
        }
}

std::ostream& Interpreteur::sortie() {
    return affichage.avecCopies(sortie_ ? *sortie_ : std::cout);
}
std::ostream& Interpreteur::erreurSortie() {
    return affichage.avecCopies(erreur_ ? *erreur_ : std::cerr);
}
std::ostream& Interpreteur::sortiePrincipale() {
    return affichage.avecCopies(principale_ ? *principale_ : std::cout);
}
std::ostream& Interpreteur::erreurPrincipale() {
    return affichage.avecCopies(erreurPrincipale_ ? *erreurPrincipale_ : std::cerr);
}

// Le journal suit la fenêtre de commande : ce qu'evalc capture n'y va pas.
void Interpreteur::ouvrirJournal() {
    affichage.ouvrirJournal(principale_ ? *principale_ : std::cout,
                            erreurPrincipale_ ? *erreurPrincipale_ : std::cerr);
}

void Interpreteur::commencerCopie() {
    copies_.push_back(std::make_shared<std::ostringstream>());
    affichage.copier(sortie_ ? *sortie_ : std::cout, copies_.back());
    affichage.copier(erreur_ ? *erreur_ : std::cerr, copies_.back());
}

std::string Interpreteur::finirCopie() {
    if (copies_.empty()) return std::string();
    const std::shared_ptr<std::ostringstream> copie = copies_.back();
    copies_.pop_back();
    affichage.retirerCopie(copie);
    return copie->str();
}

Portee& Interpreteur::porteeAppelante() {
    if (piles_.size() < 2) return *piles_.front();
    return *piles_[piles_.size() - 2];
}

// ------------------------------------------------------------- variables

// Retrouve la poignée partagée d'une portée atteinte par le chaînage.
std::shared_ptr<Portee> Interpreteur::trouverPortee(const Portee* brut) const {
    for (const auto& p : piles_)
        if (p.get() == brut) return p;
    for (const auto& p : piles_)
        for (std::shared_ptr<Portee> q = p->englobante; q; q = q->englobante)
            if (q.get() == brut) return q;
    return nullptr;
}

// Les noms qu'une expression cite : identificateurs, bases des accès,
// jusque dans les fonctions anonymes qu'elle contient.
void nomsCites(const NoeudPtr& racine, std::unordered_set<std::string>& noms) {
    // Le premier enfant se suit en boucle : une longue somme penche toute de
    // ce côté.
    for (const Noeud* n = racine.get(); n;
         n = n->enfants.empty() ? nullptr : n->enfants[0].get()) {
        if (n->type == TypeN::Ident) noms.insert(n->texte);
        for (std::size_t k = 1; k < n->enfants.size(); ++k) nomsCites(n->enfants[k], noms);
        for (const auto& e : n->cibles) nomsCites(e, noms);
        for (const auto& r : n->rangees)
            for (const auto& e : r) nomsCites(e, noms);
        for (const auto& a : n->acces)
            for (const auto& e : a.args) nomsCites(e, noms);
    }
}

// Cherche une variable dans une portée, puis dans celles qui l'englobent :
// c'est le partage d'espace de travail des fonctions imbriquées.
static const Valeur* chercherDansChaine(const Portee& depart, const std::string& nom) {
    if (depart.fonction && !depart.anonyme && depart.fonction->estArgument(nom)) return nullptr;
    for (const Portee* p = depart.englobante.get(); p; p = p->englobante.get()) {
        auto it = p->variables.find(nom);
        if (it != p->variables.end()) return &it->second;
    }
    return nullptr;
}

const Valeur* Interpreteur::trouverVariable(const std::string& nom) const {
    const Portee& p = *piles_.back();
    // Le cas courant est une portée sans variable globale ni persistante :
    // on va droit à la table locale.
    if (p.globales.empty() && p.liensPersistants.empty()) {
        auto it = p.variables.find(nom);
        if (it != p.variables.end()) return &it->second;
        if (p.capture) {
            auto ic = p.capture->find(nom);
            if (ic != p.capture->end()) return &ic->second;
        }
        return p.englobante ? chercherDansChaine(p, nom) : nullptr;
    }
    if (p.globales.count(nom)) {
        auto it = globales.find(nom);
        return it == globales.end() ? nullptr : &it->second;
    }
    auto itp = p.liensPersistants.find(nom);
    if (itp != p.liensPersistants.end()) {
        auto it = persistantes.find(itp->second);
        return it == persistantes.end() ? nullptr : &it->second;
    }
    auto it = p.variables.find(nom);
    if (it != p.variables.end()) return &it->second;
    if (p.capture) {
        auto ic = p.capture->find(nom);
        if (ic != p.capture->end()) return &ic->second;
    }
    return p.englobante ? chercherDansChaine(p, nom) : nullptr;
}

void Interpreteur::exigerFourni(const std::string& nom) const {
    for (const Portee* p = &portee(); p; p = p->englobante.get()) {
        bool absent = false;
        if (p->anonyme) {
            for (const std::string& a : p->nonFournis) absent = absent || a == nom;
        } else if (p->fonction) {
            const std::vector<std::string>& entrees = p->fonction->entrees;
            for (std::size_t k = (std::size_t)std::max(p->nargin, 0); k < entrees.size(); ++k)
                absent = absent || entrees[k] == nom;
        }
        if (absent) erreur("MATLAB:minrhs", "Not enough input arguments.");
    }
}

bool Interpreteur::existeVariable(const std::string& nom) const {
    return trouverVariable(nom) != nullptr;
}

Valeur Interpreteur::lireVariable(const std::string& nom) const {
    const Valeur* v = trouverVariable(nom);
    if (!v)
        erreurNomInconnu(nom);
    return *v;
}

void Interpreteur::viderPersistantes() {
    if (verrouillees.empty()) {
        persistantes.clear();
        return;
    }
    // La clé commence par le fichier : « f::v », ou « f>sous::v ».
    for (auto p = persistantes.begin(); p != persistantes.end();) {
        if (verrouillees.count(p->first.substr(0, p->first.find_first_of(":>"))))
            ++p;
        else
            p = persistantes.erase(p);
    }
}

void Interpreteur::ecrireVariable(const std::string& nom, Valeur v) {
    Portee& p = *piles_.back();
    // Une variable déjà présente dans une portée englobante s'écrit là-bas :
    // la fonction imbriquée et son parent partagent bien la même case.
    // Ses propres arguments, eux, ne sont qu'à elle.
    if (p.englobante && p.variables.find(nom) == p.variables.end() &&
        !(p.fonction && !p.anonyme && p.fonction->estArgument(nom))) {
        for (Portee* q = p.englobante.get(); q; q = q->englobante.get()) {
            auto it = q->variables.find(nom);
            if (it != q->variables.end()) {
                it->second = std::move(v);
                return;
            }
            // Le parent peut ne l'affecter que plus loin, ou seulement la
            // rendre.
            if (!q->anonyme && q->fonction && q->fonction->variablesPropres.count(nom) &&
                !q->globales.count(nom) && !q->liensPersistants.count(nom)) {
                q->variables[nom] = std::move(v);
                return;
            }
        }
    }
    if (p.globales.empty() && p.liensPersistants.empty()) {
        p.variables[nom] = std::move(v);
        return;
    }
    if (p.globales.count(nom)) { globales[nom] = std::move(v); return; }
    auto itp = p.liensPersistants.find(nom);
    if (itp != p.liensPersistants.end()) {
        persistantes[itp->second] = std::move(v);
        return;
    }
    p.variables[nom] = std::move(v);
}

void Interpreteur::effacerVariable(const std::string& nom) {
    Portee& p = *piles_.back();
    p.variables.erase(nom);
    p.globales.erase(nom);
    p.liensPersistants.erase(nom);
}

std::string Interpreteur::nomArgument(std::size_t k) const {
    return k < nomsArgumentsAppel_.size() ? nomsArgumentsAppel_[k] : std::string();
}

void Interpreteur::poserNomsArguments(std::vector<std::string> noms) {
    nomsArgumentsAppel_ = std::move(noms);
}

std::vector<std::string> Interpreteur::prendreNomsArguments() {
    std::vector<std::string> noms = std::move(nomsArgumentsAppel_);
    nomsArgumentsAppel_.clear();
    return noms;
}

std::vector<std::string> Interpreteur::nomsVariables() const {
    std::vector<std::string> noms;
    for (const auto& kv : piles_.back()->variables) noms.push_back(kv.first);
    for (const auto& g : piles_.back()->globales) noms.push_back(g);
    std::sort(noms.begin(), noms.end());
    noms.erase(std::unique(noms.begin(), noms.end()), noms.end());
    return noms;
}

// ------------------------------------------------------------- fonctions

void Interpreteur::enregistrer(const std::string& nom, Builtin f, const std::string& groupe,
                               const std::string& aide) {
    EntreeNative e;
    e.fonction = f;
    e.groupe = groupe;
    e.aide = aide;
    natifs_[nom] = e;
}

const EntreeNative* Interpreteur::natif(const std::string& nom) const {
    auto it = natifs_.find(nom);
    return it == natifs_.end() ? nullptr : &it->second;
}

std::vector<std::string> Interpreteur::nomsNatifs() const {
    std::vector<std::string> noms;
    noms.reserve(natifs_.size());
    for (const auto& kv : natifs_) noms.push_back(kv.first);
    std::sort(noms.begin(), noms.end());
    return noms;
}

// Un dossier du chemin se range en absolu, comme dans MATLAB : écrit
// relatif, il désignerait un autre dossier dès qu'on change de dossier
// courant, et un « rehash » fait ailleurs perdrait ses fonctions.
static std::string dossierAbsolu(const std::string& dossier) {
    std::string d = dossier;
    while (d.size() > 1 && d.back() == '/') d.pop_back();
    if (d.empty()) return d;
    std::error_code ec;
    fs::path p = fs::absolute(fs::path(d), ec);
    if (ec) return d;
    std::string r = p.lexically_normal().string();
    while (r.size() > 1 && r.back() == '/') r.pop_back();
    return r;
}

void Interpreteur::ajouterChemin(const std::string& dossier, bool enTete) {
    const std::string d = dossierAbsolu(dossier);
    auto it = std::find(chemin_.begin(), chemin_.end(), d);
    if (it != chemin_.end()) chemin_.erase(it);
    if (enTete) chemin_.insert(chemin_.begin(), d);
    else chemin_.push_back(d);
    reindexerChemin();
}

void Interpreteur::ajouterChemins(const std::vector<std::string>& dossiers, bool enTete) {
    std::vector<std::string> absolus;
    for (const auto& dossier : dossiers) {
        const std::string d = dossierAbsolu(dossier);
        if (std::find(absolus.begin(), absolus.end(), d) != absolus.end()) continue;
        auto it = std::find(chemin_.begin(), chemin_.end(), d);
        if (it != chemin_.end()) chemin_.erase(it);
        absolus.push_back(d);
    }
    chemin_.insert(enTete ? chemin_.begin() : chemin_.end(), absolus.begin(), absolus.end());
    reindexerChemin();
}

void Interpreteur::remplacerChemin(const std::vector<std::string>& dossiers) {
    std::vector<std::string> absolus;
    for (const auto& dossier : dossiers) {
        const std::string d = dossierAbsolu(dossier);
        if (d.empty() || std::find(absolus.begin(), absolus.end(), d) != absolus.end())
            continue;
        absolus.push_back(d);
    }
    chemin_ = absolus;
    reindexerChemin();
}

std::string Interpreteur::cheminAbsolu(const std::string& dossier) {
    return dossierAbsolu(dossier);
}

void Interpreteur::retirerChemin(const std::string& dossier) {
    auto it = std::find(chemin_.begin(), chemin_.end(), dossierAbsolu(dossier));
    if (it != chemin_.end()) chemin_.erase(it);
    reindexerChemin();
}

void Interpreteur::reindexerChemin() {
    indexM_.clear();
    indexClasses_.clear();
    indexMethodes_.clear();
    indexMethodesPret_ = false;
    for (auto it = chemin_.rbegin(); it != chemin_.rend(); ++it) {
        std::error_code ec;
        if (!fs::is_directory(*it, ec)) continue;
        for (const auto& entree : fs::directory_iterator(*it, ec)) {
            if (!entree.is_regular_file()) continue;
            std::string nom = entree.path().filename().string();
            if (nom.size() < 3 || nom.substr(nom.size() - 2) != ".m") continue;
            std::string base = nom.substr(0, nom.size() - 2);
            indexM_[base] = entree.path().string();
        }
        // Les dossiers « @classe » et « +paquet » sont explorés aussi.
        for (const auto& entree : fs::directory_iterator(*it, ec)) {
            if (!entree.is_directory()) continue;
            std::string nom = entree.path().filename().string();
            if (nom.size() < 2 || (nom[0] != '@' && nom[0] != '+')) continue;
            if (nom[0] == '+') {
                indexerPaquet(entree.path(), nom.substr(1));
                continue;
            }
            for (const auto& f : fs::directory_iterator(entree.path(), ec)) {
                if (!f.is_regular_file()) continue;
                std::string fn = f.path().filename().string();
                if (fn.size() < 3 || fn.substr(fn.size() - 2) != ".m") continue;
                std::string base = fn.substr(0, fn.size() - 2);
                if (base == nom.substr(1)) indexClasses_[base] = f.path().string();
                else if (!indexM_.count(base)) indexM_[base] = f.path().string();
            }
        }
    }
    cacheFonctions_.clear();
    // Une classe chargée reste chargée tant que le chemin la trouve dans le
    // même fichier, au même texte : MATLAB n'initialise une classe qu'une
    // fois, et ne recharge sa définition que si on l'efface (« clear
    // classes ») ou que son fichier change (« Whenever the definition of a
    // loaded class changes », page « Automatic Updates for Modified
    // Classes »). Ses valeurs par défaut ne se réévaluent donc pas à chaque
    // addpath. Le fichier se relit : la date d'écriture d'un fichier
    // réécrit aussitôt après sa lecture peut ne pas changer.
    filtrerClasses([this](const std::string& nom, const DefinitionClasse& def) {
        if (!def.sourceConnue) return false;
        // Un parent qui manquait est peut-être sur le chemin désormais.
        if (!def.parentsAbsents.empty()) return false;
        auto itc = indexClasses_.find(nom);
        std::string chemin;
        // Le fichier que l'on chargerait maintenant, dans l'ordre de
        // classeDefinie puis de fonctionFichier : une classe du dossier
        // courant n'est dans aucun index du chemin.
        if (itc != indexClasses_.end()) {
            chemin = itc->second;
        } else {
            auto itm = indexM_.find(nom);
            chemin = itm != indexM_.end() ? itm->second : fichierDossierCourant(nom, true);
            if (chemin.empty()) return false;
        }
        if (chemin != def.fichier) return false;
        std::ifstream f(chemin, std::ios::binary);
        if (!f) return false;
        std::ostringstream ss;
        ss << f.rdbuf();
        return std::hash<std::string>{}(ss.str()) == def.empreinteSource;
    });
    signalerFichiersChanges();
}

void Interpreteur::filtrerClasses(
    const std::function<bool(const std::string&, const DefinitionClasse&)>& garder) {
    std::map<std::string, std::shared_ptr<DefinitionClasse>> gardees;
    for (const auto& kv : cacheClasses_)
        if (kv.second && garder(kv.first, *kv.second)) gardees.insert(kv);
    // Une classe dérivée a reçu ce qu'elle tient de ses parents une fois
    // pour toutes (heriterParents) : un parent oublié l'emporte, sauf si
    // elle n'a pas de fichier d'où la relire.
    for (bool retiree = true; retiree;) {
        retiree = false;
        for (auto it = gardees.begin(); it != gardees.end();) {
            bool orpheline = false;
            if (it->second->sourceConnue)
                for (const auto& a : it->second->ancetres)
                    orpheline = orpheline || (cacheClasses_.count(a) && !gardees.count(a));
            if (orpheline) {
                it = gardees.erase(it);
                retiree = true;
            } else {
                ++it;
            }
        }
    }
    for (auto it = cacheEnumerations_.begin(); it != cacheEnumerations_.end();) {
        const std::size_t point = it->first.rfind('.');
        if (point == std::string::npos || !gardees.count(it->first.substr(0, point)))
            it = cacheEnumerations_.erase(it);
        else
            ++it;
    }
    cacheClasses_.swap(gardees);
}

void Interpreteur::oublierClasses() {
    filtrerClasses([](const std::string&, const DefinitionClasse&) { return false; });
    indexMethodes_.clear();
    indexMethodesPret_ = false;
}

// Une définition nouvelle d'une classe déjà chargée (fichier réécrit puis
// relu, classdef exécuté) remplace l'ancienne, ses valeurs par défaut
// avec elle ; ses sous-classes, qui ont reçu l'ancienne une fois pour
// toutes (heriterParents), s'oublient avec elle, comme pour « clear C » :
// sans cela, une sous-classe périmée rangerait l'ancienne valeur dans la
// nouvelle classe.
void Interpreteur::retenirClasse(const std::shared_ptr<DefinitionClasse>& c) {
    auto deja = cacheClasses_.find(c->nom);
    if (deja != cacheClasses_.end() && deja->second != c) oublierClasse(c->nom);
    cacheClasses_[c->nom] = c;
}

bool Interpreteur::classeRelisible(const std::string& nom) const {
    auto it = cacheClasses_.find(nom);
    return it != cacheClasses_.end() && it->second && it->second->sourceConnue;
}

bool Interpreteur::oublierClasse(const std::string& nom) {
    if (!cacheClasses_.count(nom)) return false;
    filtrerClasses([&nom](const std::string& n, const DefinitionClasse&) { return n != nom; });
    indexMethodes_.clear();
    indexMethodesPret_ = false;
    return true;
}

// Un dossier « +paquet » : ses fonctions et ses classes se nomment
// « paquet.f », un « +sous » dedans « paquet.sous.f », une classe
// « @C » dedans « paquet.C ». Comme sous MATLAB, elles ne répondent pas à
// leur nom court : c'est ce qui permet à deux paquets d'avoir chacun leur
// « Bus » sans se gêner.
void Interpreteur::indexerPaquet(const fs::path& dossier, const std::string& prefixe) {
    std::error_code ec;
    for (const auto& f : fs::directory_iterator(dossier, ec)) {
        std::string n = f.path().filename().string();
        if (f.is_regular_file()) {
            if (n.size() < 3 || n.substr(n.size() - 2) != ".m") continue;
            indexM_[prefixe + "." + n.substr(0, n.size() - 2)] = f.path().string();
        } else if (f.is_directory() && n.size() > 1 && n[0] == '+') {
            indexerPaquet(f.path(), prefixe + "." + n.substr(1));
        } else if (f.is_directory() && n.size() > 1 && n[0] == '@') {
            fs::path principal = f.path() / (n.substr(1) + ".m");
            if (fs::is_regular_file(principal, ec))
                indexClasses_[prefixe + "." + n.substr(1)] = principal.string();
        }
    }
}

// Une classe lue dans un paquet porte son nom qualifié : « Simulink.Bus »,
// non « Bus ». Le constructeur, rangé sous le nom court, suit.
static void qualifierClasse(const std::shared_ptr<DefinitionClasse>& def,
                            const std::string& qualifie) {
    if (!def || def->nom == qualifie) return;
    std::size_t point = qualifie.find_last_of('.');
    if (point == std::string::npos || qualifie.substr(point + 1) != def->nom) return;
    auto ctor = def->methodes.find(def->nom);
    if (ctor != def->methodes.end()) {
        auto f = ctor->second;
        def->methodes.erase(ctor);
        def->methodes[qualifie] = f;
    }
    const std::string court = def->nom;
    def->nom = qualifie;
    for (auto& kv : def->methodes) kv.second->classeProprietaire = qualifie;
    for (auto& kv : def->methodesAbstraites) kv.second->classeProprietaire = qualifie;
    // Le nom qui sert à retrouver la classe d'une poignée née dans une
    // méthode, quand le cache des classes a été vidé : le nom qualifié.
    std::function<void(const std::shared_ptr<FonctionUtilisateur>&)> renommer =
        [&](const std::shared_ptr<FonctionUtilisateur>& f) {
            if (!f || f->nomClasseAcces != court) return;
            f->nomClasseAcces = qualifie;
            for (auto& kv : f->imbriquees) renommer(kv.second);
        };
    for (auto& kv : def->methodes) {
        renommer(kv.second);
        for (auto& voisine : kv.second->voisines) renommer(voisine.second.lock());
    }
}

// Le fichier d'une classe et l'empreinte de son texte : reindexerChemin
// garde la classe tant que son fichier dit la même chose.
static void noterSource(DefinitionClasse& def, const std::string& chemin,
                        const std::string& source) {
    def.fichier = chemin;
    def.empreinteSource = std::hash<std::string>{}(source);
    def.sourceConnue = true;
}

static std::string lireFichier(const std::string& chemin) {
    std::ifstream f(chemin, std::ios::binary);
    if (!f) erreur("MATLAB:fileNotFound", "Unable to open file '" + chemin + "'.");
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Le fichier définit-il une classe ? « classdef » en est alors le premier
// mot, passé les lignes blanches et les commentaires. Le mot seul, dans un
// commentaire ou un texte, ne suffit pas : une fonction qui en parle n'a
// pas à être compilée, et échouer peut-être, parce qu'on demande si une
// classe existe.
static bool commenceParClasse(const std::string& source) {
    std::size_t debut = 0;
    if (source.compare(0, 3, "\xEF\xBB\xBF") == 0) debut = 3;   // BOM UTF-8
    int blocs = 0;   // « %{ ... %} », qui s'emboîtent
    while (debut < source.size()) {
        std::size_t fin = source.find('\n', debut);
        if (fin == std::string::npos) fin = source.size();
        std::size_t a = debut, b = fin;
        while (a < b && std::isspace((unsigned char)source[a])) ++a;
        while (b > a && std::isspace((unsigned char)source[b - 1])) --b;
        debut = fin + 1;
        const std::string_view ligne(source.data() + a, b - a);
        if (ligne == "%{" || ligne == "#{") {
            ++blocs;
            continue;
        }
        if (blocs > 0) {
            if (ligne == "%}" || ligne == "#}") --blocs;
            continue;
        }
        if (ligne.empty() || ligne[0] == '%' || ligne[0] == '#') continue;
        return ligne.compare(0, 8, "classdef") == 0 &&
               (ligne.size() == 8 || (!std::isalnum((unsigned char)ligne[8]) && ligne[8] != '_'));
    }
    return false;
}

std::string aideDepuisSource(const std::string& source) {
    // Le bloc de commentaires qui suit la ligne « function » est l'aide.
    std::istringstream in(source);
    std::string ligne;
    std::string aide;
    bool commence = false;
    while (std::getline(in, ligne)) {
        std::string t = ligne;
        std::size_t d = t.find_first_not_of(" \t\r");
        if (d == std::string::npos) {
            if (commence) break;
            continue;
        }
        t = t.substr(d);
        if (!commence && (t.rfind("function", 0) == 0 || t.rfind("classdef", 0) == 0)) continue;
        if (t[0] == '%' || t[0] == '#') {
            commence = true;
            std::string contenu = t.substr(1);
            if (!contenu.empty() && contenu[0] == ' ') contenu = contenu.substr(1);
            aide += contenu + "\n";
        } else if (commence) {
            break;
        } else if (!aide.empty()) {
            break;
        } else {
            if (t.rfind("function", 0) != 0) continue;
        }
    }
    return aide;
}

// La génération des fichiers : elle avance chaque fois que les .m du
// dossier courant, ou le dossier courant lui-même, ont pu changer. Chaque
// interprète compare la sienne à celle-ci avant de se fier à sa liste.
static std::atomic<std::uint64_t> generationFichiers{1};

void Interpreteur::signalerFichiersChanges() {
    generationFichiers.fetch_add(1, std::memory_order_relaxed);
}

void Interpreteur::lireDossierCourant() const {
    courant_.fichiers.clear();
    courant_.compilees.clear();
    courant_.generation = generationFichiers.load(std::memory_order_relaxed);
    courant_.lu = true;
    std::error_code ec;
    const fs::path dossier = fs::current_path(ec);
    if (ec) return;
    for (fs::directory_iterator it(dossier, ec), fin; !ec && it != fin; it.increment(ec)) {
        std::error_code e;
        if (!it->is_regular_file(e)) continue;
        const std::string n = it->path().filename().string();
        if (n.size() < 3 || n.compare(n.size() - 2, 2, ".m") != 0) continue;
        courant_.fichiers[n.substr(0, n.size() - 2)] = it->path().string();
    }
}

std::string Interpreteur::fichierDossierCourant(const std::string& nom, bool fraiche) const {
    if (nom.empty() || nom.find('/') != std::string::npos ||
        nom.find('\\') != std::string::npos)
        return {};
    if (!courant_.lu ||
        courant_.generation != generationFichiers.load(std::memory_order_relaxed))
        lireDossierCourant();
    auto it = courant_.fichiers.find(nom);
    if (it != courant_.fichiers.end()) return it->second;
    if (!fraiche) return {};
    // Le fichier seul, d'abord : relire tout le dossier à chaque exist d'un
    // nom absent coûterait bien plus que ces deux appels au système.
    std::error_code ec;
    const fs::path candidat = fs::current_path(ec) / (nom + ".m");
    if (ec || !fs::is_regular_file(candidat, ec)) return {};
    lireDossierCourant();
    it = courant_.fichiers.find(nom);
    return it == courant_.fichiers.end() ? candidat.string() : it->second;
}

std::shared_ptr<FonctionUtilisateur> Interpreteur::fonctionFichier(const std::string& nom) {
    auto itc = cacheFonctions_.find(nom);
    if (itc != cacheFonctions_.end()) return itc->second;
    auto it = indexM_.find(nom);
    std::string chemin;
    // Un fichier du dossier courant ne va pas dans le cache du chemin : le
    // dossier courant change, et une fonction retenue d'un dossier qu'on a
    // quitté serait appelée à la place de celle qui la remplace ici. Il a
    // son cache à lui, qui ne vaut que pour une génération des fichiers :
    // un cd, une commande tapée, un .m réécrit le vident.
    bool cacheable = it != indexM_.end();
    if (cacheable) chemin = it->second;
    else chemin = fichierDossierCourant(nom);
    if (chemin.empty()) return nullptr;
    if (!cacheable) {
        auto dejaVue = courant_.compilees.find(nom);
        if (dejaVue != courant_.compilees.end()) return dejaVue->second;
        // La liste peut dater d'avant qu'un autre programme efface le
        // fichier : on la relit plutôt que d'échouer sur un fichier absent.
        std::error_code ec;
        if (!fs::is_regular_file(chemin, ec)) {
            lireDossierCourant();
            chemin = fichierDossierCourant(nom);
            if (chemin.empty()) return nullptr;
        }
    }
    auto f = chargerFichier(nom, chemin);
    if (cacheable) cacheFonctions_[nom] = f;
    else courant_.compilees[nom] = f;
    return f;
}

// Le fichier CHEMIN, lu et compilé : sa fonction principale, l'enveloppe
// d'un script, ou nullptr pour une classe — retenue alors dans le cache
// des classes. Rien n'est mis en cache ici : c'est à l'appelant de le faire.
std::shared_ptr<FonctionUtilisateur> Interpreteur::chargerFichier(const std::string& nom,
                                                                  const std::string& chemin) {
    std::string source = lireFichier(chemin);
    // Une classe déjà chargée de ce fichier, au même texte, reste celle du
    // cache : la recompiler la remplacerait, et ses valeurs par défaut se
    // réévalueraient (le cache des fonctions se vide à chaque réindexation,
    // celui du dossier courant à chaque commande).
    auto chargee = cacheClasses_.find(nom);
    if (chargee != cacheClasses_.end() && chargee->second && chargee->second->sourceConnue &&
        chargee->second->fichier == chemin &&
        chargee->second->empreinteSource == std::hash<std::string>{}(source))
        return nullptr;
    UniteCompilee u = compiler(source, chemin);
    if (!u.classes.empty()) {
        // C'est un fichier de classe, pas de fonction : on le retient comme
        // tel et l'on ne rend rien.
        for (auto& c : u.classes) {
            relierClasse(c, u.fonctions, chemin);
            qualifierClasse(c, nom);
            c->aide = aideDepuisSource(source);
            noterSource(*c, chemin, source);
            retenirClasse(c);
        }
        for (auto& c : u.classes) heriterParentsOuOublier(c->nom, c);
        return nullptr;
    }
    // Ce qui fait un script, c'est d'avoir des instructions au plus haut
    // niveau — pas d'etre depourvu de fonctions. Un script peut porter ses
    // propres fonctions locales, qui ne sont visibles que de lui : elles
    // vont dans « voisines », et le corps du script les y trouve.
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> voisines;
    std::shared_ptr<void> groupe = grouper(u.fonctions, voisines);
    for (auto& f : u.fonctions) {
        f->fichier = chemin;
        propagerVoisines(f, voisines);
    }
    if (u.script || u.fonctions.empty()) {
        // Un script : on l'enveloppe dans une fonction sans argument.
        auto f = std::make_shared<FonctionUtilisateur>();
        f->nom = nom;
        f->corps = u.script ? u.script : Noeud::creer(TypeN::Bloc);
        f->fichier = chemin;
        f->aide = aideDepuisSource(source);
        f->entrees.clear();
        f->sorties.clear();
        f->script = true;
        f->importations = u.importations;
        for (const auto& kv : voisines) f->voisines[kv.first] = kv.second;
        f->groupesPossedes.push_back(groupe);
        return f;
    }
    u.fonctions[0]->aide = aideDepuisSource(source);
    u.fonctions[0]->principale = true;
    // Un fichier d'un dossier « @C » à côté du classdef de C est une
    // méthode de C à part entière : elle a accès aux membres restreints de
    // sa classe, comme celles écrites dans le classdef.
    const fs::path dossier = fs::path(chemin).parent_path();
    const std::string nomDossier = dossier.filename().string();
    if (nomDossier.size() > 1 && nomDossier[0] == '@') {
        std::string nomClasse = nomDossier.substr(1);
        for (fs::path p = dossier.parent_path(); p.has_filename(); p = p.parent_path()) {
            const std::string d = p.filename().string();
            if (d.size() < 2 || d[0] != '+') break;
            nomClasse = d.substr(1) + "." + nomClasse;
        }
        auto def = nomClasse == nom ? nullptr : classeDefinie(nomClasse);
        if (def && fs::path(def->fichier).parent_path() == dossier) {
            std::function<void(const std::shared_ptr<FonctionUtilisateur>&)> donnerAcces =
                [&](const std::shared_ptr<FonctionUtilisateur>& f) {
                    f->classeAcces = def;
                    f->nomClasseAcces = def->nom;
                    for (auto& kv : f->imbriquees) donnerAcces(kv.second);
                };
            for (auto& f : u.fonctions) donnerAcces(f);
            u.fonctions[0]->classeProprietaire = def->nom;
        }
    }
    // Le nom du fichier prime sur celui écrit dans la première fonction ;
    // les suivantes restent privées au fichier, visibles par « voisines ».
    return std::shared_ptr<FonctionUtilisateur>(groupe, u.fonctions[0].get());
}

// --- import ---------------------------------------------------------------
//
// « When you invoke a function, MATLAB searches (…) » (page « Function
// Precedence Order ») : les variables, les importations explicites, les
// fonctions imbriquées, les fonctions locales, les importations par « * »,
// puis tout le reste.
bool Interpreteur::nomCompletExiste(const std::string& nom) {
    if (natif(nom) || indexFichiers().count(nom) || classeDefinie(nom)) return true;
    const std::size_t point = nom.rfind('.');
    if (point == std::string::npos || point == 0) return false;
    auto def = classeDefinie(nom.substr(0, point));
    return def && def->estStatique(nom.substr(point + 1));
}

//
// Seuls passent ici les noms que l'utilisateur écrit : une fonction native qui
// appelle « repmat » ou « isa » pour son compte ne doit pas tomber sur celle
// d'un paquet importé.
std::string Interpreteur::nomImporte(const std::string& nom) {
    // « import a.f.g » nomme g, non f.g.
    if (nom.find('.') != std::string::npos) return {};
    bool jokers = false;
    for (const Portee* q = piles_.back().get(); q; q = q->englobante.get()) {
        if (!q->importations) continue;
        for (auto i = q->importations->rbegin(); i != q->importations->rend(); ++i) {
            if (i->back() == '*') jokers = true;
            else if (i->size() > nom.size() && (*i)[i->size() - nom.size() - 1] == '.' &&
                     i->compare(i->size() - nom.size(), nom.size(), nom) == 0)
                return *i;
        }
    }
    if (!jokers) return {};
    for (const Portee* q = piles_.back().get(); q; q = q->englobante.get())
        if (q->fonction && (q->fonction->imbriquees.count(nom) || q->fonction->voisines.count(nom)))
            return {};
    for (const Portee* q = piles_.back().get(); q; q = q->englobante.get()) {
        if (!q->importations) continue;
        for (const std::string& i : *q->importations) {
            if (i.back() != '*') continue;
            std::string complet = i.substr(0, i.size() - 1) + nom;
            if (nomCompletExiste(complet)) return complet;
        }
    }
    return {};
}

// --- les dossiers « private » ----------------------------------------------
//
// Les fonctions d'un dossier D/private ne sont visibles que des fichiers de
// D, et de celles de D/private entre elles. Elles passent après les
// fonctions locales du fichier, avant tout le reste, comme dans MATLAB. Le
// dossier ne va pas sur le chemin.
//
// Chaque appel d'une fonction depuis un fichier passe par ici : la liste du
// dossier « private » est gardée par génération des fichiers, et le fichier
// des deux derniers appelants est retenu, si bien qu'une boucle qui appelle
// des natives ne paie qu'une comparaison de chaînes, et une boucle qui
// construit des objets, deux.
const Interpreteur::ListePrivee* Interpreteur::listePrivee() {
    const Portee& p = *piles_.back();
    const FonctionUtilisateur* appelant = p.fonction.get();
    const std::uint64_t generation = generationFichiers.load(std::memory_order_relaxed);
    // Un script s'exécute dans la portée de l'appelant : c'est de son fichier
    // que l'on part, et non de celui de la fonction qui l'a lancé.
    const bool enveloppe = appelant && (appelant->script || appelant->nom == "<script>");
    const std::string& fichier = p.script ? p.script->fichier
                                 : appelant && !appelant->fichier.empty() &&
                                         !(enveloppe && !fichierCourant.empty())
                                     ? appelant->fichier
                                     : fichierCourant;
    for (const MemoPrive& m : memoPrive_)
        if (generation == m.generation && fichier == m.fichier) return m.liste;
    const ListePrivee* liste = nullptr;
    if (!fichier.empty() && fichier[0] != '<') {
        const fs::path parent = fs::path(fichier).parent_path();
        const fs::path dossier =
            parent.filename() == "private" ? parent : parent / "private";
        ListePrivee& l = privees_[dossier.string()];
        if (!l.lue || l.generation != generation) {
            l.fichiers.clear();
            l.lue = true;
            l.generation = generation;
            std::error_code ec;
            for (fs::directory_iterator it(dossier, ec), fin; !ec && it != fin; it.increment(ec)) {
                std::error_code e;
                if (!it->is_regular_file(e)) continue;
                const std::string n = it->path().filename().string();
                if (n.size() < 3 || n.compare(n.size() - 2, 2, ".m") != 0) continue;
                l.fichiers[n.substr(0, n.size() - 2)] = it->path().string();
            }
        }
        if (!l.fichiers.empty()) liste = &l;
    }
    // Le plus ancien des deux cède sa place.
    memoPrive_[1] = std::move(memoPrive_[0]);
    memoPrive_[0].fichier = fichier;
    memoPrive_[0].generation = generation;
    memoPrive_[0].liste = liste;
    return liste;
}

std::shared_ptr<FonctionUtilisateur> Interpreteur::fonctionPrivee(const std::string& nom) {
    const ListePrivee* liste = listePrivee();
    if (!liste) return nullptr;
    auto trouve = liste->fichiers.find(nom);
    if (trouve == liste->fichiers.end()) return nullptr;
    const std::uint64_t generation = generationFichiers.load(std::memory_order_relaxed);
    auto deja = compileesPrivees_.find(trouve->second);
    if (deja != compileesPrivees_.end() && deja->second.first == generation)
        return deja->second.second;
    auto f = chargerFichier(nom, trouve->second);
    compileesPrivees_[trouve->second] = {generation, f};
    return f;
}

static bool estMissing(const Valeur& v) {
    return v.classe == Classe::Objet && v.nomObjet == "missing";
}

bool Interpreteur::ecritManquant(const Valeur& base, const std::vector<ElementAcces>& chaine,
                                 std::size_t k, const Valeur& v) {
    if (!estMissing(v) || estMissing(base) || k + 1 != chaine.size() || chaine[k].genre != '(' ||
        base.classe == Classe::Cellule)
        return false;
    if (base.classe != Classe::Objet) return true;
    auto def = classeDe(v);
    return def && def->aMethode(base.nomObjet);
}

Valeur Interpreteur::manquantComme(const Valeur& m, const Valeur& modele) {
    if (modele.classe == Classe::Cellule) {
        Valeur c = Valeur::celluleDims({1, 1});
        c.cellules[0] = m;
        return c;
    }
    const std::string classe = modele.classeNom();
    auto def = classeDe(m);
    if (!def || classe == "missing" || !def->aMethode(classe))
        erreur("MATLAB:invalidConversion",
               "Conversion to " + classe + " from missing is not possible.");
    auto r = appelerMethode(m, classe, {}, 1);
    return r.empty() ? Valeur::vide() : r[0];
}

// Concaténation d'un crochet : quand une classe définit horzcat ou vertcat,
// MATLAB lui confie l'assemblage plutôt que d'empiler les propriétés.
// « If the inferior class has a converter method with the same name as the
// dominant class, MATLAB calls it ; otherwise the dominant class constructor »
// (page « Concatenating Objects of Different Classes »). Une hiérarchie
// matlab.mixin.Heterogeneous garde la classe de chacun. Une cellule ou une
// structure n'est pas convertie : la page n'en dit rien de précis.
Valeur Interpreteur::convertirVersObjet(const Valeur& v, const Valeur& modele) {
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure) return v;
    if (v.classe == Classe::Objet && v.nomObjet == modele.nomObjet) return v;
    if (modele.classe != Classe::Objet || estCarte(modele) || estCarte(v)) return v;
    auto def = classeDe(modele);
    if (!def || !def->enumerations.empty()) return v;
    auto parentCommun = [](const DefinitionClasse& d) {
        return std::find(d.ancetres.begin(), d.ancetres.end(), "matlab.mixin.Heterogeneous") !=
               d.ancetres.end();
    };
    if (parentCommun(*def)) return v;
    if (v.classe == Classe::Objet) {
        auto autre = classeDe(v);
        if (!autre) return v;
        if (autre->aMethode(def->nom)) {
            auto r = appelerMethode(v, def->nom, {}, 1);
            if (!r.empty()) return r[0];
        }
    }
    std::vector<Valeur> source = {v};
    Valeur r = construireObjet(*this, def, source);
    if (r.classe != Classe::Objet || r.nomObjet != modele.nomObjet)
        erreur("MATLAB:UnableToConvert", "Unable to convert a value of class '" +
                                             std::string(v.classeNom()) + "' to class '" +
                                             modele.nomObjet + "'.");
    return r;
}

Valeur Interpreteur::concatenerObjets(const std::vector<std::vector<Valeur>>& entrees) {
    // « [missing 1 2] » : missing prend la valeur manquante du type des
    // autres éléments, celui du premier qui en a un — une chaîne passant
    // avant les nombres, comme dans tout crochet.
    const Valeur* modele = nullptr;
    bool manque = false;
    for (const auto& r : entrees)
        for (const auto& v : r) {
            if (estMissing(v)) manque = true;
            else if (!(v.classe == Classe::Double && v.estVide()) &&
                     (!modele || (v.estChaine() && modele->classe != Classe::Objet)))
                modele = &v;
        }
    std::vector<std::vector<Valeur>> converties;
    if (manque && modele) {
        converties = entrees;
        for (auto& r : converties)
            for (auto& v : r)
                if (estMissing(v)) v = manquantComme(v, *modele);
    }
    const auto& rangees = converties.empty() ? entrees : converties;
    // Sans objet, la concaténation ordinaire, à qui les textes vides donnent
    // leur classe.
    const bool unObjet = std::any_of(rangees.begin(), rangees.end(), [](const auto& r) {
        return std::any_of(r.begin(), r.end(),
                           [](const Valeur& v) { return v.classe == Classe::Objet; });
    });
    if (!unObjet) return concatenerRangees(rangees);
    auto methodeUtile = [&](const std::vector<Valeur>& liste,
                            const std::string& methode) -> std::shared_ptr<DefinitionClasse> {
        for (const auto& v : liste) {
            if (v.classe != Classe::Objet || estCarte(v)) continue;
            auto def = classeDe(v);
            if (def && def->aMethode(methode)) return def;
        }
        return nullptr;
    };
    // Sans horzcat ni vertcat à elle, la classe de l'objet le plus à gauche
    // domine, et les autres éléments se convertissent.
    auto convertir = [&](std::vector<Valeur>& liste) {
        const Valeur* premier = nullptr;
        for (const Valeur& v : liste) {
            if (v.classe == Classe::Cellule || v.classe == Classe::Structure) return;
            if (!premier && v.classe == Classe::Objet) premier = &v;
        }
        if (!premier) return;
        const Valeur modele = *premier;
        for (Valeur& v : liste) v = convertirVersObjet(v, modele);
    };
    // « The class of the heterogeneous array is the class of the most specific
    // superclass common to all objects in the array » (page « Designing
    // Heterogeneous Class Hierarchies »).
    auto reunir = [&](const std::vector<Valeur>& toutes, int dimension) {
        // Un tableau vide d'une classe mère, « Fixture.empty(1, 0) » où l'on
        // ajoute des objets un à un, n'a pas d'élément dont la classe
        // compte : il s'efface devant les autres.
        std::vector<Valeur> liste;
        for (const Valeur& v : toutes)
            if (v.classe != Classe::Objet || !v.poigneeObjet || v.nelem() > 0) liste.push_back(v);
        if (liste.empty()) liste = toutes;
        std::vector<std::string> communs;
        std::map<const ChampsStructure*, std::string> classes;
        bool melange = false;
        for (const Valeur& v : liste) {
            if (v.classe != Classe::Objet || !v.poigneeObjet) return concatener(liste, dimension);
            for (std::size_t k = 0; k < v.nelem(); ++k) {
                const Valeur e = v.poigneeA(k);
                auto def = classeDefinie(e.nomObjet);
                if (!def) return concatener(liste, dimension);
                classes[e.st.get()] = e.nomObjet;
                std::vector<std::string> siens = {def->nom};
                siens.insert(siens.end(), def->ancetres.begin(), def->ancetres.end());
                if (communs.empty()) communs = siens;
                melange = melange || def->nom != communs[0];
                std::vector<std::string> reste;
                for (const auto& c : communs)
                    if (std::find(siens.begin(), siens.end(), c) != siens.end())
                        reste.push_back(c);
                if (std::find(reste.begin(), reste.end(), "matlab.mixin.Heterogeneous") ==
                    reste.end())
                    return concatener(liste, dimension);
                communs = reste;
            }
        }
        if (!melange) return concatener(liste, dimension);
        std::vector<Valeur> memes = liste;
        for (Valeur& v : memes) v.nomObjet = communs[0];
        Valeur r = concatener(memes, dimension);
        for (Valeur& e : r.cellules) e.nomObjet = classes[e.st.get()];
        return r;
    };
    std::vector<Valeur> lignes;
    for (const auto& r : rangees) {
        std::vector<Valeur> elements;
        for (const auto& v : r) {
            // Seul le vide « [] » — toutes dimensions nulles — s'efface
            // d'une concatenation ; un 1x0 garde sa ligne, comme dans
            // MATLAB.
            if (v.nelem() == 0 && !v.estStructure()) {
                bool toutesNulles = true;
                for (int d : v.dims)
                    if (d != 0) toutesNulles = false;
                if (toutesNulles) continue;
            }
            elements.push_back(v);
        }
        if (elements.empty()) continue;
        auto def = methodeUtile(elements, "horzcat");
        if (def && elements.size() > 1) {
            Valeur acc = elements[0];
            for (std::size_t k = 1; k < elements.size(); ++k) {
                std::vector<Valeur> args = {acc, elements[k]};
                auto res = appelerUtilisateur(def->methodes["horzcat"], args, 1);
                acc = res.empty() ? Valeur::vide() : res[0];
            }
            lignes.push_back(acc);
        } else if (def) {
            lignes.push_back(elements[0]);
        } else {
            convertir(elements);
            lignes.push_back(reunir(elements, 1));
        }
    }
    if (lignes.empty()) return Valeur::vide();
    auto def = methodeUtile(lignes, "vertcat");
    if (def && lignes.size() > 1) {
        Valeur acc = lignes[0];
        for (std::size_t k = 1; k < lignes.size(); ++k) {
            std::vector<Valeur> args = {acc, lignes[k]};
            auto res = appelerUtilisateur(def->methodes["vertcat"], args, 1);
            acc = res.empty() ? Valeur::vide() : res[0];
        }
        return acc;
    }
    if (def) return lignes[0];
    convertir(lignes);
    return reunir(lignes, 0);
}

// Longueur, en nombre d'accès pointés, du plus long nom composé connu qui
// commence par « nom ». Zéro si aucun n'existe.
std::size_t Interpreteur::nomPointe(const std::string& nom,
                                    const std::vector<ElementAcces>& acces) {
    std::string compose = nom;
    std::size_t meilleur = 0;
    for (std::size_t k = 0; k < acces.size(); ++k) {
        if (acces[k].genre != '.') break;
        compose += "." + acces[k].nom;
        if (natif(compose) || indexFichiers().count(compose)) meilleur = k + 1;
    }
    return meilleur;
}

// Fichier de l'unité en cours : celui de la fonction, sinon le script.
std::string Interpreteur::fichierExecute() const {
    for (auto it = piles_.rbegin(); it != piles_.rend(); ++it) {
        const auto& p = *it;
        if (p && p->script) return p->script->fichier;
        if (p && p->fonction && !p->fonction->fichier.empty()) return p->fonction->fichier;
    }
    return fichierCourant;
}

// Les classes auxquelles « X.empty » a un sens : les fondamentales que
// MatLibre sait representer, et toute classe declaree par un classdef.
bool Interpreteur::classeVide(const std::string& nom) {
    bool connue = false;
    classeDepuisNom(nom, &connue);
    if (connue) return true;
    return classeDefinie(nom) != nullptr;
}

Valeur Interpreteur::valeurVideDeClasse(const std::string& nom, const Dims& d) {
    bool connue = false;
    Classe c = classeDepuisNom(nom, &connue);
    if (connue) {
        if (c == Classe::Cellule) return Valeur::celluleDims(d);
        if (c == Classe::Structure) {
            Valeur v = Valeur::structureVide();
            v.dims = d;
            return v;
        }
        Valeur v = Valeur::matriceDims(d);
        v.classe = c;
        return v;
    }
    Valeur v = Valeur::structureVide();
    v.classe = Classe::Objet;
    v.nomObjet = nom;
    // Les proprietes sont posees, mais vides : une methode appelee sur
    // le tableau vide — « isempty(duration.empty) » — les lit, et doit y
    // trouver du vide, non la valeur par defaut d'un objet qui existe.
    if (auto def = classeDefinie(nom)) {
        for (const auto& propriete : def->ordreProprietes)
            v.poserChamp(propriete, Valeur::vide());
        v.poigneeObjet = def->poignee;
    }
    v.dims = d;
    return v;
}

// Une classe derivee tient de ses parents tout ce qu'elle ne redefinit
// pas : proprietes, methodes, constantes, evenements. On verse une fois
// pour toutes, a la premiere resolution de la classe, plutot que de
// remonter la chaine a chaque appel — une methode heritee coute alors
// exactement le prix d'une methode propre.
//
// Ce qui est defini dans la classe l'emporte sur ce qui vient du parent :
// c'est la redefinition, et c'est le seul cas ou l'ordre compte.
void Interpreteur::heriterParents(const std::shared_ptr<DefinitionClasse>& def) {
    if (!def || def->heritageFait) return;
    def->heritageFait = true;   // pose avant la descente : coupe les cycles
    // Ce que la classe déclare elle-même, avant d'y verser ses parents.
    std::vector<std::string> propresProprietes = def->ordreProprietes;
    for (const auto& n : def->dependantes) propresProprietes.push_back(n);
    std::vector<std::string> propresMethodes;
    for (const auto& kv : def->methodes) propresMethodes.push_back(kv.first);
    for (const auto& kv : def->methodesAbstraites) propresMethodes.push_back(kv.first);
    for (const auto& nomParent : def->parents) {
        // « handle » n'a pas de fichier : c'est le marqueur qui dit que la
        // classe se copie par reference. Il compte quand meme comme
        // ancetre, pour que « isa(x, 'handle') » et SUPERCLASSES le disent.
        static const std::set<std::string> poignees = {
            "handle", "matlab.mixin.Copyable", "matlab.mixin.SetGet",
            "matlab.mixin.SetGetExactNames", "dynamicprops"};
        if (poignees.count(nomParent) && !classeDefinie(nomParent)) {
            def->ancetres.push_back(nomParent);
            // SetGetExactNames « is a subclass of matlab.mixin.SetGet ».
            if (nomParent == "matlab.mixin.SetGetExactNames")
                def->ancetres.push_back("matlab.mixin.SetGet");
            if (nomParent != "handle") def->ancetres.push_back("handle");
            def->poignee = true;
            continue;
        }
        auto parent = classeDefinie(nomParent);
        if (!parent && (nomParent == "MException" || nomParent.rfind("matlab.mixin.", 0) == 0)) {
            // Sans fichier non plus, mais « isa » doit les connaître.
            def->ancetres.push_back(nomParent);
            continue;
        }
        if (!parent) {
            // Une classe fondamentale (« < uint8 ») n'a pas de fichier et
            // n'en aura pas ; une autre arrive peut-être avec un addpath.
            bool fondamentale = false;
            classeDepuisNom(nomParent, &fondamentale);
            if (!fondamentale) def->parentsAbsents.push_back(nomParent);
            continue;
        }
        if (parent.get() == def.get()) continue;
        heriterParents(parent);

        def->ancetres.push_back(nomParent);
        for (const auto& a : parent->ancetres) def->ancetres.push_back(a);
        if (parent->poignee) def->poignee = true;

        // Les proprietes du parent viennent en tete : c'est l'ordre dans
        // lequel un objet derive s'affiche sous MATLAB.
        std::vector<std::string> ordre;
        for (const auto& nomP : parent->ordreProprietes) {
            bool deja = false;
            for (const auto& q : def->ordreProprietes) deja = deja || q == nomP;
            if (!deja) ordre.push_back(nomP);
        }
        for (const auto& q : def->ordreProprietes) ordre.push_back(q);
        def->ordreProprietes = ordre;
        ordre = parent->ordreDeclaration;
        for (const auto& q : def->ordreDeclaration)
            if (std::find(ordre.begin(), ordre.end(), q) == ordre.end()) ordre.push_back(q);
        def->ordreDeclaration = ordre;
        for (const auto& kv : parent->defauts)
            if (!def->defauts.count(kv.first)) {
                def->defauts[kv.first] = kv.second;
                auto origine = parent->origineDefauts.find(kv.first);
                def->origineDefauts[kv.first] =
                    origine != parent->origineDefauts.end() ? origine->second : parent->nom;
            }

        // Le constructeur du parent ne s'herite pas : il porte le nom du
        // parent, et construire une derivee n'est pas construire un parent.
        for (const auto& kv : parent->methodes) {
            if (kv.first == parent->nom) continue;
            if (!def->methodes.count(kv.first)) def->methodes[kv.first] = kv.second;
        }
        auto reunir = [](std::vector<std::string>& cible,
                         const std::vector<std::string>& source) {
            for (const auto& n : source) {
                bool deja = false;
                for (const auto& q : cible) deja = deja || q == n;
                if (!deja) cible.push_back(n);
            }
        };
        reunir(def->constantes, parent->constantes);
        reunir(def->dependantes, parent->dependantes);
        reunir(def->statiques, parent->statiques);
        reunir(def->evenements, parent->evenements);
    }
    conclureHeritage(*def, propresProprietes, propresMethodes);
}

std::shared_ptr<DefinitionClasse> Interpreteur::classeDefinie(const std::string& nom) {
    auto itc = cacheClasses_.find(nom);
    if (itc != cacheClasses_.end()) return itc->second;
    auto it = indexClasses_.find(nom);
    if (it == indexClasses_.end()) {
        // Un fichier du chemin, sinon du dossier courant, dans l'ordre de
        // fonctionFichier : la classe parente d'une classe du dossier
        // courant, ou une classe oubliée parce que son parent a changé, se
        // trouve là sans qu'on l'ait appelée d'abord.
        auto itm = indexM_.find(nom);
        const std::string chemin =
            itm != indexM_.end() ? itm->second : fichierDossierCourant(nom);
        if (chemin.empty()) return nullptr;
        std::string source = lireFichier(chemin);
        if (!commenceParClasse(source)) return nullptr;
        UniteCompilee u = compiler(source, chemin);
        if (u.classes.empty()) return nullptr;
        relierClasse(u.classes[0], u.fonctions, chemin);
        qualifierClasse(u.classes[0], nom);
        // Le bloc de commentaires sous « classdef » est l'aide de la
        // classe, comme celui sous « function » l'est d'une fonction :
        // « help tf » doit le trouver.
        u.classes[0]->aide = aideDepuisSource(source);
        noterSource(*u.classes[0], chemin, source);
        cacheClasses_[nom] = u.classes[0];
        heriterParentsOuOublier(nom, u.classes[0]);
        return u.classes[0];
    }
    std::string source = lireFichier(it->second);
    UniteCompilee u = compiler(source, it->second);
    if (u.classes.empty()) return nullptr;
    relierClasse(u.classes[0], u.fonctions, it->second);
    qualifierClasse(u.classes[0], nom);
    u.classes[0]->aide = aideDepuisSource(source);
    noterSource(*u.classes[0], it->second, source);
    cacheClasses_[nom] = u.classes[0];
    heriterParentsOuOublier(nom, u.classes[0]);
    return u.classes[0];
}

// Une classe que l'héritage refuse (un parent Sealed, une méthode Sealed
// redéfinie) ne reste pas dans le cache à demi faite : sans cela, le
// second usage réussirait.
void Interpreteur::heriterParentsOuOublier(const std::string& nom,
                                           const std::shared_ptr<DefinitionClasse>& def) {
    try {
        heriterParents(def);
    } catch (...) {
        cacheClasses_.erase(nom);
        throw;
    }
}

// Toutes les methodes de toutes les classes du chemin, baties une fois.
// On ne lit que les fichiers qui portent « classdef » : le mot est
// cherche dans la source, ce qui coute une lecture par fichier, faite une
// seule fois et seulement si l'on demande.
std::shared_ptr<DefinitionClasse> Interpreteur::classeDeMethode(const std::string& nom) {
    if (!indexMethodesPret_) {
        indexMethodesPret_ = true;
        std::vector<std::string> candidats;
        for (const auto& entree : indexClasses_) candidats.push_back(entree.first);
        for (const auto& entree : indexM_) {
            // Un fichier de l'index peut avoir disparu, ou etre nomme
            // relativement a un dossier qu'on a quitte depuis : « exist »
            // n'a pas a echouer pour autant.
            std::string source;
            try {
                source = lireFichier(entree.second);
            } catch (...) {
                continue;
            }
            if (source.find("classdef") == std::string::npos) continue;
            candidats.push_back(entree.first);
        }
        for (const std::string& nomClasse : candidats) {
            std::shared_ptr<DefinitionClasse> c;
            try {
                c = classeDefinie(nomClasse);
            } catch (...) {
                continue;
            }
            if (!c) continue;
            for (const auto& methode : c->methodes)
                if (!indexMethodes_.count(methode.first))
                    indexMethodes_[methode.first] = nomClasse;
        }
    }
    auto trouve = indexMethodes_.find(nom);
    if (trouve == indexMethodes_.end()) return nullptr;
    return classeDefinie(trouve->second);
}

bool Interpreteur::fonctionExiste(const std::string& nom) const {
    if (natifs_.count(nom)) return true;
    if (indexM_.count(nom)) return true;
    if (indexClasses_.count(nom)) return true;
    const Portee& p = *piles_.back();
    if (p.fonction) {
        auto it = p.fonction->voisines.find(nom);
        if (it != p.fonction->voisines.end() && !it->second.expired()) return true;
    }
    return !fichierDossierCourant(nom, true).empty();
}

std::shared_ptr<Fonction> Interpreteur::resoudrePoignee(const std::string& nom) {
    if (piles_.back()->importations || piles_.back()->englobante) {
        const std::string complet = nomImporte(nom);
        if (!complet.empty()) return resoudrePoignee(complet);
    }
    auto f = std::make_shared<Fonction>();
    f->nom = nom;
    const Portee& p = *piles_.back();
    // Une poignée vers une fonction imbriquée emporte la portée partagée :
    // c'est ce qui fait vivre les rappels d'une application.
    {
        std::shared_ptr<Portee> portante = piles_.back();
        for (Portee* q = portante.get(); q; q = q->englobante.get()) {
            if (!q->fonction) continue;
            auto it = q->fonction->imbriquees.find(nom);
            if (it == q->fonction->imbriquees.end()) continue;
            Portee* hote = q;
            while (hote->anonyme && hote->englobante) hote = hote->englobante.get();
            f->genre = Fonction::Utilisateur;
            f->utilisateur = partager(it->second);
            f->porteeEnglobante = hote == portante.get() ? portante : trouverPortee(hote);
            return f;
        }
    }
    if (p.fonction) {
        auto it = p.fonction->voisines.find(nom);
        if (it != p.fonction->voisines.end()) {
            if (auto voisine = it->second.lock()) {
                f->genre = Fonction::Utilisateur;
                f->utilisateur = voisine;
                return f;
            }
        }
    }
    if (auto privee = fonctionPrivee(nom)) {
        f->genre = Fonction::Utilisateur;
        f->utilisateur = privee;
        return f;
    }
    // Un nom que tous voient : l'objet reçu en argument peut le surcharger.
    // La poignée garde la classe où elle est écrite, qui peut appeler ses
    // propres méthodes privées.
    f->surchargeable = true;
    if (p.fonction && classeAccesDe(*p.fonction)) f->contexte = p.fonction;
    if (auto uf = fonctionFichier(nom)) {
        f->genre = Fonction::Utilisateur;
        f->utilisateur = uf;
        return f;
    }
    auto it = natifs_.find(nom);
    if (it != natifs_.end()) {
        f->genre = Fonction::Native;
        f->native = it->second.fonction;
        return f;
    }
    // Un fichier écrit sans que rien ne l'ait signalé : on relit le
    // dossier courant avant de conclure que le nom est inconnu.
    if (!courant_.fichiers.count(nom) && !fichierDossierCourant(nom, true).empty())
        return resoudrePoignee(nom);
    // « @Classe », « @paquet.Classe », « @Classe.methodeStatique », mais
    // aussi « @methode », que rien ne désigne avant qu'on lui donne un objet,
    // et « @inconnue » : sans fonction native, l'appel passe par le nom.
    // MATLAB crée la poignée d'un nom introuvable, et ne se plaint qu'à
    // l'appel.
    f->genre = Fonction::Native;
    return f;
}

// Une native peut rendre toutes ses sorties sans regarder combien on en
// demande : un appel placé dans une liste d'arguments ou entre crochets n'en
// donne qu'une.
static void garderDemandees(std::vector<Valeur>& sorties, int nargout) {
    const std::size_t demandees = (std::size_t)std::max(nargout, 1);
    if (sorties.size() > demandees) sorties.resize(demandees);
}

// Les fonctions qui ignorent le stockage creux reçoivent une copie dense :
// aucun résultat ne dépend alors du stockage. Un appel par poignée (« f =
// @sum; f(S) », cellfun) y passe aussi : il lisait hors du tableau.
// Rend vrai, et les sorties, quand « appelCreux » a tout fait sans cela.
static bool rendreDensesPour(Interpreteur& it, const std::string& nom, const Builtin& f,
                             std::vector<Valeur>& args, int nargout,
                             std::vector<Valeur>& sorties) {
    if (std::none_of(args.begin(), args.end(), [](const Valeur& a) { return a.estCreux(); }))
        return false;
    const auto pleine = [&](std::vector<Valeur> denses, int n) { return f(it, denses, n); };
    if (appelCreux(nom, args, nargout, pleine, sorties)) return true;
    static const std::set<std::string> saventLireCreux = {
        "sparse", "full", "issparse", "nnz", "nonzeros", "spy", "size", "numel",
        "length", "ndims", "isempty", "class", "isa", "isnumeric", "isreal",
        "spalloc", "spones", "nzmax", "isequal", "disp", "display", "transpose",
        "ctranspose", "spdiags", "speye", "sprand", "sprandn", "mtimes", "mldivide",
        "plus", "minus", "times", "jsonencode", "cat", "horzcat", "vertcat", "rdivide",
        "ldivide", "mrdivide", "power", "mpower", "uminus", "uplus", "not", "and", "or",
        "eq", "ne", "lt", "le", "gt", "ge", "find", "subsref", "subsasgn", "islogical",
        "isfloat", "isinteger", "isobject", "ischar", "iscell", "isstruct", "isstring",
        "isvector", "isscalar", "ismatrix", "isrow", "iscolumn",
        "zeros", "eye"};
    if (saventLireCreux.count(nom)) return false;
    for (auto& a : args)
        if (a.estCreux()) a = denseDepuisCreux(a);
    return false;
}

std::vector<Valeur> Interpreteur::appeler(const std::string& nom, std::vector<Valeur> args,
                                          int nargout) {
    ++compteurAppels;
    const Portee& p = *piles_.back();
    // Une fonction imbriquée se résout d'abord : elle est visible depuis son
    // parent et depuis ses sœurs, et nulle part ailleurs.
    {
        std::shared_ptr<Portee> portante = piles_.back();
        for (Portee* q = portante.get(); q; q = q->englobante.get()) {
            if (!q->fonction) {
                if (!q->englobante) break;
                continue;
            }
            auto it = q->fonction->imbriquees.find(nom);
            if (it != q->fonction->imbriquees.end()) {
                // L'activation d'une fonction anonyme ne porte qu'une copie
                // de la capture : la vraie portée partagée est derrière.
                Portee* hote = q;
                while (hote->anonyme && hote->englobante) hote = hote->englobante.get();
                englobanteEnAttente_ =
                    hote == portante.get() ? portante : trouverPortee(hote);
                return appelerUtilisateur(partager(it->second), args, nargout);
            }
        }
    }
    if (p.fonction) {
        auto it = p.fonction->voisines.find(nom);
        if (it != p.fonction->voisines.end())
            if (auto voisine = it->second.lock())
                return appelerUtilisateur(voisine, args, nargout);
    }
    if (auto privee = fonctionPrivee(nom)) return appelerUtilisateur(privee, args, nargout);
    return appelerVisible(nom, std::move(args), nargout);
}

// Ce qu'un nom désigne pour tous : ni les fonctions imbriquées, locales ou
// privées de l'appelant, qu'une poignée écrite ailleurs ne voit pas.
std::vector<Valeur> Interpreteur::appelerVisible(const std::string& nom,
                                                 std::vector<Valeur> args, int nargout) {
    // Méthode d'un objet : dispatch sur la classe de l'argument dominant.
    // MATLAB retient le premier argument qui est un objet et dont la classe
    // définit la méthode ; « varfun(@sum, T) » atteint ainsi table.varfun.
    for (const auto& a : args) {
        if (a.classe != Classe::Objet) continue;
        // Un nom de classe est toujours un appel de constructeur. Sans ce
        // test, « ss(sys) » où sys est déjà un ss partait vers la méthode
        // « ss » de la classe — c'est-à-dire son constructeur, mais appelé
        // comme une fonction ordinaire : la valeur rendue était une simple
        // structure, et tout ce qui suivait la prenait pour telle.
        auto def = classeDefinie(a.nomObjet);
        // Sauf quand la classe de l'objet définit elle-même une méthode de
        // ce nom, qui n'est pas son constructeur : les méthodes de l'objet
        // passent avant les constructeurs (« Function Precedence Order »),
        // et table(resultats) atteint TestResult.table.
        if (auto classe = classeDefinie(nom)) {
            const bool methode = def && def->nom != nom && def->methodes.count(nom) &&
                                 std::find(def->ancetres.begin(), def->ancetres.end(), nom) ==
                                     def->ancetres.end();
            if (!methode) return {construireObjet(*this, classe, args)};
        }
        if (!def) continue;
        auto itm = def->methodes.find(nom);
        if (itm != def->methodes.end()) return appelerUtilisateur(itm->second, args, nargout);
        break;  // le premier objet décide : pas de méthode, pas de dispatch
    }
    // Une énumération : char, double, int32, isenum, ismember... la lisent
    // par ses noms ou ses valeurs.
    for (const auto& a : args) {
        if (!estEnumeration(a)) continue;
        std::vector<Valeur> resultat;
        if (fonctionEnumeration(nom, args, resultat)) {
            if ((int)resultat.size() > std::max(nargout, 1))
                resultat.resize((std::size_t)std::max(nargout, 1));
            return resultat;
        }
        break;
    }
    if (!args.empty() && args[0].classe == Classe::Fonction) {
        for (std::size_t k = 1; k < args.size(); ++k) {
            if (args[k].classe != Classe::Objet) continue;
            auto def = classeDefinie(args[k].nomObjet);
            if (!def) continue;
            auto itm = def->methodes.find(nom);
            if (itm != def->methodes.end())
                return appelerUtilisateur(itm->second, args, nargout);
            break;
        }
    }
    auto uf = fonctionFichier(nom);
    if (uf) return appelerUtilisateur(uf, args, nargout);
    auto it = natifs_.find(nom);
    if (it != natifs_.end()) {
        const auto executer = [&]() {
            std::vector<Valeur> r;
            if (rendreDensesPour(*this, nom, it->second.fonction, args, nargout, r)) return r;
            return it->second.fonction(*this, args, nargout);
        };
        // Garde-fou : une valeur numerique dont « re » est plus court que
        // « nelem » n'est pas lisible — sa mise en forme sortirait du
        // tableau, et le programme tomberait loin de la fonction fautive.
        // Deux comparaisons d'entiers par sortie, et l'erreur nomme le
        // coupable au lieu de laisser un segment de memoire par terre.
        auto verifierSorties = [&nom](std::vector<Valeur>& sorties) {
            for (const Valeur& v : sorties) {
                if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
                    v.classe == Classe::Objet || v.classe == Classe::Chaine ||
                    v.classe == Classe::Fonction)
                    continue;
                if (v.estCreux()) continue;
                if (v.re.size() < v.nelem())
                    erreur("MatLibre:sortieIncoherente",
                           formater("La fonction '%s' a rendu un tableau %s annonce a %zu "
                                    "element(s) mais n'en portant que %zu. C'est un defaut "
                                    "de MatLibre : signalez-le.",
                                    nom.c_str(), texteDims(v.dims).c_str(), v.nelem(),
                                    v.re.size()));
            }
        };

        // Le nom de la native qui echoue est ce que MATLAB imprime en
        // tete de son rapport : « Error using double ». Le try/catch ne
        // coute rien tant que rien n'est leve.
        //
        // Sauf pour « error » et sa famille : l'erreur qu'elles levent
        // n'est pas la leur, elle appartient a la fonction qui les
        // appelle. MATLAB ecrit « Error using sim », jamais « Error
        // using error ».
        static const std::set<std::string> porteParole = {
            "error", "rethrow", "throw", "throwAsCaller", "MException", "assert_"};
        if (!profil.actif) {
            try {
                auto r = executer();
                garderDemandees(r, nargout);
                verifierSorties(r);
                if (liensGraphiques && it->second.groupe == "graphique") synchroniserLiens(*this);
                return r;
            } catch (ErreurMatlab& e) {
                if (e.fonctionNative.empty() && e.pile.empty() && !porteParole.count(nom))
                    e.fonctionNative = nom;
                throw;
            }
        }
        profil.entrerAppel(nom);
        try {
            auto r = executer();
            garderDemandees(r, nargout);
            verifierSorties(r);
            if (liensGraphiques && it->second.groupe == "graphique") synchroniserLiens(*this);
            profil.sortirAppel(nom);
            return r;
        } catch (ErreurMatlab& e) {
            profil.sortirAppel(nom);
            if (e.fonctionNative.empty() && e.pile.empty() && !porteParole.count(nom))
                e.fonctionNative = nom;
            throw;
        } catch (...) {
            profil.sortirAppel(nom);
            throw;
        }
    }
    auto def = classeDefinie(nom);
    if (def) return {construireObjet(*this, def, args)};
    // « methode@Parent(obj, args) » : l'analyseur n'écrit ce nom que dans
    // une méthode ou une fonction qui s'appelle « methode ».
    const std::size_t arobase = nom.find('@');
    if (arobase != std::string::npos && arobase > 0)
        return appelerMethodeParente(nom.substr(0, arobase), nom.substr(arobase + 1),
                                     std::move(args), nargout);
    // « feval('Couleur.getDefaultValue') », « feval('Jour.Mardi') » : une
    // méthode statique, ou un membre d'énumération, nommés par un texte.
    const std::size_t point = nom.rfind('.');
    if (point != std::string::npos && point > 0 && point + 1 < nom.size()) {
        if (auto defC = classeDefinie(nom.substr(0, point))) {
            const std::string membre = nom.substr(point + 1);
            if (defC->aMethode(membre) && defC->estStatique(membre))
                return appelerUtilisateur(defC->methodes[membre], args, nargout);
            if (args.empty() && std::find(defC->enumerations.begin(), defC->enumerations.end(),
                                          membre) != defC->enumerations.end())
                return {membreEnumeration(defC, membre)};
        }
    }
    // Un fichier écrit sans que rien ne l'ait signalé — par un autre
    // programme, par une fonction qui ne prévient pas — : on relit le
    // dossier courant avant de conclure que le nom est inconnu.
    if (!courant_.fichiers.count(nom) && !fichierDossierCourant(nom, true).empty())
        return appelerVisible(nom, std::move(args), nargout);
    erreurNomInconnu(nom);
}

std::vector<Valeur> Interpreteur::appelerValeur(const Valeur& poignee, std::vector<Valeur> args,
                                                int nargout) {
    if (poignee.classe != Classe::Fonction || !poignee.fn) {
        if (poignee.estTexte() || poignee.estChaine())
            return appeler(poignee.versTexte(), args, nargout);
        erreur("MATLAB:UndefinedFunction", "Value is not a function handle.");
    }
    const Fonction& f = *poignee.fn;
    // « When a function handle is invoked with one or more arguments, MATLAB
    // determines the dominant argument. If the dominant argument is an
    // object, MATLAB determines if the object's class has a method which
    // overloads the same name as the function handle's associated function »
    // (page « Create Function Handle ») : « cellfun(@double, ...) » atteint
    // la méthode double de la classe, et @f celle qui porte le nom de f.m.
    if (f.surchargeable) {
        for (const auto& a : args) {
            if (a.classe != Classe::Objet) continue;
            auto def = classeDefinie(a.nomObjet);
            auto m = def ? def->methodes.find(f.nom) : decltype(def->methodes.end()){};
            if (!def || m == def->methodes.end()) break;   // le premier objet décide
            const FonctionUtilisateur& methode = *m->second;
            if (f.contexte && methode.acces.genre != Visibilite::Publique) {
                verifierAppel(methode, classeAccesDe(*f.contexte));
                appelImplicite_ = true;
            }
            return appelerVisible(f.nom, std::move(args), nargout);
        }
    }
    if (f.genre == Fonction::Native) {
        if (!f.native) return appelerVisible(f.nom, std::move(args), nargout);
        std::vector<Valeur> r;
        if (!rendreDensesPour(*this, f.nom, f.native, args, nargout, r))
            r = f.native(*this, args, nargout);
        garderDemandees(r, nargout);
        return r;
    }
    if (f.genre == Fonction::Utilisateur) {
        if (f.porteeEnglobante) englobanteEnAttente_ = f.porteeEnglobante;
        return appelerUtilisateur(f.utilisateur, args, nargout);
    }
    // Fonction anonyme : la capture forme la portée, les paramètres par-dessus.
    auto portee = std::make_shared<Portee>();
    portee->nomFonction = "@anonyme";
    portee->fonction = f.contexte;
    portee->englobante = f.porteeEnglobante;
    portee->anonyme = true;
    portee->capture = f.capture;
    portee->importations = f.importations;
    // Un argument de trop est refusé, comme dans MATLAB et comme pour une
    // fonction écrite dans un fichier : « f = @(x) x; f(1,2) » rendait 1,
    // l'argument en trop passant sans rien dire.
    if (args.size() > f.parametres.size() &&
        (f.parametres.empty() || f.parametres.back() != "varargin"))
        erreur("MATLAB:TooManyInputs", "Too many input arguments.");
    for (std::size_t k = 0; k < f.parametres.size(); ++k) {
        if (f.parametres[k] == "~") continue;
        if (k < args.size()) portee->variables[f.parametres[k]] = args[k];
        else portee->nonFournis.push_back(f.parametres[k]);
    }
    if (!f.parametres.empty() && f.parametres.back() == "varargin") {
        Valeur reste = Valeur::celluleDims({1, 0});
        std::vector<Valeur> extra;
        for (std::size_t k = f.parametres.size() - 1; k < args.size(); ++k)
            extra.push_back(args[k]);
        reste = Valeur::celluleLigne(extra);
        portee->variables["varargin"] = reste;
    }
    portee->nargin = (int)args.size();
    portee->nargout = nargout;
    portee->nomsEntrees = std::move(nomsArgumentsAppel_);
    nomsArgumentsAppel_.clear();
    GardePortee garde(*this, std::move(portee));   // seule à la tenir
    auto sorties = evaluerMulti(f.corps, nargout);
    std::size_t demandees = (std::size_t)std::max(nargout, 1);
    if (sorties.size() > demandees) sorties.resize(demandees);
    return sorties;
}

std::vector<Valeur> Interpreteur::appelerUtilisateur(
    const std::shared_ptr<FonctionUtilisateur>& f, std::vector<Valeur>& args, int nargout) {
    std::shared_ptr<void> axeVise;
    if (crochetAxeVise && f->classeProprietaire.empty() &&
        std::any_of(args.begin(), args.end(),
                    [](const Valeur& v) { return v.classe == Classe::Objet; })) {
        axeVise = crochetAxeVise(*this, *f, args);
        if (axeVise) nomsArgumentsAppel_.clear();
    }
    std::vector<Valeur> sorties = executerFonction(f, args, nargout);
    leverArretReporte();   // demandé pendant que ses objets se détruisaient
    return sorties;
}

std::vector<Valeur> Interpreteur::executerFonction(
    const std::shared_ptr<FonctionUtilisateur>& f, std::vector<Valeur>& args, int nargout) {
    // Une méthode restreinte (Access = private, protected, liste) : le
    // contrôle se fait avant d'empiler sa trame, dans le contexte de
    // l'appelant. Les appels que l'interpréteur fait de lui-même (subsref,
    // accesseurs, end, disp...) en sont exemptés.
    if (f->acces.genre != Visibilite::Publique) {
        if (appelImplicite_) appelImplicite_ = false;
        else verifierAppel(*f, classeDuCode());
    }
    // « If H is an array of handle objects, then MATLAB calls the delete
    // method on each object in the array. »
    if (f->nom == "delete" && !f->classeProprietaire.empty() && !args.empty() &&
        args[0].tableauPoignees()) {
        const Valeur tableau = args[0];
        for (const auto& e : tableau.cellules) appeler("delete", {e}, 0);
        return {};
    }
    if (!f->classeProprietaire.empty() && !args.empty() && args[0].poigneeObjet && args[0].st) {
        using Suppression = ChampsStructure::Suppression;
        Suppression& etat = args[0].st->suppression;
        if (f->nom == "delete") {
            // « delete » d'un objet déjà supprimé ne fait rien.
            if (etat == Suppression::Faite) return {};
            if (etat == Suppression::Non) {
                detruireObjet(args[0], f, args);
                return {};
            }
            auto d = destructions_.find(args[0].st.get());
            if (d != destructions_.end() && !d->second.insert(f->classeProprietaire).second)
                return {};   // cette classe a déjà rendu l'objet
        } else if (etat == Suppression::Faite && f->nom == "disp") {
            ecrireValeur(sortie(), args[0], (int)format, formatCompact);
            return {};
        }
    }
    // Un script n'empile pas de portée : c'est la pile des appels qui le
    // compte.
    exigerProfondeur(std::max(piles_.size(), cadres.size() + 1));
    // Un script s'exécute dans l'espace de travail de l'appelant : les
    // variables qu'il crée y restent après lui. C'est ce qui distingue un
    // script d'une fonction, et ce qui fait qu'on peut écrire un fichier
    // dans l'éditeur, l'exécuter, et retrouver ses variables.
    if (f->script) {
        if (!args.empty())
            erreur("MATLAB:scriptNotAFunction",
                   "Attempt to execute SCRIPT " + f->nom + " as a function:\n" + f->fichier);
        std::string precedent = fichierCourant;
        fichierCourant = f->fichier;
        struct Restaurer {
            std::string& cible;
            std::string valeur;
            ~Restaurer() { cible = valeur; }
        } restaurer{fichierCourant, precedent};
        GardeCadre cadre(*this, f->nom, f->fichier);
        // Le script s'execute dans l'espace de travail de l'appelant, mais
        // ce sont ses fonctions locales a lui qu'il doit voir, pas celles
        // de l'appelant : on prete la portee au temps du corps, et on la
        // rend ensuite -- les variables, elles, restent bien celles de
        // l'appelant.
        auto portee = piles_.back();
        struct RendrePortee {
            std::shared_ptr<Portee> portee;
            std::shared_ptr<FonctionUtilisateur> fonction, script;
            std::shared_ptr<const std::vector<std::string>> importations;
            ~RendrePortee() {
                portee->fonction = fonction;
                portee->script = script;
                portee->importations = importations;
            }
        } rendre{portee, portee->fonction, portee->script, portee->importations};
        portee->script = f;
        // « The import list scope is the script body » : ce qu'il importe ne
        // reste pas à l'appelant, dont il ne voit pas les importations.
        portee->importations = f->importations;
        if (!f->voisines.empty()) portee->fonction = f;
        // « return » dans un script rend la main a ce qui l'a lance : il
        // arrete le script, il ne quitte pas la fonction appelante.
        try {
            const Flux flux = suivreBloc(f->corps);
            if (flux != Flux::Retour) leverFlux(flux);
        } catch (RetourFonction&) {
        } catch (ErreurMatlab& e) {
            e.traverser(cadres.back());
            throw;
        }
        return {};
    }
    std::size_t fixes = f->entrees.size();
    if (f->variadiqueEntree()) fixes -= 1;
    // Un bloc « arguments » lie les entrées lui-même, une fois la fonction
    // sur la pile : les valeurs par défaut s'évaluent dans son espace.
    const bool declarees = f->validation && f->validation->entreesDeclarees;
    if (declarees) fixes = 0;
    if (!declarees && !f->variadiqueEntree() && args.size() > f->entrees.size())
        erreur("MATLAB:TooManyInputs",
               "Too many input arguments.");
    auto portee = std::make_shared<Portee>();
    portee->nomFonction = f->nom;
    // la portée fait vivre tout le fichier de la fonction, le temps qu'elle
    // tourne : ses voisines restent joignables même si le cache l'oublie
    portee->fonction = partager(f);
    portee->importations = f->importations;
    if (f->imbriquee) {
        portee->englobante = englobanteEnAttente_;
        englobanteEnAttente_.reset();
    } else {
        englobanteEnAttente_.reset();
    }
    for (std::size_t k = 0; k < fixes && k < args.size(); ++k) {
        if (f->entrees[k] == "~") continue;
        portee->variables[f->entrees[k]] = args[k];
    }
    if (f->variadiqueEntree() && !declarees) {
        std::vector<Valeur> extra;
        for (std::size_t k = fixes; k < args.size(); ++k) extra.push_back(args[k]);
        portee->variables["varargin"] = Valeur::celluleLigne(extra);
    }
    portee->nargin = (int)args.size();
    portee->nargout = nargout;
    portee->nomsEntrees = std::move(nomsArgumentsAppel_);
    nomsArgumentsAppel_.clear();
    GardePortee garde(*this, std::move(portee));   // seule à la tenir
    // Une méthode se nomme sans son fichier, celui de la classe.
    GardeCadre cadre(*this, nomDansLaPile(*f),
                     f->classeProprietaire.empty() ? f->fichier : std::string());
    if (profil.actif) {
        profil.entrerAppel(f->nom);
        profil.compterFonction(f->fichier, f->unite);
    }
    try {
        if (declarees) lierArguments(*f, args);
        try {
            const Flux flux = suivreBloc(f->corps);
            if (flux != Flux::Retour) leverFlux(flux);
        } catch (RetourFonction&) {
        }
        if (f->validation && !f->validation->sorties.empty()) validerSorties(*f, nargout);
    } catch (ErreurMatlab& e) {
        if (profil.actif) profil.sortirAppel(f->nom);
        e.traverser(cadres.back());
        throw;
    } catch (...) {
        if (profil.actif) profil.sortirAppel(f->nom);
        throw;
    }
    if (profil.actif) profil.sortirAppel(f->nom);
    std::vector<Valeur> sorties;
    std::size_t nFixes = f->sorties.size();
    if (f->variadiqueSortie()) nFixes -= 1;
    for (std::size_t k = 0; k < nFixes; ++k) {
        const Valeur* v = trouverVariable(f->sorties[k]);
        if (!v) {
            if ((int)k < std::max(nargout, k == 0 ? 0 : 1))
                erreur("MATLAB:outputArgUndefined",
                       formater("Output argument \"%s\" (and possibly others) not assigned "
                                "a value in the execution with \"%s\" function.",
                                f->sorties[k].c_str(), f->nom.c_str()));
            break;
        }
        sorties.push_back(*v);
    }
    if (f->variadiqueSortie()) {
        const Valeur* v = trouverVariable("varargout");
        if (v && v->classe == Classe::Cellule)
            for (const auto& x : v->cellules) sorties.push_back(x);
    }
    // On ne rend que ce qui a été demandé : une fonction appelée dans une
    // liste d'arguments ne doit pas y injecter ses sorties surnuméraires.
    std::size_t demandees = (std::size_t)std::max(nargout, 1);
    if (sorties.size() > demandees) sorties.resize(demandees);
    return sorties;
}

// ------------------------------------------------------------- exécution

// Une commande tapée, un script lancé : entre deux, l'utilisateur a pu
// écrire ou modifier un .m du dossier courant dans un autre programme —
// l'éditeur du bureau, un git checkout. On relit donc le dossier courant
// au début de chaque exécution de premier niveau, comme MATLAB à chaque
// retour à l'invite ; un eval, lui, ne relit rien.
struct GardeNiveau {
    int& niveau;
    explicit GardeNiveau(int& n) : niveau(n) {
        if (niveau++ == 0) Interpreteur::signalerFichiersChanges();
    }
    ~GardeNiveau() { --niveau; }
    GardeNiveau(const GardeNiveau&) = delete;
    GardeNiveau& operator=(const GardeNiveau&) = delete;
};

void Interpreteur::executerTexte(const std::string& source, const std::string& origine) {
    // Le drapeau d'interruption est propre au fil : on le suit ici, dans
    // celui qui va executer, pour que « verifierInterruption » lise bien
    // le notre. On ne l'efface pas : c'est a l'hote — la console, le
    // bureau — de le faire au debut de chaque commande.
    suivreInterruption();
    // « s = 'eval(s)'; eval(s) » se rappelle sans empiler de portée : la
    // pile se mesure aussi à chaque texte exécuté.
    exigerPile((int)piles_.size() + niveauExecution_);
    GardeNiveau niveau(niveauExecution_);
    if (niveauExecution_ == 1) arretReporte_ = nullptr;   // celui d'avant n'est plus en cours
    // Les lignes du texte d'un « eval » ne sont pas celles du fichier : la
    // pile d'une erreur et DBSTACK nomment la ligne de l'appel, et un point
    // d'arrêt n'y répond pas.
    struct GardeTexte {
        std::size_t& cible;
        std::size_t precedent;
        ~GardeTexte() { cible = precedent; }
    } gardeTexte{cadresDuTexte_, cadresDuTexte_};
    cadresDuTexte_ = cadres.size();
    UniteCompilee u = compiler(source, origine);
    for (auto& c : u.classes) {
        relierClasse(c, u.fonctions, origine[0] == '<' ? std::string() : origine);
        retenirClasse(c);
    }
    for (auto& c : u.classes) heriterParentsOuOublier(c->nom, c);
    if (!u.fonctions.empty()) {
        std::map<std::string, std::shared_ptr<FonctionUtilisateur>> voisines;
        std::shared_ptr<void> groupe = grouper(u.fonctions, voisines);
        for (auto& f : u.fonctions) propagerVoisines(f, voisines);
        if (piles_.back()->fonction) {
            auto& courante = piles_.back()->fonction;
            for (auto& kv : voisines) courante->voisines[kv.first] = kv.second;
            courante->groupesPossedes.push_back(groupe);
        } else {
            for (auto& kv : voisines) cacheFonctions_[kv.first] = kv.second;
        }
    }
    if (u.script) {
        // Un « return » au plus haut niveau — comme l'abandon du debogueur,
        // qui se sert du meme signal — arrete le script et rien de plus :
        // il n'y a pas de fonction a quitter. Sans cela l'exception
        // traverserait l'appelant, et jusqu'a la boucle d'evenements d'une
        // interface, ou Qt ne pardonne pas.
        try {
            executerBloc(u.script);
        } catch (RetourFonction&) {
            if (profondeur() > 1) throw;
        }
    }
}

void Interpreteur::lancerChemin(const std::string& chemin) {
    const std::string nom = fs::path(chemin).stem().string();
    auto f = chargerFichier(nom, chemin);
    if (!f) return;   // un fichier de classe : la voilà définie
    std::vector<Valeur> rien;
    appelerUtilisateur(f, rien, 0);
}

void Interpreteur::executerFichier(const std::string& donne,
                                   const std::vector<Valeur>& arguments,
                                   const std::string* texte) {
    suivreInterruption();
    GardeNiveau niveau(niveauExecution_);
    if (niveauExecution_ == 1) arretReporte_ = nullptr;   // celui d'avant n'est plus en cours
    std::string source = texte ? *texte : lireFichier(donne);
    // Absolu : un script qui change de dossier ne doit pas perdre le sien.
    // La pile des erreurs et DBSTACK donnent ce même chemin entier, avec les
    // séparateurs du système, comme dans les exemples de leurs pages.
    std::error_code ec;
    const fs::path absolu = fs::absolute(fs::path(donne), ec);
    const std::string fichier = ec ? donne : absolu.lexically_normal().string();
    // mfilename doit pouvoir nommer le fichier en cours d'exécution.
    std::string precedent = fichierCourant;
    fichierCourant = fichier;
    struct Restaurer {
        std::string& cible;
        std::string valeur;
        ~Restaurer() { cible = valeur; }
    } restaurer{fichierCourant, precedent};
    GardeCadre cadre(*this, "<script>", fichier);
    UniteCompilee u = compiler(source, fichier);
    for (auto& c : u.classes) retenirClasse(c);
    for (auto& c : u.classes) relierClasse(c, u.fonctions, fichier);
    for (auto& c : u.classes) heriterParentsOuOublier(c->nom, c);
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> voisines;
    for (auto& f : u.fonctions) f->fichier = fichier;
    std::shared_ptr<void> groupe = grouper(u.fonctions, voisines);
    for (auto& f : u.fonctions) propagerVoisines(f, voisines);
    if (u.script) {
        auto portee = piles_.back();
        struct RendreImportations {
            std::shared_ptr<Portee> portee;
            std::shared_ptr<const std::vector<std::string>> importations;
            ~RendreImportations() { portee->importations = importations; }
        } rendre{portee, portee->importations};
        portee->importations = u.importations;
        if (!voisines.empty()) {
            auto enveloppe = std::make_shared<FonctionUtilisateur>();
            enveloppe->nom = "<script>";
            enveloppe->fichier = fichier;
            for (const auto& kv : voisines) enveloppe->voisines[kv.first] = kv.second;
            enveloppe->groupesPossedes.push_back(groupe);
            portee->fonction = enveloppe;
        }
        // Meme raison que dans executerTexte : au plus haut niveau, un
        // « return » arrete le script sans remonter plus loin.
        try {
            executerBloc(u.script);
        } catch (RetourFonction&) {
            if (profondeur() > 1) throw;
        } catch (ErreurMatlab& e) {
            e.traverser(cadres.back());
            throw;
        }
    } else if (!u.fonctions.empty() && !texte) {
        // Un TEXTE est une section de script : s'il n'y reste que les
        // fonctions locales, il n'y a rien à exécuter.
        std::vector<Valeur> args = arguments;
        u.fonctions[0]->principale = true;
        appelerUtilisateur(u.fonctions[0], args, 0);
    }
}

// « return », « break » et « continue » remontent d'une instruction à celle
// qui la contient par une valeur rendue. Une exception C++ coûtait une
// dizaine de microsecondes : plus que tout le reste de l'appel d'une petite
// fonction qui finit par « return ». L'exception reste ce qu'on lève à la
// frontière, vers ceux qui exécutent un bloc sans connaître ces valeurs —
// un eval, un travailleur — et les boucles la rattrapent encore.
void Interpreteur::leverFlux(Flux flux) {
    switch (flux) {
        case Flux::Suite: return;
        case Flux::Rupture: throw RuptureBoucle{};
        case Flux::Continuer: throw ContinuerBoucle{};
        case Flux::Retour: throw RetourFonction{};
    }
}

void Interpreteur::executerBloc(const NoeudPtr& b) { leverFlux(suivreBloc(b)); }

void Interpreteur::executerInstruction(const NoeudPtr& n) { leverFlux(suivreInstruction(n)); }

Interpreteur::Flux Interpreteur::suivreBloc(const NoeudPtr& b) {
    if (!b) return Flux::Suite;
    for (const auto& n : b->enfants) {
        const Flux flux = suivreInstruction(n);
        if (flux != Flux::Suite) return flux;
    }
    return Flux::Suite;
}

// Un tour de boucle. Rend vrai s'il faut en sortir ; FLUX dit alors par quoi.
bool Interpreteur::finitBoucle(const NoeudPtr& corps, Flux& flux) {
    try {
        flux = suivreBloc(corps);
    } catch (RuptureBoucle&) {
        flux = Flux::Rupture;
    } catch (ContinuerBoucle&) {
        flux = Flux::Continuer;
    }
    if (flux == Flux::Retour) return true;
    const bool sortir = flux == Flux::Rupture;
    flux = Flux::Suite;
    return sortir;
}

// Les noms des arguments qui sont de simples variables, vides pour une
// expression : « inputname » les rend, « display » s'en sert.
static std::vector<std::string> nomsDesVariables(const std::vector<NoeudPtr>& args) {
    std::vector<std::string> noms;
    for (const NoeudPtr& a : args)
        noms.push_back(a && a->type == TypeN::Ident ? a->texte : std::string());
    return noms;
}

// « [] or '' […] these operators attempt to delete elements » (page « Sliced
// Variables ») : « s(10) = '' » retire un caractère comme « s(10) = [] ».
static bool estSuppression(const NoeudPtr& valeur) {
    if (!valeur) return false;
    return (valeur->type == TypeN::Matrice && valeur->rangees.empty()) ||
           (valeur->type == TypeN::Litteral && valeur->texte.empty());
}

// « [s(2:3).champ] = deal(...) » : une cible par élément désigné, chacune
// avec ses indices en nombres, pour ne les évaluer qu'une fois. Au-delà de la
// fin, l'écriture agrandit le tableau. Vide si la cible n'est pas de cette
// forme, ou si la classe de l'objet décide elle-même (subsasgn).
std::vector<NoeudPtr> Interpreteur::ciblesChamp(const NoeudPtr& cible) {
    if (!cible || cible->type != TypeN::Acces || cible->acces.size() != 2 ||
        cible->acces[0].genre != '(' || cible->acces[1].genre != '.' ||
        cible->enfants[0]->type != TypeN::Ident)
        return {};
    const Valeur* p = trouverVariable(cible->enfants[0]->texte);
    if (p && !champParElement(*p)) return {};
    const auto& args = cible->acces[0].args;
    const std::vector<Valeur> idx = evaluerIndices(args, p, 0, (int)args.size());
    if (idx.empty()) return {};
    for (const Valeur& i : idx) {
        // Un indice qui n'en est pas un : l'écriture ordinaire le refuse.
        if (!i.estNumerique() && !i.estTexte() && i.classe != Classe::Logique) return {};
        // « s(:).champ » : autant que d'éléments, qu'il faut donc connaître.
        if (!p && i.estTexte() && i.versTexte() == ":") return {};
    }
    std::vector<std::vector<double>> rangs(idx.size());
    std::size_t total = 1;
    for (std::size_t d = 0; d < idx.size(); ++d) {
        const Valeur v = assurerDense(versDouble(idx[d]));
        if (idx[d].estTexte() && idx[d].versTexte() == ":") {
            // Le dernier indice parcourt les dimensions qui restent.
            std::size_t n = 1;
            for (std::size_t k = d; k < p->dims.size(); ++k) {
                n *= (std::size_t)p->dims[k];
                if (d + 1 < idx.size()) break;
            }
            for (std::size_t k = 1; k <= n; ++k) rangs[d].push_back((double)k);
        } else if (idx[d].classe == Classe::Logique) {
            for (std::size_t k = 0; k < v.nelem(); ++k)
                if (v.re[k] != 0) rangs[d].push_back((double)k + 1);
        } else {
            for (std::size_t k = 0; k < v.nelem(); ++k) rangs[d].push_back(v.re[k]);
        }
        total *= rangs[d].size();
    }
    std::vector<NoeudPtr> cibles;
    for (std::size_t k = 0; k < total; ++k) {
        auto une = std::make_shared<Noeud>(*cible);
        une->acces[0].args.clear();
        std::size_t reste = k;
        for (const auto& r : rangs) {
            auto rang = Noeud::creer(TypeN::Nombre);
            rang->nombre = r[reste % r.size()];
            reste /= r.size();
            une->acces[0].args.push_back(rang);
        }
        cibles.push_back(une);
    }
    return cibles;
}

// Vrai si tous les noms que N mentionne passent ADMIS.
static bool tousLesNoms(const NoeudPtr& racine,
                        const std::function<bool(const std::string&)>& admis) {
    auto passe = [&](const NoeudPtr& e) { return tousLesNoms(e, admis); };
    auto tous = [&](const std::vector<NoeudPtr>& liste) {
        return std::all_of(liste.begin(), liste.end(), passe);
    };
    // le premier enfant en boucle : une longue somme penche toute de ce côté
    for (const Noeud* n = racine.get(); n;
         n = n->enfants.empty() ? nullptr : n->enfants[0].get()) {
        if (n->type == TypeN::Anonyme || n->type == TypeN::PoigneeNom) return false;
        if (n->type == TypeN::Ident && !admis(n->texte)) return false;
        if (n->enfants.size() > 1 &&
            !std::all_of(n->enfants.begin() + 1, n->enfants.end(), passe))
            return false;
        if (!std::all_of(n->rangees.begin(), n->rangees.end(), tous)) return false;
        for (const ElementAcces& e : n->acces)
            if (!tous(e.args)) return false;
    }
    return true;
}

// Vrai si « v... » dans un indice peut appeler du code : une poignée de
// fonction, un objet, ou ce qui en contient.
static bool peutAppeler(const Valeur& v) {
    if (v.classe == Classe::Fonction || v.classe == Classe::Objet) return true;
    if (v.classe == Classe::Cellule)
        return std::any_of(v.cellules.begin(), v.cellules.end(), peutAppeler);
    if (v.estStructure() && v.st)
        for (const auto& champ : v.st->champs)
            if (std::any_of(champ.second.begin(), champ.second.end(), peutAppeler)) return true;
    return false;
}

// Les fonctions qu'un indice peut appeler deux fois sans que rien ne le voie.
static bool sansEffet(const std::string& nom) {
    static const std::set<std::string> PURES{
        "numel", "length", "size",  "height", "width", "ndims", "min",   "max",    "sum",
        "abs",   "floor",  "ceil",  "round",  "fix",   "mod",   "rem",   "double", "find",
        "any",   "all",    "nnz",   "isempty", "true", "false", "colon", "int32",  "sub2ind",
        "not",   "strcmp", "strcmpi"};
    return PURES.count(nom) > 0;
}

// Écrit R, à partir de PRIS, dans CIBLES, les éléments d'une même variable :
// elle n'est lue et rangée qu'une fois.
void Interpreteur::affecterElements(const std::vector<NoeudPtr>& cibles,
                                    const std::vector<Valeur>& r, std::size_t& pris) {
    const std::string& nom = cibles.front()->enfants[0]->texte;
    const Valeur* p = trouverVariable(nom);
    Valeur courante = p ? *p : Valeur::vide();
    for (const NoeudPtr& une : cibles)
        courante = affecterIndex(std::move(courante), une->acces, 0, r[pris++], false);
    ecrireVariable(nom, std::move(courante));
}

// Vrai si « p(k).champ = v » s'écrit élément par élément : une structure, un
// objet graphique, ou un objet dont la classe n'a pas de subsasgn.
bool Interpreteur::champParElement(const Valeur& p) {
    if (!p.estStructure()) return false;
    if (p.classe != Classe::Objet || estPoigneeGraphique(p)) return true;
    auto def = classeDe(p);
    return def && (!def->aMethode("subsasgn") || dansMethodeDe(p.nomObjet));
}

// Positions désignées par une cible « c{...} », ou « s.champ » quand S a
// plusieurs éléments. Rend une liste vide si la cible ne consomme qu'une
// sortie — c'est le cas ordinaire — ou, AUCUNE devenant vrai, si elle n'en
// désigne aucune : « [varargout{1:nargout}] = f() » appelé sans sortie.
std::vector<std::size_t> Interpreteur::ciblesCellule(const NoeudPtr& cible, bool* aucune) {
    std::vector<std::size_t> vide;
    if (!cible || cible->type != TypeN::Acces || cible->acces.size() != 1) return vide;
    const NoeudPtr& base = cible->enfants[0];
    if (base->type != TypeN::Ident) return vide;
    const Valeur* p = trouverVariable(base->texte);
    if (cible->acces[0].genre == '.') {
        if (!p) return vide;
        // « [s.champ] = deal(...) » : autant de sorties que d'éléments du
        // tableau de structures.
        if (p->nelem() <= 1 || !champParElement(*p)) return vide;
        std::vector<std::size_t> toutes;
        for (std::size_t k = 1; k <= p->nelem(); ++k) toutes.push_back(k);
        return toutes;
    }
    if (cible->acces[0].genre != '{') return vide;
    // La cellule peut ne pas exister encore : « [varargout{1:nargout}] = f() »
    // la cree. Seul « c{:} » a besoin qu'elle existe, puisque le nombre de
    // cibles vient alors de sa taille.
    if (p && p->classe != Classe::Cellule) return vide;
    const auto& args = cible->acces[0].args;
    if (args.size() != 1) return vide;
    std::vector<std::size_t> positions;
    if (args[0] && args[0]->type == TypeN::DeuxPointsSeul) {
        if (!p) return vide;
        for (std::size_t k = 1; k <= p->nelem(); ++k) positions.push_back(k);
    } else {
        // L'indice est évalué hors du contexte d'indexation : un « end »
        // ne s'y résout pas. Dans ce cas on retombe sur une cible simple,
        // ce qui est le comportement d'avant.
        Valeur idx;
        try {
            idx = evaluer(args[0]);
        } catch (...) {
            return vide;
        }
        if (idx.classe == Classe::Logique) {
            for (std::size_t k = 0; k < idx.nelem(); ++k)
                if (idx.re[k] != 0) positions.push_back(k + 1);
        } else {
            for (std::size_t k = 0; k < idx.nelem(); ++k)
                positions.push_back((std::size_t)idx.re[k]);
        }
    }
    if (positions.empty() && aucune) *aucune = true;
    if (positions.size() <= 1) return vide;
    return positions;
}

// Les deux écritures les plus fréquentes d'une boucle, « x(i) = v » et
// « s.champ(i) = v », faites dans la variable même. Le chemin général
// recopie la variable avant d'y écrire : juste, mais une boucle qui
// remplit un tableau de n cases faisait n copies de n cases.
//
// Les indices sont évalués d'abord, la variable en place — un « end » s'y
// résout, et un indice qui lit la variable la lit intacte. On la cherche
// ensuite à nouveau : l'évaluation a pu la changer, ou l'effacer. Quand le
// cas n'est pas de ceux qu'on sait écrire sur place, l'écriture se fait
// sur une copie avec les indices déjà évalués, comme le chemin général —
// sans les évaluer deux fois. Rend faux quand rien n'a été fait.
bool Interpreteur::affecterEnPlace(const NoeudPtr& cible, const Valeur& v) {
    // « x(2) = missing » se convertit d'abord : le chemin général s'en charge.
    if (estMissing(v)) return false;
    const auto& acces = cible->acces;
    const std::string& nom = cible->enfants[0]->texte;
    auto ordinaire = [](const Valeur* x) {
        return x && x->classe != Classe::Objet && x->classe != Classe::Fonction &&
               x->classe != Classe::Structure && !x->estCreux();
    };
    if (acces.size() == 1 && (acces[0].genre == '(' || acces[0].genre == '{') &&
        !acces[0].args.empty() && !acces[0].nomValeur) {
        const Valeur* trouve = trouverVariable(nom);
        const ElementAcces& e = acces[0];
        // une matrice creuse s'écrit sur place aussi (ecrireCreux)
        auto accepte = [&](const Valeur* x) {
            return ordinaire(x) || (x && x->estCreux() && e.genre == '(');
        };
        if (!accepte(trouve)) return false;
        auto idx = evaluerIndices(e.args, trouve, 0, (int)e.args.size());
        Valeur* place = const_cast<Valeur*>(trouverVariable(nom));
        if (!accepte(place)) {
            Valeur depart = place ? *place
                                  : (e.genre == '{' ? Valeur::celluleDims({0, 0}) : Valeur::vide());
            ecrireVariable(nom, affecterIndex(std::move(depart), acces, 0, v, false));
            return true;
        }
        if (place->estCreux() ? ecrireCreux(*place, idx, v)
                              : ecrireIndexEnPlace(*place, idx, v, e.genre))
            return true;
        Valeur copie = *place;
        ecrireVariable(nom, ecrireIndex(std::move(copie), idx, v, e.genre));
        return true;
    }
    if (acces.size() == 2 && acces[0].genre == '.' && acces[1].genre == '(' &&
        !acces[1].args.empty()) {
        const Valeur* trouve = trouverVariable(nom);
        if (!trouve || trouve->classe != Classe::Structure || !trouve->st ||
            trouve->nelem() != 1 || trouve->poigneeObjet)
            return false;
        const std::string& champ = acces[0].nom;
        auto it = trouve->st->champs.find(champ);
        if (it == trouve->st->champs.end() || it->second.size() != 1 ||
            !ordinaire(&it->second[0]))
            return false;
        // La garde tient les champs en vie le temps d'évaluer les indices :
        // une écriture dans la structure pendant ce temps la détache.
        std::shared_ptr<ChampsStructure> garde = trouve->st;
        auto idx = evaluerIndices(acces[1].args, &it->second[0], 0,
                                  (int)acces[1].args.size());
        garde.reset();
        Valeur* place = const_cast<Valeur*>(trouverVariable(nom));
        if (!place || place->classe != Classe::Structure || !place->st ||
            place->nelem() != 1 || place->st->champs.find(champ) == place->st->champs.end() ||
            place->st->champs[champ].size() != 1) {
            // La variable a changé de nature pendant l'évaluation : le
            // chemin général, sur ce qu'elle est devenue.
            Valeur depart = place ? *place : Valeur::structureVide();
            Valeur ancienne = depart.estStructure() && depart.aChamp(champ) && depart.nelem() == 1
                                  ? depart.champ(champ, 0)
                                  : Valeur::vide();
            depart.poserChamp(champ, ecrireIndex(std::move(ancienne), idx, v, '('), 0);
            ecrireVariable(nom, std::move(depart));
            return true;
        }
        place->detacherStructure();
        Valeur& valeurChamp = place->st->champs[champ][0];
        if (ordinaire(&valeurChamp) && ecrireIndexEnPlace(valeurChamp, idx, v, '(')) return true;
        Valeur copie = valeurChamp;
        place->poserChamp(champ, ecrireIndex(std::move(copie), idx, v, '('), 0);
        return true;
    }
    if (acces.size() < 2) return false;
    // Les indices seront évalués une seconde fois si l'écriture sur place
    // renonce : seulement ceux dont l'évaluation ne fait rien d'autre.
    for (const ElementAcces& e : acces) {
        if (e.genre == '?' || e.nomValeur) return false;
        if (e.genre != '.' && e.args.empty()) return false;
        for (const NoeudPtr& a : e.args)
            if (!indiceSansEffet(a)) return false;
    }
    Valeur* place = const_cast<Valeur*>(trouverVariable(nom));
    return place && affecterAuFond(*place, acces, v);
}

// Une expression d'indice faite de nombres, de variables ordinaires, de
// « end », de « : » et d'opérateurs : l'évaluer deux fois ne se voit pas.
bool Interpreteur::indiceSansEffet(const NoeudPtr& n) {
    if (!n) return false;
    switch (n->type) {
        case TypeN::Nombre:
        case TypeN::FinIndice:
        case TypeN::DeuxPointsSeul:
            return true;
        case TypeN::Ident: {
            const Valeur* p = trouverVariable(n->texte);
            return p && p->classe != Classe::Objet && p->classe != Classe::Fonction;
        }
        case TypeN::OpBinaire:
        case TypeN::OpUnaire:
        case TypeN::Plage:
            for (const NoeudPtr& e : n->enfants)
                if (!indiceSansEffet(e)) return false;
            return true;
        default:
            return false;
    }
}

void Interpreteur::affecter(const NoeudPtr& cible, const Valeur& v) {
    if (cible->type == TypeN::Ident) {
        if (cible->texte == "~") return;
        ecrireVariable(cible->texte, v);
        return;
    }
    if (cible->type != TypeN::Acces)
        erreur("MATLAB:invalidAssignment", "Invalid assignment target.");
    const NoeudPtr& base = cible->enfants[0];
    if (base->type != TypeN::Ident)
        erreur("MATLAB:invalidAssignment",
               "Left side of an assignment must be a variable.");
    const std::string& nom = base->texte;
    if (affecterEnPlace(cible, v)) return;
    Valeur courante;
    const Valeur* p = trouverVariable(nom);
    if (p) courante = *p;
    else if (!cible->acces.empty() && (cible->acces[0].genre == '.' ||
                                       cible->acces[0].genre == '?'))
        courante = Valeur::structureVide();
    else if (!cible->acces.empty() && cible->acces[0].genre == '{')
        courante = Valeur::celluleDims({0, 0});
    else
        courante = Valeur::vide();
    // « m(3) = missing » crée un tableau de valeurs manquantes.
    if (!p && estMissing(v) && cible->acces.size() == 1 && cible->acces[0].genre == '(') {
        courante = v;
        courante.dims = {0, 0};
    }
    // « courante » est notre copie de travail : on la déplace ensuite de
    // proche en proche plutôt que de recopier le tableau à chaque étape.
    if (courante.classe == Classe::Objet && !cible->acces.empty()) {
        if (estCarte(courante) && cible->acces.size() == 1 && cible->acces[0].genre == '(') {
            auto args = evaluerListe(cible->acces[0].args);
            if (args.size() != 1)
                erreur("MATLAB:Map:invalidKeyType",
                       "Specify a single key when writing to a Map.");
            ecrireCarte(courante, args[0], v);
            return;
        }
        auto def = classeDe(courante);
        if (def && def->aMethode("subsasgn") && !dansMethodeDe(courante.nomObjet)) {
            Valeur s = substruct(cible->acces, 0, &courante);
            const bool manque = ecritManquant(courante, cible->acces, 0, v);
            auto r = appelerMethode(courante, "subsasgn",
                                    {s, manque ? manquantComme(v, courante) : v}, 1);
            if (!r.empty()) {
                Valeur o = r[0];
                o.classe = Classe::Objet;
                o.nomObjet = courante.nomObjet;
                o.poigneeObjet = courante.poigneeObjet;
                ecrireVariable(nom, std::move(o));
            }
            return;
        }
        if (cible->acces.size() == 1 &&
            (cible->acces[0].genre == '.' || cible->acces[0].genre == '?')) {
            std::string champ = cible->acces[0].nom;
            if (cible->acces[0].genre == '?') {
                auto args = evaluerListe(cible->acces[0].args);
                if (!args.empty()) champ = args[0].versTexte();
            }
            ecrireVariable(nom, ecrireProprieteObjet(std::move(courante), champ, v));
            return;
        }
    }
    Valeur nouvelle = affecterIndex(std::move(courante), cible->acces, 0, v, false);
    ecrireVariable(nom, std::move(nouvelle));
}

// Un tableau trop grand pour la mémoire — « x = 1:1e18 », « zeros(1e10) » —
// levait std::bad_alloc, qu'aucun try/catch du langage n'attrapait : la
// console s'arrêtait sur « Erreur interne », l'espace de travail perdu.
// C'est une erreur comme une autre, que MATLAB lève et laisse attraper.
// La demande n'a pas eu lieu : la mémoire n'est pas épuisée pour autant.
// --- arrêts du débogueur --------------------------------------------------

void Interpreteur::arreterIci() {
    if (!crochetArret || debogueur.enPause) return;
    struct Pause {
        Debogueur& d;
        explicit Pause(Debogueur& cible) : d(cible) { d.enPause = true; }
        ~Pause() { d.enPause = false; }
    };
    debogueur.fichierCourant = fichierExecute();
    debogueur.ligneCourante = cadres.empty() ? 0 : cadres.back().ligne;
    debogueur.reprise = false;
    {
        Pause pause(debogueur);
        crochetArret(*this, debogueur.fichierCourant, debogueur.ligneCourante);
    }
    if (debogueur.action == ActionDebogueur::Quitter) {
        debogueur.action = ActionDebogueur::Continuer;
        throw InterruptionUtilisateur{true};
    }
}

void Interpreteur::arreterChezAppelantDe(const std::string& nom) {
    std::size_t p = piles_.size(), c = cadres.size();
    while (p > 0 && piles_[p - 1]->nomFonction != nom) --p;
    while (c > 0 && cadres[c - 1].nom != nom) --c;
    if (p < 2 || c < 2) {
        arreterIci();
        return;
    }
    // La portée de l'appelant se rempile telle quelle, sans copie : ce que
    // l'on change à l'invite reste changé quand le test reprend.
    GardePortee portee(*this, piles_[p - 2]);
    const CadreErreur appelant = cadres[c - 2];
    GardeCadre cadre(*this, appelant.nom, appelant.fichier);
    cadres.back() = appelant;
    arreterIci();
}

bool Interpreteur::arretDemande(int ligne) {
    const int hauteur = (int)cadres.size();
    if (debogueur.finitPas(hauteur)) return true;
    if (debogueur.passePoints(hauteur)) return false;
    std::string nom;
    for (std::size_t k = 0; k < debogueur.points.size(); ++k) {
        if (debogueur.points[k].ligne != ligne) continue;
        if (nom.empty()) nom = fs::path(fichierExecute()).stem().string();
        if (debogueur.points[k].fichier != nom) continue;
        const std::string texte = debogueur.points[k].condition;
        if (texte.empty()) return true;
        // La condition se lit dans l'espace de travail de la ligne, sans
        // qu'un point d'arrêt l'interrompe. Une condition fautive arrête, et
        // dit pourquoi : la page ne prévoit pas le cas.
        struct SansArret {
            Debogueur& d;
            explicit SansArret(Debogueur& cible) : d(cible) { d.enPause = true; }
            ~SansArret() { d.enPause = false; }
        } sansArret(debogueur);
        try {
            const UniteCompilee u = compiler(texte, "<condition>");
            if (!u.script || u.script->enfants.size() != 1 ||
                u.script->enfants[0]->type != TypeN::Expression)
                erreur("MATLAB:dbstop:InvalidInput", "'" + texte + "' is not an expression.");
            if (evaluer(u.script->enfants[0]->enfants[0]).vrai()) return true;
        } catch (const ErreurMatlab& e) {
            erreurSortie() << "Error in the condition of the breakpoint at line " << ligne
                           << " of " << nom << ": " << e.message << "\n";
            return true;
        }
    }
    return false;
}

// Une erreur vient de naître. « dbstop if error » : « Run-time error that
// occurs outside a try/catch block » ; « if caught error » : « within the try
// portion of a try/catch block ».
void Interpreteur::surveillerErreur(ErreurMatlab& e) {
    if (e.vue || debogueur.enPause || !crochetArret) return;
    e.vue = true;
    if (cadres.empty()) return;   // tapée à l'invite : il n'y a rien à inspecter
    const ArretSi& si = essaisEnCours > 0 ? debogueur.erreursAttrapees : debogueur.erreurs;
    // Une assertion ou une hypothèse qui arrête le test n'est pas une erreur.
    const bool duTest = debogueur.essaisTest >= 0 && essaisEnCours <= debogueur.essaisTest &&
                        e.identifiant.rfind("MatLibre:unittest:", 0) != 0;
    if (!duTest && !si.vise(e.identifiant)) return;
    ErreurMatlab ici = e;   // le message et la ligne, comme si rien ne l'attrapait
    ici.traverser(cadres.back());
    erreurSortie() << rapportErreur(ici);
    if (duTest)
        sortie() << "Test execution paused due to failure. To terminate the test run, use "
                    "dbquit. To continue, use dbcont.\n";
    arreterIci();
}

void Interpreteur::avertir(const std::string& message, const std::string& id) {
    noterAvertissement(message, id);
    if (!avertissementsActifs || avertissementsEteints.count(id)) return;
    erreurSortie() << "Warning: " << pourEcran(message) << "\n";
    if (debogueur.avertissements.vise(id) && !cadres.empty()) arreterIci();
}

Interpreteur::Flux Interpreteur::suivreInstruction(const NoeudPtr& n) {
    if (!debogueur.surveilleErreurs()) return suivreInstructionNue(n);
    try {
        return suivreInstructionNue(n);
    } catch (ErreurMatlab& e) {
        surveillerErreur(e);
        throw;
    }
}

Interpreteur::Flux Interpreteur::suivreInstructionNue(const NoeudPtr& n) {
    try {
        const Flux flux = executerInstructionBrute(n);
        executerNettoyages();   // « clear c », « c = [] »
        leverArretReporte();
        return flux;
    } catch (const std::bad_alloc&) {
        erreur("MATLAB:nomem", "Out of memory. The requested array is too large.");
    } catch (const std::length_error&) {
        erreur("MATLAB:nomem", "Out of memory. The requested array is too large.");
    }
}

// Le fichier du code en cours, vide pour le texte d'un « eval ». Le corps d'un
// parfor tourne sur un travailleur hors de toute fonction.
std::string Interpreteur::fichierDuCode() const {
    if (cadres.size() != cadresDuTexte_) return fichierExecute();
    return niveauExecution_ == 0 ? profil.fichierDuCorps : std::string();
}

// La couverture : une instruction, ou un « elseif », un « case », un « catch »
// à l'intérieur de la sienne.
void Interpreteur::couvrirUnite(const Noeud& n) {
    if (profil.couverture && n.unite) profil.compterInstruction(fichierDuCode(), n.unite);
}

Interpreteur::Flux Interpreteur::executerInstructionBrute(const NoeudPtr& n) {
    if (!n) return Flux::Suite;
    // Ctrl-C : un test de booléen atomique par instruction. C'est ce qui
    // permet de sortir d'une boucle qui ne finit pas, et de couper
    // l'affichage d'un tableau énorme.
    verifierInterruption();
    leverArretReporte();
    // Ou l'on en est : une ecriture d'entier, pour que le message d'erreur
    // puisse nommer la ligne.
    const bool duFichier = cadres.size() != cadresDuTexte_ && n->ligne > 0;
    if (duFichier) cadres.back().ligne = n->ligne;
    // Profileur et débogueur : deux tests de booléen quand ils sont éteints.
    if (profil.actif) {
        if (duFichier) profil.compterLigne(fichierExecute(), n->ligne);
        couvrirUnite(*n);
    }
    if ((debogueur.actif || debogueur.action != ActionDebogueur::Continuer) &&
        crochetArret && duFichier && !debogueur.enPause && arretDemande(n->ligne))
        arreterIci();
    switch (n->type) {
        case TypeN::Rien:
            return Flux::Suite;
        case TypeN::Bloc:
            // Un bloc marqué « spmd » part sur tous les travailleurs ; les
            // variables qu'il écrit reviennent en Composite.
            if (n->texte == "spmd" && executerSpmd(*this, n)) return Flux::Suite;
            return suivreBloc(n);
        case TypeN::Expression: {
            const NoeudPtr& e = n->enfants[0];
            // Un appel de fonction sans sortie ne pose pas « ans ».
            std::vector<Valeur> r = evaluerMulti(e, 0);
            if (!r.empty()) {
                bool estVariable = (e->type == TypeN::Ident) && existeVariable(e->texte);
                if (!estVariable) ecrireVariable("ans", r[0]);
                if (n->afficher)
                    afficherResultat(*this, estVariable ? e->texte : "ans", r[0]);
            }
            return Flux::Suite;
        }
        case TypeN::Affectation: {
            // « x(2) = [] » supprime des éléments ; « s.champ = [] » et
            // « c{2} = [] » posent simplement une valeur vide.
            bool suppression = estSuppression(n->enfants[0]) &&
                               n->cibles.size() == 1 &&
                               n->cibles[0]->type == TypeN::Acces &&
                               !n->cibles[0]->acces.empty() &&
                               n->cibles[0]->acces.back().genre == '(';
            // « [c{:}] = deal(...) » n'a qu'une cible écrite, mais elle en
            // désigne plusieurs : ce cas passe par le chemin général.
            bool sansCible = false;
            // Entre crochets, « [s(2:3).champ] = deal(...) » se développe en une
            // cible par élément.
            std::vector<std::vector<NoeudPtr>> parElement(n->cibles.size());
            bool eclatees = false;
            if (n->drapeau && !suppression) {
                // « [n, s(n).a] = f() » : N n'existe qu'à son tour. « [p.n,
                // s(p.n).a] = f() » : P existe peut-être, mais pas encore P.N ;
                // la cible compte alors pour une et se lit à son tour.
                std::set<std::string> aVenir, touchees;
                for (std::size_t k = 0; k < n->cibles.size(); ++k) {
                    const NoeudPtr& c = n->cibles[k];
                    auto sans = [&](const std::set<std::string>& noms) {
                        return std::all_of(c->acces[0].args.begin(), c->acces[0].args.end(),
                                           [&](const NoeudPtr& a) {
                                               return tousLesNoms(a, [&](const std::string& nom) {
                                                   return !noms.count(nom);
                                               });
                                           });
                    };
                    if (c->type == TypeN::Acces && !c->acces.empty() && sans(aVenir)) {
                        if (sans(touchees)) {
                            parElement[k] = ciblesChamp(c);
                        } else {
                            try {
                                parElement[k] = ciblesChamp(c);
                            } catch (const ErreurMatlab&) {
                                parElement[k].clear();
                            }
                        }
                    }
                    eclatees = eclatees || !parElement[k].empty();
                    const NoeudPtr& base = c->type == TypeN::Ident     ? c
                                           : c->type == TypeN::Acces ? c->enfants[0]
                                                                       : c;
                    if (base->type != TypeN::Ident) continue;
                    touchees.insert(base->texte);
                    if (!existeVariable(base->texte)) aVenir.insert(base->texte);
                }
            }
            bool cibleEclatee = n->cibles.size() == 1 && !suppression && !eclatees &&
                                (!ciblesCellule(n->cibles[0], &sansCible).empty() || sansCible);
            if (n->cibles.size() == 1 && !cibleEclatee && !eclatees) {
                Valeur v;
                if (suppression && n->cibles[0]->type == TypeN::Acces) {
                    const NoeudPtr& cible = n->cibles[0];
                    const std::string& nom = cible->enfants[0]->texte;
                    Valeur courante = lireVariable(nom);
                    Valeur nouvelle = affecterIndex(std::move(courante), cible->acces, 0,
                                                    Valeur::vide(), true);
                    ecrireVariable(nom, std::move(nouvelle));
                    if (n->afficher) afficherResultat(*this, nom, lireVariable(nom));
                    return Flux::Suite;
                }
                double reel = 0;
                bool logique = false;
                const NoeudPtr& cible = n->cibles[0];
                const NoeudPtr& source = n->enfants[0];
                const bool simple = (source->direct || source->type == TypeN::Nombre) &&
                                    reelDirect(*source, reel, logique) && !logique;
                if (simple && cible->type == TypeN::Ident && cible->texte != "~") {
                    ecrireReel(cible->texte, reel);
                } else if (simple && cible->direct && cible->type == TypeN::Acces &&
                           ecrireElementReel(*cible, reel)) {
                    // écrit dans la case même
                } else {
                    v = simple ? Valeur::scalaire(reel) : evaluer(source);
                    affecter(cible, v);
                }
                if (n->afficher) {
                    const NoeudPtr& c = n->cibles[0];
                    std::string nom = c->type == TypeN::Ident ? c->texte : c->enfants[0]->texte;
                    afficherResultat(*this, nom, lireVariable(nom));
                }
                return Flux::Suite;
            }
            // Une cible « c{...} » peut désigner plusieurs éléments : elle
            // consomme alors autant de sorties, ce qui rend possible le
            // « [c{:}] = deal(...) » de MATLAB.
            std::vector<std::vector<std::size_t>> multiples(n->cibles.size());
            std::vector<char> aucunes(n->cibles.size(), 0);
            std::size_t total = 0;
            bool aMultiple = false;
            for (std::size_t k = 0; k < n->cibles.size(); ++k) {
                if (!parElement[k].empty()) {
                    total += parElement[k].size();
                    aMultiple = true;
                    continue;
                }
                bool aucune = false;
                multiples[k] = ciblesCellule(n->cibles[k], &aucune);
                if (aucune) {
                    aucunes[k] = 1;
                    aMultiple = true;
                } else if (multiples[k].empty()) {
                    total += 1;
                } else {
                    total += multiples[k].size();
                    aMultiple = true;
                }
            }
            std::vector<Valeur> r = evaluerMulti(n->enfants[0], (int)total);
            if (r.size() < total)
                erreur("MATLAB:TooManyOutputs",
                       "Insufficient number of outputs from right hand side of equal "
                       "sign to satisfy assignment.");
            if (!aMultiple) {
                for (std::size_t k = 0; k < n->cibles.size(); ++k) affecter(n->cibles[k], r[k]);
            } else {
                std::size_t pris = 0;
                for (std::size_t k = 0; k < n->cibles.size(); ++k) {
                    if (!parElement[k].empty()) {
                        // Un indice relit ce que les cibles d'avant ont écrit,
                        // comme « x(end + 1) » ou « x(numel(x) + 1) », s'il
                        // n'appelle rien qui puisse avoir un effet : une
                        // fonction n'est appelée qu'une fois.
                        const auto& args = n->cibles[k]->acces[0].args;
                        auto relisible = [&](const std::string& nom) {
                            const Valeur* v = trouverVariable(nom);
                            return v ? !peutAppeler(*v) : sansEffet(nom) && natif(nom);
                        };
                        if (k > 0 && std::all_of(args.begin(), args.end(), [&](const NoeudPtr& a) {
                                return tousLesNoms(a, relisible);
                            })) {
                            auto relues = ciblesChamp(n->cibles[k]);
                            if (relues.size() == parElement[k].size())
                                parElement[k] = std::move(relues);
                        }
                        affecterElements(parElement[k], r, pris);
                        continue;
                    }
                    // Une variable seule, ou « ~ », n'a pas d'enfant.
                    if (multiples[k].empty() && !aucunes[k]) {
                        affecter(n->cibles[k], r[pris++]);
                        continue;
                    }
                    const std::string& nom = n->cibles[k]->enfants[0]->texte;
                    if (aucunes[k]) {
                        if (!existeVariable(nom)) ecrireVariable(nom, Valeur::celluleDims({0, 0}));
                        continue;
                    }
                    // « varargout » n'existe pas encore au moment ou on
                    // l'ecrit : la cellule se cree ici.
                    Valeur courante = existeVariable(nom) ? lireVariable(nom)
                                                          : Valeur::celluleLigne({});
                    if (n->cibles[k]->acces[0].genre == '.' &&
                        courante.classe == Classe::Objet) {
                        const std::string& champ = n->cibles[k]->acces[0].nom;
                        for (std::size_t position : multiples[k]) {
                            std::vector<Valeur> un{Valeur::scalaire((double)position)};
                            Valeur element = indexer(courante, un, '(');
                            element = ecrireProprieteObjet(std::move(element), champ, r[pris++]);
                            courante = ecrireIndex(std::move(courante), un, element, '(');
                        }
                    } else if (n->cibles[k]->acces[0].genre == '.') {
                        const std::string& champ = n->cibles[k]->acces[0].nom;
                        courante.detacherStructure();
                        auto trouve = courante.st->champs.find(champ);
                        if (trouve == courante.st->champs.end()) {
                            courante.st->ordre.push_back(champ);
                            courante.st->champs[champ] =
                                std::vector<Valeur>(courante.nelem(), Valeur::vide());
                            trouve = courante.st->champs.find(champ);
                        }
                        for (std::size_t position : multiples[k])
                            trouve->second[position - 1] = r[pris++];
                    } else {
                        for (std::size_t position : multiples[k]) {
                            std::vector<Valeur> un{Valeur::scalaire((double)position)};
                            courante = ecrireIndex(std::move(courante), un, r[pris++], '{');
                        }
                    }
                    ecrireVariable(nom, std::move(courante));
                }
            }
            if (n->afficher)
                for (const auto& c : n->cibles) {
                    if (c->type == TypeN::Ident && c->texte == "~") continue;
                    std::string nom = c->type == TypeN::Ident ? c->texte : c->enfants[0]->texte;
                    afficherResultat(*this, nom, lireVariable(nom));
                }
            return Flux::Suite;
        }
        case TypeN::Si: {
            // Les enfants alternent condition et bloc ; le dernier est le
            // bloc « else » quand le drapeau est levé.
            std::size_t nPaires = n->enfants.size() - (n->drapeau ? 1 : 0);
            for (std::size_t k = 0; k + 1 < nPaires; k += 2) {
                if (k > 0 && profil.actif) couvrirUnite(*n->enfants[k]);
                if (condition(n->enfants[k])) {
                    return suivreBloc(n->enfants[k + 1]);
                }
            }
            return n->drapeau ? suivreBloc(n->enfants.back()) : Flux::Suite;
        }
        case TypeN::TantQue: {
            Flux flux = Flux::Suite;
            while (condition(n->enfants[0])) {
                // « while true, end » : un corps vide n'exécute aucune
                // instruction, et Ctrl-C n'y trouvait rien à interrompre.
                verifierInterruption();
                if (finitBoucle(n->enfants[1], flux)) break;
            }
            return flux;
        }
        case TypeN::FaireJusqua: {
            Flux flux = Flux::Suite;
            do {
                verifierInterruption();
                if (finitBoucle(n->enfants[0], flux)) break;
            } while (!condition(n->enfants[1]));
            return flux;
        }
        case TypeN::Pour: {
            // « for k = 1:1e9 » ne doit rien allouer : MATLAB parcourt un
            // intervalle sans le construire, et c'est ce qui permet
            // d'ecrire une boucle d'un milliard de tours. Construire le
            // vecteur demanderait ici seize gigaoctets — et le programme
            // se faisait tuer par le systeme avant meme d'entrer dans la
            // boucle.
            // Sans aucun tour, la variable vaut [] : elle ne garde pas sa
            // valeur d'avant (« loop indices are initialized to empty double
            // even when the loop is not entered », MATLAB Answers 337980).
            // La plage parcourue ; ses opérandes, déjà évalués pour la voie
            // rapide, ne le sont pas une seconde fois.
            Valeur plage;
            bool plagePrete = false;
            Flux flux = Flux::Suite;
            if (!n->drapeau && n->enfants[0] && n->enfants[0]->type == TypeN::Plage &&
                n->cibles.size() == 1 && n->cibles[0]->type == TypeN::Ident) {
                Valeur d = evaluer(n->enfants[0]->enfants[0]);
                Valeur p = n->enfants[0]->enfants[1] ? evaluer(n->enfants[0]->enfants[1])
                                                     : Valeur::scalaire(1.0);
                Valeur f = evaluer(n->enfants[0]->enfants[2]);
                for (Valeur* borne : {&d, &p, &f})
                    if (borne->estCreux()) *borne = denseDepuisCreux(*borne);
                const bool scalairesReels =
                    d.estScalaire() && p.estScalaire() && f.estScalaire() &&
                    d.estNumerique() && p.estNumerique() && f.estNumerique() &&
                    !d.estComplexe() && !p.estComplexe() && !f.estComplexe();
                // Un opérande entier : la variable de boucle est de sa
                // classe (elle devenait double), exacte pour un int64.
                PlageEntiere entiere;
                if (scalairesReels && plageEntiere(d, p, f, entiere)) {
                    const std::string& nomBoucle = n->cibles[0]->texte;
                    if (entiere.nombre <= 0) ecrireVariable(nomBoucle, Valeur::vide());
                    for (Int128 j = 0; j < entiere.nombre; ++j) {
                        verifierInterruption();
                        ecrireVariable(nomBoucle,
                                       valeurEntiers64(entiere.classe, Dims{1, 1},
                                                       {entiere.debut + j * entiere.pas}));
                        if (finitBoucle(n->enfants[1], flux)) return flux;
                    }
                    return Flux::Suite;
                }
                if (scalairesReels) {
                    // Une plage single donne des singles, arrondis comme
                    // ceux de la plage construite.
                    const bool simple = d.classe == Classe::Simple ||
                                        p.classe == Classe::Simple || f.classe == Classe::Simple;
                    double a = d.re[0], pas = p.re[0], b = f.re[0];
                    // Le nombre de tours, calcule comme le fait MATLAB :
                    // une seule multiplication, pas une accumulation qui
                    // deriverait sur les flottants.
                    long long tours = 0;
                    if (pas != 0 && std::isfinite(a) && std::isfinite(pas) &&
                        std::isfinite(b))
                        tours = (long long)std::floor((b - a) / pas + 1e-10) + 1;
                    if (tours < 0) tours = 0;
                    const std::string& nomBoucle = n->cibles[0]->texte;
                    if (tours == 0) ecrireVariable(nomBoucle, Valeur::vide());
                    for (long long j = 0; j < tours; ++j) {
                        verifierInterruption();
                        if (!simple) {
                            ecrireReel(nomBoucle, a + (double)j * pas);
                            if (finitBoucle(n->enfants[1], flux)) return flux;
                            continue;
                        }
                        Valeur courant = Valeur::scalaire(a + (double)j * pas);
                        courant.re[0] = (double)(float)courant.re[0];
                        courant.classe = Classe::Simple;
                        ecrireVariable(nomBoucle, std::move(courant));
                        if (finitBoucle(n->enfants[1], flux)) return flux;
                    }
                    return Flux::Suite;
                }
                plage = construirePlage(d, p, f);
                plagePrete = true;
            }
            if (!plagePrete) plage = evaluer(n->enfants[0]);
            if (plage.estCreux()) plage = denseDepuisCreux(plage);
            std::size_t colonnes;
            int lignes;
            if (plage.classe == Classe::Cellule) {
                lignes = plage.nlignes();
                colonnes = (std::size_t)plage.ncolonnes();
            } else if (plage.estStructure()) {
                lignes = 1;
                colonnes = plage.nelem();
            } else {
                lignes = plage.nlignes();
                colonnes = (std::size_t)plage.ncolonnes();
            }
            if (plage.nelem() == 0) {
                if (!n->drapeau && plage.estNumerique())
                    affecter(n->cibles[0], Valeur::vide());
                return Flux::Suite;
            }
            // parfor : on tente le pool de travailleurs. Si le corps n'est
            // pas classable (variables ni en tranches ni réduites), on
            // retombe sur la boucle séquentielle, dont le résultat est le
            // même.
            std::optional<OuvrierSurPlace> surPlace;
            std::vector<Valeur> iterations;
            if (n->drapeau && n->cibles[0]->type == TypeN::Ident) {
                const PlanParfor plan = analyserParfor(n, n->cibles[0]->texte, *this);
                if (lignes == 1 && plage.classe != Classe::Cellule && !plage.estStructure()) {
                    iterations.reserve(colonnes);
                    for (std::size_t j = 0; j < colonnes; ++j)
                        iterations.push_back(extraireElement(plage, j));
                    if (executerParforParallele(*this, n, iterations, plan)) {
                        // La variable de boucle garde sa dernière valeur,
                        // comme après une boucle ordinaire.
                        ecrireVariable(n->cibles[0]->texte, iterations.back());
                        return Flux::Suite;
                    }
                }
                surPlace.emplace(*this, plan);
            }
            for (std::size_t j = 0; j < colonnes; ++j) {
                if (surPlace) surPlace->commencerTour();
                Valeur iteration;
                if (lignes == 1) {
                    iteration = extraireElement(plage, j);
                    if (plage.classe == Classe::Cellule) {
                        Valeur c = Valeur::celluleDims({1, 1});
                        c.cellules[0] = plage.cellules[j];
                        iteration = c;
                    }
                } else {
                    std::vector<Valeur> idx = {Valeur::texte(":"),
                                               Valeur::scalaire((double)j + 1)};
                    iteration = indexer(plage, idx, '(');
                }
                if (surPlace && iterations.size() == j) iterations.push_back(iteration);
                affecter(n->cibles[0], iteration);
                if (finitBoucle(n->enfants[1], flux)) break;
            }
            if (surPlace) surPlace->reussir(iterations);
            return flux;
        }
        case TypeN::Choix: {
            Valeur sujet = evaluer(n->enfants[0]);
            // enfants[0] est le sujet, puis alternent cas et bloc.
            std::size_t nPaires = n->enfants.size() - (n->drapeau ? 1 : 0);
            for (std::size_t k = 1; k + 1 < nPaires; k += 2) {
                if (profil.actif) couvrirUnite(*n->enfants[k]);
                Valeur cas = evaluer(n->enfants[k]);
                bool correspond = false;
                if (cas.classe == Classe::Cellule) {
                    for (const auto& c : cas.cellules)
                        if (comparerCas(sujet, c)) { correspond = true; break; }
                } else {
                    correspond = comparerCas(sujet, cas);
                }
                if (correspond) {
                    return suivreBloc(n->enfants[k + 1]);
                }
            }
            return n->drapeau ? suivreBloc(n->enfants.back()) : Flux::Suite;
        }
        case TypeN::Essayer: {
            if (n->drapeau) {  // unwind_protect
                Flux flux = Flux::Suite;
                try {
                    flux = suivreBloc(n->enfants[0]);
                } catch (...) {
                    const Flux fin = suivreBloc(n->enfants[1]);
                    if (fin != Flux::Suite) return fin;
                    throw;
                }
                const Flux fin = suivreBloc(n->enfants[1]);
                return fin != Flux::Suite ? fin : flux;
            }
            try {
                GardeEssai essai(essaisEnCours);
                return suivreBloc(n->enfants[0]);
            } catch (ErreurMatlab& e) {
                dernierIdentifiant = e.identifiant;
                dernierMessage = e.message;
                Valeur err = objetErreur(e);
                derniereErreur = err;
                // Ce que l'erreur a laissé derrière elle se détruit avant que
                // le « catch » ne commence.
                executerNettoyages();
                leverArretReporte();
                if (profil.actif) couvrirUnite(*n->enfants[1]);
                if (!n->texte.empty()) ecrireVariable(n->texte, err);
                return suivreBloc(n->enfants[1]);
            }
        }
        case TypeN::Rupture: return Flux::Rupture;
        case TypeN::Continuer: return Flux::Continuer;
        case TypeN::Retour: return Flux::Retour;
        case TypeN::Global: {
            for (std::size_t k = 0; k < n->noms.size(); ++k) {
                const std::string& nom = n->noms[k];
                portee().globales.insert(nom);
                if (!globales.count(nom)) {
                    globales[nom] = n->enfants[k] ? evaluer(n->enfants[k]) : Valeur::vide();
                }
            }
            return Flux::Suite;
        }
        case TypeN::Persistant: {
            // La case d'une variable persistante porte le nom de sa fonction
            // et, pour une sous-fonction, celui de son fichier : deux
            // fichiers peuvent avoir chacun leur sous-fonction « registre »,
            // qui ne partagent rien, et « clear f » vide aussi les
            // sous-fonctions de f.m.
            std::string proprietaire = portee().nomFonction;
            if (portee().fonction && !portee().fonction->fichier.empty()) {
                std::string fichier = fs::path(portee().fonction->fichier).stem().string();
                if (!fichier.empty() && fichier != proprietaire)
                    proprietaire = fichier + ">" + proprietaire;
            }
            for (std::size_t k = 0; k < n->noms.size(); ++k) {
                std::string cle = proprietaire + "::" + n->noms[k];
                portee().liensPersistants[n->noms[k]] = cle;
                if (!persistantes.count(cle))
                    persistantes[cle] = n->enfants[k] ? evaluer(n->enfants[k]) : Valeur::vide();
            }
            return Flux::Suite;
        }
        case TypeN::Commande: {
            // « a -b » où a est une variable : une opération, non un appel.
            if (!n->enfants.empty() && trouverVariable(n->texte)) {
                executerInstructionBrute(n->enfants[0]);
                return Flux::Suite;
            }
            std::vector<Valeur> args;
            for (const auto& a : n->noms) args.push_back(Valeur::texte(a));
            const std::string complet = nomImporte(n->texte);
            std::vector<Valeur> r = appeler(complet.empty() ? n->texte : complet, args, 0);
            if (!r.empty()) {
                ecrireVariable("ans", r[0]);
                if (n->afficher) afficherResultat(*this, "ans", r[0]);
            }
            return Flux::Suite;
        }
        default: {
            Valeur v = evaluer(n);
            (void)v;
            return Flux::Suite;
        }
    }
}

// ------------------------------------------------------------- évaluation

// Ce qu'une expression rend, quand elle doit rendre quelque chose.
static Valeur premiereSortie(std::vector<Valeur> r) {
    if (r.empty())
        erreur("MATLAB:emptyOutput",
               "Too many output arguments: the expression produced no value.");
    return std::move(r[0]);
}

// « "a" | "b" » n'est pas un calcul logique : c'est le motif qui trouve l'un
// ou l'autre. Il suffit que l'un des deux soit une string.
static bool motifDeTextes(const std::string& op, const Valeur& a, const Valeur& b) {
    return op == "|" && (a.estChaine() || b.estChaine()) && (a.estChaine() || a.estTexte()) &&
           (b.estChaine() || b.estTexte());
}

Valeur Interpreteur::evaluer(const NoeudPtr& n) {
    // Chemin court pour les nœuds les plus fréquents : on évite d'allouer
    // le vecteur de sorties que réclame « evaluerMulti ». Dans une boucle
    // serrée, c'est l'essentiel du coût.
    switch (n->type) {
        case TypeN::Nombre:
            if (n->constante) return *n->constante;
            if (n->imaginaire) return Valeur::complexe(0.0, n->nombre);
            return Valeur::scalaire(n->nombre);
        case TypeN::Litteral: return Valeur::texte(n->texte);
        case TypeN::LitteralChaine: return Valeur::chaine(n->texte);
        case TypeN::Ident: {
            const Valeur* v = trouverVariable(n->texte);
            if (v) return *v;
            break;
        }
        // Les opérandes ne s'évaluent qu'une fois. Quand l'un d'eux était
        // un objet, on retombait sur evaluerMulti, qui les évaluait de
        // nouveau : « f() + objet » appelait f deux fois — deux tirages au
        // hasard, deux affichages, un objet handle modifié deux fois.
        case TypeN::OpBinaire: {
            const std::string& op = n->texte;
            if (n->direct) {
                double r = 0;
                bool logique = false;
                if (reelDirect(*n, r, logique))
                    return logique ? Valeur::booleen(r != 0) : Valeur::scalaire(r);
            }
            if (n->estLogiqueCourt()) return Valeur::booleen(condition(n));
            if (n->chaine > CHAINE_LONGUE) return evaluerChaine(n);
            Valeur a = evaluer(n->enfants[0]);
            Valeur b = evaluer(n->enfants[1]);
            if (a.classe != Classe::Objet && b.classe != Classe::Objet && !motifDeTextes(op, a, b))
                return operationBinaire(op, a, b);
            return premiereSortie(appliquerBinaire(op, a, b));
        }
        case TypeN::Acces: {
            double r = 0;
            bool logique = false;
            if (n->direct && reelDirect(*n, r, logique))
                return logique ? Valeur::booleen(r != 0) : Valeur::scalaire(r);
            break;
        }
        case TypeN::OpUnaire: {
            Valeur a = evaluer(n->enfants[0]);
            if (a.classe != Classe::Objet) return operationUnaire(n->texte, a);
            return premiereSortie(appliquerUnaire(n->texte, a));
        }
        case TypeN::OpPostfixe:
            if (n->chaine > CHAINE_LONGUE) return evaluerChaine(n);
            return appliquerPostfixe(n->texte, evaluer(n->enfants[0]));
        default: break;
    }
    return premiereSortie(evaluerMulti(n, 1));
}

// « a + b + c + … », « a'.'… » : les opérateurs d'une longue chaîne, du
// premier écrit au dernier, sans descendre l'arbre par récursion. L'ordre
// des évaluations est le même : l'opérande de gauche, celui de droite,
// l'opération.
Valeur Interpreteur::evaluerChaine(const NoeudPtr& n) {
    std::vector<const Noeud*> maillons;
    Valeur a = evaluer(descendreChaine(n, maillons));
    for (std::size_t k = maillons.size(); k-- > 0;) {
        verifierInterruption();
        const Noeud& m = *maillons[k];
        if (m.type == TypeN::OpPostfixe) {
            a = appliquerPostfixe(m.texte, a);
            continue;
        }
        const Valeur b = evaluer(m.enfants[1]);
        a = a.classe != Classe::Objet && b.classe != Classe::Objet && !motifDeTextes(m.texte, a, b)
                ? operationBinaire(m.texte, a, b)
                : premiereSortie(appliquerBinaire(m.texte, a, b));
    }
    return a;
}

// « x' » et « x.' » : une classe peut définir ctranspose et transpose.
Valeur Interpreteur::appliquerPostfixe(const std::string& op, const Valeur& a) {
    const bool conjuguee = op == "'";
    if (a.classe == Classe::Objet && !estCarte(a)) {
        const char* methode = conjuguee ? "ctranspose" : "transpose";
        auto def = classeDe(a);
        if (def && def->aMethode(methode)) {
            // comme tout opérateur, une méthode privée reste privée
            std::vector<Valeur> args = {a};
            auto r = appelerUtilisateur(def->methodes[methode], args, 1);
            if (!r.empty()) return r[0];
        }
    }
    return transposer(a, conjuguee);
}

// Un opérateur appliqué à des opérandes déjà évalués : la méthode de la
// classe s'il y en a une (plus, minus, mtimes...), le calcul sur les
// valeurs d'une énumération, ou l'opération ordinaire.
std::vector<Valeur> Interpreteur::appliquerBinaire(const std::string& op, const Valeur& a,
                                                   const Valeur& b) {
    if (a.classe == Classe::Objet || b.classe == Classe::Objet) {
        std::string methode = nomMethodeOperateur(op);
        const Valeur& obj = a.classe == Classe::Objet ? a : b;
        auto def = classeDefinie(obj.nomObjet);
        if (def && def->methodes.count(methode)) {
            std::vector<Valeur> args = {a, b};
            return appelerUtilisateur(def->methodes[methode], args, 1);
        }
        if (estEnumeration(a) || estEnumeration(b)) return {operationEnumeration(op, a, b)};
    }
    if (motifDeTextes(op, a, b)) {
        std::vector<Valeur> motif = appelerVisible("pattern", {a}, 1);
        if (!motif.empty()) return appliquerBinaire(op, motif[0], b);
    }
    return {operationBinaire(op, a, b)};
}

std::vector<Valeur> Interpreteur::appliquerUnaire(const std::string& op, const Valeur& a) {
    if (a.classe == Classe::Objet) {
        std::string methode = op == "-" ? "uminus" : (op == "+" ? "uplus" : "not");
        auto def = classeDefinie(a.nomObjet);
        if (def && def->methodes.count(methode)) {
            std::vector<Valeur> args = {a};
            return appelerUtilisateur(def->methodes[methode], args, 1);
        }
        if (estEnumeration(a))
            return {operationUnaire(op, valeursEnumeration(a, methode.c_str()))};
    }
    return {operationUnaire(op, a)};
}

std::vector<Valeur> Interpreteur::evaluerIndices(const std::vector<NoeudPtr>& args,
                                                 const Valeur* base, int, int) {
    std::vector<Valeur> idx;
    int total = (int)args.size();
    for (int k = 0; k < total; ++k) {
        const NoeudPtr& a = args[(std::size_t)k];
        if (a->type == TypeN::DeuxPointsSeul) {
            idx.push_back(Valeur::texte(":"));
            continue;
        }
        pileFin_.emplace_back(base, k, total);
        try {
            if (a->type == TypeN::Acces || a->type == TypeN::Ident) {
                auto liste = evaluerMulti(a, 1);
                for (auto& v : liste) idx.push_back(v);
                if (liste.empty()) idx.push_back(Valeur::vide());
            } else {
                idx.push_back(evaluer(a));
            }
        } catch (...) {
            pileFin_.pop_back();
            throw;
        }
        pileFin_.pop_back();
    }
    return idx;
}

std::vector<Valeur> Interpreteur::evaluerListe(const std::vector<NoeudPtr>& args) {
    std::vector<Valeur> sortie;
    for (const auto& a : args) {
        if (!a) continue;
        if (a->type == TypeN::DeuxPointsSeul) {
            sortie.push_back(Valeur::texte(":"));
            continue;
        }
        // Une expression « c{...} » ou « s.champ » peut rendre plusieurs valeurs.
        if (a->type == TypeN::Acces) {
            auto liste = evaluerMulti(a, -1);
            for (auto& v : liste) sortie.push_back(v);
            continue;
        }
        sortie.push_back(evaluer(a));
    }
    return sortie;
}

// La lecture indexée d'une variable, « x(i) », « c{k} » ou « s.champ(i) »,
// sans recopier la variable : on descend dans les champs d'une structure
// scalaire par pointeur, puis on n'extrait que les éléments désignés.
// Recopier d'abord coûtait la taille entière de la variable à chaque
// lecture — une boucle qui parcourt un vecteur en devenait quadratique.
//
// Les structures traversées sont tenues par une garde : si l'évaluation
// d'un indice écrit dans la variable, l'écriture détache ses champs, et
// ceux qu'on lit restent en vie. La variable elle-même est cherchée à
// nouveau après l'évaluation des indices, qui a pu l'effacer.
//
// Rend le nombre d'accès consommés ; « courant » porte la valeur obtenue,
// et l'appelant poursuit la chaîne à partir de là.
std::size_t Interpreteur::lireSansCopie(const std::string& nom, const NoeudPtr& n,
                                        std::vector<Valeur>& courant) {
    const auto& acces = n->acces;
    const Valeur* cur = trouverVariable(nom);
    std::vector<std::shared_ptr<ChampsStructure>> gardes;
    std::size_t k = 0;
    while (k + 1 < acces.size() && acces[k].genre == '.' && cur->classe == Classe::Structure &&
           cur->st && cur->nelem() == 1 && !cur->poigneeObjet) {
        auto it = cur->st->champs.find(acces[k].nom);
        if (it == cur->st->champs.end() || it->second.size() != 1) break;
        gardes.push_back(cur->st);
        cur = &it->second[0];
        ++k;
    }
    const ElementAcces& e = acces[k];
    if ((e.genre != '(' && e.genre != '{') || cur->classe == Classe::Objet ||
        cur->classe == Classe::Fonction) {
        courant.push_back(*cur);
        return k;
    }
    if (e.nomValeur)
        erreur("MATLAB:index:nameValueSyntax",
               "Name=value syntax is only valid in function calls; here the "
               "parentheses index a value.");
    auto idx = evaluerIndices(e.args, cur, 0, (int)e.args.size());
    if (k == 0) {
        cur = trouverVariable(nom);
        if (!cur)
            erreurNomInconnu(nom);
        if (cur->classe == Classe::Objet || cur->classe == Classe::Fonction) {
            courant.push_back(*cur);
            return 0;
        }
    }
    if (e.genre == '(') {
        courant.push_back(indexer(*cur, idx, '('));
    } else {
        auto liste = indexerListe(*cur, idx, '{');
        for (auto& x : liste) courant.push_back(std::move(x));
    }
    return k + 1;
}

// Le rang, à partir de zéro, de l'élément v(i) ou v(i,j) ; faux si l'un des
// indices n'en est pas un ou sort du tableau.
bool Interpreteur::rangDirect(const Valeur& v, const double* indices, std::size_t nombre,
                              std::size_t& rang) {
    const double i = indices[0];
    if (nombre == 1) {
        if (!(i >= 1 && i <= (double)v.re.size()) || i != std::floor(i)) return false;
        rang = (std::size_t)i - 1;
        return true;
    }
    const double j = indices[1];
    if (v.dims.size() != 2 || !(i >= 1 && i <= v.dims[0] && j >= 1 && j <= v.dims[1]) ||
        i != std::floor(i) || j != std::floor(j))
        return false;
    rang = (std::size_t)(i - 1) + (std::size_t)(j - 1) * (std::size_t)v.dims[0];
    return rang < v.re.size();
}

// La valeur d'une expression dont toutes les feuilles sont des nombres, des
// variables scalaires ou un élément désigné par de telles expressions : le
// corps des boucles de calcul. Rien ne s'alloue, et rien ne se passe
// d'autre que des lectures : au premier doute — une matrice, un complexe,
// un indice qui n'en est pas un, un message à donner — on rend faux, et
// l'évaluation ordinaire reprend tout depuis le début.
bool Interpreteur::reelDirect(const Noeud& n, double& r, bool& logique) const {
    auto reel = [](const Valeur& v) {
        return (v.classe == Classe::Double || v.classe == Classe::Logique) && v.im.empty() &&
               !v.creux;
    };
    logique = false;
    switch (n.type) {
        case TypeN::Nombre:
            r = n.nombre;
            return !n.imaginaire && !n.constante;
        case TypeN::Ident: {
            const Valeur* v = trouverVariable(n.texte);
            if (!v || !reel(*v) || v->re.size() != 1 || v->dims.size() != 2) return false;
            r = v->re[0];
            logique = v->classe == Classe::Logique;
            return true;
        }
        case TypeN::Acces: {
            const Valeur* v = trouverVariable(n.enfants[0]->texte);
            if (!v || !reel(*v)) return false;
            const auto& args = n.acces[0].args;
            double indices[2] = {0, 0};
            for (std::size_t k = 0; k < args.size(); ++k) {
                bool l = false;
                if (!reelDirect(*args[k], indices[k], l) || l) return false;
            }
            std::size_t rang = 0;
            if (!rangDirect(*v, indices, args.size(), rang)) return false;
            r = v->re[rang];
            logique = v->classe == Classe::Logique;
            return true;
        }
        case TypeN::OpUnaire: {
            bool l = false;
            if (!reelDirect(*n.enfants[0], r, l)) return false;
            if (n.op == '~') {
                if (std::isnan(r)) return false;
                r = r == 0;
                logique = true;
                return true;
            }
            r = -r;
            return !l;
        }
        case TypeN::OpBinaire: {
            double x = 0, y = 0;
            bool lx = false, ly = false;
            if (!reelDirect(*n.enfants[0], x, lx) || !reelDirect(*n.enfants[1], y, ly))
                return false;
            switch (n.op) {
                case '+': r = x + y; return true;
                case '-': r = x - y; return true;
                case '*': r = x * y; return true;
                case '/': r = x / y; return true;
                case '^':
                    // une base négative à un exposant fractionnaire est complexe
                    if (lx || ly || (x < 0 && y != std::floor(y))) return false;
                    r = std::pow(x, y);
                    return true;
                case '<': r = x < y; break;
                case 'l': r = x <= y; break;
                case '>': r = x > y; break;
                case 'g': r = x >= y; break;
                case '=': r = x == y; break;
                case '!': r = x != y; break;
                default: return false;
            }
            logique = true;
            return true;
        }
        default: return false;
    }
}

// Ce que vaut l'expression d'un « if » ou d'un « while ».
bool Interpreteur::condition(const NoeudPtr& n) {
    if (n->chaine > CHAINE_LONGUE && n->estLogiqueCourt()) {
        // « a && b && c || … » en boucle : ce qui est à gauche décide, à
        // chaque opérateur, si celui de droite s'évalue.
        std::vector<const Noeud*> maillons;
        bool r = condition(descendreChaine(n, maillons));
        for (std::size_t k = maillons.size(); k-- > 0;)
            if (r == (maillons[k]->op == '&')) r = condition(maillons[k]->enfants[1]);
        return r;
    }
    if (n->op == '&' && n->type == TypeN::OpBinaire)
        return condition(n->enfants[0]) && condition(n->enfants[1]);
    if (n->op == '|' && n->type == TypeN::OpBinaire)
        return condition(n->enfants[0]) || condition(n->enfants[1]);
    double r = 0;
    bool logique = false;
    if (n->direct && reelDirect(*n, r, logique)) return r != 0 && !std::isnan(r);
    if (n->type == TypeN::Ident) {
        const Valeur* v = trouverVariable(n->texte);
        if (v && v->classe != Classe::Objet) return v->vrai();
    }
    return evaluer(n).vrai();
}

// « nom = r » : dans la case même, si elle tient déjà un double.
void Interpreteur::ecrireReel(const std::string& nom, double r) {
    Portee& p = *piles_.back();
    if (p.globales.empty() && p.liensPersistants.empty()) {
        auto it = p.variables.find(nom);
        if (it != p.variables.end()) {
            Valeur& v = it->second;
            if (v.classe == Classe::Double && v.im.empty() && !v.creux && v.re.size() == 1 &&
                v.dims.size() == 2) {
                v.re[0] = r;
                return;
            }
        }
    }
    ecrireVariable(nom, Valeur::scalaire(r));
}

// « v(k) = r » et « v(i,j) = r », dans un tableau de doubles assez grand.
// Rend faux, sans avoir rien écrit, si ce n'est pas ce cas.
bool Interpreteur::ecrireElementReel(const Noeud& cible, double r) {
    Portee& p = *piles_.back();
    if (!p.globales.empty() || !p.liensPersistants.empty()) return false;
    const auto& args = cible.acces[0].args;
    double indices[2] = {0, 0};
    for (std::size_t k = 0; k < args.size(); ++k) {
        bool l = false;
        if (!reelDirect(*args[k], indices[k], l) || l) return false;
    }
    auto it = p.variables.find(cible.enfants[0]->texte);
    if (it == p.variables.end()) return false;
    Valeur& v = it->second;
    std::size_t rang = 0;
    if (v.classe != Classe::Double || !v.im.empty() || v.creux ||
        !rangDirect(v, indices, args.size(), rang))
        return false;
    v.re[rang] = r;
    return true;
}

// Développe les listes séparées par des virgules d'un accès.
Valeur Interpreteur::evaluerAcces(const NoeudPtr& n, int nargout, std::vector<Valeur>* multi) {
    const NoeudPtr& baseNoeud = n->enfants[0];
    std::vector<Valeur> courant;
    std::size_t debut = 0;

    if (baseNoeud->type == TypeN::Ident) {
        const Valeur* v = trouverVariable(baseNoeud->texte);
        std::string complet;
        if (!v) {
            exigerFourni(baseNoeud->texte);
            if (portee().importations || portee().englobante)
                complet = nomImporte(baseNoeud->texte);
        }
        const std::string& nom = complet.empty() ? baseNoeud->texte : complet;
        if (v && !n->acces.empty() && v->classe != Classe::Objet &&
            v->classe != Classe::Fonction) {
            debut = lireSansCopie(nom, n, courant);
        } else if (v) {
            courant.push_back(*v);
            // Appel d'une poignée de fonction stockée dans une variable.
            // Comme pour une fonction nommée, l'appel en instruction ne
            // demande aucune sortie : « f() », où f vaut
            // @() evalin('base', 'x = 1;'), fait l'affectation au lieu de
            // chercher une valeur à l'expression.
            if (v->classe == Classe::Fonction && !n->acces.empty() &&
                n->acces[0].genre == '(') {
                auto args = evaluerListe(n->acces[0].args);
                int demandees = n->acces.size() > 1 ? 1 : (nargout < 0 ? 1 : nargout);
                courant = appelerValeur(*v, args, demandees);
                debut = 1;
                if (courant.empty()) {
                    if (multi) { multi->clear(); return Valeur::vide(); }
                    erreur("MATLAB:maxlhs",
                           "Too many output arguments: function handle '" + nom +
                               "' returned nothing.");
                }
            }
        } else if (!n->acces.empty() && n->acces[0].genre == '.' &&
                   nomPointe(nom, n->acces) > 0) {
            // Nom pointé, comme « containers.Map » ou
            // « matlab.lang.makeValidName » : les premiers accès font partie
            // du nom de la fonction. On retient le plus long qui existe.
            std::size_t segments = nomPointe(nom, n->acces);
            std::string compose = nom;
            for (std::size_t k = 0; k < segments; ++k) compose += "." + n->acces[k].nom;
            // « Simulink.Bus.createObject(...) », « paquet.C.CONSTANTE » : un
            // membre statique d'une classe de paquet, non un objet construit.
            std::shared_ptr<DefinitionClasse> defPaquet;
            if (n->acces.size() > segments && n->acces[segments].genre == '.' &&
                !natif(compose))
                defPaquet = classeDefinie(compose);
            bool statique = false;
            if (defPaquet) {
                const std::string& membre = n->acces[segments].nom;
                if (membre == "empty" && !defPaquet->aMethode("empty")) {
                    // « paquet.C.empty(0, 1) » : le tableau vide de la classe
                    Dims d = {0, 0};
                    debut = segments + 1;
                    if (n->acces.size() > debut && n->acces[debut].genre == '(') {
                        auto args = evaluerListe(n->acces[debut].args);
                        d.clear();
                        if (args.size() == 1 && args[0].nelem() > 1) {
                            for (double x : args[0].re) d.push_back(std::max(0, (int)x));
                        } else {
                            for (const auto& a : args) d.push_back(std::max(0, (int)a.scal()));
                        }
                        while (d.size() < 2) d.push_back(d.empty() ? 0 : d[0]);
                        debut += 1;
                    }
                    bool aZero = false;
                    for (int x : d) aZero = aZero || x == 0;
                    if (!aZero)
                        erreur("MATLAB:class:emptyMustBeZero",
                               "At least one dimension must be zero for 'empty'.");
                    courant.push_back(valeurVideDeClasse(compose, d));
                    statique = true;
                } else if (std::find(defPaquet->enumerations.begin(),
                                     defPaquet->enumerations.end(),
                                     membre) != defPaquet->enumerations.end()) {
                    // « paquet.Couleur.Rouge » : un membre de l'énumération
                    courant.push_back(membreEnumeration(defPaquet, membre));
                    debut = segments + 1;
                    statique = true;
                } else if (defPaquet->aMethode(membre)) {
                    std::vector<Valeur> args;
                    debut = segments + 1;
                    if (n->acces.size() > debut && n->acces[debut].genre == '(') {
                        args = evaluerListe(n->acces[debut].args);
                        poserNomsArguments(nomsDesVariables(n->acces[debut].args));
                        debut += 1;
                    }
                    courant = appelerUtilisateur(
                        defPaquet->methodes[membre], args,
                        debut < n->acces.size() ? 1 : (nargout < 0 ? 1 : nargout));
                    statique = true;
                } else {
                    auto itd = defPaquet->defauts.find(membre);
                    if (itd != defPaquet->defauts.end() && itd->second) {
                        courant.push_back(lireConstante(*defPaquet, membre, itd->second));
                        debut = segments + 1;
                        statique = true;
                    }
                }
            }
            // Le nom le plus long est celui de la classe : ce qui suit n'est ni
            // une fonction du paquet, ni un membre statique.
            if (defPaquet && !statique)
                erreur("MATLAB:noSuchMethodOrField",
                       "Unrecognized method or property '" + n->acces[segments].nom +
                           "' for class '" + compose + "'.");
            if (!statique) {
                // En instruction (nargout nul), aucune sortie n'est exigée,
                // comme pour toute fonction : « pkg.f(x); » n'échoue pas si f
                // ne pose sa sortie que lorsqu'on la demande.
                std::vector<Valeur> args;
                debut = segments;
                if (n->acces.size() > segments && n->acces[segments].genre == '(') {
                    args = evaluerListe(n->acces[segments].args);
                    poserNomsArguments(nomsDesVariables(n->acces[segments].args));
                    debut = segments + 1;
                }
                courant = appeler(compose, args,
                                  debut < n->acces.size() ? 1 : (nargout < 0 ? 1 : nargout));
            }
        } else if (!n->acces.empty() && n->acces[0].genre == '.' &&
                   n->acces[0].nom == "empty" && classeVide(nom) &&
                   !(classeDefinie(nom) && classeDefinie(nom)->aMethode("empty"))) {
            // « double.empty(0,3) », « MaClasse.empty » : le tableau vide
            // de la classe. C'est la seule methode statique que MATLAB
            // donne a toute classe, y compris aux classes fondamentales.
            Dims d = {0, 0};
            debut = 1;
            if (n->acces.size() > 1 && n->acces[1].genre == '(') {
                auto args = evaluerListe(n->acces[1].args);
                d.clear();
                if (args.size() == 1 && args[0].nelem() > 1) {
                    for (double x : args[0].re) d.push_back(std::max(0, (int)x));
                } else {
                    for (const auto& a : args) d.push_back(std::max(0, (int)a.scal()));
                }
                while (d.size() < 2) d.push_back(d.empty() ? 0 : d[0]);
                debut = 2;
            }
            bool aZero = false;
            for (int x : d) aZero = aZero || x == 0;
            if (!aZero)
                erreur("MATLAB:class:emptyMustBeZero",
                       "At least one dimension must be zero for 'empty'.");
            courant.push_back(valeurVideDeClasse(nom, d));
        } else if (!n->acces.empty() && n->acces[0].genre == '.' && classeDefinie(nom)) {
            // Méthode statique ou propriété constante d'une classe.
            auto def = classeDefinie(nom);
            const std::string& membre = n->acces[0].nom;
            if (std::find(def->enumerations.begin(), def->enumerations.end(), membre) !=
                def->enumerations.end()) {
                // « Jour.Mardi » : un membre de l'énumération
                courant.push_back(membreEnumeration(def, membre));
                debut = 1;
            } else if (def->aMethode(membre)) {
                std::vector<Valeur> args;
                debut = 1;
                if (n->acces.size() > 1 && n->acces[1].genre == '(') {
                    args = evaluerListe(n->acces[1].args);
                    poserNomsArguments(nomsDesVariables(n->acces[1].args));
                    debut = 2;
                }
                courant = appelerUtilisateur(def->methodes[membre], args,
                                             debut < n->acces.size() ? 1
                                                                     : (nargout < 0 ? 1 : nargout));
            } else {
                auto itd = def->defauts.find(membre);
                if (itd == def->defauts.end() || !itd->second)
                    erreur("MATLAB:noSuchMethodOrField",
                           "Unrecognized method or property '" + membre + "' for class '" +
                               nom + "'.");
                courant.push_back(lireConstante(*def, membre, itd->second));
                debut = 1;
            }
        } else {
            // Fonction : les arguments du premier accès sont ses paramètres.
            int demandees = nargout < 0 ? 1 : nargout;
            if (!n->acces.empty() && n->acces[0].genre == '(') {
                auto args = evaluerListe(n->acces[0].args);
                // Les noms des arguments qui sont de simples variables :
                // « inputname » les rend, « display » s'en sert.
                poserNomsArguments(nomsDesVariables(n->acces[0].args));
                courant = appeler(nom, args, n->acces.size() > 1 ? 1 : demandees);
                debut = 1;
            } else {
                std::vector<Valeur> aucun;
                courant = appeler(nom, aucun, n->acces.empty() ? demandees : 1);
            }
            if (courant.empty()) {
                if (multi) { multi->clear(); return Valeur::vide(); }
                erreur("MATLAB:maxlhs",
                       "Too many output arguments: function '" + nom + "' returned nothing.");
            }
        }
    } else {
        courant.push_back(evaluer(baseNoeud));
    }

    for (std::size_t k = debut; k < n->acces.size(); ++k) {
        const ElementAcces& e = n->acces[k];
        bool dernier = (k + 1 == n->acces.size());
        std::vector<Valeur> suivant;
        bool chaineConsommee = false;
        for (const Valeur& base : courant) {
            if (base.classe == Classe::Objet) {
                // « m.isKey('a') », « m.remove('a') » : l'appel de methode
                // au point, que MATLAB accepte sur containers.Map comme
                // sur toute classe.
                if (estCarte(base) && e.genre == '.' && k + 1 < n->acces.size() &&
                    n->acces[k + 1].genre == '(') {
                    static const std::set<std::string> methodes = {
                        "isKey", "remove", "keys", "values", "length", "Count"};
                    if (methodes.count(e.nom)) {
                        std::vector<Valeur> args = {base};
                        for (Valeur& a : evaluerListe(n->acces[k + 1].args))
                            args.push_back(std::move(a));
                        auto r = appeler(e.nom, args, std::max(nargout, 1));
                        for (auto& x : r) suivant.push_back(x);
                        ++k;   // le « ( » vient d'etre consomme
                        dernier = (k + 1 == n->acces.size());
                        continue;
                    }
                }
                if (estCarte(base) && e.genre == '(') {
                    auto args = evaluerListe(e.args);
                    if (args.size() != 1)
                        erreur("MATLAB:Map:invalidKeyType",
                               "Specify a single key when reading from a Map.");
                    suivant.push_back(lireCarte(base, args[0]));
                    continue;
                }
                auto def = classeDe(base);
                if (def && def->aMethode("subsref") && !dansMethodeDe(base.nomObjet)) {
                    // La classe prend en charge toute la chaîne restante,
                    // comme le veut la documentation de subsref.
                    Valeur s = substruct(n->acces, k, &base);
                    int voulues = std::max(nargout, 1);
                    // Là où une liste est attendue — « {o.a.b} », les
                    // arguments d'un appel —, la classe dit combien de
                    // valeurs rendre par numArgumentsFromSubscript, avec
                    // le contexte matlab.indexing.IndexingContext.Expression.
                    if (nargout < 0 && def->aMethode("numArgumentsFromSubscript")) {
                        Valeur contexte = Valeur::texte("Expression");
                        auto defContexte = classeDefinie("matlab.indexing.IndexingContext");
                        if (defContexte &&
                            std::find(defContexte->enumerations.begin(),
                                      defContexte->enumerations.end(),
                                      "Expression") != defContexte->enumerations.end())
                            contexte = membreEnumeration(defContexte, "Expression");
                        auto nb = appelerMethode(base, "numArgumentsFromSubscript",
                                                 {s, contexte}, 1);
                        if (nb.empty() || nb[0].nelem() != 1 || !(nb[0].scal() >= 0) ||
                            nb[0].scal() != std::floor(nb[0].scal()))
                            erreur("MATLAB:index:numArgumentsFromSubscript",
                                   "numArgumentsFromSubscript of class '" + base.nomObjet +
                                   "' must return a nonnegative integer.");
                        voulues = (int)nb[0].scal();
                    }
                    auto r = appelerMethode(base, "subsref", {s}, voulues);
                    for (auto& x : r) suivant.push_back(x);
                    chaineConsommee = true;
                    continue;
                }
            }
            if (e.genre == '(') {
                if (base.classe == Classe::Fonction) {
                    auto args = evaluerListe(e.args);
                    // « s.rappel() » en instruction : aucune sortie demandée,
                    // comme pour une poignée rangée dans une variable.
                    auto r = appelerValeur(base, args,
                                           dernier ? (nargout < 0 ? 1 : nargout) : 1);
                    for (auto& x : r) suivant.push_back(x);
                    continue;
                }
                if (e.nomValeur)
                    erreur("MATLAB:index:nameValueSyntax",
                           "Name=value syntax is only valid in function calls; here the "
                           "parentheses index a value.");
                auto idx = evaluerIndices(e.args, &base, 0, (int)e.args.size());
                suivant.push_back(indexer(base, idx, '('));
            } else if (e.genre == '{') {
                auto idx = evaluerIndices(e.args, &base, 0, (int)e.args.size());
                auto liste = indexerListe(base, idx, '{');
                for (auto& x : liste) suivant.push_back(x);
            } else {
                std::string nom = e.nom;
                if (e.genre == '?') {
                    auto args = evaluerListe(e.args);
                    if (args.empty())
                        erreur("MATLAB:badsubscript", "Invalid dynamic field name.");
                    nom = args[0].versTexte();
                }
                if (base.classe == Classe::Objet) {
                    auto def = classeDefinie(base.nomObjet);
                    if (def && !base.aChamp(nom) && def->methodes.count(nom)) {
                        // « You can also invoke static methods using an instance
                        // of the class » (page « Static Methods ») : l'objet
                        // dit la classe, il n'est pas un argument.
                        const bool statique = def->estStatique(nom);
                        std::vector<Valeur> args;
                        if (!statique) args.push_back(base);
                        if (dernier || n->acces[k + 1].genre != '(') {
                            auto r = appelerUtilisateur(def->methodes[nom], args,
                                                        dernier ? (nargout < 0 ? 1 : nargout) : 1);
                            for (auto& x : r) suivant.push_back(x);
                            continue;
                        }
                        auto extra = evaluerListe(n->acces[k + 1].args);
                        for (auto& x : extra) args.push_back(x);
                        auto noms = nomsDesVariables(n->acces[k + 1].args);
                        if (!statique)
                            noms.insert(noms.begin(), k == 0 && baseNoeud->type == TypeN::Ident
                                                          ? baseNoeud->texte
                                                          : std::string());
                        poserNomsArguments(std::move(noms));
                        auto r = appelerUtilisateur(
                            def->methodes[nom], args,
                            (k + 2 == n->acces.size()) ? (nargout < 0 ? 1 : nargout) : 1);
                        for (auto& x : r) suivant.push_back(x);
                        ++k;
                        continue;
                    }
                    // Les méthodes que toute classe poignée tient de
                    // handle : « obj.addlistener(...) », « obj.notify('Ev') »,
                    // « obj.isvalid » ; les objets graphiques aussi, qui
                    // n'ont pas de classe écrite.
                    if (((base.poigneeObjet && !base.aChamp(nom) &&
                          (nom == "addlistener" || nom == "listener" || nom == "notify")) ||
                         ((base.poigneeObjet || !def) &&
                          (nom == "isvalid" || nom == "delete")) ||
                         (methodeDException(nom) && estException(base)))) {
                        std::vector<Valeur> args = {base};
                        const bool appel = !dernier && n->acces[k + 1].genre == '(';
                        if (appel) {
                            auto extra = evaluerListe(n->acces[k + 1].args);
                            for (auto& x : extra) args.push_back(x);
                        }
                        const bool fin = appel ? k + 2 == n->acces.size() : dernier;
                        auto r = appeler(nom, args, fin ? (nargout < 0 ? 1 : nargout) : 1);
                        for (auto& x : r) suivant.push_back(x);
                        if (appel) ++k;
                        continue;
                    }
                }
                if (base.classe == Classe::Objet) {
                    // Un tableau d'objets : « e.Name » est la liste des
                    // propriétés de chacun, comme pour un tableau de
                    // structures — « {e.Name} » les réunit toutes. Un
                    // objet qui range son contenu d'un seul tenant (une
                    // classe de la boîte à outils qui porte ses éléments
                    // dans ses champs) se lit comme avant.
                    const std::size_t nb = base.nelem();
                    bool tableau = base.tableauPoignees() ||
                                   (nb > 1 && estPoigneeGraphique(base)) ||
                                   (nb > 1 && !estCarte(base) && base.st &&
                                    base.st->champs.count(nom) &&
                                    base.st->champs.at(nom).size() == nb);
                    if (!tableau && nb > 1 && !estCarte(base) && base.st &&
                        !base.st->champs.empty() && !base.st->champs.count(nom) &&
                        std::all_of(base.st->champs.begin(), base.st->champs.end(),
                                    [nb](const auto& c) { return c.second.size() == nb; })) {
                        // Une propriété dépendante n'a pas de champ : son
                        // accesseur get se lit objet par objet, quand les
                        // objets sont rangés un à un.
                        const auto definition = classeDe(base);
                        tableau = definition &&
                                  std::find(definition->dependantes.begin(),
                                            definition->dependantes.end(),
                                            nom) != definition->dependantes.end();
                    }
                    if (!tableau) {
                        suivant.push_back(lireProprieteObjet(base, nom));
                    } else {
                        for (std::size_t i = 0; i < nb; ++i) {
                            std::vector<Valeur> idx = {Valeur::scalaire((double)(i + 1))};
                            suivant.push_back(lireProprieteObjet(indexer(base, idx, '('), nom));
                        }
                    }
                    continue;
                }
                if (!base.estStructure())
                    erreur("MATLAB:structRefFromNonStruct",
                           formater("Dot indexing is not supported for variables of this "
                                    "type (%s).", base.classeNom().c_str()));
                if (!base.aChamp(nom))
                    erreur("MATLAB:nonExistentField",
                           "Unrecognized field name \"" + nom + "\".");
                std::size_t n2 = base.nelem();
                for (std::size_t i = 0; i < n2; ++i) suivant.push_back(base.champ(nom, i));
            }
        }
        courant = suivant;
        if (chaineConsommee) break;
    }

    if (multi) *multi = courant;
    if (courant.empty()) {
        if (multi) return Valeur::vide();
        erreur("MATLAB:index:expected_one_output",
               "Expected one output from a curly brace or dot indexing expression, but "
               "there were 0 results.");
    }
    return courant[0];
}

std::vector<Valeur> Interpreteur::evaluerMulti(const NoeudPtr& n, int nargout) {
    // « f(f(f(…))) », « [1,[1,[1,…]]] » : 256 niveaux d'emboîtement, ce que
    // permet l'analyseur, prennent plus d'un mégaoctet.
    exigerPile((int)piles_.size());
    switch (n->type) {
        case TypeN::Nombre: {
            if (n->constante) return {*n->constante};
            if (n->imaginaire) return {Valeur::complexe(0.0, n->nombre)};
            return {Valeur::scalaire(n->nombre)};
        }
        case TypeN::Litteral: return {Valeur::texte(n->texte)};
        case TypeN::LitteralChaine: return {Valeur::chaine(n->texte)};
        case TypeN::Ident: {
            const Valeur* v = trouverVariable(n->texte);
            if (v) return {*v};
            exigerFourni(n->texte);
            // Un nom importé vaut aussi sans parenthèses : « x = Classe ».
            std::string complet;
            if (portee().importations || portee().englobante) complet = nomImporte(n->texte);
            std::vector<Valeur> args;
            auto r = appeler(complet.empty() ? n->texte : complet, args,
                             nargout < 0 ? 1 : nargout);
            return r;
        }
        case TypeN::FinIndice: {
            if (pileFin_.empty())
                erreur("MATLAB:endWithoutIndex",
                       "The 'end' operator must be used within an array index expression.");
            auto [base, position, total] = pileFin_.back();
            if (!base) return {Valeur::scalaire(0)};
            if (base->classe == Classe::Objet) {
                // Une classe peut définir « end », comme le prévoit la
                // documentation ; sinon on interroge sa taille.
                Valeur copie = *base;
                auto def = classeDe(copie);
                if (def && def->aMethode("end")) {
                    auto r = appelerMethode(copie, "end",
                                            {Valeur::scalaire(position + 1),
                                             Valeur::scalaire(total)}, 1);
                    if (!r.empty()) return {r[0]};
                }
                if (def && def->aMethode("size")) {
                    auto r = appelerMethode(copie, "size", {}, 1);
                    if (!r.empty() && r[0].nelem() > (std::size_t)position) {
                        if (total == 1) {
                            double n2 = 1;
                            for (std::size_t d = 0; d < r[0].nelem(); ++d) n2 *= r[0].re[d];
                            return {Valeur::scalaire(n2)};
                        }
                        return {Valeur::scalaire(r[0].re[(std::size_t)position])};
                    }
                }
                if (estCarte(copie))
                    return {Valeur::scalaire((double)carteDe(copie)->ordre.size())};
            }
            std::size_t taille;
            if (total == 1) {
                taille = base->nelem();
            } else if (position + 1 < total) {
                taille = (std::size_t)((std::size_t)position < base->dims.size()
                                           ? base->dims[(std::size_t)position]
                                           : 1);
            } else {
                taille = 1;
                for (std::size_t d = (std::size_t)position; d < base->dims.size(); ++d)
                    taille *= (std::size_t)base->dims[d];
            }
            return {Valeur::scalaire((double)taille)};
        }
        case TypeN::DeuxPointsSeul: return {Valeur::texte(":")};
        case TypeN::OpBinaire: {
            if (n->estLogiqueCourt()) return {Valeur::booleen(condition(n))};
            Valeur a = evaluer(n->enfants[0]);
            Valeur b = evaluer(n->enfants[1]);
            return appliquerBinaire(n->texte, a, b);
        }
        case TypeN::OpUnaire: {
            Valeur a = evaluer(n->enfants[0]);
            return appliquerUnaire(n->texte, a);
        }
        case TypeN::OpPostfixe: return {evaluer(n)};
        case TypeN::Plage: {
            Valeur debut = evaluer(n->enfants[0]);
            Valeur pas = n->enfants[1] ? evaluer(n->enfants[1]) : Valeur::scalaire(1.0);
            Valeur fin = evaluer(n->enfants[2]);
            return {construirePlage(debut, pas, fin)};
        }
        case TypeN::Matrice: {
            std::vector<std::vector<Valeur>> rangees;
            for (const auto& r : n->rangees) rangees.push_back(evaluerListe(r));
            return {concatenerObjets(rangees)};
        }
        case TypeN::Cellule: {
            std::vector<std::vector<Valeur>> rangees;
            for (const auto& r : n->rangees) rangees.push_back(evaluerListe(r));
            return {celluleDepuisRangees(rangees)};
        }
        case TypeN::Anonyme: {
            auto f = std::make_shared<Fonction>();
            f->genre = Fonction::Anonyme;
            f->parametres = n->noms;
            f->corps = n->enfants[0];
            // Comme MATLAB, la capture ne retient que les variables que le
            // corps cite, avec leur valeur du moment : copier tout l'espace
            // de travail rendait chaque appel aussi lent que la plus grosse
            // variable qui s'y trouvait.
            {
                std::unordered_set<std::string> cites;
                nomsCites(n->enfants[0], cites);
                auto capture = std::make_shared<std::unordered_map<std::string, Valeur>>();
                for (const auto& nom : cites) {
                    if (std::find(n->noms.begin(), n->noms.end(), nom) != n->noms.end())
                        continue;
                    if (const Valeur* v = trouverVariable(nom)) (*capture)[nom] = *v;
                }
                f->capture = capture;
            }
            f->contexte = portee().fonction;
            f->importations = portee().importations;
            // Si la fonction courante a des imbriquées, ou en est une, la
            // poignée garde sa portée : le rappel appelé plus tard y
            // retrouvera les variables partagées.
            if (portee().fonction &&
                (!portee().fonction->imbriquees.empty() || portee().fonction->imbriquee))
                f->porteeEnglobante = piles_.back();
            f->texte = texteExpression(n);
            return {Valeur::poignee(f)};
        }
        case TypeN::PoigneeNom: {
            // Une variable passe avant une classe ou un paquet de même nom.
            if (!n->enfants.empty() &&
                trouverVariable(n->texte.substr(0, n->texte.find('.'))))
                return evaluerMulti(n->enfants[0], nargout);
            auto f = resoudrePoignee(n->texte);
            f->texte = "@" + n->texte;
            if (portee().fonction &&
                (!portee().fonction->imbriquees.empty() || portee().fonction->imbriquee))
                f->porteeEnglobante = piles_.back();
            return {Valeur::poignee(f)};
        }
        case TypeN::Acces: {
            std::vector<Valeur> multi;
            evaluerAcces(n, nargout, &multi);
            return multi;
        }
        default:
            erreur("MATLAB:parseError", "Unsupported expression.");
    }
}

}  // namespace matlibre
