// Arbre.h — l'arbre syntaxique produit par l'analyseur.
//
// Un seul type de nœud porte toutes les formes du langage : c'est moins
// typé qu'une hiérarchie de classes, mais l'interpréteur n'a alors qu'un
// seul « switch » à tenir, et l'arbre se sérialise sans effort.
#pragma once

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>

#include "matlibre/Valeur.h"

namespace matlibre {

enum class TypeN {
    // --- expressions ---
    Nombre, Litteral, LitteralChaine, Ident, FinIndice, DeuxPointsSeul,
    OpBinaire, OpUnaire, OpPostfixe, Plage, Matrice, Cellule, Acces,
    Anonyme, PoigneeNom,
    // --- instructions ---
    Bloc, Expression, Affectation, Si, Pour, TantQue, FaireJusqua, Choix,
    Essayer, Rupture, Continuer, Retour, Global, Persistant, Commande,
    Rien
};

struct Noeud;
using NoeudPtr = std::shared_ptr<Noeud>;

struct ElementAcces {
    char genre = '(';  // '(' indice, '{' cellule, '.' champ, '?' champ dynamique
    std::vector<NoeudPtr> args;
    std::string nom;
    // « f(x, Nom=valeur) » : des arguments écrits sous la forme nom=valeur,
    // devenus "Nom", valeur. Ils ne vont qu'à un appel, non à une indexation.
    bool nomValeur = false;
};

struct Noeud {
    TypeN type = TypeN::Rien;
    std::string texte;              // nom, opérateur, littéral
    double nombre = 0.0;
    // « 0x2A », « 0b101s8 » : la valeur entière du littéral, dont TEXTE garde
    // l'écriture.
    std::shared_ptr<const Valeur> constante;
    bool imaginaire = false;
    bool afficher = false;          // instruction sans point-virgule
    bool drapeau = false;           // « else », « otherwise », « [cibles] = »…
    // Une expression qui peut se calculer sur des doubles, sans fabriquer de
    // valeurs (Interpreteur::reelDirect) : sa hauteur, nulle si elle ne le
    // peut pas ; et l'opérateur, en un caractère. L'analyseur les pose.
    unsigned char direct = 0;
    char op = 0;
    // « a + b + c + … » penche tout entier à gauche : le nombre d'opérateurs
    // de la même famille — les deux logiques à court-circuit, ou tous les
    // autres — qui s'enchaînent par leur premier opérande, celui-ci compris,
    // borné à 65535. Au-delà de CHAINE_LONGUE, l'arbre se suit en boucle.
    unsigned short chaine = 0;
    int ligne = 0;
    // Où commence, dans son fichier, ce que compte la couverture
    // (Couverture.h) ; 0 pour ce qu'elle ne compte pas.
    unsigned unite = 0;
    std::vector<NoeudPtr> enfants;
    std::vector<NoeudPtr> cibles;   // membres de gauche d'une affectation
    std::vector<std::vector<NoeudPtr>> rangees;  // littéraux [ ] et { }
    std::vector<ElementAcces> acces;
    std::vector<std::string> noms;  // paramètres d'une fonction anonyme, global…

    static NoeudPtr creer(TypeN t) {
        auto n = std::make_shared<Noeud>();
        n->type = t;
        return n;
    }

    bool estOperateur() const {
        return type == TypeN::OpBinaire || type == TypeN::OpPostfixe;
    }
    bool estLogiqueCourt() const { return op == '&' || op == '|'; }

