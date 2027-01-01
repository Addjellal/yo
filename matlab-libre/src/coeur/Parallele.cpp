// Parallele.cpp — pool de travailleurs pour parfor, spmd et parfeval.
//
// Chaque travailleur est un interpréteur neuf, doté du même chemin et de la
// même bibliothèque, mais d'un espace de travail à lui. On lui envoie une
// copie des variables diffusées, il exécute ses itérations, puis il rend ce
// qu'il a écrit : les cases des variables en tranches et la valeur des
// réductions. Rien n'est partagé pendant l'exécution, donc rien à verrouiller :
// ce qui entre et ce qui sort passe par un colis (Transport.h), objets
// « handle » et containers.Map compris : « changes that you make to handle
// objects on the workers during loop iterations are not automatically
// propagated back to the client » (Use Objects and Handles in parfor-Loops).
#include "matlibre/Parallele.h"
#include "matlibre/DossierCourant.h"
#include "matlibre/Pile.h"
#include "matlibre/Transport.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <future>
#include <exception>
#include <limits>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <thread>

#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {

namespace {

// Ce que les ouvriers écrivent pendant que l'appelant les attend : un texte
// par itération, que le fil de l'appelant affiche dès qu'il arrive. Une
// boucle longue se suit ainsi, et la sortie de l'appelant — la console, le
// bureau, un evalc — n'est jamais écrite d'un autre fil.
class JournalOuvriers {
public:
    explicit JournalOuvriers(Interpreteur& it) : it_(it) {}

