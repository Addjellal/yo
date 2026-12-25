// Minuteries.cpp — l'ordonnanceur des objets « timer » : quand appeler leurs
// TimerFcn, et les StartFcn, StopFcn et ErrorFcn qui les entourent (pages
// timer, timer-callback-functions et handling-timer-queuing-conflicts). La
// classe, ses propriétés et leurs contrôles sont dans toolbox/matlab/timer.m.
//
// MatLibre exécute un programme dans un seul fil, comme MATLAB (« timer
// objects work in the MATLAB single-threaded execution environment ») : un
// rappel part quand le programme s'y prête — « pause », « drawnow »,
// « uiwait », « wait », l'invite de la console, le bureau au repos.
//
// Ce fichier réunit aussi, pour ces endroits-là, tous les rappels que le
// programme n'appelle pas lui-même : ceux des minuteries et ceux des
// liaisons TCP et série (Liaisons.cpp).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "ControlesInternes.h"

namespace matlibre {

using Horloge = std::chrono::steady_clock;

struct Minuterie {
    Valeur objet;            // garde la minuterie en vie jusqu'à « delete »
    bool marche = false;
    bool enRappel = false;   // un rappel qui attend ne s'interrompt pas lui-même
    unsigned long depart = 0;       // change à chaque départ et à chaque arrêt
    Horloge::time_point du;         // l'heure du prochain TimerFcn
    Horloge::time_point precedent;  // le début du dernier
    double executions = 0;
    double sommePeriodes = 0;
};

struct Minuteries {
    std::vector<std::shared_ptr<Minuterie>> liste;   // dans l'ordre de création
    int creees = 0;
};

namespace {

using Acces = std::shared_ptr<Minuterie>;

// Une classe dérivée de timer qui a sa méthode delete supprime l'objet sans
// passer par supprimerMinuteries : la minuterie ne part plus.
bool enMarche(const Minuterie& m) {
    return m.marche && m.objet.st->suppression == ChampsStructure::Suppression::Non;
}

Minuteries& registre(Interpreteur& it) {
    if (!it.minuteries) it.minuteries = std::make_shared<Minuteries>();
    return *it.minuteries;
}

Acces chercher(const Interpreteur& it, const Valeur& objet) {
    if (it.minuteries && objet.st)
        for (const auto& m : it.minuteries->liste)
            if (m->objet.st == objet.st) return m;
    return nullptr;
}

Acces minuterieDe(const Interpreteur& it, const Valeur& objet) {
    Acces m = chercher(it, objet);
    if (!m) erreur("MATLAB:timer:invalidtimer", "Invalid timer object.");
    return m;
}

Horloge::duration duree(double secondes) {
    return std::chrono::duration_cast<Horloge::duration>(
        std::chrono::duration<double>(std::min(std::max(secondes, 0.0), 3.2e7)));
}

double secondes(Horloge::duration d) { return std::chrono::duration<double>(d).count(); }

std::string texteDe(const Minuterie& m, const char* propriete) {
    return m.objet.champ(propriete).versTexte();
}

// L'événement : « An event structure contains two fields: Type and Data »,
// et « The Data field contains the time the event occurred ». Les exemples
// lisent event.Data.time par datestr et par datetime : un vecteur de date.
Valeur evenement(Interpreteur& it, const char* type) {
    Valeur donnees = Valeur::structureVide();
    donnees.poserChamp("time", it.appeler("clock", {}, 1)[0]);
    Valeur e = Valeur::structureVide();
    e.poserChamp("Type", Valeur::texte(type));
    e.poserChamp("Data", donnees);
    return e;
}

// Appelle la propriété PROPRIETE, si elle est posée, avec SOURCE et
// l'événement. Rend faux si elle a échoué : l'erreur s'affiche, sous une
// ligne qui dit d'où elle vient, et le programme continue.
bool rappeler(Interpreteur& it, const Minuterie& m, const char* propriete,
              const Valeur& source) {
    const Valeur rappel = m.objet.champ(propriete);
    if (rappel.estVide()) return true;
    it.annoncerRappel();
    try {
        if (rappel.estFonction()) {
            it.appelerValeur(rappel, {source, evenement(it, propriete)}, 0);
        } else if (rappel.estCellule()) {
            std::vector<Valeur> arguments = {source, evenement(it, propriete)};
            arguments.insert(arguments.end(), rappel.cellules.begin() + 1, rappel.cellules.end());
            const Valeur& f = rappel.cellules[0];
            if (f.estFonction()) it.appelerValeur(f, arguments, 0);
            else it.appeler(f.versTexte(), arguments, 0);
        } else {
            // « The commands are evaluated in the MATLAB workspace. »
            it.appeler("evalin", {Valeur::texte("base"), Valeur::texte(rappel.versTexte())}, 0);
        }
    } catch (const ErreurMatlab& e) {
        it.sortie() << "Error while evaluating " << propriete << " for timer '"
                    << texteDe(m, "Name") << "'\n" << e.message << "\n";
        it.sortie().flush();
        return false;
    } catch (const RuptureBoucle&) {
    } catch (const ContinuerBoucle&) {
    } catch (const RetourFonction&) {
    }
    return true;
}

// « Sets the Running property of the timer object to 'off' and executes the
// StopFcn callback ». Une minuterie arrêtée le reste, sans second rappel.
void arreter(Interpreteur& it, Minuterie& m, const Valeur& source) {
    if (!m.marche) return;
    m.marche = false;
    ++m.depart;
    m.objet.poserChamp("Running", Valeur::texte("off"));
    rappeler(it, m, "StopFcn", source);
}

// « The ErrorFcn callback is called first, followed by the StopFcn
// callback. »
void echouer(Interpreteur& it, Minuterie& m) {
    const unsigned long depart = m.depart;
    rappeler(it, m, "ErrorFcn", m.objet);
    if (m.depart == depart) arreter(it, m, m.objet);
}

// Le temps d'un rappel. S'il ne finit pas — Ctrl-C, « dbquit », « exit » —,
// la minuterie s'arrête sans rien appeler d'autre : elle repartirait
// aussitôt, et l'on n'en sortirait plus.
struct GardeRappel {
    Minuterie& m;
    bool fini = false;
    bool avant;
    explicit GardeRappel(Minuterie& minuterie) : m(minuterie), avant(minuterie.enRappel) {
        m.enRappel = true;
    }
    ~GardeRappel() {
        m.enRappel = avant;
        if (fini || !m.marche) return;
        m.marche = false;
        ++m.depart;
        m.objet.poserChamp("Running", Valeur::texte("off"));
    }
};

// Un TimerFcn, puis l'heure du suivant.
void executer(Interpreteur& it, Minuterie& m) {
    const unsigned long depart = m.depart;
    const Horloge::time_point ajout = m.du, debut = Horloge::now();
    // InstantPeriod : « the last two executions » ; AveragePeriod : leur
    // moyenne, « NaN until timer executes two timer callbacks ».
    if (m.executions > 0) {
        const double periode = secondes(debut - m.precedent);
        m.sommePeriodes += periode;
        m.objet.poserChamp("InstantPeriod", Valeur::scalaire(periode));
        m.objet.poserChamp("AveragePeriod", Valeur::scalaire(m.sommePeriodes / m.executions));
    }
    m.precedent = debut;
    m.executions += 1;
    m.objet.poserChamp("TasksExecuted", Valeur::scalaire(m.executions));
    const bool reussi = rappeler(it, m, "TimerFcn", m.objet);
    if (!m.marche || m.depart != depart) return;   // le rappel l'a arrêtée
    if (!reussi) return echouer(it, m);
    const std::string mode = texteDe(m, "ExecutionMode");
    if (mode == "singleShot" || m.executions >= m.objet.champ("TasksToExecute").scal())
        return arreter(it, m, m.objet);
    const Horloge::time_point fin = Horloge::now();
    const Horloge::duration periode = duree(m.objet.champ("Period").scal());
    if (mode == "fixedSpacing") {
        // « Start when the timer callback function finishes executing. »
        m.du = fin + periode;
    } else if (mode == "fixedDelay") {
        // La période part du début du rappel.
        m.du = std::max(debut + periode, fin);
    } else {
        // fixedRate : elle part de l'entrée du rappel dans la file. Quand un
        // rappel dure plus que la période, BusyMode décide : « drop » saute
        // les tours manqués et repart dès la fin, « queue » les rattrape,
        // « error » arrête (« Complete task; throw error specified by
        // ErrorFcn; stops timer »).
        const std::string conflit = texteDe(m, "BusyMode");
        const Horloge::time_point prevu = ajout + periode;
        if (conflit == "error" && prevu < fin) return echouer(it, m);
        m.du = conflit == "queue" ? prevu : std::max(prevu, fin);
    }
}

// Les minuteries dont l'heure est passée, de la plus ancienne échéance à la
// plus récente, un rappel chacune : une minuterie rapide ne retient pas le
// programme.
bool traiterMinuteries(Interpreteur& it, Horloge::time_point echeance) {
    if (!it.minuteries) return false;
    auto& liste = it.minuteries->liste;
    liste.erase(std::remove_if(liste.begin(), liste.end(),
                               [](const Acces& m) {
                                   return m->objet.st->suppression ==
                                          ChampsStructure::Suppression::Faite;
                               }),
                liste.end());
    std::vector<Acces> dues;
    const Horloge::time_point maintenant = Horloge::now();
    for (const auto& m : liste)
        if (enMarche(*m) && !m->enRappel && m->du <= maintenant) dues.push_back(m);
    std::stable_sort(dues.begin(), dues.end(),
                     [](const Acces& a, const Acces& b) { return a->du < b->du; });
    bool appele = false;
    for (const auto& m : dues) {
        if (appele && Horloge::now() >= echeance) break;
        verifierInterruption();
        // Un rappel d'avant l'a peut-être arrêtée, ou relancée pour plus tard.
        if (!enMarche(*m) || m->enRappel || m->du > Horloge::now()) continue;
        GardeRappel garde(*m);
        executer(it, *m);
        garde.fini = appele = true;
    }
    return appele;
}

// Le rappel d'une minuterie supprimée ne tient plus rien : une fonction qui
// capture sa propre minuterie la garderait en vie pour toujours.
void oublier(Interpreteur& it, const Acces& m) {
    auto& liste = it.minuteries->liste;
    liste.erase(std::remove(liste.begin(), liste.end(), m), liste.end());
    for (const char* p : {"TimerFcn", "StartFcn", "StopFcn", "ErrorFcn", "UserData"})
        m->objet.poserChamp(p, Valeur::vide());
}

void lancer(Interpreteur& it, const Valeur& objet, double delai) {
    const Acces m = minuterieDe(it, objet);
    if (m->marche)
        erreur("MATLAB:timer:alreadystarted",
               "Cannot start timer because it is already running.");
    if (m->objet.champ("TimerFcn").estVide())
        erreur("MATLAB:timer:notimerfcn",
               "Cannot start timer because its TimerFcn property is not set.");
    m->marche = true;
    const unsigned long depart = ++m->depart;
    m->executions = m->sommePeriodes = 0;
    m->objet.poserChamp("Running", Valeur::texte("on"));
    m->objet.poserChamp("TasksExecuted", Valeur::scalaire(0));
    m->objet.poserChamp("InstantPeriod", Valeur::scalaire(std::nan("")));
    m->objet.poserChamp("AveragePeriod", Valeur::scalaire(std::nan("")));
    m->du = Horloge::time_point::max();   // pas pendant son StartFcn
    GardeRappel garde(*m);
    const bool reussi = rappeler(it, *m, "StartFcn", m->objet);
    if (m->marche && m->depart == depart) {
        if (reussi) m->du = Horloge::now() + duree(delai);
        else echouer(it, *m);
    }
    garde.fini = true;
}

// « Blocks the command prompt until timer t stops running. »
void attendre(Interpreteur& it, const Valeur& objets) {
    std::vector<Acces> attendues;
    for (std::size_t k = 0; k < objets.nelem(); ++k)
        attendues.push_back(minuterieDe(it, objets.poigneeA(k)));
    auto fini = [&attendues] {
        return std::none_of(attendues.begin(), attendues.end(),
                            [](const Acces& m) { return enMarche(*m); });
    };
    if (it.crochetAttenteInterface) {
        it.crochetAttenteInterface(it, fini, -1);
        return;
    }
    while (!fini()) {
        verifierInterruption();
        if (!traiterRappels(it)) controles::sommeiller(it, Horloge::time_point::max());
    }
}

// matlibre_minuterie('creer', t)          range une minuterie, rend son rang
// matlibre_minuterie('lancer', t, delai)  la démarre
// matlibre_minuterie('arreter', t)        l'arrête
// matlibre_minuterie('attendre', T)       attend qu'elles s'arrêtent
// matlibre_minuterie('liste')             toutes, en cellule
std::vector<Valeur> fnMinuterie(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 1, 3, "matlibre_minuterie");
    const std::string action = args[0].versTexte();
    Minuteries& r = registre(it);
    if (action == "liste") {
        std::vector<Valeur> objets;
        for (const auto& m : r.liste)
            if (m->objet.st->suppression == ChampsStructure::Suppression::Non)
                objets.push_back(m->objet);
        return {Valeur::celluleLigne(objets)};
    }
    exigerArguments(args, 2, 3, "matlibre_minuterie");
    if (action == "creer") {
        auto m = std::make_shared<Minuterie>();
        m->objet = args[1];
        r.liste.push_back(m);
        return {Valeur::scalaire(++r.creees)};
    }
    if (action == "lancer") {
        lancer(it, args[1], args.size() > 2 ? args[2].scal() : 0.0);
    } else if (action == "arreter") {
        const Acces m = minuterieDe(it, args[1]);
        arreter(it, *m, m->objet);
    } else if (action == "attendre") {
        attendre(it, args[1]);
    } else {
        erreur("MatLibre:minuterie:action", "Unknown action '" + action + "'.");
    }
    return {};
}

}  // namespace

