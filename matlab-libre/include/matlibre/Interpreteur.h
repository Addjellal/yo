// Interpreteur.h — exécution de l'arbre syntaxique.
//
// L'interpréteur tient les espaces de travail (pile de portées), la table
// des fonctions natives, l'index des fichiers .m visibles sur le chemin de
// recherche, et l'état global visible par l'utilisateur (format
// d'affichage, générateur aléatoire, dernier message d'erreur).
#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "matlibre/Aleatoire.h"
#include "matlibre/Arbre.h"
#include "matlibre/Erreur.h"
#include "matlibre/Deboguage.h"
#include "matlibre/Journal.h"
#include "matlibre/Valeur.h"

namespace matlibre {

struct EntreeNative {
    Builtin fonction = nullptr;
    std::string aide;
    std::string groupe;
};

struct Portee;
struct Minuteries;

// Les tâches d'ONCLEANUP. Un objet onCleanup porte un veilleur, que partagent
// ses copies ; quand la dernière disparaît — la fonction se termine, la
// variable est effacée ou reçoit autre chose —, la tâche entre dans cette
// file. Elle n'est pas exécutée sur-le-champ : l'objet peut disparaître au
// milieu d'une écriture dans une table de variables. Les objets « handle »
// dont la classe a une méthode delete y entrent eux-mêmes (Destructeur).
struct FileNettoyages {
    std::mutex verrou;
    std::vector<std::pair<unsigned long, Valeur>> taches;   // rang de création, tâche
    std::atomic<bool> enAttente{false};
    std::atomic<bool> fermee{false};   // l'interpréteur a disparu
    std::atomic<long> vivants{0};
    std::atomic<unsigned long> rang{0};
};

// Le suppresseur de l'état d'un objet « handle » dont la classe a une méthode
// delete. Un objet finit quand il n'est « no longer referenced anywhere »
// (page « Handle Class Destructor ») : à la dernière référence qui tombe,
// l'état, que FOND possède encore, part dans la file des nettoyages, où
// delete le recevra entier. Les références faibles prises sur l'objet sont
// mortes à ce moment-là ; celle qui doit durer jusqu'à delete se prend sur
// FOND.
struct Destructeur {
    std::shared_ptr<FileNettoyages> file;
    std::shared_ptr<ChampsStructure> fond;
    std::string classe;
    unsigned long rang;
    // Tant qu'il dit vrai, l'objet meurt sans son delete (Transport.h).
    std::shared_ptr<const std::atomic<bool>> muet;
    void operator()(ChampsStructure*);
};

struct Portee {
    std::unordered_map<std::string, Valeur> variables;
    std::set<std::string> globales;
    std::map<std::string, std::string> liensPersistants;  // nom local -> clé globale
    std::string nomFonction;
    // Les noms des variables passees en arguments, quand elles en avaient :
    // c'est ce que rend « inputname ».
    std::vector<std::string> nomsEntrees;
    int nargin = 0;
    int nargout = 0;
    std::shared_ptr<FonctionUtilisateur> fonction;
    // Le script qui s'exécute dans cette portée : il partage les variables de
    // l'appelant, mais c'est son fichier à lui qui est en cours.
    std::shared_ptr<FonctionUtilisateur> script;
    // Portée de la fonction englobante : une fonction imbriquée lit et écrit
    // les variables de son parent à travers ce chaînage.
    std::shared_ptr<Portee> englobante;
    // Vraie pour l'activation d'une fonction anonyme : sa table ne porte
    // que ses paramètres, ce n'est pas là que vivent les variables partagées.
    bool anonyme = false;
    // Les variables capturées par une fonction anonyme, lues en place : une
    // activation ne les recopie pas — un tableau d'un million d'éléments
    // cité dans le corps coûterait sinon sa copie à chaque appel.
    std::shared_ptr<const std::unordered_map<std::string, Valeur>> capture;
    // Les noms importés : « paquet.f », « paquet.* ».
    std::shared_ptr<const std::vector<std::string>> importations;
    // Les paramètres d'une fonction anonyme que l'appel n'a pas fournis.
    std::vector<std::string> nonFournis;
};

enum class Format { Court, Long, CourtE, LongE, CourtG, LongG, Hex, Rationnel, Plus, Banque };
// Le format de nom NOM (« long g », « bank »...), sans casse ni blancs. Faux
// si « format » ne le connaît pas.
bool formatNomme(const std::string& nom, Format& format);

struct Figure;  // Graphique.h
struct Controle;

// Table associative de « containers.Map ». L'état de l'objet la tient, que
// toutes ses copies partagent : c'est ce qui donne à containers.Map sa
// sémantique de poignée.
struct CarteAssociative {
    std::vector<std::string> ordre;                 // clés triées
    std::map<std::string, Valeur> valeurs;
    std::map<std::string, Valeur> clesOriginales;
    std::string typeCle = "char";
    std::string typeValeur = "any";
};

class Interpreteur {
public:
    Interpreteur();
    ~Interpreteur();

    // --- mise en route ---
    void installerBibliotheque();
    void ajouterChemin(const std::string& dossier, bool enTete = true);
    // Plusieurs dossiers d'un coup, dans l'ordre donné, pour une seule
    // réindexation : ajoutés un à un, chacun réindexait tout le chemin.
    void ajouterChemins(const std::vector<std::string>& dossiers, bool enTete = true);
    void retirerChemin(const std::string& dossier);
    // « path(newpath) » : le chemin devient ces dossiers, dans cet ordre,
    // rangés en absolu, chacun une fois (le premier l'emporte).
    void remplacerChemin(const std::vector<std::string>& dossiers);
    // Un dossier tel que le chemin le range : absolu, sans « / » final.
    static std::string cheminAbsolu(const std::string& dossier);
    const std::vector<std::string>& chemin() const { return chemin_; }
    void reindexerChemin();
    // « clear classes » et « clear C » : les définitions de classes
    // s'oublient, et avec elles leurs valeurs par défaut et leurs
    // constantes évaluées, leurs membres d'énumération. Une classe oubliée
    // emporte les classes qui en dérivent. Rend vrai si NOM était chargée.
    void oublierClasses();
    bool oublierClasse(const std::string& nom);
    // NOM est-elle une classe chargée depuis un fichier, que l'on peut donc
    // relire ? Non pour un classdef exécuté par eval ou dans un script.
    bool classeRelisible(const std::string& nom) const;
    std::string racineToolbox() const { return racineToolbox_; }
    void definirRacineToolbox(const std::string& r) { racineToolbox_ = r; }