    // Du fil d'un ouvrier : ce qu'il a écrit depuis la dernière fois.
    void deposer(std::ostringstream& sortie, std::ostringstream& erreurs,
                 const std::string& entete = {}) {
        std::string texte = sortie.str(), avis = erreurs.str();
        if (texte.empty() && avis.empty()) return;
        sortie.str({});
        erreurs.str({});
        if (!entete.empty() && !texte.empty()) texte = entete + texte;
        const std::lock_guard<std::mutex> garde(verrou_);
        textes_.emplace_back(std::move(texte), std::move(avis));
        signal_.notify_one();
    }
    void finir() {
        const std::lock_guard<std::mutex> garde(verrou_);
        ++finis_;
        signal_.notify_one();
    }
    // Du fil de l'appelant, jusqu'à ce que PARTIS ouvriers aient fini.
    void suivre(int partis) {
        std::unique_lock<std::mutex> garde(verrou_);
        for (;;) {
            signal_.wait(garde, [&] { return !textes_.empty() || finis_ == partis; });
            if (textes_.empty()) return;
            std::vector<std::pair<std::string, std::string>> recus;
            recus.swap(textes_);
            garde.unlock();
            for (const auto& t : recus) {
                it_.sortie() << t.first << std::flush;
                it_.erreurSortie() << t.second << std::flush;
            }
            garde.lock();
        }
    }

private:
    Interpreteur& it_;
    std::mutex verrou_;
    std::condition_variable signal_;
    std::vector<std::pair<std::string, std::string>> textes_;
    int finis_ = 0;
};

// Un fil par travailleur, chacun avec une pile à sa mesure : un
// interpréteur y tourne (sous macOS, un std::thread n'aurait que 512 Ko).
// Si un fil ne part pas, ceux déjà partis, qui lisent TACHE et les
// variables de l'appelant, finissent et sont joints avant que l'erreur ne
// remonte : un fil qui tourne n'est jamais détruit.
void lancerTravailleurs(int travailleurs, JournalOuvriers& journal,
                        const std::function<void(int)>& tache) {
    std::vector<FilPile> fils;
    fils.reserve((std::size_t)std::max(travailleurs, 0));
    std::string echec;
    for (int r = 0; r < travailleurs && echec.empty(); ++r) {
        try {
            fils.emplace_back([&tache, &journal, r]() {
                tache(r);
                journal.finir();
            });
        } catch (const std::exception& e) {
            echec = e.what();
        }
    }
    journal.suivre((int)fils.size());
    for (auto& f : fils) f.joindre();
    if (!echec.empty())
        erreur("MatLibre:parallel:fil", "Unable to start a parallel worker (" + echec + ").");
}

}  // namespace
namespace {

// Les ouvriers la lisent et peuvent l'écrire (un parpool dans un test).
std::atomic<int> tailleDemandee{0};   // 0 = pas de pool ouvert

// Vrai dans un travail isolé : ce qui s'y lance en parallèle reste sur place.
thread_local bool dansIsole = false;

// --- inspection de l'arbre ------------------------------------------------

// Description d'une variable du corps, telle que l'exige la classification
// de MATLAB (« Classification of Variables in parfor-Loops »).
struct Usage {
    bool vue = false;            // déjà rencontrée dans le parcours
    bool premierEstEcriture = false;  // premier événement : une écriture
    bool neeDansLeCorps = false;      // et celle de la variable entière
    bool neeSousCondition = false;    // cette première écriture peut ne pas se faire
    bool luAvantEcrit = false;   // lue avant toute écriture : entrée
    bool ecritTranche = false;   // X(i) = ..., X(i, :) = ..., X(:, i) = ...
    std::string tranche;         // les indices de cette écriture, « i: » par exemple
    std::vector<std::string> lectures;  // ceux des lectures ; vide : X entier
    bool ecritReduction = false; // X = X op ...
    bool ecritAutre = false;     // toute autre écriture
    bool ecritIndexe = false;    // X(autre chose que i) = ... : non classable
    bool ecritChamp = false;     // X.nom = ... : une propriété, si X est un objet
    bool ecritIndices = false;   // X(...) = ... ou X{...} = ..., tranche comprise
    bool ecritEntier = false;    // X = ...
    std::string operateur;
};

struct Analyse {
    std::vector<std::string> ordre;              // ordre de première rencontre
    std::map<std::string, Usage> usages;
    bool inconnu = false;                        // construction non classable
    // Les paramètres des fonctions anonymes qu'on traverse : ce nom n'y
    // désigne plus la variable du corps.
    std::vector<std::string> parametres;
    bool estParametre(const std::string& nom) const {
        return std::find(parametres.begin(), parametres.end(), nom) != parametres.end();
    }
    // Plus de zéro dans ce qui ne s'exécute pas à coup sûr : un « if », un
    // « try », une boucle.
    int conditions = 0;
    Usage& acceder(const std::string& nom) {
        if (usages.find(nom) == usages.end()) ordre.push_back(nom);
        return usages[nom];
    }
};

// Nom de la variable visée par une cible d'affectation, et forme de l'accès.
std::string cibleDe(const NoeudPtr& cible, char& genre) {
    genre = 0;
    if (!cible) return {};
    if (cible->type == TypeN::Ident) return cible->texte;
    if (cible->type == TypeN::Acces && !cible->enfants.empty() &&
        cible->enfants[0]->type == TypeN::Ident) {
        if (!cible->acces.empty()) genre = cible->acces[0].genre;
        return cible->enfants[0]->texte;
    }
    return {};
}

// Les indices d'un premier niveau « X(...) » ou « X{...} », une lettre
// chacun : « i » la variable de boucle, « : » tout, « x » autre chose.
std::string indicesDe(const NoeudPtr& n, const std::string& variableBoucle) {
    if (!n || n->type != TypeN::Acces || n->acces.empty()) return {};
    const ElementAcces& a = n->acces[0];
    if (a.genre != '(' && a.genre != '{') return {};
    std::string indices;
    for (const auto& e : a.args) {
        const bool boucle = e && e->type == TypeN::Ident && e->texte == variableBoucle;
        indices += boucle ? 'i' : e && e->type == TypeN::DeuxPointsSeul ? ':' : 'x';
    }
    return indices;
}

// L'affectation « X(i) = ... » où i est la variable de boucle : tranche. Un
// indice est exactement la variable de boucle, les autres des « : » ; c'est
// la forme que MATLAB accepte sans réserve. Rend ces indices, ou rien.
std::string trancheDe(const NoeudPtr& cible, const std::string& variableBoucle) {
    if (!cible || cible->type != TypeN::Acces || cible->acces.size() != 1) return {};
    const std::string indices = indicesDe(cible, variableBoucle);
    const bool une = std::count(indices.begin(), indices.end(), 'i') == 1;
    return une && indices.find('x') == std::string::npos ? indices : std::string();
}

// Vrai si lire X aux indices LUS ne touche que la tranche ECRITE de la même
// itération : la variable de boucle est à la même place.
bool dansLaTranche(const std::string& lus, const std::string& ecrite) {
    return lus.size() == ecrite.size() && lus[ecrite.find('i')] == 'i';
}

// « A(i) = [] » efface la case : « In assigning to a sliced variable, the right
// side of the assignment cannot be [] or '', because these operators attempt to
// delete elements » (Sliced Variables). « C{i} = [] » n'efface rien.
bool efface(const Noeud& n, const NoeudPtr& cible) {
    if (!cible || cible->type != TypeN::Acces || cible->acces.empty() ||
        cible->acces.back().genre != '(' || n.enfants.empty() || !n.enfants[0])
        return false;
    const Noeud& valeur = *n.enfants[0];
    return (valeur.type == TypeN::Matrice && valeur.rangees.empty()) ||
           (valeur.type == TypeN::Litteral && valeur.texte.empty());
}

// X reçoit une valeur neuve, sans « X = » : la variable d'une boucle « for »,
// celle d'un « catch ». C'est une temporaire, que chaque tour retrouve effacée.
void naitre(Analyse& a, const std::string& nom) {
    Usage& u = a.acceder(nom);
    if (!u.vue) {
        u.vue = u.premierEstEcriture = u.neeDansLeCorps = true;
        u.neeSousCondition = a.conditions > 0;
    }
    u.ecritEntier = u.ecritAutre = true;
}

// L'affectation « X = X op expr » ou « X = expr op X » : réduction.
std::string operateurReductionDe(const Noeud& n, const std::string& nom) {
    if (n.cibles.size() != 1 || n.cibles[0]->type != TypeN::Ident) return {};
    if (n.cibles[0]->texte != nom) return {};
    if (n.enfants.empty()) return {};
    const NoeudPtr& e = n.enfants[0];
    auto estNom = [&](const NoeudPtr& x) {
        return x && x->type == TypeN::Ident && x->texte == nom;
    };
    if (e->type == TypeN::OpBinaire && e->enfants.size() == 2) {
        static const std::vector<std::string> associatifs = {"+", "*", ".*", "&", "|"};
        if (std::find(associatifs.begin(), associatifs.end(), e->texte) == associatifs.end())
            return {};
        if (estNom(e->enfants[0])) return e->texte;
        // « X = expr * X » : le produit matriciel ne commute pas, la
        // contribution de l'itération passe devant (marque « < »).
        if (estNom(e->enfants[1])) return e->texte == "*" ? "*<" : e->texte;
        return {};
    }
    if (e->type == TypeN::Matrice) {
        // « v = [v, x] » ou « v = [v; x] » : concaténation, associative mais
        // non commutative. « v = [x, v] » ajoute devant (marque « < »). La
        // variable doit être en tête ou en queue, et une seule fois.
        int occurrences = 0;
        for (const auto& r : e->rangees)
            for (const auto& x : r)
                if (estNom(x)) ++occurrences;
        if (occurrences != 1 || e->rangees.empty()) return {};
        if (e->rangees.size() == 1) {
            const auto& r = e->rangees[0];
            if (r.size() < 2) return {};
            if (estNom(r.front())) return ",";
            if (estNom(r.back())) return ",<";
            return {};
        }
        const auto& tete = e->rangees.front();
        const auto& queue = e->rangees.back();
        if (tete.size() == 1 && estNom(tete[0])) return ";";
        if (queue.size() == 1 && estNom(queue[0])) return ";<";
        return {};
    }
    if (e->type == TypeN::Acces && !e->enfants.empty() &&
        e->enfants[0]->type == TypeN::Ident && !e->acces.empty()) {
        static const std::vector<std::string> fonctions = {"min", "max", "plus", "times"};
        const std::string& f = e->enfants[0]->texte;
        if (std::find(fonctions.begin(), fonctions.end(), f) != fonctions.end())
            for (const auto& a : e->acces[0].args)
                if (estNom(a)) return f;
    }
    return {};
}

void parcourir(const NoeudPtr& n, Analyse& a, const std::string& variableBoucle);
void parcourirNoeud(const NoeudPtr& n, Analyse& a, const std::string& variableBoucle);

void lire(const NoeudPtr& n, Analyse& a, const std::string& variableBoucle) {
    if (!n) return;
    if (n->type == TypeN::Ident) {
        if (a.estParametre(n->texte)) return;
        Usage& u = a.acceder(n->texte);
        u.lectures.emplace_back();
        if (!u.vue) { u.vue = true; u.premierEstEcriture = false; }
        if (!u.ecritTranche && !u.ecritReduction && !u.ecritAutre) u.luAvantEcrit = true;
        return;
    }
    if (n->type == TypeN::Acces && !n->enfants.empty() &&
        n->enfants[0]->type == TypeN::Ident) {
        if (!a.estParametre(n->enfants[0]->texte)) {
            Usage& u = a.acceder(n->enfants[0]->texte);
            u.lectures.push_back(indicesDe(n, variableBoucle));
            if (!u.vue) { u.vue = true; u.premierEstEcriture = false; }
            if (!u.ecritTranche && !u.ecritReduction && !u.ecritAutre) u.luAvantEcrit = true;
        }
        for (const auto& acc : n->acces)
            for (const auto& e : acc.args) lire(e, a, variableBoucle);
        return;
    }
    parcourir(n, a, variableBoucle);
}

// Parcours dans l'ordre du programme : c'est cet ordre qui distingue une
// variable temporaire (écrite d'abord) d'une réduction (lue d'abord).
void parcourir(const NoeudPtr& n, Analyse& a, const std::string& variableBoucle) {
    if (!n) return;
    const bool condition = n->type == TypeN::Si || n->type == TypeN::Choix ||
                           n->type == TypeN::Pour || n->type == TypeN::TantQue ||
                           n->type == TypeN::FaireJusqua || n->type == TypeN::Essayer;
    a.conditions += condition;
    parcourirNoeud(n, a, variableBoucle);
    a.conditions -= condition;
}

void parcourirNoeud(const NoeudPtr& n, Analyse& a, const std::string& variableBoucle) {
    switch (n->type) {
        case TypeN::Anonyme: {
            const std::size_t avant = a.parametres.size();
            a.parametres.insert(a.parametres.end(), n->noms.begin(), n->noms.end());
            // « @(i) A(i) » ne lit pas la case de l'itération i.
            const std::string boucle =
                a.estParametre(variableBoucle) ? std::string() : variableBoucle;
            for (const auto& e : n->enfants) lire(e, a, boucle);
            a.parametres.resize(avant);
            return;
        }
        case TypeN::Affectation: {
            for (const auto& e : n->enfants) lire(e, a, variableBoucle);
            for (const auto& c : n->cibles) {
                char genre;
                std::string nom = cibleDe(c, genre);
                if (nom.empty()) {
                    if (c && c->type != TypeN::Ident) a.inconnu = true;
                    continue;
                }
                if (c->type == TypeN::Acces)
                    for (const auto& acc : c->acces)
                        for (const auto& e : acc.args) lire(e, a, variableBoucle);
                Usage& u = a.acceder(nom);
                (genre == 0 ? u.ecritEntier : genre == '.' ? u.ecritChamp : u.ecritIndices) = true;
                // Écrire une partie de X demande le X d'avant ; sauf en
                // tranches, où chaque itération n'écrit que sa case.
                const std::string tranche =
                    efface(*n, c) ? std::string() : trancheDe(c, variableBoucle);
                const bool neuve = genre == 0 || !tranche.empty();
                if (!u.vue) {
                    u.vue = true;
                    u.premierEstEcriture = neuve;
                    u.neeDansLeCorps = genre == 0;
                    u.neeSousCondition = a.conditions > 0;
                }
                if (genre != 0) {
                    if (!tranche.empty() && (u.tranche.empty() || u.tranche == tranche)) {
                        u.ecritTranche = true;
                        u.tranche = tranche;
                    } else {
                        // Indexation par autre chose : la variable est lue
                        // puis réécrite, donc partagée entre itérations.
                        u.luAvantEcrit = true;
                        u.ecritAutre = true;
                        u.ecritIndexe = true;
                    }
                } else {
                    std::string op = operateurReductionDe(*n, nom);
                    // Deux formes différentes pour la même variable ([v, x]
                    // puis [x, v]) ne font pas une réduction.
                    if (!op.empty() && !u.operateur.empty() && u.operateur != op) op.clear();
                    if (!op.empty()) {
                        u.ecritReduction = true;
                        u.operateur = op;
                        u.luAvantEcrit = true;
                    } else {
                        u.ecritAutre = true;
                    }
                }
            }
            return;
        }
        case TypeN::Pour: {
            if (!n->enfants.empty()) lire(n->enfants[0], a, variableBoucle);
            for (const auto& c : n->cibles) {
                char genre;
                std::string nom = cibleDe(c, genre);
                if (nom.empty()) continue;
                if (genre == 0) {
                    naitre(a, nom);
                    continue;
                }
                // « for s.k = ... » n'écrit qu'une partie de la variable.
                Usage& u = a.acceder(nom);
                u.vue = u.luAvantEcrit = u.ecritAutre = u.ecritIndexe = true;
                (genre == '.' ? u.ecritChamp : u.ecritIndices) = true;
            }
            if (n->enfants.size() > 1) parcourir(n->enfants[1], a, variableBoucle);
            return;
        }
        case TypeN::Essayer: {
            for (std::size_t k = 0; k < n->enfants.size(); ++k) {
                if (k == 1 && !n->drapeau && !n->texte.empty()) naitre(a, n->texte);
                parcourir(n->enfants[k], a, variableBoucle);
            }
            return;
        }
        case TypeN::Global:
        case TypeN::Persistant:
            a.inconnu = true;
            return;
        case TypeN::Ident:
        case TypeN::Acces:
            lire(n, a, variableBoucle);
            return;
        default:
            if (n->chaine > CHAINE_LONGUE) {
                std::vector<const Noeud*> maillons;
                parcourir(descendreChaine(n, maillons), a, variableBoucle);
                for (std::size_t k = maillons.size(); k-- > 0;)
                    if (maillons[k]->enfants.size() > 1)
                        parcourir(maillons[k]->enfants[1], a, variableBoucle);
                return;
            }
            for (const auto& c : n->cibles) lire(c, a, variableBoucle);
            for (const auto& e : n->enfants) parcourir(e, a, variableBoucle);
            for (const auto& r : n->rangees)
                for (const auto& e : r) parcourir(e, a, variableBoucle);
            for (const auto& acc : n->acces)
                for (const auto& e : acc.args) parcourir(e, a, variableBoucle);
            return;
    }
}

}  // namespace