    // Pose « direct », « op » et « chaine », une fois les enfants connus.
    void marquerDirect() {
        static constexpr unsigned char kHauteurMax = 12;
        direct = 0;
        op = 0;
        chaine = 0;
        unsigned char h = 0;
        auto ajouter = [&h](const NoeudPtr& e) {
            const unsigned char d =
                !e || (e->type == TypeN::Nombre && (e->imaginaire || e->constante)) ? 0
                : e->type == TypeN::Nombre || e->type == TypeN::Ident ? 1
                                                                      : e->direct;
            h = std::max(h, d);
            return d > 0 && d < kHauteurMax;
        };
        if (type == TypeN::OpBinaire) {
            static const struct { const char* texte; char op; } connus[] = {
                {"+", '+'}, {"-", '-'}, {"*", '*'}, {".*", '*'}, {"/", '/'}, {"./", '/'},
                {"^", '^'}, {".^", '^'}, {"<", '<'}, {"<=", 'l'}, {">", '>'}, {">=", 'g'},
                {"==", '='}, {"~=", '!'}, {"&&", '&'}, {"||", '|'}};
            for (const auto& c : connus)
                if (texte == c.texte) op = c.op;
        }
        if (estOperateur() && !enfants.empty() && enfants[0]) {
            const Noeud& gauche = *enfants[0];
            const bool suite = gauche.estOperateur() &&
                               gauche.estLogiqueCourt() == estLogiqueCourt();
            chaine = !suite ? 1
                            : (unsigned short)std::min<unsigned>(gauche.chaine + 1u, 65535u);
        }
        if (type == TypeN::OpBinaire) {
            if (!op || op == '&' || op == '|' || enfants.size() != 2) return;
        } else if (type == TypeN::OpUnaire) {
            op = texte == "-" ? 'm' : texte == "~" ? '~' : 0;
            if (!op || enfants.size() != 1) return;
        } else if (type == TypeN::Acces) {
            // v(k) ou v(i,j), d'une variable
            if (acces.size() != 1 || acces[0].genre != '(' || acces[0].nomValeur ||
                acces[0].args.empty() || acces[0].args.size() > 2 || enfants.size() != 1 ||
                !enfants[0] || enfants[0]->type != TypeN::Ident)
                return;
            for (const auto& a : acces[0].args)
                if (!ajouter(a)) return;
        } else {
            return;
        }
        if (type != TypeN::Acces)
            for (const auto& e : enfants)
                if (!ajouter(e)) return;
        direct = (unsigned char)(h + 1);
    }

