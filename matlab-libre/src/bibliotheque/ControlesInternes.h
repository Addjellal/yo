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

std::string minuscules(std::string s);
bool memeNom(const std::string& a, const char* b);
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

}  // namespace controles

}  // namespace matlibre