int taillePool() { return tailleDemandee; }
void definirTaillePool(int n) { tailleDemandee = n; }

// Combien d'ouvriers prendre pour une boucle, un bloc spmd, un parfeval.
static int ouvriersVoulus() {
    if (dansIsole) return 1;
    return std::max(1, taillePool() > 0 ? taillePool() : coeursDisponibles());
}

int coeursDisponibles() {
    unsigned n = std::thread::hardware_concurrency();
    return n == 0 ? 1 : (int)n;
}

// « Inside the body of a parfor-loop, the ans variable is classified as a
// temporary variable » (Temporary Variables) : toute expression sans cible
// l'écrit.
static const std::string nomReponse = "ans";

// Une variable que le corps ne remplace jamais : l'ouvrier en reçoit une
// copie et n'en rend rien. Changer une propriété d'un objet « handle », ou une
// entrée d'une containers.Map, change l'objet de l'ouvrier, pas la variable.
static bool diffusee(const Interpreteur& it, const std::string& nom, const Usage& u) {
    if (!it.existeVariable(nom) || u.ecritEntier) return false;
    if (!u.ecritChamp && !u.ecritIndices) return true;
    const Valeur v = it.lireVariable(nom);
    return v.poigneeObjet && !v.tableauPoignees() && (it.estCarte(v) || !u.ecritIndices);
}

PlanParfor analyserParfor(const NoeudPtr& boucle, const std::string& variableBoucle,
                          const Interpreteur& it) {
    PlanParfor plan;
    plan.variableBoucle = variableBoucle;
    const NoeudPtr& corps = boucle->enfants.size() > 1 ? boucle->enfants[1] : nullptr;
    if (!corps) {
        plan.raison = "corps vide";
        return plan;
    }
    Analyse a;
    Usage& boucleVar = a.acceder(variableBoucle);
    boucleVar.vue = true;
    boucleVar.premierEstEcriture = true;
    boucleVar.ecritAutre = true;   // la variable de boucle est donnée
    parcourir(corps, a, variableBoucle);
    for (const auto& nom : a.ordre) {
        if (nom == variableBoucle || nom == nomReponse) continue;
        const Usage& u = a.usages.at(nom);
        if (diffusee(it, nom, u)) plan.diffusees.push_back(nom);
        else if (u.ecritTranche || u.ecritReduction || u.ecritAutre) plan.ecrites.push_back(nom);
    }
    plan.ecrites.push_back(variableBoucle);
    if (a.inconnu) {
        plan.raison = "variable globale, persistante ou cible d'affectation non classable";
        return plan;
    }
    // Les temporaires se disent toutes, même quand une autre variable empêche
    // de répartir la boucle : elle tourne alors sur place, et les efface aussi.
    plan.temporaires.push_back(nomReponse);
    auto refuser = [&plan](std::string raison) {
        if (plan.raison.empty()) plan.raison = std::move(raison);
    };
    for (const auto& nom : a.ordre) {
        if (nom == variableBoucle || nom == nomReponse) continue;
        const Usage& u = a.usages.at(nom);
        if (diffusee(it, nom, u)) continue;
        // Lue seulement, et ce n'est pas une variable : un nom de fonction,
        // que le travailleur résoudra tout seul.
        if (!u.ecritTranche && !u.ecritReduction && !u.ecritAutre) continue;
        if (u.neeDansLeCorps) {
            // « t = zeros(1, 3); t(j) = ... » : la variable naît et meurt
            // dans l'itération, c'est une temporaire, quoi qu'il advienne.
            plan.temporaires.push_back(nom);
            continue;
        }
        if (u.ecritIndexe) {
            refuser("la variable « " + nom + " » est écrite à un indice qui n'est pas la "
                    "variable de boucle, ou perd des éléments");
            continue;
        }
        if (u.ecritTranche && !u.ecritReduction && !u.ecritAutre) {
            for (const auto& lus : u.lectures)
                if (!dansLaTranche(lus, u.tranche))
                    refuser("la variable « " + nom + " » est lue hors de sa tranche");
            // Une classe qui redéfinit ses indices, table par exemple.
            if (it.existeVariable(nom)) {
                const Valeur v = it.lireVariable(nom);
                if (v.classe == Classe::Objet && !v.poigneeObjet)
                    refuser("la variable « " + nom + " » est un objet de classe valeur");
            }
            plan.tranches.push_back({nom, u.tranche});
            continue;
        }
        if (u.premierEstEcriture) {
            // Écrite avant toute lecture : la variable naît et meurt dans
            // l'itération, c'est une temporaire, quoi qu'il advienne ensuite.
            plan.temporaires.push_back(nom);
            continue;
        }
        if (u.ecritReduction && !u.ecritTranche && !u.ecritAutre) {
            plan.reductions.push_back(nom);
            plan.operateurReduction[nom] = u.operateur;
            continue;
        }
        refuser("la variable « " + nom + " » n'est ni en tranches ni réduite");
    }
    plan.utilisable = plan.raison.empty();
    return plan;
}

