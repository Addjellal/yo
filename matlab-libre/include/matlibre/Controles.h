// Controles.h — « uicontrol », « uipanel » et « uibuttongroup » dans une
// figure, sans Qt.
//
// Le modèle d'un contrôle (Graphique.h, struct Controle) ne porte que des
// données simples, que le bureau recopie et peint. Ce qui est une valeur
// MATLAB — un rappel, UserData, guidata — vit ici, à côté, et ne quitte
// jamais le fil de calcul. La console crée et règle les contrôles par
// programme ; le bureau les montre et renvoie les gestes de l'utilisateur,
// que le fil de calcul applique (executerEvenementControle).
#pragma once

#include <map>
#include <string>
#include <vector>

#include "matlibre/Graphique.h"
#include "matlibre/Valeur.h"

namespace matlibre {

class Interpreteur;

struct ValeursControle {
    Valeur rappel;              // Callback
    Valeur donneesUtilisateur;  // UserData
    Valeur rappelSelection;     // SelectionChangedFcn d'un groupe
    Valeur rappelSuppression;   // DeleteFcn
    Valeur chaine;              // String, sous la forme donnée
    // Les propriétés acceptées et rendues telles quelles, sans effet sur le
    // dessin (KeyPressFcn, ButtonDownFcn, FontName...).
    std::map<std::string, Valeur> autres;
};

struct ValeursInterface {
    std::map<int, ValeursControle> controles;
    Valeur donneesUtilisateur;            // UserData de la figure
    Valeur donneesGui;                    // guidata
    Valeur rappelFermeture = Valeur::texte("closereq");   // CloseRequestFcn
    std::map<std::string, Valeur> autres; // WindowStyle, KeyPressFcn...
};

// Un geste fait dans une fenêtre de figure, tel que le fil graphique le
// décrit : le contrôle, et la valeur ou le texte que l'utilisateur y a mis.
struct EvenementControle {
    int figure = 0;
    int controle = 0;
    bool aValeur = false;
    std::vector<double> valeur;
    bool aTexte = false;
    std::vector<std::string> texte;
    // Un double-clic dans une liste : la figure prend SelectionType 'open'.
    bool doubleClic = false;
};

// Applique un geste puis lance le rappel du contrôle (ou celui de son
// groupe), dans le fil de calcul. Une erreur du rappel est écrite comme
// MATLAB l'écrit ; elle n'interrompt pas l'appelant.
void executerEvenementControle(Interpreteur& it, const EvenementControle& e);
// Supprime une figure : les DeleteFcn de ses contrôles, puis la figure.
void supprimerFigure(Interpreteur& it, int numero);
// La croix de la fenêtre : CloseRequestFcn s'il y en a une, sinon la
// figure est supprimée.
void demanderFermetureFigure(Interpreteur& it, int numero);

const Controle* trouverControle(const Figure& f, int identifiant);
Controle* trouverControle(Figure& f, int identifiant);
// Le rectangle d'un contrôle en pixels dans la zone intérieure de son
// parent (LARGEUR x HAUTEUR pixels), l'origine en bas à gauche.
void positionPixels(const Controle& c, double largeurParent, double hauteurParent,
                    double sortie[4]);
// 'pushbutton', 'slider'... ; 'uipanel' et 'uibuttongroup' pour les
// conteneurs.
const char* styleTexte(GenreControle g);
// Vrai pour un uipanel ou un uibuttongroup.
bool estConteneur(GenreControle g);

}  // namespace matlibre