    // --- exécution ---
    void executerTexte(const std::string& source, const std::string& origine);
    // Exécute le fichier CHEMIN dans la portée courante, comme un appel par son
    // nom : un script, ou une fonction sans argument.
    void lancerChemin(const std::string& chemin);
    // ARGUMENTS va à la fonction principale d'un fichier de fonctions,
    // comme une application compilée par MATLAB reçoit sa ligne de commande.
    // TEXTE, s'il est donné, s'exécute à la place du contenu du fichier : une
    // section d'un script de test, aux mêmes lignes.
    void executerFichier(const std::string& fichier,
                         const std::vector<Valeur>& arguments = {},
                         const std::string* texte = nullptr);
    void executerBloc(const NoeudPtr& b);
    void executerInstruction(const NoeudPtr& n);
    // Ce qui reste à faire après une instruction : la suivante, ou remonter
    // jusqu'à la boucle (break, continue) ou jusqu'à l'appel (return).
    enum class Flux { Suite, Rupture, Continuer, Retour };
    // Les mêmes qu'executerBloc et executerInstruction, qui lèvent une
    // exception à la place : à préférer dans l'interpréteur.
    Flux suivreBloc(const NoeudPtr& b);
    Flux suivreInstruction(const NoeudPtr& n);
    Flux suivreInstructionNue(const NoeudPtr& n);
    // Un opérateur sur des opérandes déjà évalués, objets compris.
    std::vector<Valeur> appliquerBinaire(const std::string& op, const Valeur& a, const Valeur& b);
    Valeur appliquerPostfixe(const std::string& op, const Valeur& a);
    Valeur evaluerChaine(const NoeudPtr& n);
    std::vector<Valeur> appliquerUnaire(const std::string& op, const Valeur& a);

    // --- évaluation ---
    Valeur evaluer(const NoeudPtr& n);
    std::vector<Valeur> evaluerMulti(const NoeudPtr& n, int nargout);
    std::vector<Valeur> evaluerListe(const std::vector<NoeudPtr>& args);

    // --- appels ---
    std::vector<Valeur> appeler(const std::string& nom, std::vector<Valeur> args, int nargout);
    // Sans les fonctions propres au fichier de l'appelant : ce que désigne
    // le nom d'une poignée.
    std::vector<Valeur> appelerVisible(const std::string& nom, std::vector<Valeur> args,
                                       int nargout);
    // « methode@Parent(obj, args) », dans une méthode de même nom.
    std::vector<Valeur> appelerMethodeParente(const std::string& methode,
                                              const std::string& parent,
                                              std::vector<Valeur> args, int nargout);
    std::vector<Valeur> appelerValeur(const Valeur& poignee, std::vector<Valeur> args,
                                      int nargout);
    std::vector<Valeur> appelerUtilisateur(const std::shared_ptr<FonctionUtilisateur>& f,
                                           std::vector<Valeur>& args, int nargout);
    bool fonctionExiste(const std::string& nom) const;
    std::shared_ptr<Fonction> resoudrePoignee(const std::string& nom);
    // Le nom complet que « import » donne à NOM là où l'on est, ou rien.
    std::string nomImporte(const std::string& nom);
    // V dans la classe de l'objet MODELE, qui domine ; V tel quel s'il n'y a
    // rien à convertir.
    Valeur convertirVersObjet(const Valeur& v, const Valeur& modele);
    // NOM, avec ses paquets, désigne-t-il une fonction, une classe ou un
    // membre statique ?
    bool nomCompletExiste(const std::string& nom);

    // --- espace de travail ---
    Portee& portee() { return *piles_.back(); }
    const Portee& portee() const { return *piles_.back(); }
    Portee& porteeBase() { return *piles_.front(); }
    const Portee& porteeNumero(int k) const { return *piles_[(std::size_t)k]; }
    Portee& porteeAppelante();
    // Les mêmes, à rempiler telles quelles (GardePortee) : ce qui s'y
    // exécute lit et écrit la vraie table.
    std::shared_ptr<Portee> porteePartagee(bool base) {
        return base || piles_.size() < 2 ? piles_.front() : piles_[piles_.size() - 2];
    }
    bool existeVariable(const std::string& nom) const;
    const Valeur* trouverVariable(const std::string& nom) const;
    Valeur lireVariable(const std::string& nom) const;
    void ecrireVariable(const std::string& nom, Valeur v);
    void effacerVariable(const std::string& nom);
    std::vector<std::string> nomsVariables() const;
    // Le nom de la variable passee en k-ieme argument de l'appel en cours,
    // vide quand l'argument n'etait pas une simple variable. C'est ce que
    // rend « inputname », et ce dont « display » a besoin pour ecrire
    // « x = 3 » quand on lui passe x, et « 3 » quand on lui passe 3.
    std::string nomArgument(std::size_t k) const;
    void poserNomsArguments(std::vector<std::string> noms);
    // Les noms des arguments de l'appel en cours, que « inputname » lit.
    // Le constructeur d'une classe en a besoin comme toute fonction :
    // « table(y,x) » nomme ses colonnes d'apres eux.
    std::vector<std::string> prendreNomsArguments();
    int profondeur() const { return (int)piles_.size(); }

