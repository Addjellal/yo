// Bibliotheque.h — enregistrement des fonctions natives et utilitaires
// partagés par les modules de la bibliothèque.
#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "matlibre/Arbre.h"
#include "matlibre/Valeur.h"

namespace matlibre {

class Interpreteur;

// Chaque module s'enregistre auprès de l'interpréteur.
void enregistrerBase(Interpreteur& it);
void enregistrerMath(Interpreteur& it);
void enregistrerFonctionsSpeciales(Interpreteur& it);
void enregistrerVolumes(Interpreteur& it);
void enregistrerTableaux(Interpreteur& it);
void enregistrerTexte(Interpreteur& it);
void enregistrerStructures(Interpreteur& it);
void enregistrerEvenements(Interpreteur& it);
void enregistrerFonctionnel(Interpreteur& it);
void enregistrerEntreeSortie(Interpreteur& it);
void enregistrerMat(Interpreteur& it);
void enregistrerAlgebre(Interpreteur& it);
void enregistrerStatistiques(Interpreteur& it);
void enregistrerSignal(Interpreteur& it);
void enregistrerPolynomes(Interpreteur& it);
void enregistrerOptimisation(Interpreteur& it);
void enregistrerTemps(Interpreteur& it);
void enregistrerSysteme(Interpreteur& it);
void enregistrerGraphique(Interpreteur& it);
void enregistrerPoigneesGraphiques(Interpreteur& it);
void enregistrerMosaiques(Interpreteur& it);
void enregistrerEclairage(Interpreteur& it);
void enregistrerPointage(Interpreteur& it);
void enregistrerCouleursOrdre(Interpreteur& it);
void enregistrerLignesAnimees(Interpreteur& it);
void enregistrerLiensGraphiques(Interpreteur& it);
void enregistrerExportFigures(Interpreteur& it);
void enregistrerControles(Interpreteur& it);
void enregistrerComposantsApp(Interpreteur& it);
void enregistrerMenusApp(Interpreteur& it);
void enregistrerStylesApp(Interpreteur& it);
void enregistrerDefilementApp(Interpreteur& it);
void enregistrerArbreApp(Interpreteur& it);
void enregistrerListeProprietes(Interpreteur& it);
void enregistrerProprietesObjets(Interpreteur& it);
void enregistrerTests(Interpreteur& it);
void enregistrerCartes(Interpreteur& it);
void enregistrerCreuses(Interpreteur& it);
void enregistrerParallele(Interpreteur& it);
void enregistrerGenerationC(Interpreteur& it);
void enregistrerDeboguage(Interpreteur& it);
void enregistrerArchives(Interpreteur& it);
void enregistrerClasseurs(Interpreteur& it);
void enregistrerImages(Interpreteur& it);
void enregistrerVideo(Interpreteur& it);
void enregistrerJson(Interpreteur& it);
void enregistrerSimulinkNatif(Interpreteur& it);
void enregistrerReseauPhysique(Interpreteur& it);
void enregistrerLectureTexte(Interpreteur& it);
void enregistrerLiaisons(Interpreteur& it);
// Les rappels de tcpclient, tcpserver et serialport (BytesAvailableFcn,
// ConnectionChangedFcn) : y a-t-il des liaisons qui en ont, et appeler ceux
// qui sont dus ; rend vrai si un rappel a été appelé. Passé ECHEANCE, plus
// aucun nouveau rappel ne part. Chaque interpréteur n'appelle que les siens.
bool liaisonsASuivre(const Interpreteur& it);
bool traiterLiaisons(Interpreteur& it, std::chrono::steady_clock::time_point echeance =
                                           std::chrono::steady_clock::time_point::max());

void enregistrerMinuteries(Interpreteur& it);
// Tous les rappels que le programme n'appelle pas lui-même (Minuteries.cpp) :
// ceux des liaisons, et ceux des objets « timer ». « pause », « drawnow »,
// « uiwait », « wait », l'invite de la console et le bureau au repos les
// traitent. prochainRappel dit quand regarder de nouveau : l'heure de la
// prochaine minuterie, dans PASLIAISONS si une liaison est suivie, jamais
// (time_point::max()) quand il n'y a rien à attendre. AVANT s'exécute juste
// avant le premier rappel, et pas du tout si aucun n'est dû : une liaison se
// regarde cinquante fois par seconde.
bool rappelsASuivre(const Interpreteur& it);
bool traiterRappels(Interpreteur& it,
                    std::chrono::steady_clock::time_point echeance =
                        std::chrono::steady_clock::time_point::max(),
                    const std::function<void()>& avant = nullptr);
std::chrono::steady_clock::time_point prochainRappel(
    const Interpreteur& it, std::chrono::steady_clock::duration pasLiaisons);
// « delete(t) » sur des minuteries ; faux si l'objet n'en est pas une.
bool supprimerMinuteries(Interpreteur& it, const Valeur& objets);
// « clear classes » : le nom de la prochaine minuterie repart de timer-1.
void recompterMinuteries(Interpreteur& it);

// --- utilitaires communs ---
// Le nom de variable que matlab.lang.makeValidName tire d'un texte.
std::string rendreNomValide(const std::string& entree,
                            const std::string& remplacement = "underscore",
                            const std::string& prefixe = "x");
Valeur construirePlage(const Valeur& debut, const Valeur& pas, const Valeur& fin);
bool comparerCas(const Valeur& sujet, const Valeur& cas);
std::string nomMethodeOperateur(const std::string& op);
std::string texteExpression(const NoeudPtr& n);
std::string texteExpression(const NoeudPtr& n, int priorite);
Valeur construireObjet(Interpreteur& it, const std::shared_ptr<DefinitionClasse>& def,
                       std::vector<Valeur>& args);
// « obj@Parent(args) » : le constructeur du parent s'exécute sur l'objet en
// cours de construction lui-même, de la classe de l'enfant — comme dans
// MATLAB : une méthode qu'il appelle est celle de l'enfant, et aucun objet
// parent n'est bâti à part. NOMSENTREES : les noms des arguments.
// APPELANT : la classe sans constructeur qui transmet ses arguments ; nul,
// c'est la classe du code qui s'exécute (le constructeur qui fait obj@).
Valeur heriterDeParent(Interpreteur& it, Valeur obj, const std::string& nomParent,
                       std::vector<Valeur>& args, const std::vector<std::string>& nomsEntrees,
                       const DefinitionClasse* appelant = nullptr);

// Vérifications d'arguments, avec les messages de MATLAB.
void exigerArguments(const std::vector<Valeur>& args, std::size_t mini, std::size_t maxi,
                     const char* nom);
double argScalaire(const std::vector<Valeur>& args, std::size_t k, const char* nom);
std::string argTexte(const std::vector<Valeur>& args, std::size_t k, const char* nom);
void rognerDimsFinales(Dims& d);
Dims dimsDepuisArguments(const std::vector<Valeur>& args, std::size_t debut, std::size_t fin);
int dimensionParDefaut(const Valeur& v);
// Vrai si l'un des arguments est l'option « all » : la réduction porte
// alors sur tous les éléments, comme depuis MATLAB R2018b.
bool optionToutesDimensions(const std::vector<Valeur>& args);
// Vrai si l'un des arguments est « omitnan » ; l'option, quelle qu'elle
// soit, est retirée de la liste au passage. Sans elle, un seul NaN suffit
// à rendre NaN toute la colonne, comme dans MATLAB.
bool optionOmettreNaN(std::vector<Valeur>& args);
// Le même vecteur, privé de ses NaN.
std::vector<double> sansNaN(const std::vector<double>& t);
Valeur aplatirColonne(const Valeur& v);
Classe classeDepuisNom(const std::string& nom, bool* trouve = nullptr);
// Une valeur convertie dans une classe, comme par int32(v), char(v)...
Valeur convertirValeurVers(const Valeur& v, Classe c);

// Réductions le long d'une dimension (sum, prod, max, cumsum…).
// Refuse une dimension negative : « all(1,-1) » indexait avant le
// tableau et corrompait le tas.
void exigerDimension(int dimension);
// Refuse ce qui ne porte pas de nombres — cellule, structure, objet,
// poignee : « re » y est vide alors que « nelem » annonce des elements.
void exigerNumerique(const Valeur& v, const char* nom);
// Idem, cellules admises : « sort » et « setdiff » les acceptent.
void exigerSansObjet(const Valeur& v, const char* nom);
void exigerSansFonction(const Valeur& v, const char* nom);
// Un fichier nommé sans dossier — « fisheriris.mat » —, cherché dans le
// dossier courant puis dans les dossiers du chemin, comme MATLAB le fait
// pour LOAD et WHICH. Rend son chemin, ou une chaîne vide.
std::string fichierSurChemin(Interpreteur& it, const std::string& nom);

// Applique F élément par élément à des arguments numériques qui ont tous
// la même taille ou sont scalaires — la règle des fonctions de loi de
// MATLAB (normcdf, betainc...). Un scalaire vaut pour chaque élément ;
// deux tailles différentes lèvent « nom:InputSizeMismatch ». F reçoit
// les valeurs dans l'ordre des arguments.
Valeur appliquerParElements(const std::vector<Valeur>& arguments, const char* nom,
                            const std::function<double(const double*)>& f);

// Quantile de la loi normale centrée réduite (AS 241 de Wichura, poli
// par un pas de Newton) : juste sur tout ]0,1[, queues comprises.
double quantileNormal(double p);
// La mémoire d'une valeur, telle que « whos » la dit : les octets de ses
// éléments, et un en-tête par cellule ou par champ de chaque élément.
double octetsValeur(const Valeur& v);
// Une taille : finie, positive, representable.
int argTaille(double x, const char* nom);
// Un double arrondi en single ; toute autre classe telle quelle.
Valeur arrondirEnSimple(Valeur v);
// La fonction F, dont les sorties sont en single quand l'un des DONNEES
// premiers arguments l'est ; le calcul se fait en double. Le bit K de DOUBLES
// laisse la sortie K en double : « if S is single, the output arguments are
// also single except those that are related to indexing » (pages lu, chol, qr).
template <Builtin F, std::size_t DONNEES = 1, unsigned DOUBLES = 0>
std::vector<Valeur> suitSimple(Interpreteur& it, Arguments args, int nargout) {
    bool simple = false;
    for (std::size_t k = 0; k < DONNEES && k < args.size(); ++k)
        simple = simple || args[k].classe == Classe::Simple;
    std::vector<Valeur> r = F(it, args, nargout);
    for (std::size_t k = 0; simple && k < r.size(); ++k)
        if (!(DOUBLES >> k & 1u)) r[k] = arrondirEnSimple(std::move(r[k]));
    return r;
}
// Refuse, avant de l'allouer, un tableau plus grand que la mémoire.
void exigerTailleRaisonnable(const Dims& d);
// L'ordre de PERMUTE doit etre une permutation de 1..N.
void exigerPermutation(const Valeur& ordre, const Valeur& v, const char* nom);
Valeur reduire(const Valeur& v, int dimension, bool garderDim,
               const std::function<double(const std::vector<double>&)>& f);
// Le plus petit pas dont les multiples restent distincts et exacts entre BAS
// et HAUT : quatre fois l'écart des doubles à cette hauteur.
double pasMinimal(double bas, double haut);
void parcourirTranches(const Valeur& v, int dimension,
                       const std::function<void(std::vector<double>&, std::size_t)>& f);

}  // namespace matlibre
