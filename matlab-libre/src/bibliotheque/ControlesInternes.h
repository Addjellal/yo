// ControlesInternes.h — ce que ComposantsApp.cpp (les composants d'une
// fenêtre « uifigure ») partage avec Controles.cpp (« uicontrol » et les
// figures). Rien d'autre ne doit l'inclure.
#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "matlibre/Controles.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace controles {

// --- de Controles.cpp ------------------------------------------------------

// La figure et le contrôle qu'une poignée désigne.
struct Designe {
    std::shared_ptr<Figure> figure;
    Controle* controle = nullptr;
};

Designe designe(Interpreteur& it, const Valeur& p);
// La figure de ce numéro ; une erreur si elle n'est plus là.
std::shared_ptr<Figure> figureDuNumero(Interpreteur& it, int numero);
std::string minuscules(std::string s);
bool memeNom(const std::string& a, const char* b);
extern const char* CLASSE_UIAXES;
Valeur poigneeAxe(int figure, int axe, const char* classe);
Valeur poigneeControle(int figure, const Controle& c);
Valeur poigneeFigure(int numero);
bool estPoigneeControle(const Valeur& p);
bool estPoigneeFigure(const Valeur& p);
Valeur elementPoignee(const Valeur& p, std::size_t k);
// Un somme d'une attente (« pause », « uiwait », « wait »), jusqu'au prochain
// rappel ou presque ; faux passé FIN.
bool sommeiller(Interpreteur& it, std::chrono::steady_clock::time_point fin);
Valeur tableauPoignees(const std::vector<Valeur>& elements);
ValeursInterface& valeursDe(Figure& f);
ValeursControle& valeursDe(Figure& f, int identifiant);
std::string texteOuErreur(const Valeur& v, const std::string& nom);
// Celui des mots PERMIS que V donne à la propriété NOM, en minuscules.
std::string choix(const Valeur& v, const std::string& nom,
                  const std::vector<const char*>& permis);
std::string couleurOuErreur(const Valeur& v, const std::string& nom, bool aucune = false);
// La valeur gardée telle quelle d'une propriété, ou nul.
const Valeur* autreValeur(const Figure& f, int identifiant, const char* nom);
std::vector<std::string> textesDe(Interpreteur& it, const Valeur& v, const std::string& nom);
bool lireMarche(const Valeur& v, const std::string& nom);
Valeur marche(bool b);
std::vector<double> vecteur(const Valeur& v, const std::string& nom);
double scalaireOuErreur(const Valeur& v, const std::string& nom);
Valeur tripletDe(const std::string& hex, const double defaut[3]);
Valeur rappelOuErreur(const Valeur& v, const std::string& nom);
std::vector<std::string> lignesDe(const Valeur& v, GenreControle genre);
void facteursUnite(const std::string& unite, double largeurParent, double hauteurParent,
                   double& fx, double& fy);
bool uniteConnue(const std::string& unite);
void tailleParent(const Figure& f, const Controle& c, double& largeur, double& hauteur);
void choisirDansGroupe(Figure& f, Controle& groupe, int choisi);
bool lireFigureInterface(Figure& f, const std::string& nom, Valeur& sortie);
bool ecrireFigureInterface(Figure& f, const std::string& nom, const Valeur& v);
void supprimerControle(Interpreteur& it, int numeroFigure, int identifiant);
// Les axes et les contrôles du conteneur CONTENEUR (zéro : la figure), le
// dernier créé en tête, ou le premier.
Valeur enfantsDuConteneur(const Figure& f, int conteneur, bool premierEnTete = false);
void lancerRappel(Interpreteur& it, const Valeur& rappel, const Valeur& source,
                  const Valeur& evenement, int figure, const std::string& libelle);
Valeur donneesEvenement(const char* classe, const Valeur& source, const char* nom);
bool lireParent(Interpreteur& it, const Valeur& v, std::shared_ptr<Figure>& f, int& parent);
void changerParent(Figure& f, Controle& c, const Valeur& v);