    // --- table des fonctions ---
    void enregistrer(const std::string& nom, Builtin f, const std::string& groupe,
                     const std::string& aide);
    const EntreeNative* natif(const std::string& nom) const;
    std::vector<std::string> nomsNatifs() const;
    std::shared_ptr<FonctionUtilisateur> fonctionFichier(const std::string& nom);
    // Le fichier CHEMIN, lu et compilé, sans rien retenir ; nullptr pour une
    // classe, qui devient connue.
    std::shared_ptr<FonctionUtilisateur> chargerFichier(const std::string& nom,
                                                        const std::string& chemin);
    const std::map<std::string, std::string>& indexFichiers() const { return indexM_; }
    // Range dans l'index les fonctions et classes d'un dossier « +paquet ».
    void indexerPaquet(const std::filesystem::path& dossier, const std::string& prefixe);
    // Le fichier .m du dossier courant qui porte ce nom, s'il existe. Il
    // est consulté après le chemin, avant les natives : à chaque appel
    // d'une native, donc. La liste des .m du dossier courant est gardée en
    // mémoire et relue quand la génération des fichiers a changé (voir
    // signalerFichiersChanges) : sans elle, chaque appel coûtait deux
    // appels au système (getcwd, stat), la moitié du coût d'une native
    // sous Linux, et bien davantage sous Windows. FRAICHE regarde le disque
    // quand le nom n'est pas dans la liste : c'est ce que font les chemins qui
    // concluent à un nom inconnu, si bien qu'un fichier écrit par un
    // moyen que rien ne signale est tout de même trouvé.
    std::string fichierDossierCourant(const std::string& nom, bool fraiche = false) const;
    // Quelque chose a pu changer les .m du dossier courant, ou le dossier
    // courant lui-même : cd, run, rehash, addpath, une commande tapée, la
    // fermeture d'un .m écrit, copyfile, movefile, delete, unzip, system…
    // Commun à tous les interprètes du processus (les travailleurs de
    // parfor partagent le dossier courant).
    static void signalerFichiersChanges();

    // --- proposition sur une faute de frappe (Suggestion.cpp) ---
    // Le nom connu le plus proche de NOM — variable visible, fonction
    // native, fichier .m du chemin ou du dossier courant, classe —, vide
    // s'il n'y en a aucun d'assez proche.
    std::string nomProche(const std::string& nom) const;
    // La commande corrigée que la console propose quand COMMANDE, tapée
    // telle quelle, a échoué sur un nom inconnu (« Did you mean: ») ; vide
    // s'il n'y a rien à proposer, ou si l'erreur est née plus loin, dans
    // un fichier que la commande appelait.
    std::string correctionCommande(const ErreurMatlab& e, const std::string& commande) const;
    // Le veilleur d'un objet onCleanup : TACHE s'exécute après lui.
    std::shared_ptr<void> veillerNettoyage(const Valeur& tache);
    // La méthode delete d'OBJET, un objet « handle », s'appellera quand sa
    // dernière référence tombera. Ne fait rien si sa classe n'en a pas.
    void veillerDestruction(Valeur& objet,
                            std::shared_ptr<const std::atomic<bool>> muet = nullptr);
    // Exécute les tâches dont l'objet a disparu, de la dernière créée à la
    // première.
    void executerNettoyages() {
        if (nettoyages_->enAttente.load(std::memory_order_relaxed)) viderNettoyages();
    }
    // Relève l'arrêt — « dbquit », Ctrl-C, « exit » — demandé pendant un
    // nettoyage. Celui-ci s'exécute souvent depuis un destructeur C++, d'où
    // aucune exception ne sort : l'arrêt attend qu'on en soit sorti.
    void leverArretReporte() {
        if (!arretReporte_) return;
        const std::exception_ptr arret = arretReporte_;
        arretReporte_ = nullptr;
        std::rethrow_exception(arret);
    }
    std::shared_ptr<DefinitionClasse> classeDefinie(const std::string& nom);
    // Verse dans une classe ce qu'elle tient de ses parents : proprietes,
    // methodes, constantes. Ce qu'elle definit elle-meme l'emporte.
    void heriterParents(const std::shared_ptr<DefinitionClasse>& def);
    void heriterParentsOuOublier(const std::string& nom,
                                 const std::shared_ptr<DefinitionClasse>& def);
    // Après l'héritage : les attributs des propriétés héritées, et les
    // membres abstraits hérités que la classe doit encore définir.
    void conclureHeritage(DefinitionClasse& def, const std::vector<std::string>& propresProprietes,
                          const std::vector<std::string>& propresMethodes);
    // --- les attributs d'accès (E3) ---
    // La classe dont le code s'exécute : celle de la fonction de la trame la
    // plus interne (une fonction anonyme a celle où elle est née), nulle
    // hors d'une classe. Les natives n'ont pas de trame : elles ont la
    // classe de leur appelant.
    std::shared_ptr<DefinitionClasse> classeDuCode();
    // La classe dont F a les droits, rechargée au besoin ; nulle hors
    // d'une classe.
    std::shared_ptr<DefinitionClasse> classeAccesDe(const FonctionUtilisateur& f);
    // Vrai si le code de la classe K accède à un membre de niveau NIVEAU
    // déclaré par la classe D.
    bool accesPermis(const NiveauAcces& niveau, const std::string& d,
                     const std::shared_ptr<DefinitionClasse>& k);
    // Lève l'erreur de MATLAB si le code qui s'exécute ne peut lire, ou
    // écrire, la propriété NOM d'un objet de la classe DEF.
    void verifierLecture(const DefinitionClasse& def, const std::string& nom);
    void verifierEcriture(const DefinitionClasse& def, const std::string& nom);
    // Lève « Cannot access method 'm' in class 'C'. » si le code de la
    // classe K ne peut appeler la méthode (ou le constructeur) F.
    void verifierAppel(const FonctionUtilisateur& f, const std::shared_ptr<DefinitionClasse>& k);
    // Vrai le temps d'un appel que l'interpréteur fait de lui-même :
    // l'accès de la méthode n'y est pas contrôlé.
    bool appelImplicite_ = false;
    // Vrai quand la dernière affectation indexée a fini par écrire une
    // propriété d'un objet poignée : les conteneurs au-dessus de lui (une
    // propriété, une cellule, une structure) n'ont pas changé, puisqu'ils
    // tiennent toujours la même poignée.
    bool affectationParPoignee_ = false;
    // L'objet tel qu'il s'affiche : sans ses propriétés cachées (Hidden) ni
    // celles qu'on ne peut lire du dehors.
    Valeur vueVisible(const Valeur& v);
    // Refuse d'instancier une classe abstraite, ou qui n'implémente pas les
    // membres abstraits dont elle hérite.
    void verifierInstanciation(const DefinitionClasse& def);
    // Une valeur par défaut, ou une constante, s'évalue dans le contexte de
    // sa classe : elle y lit les membres privés.
    Valeur evaluerDansClasse(DefinitionClasse& def, const NoeudPtr& expression);
    // La valeur par défaut NOM de la classe DEF, évaluée dans la classe qui
    // la déclare.
    Valeur evaluerDefaut(DefinitionClasse& def, const std::string& nom,
                         const NoeudPtr& expression);
    Valeur lireConstante(DefinitionClasse& def, const std::string& nom,
                         const NoeudPtr& expression);
    // La fonction sans corps au nom de laquelle s'évalue ce qu'une classe
    // écrit hors de ses méthodes : ses valeurs par défaut, ses validateurs.
    std::shared_ptr<FonctionUtilisateur> contexteDeClasse(DefinitionClasse& def);

