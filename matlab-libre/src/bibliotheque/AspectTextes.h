// AspectTextes.h — les propriétés d'apparence des textes : ceux que pose
// TEXT, le titre et les étiquettes d'un axe, l'étiquette d'une droite
// constante.
#ifndef MATLIBRE_ASPECT_TEXTES_H
#define MATLIBRE_ASPECT_TEXTES_H

#include <string>

#include "matlibre/Graphique.h"

namespace matlibre {

// Ce qu'un texte montre quand rien n'est réglé.
struct OfficeTexte {
    std::string couleur = "#000000";
    double taille = 10;   // en points
    bool gras = false;
    double angle = 0;
    char horizontal = 'l', vertical = 'm';
};

// Les propriétés d'un texte de l'axe (titre, xlabel...) que CIBLE nomme ;
// faux pour un autre nom.
bool lireTexteAxe(const Figure& f, const Axes& a, const std::string& cible,
                  const std::string& nom, Valeur& sortie);
bool ecrireTexteAxe(const Figure& f, Axes& a, const std::string& cible, const std::string& nom,
                    const Valeur& v);
// Celles d'un texte posé par TEXT.
bool lireTextePose(const Figure& f, const Axes& a, const Serie& s, const std::string& nom,
                   Valeur& sortie);
bool ecrireTextePose(const Figure& f, const Axes& a, Serie& s, const std::string& nom,
                     const Valeur& v);
// Celles d'une droite ou d'une bande constante.
bool lireConstante(const Axes& a, const Serie& s, const std::string& nom, Valeur& sortie);
bool ecrireConstante(Serie& s, const std::string& nom, const Valeur& v);

// Combien de points vaut l'unité de FontUnits, pour un texte de cet axe.
double pointsParUnite(const std::string& unite, const Figure& f, const Axes& a);

// Un interprète de texte : 'tex', 'latex' ou 'none'.
std::string interpreteValide(const Valeur& v);

// Une couleur telle que « get » la rend (PoigneesGraphiques.cpp).
Valeur couleurLue(const std::string& c);

}  // namespace matlibre

#endif
