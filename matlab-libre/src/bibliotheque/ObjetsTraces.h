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

// XTick, XTickMode, XTickLabel, XTickLabelMode et leurs sœurs de Y et de Z ;
// faux pour un autre nom. COTE est 'y', ou 'd' quand Y est l'axe de droite.
bool lireGraduations(const Axes& a, char cote, const std::string& nom, Valeur& sortie);
bool ecrireGraduations(Axes& a, char cote, const std::string& nom, const Valeur& v);
// Des étiquettes de graduation : une cellule, une chaîne par élément, une
// matrice de caractères, une ligne par étiquette, ou des nombres.
std::vector<std::string> textesGraduations(const std::string& nom, const Valeur& v);

}  // namespace matlibre

#endif