    // --- la validation des arguments et des propriétés (Validation.cpp)
    // Lie ARGS aux entrées de F selon ses blocs « arguments », dans la
    // portée du sommet de la pile ; et valide ses sorties.
    void lierArguments(const FonctionUtilisateur& f, const std::vector<Valeur>& args);
    void validerSorties(const FonctionUtilisateur& f, int nargout);
    // V telle que la propriété NOM la reçoit : convertie, mise à sa taille,
    // passée à ses validateurs. Les deux textes précèdent une erreur.
    Valeur validerPropriete(DefinitionClasse& def, const std::string& nom, const Valeur& v,
                            const std::string& situationForme,
                            const std::string& situationValidateur);
    // La valeur d'une propriété à la construction de l'objet.
    Valeur valeurInitiale(DefinitionClasse& def, const std::string& nom);
    // La classe qui declare la methode nommee, s'il y en a une. « head »
    // et « height » ne sont des fonctions que par cette voie : sans elle,
    // « exist » et « help » ne les trouvaient pas, alors que « head(t) »
    // marchait deja.
    std::shared_ptr<DefinitionClasse> classeDeMethode(const std::string& nom);
    // « X.empty » : la seule methode statique que toute classe possede.
    bool classeVide(const std::string& nom);
    Valeur valeurVideDeClasse(const std::string& nom, const Dims& d);

    // --- les énumérations ---
    // Un membre d'énumération est un objet de sa classe dont un champ caché
    // porte le nom et, pour une énumération qui dérive d'une classe
    // numérique — int32, uint8, Simulink.IntEnumType... —, un autre la
    // valeur. Chaque membre se construit une fois, à son premier usage.
    static const std::string champMembre;
    static const std::string champValeurEnum;
    // Vrai pendant qu'un membre se construit : son constructeur reçoit
    // alors ses arguments, au lieu de convertir une valeur en membre.
    bool enConstructionEnumeration = false;
    bool estEnumeration(const Valeur& v) const;
    void completerEnumeration(Valeur& v);
    // Ecrit VALEUR dans BASE(idx), et comble les trous d'un tableau
    // d'objets agrandi par des objets batis sans argument.
    Valeur ecrireElements(Valeur base, std::vector<Valeur>& idx, const Valeur& valeur,
                          char genre);
    bool baseEnumeration(const std::shared_ptr<DefinitionClasse>& def, Classe& base);
    Valeur membreEnumeration(const std::shared_ptr<DefinitionClasse>& def,
                             const std::string& nom);
    Valeur membresEnumeration(const std::shared_ptr<DefinitionClasse>& def);
    std::vector<std::string> nomsMembres(const Valeur& v) const;
    Valeur valeursEnumeration(const Valeur& v, const char* operation);
    // « Jour(2) », « Jour('Mardi') » : des valeurs ou des noms devenus membres.
    Valeur convertirEnEnumeration(const std::shared_ptr<DefinitionClasse>& def,
                                  const Valeur& v);
    Valeur operationEnumeration(const std::string& op, const Valeur& a, const Valeur& b);
    // Les fonctions de MATLAB qui savent lire une énumération : char,
    // double, int32, isenum, isa, ismember... Rend faux si NOM n'en est pas.
    bool fonctionEnumeration(const std::string& nom, const std::vector<Valeur>& args,
                             std::vector<Valeur>& resultat);

    // --- sorties ---
    // Posé par une interface graphique : « clc » l'appelle au lieu
    // d'écrire une séquence ANSI que la fenêtre afficherait telle quelle.
    // Ctrl-C : le fil graphique, ou le gestionnaire de signal de la
    // console, leve ce drapeau ; l'interprete s'arrete au prochain point
    // de controle. Il est atomique parce que deux fils y touchent.
    std::atomic<bool> interruption{false};
    std::atomic<bool>* drapeauSuivi_ = &interruption;
    // A appeler dans le fil qui execute, au debut de chaque commande de
    // l'utilisateur : le drapeau devient celui de ce fil, et il est remis
    // a zero. Sans cette remise a zero, un Ctrl-C arrive juste apres la
    // fin d'un calcul coupait la commande suivante — MATLAB, lui, oublie
    // un Ctrl-C qui n'a rien trouve a interrompre.
    void armerInterruption() {
        interruption.store(false, std::memory_order_relaxed);
        poserDrapeauInterruption(&interruption);
        // Un pas a pas mene au bout du script finit avec lui : ce que l'hote
        // lance ensuite ne s'arrete pas des sa premiere instruction.
        debogueur.action = ActionDebogueur::Continuer;
    }
    // Pose le drapeau sans l'effacer : pour les entrees imbriquees — un
    // script qui en lance un autre — qui ne doivent pas annuler un Ctrl-C
    // deja demande.
    void suivreInterruption() { poserDrapeauInterruption(drapeauSuivi_); }
    // Un ouvrier s'arrete au drapeau de son travail : celui-ci, et non le
    // sien, reste pose quand il execute un texte ou un fichier.
    void suivreDrapeau(std::atomic<bool>* drapeau) { drapeauSuivi_ = drapeau; }
    void demanderArret() { interruption.store(true, std::memory_order_relaxed); }

    std::function<void()> effacerEcran;
    // « doc nom » : le bureau ouvre son navigateur d'aide. Sans crochet,
    // « doc » imprime la documentation dans la console.
    std::function<void(const std::string& nom)> crochetDocumentation;
    // « openvar nom » et « edit fichier » ouvrent un onglet du bureau. Sans
    // crochet, ces deux commandes disent qu'elles ont besoin du bureau.
    std::function<void(const std::string& nom)> crochetOuvrirVariable;
    std::function<void(const std::string& fichier)> crochetEditer;
    // « Simulink.sdi.view » ouvre la fenêtre de l'inspecteur de données sur
    // son volet ONGLET (1 : Inspecter, 2 : Comparer) ; zéro la ferme.
    std::function<void(int onglet)> crochetInspecteur;