// --- de ComposantsApp.cpp --------------------------------------------------

// Un bouton radio ou un bouton bascule d'application.
bool estBoutonApp(GenreControle g);
// La classe d'un composant (matlab.ui.control.Button...) et son nom court.
const char* classeApp(const Controle& c);
const char* nomCourtApp(const Controle& c);
bool lireApp(Interpreteur& it, const Figure& f, const Controle& c, const std::string& nom,
             Valeur& sortie);
void ecrireApp(Interpreteur& it, Figure& f, int identifiant, const std::string& nom,
               const Valeur& v);
// Les propriétés d'un composant, pour « get(h) », et celles que montre
// son affichage.
std::vector<std::string> proprietesApp(const Controle& c);
std::vector<const char*> proprietesVueApp(const Controle& c);
// Le geste d'un utilisateur sur un composant : sa valeur, puis son rappel.
void executerEvenementApp(Interpreteur& it, const EvenementControle& e);
// Le même geste décrit par des arguments, pour les tests sans fenêtre.
EvenementControle gesteApp(Interpreteur& it, const Figure& f, const Controle& c,
                           const std::vector<Valeur>& args);
// Un onglet va dans un groupe d'onglets, qui ne contient rien d'autre.
void exigerParentApp(GenreControle genre, const Controle* parent);
// Un enfant neuf d'une grille prend sa première case libre ; un onglet neuf
// d'un groupe sans choix y est choisi. À appeler quand le parent change.
void accueillirApp(Figure& f, int identifiant);
// « Layout » : la case d'un enfant de grille.
Valeur lireLayout(const Figure& f, const Controle& c);
void ecrireLayout(Figure& f, Controle& c, const Valeur& v);
bool estEnfantDeGrille(const Figure& f, const Controle& c);
// La position d'un contrôle d'application, là où elle est à l'écran, dans
// ses unités.
Valeur positionApp(const Figure& f, const Controle& c, bool interieure);
// La place des axes d'« uiaxes » dans leur figure, pour l'export.
void actualiserAxesApp(Figure& f);
// Ce qui reste à faire quand un composant s'en va.
void adieuApp(Interpreteur& it, int figure, int identifiant);
// Lance le rappel RAPPEL du composant IDENTIFIANT, s'il en a un.
void lancerRappelApp(Interpreteur& it, int figure, int identifiant, const char* rappel,
                     const Valeur& source, const Valeur& donnees);
// Sans bureau, le titre et le message d'une boîte s'écrivent.
void ecrireDialogueConsole(Interpreteur& it, const Controle& c);

// --- de ArbreApp.cpp : « uitree » et « uitreenode » ------------------------

bool estDansArbre(GenreControle g);
// Ce qui peut être le Parent d'un autre objet : un conteneur, un arbre, un
// nœud, un menu.
bool peutPorter(GenreControle g);
// Les nœuds sous IDENTIFIANT, niveau après niveau, sur PROFONDEUR niveaux.
std::vector<int> descendantsArbre(const Figure& f, int identifiant, int profondeur);
// 1 pour un nœud posé dans l'arbre, 2 pour un enfant de celui-ci...
int niveauNoeud(const Figure& f, const Controle* noeud);
// L'arbre qui porte IDENTIFIANT est à redessiner.
void signalerArbre(Figure& f, int identifiant);
// Un nœud vient de prendre son parent : il s'y range en dernier.
void accueillirNoeud(Figure& f, int identifiant);
// Un nœud vient de quitter ANCIENPARENT.
void departNoeud(Figure& f, int ancienParent);
bool lireArbre(const Figure& f, const Controle& c, const std::string& nom, Valeur& sortie);
bool ecrireArbre(Figure& f, int identifiant, const std::string& nom, const Valeur& v);
void executerEvenementArbre(Interpreteur& it, const std::shared_ptr<Figure>& f,
                            const EvenementControle& e);
EvenementControle gesteArbre(const Figure& f, const Controle& c,
                             const std::vector<Valeur>& args);