namespace {

// Combine deux valeurs selon l'opérateur de réduction retenu.
Valeur combiner(Interpreteur& it, const std::string& op, const Valeur& a, const Valeur& b) {
    if (op == ",") return concatener({a, b}, 1);
    if (op == ";") return concatener({a, b}, 0);
    if (op == "min" || op == "max") {
        auto r = it.appeler(op, {a, b}, 1);
        return r.empty() ? a : r[0];
    }
    if (op == "plus") return operationBinaire("+", a, b);
    if (op == "times") return operationBinaire(".*", a, b);
    return operationBinaire(op, a, b);
}

// Une réduction dont le résultat dépend de l'ordre des itérations : la
// concaténation et le produit matriciel. Les autres opérateurs admis
// commutent.
bool reductionOrdonnee(const std::string& op) {
    return !op.empty() && (op[0] == ',' || op[0] == ';' || op[0] == '*');
}

// Élément neutre de chaque opérateur de réduction : le travailleur part de
// là. Une réduction qui commute se combine ensuite d'un travailleur à
// l'autre ; une réduction ordonnée repart du neutre à chaque itération, et
// l'hôte remet les contributions dans l'ordre des itérations.
Valeur elementNeutre(std::string op) {
    if (!op.empty() && op.back() == '<') op.pop_back();
    if (op == "+" || op == "plus") return Valeur::scalaire(0.0);
    if (op == "*" || op == ".*" || op == "times") return Valeur::scalaire(1.0);
    if (op == "&") return Valeur::booleen(true);
    if (op == "|") return Valeur::booleen(false);
    if (op == "," || op == ";") return Valeur::vide();
    if (op == "min") return Valeur::scalaire(std::numeric_limits<double>::infinity());
    if (op == "max") return Valeur::scalaire(-std::numeric_limits<double>::infinity());
    return Valeur::vide();
}

// Les fonctions locales du fichier qui lance le travail : comme sous
// MATLAB, le corps d'un parfor ou d'un spmd peut appeler une sous-fonction
// du script ou de la fonction qui le contient. Le travailleur, interprète
// neuf, ne les connaîtrait pas ; on lui en donne la table. Les références
// sont faibles ; l'hôte fait vivre leurs groupes.
std::shared_ptr<FonctionUtilisateur> fonctionsDeLAppelant(const Interpreteur& it) {
    const Portee& p = it.portee();
    // Ce qu'importe l'appelant, et celles qui l'englobent, vaut aussi dans le
    // corps de la boucle.
    std::vector<std::string> importations;
    for (const Portee* q = &p; q; q = q->englobante.get())
        if (q->importations)
            importations.insert(importations.begin(), q->importations->begin(),
                                q->importations->end());
    const bool locales = p.fonction && !p.fonction->voisines.empty();
    if (!locales && importations.empty()) return nullptr;
    auto hote = std::make_shared<FonctionUtilisateur>();
    if (!importations.empty())
        hote->importations =
            std::make_shared<const std::vector<std::string>>(std::move(importations));
    if (!locales) return hote;
    hote->nom = p.fonction->nom;
    hote->fichier = p.fonction->fichier;
    hote->voisines = p.fonction->voisines;
    // parfeval n'attend pas : l'hôte fait vivre les groupes de fonctions
    // tant qu'un travailleur peut encore les appeler.
    if (auto groupe = p.fonction->groupe.lock()) hote->groupesPossedes.push_back(groupe);
    for (const auto& g : p.fonction->groupesPossedes) hote->groupesPossedes.push_back(g);
    return hote;
}

void installerHote(Interpreteur& ouvrier, const std::shared_ptr<FonctionUtilisateur>& hote) {
    if (!hote) return;
    ouvrier.porteeBase().importations = hote->importations;
    if (!hote->voisines.empty()) ouvrier.porteeBase().fonction = hote;
}

// « the random numbers generated on each worker in a parfor loop are
// different from each other and from the random numbers generated on the
// client » (Control Random Number Streams on Workers), et une boucle refaite
// en tire d'autres : chaque ouvrier part d'un état à lui, que remplit son
// rang parmi tous ceux du programme. Un interpréteur neuf a sinon la graine 0.
void semer(Interpreteur& ouvrier) {
    static std::atomic<std::uint64_t> rangs{0};
    const std::uint64_t rang = ++rangs;
    std::seed_seq graine{0x6D61746Cu, (std::uint32_t)rang, (std::uint32_t)(rang >> 32)};
    std::array<std::uint32_t, 625> etat{};
    graine.generate(etat.begin(), etat.end() - 1);
    etat[624] = 624;   // tous les mots sont à tirer
    ouvrier.generateur.restaurer(etat);
}

// Ce qu'un ouvrier rend, emballé chez lui : NOMS dit à qui vont les valeurs.
struct Envoi {
    std::size_t iteration = 0;
    std::vector<std::string> noms;
    Colis colis;
};

// Les indices de la case d'une itération : X(i), X(i, :), X(:, i)...
std::vector<Valeur> indicesTranche(const PlanParfor::Tranche& t, const Valeur& iteration) {
    std::vector<Valeur> indices;
    for (char c : t.indices) indices.push_back(c == 'i' ? iteration : Valeur::texte(":"));
    return indices;
}

// Vrai si V a cette case. L'ouvrier qui n'a rien écrit au-delà de ce que
// l'appelant lui a envoyé n'y a rien à rendre. Une itération est un nombre, ou
// toute une colonne : « parfor k = (1:3)' » n'en fait qu'une, comme « for ».
bool aLaCase(const Valeur& v, const PlanParfor::Tranche& t, const Valeur& iteration) {
    const std::size_t place = t.indices.find('i');
    double etendue = place < v.dims.size() ? v.dims[place] : 1;
    // Le dernier indice parcourt ce qui reste de dimensions.
    if (place + 1 == t.indices.size())
        for (std::size_t d = place + 1; d < v.dims.size(); ++d) etendue *= v.dims[d];
    return !iteration.re.empty() &&
           std::all_of(iteration.re.begin(), iteration.re.end(),
                       [etendue](double i) { return i >= 1 && i <= etendue; });
}

// Les TRANCHES d'une itération et les variables NOMS de l'ouvrier, dans
// l'état où elles sont maintenant : ce que l'itération suivante fait d'un
// objet ne change pas ce qui est rendu.
Envoi envoyer(Interpreteur& ouvrier, const std::vector<std::string>& noms,
              const std::vector<PlanParfor::Tranche>& tranches = {}, std::size_t rang = 0,
              const Valeur& iteration = {}) {
    Envoi envoi;
    envoi.iteration = rang;
    std::vector<Valeur> valeurs;
    for (const auto& t : tranches) {
        if (!ouvrier.existeVariable(t.nom)) continue;
        const Valeur v = ouvrier.lireVariable(t.nom);
        if (!aLaCase(v, t, iteration)) continue;
        std::vector<Valeur> indices = indicesTranche(t, iteration);
        envoi.noms.push_back(t.nom);
        valeurs.push_back(ouvrier.indexer(v, indices, '('));
    }
    for (const auto& nom : noms) {
        if (!ouvrier.existeVariable(nom)) continue;
        envoi.noms.push_back(nom);
        valeurs.push_back(ouvrier.lireVariable(nom));
    }
    envoi.colis = emballer(valeurs);
    return envoi;
}

// Les variables de l'appelant que le corps lit, dans leur ordre.
std::vector<Valeur> valeursDe(const Interpreteur& it, const std::vector<std::string>& noms) {
    std::vector<Valeur> valeurs;
    valeurs.reserve(noms.size());
    for (const auto& nom : noms) valeurs.push_back(it.lireVariable(nom));
    return valeurs;
}

using Drapeau = std::shared_ptr<std::atomic<bool>>;
Drapeau drapeauLeve() { return std::make_shared<std::atomic<bool>>(true); }

void recevoir(Interpreteur& ouvrier, const std::vector<std::string>& noms, Colis colis,
              const Drapeau& muets = drapeauLeve()) {
    std::vector<Valeur> valeurs = deballer(ouvrier, std::move(colis), muets);
    for (std::size_t k = 0; k < noms.size(); ++k)
        ouvrier.ecrireVariable(noms[k], std::move(valeurs[k]));
}

// La tranche d'une variable CIBLE de l'appelant, pour une itération.
void poserCase(Interpreteur& it, Valeur& cible, const PlanParfor::Tranche& t,
               const Valeur& iteration, const Valeur& valeur) {
    std::vector<Valeur> indices = indicesTranche(t, iteration);
    cible = it.ecrireIndex(std::move(cible), indices, valeur, '(');
}

struct ResultatTravailleur {
    // Une itération : les cases des tranches, puis les réductions ordonnées.
    std::vector<Envoi> iterations;
    Envoi reductions;
    std::string erreur;
    std::string identifiant;
};

}  // namespace