    std::ostream& sortie();
    std::ostream& erreurSortie();
    // Vrai quand la sortie est un terminal, où quelqu'un regarde : ce que
    // « disp(x) » et « x = 3 » affichent doit s'y voir avant le calcul qui
    // suit. Vers un tube ou un fichier, le tampon attend d'être plein.
    bool sortieRegardee = false;
    void montrerAffichage() { if (sortieRegardee) sortie().flush(); }
    // Le flux de la fenêtre de commande ; un détournement passager se fait par
    // DetournerAffichage.
    void definirSortie(std::ostream* s) { sortie_ = principale_ = s; }
    // Les avertissements et fprintf(2, ...) : evalc les capture comme le
    // reste de l'affichage. Nul : la sortie d'erreur du processus.
    void definirErreurSortie(std::ostream* s) { erreur_ = erreurPrincipale_ = s; }
    // Les copies de l'affichage : le journal de « diary » et les rapports de
    // tests.
    Affichage affichage;
    // La fenêtre de commande elle-même, quoi que detourne evalc.
    std::ostream& sortiePrincipale();
    std::ostream& erreurPrincipale();
    void ouvrirJournal();
    // Copie l'affichage dans une chaîne jusqu'à finirCopie, qui la rend. Les
    // copies s'emboîtent.
    void commencerCopie();
    std::string finirCopie();

    // --- récursion ---
    // Le nombre d'appels imbriqués permis : « get(0,'RecursionLimit') », que
    // « set » change. Chaque interpréteur a la sienne : celle d'un ouvrier de
    // parfor se règle dans l'ouvrier, comme sous MATLAB.
    int limiteRecursion = 500;
    void exigerProfondeur(std::size_t profondeur) const;
    [[noreturn]] void refuserRecursion() const;

    // --- état visible par l'utilisateur ---
    // L'affichage démarre en « format short », comme MATLAB : « pi »
    // s'écrit 3.1416. « format long » montre tous les chiffres portés.
    Format format = Format::Court;
    bool formatCompact = false;
    // Le générateur de rand, randn, randi et randperm : celui de MATLAB,
    // si bien que rng(0) donne les mêmes nombres (voir Aleatoire.h).
    GenerateurMatlab generateur{0};
    std::string dernierIdentifiant;
    std::string dernierMessage;
    // Le dernier avertissement émis, message et identifiant : ce que
    // LASTWARN rend. Un avertissement éteint y est rangé aussi, comme dans
    // MATLAB — on le tait, on ne l'oublie pas.
    std::string dernierAvertissement, dernierAvertissementId;
    // Les avertissements émis tant qu'une vérification de matlab.unittest
    // les écoute : verifyWarning en veut la liste, non le dernier seul, et
    // le greffon FailOnWarningsPlugin, ceux qu'aucune vérification n'a jugés
    // et qui n'étaient pas éteints, avec le lieu d'où ils viennent.
    struct AvertissementNote {
        std::string identifiant, message;
        std::vector<CadreErreur> pile;   // du plus haut au plus profond
        bool eteint = false;
        bool juge = false;
    };
    std::vector<AvertissementNote> avertissementsNotes;
    int ecoutesAvertissements = 0;
    void noterAvertissement(const std::string& message, const std::string& id) {
        dernierAvertissement = message;
        dernierAvertissementId = id;
        if (ecoutesAvertissements > 0)
            avertissementsNotes.push_back(
                {id, message, cadres,
                 !avertissementsActifs || avertissementsEteints.count(id) > 0, false});
    }
    Valeur derniereErreur;
    // La dernière erreur que rien n'a attrapée, pour « MException.last » ;
    // la console et le bureau la notent quand ils l'écrivent.
    Valeur derniereException;
    // L'objet MException — ou d'une classe qui en dérive — de l'erreur E,
    // avec sa pile, telle que « catch » le rend ; et l'erreur d'un tel objet,
    // prête à être relancée ou racontée.
    Valeur objetErreur(const ErreurMatlab& e) const;
    static ErreurMatlab erreurDe(const Valeur& objet);
    bool estException(const Valeur& v);
    std::set<std::string> avertissementsEteints;
    bool avertissementsActifs = true;
    std::map<int, std::shared_ptr<Figure>> figures;
    int figureCourante = 0;
    // Les liens de linkaxes et linkprop (LiensGraphiques.cpp) ; nul tant
    // que rien n'a été lié.
    std::shared_ptr<struct LiensGraphiques> liensGraphiques;
    std::map<std::string, Valeur> persistantes;
    // Les fichiers que MLOCK garde en mémoire, par leur nom sans extension :
    // CLEAR laisse leurs variables persistantes.
    std::set<std::string> verrouillees;
    // Efface les variables persistantes, sauf celles des fichiers verrouillés.
    void viderPersistantes();
    std::unordered_map<std::string, Valeur> globales;
    long long compteurAppels = 0;
    bool modeInteractif = false;
    std::string fichierCourant;   // fichier en cours, pour mfilename

    // Pile d'exécution : le nom, le fichier et la ligne de chaque cadre.
    // Tenue en permanence — une écriture d'entier par instruction — pour
    // que le message d'erreur puisse dire dans quel fichier et à quelle
    // ligne le calcul s'est arrêté, comme le fait MATLAB.
    std::vector<CadreErreur> cadres;

    // --- profileur et débogueur (Deboguage.h) ---
    Profil profil;
    Debogueur debogueur;
    // Les « try » en cours, et « eval(texte, secours) », qui en est un : une
    // erreur qui naît dedans est attrapée.
    int essaisEnCours = 0;
    // Rend la main à l'utilisateur ici même, en pause, et repart à son
    // ordre. « dbquit » lève InterruptionUtilisateur.
    void arreterIci();
    // De même, mais chez l'appelant de la fonction NOM, dont l'espace de
    // travail devient celui de l'invite : une vérification qui échoue
    // s'inspecte dans le test, non dans le cadre qui l'évalue. Sans appel de
    // NOM en cours, l'arrêt se fait ici même.
    void arreterChezAppelantDe(const std::string& nom);
    // Écrit l'avertissement, sauf s'il est éteint, et le note.
    void avertir(const std::string& message, const std::string& id);
    // Appelé avant chaque instruction quand le débogueur est armé. Rend la
    // main quand l'utilisateur reprend l'exécution.
    std::function<void(Interpreteur&, const std::string& fichier, int ligne)> crochetArret;

