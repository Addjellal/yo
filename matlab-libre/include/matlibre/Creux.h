// Creux.h — matrices creuses au format colonnes comprimées.
//
// Le stockage est celui de MATLAB et de SuiteSparse : pour chaque colonne,
// l'indice de ligne et la valeur de ses éléments non nuls, des doubles ou des
// logiques. « appelCreux » porte les fonctions qui savent en tirer parti ;
// toutes les autres reçoivent une copie dense, ce qui garantit qu'aucun
// résultat ne change selon le stockage.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "matlibre/Valeur.h"

namespace matlibre {

Valeur creuxDepuisDense(const Valeur& dense, double tolerance = 0.0);
Valeur denseDepuisCreux(const Valeur& creux);
Valeur creuxDepuisTriplets(const Valeur& lignes, const Valeur& colonnes,
                           const Valeur& valeurs, int m, int n);
Valeur creuxVide(int m, int n);
double elementCreux(const Valeur& s, int i, int j);
std::size_t nombreNonNuls(const Valeur& s);
Valeur produitCreux(const Valeur& a, const Valeur& b);
Valeur transposeeCreuse(const Valeur& a, bool conjuguee);
Valeur negationCreuse(const Valeur& s);

// Les non-nuls, en colonne, et leurs positions linéaires à partir de zéro.
Valeur valeursNonNulles(const Valeur& s);
std::vector<std::size_t> positionsNonNulles(const Valeur& s);

// Une opération terme à terme, calculée en plein sur les seules cases utiles.
using FonctionDeux = std::function<Valeur(const Valeur&, const Valeur&)>;
Valeur termeATermeCreux(const Valeur& a, const Valeur& b, const FonctionDeux& f, bool conjointe);

// Une fonction appelée avec un creux parmi ses arguments ; PLEINE est la même,
// sur des tableaux pleins. Faux si elle n'a pas de forme creuse.
using FonctionPleine = std::function<std::vector<Valeur>(std::vector<Valeur>, int)>;
bool appelCreux(const std::string& nom, std::vector<Valeur>& args, int nargout,
                const FonctionPleine& pleine, std::vector<Valeur>& sorties);

// Lecture, écriture et collage. Les deux premières rendent faux quand le
// chemin général doit s'en charger.
bool lireCreux(const Valeur& s, const std::vector<Valeur>& idx, Valeur& r);
bool ecrireCreux(Valeur& s, const std::vector<Valeur>& idx, const Valeur& v);
Valeur extraireCreux(const Valeur& s, const std::vector<std::size_t>* lignes,
                     const std::vector<std::size_t>* colonnes);
Valeur collerCreux(const std::vector<Valeur>& elements, int dimension, Classe classe);

// Ce que l'indexation sait des indices (Indexation.cpp) : les positions, à
// partir de zéro, et la forme de « A(idx) » quand il en désigne NOMBRE.
std::vector<std::size_t> positionsIndice(const Valeur& idx, std::size_t taille, bool ecriture,
                                         std::size_t& borneMax);
Dims formeLectureLineaire(const Valeur& base, const Valeur& idx, std::size_t nombre);

Valeur resoudreCreux(const Valeur& a, const Valeur& b);
Valeur assurerDense(const Valeur& v);
std::string rendreCreux(const Valeur& s);

}  // namespace matlibre