OuvrierSurPlace::OuvrierSurPlace(Interpreteur& it, const std::vector<std::string>& recues,
                                 std::vector<std::string> temporaires)
    : it_(it), temporaires_(std::move(temporaires)), muets_(drapeauLeve()) {
    for (const auto& nom : temporaires_) retenir(nom);
    recevoirCopies(recues);
}

OuvrierSurPlace::OuvrierSurPlace(Interpreteur& it, const PlanParfor& plan)
    : it_(it), temporaires_(plan.temporaires), muets_(drapeauLeve()) {
    for (const auto& nom : temporaires_) retenir(nom);
    // Ce que le corps écrit sans que ce soit une temporaire reste écrit s'il
    // va au bout, que la boucle soit classable ou non.
    for (const auto& nom : plan.ecrites)
        if (avant_.count(nom) == 0) {
            retenir(nom);
            rendues_.push_back(nom);
        }
    std::vector<std::string> recues = plan.diffusees;
    if (plan.utilisable) {
        tranches_ = plan.tranches;
        for (const auto& t : tranches_)
            if (it.existeVariable(t.nom)) recues.push_back(t.nom);
    }
    recevoirCopies(recues);
}

void OuvrierSurPlace::retenir(const std::string& nom) {
    Avant avant;
    avant.existe = it_.existeVariable(nom);
    if (avant.existe) avant.valeur = it_.lireVariable(nom);
    const Portee& p = it_.portee();
    avant.globale = p.globales.count(nom) > 0;
    const auto lien = p.liensPersistants.find(nom);
    if (lien != p.liensPersistants.end()) avant.persistante = lien->second;
    avant_.emplace(nom, std::move(avant));
}

// Seul un objet a besoin d'une copie : le reste se copie à l'écriture.
void OuvrierSurPlace::recevoirCopies(const std::vector<std::string>& noms) {
    std::vector<Valeur> valeurs;
    for (const auto& nom : noms) {
        Valeur v = it_.lireVariable(nom);
        if (!designeUnObjet(v)) continue;
        retenir(nom);
        copiees_.push_back(nom);
        valeurs.push_back(std::move(v));
    }
    if (!copiees_.empty()) recevoir(it_, copiees_, emballer(valeurs), muets_);
}

void OuvrierSurPlace::commencerTour() {
    for (const auto& nom : temporaires_) it_.effacerVariable(nom);
    it_.executerNettoyages();
}

void OuvrierSurPlace::reussir(const std::vector<Valeur>& iterations) {
    for (const auto& t : tranches_) {
        // Les cases des itérations sont celles de l'ouvrier ; les autres
        // désignent toujours les objets de l'appelant.
        if (std::find(copiees_.begin(), copiees_.end(), t.nom) == copiees_.end()) continue;
        const Valeur rendue = it_.lireVariable(t.nom);
        Valeur cible = avant_.at(t.nom).valeur;
        for (const auto& i : iterations) {
            if (!aLaCase(rendue, t, i)) continue;
            std::vector<Valeur> indices = indicesTranche(t, i);
            poserCase(it_, cible, t, i, it_.indexer(rendue, indices, '('));
        }
        it_.ecrireVariable(t.nom, std::move(cible));
    }
    for (const auto& nom : rendues_) avant_.erase(nom);
}

OuvrierSurPlace::~OuvrierSurPlace() {
    for (auto& a : avant_) {
        it_.effacerVariable(a.first);
        // effacerVariable a coupé ces liens, sans toucher à ce qu'ils désignent.
        if (a.second.globale) it_.portee().globales.insert(a.first);
        if (!a.second.persistante.empty())
            it_.portee().liensPersistants[a.first] = a.second.persistante;
        if (a.second.existe) it_.ecrireVariable(a.first, std::move(a.second.valeur));
    }
    // Ce que le corps a créé se détruit pendant que les copies qu'il désigne
    // sont encore muettes ; celles que l'appelant a reçues sont ensuite des
    // objets comme les autres.
    it_.executerNettoyages();
    *muets_ = false;
}