// « delete(t) ». Une minuterie en marche s'arrête d'abord. MathWorks le dit
// de son StopFcn : « it supplies an empty timer », et non la minuterie
// (MATLAB Answers 1850663, qui montre aussi l'avertissement).
bool supprimerMinuteries(Interpreteur& it, const Valeur& objets) {
    if (objets.classe != Classe::Objet || !it.minuteries) return false;
    bool aucune = objets.nomObjet != "timer";   // une classe dérivée de timer ?
    for (std::size_t k = 0; aucune && k < objets.nelem(); ++k)
        aucune = !chercher(it, objets.poigneeA(k));
    if (aucune) return false;
    bool arretees = false;
    for (std::size_t k = 0; k < objets.nelem(); ++k) {
        const Valeur objet = objets.poigneeA(k);
        const Acces m = chercher(it, objet);
        if (!m) continue;   // déjà supprimée
        if (m->marche) {
            arretees = true;
            Valeur vide = objet;
            vide.st = std::make_shared<ChampsStructure>();
            vide.dims = {0, 0};
            arreter(it, *m, vide);
        }
        if (objet.st->suppression != ChampsStructure::Suppression::Non) continue;
        if (crochetDestruction) crochetDestruction(it, objet);
        oublier(it, m);
        objet.st->suppression = ChampsStructure::Suppression::Faite;
    }
    if (arretees)
        it.avertir("You are deleting one or more running timer objects. MATLAB has "
                   "automatically stopped them before deletion.",
                   "MATLAB:timer:deleterunning");
    return true;
}

