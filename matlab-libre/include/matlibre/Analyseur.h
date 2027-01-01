// Analyseur.h — grammaire du langage MATLAB.
//
// Descente récursive, avec les priorités documentées par MathWorks, de la
// plus forte à la plus faible :
//   ' .' ^ .^   |  + - ~ (unaires)  |  * / \ .* ./ .\  |  + -  |  :
//   < <= > >= == ~=  |  &  |  |  |  &&  |  ||
// La transposition et la puissance ont le même rang, de gauche à droite :
// 2^3^2 vaut 64, et a^b' est (a^b)'.
#pragma once

#include <set>
#include <string>
#include <vector>

#include "matlibre/Arbre.h"
#include "matlibre/Couverture.h"
#include "matlibre/Lexeur.h"

namespace matlibre {

class Analyseur {
public:
    // RELEVE reçoit, s'il est donné, les unités que compte la couverture.
    Analyseur(std::vector<Jeton> jetons, std::string origine,
              std::vector<UniteCouverte>* releve = nullptr);

    UniteCompilee analyserUnite();  // un fichier entier
    NoeudPtr analyserBloc();        // une suite d'instructions (eval, REPL)

private:
    // La profondeur de la descente récursive. Au-delà de PROFONDEUR_MAX
    // emboîtements — parenthèses, crochets, blocs, opérateurs unaires —,
    // l'analyse s'arrête sur une erreur de syntaxe : dix mille parenthèses
    // faisaient déborder la pile et tomber le programme. 256 laisse de la
    // marge sous la pile d'un mégaoctet du fil principal de Windows, et
    // sous AddressSanitizer, dont les cadres sont bien plus gros.
    static constexpr int PROFONDEUR_MAX = 256;
    int profondeur_ = 0;
    struct Descente {
        Analyseur& a;
        explicit Descente(Analyseur& analyseur);
        ~Descente() { --a.profondeur_; }
    };
    std::vector<Jeton> j_;
    std::size_t i_ = 0;
    std::string origine_;
    std::vector<UniteCouverte>* releve_ = nullptr;
    // L'unité qui va du jeton DEBUT à celui qu'on vient de lire : sa clé.
    unsigned relever(std::size_t debut, const std::string& fonction = std::string());
    int dansIndice_ = 0;   // « end » et « : » ont un sens particulier
    int dansTableau_ = 0;  // les blancs séparent les éléments
    // Vrai quand « primaire » vient de lire un groupe « ( ... ) » : c'est
    // ce qui permet de refuser « (a)(b) », une multiplication oubliée.
    bool groupeParenthese_ = false;

    const Jeton& jeton(int k = 0) const;
    bool fini() const;
    void avancer() { if (i_ + 1 < j_.size()) ++i_; }
    bool accepterOp(const char* s);
    bool accepterMot(const char* s);
    void exigerOp(const char* s);
    void exigerMotFin();
    bool motFin() const;
    // Les mots reserves au seul classdef : « properties », « methods »,
    // « events », « enumeration ». Ailleurs ce sont des fonctions.
    bool motDeClasse(const char* s) const;
    void sauterSeparateurs();
    void sauterFinsLignes();
    [[noreturn]] void erreurSyntaxe(const std::string& msg) const;

    NoeudPtr bloc(const std::vector<std::string>& fins);
    NoeudPtr instruction();
    NoeudPtr instructionSi();
    NoeudPtr instructionPour(bool parallele);
    bool fonctionsTerminees_ = false;  // le fichier ferme ses fonctions par « end »
    bool detecterFonctionsTerminees() const;
    NoeudPtr instructionTantQue();
    NoeudPtr instructionFaire();
    NoeudPtr instructionChoix();
    NoeudPtr instructionEssayer();
    NoeudPtr instructionSimple(TypeN t);
    NoeudPtr instructionDeclaration(TypeN t);
    NoeudPtr instructionCommande();
    NoeudPtr commandeOuOperation();
    NoeudPtr affectationOuExpression();
    void terminer(NoeudPtr n);
    bool ressembleCommande() const;
    // Noms deja vus comme cible d'affectation, variable de boucle, entree
    // ou sortie de fonction. MATLAB s'en sert pour trancher entre la
    // syntaxe commande et une expression : « x -1 » soustrait quand x est
    // une variable, et appelle x('-1') quand c'est une fonction.
    std::set<std::string> variablesVues_;
    // Ce qu'importe la fonction, ou le script, qu'on lit.
    std::vector<std::string> importations_;
    std::string nomFonction_;  // la fonction dont on lit le corps
    void noterVariable(const NoeudPtr& cible);

    std::shared_ptr<FonctionUtilisateur> definitionFonction();
    // L'en-tête d'une fonction : sorties, nom (get.X, set.X), entrées.
    void enteteFonction(FonctionUtilisateur& f);
    // Une méthode abstraite : sa signature seule, sans corps ni « end ».
    std::shared_ptr<FonctionUtilisateur> signatureMethode();
    std::shared_ptr<DefinitionClasse> definitionClasse();
    // Les attributs entre parenthèses d'un « classdef », « properties »,
    // « methods » ou « events » : « (Nom) », « (~Nom) », « (Nom = valeur) ».
    struct AttributLu {
        std::string nom;
        bool vrai = true;            // valeur logique
        bool aNiveau = false;        // valeur d'accès : public, ?A, {?A,?B}...
        double nombre = 0;           // valeur numérique (PartialMatchPriority = 2)
        bool autreValeur = false;    // une autre valeur, sautée (TestTags = {...})
        std::vector<std::string> textes;  // ses textes littéraux
        NoeudPtr expression;              // SharedTestFixtures = {...}
        NiveauAcces niveau;
    };
    std::vector<AttributLu> attributs();
    // Les blocs « arguments » en tête d'une fonction, et une déclaration :
    // la suite d'un nom, « (1,:) double {mustBePositive} = 3 ».
    bool debutBlocArguments() const;
    void blocArguments(FonctionUtilisateur& f);
    void suiteDeclaration(Declaration& d, const NoeudPtr& valeur);

    NoeudPtr expression();
    NoeudPtr ouCourt();
    NoeudPtr etCourt();
    NoeudPtr ouBinaire();
    NoeudPtr etBinaire();
    NoeudPtr comparaison();
    NoeudPtr plage();
    NoeudPtr additif();
    NoeudPtr multiplicatif();
    NoeudPtr unaire();
    NoeudPtr puissance();
    // TRANSPOSITIONS faux : s'arrête avant « ' » et « .' », que l'exposant
    // d'une puissance laisse à la puissance entière.
    NoeudPtr postfixe(bool transpositions = true);
    NoeudPtr primaire();
    NoeudPtr litteralTableau(bool cellule);
    std::vector<NoeudPtr> listeArguments(const char* fermeture, bool* nomValeur = nullptr);
    bool nouvelElement() const;
};

UniteCompilee compiler(const std::string& source, const std::string& origine,
                       std::vector<UniteCouverte>* releve = nullptr);
NoeudPtr compilerBloc(const std::string& source, const std::string& origine);
// « paquet.f », « paquet.* » : ce qu'« import » accepte.
bool importationValide(const std::string& nom);

}  // namespace matlibre
