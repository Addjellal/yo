// Entiers64.h — int64 et uint64 exacts (P43).
//
// Les nombres d'une Valeur sont rangés en double ; un double ne tient que
// 53 bits, si bien qu'un int64 au-delà de 2^53 perd ses derniers chiffres.
// Le tampon d'un tableau int64 ou uint64 peut porter, à côté de ses
// doubles, les 64 bits exacts de chaque élément (Entiers64, Tampon.h).
// Ce qui suit les lit et les écrit. Les calculs s'y font sur 128 bits :
// la somme, le produit de deux entiers de 64 bits y tiennent, et la
// saturation de MATLAB se fait à la fin, une fois.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "matlibre/Valeur.h"

namespace matlibre {

__extension__ typedef __int128 Int128;
__extension__ typedef unsigned __int128 UInt128;

// int64 ou uint64 : les deux classes qu'un double ne tient pas.
bool classe64(Classe c);
// Vrai si le tableau porte ses valeurs exactes.
bool aEntiers64(const Valeur& v);
// La valeur entière d'un élément d'un tableau entier (de toute classe) :
// l'exacte si le tampon la porte, celle du double sinon, ramenée dans les
// bornes de la classe.
Int128 entierExact(const Valeur& v, std::size_t k);
// Ramène dans les bornes d'une classe entière, comme MATLAB sature.
Int128 saturer128(Int128 x, Classe c);
// Un double vers une classe entière : l'arrondi de MATLAB (au plus loin de
// zéro), NaN vers 0, la saturation aux bornes — sans passer par un double
// pour les bornes : intmax('int64') vaut 2^63 - 1, non 2^63.
Int128 depuisDouble(double x, Classe c);
// Un tableau int64 ou uint64 de valeurs exactes (déjà dans les bornes) :
// les doubles approchés, et les entiers exacts à côté.
Valeur valeurEntiers64(Classe c, const Dims& dims, const std::vector<Int128>& valeurs);
// Pose les valeurs exactes sur un tableau déjà rempli de ses doubles.
void poserEntiers64(Valeur& v, const std::vector<Int128>& valeurs);
// Les opérations qui ne font que déplacer des éléments — indexer, écrire
// à des indices, concaténer, transposer — retrouvent d'où vient chaque
// élément en rejouant la même opération sur une ombre : un tableau double
// de mêmes dimensions dont chaque élément porte son numéro, de PREMIER à
// PREMIER + n - 1. Le numéro 0 est un remplissage (un tableau qui grandit).
Valeur ombre(const Valeur& v, double premier);
// Reporte sur RESULTAT (int64 ou uint64) les valeurs exactes de ses
// sources, d'après les numéros qu'a rendus l'ombre : SOURCES[j] a reçu les
// numéros PREMIERS[j] et suivants.
void reporterEntiers64(Valeur& resultat, const Valeur& numeros,
                       const std::vector<const Valeur*>& sources,
                       const std::vector<double>& premiers);
// Les opérations qui savent d'où vient chaque élément de leur résultat
// (trier, rassembler un ensemble) le disent directement : l'élément K de R
// vient de l'élément ORIGINES[K].second de *ORIGINES[K].first. Si R est un
// int64 ou un uint64, ses valeurs sont refaites d'après leurs sources —
// exactes pour un entier, arrondies et saturées pour un double.
void reporterOrigines(Valeur& r,
                      const std::vector<std::pair<const Valeur*, std::size_t>>& origines);
// Les éléments de V (nombres, logiques ou caractères) aux rangs donnés,
// dans un tableau de dimensions DIMS et de la classe de V ; le rang HORS
// laisse un zéro. C'est ce que font repmat, diag, find, triu : aucun
// chiffre d'un int64 ne s'y perd, ni aucune classe.
constexpr std::size_t HORS = (std::size_t)-1;
Valeur cueillir(const Valeur& v, const std::vector<std::size_t>& rangs, const Dims& dims);
// Vrai si l'une des valeurs porte des entiers exacts : seul cas où les
// opérations de déplacement ont à rejouer leur ombre.
bool sourceEntiers64(const std::vector<const Valeur*>& sources);

// Un élément d'un opérande, tel qu'il entre dans un calcul entier exact :
// sa valeur entière (l'exacte pour un entier, celle d'un double entier),
// ou, pour un double fractionnaire, NaN ou infini, le double lui-même.
struct OperandeEntier {
    bool entier = true;
    Int128 n = 0;      // la valeur, si elle est entière
    double d = 0;      // sinon, le double
};
OperandeEntier operandeEntier(const Valeur& v, std::size_t k);
OperandeEntier operandeDouble(double x);
// -1, 0, 1 selon que x est plus petit, égal ou plus grand que y ; 2 si
// l'un est NaN. Exact entre un entier et un double fractionnaire.
int comparerEntier(const OperandeEntier& x, const OperandeEntier& y);
// Le quotient a / b (b non nul) arrondi comme MATLAB : au plus près, la
// moitié loin de zéro.
Int128 quotientArrondi(Int128 a, Int128 b);
// Le produit, ou ±2^100 quand il déborde 128 bits (deux uint64 proches de
// 2^64) : la saturation qui suit le ramène dans la classe.
Int128 produitSature(Int128 a, Int128 b);

// Les quatre arrondis d'une division entière (idivide) : au plus près, la
// moitié loin de zéro ('round', celui de A./B), vers zéro ('fix'), vers
// moins l'infini ('floor'), vers plus l'infini ('ceil').
enum class Arrondi { Proche, Zero, Bas, Haut };
// a / b arrondi selon M. La division par zéro est réglée ici, une fois
// pour toutes : ±2^100 selon le signe de a — la saturation qui suit en
// fait intmax ou intmin —, et 0 / 0 vaut 0 (un NaN rangé dans un entier).
Int128 diviserEntier(Int128 a, Int128 b, Arrondi m);

// Une opération élément par élément, avec expansion implicite, dont le
// résultat est de la classe entière CR : EXACT calcule un élément sur 128
// bits et rend faux quand il ne le peut pas (un double fractionnaire, NaN,
// infini) ; le calcul se fait alors en double par SECOURS, puis s'arrondit
// et sature. Le résultat porte ses valeurs exactes si CR est int64 ou
// uint64.
using CalculEntier = std::function<bool(const OperandeEntier&, const OperandeEntier&, Int128&)>;
Valeur diffuser64(const Valeur& a, const Valeur& b, Classe cr, const CalculEntier& exact,
                  const std::function<double(double, double)>& secours);

// Une plage a:s:b dont un opérande est d'une classe entière : elle est de
// cette classe, et se calcule exactement — int64(2)^60 : int64(2)^60 + 5
// a six éléments, que le double confondrait. Un opérande double s'arrondit
// comme MATLAB arrondit vers un entier ; les bornes saturent dans la
// classe, le pas non (uint8(5):-1:1). NOMBRE est le nombre d'éléments.
struct PlageEntiere {
    Classe classe = Classe::Int64;
    Int128 debut = 0, pas = 1, nombre = 0;
};
// Rend faux si aucun des trois opérandes (scalaires réels) n'est entier.
bool plageEntiere(const Valeur& debut, const Valeur& pas, const Valeur& fin, PlageEntiere& p);

// Le texte décimal d'un entier de 128 bits.
std::string texteEntier(Int128 x);

}  // namespace matlibre
