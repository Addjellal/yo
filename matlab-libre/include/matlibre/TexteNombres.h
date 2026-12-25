// TexteNombres.h — les chaînes manquantes, et le passage des nombres au
// texte et du texte aux nombres que partagent string, « + », les crochets,
// double et str2double.
#pragma once

#include <complex>
#include <string>
#include <vector>

#include "matlibre/Unites.h"
#include "matlibre/Valeur.h"

namespace matlibre {

// <missing>, « the string equivalent to NaN for numeric arrays » : un texte
// d'octets qu'aucune chaîne UTF-8 ne contient, rangé comme les autres dans
// « chaines ». Il n'est égal à rien, pas même à lui-même.
extern const std::string texteManquant;
inline bool chaineManquante(const std::string& t) { return t == texteManquant; }
// Ce qu'un message, un fichier ou l'écran en montre.
inline std::string texteVisible(const std::string& t) {
    return chaineManquante(t) ? "<missing>" : t;
}

// Le texte de sprintf(FORMAT, ARGS{DEBUT:end}). Une séquence inconnue le
// coupe ; dans le message d'une erreur ou d'un avertissement, formatMessage la
// laisse écrite : les pages ne parlent de coupure que pour sprintf.
std::string formatMatlab(const std::string& format, const std::vector<Valeur>& args,
                         std::size_t debut);
std::string formatMessage(const std::string& format, const std::vector<Valeur>& args,
                          std::size_t debut);
// formatMessage pour un morceau de texte : une moitié d'un caractère au-delà de
// U+FFFF y reste seule, et MOITIES le dit ; reunirMoities (Unites.h) assemble
// le tout.
std::string formatFragment(const std::string& format, const std::vector<Valeur>& args,
                           std::size_t debut, bool& moities);

// Le tableau de chaînes que string(V) rend pour des nombres, des booléens,
// des caractères — une chaîne par ligne —, des chaînes, ou une cellule
// dont chaque case en porte une.
Valeur enChaines(const Valeur& v);

// « Converting a string that does not represent a single numeric value to
// double will produce a NaN result. » Rend faux si T n'est pas un nombre,
// réel ou complexe ; des virgules peuvent y séparer les milliers.
bool nombreDeTexte(const std::string& t, std::complex<double>& x);
// Les nombres qu'écrivent les textes T, dans les dimensions D.
Valeur nombresDeTextes(const std::vector<std::string>& t, const Dims& d);

}  // namespace matlibre