    // --- objets et classes (Objets.cpp) ---
    std::shared_ptr<DefinitionClasse> classeDe(const Valeur& v);
    bool classePossede(const Valeur& v, const std::string& methode);
    // Vrai quand le code en cours d'exécution est une méthode de « classe » :
    // MATLAB n'appelle alors ni subsref ni subsasgn, l'indexation à
    // l'intérieur d'une méthode reste celle du langage.
    bool dansMethodeDe(const std::string& classe) const;
    // Lève « Not enough input arguments. » si NOM, qui n'est pas une
    // variable, est un argument que l'appel en cours n'a pas fourni : ce
    // n'est alors ni un nom inconnu, ni la fonction du même nom.
    void exigerFourni(const std::string& nom) const;
    bool dansAccesseur(const std::string& accesseur, const Valeur& objet) const;
    std::vector<Valeur> appelerMethode(const Valeur& objet, const std::string& methode,
                                       std::vector<Valeur> args, int nargout);
    Valeur concatenerObjets(const std::vector<std::vector<Valeur>>& rangees);
    // Ce que devient M, une valeur « missing », dans un tableau de la classe
    // de MODELE : NaN, NaT, <undefined>, <missing>, ou le refus.
    Valeur manquantComme(const Valeur& m, const Valeur& modele);
    // Vrai si l'affectation « base(…) = v », dernier maillon K de CHAINE,
    // écrit une valeur « missing » dans un type qui a la sienne. Une table,
    // une cellule, un dictionnaire décident eux-mêmes de ce qu'ils en font.
    bool ecritManquant(const Valeur& base, const std::vector<ElementAcces>& chaine,
                       std::size_t k, const Valeur& v);
    std::size_t nomPointe(const std::string& nom, const std::vector<ElementAcces>& acces);
    std::string fichierExecute() const;
    std::string fichierDuCode() const;
    // Un point d'arrêt ou un pas demandé tombe-t-il sur cette ligne ?
    bool arretDemande(int ligne);
    void surveillerErreur(ErreurMatlab& e);
    Valeur substruct(const std::vector<ElementAcces>& chaine, std::size_t debut,
                     const Valeur* base);
    Valeur lireProprieteObjet(const Valeur& objet, const std::string& nom);
    // Indexation par defaut : celle qui a lieu quand la classe ne definit
    // pas « subsref ». C'est ce que rend « builtin('subsref', …) » de
    // MATLAB, et ce dont une methode « subsref » a besoin pour poursuivre
    // la chaine qu'elle n'a pas traitee elle-meme.
    Valeur indexerParDefaut(const Valeur& base, std::vector<Valeur>& idx, char genre);
    std::vector<Valeur> indexerListeParDefaut(const Valeur& base, std::vector<Valeur>& idx,
                                              char genre);
    Valeur ecrireProprieteObjet(Valeur objet, const std::string& nom, const Valeur& valeur);
    bool estCarte(const Valeur& v) const;
    std::shared_ptr<CarteAssociative> carteDe(const Valeur& v);
    Valeur creerCarte(std::shared_ptr<CarteAssociative> carte);
    Valeur lireCarte(const Valeur& carte, const Valeur& cle);
    void ecrireCarte(const Valeur& carte, const Valeur& cle, const Valeur& valeur);
    std::string cleCanonique(const Valeur& cle);
    // OBJET, une containers.Map, naît dans cet interpréteur : il reçoit un
    // numéro neuf, qui distingue deux cartes quand on compare leurs objets.
    void inscrireCarte(Valeur& objet);
    std::map<std::string, std::vector<Valeur>> auditeurs;  // événements

    // --- interfaces dans les figures (Controles.cpp) ---
    // L'objet dont le rappel s'exécute et sa figure : ce que rendent
    // « gcbo » et « gcbf ». Vides hors d'un rappel.
    Valeur objetRappel, figureRappel;
    // Les « uiwait » en cours, le plus récent au bout : « uiresume(f) »
    // lève ceux qui attendent la figure F.
    struct AttenteInterface {
        int figure = 0;
        bool levee = false;
    };
    std::vector<AttenteInterface> attentesInterface;
    // Les objets « timer » qui n'ont pas été supprimés (Minuteries.cpp).
    std::shared_ptr<Minuteries> minuteries;
    // À faire une fois, juste avant le premier rappel que traiterRappels
    // appelle ; rien si aucun n'est dû.
    std::function<void()> avantRappel;
    void annoncerRappel() {
        if (const auto avant = std::exchange(avantRappel, nullptr)) avant();
    }
    // Posés par le bureau, nuls dans la console. Le premier traite les
    // gestes en attente (« drawnow », « pause(0) ») ; le second attend en
    // les traitant, jusqu'à ce que FINI tienne ou que DELAI secondes
    // passent (« uiwait », « waitfor », « pause(n) ») — un délai négatif
    // n'a pas de fin.
    std::function<void(Interpreteur&)> crochetTraiterEvenements;
    std::function<void(Interpreteur&, const std::function<bool()>& fini, double delai)>
        crochetAttenteInterface;
    // Une boîte de dialogue modale (questdlg, inputdlg, listdlg, uigetfile,
    // uiputfile, uigetdir) : la demande et la réponse sont des structures
    // (Controles.cpp, matlibre_dialogue). Posé par le bureau, nul ailleurs.
    std::function<Valeur(Interpreteur&, const Valeur& demande)> crochetDialogue;
    // La boîte d'« uiprogressdlg » (ProgresApp.cpp), posés par le bureau. Le
    // premier montre les figures telles qu'elles sont. Le second envoie à la
    // fenêtre la boîte BOITE, si elle n'est pas nulle, et rend vrai si
    // l'utilisateur a demandé l'annulation ; aucun rappel ne s'exécute.
    std::function<void(Interpreteur&)> crochetMontrerFigures;
    std::function<bool(Interpreteur&, int figure, int controle, const Controle* boite)>
        crochetProgres;
    // « focus(c) » : le composant reçoit le clavier, sa fenêtre passe devant.
    std::function<void(Interpreteur&, int figure, int controle)> crochetFocus;