    Noeud() = default;
    Noeud(const Noeud&) = default;
    Noeud(Noeud&&) = default;
    Noeud& operator=(const Noeud&) = default;
    Noeud& operator=(Noeud&&) = default;
    // La destruction est itérative : une somme de cent mille termes est un
    // arbre de cent mille niveaux, et le destructeur récursif d'avant
    // faisait déborder la pile. Les enfants dont ce nœud est le seul
    // propriétaire passent dans une pile de travail, et chacun meurt après
    // avoir donné les siens.
    ~Noeud() {
        std::vector<NoeudPtr> pile;
        auto prendre = [&pile](Noeud& n) {
            auto vider = [&pile](std::vector<NoeudPtr>& v) {
                for (auto& e : v)
                    if (e && e.use_count() == 1) pile.push_back(std::move(e));
            };
            vider(n.enfants);
            vider(n.cibles);
            for (auto& r : n.rangees) vider(r);
            for (auto& a : n.acces) vider(a.args);
        };
        prendre(*this);
        while (!pile.empty()) {
            NoeudPtr n = std::move(pile.back());
            pile.pop_back();
            prendre(*n);
        }
    }
};

// Une somme de cent mille termes est un arbre de cent mille niveaux, que la
// récursion ne descend pas : environ 800 octets de pile par terme à
// l'évaluation. Une chaîne plus longue que CHAINE_LONGUE se suit en boucle ;
// en deçà, la récursion reste, et ne coûte rien de plus qu'avant.
constexpr unsigned CHAINE_LONGUE = 32;

// Empile les opérateurs de la chaîne qui commence en N, du dernier calculé au
// premier, tant qu'elle compte plus de COURTE opérateurs ; rend ce qui reste à
// gauche du plus profond.
inline const NoeudPtr& descendreChaine(const NoeudPtr& n, std::vector<const Noeud*>& maillons,
                                       unsigned courte = CHAINE_LONGUE) {
    const NoeudPtr* p = &n;
    while ((*p)->chaine > courte) {
        maillons.push_back(p->get());
        p = &(*p)->enfants[0];
    }
    return *p;
}

// Le niveau d'accès d'un membre de classe, tel que le fixent les attributs
// Access, GetAccess et SetAccess : public ; protected (la classe et ses
// sous-classes) ; private (la classe seule) ; immutable (SetAccess : le seul
// constructeur écrit) ; ou une liste de classes, « ?A » ou « {?A, ?B } »,
// qui ont accès avec la classe elle-même — vide, elle vaut private.
enum class Visibilite : unsigned char { Publique, Protegee, Privee, Immuable, Liste };
struct NiveauAcces {
    Visibilite genre = Visibilite::Publique;
    std::vector<std::string> classes;   // Liste : les classes nommées
    bool publique() const { return genre == Visibilite::Publique; }
};

// Les attributs d'une propriété. Une classe n'en garde que pour les
// propriétés qui en ont d'autres que ceux par défaut : une classe sans
// attribut n'en porte aucun, et ses accès ne coûtent rien de plus.
struct AttributsPropriete {
    NiveauAcces lecture, ecriture;      // Access fixe les deux
    bool constante = false, cachee = false, abstraite = false;
    bool observable = false;            // SetObservable : PreSet et PostSet
    bool observableLecture = false;     // GetObservable : PreGet et PostGet
    std::string definisseur;            // la classe qui la déclare
    // TestParameter, MethodSetupParameter ou ClassSetupParameter : un
    // paramètre des tests de matlab.unittest. Vide pour toute autre.
    std::string parametreTest;
    // PartialMatchPriority : entre deux propriétés qu'un nom abrégé désigne,
    // « get » et « set » prennent celle dont le nombre est le plus petit.
    int prioritePartielle = 1;
    bool parDefaut() const {
        return lecture.publique() && ecriture.publique() && !constante && !cachee &&
               !abstraite && !observable && !observableLecture && parametreTest.empty() &&
               prioritePartielle == 1;
    }
};

struct DefinitionClasse;

// Ce qu'une ligne d'un bloc « arguments », ou une propriété d'une classe,
// demande de sa valeur : « nom (dimensions) classe {validateurs} = défaut ».
struct Declaration {
    std::string nom;                 // l'argument, l'option ou la propriété
    std::string structure;           // « opts » de « opts.Option »
    bool aTaille = false;
    std::vector<int> taille;         // -1 pour « : »
    std::string classe;              // vide : aucune
    std::vector<NoeudPtr> validateurs;   // des appels, l'argument compris
    NoeudPtr defaut;                 // vide : argument requis
    bool contrainte() const { return aTaille || !classe.empty() || !validateurs.empty(); }
};

// Les blocs « arguments » d'une fonction.
struct ValidationFonction {
    enum class Genre { Libre, Requis, Facultatif, Repete, Structure };
    struct Argument {
        Genre genre = Genre::Libre;  // Libre : dans la signature, non déclaré
        Declaration declaration;
    };
    bool entreesDeclarees = false;       // un bloc d'entrées existe
    std::vector<Argument> entrees;       // une par entrée de la signature
    std::vector<Declaration> options;    // les arguments nom-valeur
    std::string structureClasse, classeOptions;   // « opts.?Classe »
    std::map<std::string, Declaration> sorties;
    bool optionsNommees() const { return !options.empty() || !classeOptions.empty(); }
    // Le nombre d'arguments de position déclarés : nargin(f).
    int positionnels() const {
        int n = 0;
        for (const auto& a : entrees) n += a.genre != Genre::Structure;
        return n;
    }
};

// Ajoute à NOMS les identificateurs que cite un arbre.
void nomsCites(const NoeudPtr& n, std::unordered_set<std::string>& noms);

struct FonctionUtilisateur {
    std::string nom;
    std::vector<std::string> entrees;
    std::vector<std::string> sorties;
    NoeudPtr corps;
    std::string fichier;
    // Pour une fonction imbriquée, celle qui la contient, avec les siennes :
    // « hote », ou « hote/milieu ».
    std::string englobante;
    std::string aide;  // bloc de commentaires d'en-tête
    // Nom de la classe propriétaire quand la fonction est une méthode : à
    // l'intérieur d'une méthode, l'indexation d'un objet de cette classe
    // reste l'indexation par défaut, subsref/subsasgn ne sont pas appelés.
    std::string classeProprietaire;
    // Sous-fonctions du même fichier, visibles seulement depuis lui. Les
    // références sont faibles : les fonctions d'un fichier se voient
    // toutes entre elles, et des références fortes feraient des cycles que
    // rien ne libère — l'arbre d'un fichier oublié du cache restait en
    // mémoire. Ce qui les fait vivre, c'est leur groupe.
    std::map<std::string, std::weak_ptr<FonctionUtilisateur>> voisines;
    // Le groupe des fonctions du fichier : un pointeur vers l'une d'elles
    // rendu hors du fichier en partage le compte, si bien que tant que
    // l'une vit, toutes vivent.
    std::weak_ptr<void> groupe;
    // Les groupes que cette fonction fait vivre : les fonctions locales
    // d'un script qu'elle enveloppe, ou celles qu'un texte exécuté pendant
    // qu'elle tourne a définies.
    std::vector<std::shared_ptr<void>> groupesPossedes;
    // Fonctions imbriquées, écrites dans le corps de celle-ci : elles
    // partagent son espace de travail, comme le veut MATLAB.
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> imbriquees;
    // Ses variables à elle, si elle a des imbriquées : « its input and output
    // arguments, and any variables assigned in the parent function » (page
    // « Nested Functions »). Ce sont celles que les imbriquées partagent.
    std::set<std::string> variablesPropres;
    // Tous les noms que lisent ses imbriquées, à toute profondeur : ce qu'une
    // poignée vers l'une d'elles garde, « the values of variables explicitly
    // referenced by the nested function » (même page).
    std::unordered_set<std::string> nomsDesImbriquees;
    bool estArgument(const std::string& v) const {
        return std::find(entrees.begin(), entrees.end(), v) != entrees.end() ||
               std::find(sorties.begin(), sorties.end(), v) != sorties.end();
    }
    bool imbriquee = false;   // vraie pour une fonction écrite dans une autre
    // Vraie pour un fichier .m sans « function » : un script. MATLAB
    // l'exécute dans l'espace de travail de l'appelant, pas dans le sien —
    // c'est toute la différence entre un script et une fonction.
    bool script = false;
    // Les attributs d'une méthode : son accès, Hidden, Sealed, et les noms
    // des autres attributs posés à vrai (Test, TestMethodSetup... que lit
    // matlab.unittest).
    NiveauAcces acces;
    bool cachee = false, scellee = false;
    std::vector<std::string> etiquettes;
    std::vector<std::string> marques;   // TestTags = {...}
    std::string combinaison;            // ParameterCombination = '...'
    int ligne = 0;                      // celle du mot « function »
    unsigned unite = 0;                 // sa place pour la couverture
    // La première fonction d'un fichier de fonctions : localfunctions ne la
    // compte pas parmi les fonctions locales.
    bool principale = false;
    // Pour un constructeur : appelle-t-il « obj@Parent » ? Calculé une fois
    // par parent, sous le verrou de Communs.cpp.
    mutable std::map<std::string, bool> appelleParent;
    // La classe dont le code a accès aux membres restreints : celle d'une
    // méthode, d'un accesseur, d'une fonction locale du fichier classdef,
    // et de leurs fonctions imbriquées. Vide hors d'une classe.
    std::weak_ptr<DefinitionClasse> classeAcces;
    // Son nom : vider le cache des classes (addpath, rehash, clear
    // functions) détruit la définition, et une poignée née dans une
    // méthode doit pouvoir retrouver la nouvelle.
    std::string nomClasseAcces;
    bool constructeur = false;
    // Ses blocs « arguments », ou rien.
    std::shared_ptr<ValidationFonction> validation;
    // Ce qu'elle importe (« import paquet.* »), ou rien. Une importation vaut
    // pour toute la fonction, code qui la précède compris.
    std::shared_ptr<const std::vector<std::string>> importations;
    bool variadiqueEntree() const {
        return !entrees.empty() && entrees.back() == "varargin";
    }
    bool variadiqueSortie() const {
        return !sorties.empty() && sorties.back() == "varargout";
    }
};

// Description d'une classe « classdef ».
struct DefinitionClasse {
    std::string nom;
    std::vector<std::string> parents;
    bool poignee = false;  // < handle
    std::vector<std::string> ordreProprietes;
    std::vector<std::string> ordreDeclaration;   // avec les dépendantes
    std::map<std::string, NoeudPtr> defauts;  // valeur par défaut (expression)
    // La taille, la classe et les validateurs des propriétés qui en ont.
    std::map<std::string, std::shared_ptr<Declaration>> validations;
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> methodes;
    std::vector<std::string> constantes;
    std::vector<std::string> dependantes;   // propriétés calculées par get.
    std::vector<std::string> statiques;     // méthodes appelables sans objet
    std::vector<std::string> evenements;    // noms déclarés par « events »
    // Noms déclarés par « enumeration », et les arguments de chacun —
    // « Mardi(2) » : la valeur d'un membre d'une énumération entière, ou
    // ce que reçoit le constructeur.
    std::vector<std::string> enumerations;
    std::vector<std::vector<NoeudPtr>> argumentsEnumeration;
    // Les attributs de la classe (« classdef (Abstract, Sealed) C »), ceux
    // de ses propriétés qui en ont, et ses méthodes abstraites : des
    // signatures sans corps, hors de « methodes » — on ne les appelle pas.
    bool abstraite = false, scellee = false;
    std::vector<std::string> marques;   // TestTags de la classe
    NoeudPtr fixationsPartagees;        // SharedTestFixtures = {...}, ou rien
    std::map<std::string, AttributsPropriete> attributsProprietes;
    std::map<std::string, std::shared_ptr<FonctionUtilisateur>> methodesAbstraites;
    // Les méthodes, dans l'ordre où le fichier les déclare.
    std::vector<std::string> ordreMethodes;
    // Ce qu'une classe concrète doit encore définir : les membres abstraits
    // hérités qu'elle n'implémente pas (rempli avec l'héritage).
    std::vector<std::string> aImplementer;
    // Ses destructeurs — sa méthode delete, puis celles de ses ancêtres —,
    // dans l'ordre où la destruction d'un objet les appelle, chacun avec sa
    // distance dans l'héritage.
    std::vector<std::pair<int, std::shared_ptr<FonctionUtilisateur>>> destructeurs;
    bool definitAbstraits = false;   // déclare elle-même un membre abstrait
    // Vrais si l'une des propriétés restreint sa lecture (GetAccess) ou son
    // écriture (SetAccess, Constant) : seules ces classes paient un contrôle
    // à la lecture ou à l'écriture d'une propriété.
    bool lecturesControlees = false, ecrituresControlees = false;
    // Les fonctions locales du fichier classdef, écrites après « end » :
    // le contexte des valeurs par défaut (contexteDefauts) les voit.
    std::map<std::string, std::weak_ptr<FonctionUtilisateur>> fonctionsLocales;
    // Vrai si une propriété est cachée (Hidden) ou non publique en lecture :
    // properties, fieldnames et l'affichage ne la montrent pas.
    bool membresMasques = false;
    // Vrai si une propriété est SetObservable ou GetObservable : seules ces
    // classes signalent les événements de propriété (E4).
    bool proprietesObservees = false;
    bool proprieteVisible(const std::string& nom) const {
        const AttributsPropriete* a = attributsDe(nom);
        return !a || (!a->cachee && a->lecture.publique());
    }
    // Le contexte où s'évaluent toujours les valeurs par défaut et les
    // constantes de la classe, sauf les littéraux (evaluerDansClasse) :
    // elles y lisent ses membres privés (« Defaut = C.CLE_PRIVEE »), son
    // dossier private/ et ses fonctions locales, avec les droits de la
    // classe et non ceux de qui la construit.
    std::shared_ptr<FonctionUtilisateur> contexteDefauts;
    // Les valeurs par défaut et les constantes déjà évaluées, rangées dans
    // la classe qui les déclare : une fois par classe, comme MATLAB. Elles
    // s'oublient avec la définition (clear classes, clear C, rehash).
    std::map<std::string, Valeur> defautsEvalues;
    // Les noms (« pi », « true »...) que la classe redéfinit, ou non, dans
    // son dossier private/ : cherchés une fois.
    std::map<std::string, bool> nomsMasques;
    // La classe qui déclare chaque valeur par défaut héritée : elle s'évalue
    // dans son contexte, non dans celui de la sous-classe.
    std::map<std::string, std::string> origineDefauts;
    const AttributsPropriete* attributsDe(const std::string& nom) const {
        auto it = attributsProprietes.find(nom);
        return it == attributsProprietes.end() ? nullptr : &it->second;
    }
    bool estEnumeration() const { return !enumerations.empty(); }
    // Les ancetres transitifs, parents des parents compris. « isa » les
    // consulte : un objet est de la classe de chacun d'eux.
    std::vector<std::string> ancetres;
    bool heritageFait = false;
    // Les parents introuvables quand la classe s'est chargée : elle est
    // incomplète, et se relit dès que le chemin change.
    std::vector<std::string> parentsAbsents;
    std::string aide;
    std::string fichier;   // d'où elle vient, pour « help » et le navigateur
    // L'empreinte du texte lu dans ce fichier : une réindexation du chemin
    // (addpath, rehash, un fichier enregistré) garde la classe, ses valeurs
    // par défaut évaluées comprises, tant que son fichier est le même.
    std::size_t empreinteSource = 0;
    bool sourceConnue = false;
    // Le groupe de ses méthodes et des fonctions locales de son fichier.
    std::shared_ptr<void> groupe;
    bool aMethode(const std::string& nom) const { return methodes.count(nom) > 0; }
    bool estStatique(const std::string& nom) const {
        for (const auto& s : statiques)
            if (s == nom) return true;
        return false;
    }
};

struct UniteCompilee {
    NoeudPtr script;  // instructions de tête (script) — peut être nul
    std::vector<std::shared_ptr<FonctionUtilisateur>> fonctions;
    std::vector<std::shared_ptr<DefinitionClasse>> classes;
    std::shared_ptr<const std::vector<std::string>> importations;   // du script
    std::string aide;
};

}  // namespace matlibre
