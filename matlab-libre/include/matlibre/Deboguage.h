// Deboguage.h — profileur et débogueur.
//
// Les deux s'appuient sur deux crochets posés dans l'interpréteur : l'un
// avant chaque instruction, l'autre autour de chaque appel. Quand ils sont
// éteints, le coût est un test de booléen ; l'interpréteur ne ralentit pas.
#pragma once

#include <chrono>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "matlibre/Couverture.h"

namespace matlibre {

class Interpreteur;

// Une entrée du profil : ce que MATLAB affiche dans profile viewer.
struct EntreeProfil {
    std::string nom;
    long long appels = 0;
    double tempsTotal = 0.0;    // secondes, appels imbriqués compris
    double tempsPropre = 0.0;   // secondes, hors appels imbriqués
    std::map<int, long long> lignes;  // ligne -> nombre de passages
};

// État du profileur, tenu par l'interpréteur ; la mesure de couverture passe
// par les mêmes crochets.
struct Profil {
    // Ce que les crochets testent : l'un des deux mesure. La couverture
    // éteinte ne leur ajoute ainsi aucun test.
    bool actif = false;
    bool chronometre = false;           // profile on
    std::shared_ptr<Couverture> couverture;   // vide : rien à couvrir
    bool detailLignes = true;
    std::map<std::string, EntreeProfil> entrees;
    std::vector<std::pair<std::string, std::chrono::steady_clock::time_point>> pile;
    std::vector<double> tempsEnfants;
    double debut = 0.0;

    void demarrer();
    void arreter();
    void effacer();
    void entrerAppel(const std::string& nom);
    void sortirAppel(const std::string& nom);
    void compterLigne(const std::string& fichier, int ligne);
    std::vector<EntreeProfil> classees() const;

    // Une mesure de couverture : ses fichiers, et ce que leurs compteurs
    // valaient à son début. Deux mesures qui s'emboîtent se les partagent.
    struct Mesure {
        std::vector<std::shared_ptr<Couverture::Fichier>> fichiers;
        std::vector<std::vector<long long>> avant;
    };
    // Commence une mesure, et rend son numéro ; la finit, et rend dans AVANT
    // ce qui a tourné depuis (rien si le numéro n'existe pas).
    int ouvrirMesure(const std::vector<std::string>& chemins);
    Mesure fermerMesure(int numero);

    // Couvre les fichiers de C, ou plus rien. Un travailleur reçoit ainsi la
    // mesure de celui qui le lance, et la garde quand il en ouvre une à lui ;
    // CORPS est le fichier du corps de boucle qu'il exécute hors de toute
    // fonction.
    void couvrir(std::shared_ptr<Couverture> c, const std::string& corps = std::string());
    std::string fichierDuCorps;
    void compterInstruction(const std::string& fichier, unsigned unite);
    void compterFonction(const std::string& fichier, unsigned unite);

private:
    // Le fichier couvert de ce chemin, ou nul ; ceux qu'on a déjà cherchés.
    Couverture::Fichier* fichierCouvert(const std::string& fichier);
    void couvrirMesures();
    void activer(std::shared_ptr<Couverture> c);
    void rendreAHeritee(const Couverture::Fichier& f);
    std::shared_ptr<Couverture> heritee_;   // celle reçue par COUVRIR
    std::map<int, Mesure> mesures_;
    int prochaineMesure_ = 1;
    std::unordered_map<std::string, Couverture::Fichier*> connus_;
    std::string dernier_;
    Couverture::Fichier* dernierFichier_ = nullptr;
};

// Point d'arrêt : un fichier et une ligne, éventuellement conditionnel.
struct PointArret {
    std::string fichier;   // nom court, sans dossier ni extension
    int ligne = 0;
    std::string condition; // expression MATLAB, vide si inconditionnel
    std::string chemin;    // chemin entier, quand le fichier est connu
};

// « dbstop if error », « if caught error », « if warning » : pour tous les
// identifiants, ou pour ceux de la liste.
struct ArretSi {
    bool tous = false;
    std::vector<std::string> identifiants;
    bool pose() const { return tous || !identifiants.empty(); }
    bool vise(const std::string& identifiant) const;
};

// Ce que le débogueur doit faire au prochain arrêt.
enum class ActionDebogueur { Continuer, PasAPas, EntrerDedans, SortirDe, Quitter };

struct Debogueur {
    bool actif = false;                 // au moins un point d'arrêt posé
    ArretSi erreurs, erreursAttrapees, avertissements;
    std::vector<PointArret> points;
    ActionDebogueur action = ActionDebogueur::Continuer;
    // Une commande tapée à l'arrêt — dbcont, dbstep, dbquit — demande de
    // repartir ; l'hôte qui tient l'invite « K>> » la lit et l'efface.
    bool reprise = false;
    bool enPause = false;
    // StopOnFailuresPlugin : une erreur qu'aucun « try » du test n'attrape
    // arrête à sa source. Le lanceur, lui, l'attrape : ESSAISTEST est le
    // nombre de « try » en cours quand il a lancé le test ; -1, rien.
    int essaisTest = -1;
    int hauteurPause = 0;   // hauteur de la pile d'exécution à l'arrêt
    int pasRestants = 0;    // « dbstep n » ; 0 pour un simple « dbstep »
    std::string fichierCourant;
    int ligneCourante = 0;

    bool surveilleErreurs() const {
        return erreurs.pose() || erreursAttrapees.pose() || essaisTest >= 0;
    }
    // L'instruction qui vient, à cette hauteur de pile, finit-elle le pas
    // demandé ?
    bool finitPas(int hauteur);
    // « dbstep » passe les points d'arrêt « set in functions called by the
    // current line ».
    bool passePoints(int hauteur) const;
    void poser(const std::string& fichier, int ligne, const std::string& condition,
               const std::string& chemin = std::string());
    void retirer(const std::string& fichier, int ligne);   // 0 : tous
    // Ceux des lignes DEBUT à FIN, comprises.
    void retirerEntre(const std::string& fichier, int debut, int fin);
    void toutRetirer();
};

}  // namespace matlibre