    // --- indexation (Indexation.cpp) ---
    Valeur indexer(const Valeur& base, std::vector<Valeur>& idx, char genre);
    bool valeurIntermediaire(const Valeur& base, const std::vector<ElementAcces>& chaine,
                             std::size_t debut, std::size_t fin, Valeur& sortie);
    std::vector<Valeur> indexerListe(const Valeur& base, std::vector<Valeur>& idx, char genre);
    Valeur ecrireIndex(Valeur base, std::vector<Valeur>& idx, const Valeur& v, char genre);
    // Écrit « base(idx) = v » ou « base{idx} = v » dans la valeur même,
    // sans la recopier. Rend faux, sans rien toucher, quand le cas demande
    // le chemin général : conversion de classe, croissance d'une matrice,
    // tableau creux, objet.
    bool ecrireIndexEnPlace(Valeur& base, std::vector<Valeur>& idx, const Valeur& v,
                            char genre);
    bool affecterAuFond(Valeur& racine, const std::vector<ElementAcces>& acces, const Valeur& v);
    Valeur affecterIndex(Valeur base, const std::vector<ElementAcces>& chaine, std::size_t k,
                         const Valeur& v, bool suppression);
    std::vector<Valeur> evaluerIndices(const std::vector<NoeudPtr>& args, const Valeur* base,
                                       int position, int total);

private:
    long long prochaineCarte_ = 1;
    // Les tables des cartes vivantes, que ~Interpreteur vide : une carte qui se
    // contient ne mourrait jamais. Les mortes s'enlèvent quand la liste atteint
    // menageCartes_.
    std::vector<std::weak_ptr<CarteAssociative>> cartes_;
    std::size_t menageCartes_ = 64;
    std::shared_ptr<FileNettoyages> nettoyages_ = std::make_shared<FileNettoyages>();
    void viderNettoyages();
    std::exception_ptr arretReporte_;
    // Le corps d'appelerUtilisateur, sa portée empilée puis dépilée.
    std::vector<Valeur> executerFonction(const std::shared_ptr<FonctionUtilisateur>& f,
                                         std::vector<Valeur>& args, int nargout);
    // La destruction d'un objet : l'événement ObjectBeingDestroyed, puis les
    // méthodes delete de la classe et de ses ancêtres. PREMIERE, si elle est
    // donnée, est celle qu'un appel explicite a trouvée, ARGS ses arguments.
    void detruireObjet(Valeur objet, const std::shared_ptr<FonctionUtilisateur>& premiere,
                       std::vector<Valeur>& args);
    // Les classes dont la méthode delete a déjà reçu l'objet, le temps de sa
    // destruction : « delete@Parent(obj) » ne la fait pas appeler deux fois.
    std::map<const ChampsStructure*, std::set<std::string>> destructions_;
    // Le corps de suivreInstruction : celle-ci n'y ajoute que la
    // conversion d'un manque de mémoire en erreur MATLAB.
    Flux executerInstructionBrute(const NoeudPtr& n);
    void couvrirUnite(const Noeud& n);
    bool finitBoucle(const NoeudPtr& corps, Flux& flux);
    static void leverFlux(Flux flux);
    // Le calcul direct d'une expression sur des doubles (Noeud::direct).
    bool reelDirect(const Noeud& n, double& r, bool& logique) const;
    bool condition(const NoeudPtr& n);
    void ecrireReel(const std::string& nom, double r);
    bool ecrireElementReel(const Noeud& cible, double r);
    static bool rangDirect(const Valeur& v, const double* indices, std::size_t nombre,
                           std::size_t& rang);
    std::vector<std::shared_ptr<Portee>> piles_;
    // Portée à rattacher au prochain appel d'une fonction imbriquée.
    std::shared_ptr<Portee> englobanteEnAttente_;
    std::shared_ptr<Portee> trouverPortee(const Portee* brut) const;
    std::unordered_map<std::string, EntreeNative> natifs_;
    std::vector<std::string> chemin_;
    std::vector<std::string> nomsArgumentsAppel_;
    std::map<std::string, std::string> indexM_;       // nom -> fichier
    std::map<std::string, std::string> indexClasses_; // nom -> fichier classdef
    // methode -> classe qui la declare, batie a la premiere demande.
    std::map<std::string, std::string> indexMethodes_;
    bool indexMethodesPret_ = false;
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> cacheFonctions_;
    // Le dossier courant tel qu'on l'a lu, à la génération GENERATION :
    // ses fichiers .m (nom -> chemin), et les fonctions qu'on en a déjà
    // compilées, qui ne valent que pour cette génération.
    struct DossierCourant {
        std::uint64_t generation = 0;
        bool lu = false;
        std::unordered_map<std::string, std::string> fichiers;
        std::unordered_map<std::string, std::shared_ptr<FonctionUtilisateur>> compilees;
    };
    mutable DossierCourant courant_;
    void lireDossierCourant() const;
    // Les dossiers « private » : la liste de chacun, par génération des
    // fichiers, les fonctions qu'on en a compilées, et les deux derniers
    // appelants : une construction d'objet va et vient entre le fichier qui
    // construit et celui de la classe, où s'évaluent les valeurs par défaut.
    struct ListePrivee {
        std::uint64_t generation = 0;
        bool lue = false;
        std::unordered_map<std::string, std::string> fichiers;
    };
    std::unordered_map<std::string, ListePrivee> privees_;
    std::unordered_map<std::string, std::pair<std::uint64_t, std::shared_ptr<FonctionUtilisateur>>>
        compileesPrivees_;
    struct MemoPrive {
        std::string fichier;
        std::uint64_t generation = 0;
        const ListePrivee* liste = nullptr;
    } memoPrive_[2];
    const ListePrivee* listePrivee();
    // La fonction NOM du dossier « private » que voit le fichier en cours,
    // ou nullptr.
    std::shared_ptr<FonctionUtilisateur> fonctionPrivee(const std::string& nom);
    // Profondeur des exécutions de texte ou de fichier en cours : 0 avant
    // une commande tapée, ce qui la distingue d'un eval.
    int niveauExecution_ = 0;
    // Le nombre de cadres au lancement du texte en cours — une commande tapée,
    // un eval. Une instruction exécutée à cette hauteur vient du texte : son
    // numéro de ligne n'est pas une ligne du fichier.
    std::size_t cadresDuTexte_ = 0;
    std::map<std::string, std::shared_ptr<DefinitionClasse>> cacheClasses_;
    std::map<std::string, Valeur> cacheEnumerations_;
    // Met C dans le cache ; une autre définition du même nom s'oublie
    // d'abord, avec ses sous-classes.
    void retenirClasse(const std::shared_ptr<DefinitionClasse>& c);
    // Garde dans le cache les classes que GARDER retient et dont aucun
    // ancêtre chargé n'est oublié ; oublie les autres et leurs membres
    // d'énumération.
    void filtrerClasses(const std::function<bool(const std::string&,
                                                 const DefinitionClasse&)>& garder);
    std::string racineToolbox_;
    std::vector<std::tuple<const Valeur*, int, int>> pileFin_;
    std::ostream* sortie_ = nullptr;
    std::ostream* erreur_ = nullptr;
    std::ostream* principale_ = nullptr;
    std::ostream* erreurPrincipale_ = nullptr;
    std::vector<std::shared_ptr<std::ostringstream>> copies_;
    friend class DetournerAffichage;

