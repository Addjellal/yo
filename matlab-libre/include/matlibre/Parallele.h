// Parallele.h — exécution parallèle réelle de parfor, spmd et parfeval.
//
// Le modèle est celui de MATLAB : un pool de travailleurs indépendants.
// Chaque travailleur est un interpréteur complet, avec son propre espace de
// travail ; rien n'est partagé, tout circule par copie. C'est ce qui rend
// l'exécution sûre sans verrou dans l'interpréteur lui-même.
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "matlibre/Arbre.h"
#include "matlibre/Valeur.h"

namespace matlibre {

class Interpreteur;

// Classification des variables d'un corps de parfor, telle que la décrit la
// documentation MathWorks (« Classification of Variables in parfor-Loops »).
struct PlanParfor {
    bool utilisable = false;         // faux : on retombe sur le séquentiel
    std::string raison;              // pourquoi, le cas échéant
    std::string variableBoucle;
    // Lues seulement, ou objets dont une propriété change : broadcast.
    // Dit aussi quand le plan n'est pas utilisable.
    std::vector<std::string> diffusees;
    // Écrite en X(i) = ..., X(i, :) = ..., X(:, i) = ...
    struct Tranche {
        std::string nom;
        std::string indices;   // « i » pour la variable de boucle, « : »
    };
    std::vector<Tranche> tranches;
    std::vector<std::string> reductions;   // X = X op ...
    std::map<std::string, std::string> operateurReduction;  // nom -> "+", "*", "[]"…
    std::vector<std::string> temporaires;  // écrites puis relues dans l'itération
};

PlanParfor analyserParfor(const NoeudPtr& boucle, const std::string& variableBoucle,
                          const Interpreteur& it);

// Nombre de travailleurs du pool courant (0 = pas de pool ouvert).
int taillePool();
void definirTaillePool(int n);
int coeursDisponibles();

// Exécute le corps « boucle » sur les itérations données, en parallèle.
// Rend faux si le plan n'est pas parallélisable : l'appelant reprend alors
// le chemin séquentiel.
bool executerParforParallele(Interpreteur& it, const NoeudPtr& boucle,
                             const std::vector<Valeur>& iterations, const PlanParfor& plan);

// Une boucle parfor qui tourne sur place — corps non classable, un seul
// ouvrier, une seule itération — travaille sur des copies des objets, comme
// sur un ouvrier : son résultat ne dépend pas du nombre de cœurs. Les
// variables NOMS reprennent leurs objets à la fin.
class CopiesSurPlace {
public:
    CopiesSurPlace(Interpreteur& it, const std::vector<std::string>& noms);
    ~CopiesSurPlace();
    CopiesSurPlace(const CopiesSurPlace&) = delete;
    CopiesSurPlace& operator=(const CopiesSurPlace&) = delete;

private:
    Interpreteur& it_;
    std::vector<std::string> noms_;
    std::vector<Valeur> originales_;
};

// Exécute un bloc spmd sur tous les travailleurs. Les variables écrites
// reviennent en « Composite » : une cellule 1xN, indexable par { }.
bool executerSpmd(Interpreteur& it, const NoeudPtr& bloc);

// Travaux asynchrones de parfeval : la fonction part sur un fil, l'appelant
// récupère plus tard le résultat par son numéro. Arguments et résultats
// passent par un colis (Transport.h).
long long lancerTravail(Interpreteur& it, const Valeur& fonction, int nargout,
                        std::vector<Valeur> args);
bool travailFini(long long id);
std::vector<Valeur> recupererTravail(Interpreteur& it, long long id);
void annulerTravail(long long id);

// Comme lancerTravail, pour du code qui change le dossier courant et qu'il
// faut pouvoir arrêter : les groupes de tests. L'ouvrier travaille dans
// DOSSIER, à son tour (DossierCourant.h) ; un parfor qu'il rencontre tourne
// sur place, comme un parfor dans un parfor.
long long lancerTravailIsole(Interpreteur& it, const std::string& dossier, const Valeur& fonction,
                             int nargout, std::vector<Valeur> args);
// Le rang, dans IDS, d'un travail fini, qu'on attend au besoin.
std::size_t attendreUnTravail(const std::vector<long long>& ids);
// Interrompt des travaux isolés, attend qu'ils s'arrêtent et les oublie.
void arreterTravaux(const std::vector<long long>& ids);
int travauxEnCours();

}  // namespace matlibre
