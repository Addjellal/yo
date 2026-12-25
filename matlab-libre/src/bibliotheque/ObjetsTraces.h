// ObjetsTraces.h — ce que les fonctions de tracé (TracesGraphiques.cpp),
// les poignées (PoigneesGraphiques.cpp) et les objets composés
// (ProprietesTraces.cpp) partagent.
#ifndef MATLIBRE_OBJETS_TRACES_H
#define MATLIBRE_OBJETS_TRACES_H

#include <memory>
#include <string>
#include <vector>

#include "matlibre/Graphique.h"

namespace matlibre {

class Interpreteur;

// Les propriétés propres à la sorte de S ; faux si NOM n'en est pas une.
bool lirePropre(const Serie& s, const std::string& nom, Valeur& sortie);
bool ecrirePropre(Interpreteur& it, Axes& a, Serie& s, const std::string& nom, const Valeur& v);
// Faux pour une propriété commune à d'autres séries que cette sorte n'a pas
// (Color d'une barre, Marker d'un histogramme).
bool proprieteAdmise(const Serie& s, const std::string& nom);
bool communeAbsente(const Serie& s, const std::string& nom);

// XTick, XTickMode, XTickLabel, XTickLabelMode et leurs sœurs de Y et de Z ;
// faux pour un autre nom. COTE est 'y', ou 'd' quand Y est l'axe de droite.
bool lireGraduations(const Axes& a, char cote, const std::string& nom, Valeur& sortie);
bool ecrireGraduations(Axes& a, char cote, const std::string& nom, const Valeur& v);
// Des étiquettes de graduation : une cellule, une chaîne par élément, une
// matrice de caractères, une ligne par étiquette, ou des nombres.
std::vector<std::string> textesGraduations(const std::string& nom, const Valeur& v);

// Vrai pour ce que rendent fplot, fplot3, fsurf, fmesh, fcontour et
// fimplicit : des objets que leur fonction et ses intervalles déterminent.
bool estTraceDeFonction(const std::string& type);

// Place les barres d'un même appel à BAR : côte à côte ou empilées, d'après
// ce que chacune garde (xVraies, yVraies, largeurVoulue, empilees, pied).
void disposerBarres(Axes& a, int lot);
// Empile les aires d'un même appel à AREA, chacune sur la précédente.
void disposerAires(Axes& a, int lot);
// Compte DONNEES dans les classes de l'histogramme S, d'après ses réglages.
void remplirHistogramme(Interpreteur& it, Serie& s, const Valeur& donnees);
// Refait le dessin d'un « quiver » ou d'un « rectangle » d'après ses
// propriétés.
void retracerObjet(Serie& s);
// Vrai pour une propriété que tout objet tracé a : Tag, Visible, DeleteFcn,
// UserData, SeriesIndex, DisplayName...
bool estProprieteCommune(const std::string& nom);
// Lance le CreateFcn des tracés IDENTIFIANTS qui en ont un.
void lancerCreation(Interpreteur& it, int figure, const std::shared_ptr<Axes>& a,
                    const std::vector<int>& identifiants);
// Refait les lignes de niveau de l'objet IDENTIFIANT (TracesGraphiques.cpp).
void retracerContour(Interpreteur& it, Axes& a, int identifiant);

}  // namespace matlibre

#endif