    Valeur evaluerAcces(const NoeudPtr& n, int nargout, std::vector<Valeur>* multi);
    bool estDeClasse(const Valeur& v, const std::string& classe);
    Valeur convertirEnClasse(const Valeur& v, const std::string& classe);
    Valeur ajusterTaille(Valeur v, const std::vector<int>& taille);
    Valeur conformer(const Declaration& d, Valeur v);
    void validerArgument(const Declaration& d, Valeur v, const std::string& prefixe);
    Valeur defautImplicite(const Declaration& d);
    std::size_t lireSansCopie(const std::string& nom, const NoeudPtr& n,
                              std::vector<Valeur>& courant);
    void affecter(const NoeudPtr& cible, const Valeur& v);
    bool affecterEnPlace(const NoeudPtr& cible, const Valeur& v);
    bool indiceSansEffet(const NoeudPtr& n);
    std::vector<NoeudPtr> ciblesChamp(const NoeudPtr& cible);
    bool champParElement(const Valeur& p);
    void affecterElements(const std::vector<NoeudPtr>& cibles, const std::vector<Valeur>& r,
                          std::size_t& pris);
    std::vector<std::size_t> ciblesCellule(const NoeudPtr& cible, bool* aucune = nullptr);
    friend struct GardePortee;
};

// Utilitaires partagés par la bibliothèque.
Valeur listeVersCellule(const std::vector<Valeur>& v);
bool estColonMagique(const Valeur& v);

bool porteeRetenue(const std::shared_ptr<Portee>& portee);   // Retenues.cpp

struct GardePortee {
    Interpreteur& it;
    explicit GardePortee(Interpreteur& i, std::shared_ptr<Portee> p);
    ~GardePortee();
};

// Un « try » en cours, le temps de ce qu'il essaie.
struct GardeEssai {
    int& essais;
    explicit GardeEssai(int& n) : essais(n) { ++essais; }
    ~GardeEssai() { --essais; }
    GardeEssai(const GardeEssai&) = delete;
    GardeEssai& operator=(const GardeEssai&) = delete;
};

// Empile un cadre d'exécution — nom, fichier, ligne — pour la durée d'un
// appel, et le dépile en sortant.
struct GardeCadre {
    Interpreteur& it;
    GardeCadre(Interpreteur& i, const std::string& nom, const std::string& fichier);
    ~GardeCadre();
};

// Le nom qu'un message d'erreur donne à un cadre : celui de la fonction,
// ou celui du fichier pour un script.
std::string nomCourt(const std::string& nom, const std::string& fichier);

// Le nom d'une fonction avec celles qui la contiennent : « hote/imbriquee ».
std::string nomDansLaPile(const FonctionUtilisateur& f);

// Crochets posés par la bibliothèque graphique : ils donnent aux poignées
// de figure et d'axes leurs propriétés — « ax.XTick », « f.Name ». Rendent
// vrai quand la propriété leur appartient.
extern std::function<bool(Interpreteur&, const Valeur&, const std::string&, const Valeur&)>
    crochetEcrirePropriete;
extern std::function<bool(Interpreteur&, const Valeur&, const std::string&, Valeur&)>
    crochetLirePropriete;
// Et celui qui supprime : « delete(h) » sur une poignee doit retirer
// l'objet du trace, non chercher un fichier de ce nom.
extern std::function<bool(Interpreteur&, const Valeur&)> crochetSupprimerGraphique;
// Un objet « handle » va être supprimé : l'événement ObjectBeingDestroyed.
extern std::function<void(Interpreteur&, const Valeur&)> crochetDestruction;
// « f(ax, ...) » ou « f(..., 'Parent', ax) » d'un tracé de toolbox/ : rend
// AX courant et le retire des arguments ; ce qui est rendu remet l'axe
// d'avant en disparaissant. Nul si la fonction n'est pas de celles-là.
extern std::shared_ptr<void> (*crochetAxeVise)(Interpreteur&, const FonctionUtilisateur&,
                                               std::vector<Valeur>&);
// Et celui qui montre une poignée comme MATLAB : « Figure (1) with
// properties: Number, Name, Color… » au lieu de ses champs internes. Rend
// vrai et remplit VUE (un objet dont les champs sont les propriétés
// montrées) quand la valeur est une poignée graphique.
extern std::function<bool(Interpreteur&, const Valeur&, Valeur&)> crochetVueGraphique;
// Les événements de propriété (E4) : PreSet, PostSet, PreGet, PostGet,
// signalés sur un objet poignée dont la propriété est observable. Posé par
// la bibliothèque des événements.
extern std::function<void(Interpreteur&, const Valeur&, const std::string&, const char*)>
    crochetEvenementPropriete;

}  // namespace matlibre