bool executerParforParallele(Interpreteur& it, const NoeudPtr& boucle,
                             const std::vector<Valeur>& iterations, const PlanParfor& plan) {
    if (!plan.utilisable) return false;
    const NoeudPtr& corps = boucle->enfants[1];
    std::size_t n = iterations.size();
    int travailleurs = (int)std::min<std::size_t>((std::size_t)ouvriersVoulus(), n);
    if (travailleurs < 2 || n < 2) return false;

    // Chaque travailleur reçoit les siennes, d'un seul colis : deux variables
    // qui désignaient le même objet en désignent encore un seul chez lui. Les
    // variables en tranches partent aussi : « A(i) = A(i) + 1 » lit la case
    // de l'appelant, et une itération qui n'écrit pas la sienne la rend telle
    // quelle (« Sliced Variables »).
    std::vector<std::string> recues = plan.diffusees;
    for (const auto& t : plan.tranches)
        if (it.existeVariable(t.nom)) recues.push_back(t.nom);
    const std::vector<Valeur> envoyees = valeursDe(it, recues);

    std::string racine = it.racineToolbox();
    std::vector<std::string> chemins = it.chemin();
    auto hote = fonctionsDeLAppelant(it);
    const auto couverture = it.profil.couverture;
    const std::string fichier = couverture ? it.fichierDuCode() : std::string();

    // Les itérations se distribuent à la demande : un travailleur ne fait
    // pas une suite d'itérations contiguës. Une concaténation ou un produit
    // matriciel accumulés par travailleur sortiraient donc dans le désordre
    // (« [v, k] » rendait 2 11 3 4 8...) : pour ceux-là, chaque itération
    // part du neutre et rend sa contribution, que l'hôte remet en ordre.
    std::vector<std::string> ordonnees, commutatives;
    for (const auto& nom : plan.reductions)
        (reductionOrdonnee(plan.operateurReduction.at(nom)) ? ordonnees : commutatives)
            .push_back(nom);

    std::vector<ResultatTravailleur> resultats((std::size_t)travailleurs);
    std::atomic<std::size_t> prochaine{0};

    JournalOuvriers journal(it);
    auto tache = [&](int rang) {
        ResultatTravailleur& sortie = resultats[(std::size_t)rang];
        std::ostringstream texte, avis;
        try {
            Interpreteur ouvrier;
            ouvrier.installerBibliotheque();
            ouvrier.definirRacineToolbox(racine);
            semer(ouvrier);
            installerHote(ouvrier, hote);
            ouvrier.profil.couvrir(couverture, fichier);
            ouvrier.ajouterChemins(chemins, true);   // une seule indexation
            ouvrier.definirSortie(&texte);
            ouvrier.definirErreurSortie(&avis);
            recevoir(ouvrier, recues, emballer(envoyees));
            // Chaque réduction démarre à son élément neutre : la valeur qui
            // précédait la boucle est réintégrée une seule fois, à la fin.
            for (const auto& nom : plan.reductions)
                ouvrier.ecrireVariable(nom, elementNeutre(plan.operateurReduction.at(nom)));
            bool aTravaille = false;
            for (;;) {
                std::size_t k = prochaine.fetch_add(1);
                if (k >= n) break;
                aTravaille = true;
                for (const auto& nom : plan.temporaires) ouvrier.effacerVariable(nom);
                for (const auto& nom : ordonnees)
                    ouvrier.ecrireVariable(nom, elementNeutre(plan.operateurReduction.at(nom)));
                ouvrier.ecrireVariable(plan.variableBoucle, iterations[k]);
                ouvrier.executerBloc(corps);
                journal.deposer(texte, avis);
                sortie.iterations.push_back(
                    envoyer(ouvrier, ordonnees, plan.tranches, k, iterations[k]));
            }
            if (aTravaille) sortie.reductions = envoyer(ouvrier, commutatives);
        } catch (const ErreurMatlab& e) {
            sortie.erreur = e.message;
            sortie.identifiant = e.identifiant;
        } catch (const std::exception& e) {
            sortie.erreur = e.what();
        } catch (...) {
            sortie.erreur = "Unhandled error on a parallel worker.";
        }
        journal.deposer(texte, avis);
    };

    lancerTravailleurs(travailleurs, journal, tache);

    for (const auto& r : resultats)
        if (!r.erreur.empty())
            erreur(r.identifiant.empty() ? "MATLAB:parfor:workerError" : r.identifiant,
                   r.erreur);

    // Les écritures reviennent dans l'ordre des itérations : le résultat est
    // celui de la boucle séquentielle, quel que soit l'ordre d'exécution.
    std::vector<Envoi> envois;
    for (auto& r : resultats)
        envois.insert(envois.end(), std::make_move_iterator(r.iterations.begin()),
                      std::make_move_iterator(r.iterations.end()));
    std::sort(envois.begin(), envois.end(),
              [](const Envoi& a, const Envoi& b) { return a.iteration < b.iteration; });
    std::map<std::string, std::vector<std::pair<std::size_t, Valeur>>> rendus;
    for (auto& e : envois) {
        std::vector<Valeur> valeurs = deballer(it, std::move(e.colis));
        for (std::size_t j = 0; j < valeurs.size(); ++j)
            rendus[e.noms[j]].emplace_back(e.iteration, std::move(valeurs[j]));
    }
    for (const auto& t : plan.tranches) {
        Valeur cible = it.existeVariable(t.nom) ? it.lireVariable(t.nom) : Valeur::vide();
        for (const auto& c : rendus[t.nom])
            poserCase(it, cible, t, iterations[c.first], c.second);
        it.ecrireVariable(t.nom, std::move(cible));
    }
    for (const auto& nom : ordonnees) {
        const std::string& op = plan.operateurReduction.at(nom);
        const auto& parts = rendus[nom];
        // La suite des opérandes, comme la boucle séquentielle les aurait
        // combinés : la valeur d'avant puis les itérations dans l'ordre, ou,
        // quand la contribution passe devant, les itérations à rebours puis
        // la valeur d'avant.
        std::vector<Valeur> operandes;
        const bool devant = op.back() == '<';
        if (!devant && it.existeVariable(nom)) operandes.push_back(it.lireVariable(nom));
        if (devant)
            for (auto p = parts.rbegin(); p != parts.rend(); ++p) operandes.push_back(p->second);
        else
            for (const auto& p : parts) operandes.push_back(p.second);
        if (devant && it.existeVariable(nom)) operandes.push_back(it.lireVariable(nom));
        if (operandes.empty()) continue;
        Valeur resultat;
        if (op[0] == ',' || op[0] == ';') {
            // D'un seul tenant : concaténer deux à deux recopierait le tout
            // à chaque itération.
            resultat = concatener(operandes, op[0] == ',' ? 1 : 0);
        } else {
            resultat = operandes[0];
            for (std::size_t k = 1; k < operandes.size(); ++k)
                resultat = operationBinaire("*", resultat, operandes[k]);
        }
        it.ecrireVariable(nom, std::move(resultat));
    }
    std::vector<std::map<std::string, Valeur>> partielles;
    for (auto& r : resultats) {
        std::vector<Valeur> valeurs = deballer(it, std::move(r.reductions.colis));
        std::map<std::string, Valeur> parNom;
        for (std::size_t j = 0; j < valeurs.size(); ++j)
            parNom[r.reductions.noms[j]] = std::move(valeurs[j]);
        partielles.push_back(std::move(parNom));
    }
    for (const auto& nom : commutatives) {
        Valeur accumulateur;
        bool premier = true;
        if (it.existeVariable(nom)) {
            accumulateur = it.lireVariable(nom);
            premier = false;
        }
        for (const auto& r : partielles) {
            auto p = r.find(nom);
            if (p == r.end()) continue;
            if (premier) {
                accumulateur = p->second;
                premier = false;
            } else {
                accumulateur = combiner(it, plan.operateurReduction.at(nom), accumulateur,
                                        p->second);
            }
        }
        if (!premier) it.ecrireVariable(nom, std::move(accumulateur));
    }
    return true;
}

// --- spmd -----------------------------------------------------------------