// « To reset i to 1, execute the clear classes command » (page timerfind).
void recompterMinuteries(Interpreteur& it) {
    if (it.minuteries) it.minuteries->creees = 0;
}

bool rappelsASuivre(const Interpreteur& it) {
    return prochainRappel(it, Horloge::duration::zero()) != Horloge::time_point::max();
}

bool traiterRappels(Interpreteur& it, Horloge::time_point echeance,
                    const std::function<void()>& avant) {
    struct Annonce {
        Interpreteur& it;
        ~Annonce() { it.avantRappel = nullptr; }
    } annonce{it};
    it.avantRappel = avant;
    const bool liaisons = traiterLiaisons(it, echeance);
    if (liaisons && Horloge::now() >= echeance) return true;
    return traiterMinuteries(it, echeance) || liaisons;
}

Horloge::time_point prochainRappel(const Interpreteur& it, Horloge::duration pasLiaisons) {
    Horloge::time_point quand = Horloge::time_point::max();
    if (it.minuteries)
        for (const auto& m : it.minuteries->liste)
            if (enMarche(*m) && !m->enRappel) quand = std::min(quand, m->du);
    if (liaisonsASuivre(it)) quand = std::min(quand, Horloge::now() + pasLiaisons);
    return quand;
}

void enregistrerMinuteries(Interpreteur& it) {
    it.enregistrer("matlibre_minuterie", fnMinuterie, "systeme",
                   "matlibre_minuterie  Range, lance et arrete les minuteries de timer.");
}

}  // namespace matlibre
