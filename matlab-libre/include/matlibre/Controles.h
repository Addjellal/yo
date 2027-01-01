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
    // Une valeur de passage (ValueChangingFcn) : le curseur qu'on tire, le
    // champ qu'on remplit. Le modèle ne change pas.
    bool enCours = false;
    // La fenêtre d'application a changé de taille (controle vaut 0, valeur
    // [largeur hauteur]), alors qu'elle montrait cette révision de Position.
    bool taille = false;
    unsigned revisionPlace = 0;
    // Ce qu'on fait à une partie d'un composant (un nœud d'arbre) : le geste
    // et l'identifiant de cette partie.
    std::string action;
    int cible = 0;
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

// Vrai si HandleVisibility vaut 'on' : les autres figures sont « not visible
// in the lists returned by the graphics root Children or CurrentFigure
// properties » (page Figure).
bool poigneeVisible(const Figure& f);

const Controle* trouverControle(const Figure& f, int identifiant);
Controle* trouverControle(Figure& f, int identifiant);
// Le rectangle d'un contrôle en pixels dans la zone intérieure de son
// parent (LARGEUR x HAUTEUR pixels), l'origine en bas à gauche.
void positionPixels(const Controle& c, double largeurParent, double hauteurParent,
                    double sortie[4]);
// 'pushbutton', 'slider'... ; 'uipanel' et 'uibuttongroup' pour les
// conteneurs.
const char* styleTexte(GenreControle g);
// Vrai pour ce qui porte d'autres objets : uipanel, uibuttongroup,
// uigridlayout, uitabgroup, uitab.
bool estConteneur(GenreControle g);
// Vrai pour un composant créé par ComposantsApp.cpp.
bool estComposantApp(GenreControle g);
// La boîte d'« uiprogressdlg », non celle d'« uialert » ou d'« uiconfirm ».
bool estProgres(const Controle& c);

// Un rectangle en pixels, l'origine en bas à gauche.
struct RectangleApp {
    double x = 0, y = 0, largeur = 0, hauteur = 0;
};
// La place de chaque contrôle d'une fenêtre d'application de LARGEUR sur
// HAUTEUR pixels, dans la zone intérieure de son parent : sa Position, la
// case que lui donne sa grille, ou la page de son groupe d'onglets. Le
// modèle (Position qu'on lit) et le bureau (le widget) passent tous deux
// par ici : ils ne peuvent pas se contredire. Un rectangle vide ne se
// montre pas.
//
// VUES reçoit ce que montre chaque conteneur, la fenêtre sous le numéro 0,
// dont FENETRE dit le défilement.
struct VueDefilement;
std::map<int, RectangleApp> disposerControles(const std::vector<Controle>& controles,
                                              double largeur, double hauteur,
                                              const EtatDefilement* fenetre = nullptr,
                                              std::map<int, VueDefilement>* vues = nullptr);
// Ce qu'un conteneur montre de sa zone intérieure. Un enfant posé en (a, b)
// se voit en (a - x, b - y + bas) dans cette zone.
struct VueDefilement {
    bool verticale = false, horizontale = false;   // ses barres
    double x = 0, y = 0, largeur = 0, hauteur = 0;
    double xMax = 0, yMin = 0, yMax = 0;           // jusqu'où x et y vont
    double bas = 0;                                // la barre horizontale, dessous
};
const double BARRE_DEFILEMENT = 12;   // l'épaisseur d'une barre, en pixels
// La zone où un conteneur de LARGEUR sur HAUTEUR pose ses enfants : sans son
// bord, son titre, ou ses onglets.
RectangleApp zoneConteneur(const Controle& c, double largeur, double hauteur);
// Celle du conteneur IDENTIFIANT dans une figure de LARGEUR sur HAUTEUR
// pixels, comptée depuis le coin inférieur gauche de la figure. Faux si le
// conteneur, ou l'un de ceux qui le portent, ne se voit pas.
bool zoneInterieure(const Figure& f, int identifiant, double largeur, double hauteur,
                    RectangleApp& zone);

}  // namespace matlibre