// Le nœud que V désigne, enfant de PARENT ; et 'after' ou 'before'.
int noeudFrere(const Figure& f, int parent, const Valeur& v);
bool placeAvant(const Valeur& v);
void rangerNoeud(Figure& f, int identifiant, int frere, bool avant);

// --- de DateApp.cpp : « uidatepicker » -------------------------------------

void preparerDate(Controle& c);
bool lireDate(Interpreteur& it, const Controle& c, const std::string& nom, Valeur& sortie);
bool ecrireDate(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                const Valeur& v);
// Une date tapée ou choisie. Faux si elle ne change rien ou se refuse.
bool gesteDate(Interpreteur& it, Controle& c, const EvenementControle& e);
// Les jours que porte V si c'est une date, pour simuler ce geste.
std::vector<double> joursChoisis(Interpreteur& it, const Valeur& v);

// --- de CouleurApp.cpp : « uicolorpicker » ---------------------------------

void preparerCouleur(Controle& c);
bool lireCouleur(const Controle& c, const std::string& nom, Valeur& sortie);
bool ecrireCouleur(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                   const Valeur& v);
// Une couleur choisie. Faux si elle est déjà celle-là.
bool gesteCouleur(Controle& c, const EvenementControle& e);
// Le triplet d'une couleur, sous n'importe laquelle de ses écritures.
std::vector<double> tripletApp(const Valeur& v, const std::string& nom);

// --- de BarresApp.cpp : « uitoolbar » et ses outils ------------------------

bool estOutil(GenreControle g);
// Une barre d'outils ou un outil.
bool estDeBarre(GenreControle g);
bool lireBarre(const Figure& f, const Controle& c, const std::string& nom, Valeur& sortie);
bool ecrireBarre(Interpreteur& it, Figure& f, int identifiant, const std::string& nom,
                 const Valeur& v);
void executerEvenementBarre(Interpreteur& it, const std::shared_ptr<Figure>& f,
                            const EvenementControle& e);

// --- de ImagesApp.cpp : « uiimage » et « uihyperlink » ---------------------

// Les pixels d'un tableau d'image, en couleurs ou en gris.
std::shared_ptr<const PixelsApp> pixelsOuErreur(const Valeur& v, const std::string& nom);
// L'icône de C : un fichier, un nom d'icône, un tableau M×N×3, ou rien.
void poserIcone(Interpreteur& it, Controle& c, const Valeur& v, const std::string& nom);
// Le chemin entier d'un fichier d'image, cherché aussi sur le chemin de
// recherche ; vide s'il n'existe pas.
std::string fichierImage(Interpreteur& it, const std::string& nom);
bool estImageOuLien(GenreControle g);
bool lireImageLien(const Controle& c, const std::string& nom, Valeur& sortie);
bool ecrireImageLien(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                     const Valeur& v);
// Un clic : le rappel part, et le lien est suivi.
void executerEvenementImageLien(Interpreteur& it, const std::shared_ptr<Figure>& f,
                                const EvenementControle& e);

// --- de ProgresApp.cpp : « uiprogressdlg » ---------------------------------

void preparerProgres(Controle& c);
bool lireProgres(Interpreteur& it, const Figure& f, const Controle& c, const std::string& nom,
                 Valeur& sortie);
void ecrireProgres(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                   const Valeur& v);
// La boîte est réglée : elle paraît.
void ouvrirProgres(Interpreteur& it, Figure& f, const Controle& c);
// « close » la ferme ; tout autre geste demande l'annulation.
void executerEvenementProgres(Interpreteur& it, Figure& f, const EvenementControle& e);

// --- de MenusApp.cpp : « uimenu » et « uicontextmenu » ---------------------