bool executerSpmd(Interpreteur& it, const NoeudPtr& bloc) {
    if (!bloc) return false;
    int travailleurs = ouvriersVoulus();
    Analyse a;
    parcourir(bloc, a, std::string());
    if (a.inconnu) return false;
    std::vector<std::string> diffusees, ecrites;
    for (const auto& nom : a.ordre) {
        const Usage& u = a.usages.at(nom);
        bool ecrite = u.ecritTranche || u.ecritReduction || u.ecritAutre;
        if (ecrite) ecrites.push_back(nom);
        // « if labindex > 1, x = ...; end » : l'ouvrier qui n'écrit pas x
        // garde la valeur de l'appelant.
        if ((!u.premierEstEcriture || u.neeSousCondition) && it.existeVariable(nom))
            diffusees.push_back(nom);
    }
    if (travailleurs < 2) {
        // Un seul travailleur : le bloc s'exécute sur place, et les
        // variables écrites deviennent des Composite à une case. Il y
        // travaille sur des copies des objets, comme les autres.
        std::vector<Valeur> composites;
        {
            std::vector<std::string> siennes = ecrites;
            siennes.insert(siennes.end(), {"labindex", "numlabs"});
            const OuvrierSurPlace surPlace(it, diffusees, siennes);
            for (const auto& nom : siennes)
                if (std::find(diffusees.begin(), diffusees.end(), nom) == diffusees.end())
                    it.effacerVariable(nom);
            it.ecrireVariable("labindex", Valeur::scalaire(1.0));
            it.ecrireVariable("numlabs", Valeur::scalaire(1.0));
            it.executerBloc(bloc);
            for (const auto& nom : ecrites) {
                composites.push_back(Valeur::celluleDims({1, 1}));
                if (it.existeVariable(nom))
                    composites.back().cellules[0] = it.lireVariable(nom);
            }
        }
        // L'appelant a retrouvé ses variables : les Composite prennent la
        // place de celles que le bloc a écrites.
        for (std::size_t k = 0; k < ecrites.size(); ++k)
            it.ecrireVariable(ecrites[k], std::move(composites[k]));
        return true;
    }
    const std::vector<Valeur> valeursDiffusees = valeursDe(it, diffusees);
    std::string racine = it.racineToolbox();
    std::vector<std::string> chemins = it.chemin();
    auto hote = fonctionsDeLAppelant(it);
    const auto couverture = it.profil.couverture;
    const std::string fichier = couverture ? it.fichierDuCode() : std::string();
    std::vector<Envoi> sorties((std::size_t)travailleurs);
    std::vector<std::string> erreurs((std::size_t)travailleurs);
    JournalOuvriers journal(it);
    auto tache = [&](int rang) {
        std::ostringstream texte, avis;
        try {
            Interpreteur ouvrier;
            ouvrier.installerBibliotheque();
            ouvrier.definirRacineToolbox(racine);
            semer(ouvrier);
            installerHote(ouvrier, hote);
            ouvrier.profil.couvrir(couverture, fichier);
            ouvrier.ajouterChemins(chemins, true);   // une seule indexation
            ouvrier.definirSortie(&texte);
            ouvrier.definirErreurSortie(&avis);
            recevoir(ouvrier, diffusees, emballer(valeursDiffusees));
            ouvrier.ecrireVariable("labindex", Valeur::scalaire((double)rang + 1));
            ouvrier.ecrireVariable("numlabs", Valeur::scalaire((double)travailleurs));
            ouvrier.executerBloc(bloc);
            sorties[(std::size_t)rang] = envoyer(ouvrier, ecrites);
        } catch (const ErreurMatlab& e) {
            erreurs[(std::size_t)rang] = e.message;
        } catch (const std::exception& e) {
            erreurs[(std::size_t)rang] = e.what();
        }
        journal.deposer(texte, avis, "Worker " + std::to_string(rang + 1) + ":\n");
    };
    lancerTravailleurs(travailleurs, journal, tache);
    for (const auto& e : erreurs)
        if (!e.empty()) erreur("MATLAB:spmd:workerError", e);
    std::map<std::string, Valeur> composites;
    for (const auto& nom : ecrites)
        composites[nom] = Valeur::celluleDims({1, travailleurs});
    for (std::size_t r = 0; r < sorties.size(); ++r) {
        std::vector<Valeur> valeurs = deballer(it, std::move(sorties[r].colis));
        for (std::size_t j = 0; j < valeurs.size(); ++j)
            composites[sorties[r].noms[j]].cellules[r] = std::move(valeurs[j]);
    }
    for (auto& kv : composites) it.ecrireVariable(kv.first, std::move(kv.second));
    return true;
}

// --- parfeval ---------------------------------------------------------------

namespace {

struct Travail {
    std::future<void> resultat;
    Colis colis;   // ce que l'ouvrier reçoit, puis ce qu'il rend
    // Un travail isolé, et le drapeau qui l'interrompt au milieu d'une
    // instruction.
    bool isole = false;
    std::atomic<bool> arret{false};
    std::string erreur;
    bool recupere = false;
    std::atomic<bool> annule{false};
};

// La file des travaux de parfeval, servie par un pool borné : autant de
// travailleurs que le pool ouvert, ou que de cœurs. Lancer un fil et un
// interpréteur par appel faisait monter pararrayfun, qui passe par un
// parfeval par élément, à plus de mille fils à la fois. Les fils sont
// détachés et la file n'est jamais détruite : elle vit jusqu'à la fin du
// processus, sans ordre de destruction à craindre.
struct FileTravaux {
    struct Tache {
        std::shared_ptr<Travail> travail;
        std::function<void()> faire;
    };
    std::mutex verrou;
    std::condition_variable signal;
    std::deque<Tache> taches;
    int ouvriers = 0;
};

FileTravaux& fileTravaux() {
    static FileTravaux* file = new FileTravaux;
    return *file;
}

// Vrai dans un fil du pool : un parfeval lancé de là s'exécute sur place,
// sans quoi des travailleurs qui attendent tous des sous-travaux encore en
// file ne finiraient jamais.
thread_local bool dansOuvrier = false;

void soumettre(const std::shared_ptr<Travail>& travail, std::function<void()> tache) {
    FileTravaux& file = fileTravaux();
    int voulus = ouvriersVoulus();
    std::lock_guard<std::mutex> garde(file.verrou);
    file.taches.push_back({travail, std::move(tache)});
    while (file.ouvriers < voulus) {
        // L'ouvrier ne compte qu'une fois son fil parti : un échec ne
        // laisse pas d'ouvrier fantôme, qui ferait attendre fetchOutputs
        // sans fin. Les ouvriers déjà là prendront la tâche ; s'il n'y en
        // a aucun, elle est retirée et l'erreur remonte.
        FilPile fil;
        try {
            fil = FilPile([&file]() {
                dansOuvrier = true;
                for (;;) {
                    std::function<void()> suivante;
                    {
                        std::unique_lock<std::mutex> attente(file.verrou);
                        file.signal.wait(attente, [&file]() { return !file.taches.empty(); });
                        suivante = std::move(file.taches.front().faire);
                        file.taches.pop_front();
                    }
                    suivante();
                }
            });
        } catch (const std::exception& e) {
            if (file.ouvriers > 0) break;
            file.taches.pop_back();
            erreur("MatLibre:parallel:fil",
                   std::string("Unable to start a parallel worker (") + e.what() + ").");
        }
        fil.detacher();
        ++file.ouvriers;
    }
    file.signal.notify_one();
}

std::map<long long, std::shared_ptr<Travail>>& tableTravaux() {
    static std::map<long long, std::shared_ptr<Travail>> t;
    return t;
}
std::mutex& verrouTravaux() {
    static std::mutex m;
    return m;
}
long long prochainTravail = 1;

// Le temps d'un travail, son fil s'arrête au drapeau D, s'il y en a un, et
// retrouve ensuite celui qu'il suivait.
struct SuivreArret {
    std::atomic<bool>* avant = drapeauInterruption();
    explicit SuivreArret(std::atomic<bool>* d) {
        if (d) poserDrapeauInterruption(d);
    }
    ~SuivreArret() { poserDrapeauInterruption(avant); }
    SuivreArret(const SuivreArret&) = delete;
    SuivreArret& operator=(const SuivreArret&) = delete;
};

// Un travail lancé d'un ouvrier s'exécute sur place : ce qui arrête celui
// qui l'attend l'arrête aussi.
std::atomic<bool>* drapeauDuLanceur() { return dansOuvrier ? drapeauInterruption() : nullptr; }

}  // namespace

// Appelle la fonction en tête d'ARGUMENTS avec ce qui la suit, et emballe ce
// qu'elle rend.
static Colis appelerEmballe(Interpreteur& ouvrier, std::vector<Valeur> arguments, int nargout) {
    const Valeur f = arguments.front();
    arguments.erase(arguments.begin());
    return emballer(ouvrier.appelerValeur(f, std::move(arguments), std::max(1, nargout)));
}

long long lancerTravail(Interpreteur& it, const Valeur& fonction, int nargout,
                        std::vector<Valeur> args) {
    std::string racine = it.racineToolbox();
    std::vector<std::string> chemins = it.chemin();
    auto hote = fonctionsDeLAppelant(it);
    const auto couverture = it.profil.couverture;
    auto travail = std::make_shared<Travail>();
    auto promesse = std::make_shared<std::promise<void>>();
    travail->resultat = promesse->get_future();
    args.insert(args.begin(), fonction);
    travail->colis = emballer(args);
    std::atomic<bool>* lanceur = drapeauDuLanceur();
    auto tache = [racine, chemins, hote, couverture, nargout, promesse, travail, lanceur]() {
        if (travail->annule) {
            travail->colis = {};
            promesse->set_value();
            return;
        }
        const SuivreArret suivi(lanceur);
        try {
            Interpreteur ouvrier;
            if (lanceur) ouvrier.suivreDrapeau(lanceur);
            ouvrier.installerBibliotheque();
            ouvrier.definirRacineToolbox(racine);
            semer(ouvrier);
            installerHote(ouvrier, hote);
            ouvrier.profil.couvrir(couverture);
            ouvrier.ajouterChemins(chemins, true);   // une seule indexation
            std::ostringstream muet;
            ouvrier.definirSortie(&muet);
            travail->colis = appelerEmballe(
                ouvrier, deballer(ouvrier, std::move(travail->colis), drapeauLeve()), nargout);
        } catch (...) {
            travail->colis = {};
            promesse->set_exception(std::current_exception());
            return;
        }
        // Une fois l'interpréteur détruit, et les objets de l'ouvrier avec lui.
        promesse->set_value();
    };
    if (dansOuvrier) tache();
    else soumettre(travail, std::move(tache));
    std::lock_guard<std::mutex> garde(verrouTravaux());
    long long id = prochainTravail++;
    tableTravaux()[id] = travail;
    return id;
}

long long lancerTravailIsole(Interpreteur& it, const std::string& dossier, const Valeur& fonction,
                             int nargout, std::vector<Valeur> args) {
    std::string racine = it.racineToolbox();
    std::vector<std::string> chemins = it.chemin();
    const auto couverture = it.profil.couverture;
    // L'appelant voit les classes de son dossier courant, un greffon à lui
    // par exemple : l'ouvrier, qui travaille ailleurs, les cherche là aussi.
    const std::string sien = Interpreteur::cheminAbsolu(dossierDuFil().string());
    const bool auChemin = std::find(chemins.begin(), chemins.end(), sien) != chemins.end();
    auto travail = std::make_shared<Travail>();
    auto promesse = std::make_shared<std::promise<void>>();
    travail->resultat = promesse->get_future();
    travail->isole = true;
    args.insert(args.begin(), fonction);
    travail->colis = emballer(args);
    std::atomic<bool>* lanceur = drapeauDuLanceur();
    auto faire = [racine, chemins, couverture, sien, auChemin, nargout, travail, lanceur]() {
        struct Isole {
            bool avant = dansIsole;
            Isole() { dansIsole = true; }
            ~Isole() { dansIsole = avant; }
        } isole;
        Interpreteur ouvrier;
        ouvrier.installerBibliotheque();
        ouvrier.definirRacineToolbox(racine);
        ouvrier.suivreDrapeau(lanceur ? lanceur : &travail->arret);
        ouvrier.profil.couvrir(couverture);
        std::vector<std::string> dossiers = chemins;
        if (!auChemin) dossiers.insert(dossiers.begin(), sien);
        ouvrier.ajouterChemins(dossiers, true);   // une seule indexation
        // Ses avertissements aussi : sur la sortie d'erreur du processus,
        // ils iraient dans ce que copie un autre ouvrier.
        std::ostringstream muet, muetErreurs;
        ouvrier.definirSortie(&muet);
        ouvrier.definirErreurSortie(&muetErreurs);
        std::vector<Valeur> arguments =
            deballer(ouvrier, std::move(travail->colis), drapeauLeve());
        // Les classes reçues sont chargées. Le dossier de l'appelant passe
        // alors derrière tout le reste, pour ne rien masquer aux tests.
        if (!auChemin) {
            dossiers = ouvrier.chemin();
            dossiers.erase(std::find(dossiers.begin(), dossiers.end(), sien));
            dossiers.push_back(sien);
            ouvrier.remplacerChemin(dossiers);
        }
        travail->colis = appelerEmballe(ouvrier, std::move(arguments), nargout);
    };
    auto tache = [faire, dossier, promesse, travail, lanceur]() {
        const SuivreArret suivi(lanceur ? lanceur : &travail->arret);
        try {
            if (travail->annule) throw InterruptionUtilisateur{};
            sejourner(dossier, Sejour::Ouvrier, faire);
        } catch (...) {
            travail->colis = {};
            promesse->set_exception(std::current_exception());
            return;
        }
        // Une fois l'interpréteur détruit et le dossier rendu.
        promesse->set_value();
    };
    if (dansOuvrier) tache();
    else soumettre(travail, std::move(tache));
    std::lock_guard<std::mutex> garde(verrouTravaux());
    long long id = prochainTravail++;
    tableTravaux()[id] = travail;
    return id;
}

std::size_t attendreUnTravail(const std::vector<long long>& ids) {
    auto fini = [&ids] {
        std::size_t k = 0;
        while (k < ids.size() && !travailFini(ids[k])) ++k;
        return k;
    };
    std::size_t k = fini();
    if (k < ids.size()) return k;
    // L'un d'eux attend peut-être le dossier où l'on est.
    horsDuDossier([&] {
        while ((k = fini()) == ids.size()) {
            verifierInterruption();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });
    return k;
}

void arreterTravaux(const std::vector<long long>& ids) {
    std::vector<std::shared_ptr<Travail>> travaux;
    {
        std::lock_guard<std::mutex> garde(verrouTravaux());
        for (long long id : ids) {
            auto p = tableTravaux().find(id);
            if (p == tableTravaux().end()) continue;
            p->second->annule = true;
            p->second->arret = true;
            travaux.push_back(p->second);
            tableTravaux().erase(p);
        }
    }
    // Ce qui n'a pas commencé quitte la file : derrière des parfeval qui
    // occupent le pool, il ferait attendre aussi longtemps qu'eux.
    std::deque<FileTravaux::Tache> retirees;
    {
        FileTravaux& file = fileTravaux();
        std::lock_guard<std::mutex> garde(file.verrou);
        auto reste = std::stable_partition(
            file.taches.begin(), file.taches.end(), [&](const FileTravaux::Tache& tache) {
                return std::find(travaux.begin(), travaux.end(), tache.travail) == travaux.end();
            });
        retirees.assign(std::make_move_iterator(reste),
                        std::make_move_iterator(file.taches.end()));
        file.taches.erase(reste, file.taches.end());
    }
    horsDuDossier([&] {
        for (auto& t : travaux) {
            const bool partie = std::none_of(
                retirees.begin(), retirees.end(),
                [&](const FileTravaux::Tache& tache) { return tache.travail == t; });
            if (partie && !t->recupere) t->resultat.wait();
        }
    });
}

bool travailFini(long long id) {
    std::lock_guard<std::mutex> garde(verrouTravaux());
    auto p = tableTravaux().find(id);
    if (p == tableTravaux().end()) return true;
    if (p->second->recupere) return true;
    return p->second->resultat.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

std::vector<Valeur> recupererTravail(Interpreteur& it, long long id) {
    std::shared_ptr<Travail> travail;
    {
        std::lock_guard<std::mutex> garde(verrouTravaux());
        auto p = tableTravaux().find(id);
        if (p == tableTravaux().end())
            erreur("MATLAB:parallel:UnknownFuture", "Unrecognized parallel future.");
        travail = p->second;
    }
    if (travail->recupere)
        erreur("MATLAB:parallel:AlreadyFetched", "Outputs have already been fetched.");
    std::vector<Valeur> r;
    if (travail->isole && !travailFini(id))
        horsDuDossier([&] { travail->resultat.wait(); });
    try {
        travail->resultat.get();
        r = deballer(it, std::move(travail->colis));
    } catch (const ErreurMatlab& e) {
        travail->recupere = true;
        erreur(e.identifiant.empty() ? "MATLAB:parallel:workerError" : e.identifiant,
               e.message);
    } catch (const std::exception& e) {
        travail->recupere = true;
        erreur("MATLAB:parallel:workerError", e.what());
    }
    travail->recupere = true;
    return r;
}

void annulerTravail(long long id) {
    std::lock_guard<std::mutex> garde(verrouTravaux());
    auto p = tableTravaux().find(id);
    if (p != tableTravaux().end()) p->second->annule = true;
    tableTravaux().erase(id);
}

int travauxEnCours() {
    std::lock_guard<std::mutex> garde(verrouTravaux());
    int n = 0;
    for (const auto& kv : tableTravaux())
        if (!kv.second->recupere) ++n;
    return n;
}

}  // namespace matlibre