bool estMenu(GenreControle g);
// Un menu neuf, ou qui change de parent, se range en dernier.
void accueillirMenu(Figure& f, int identifiant);
// Le nom d'aujourd'hui d'une propriété ancienne (Label, Callback...), ou vide.
std::string ancienNomMenu(GenreControle g, const std::string& nom);
bool lireMenu(const Figure& f, const Controle& c, const std::string& nom, Valeur& sortie);
bool ecrireMenu(Figure& f, int identifiant, const std::string& nom, const Valeur& v);
// Children d'un menu ou d'une barre d'outils : les mêmes enfants, rangés
// autrement.
void reordonnerEnfants(Figure& f, int parent, const Valeur& v);
// Le menu contextuel IDENTIFIANT s'en va : aucun objet ne le désigne plus.
void oublierMenu(Interpreteur& it, int figure, int identifiant);
void executerEvenementMenu(Interpreteur& it, const std::shared_ptr<Figure>& f,
                           const EvenementControle& e);
// Un clic droit (action « context ») : sur le composant CONTROLE et son nœud
// CIBLE, ou, s'il est nul, sur l'axe CIBLE et sa courbe valeur[6], ou sur la
// figure. VALEUR : la place dans le parent, dans l'écran et dans la figure,
// deux nombres chacune ; puis l'élément d'une liste, ou la ligne et la colonne
// d'un tableau et si ce sont ses en-têtes.
void executerClicDroit(Interpreteur& it, const std::shared_ptr<Figure>& f,
                       const EvenementControle& e);
// Le même geste, pour les tests sans fenêtre.
EvenementControle gesteClicDroit(Interpreteur& it, const Valeur& objet,
                                 const std::vector<Valeur>& args);

// --- de StylesApp.cpp : « uistyle » et « addStyle » ------------------------

// Vrai pour un composant qui prend des styles.
bool porteStyles(GenreControle g);
// La table de StyleConfigurations.
Valeur lireStyles(Interpreteur& it, const Figure& f, const Controle& c);
// Relit les styles gardés : les noms de colonne suivent Data.
void refaireStyles(Figure& f, int identifiant);

// --- de TableauApp.cpp : « uitable » ---------------------------------------

void preparerTableau(Controle& c);
bool lireTableau(Interpreteur& it, const Figure& f, const Controle& c, const std::string& nom,
                 Valeur& sortie);
bool ecrireTableau(Interpreteur& it, Figure& f, int identifiant, const std::string& nom,
                   const Valeur& v);
// Le geste ACTION : « edit » (VALEUR : la ligne et la colonne, puis l'état
// d'une case à cocher ; sinon le texte tapé), « cells » (la sélection),
// « sort » (la colonne de Data) ou « rearrange » (d'une place de l'écran à une
// autre).
void executerEvenementTableau(Interpreteur& it, const std::shared_ptr<Figure>& f,
                              const EvenementControle& e);
EvenementControle gesteTableau(const Figure& f, const Controle& c,
                               const std::vector<Valeur>& args);

// --- de TriTableau.cpp : ce qu'on voit d'« uitable », trié et déplacé ------

// La place à l'écran d'une ligne ou d'une colonne de Data.
double ligneVue(const Controle& c, double ligne);
double colonneVue(const Controle& c, double colonne);
// L'inverse : le rang dans Data de ce qui est à la place VU.
double rangDonnee(const std::vector<int>& ordre, double vu);
// Une sélection de Data, telle qu'on la voit.
std::vector<double> selectionVue(const Controle& c, const std::vector<double>& s,
                                 const std::string& type);
Valeur donneesVues(Interpreteur& it, const Controle& c, const Valeur& data);
// Quelles colonnes se trient.
void reglerTri(Interpreteur& it, Figure& f, int identifiant);
// L'ordre de Data, sans tri ni déplacement.
void oublierTri(Controle& c);
// DisplayDataChangedFcn : GESTE est 'sort', 'edit' ou 'rearrange'.
void direVueChangee(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
                    const char* geste, double colonne, const Valeur& choixAvant);
void trierTableau(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
                  const EvenementControle& e);
void deplacerColonne(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
                     const EvenementControle& e);

}  // namespace controles

}  // namespace matlibre
