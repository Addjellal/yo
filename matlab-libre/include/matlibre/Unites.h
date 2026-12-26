// Unites.h — le texte en unités UTF-16.
//
// « MATLAB stores all characters as Unicode characters using the UTF-16
// encoding » (page de char) : un « char » range une unité par élément, un
// caractère au-delà de U+FFFF en prend deux. Partout ailleurs — une chaîne
// « string », un nom, un fichier, l'écran — MatLibre tient son texte en
// UTF-8 dans un std::string. Valeur::texte et Valeur::versTexte font le
// passage ; ce qui compte des caractères ou donne des positions compte des
// unités, avec les fonctions d'ici.
//
// Un tableau de caractères peut ne porter qu'une moitié d'un caractère à deux
// unités (s(1) d'un emoji). Elle s'écrit alors sur trois octets, comme un code
// ordinaire, et reprend sa valeur au retour : rien ne se perd dans le
// programme. Sur l'écran et dans un fichier, elle devient U+FFFD
// (reunirMoities).
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace matlibre {

class Valeur;

bool estAscii(const std::string& s);
// Combien d'unités UTF-16 tient un texte UTF-8 : « strlength counts the number
// of code units in text ».
std::size_t compterUnites(const std::string& s);
// Un octet qui n'est pas de l'UTF-8 vaut son code : un fichier en Latin-1 se lit.
std::u16string versUnites(const std::string& s);
std::string versUtf8(const char16_t* u, std::size_t n);
inline std::string versUtf8(const std::u16string& u) { return versUtf8(u.data(), u.size()); }
// Combien d'octets tiennent les N premières unités de S.
std::size_t octetsPourUnites(const std::string& s, std::size_t n);
// Les N unités de T à partir de l'octet I, ou ce qu'il en reste.
std::string debutUnites(const std::string& t, std::size_t i, std::size_t n);
// Le texte T suivi du code (d'une unité, ou d'un caractère entier).
void ajouterCode(std::string& t, unsigned long code);
// Deux moitiés qui se suivent, écrites chacune sur trois octets, font un
// caractère. Une moitié seule reste, ou devient U+FFFD si SEULES le demande.
void reunirMoities(std::string& t, bool seules = true);
// Le même texte, tel qu'un écran ou un fichier peut le recevoir.
inline std::string pourEcran(std::string t) {
    reunirMoities(t);
    return t;
}
// A suivi de B, dont la dernière et la première moitié se rejoignent.
void joindre(std::string& a, const std::string& b);

// Les unités d'un char, dans l'ordre du tableau.
std::u16string unitesDe(const Valeur& v);
Valeur texteUnites(const std::u16string& u);   // 1xN char
// Les lignes d'une matrice de caractères, et la matrice que font des lignes,
// complétées par des blancs jusqu'à la plus longue.
std::string ligneTexte(const Valeur& v, std::size_t ligne);
std::vector<std::string> lignesDeTexte(const Valeur& v);
Valeur matriceTexte(const std::vector<std::string>& lignes);

// ---- les encodages ----
// « If you do not specify an encoding scheme when opening a file for writing,
// fopen defaults to using UTF-8 » (page de fopen).
enum class Encodage { Utf8, Latin1, Ascii };
// Les orthographes usuelles ; un encodage inconnu lève une erreur, plutôt que
// d'écrire dans un voisin un texte presque juste.
Encodage encodageNomme(const std::string& nom);
const char* nomEncodage(Encodage e);
// Du texte aux octets et retour. Un caractère que l'encodage n'a pas devient
// « ? » ; à la lecture, un octet qui n'est pas de l'UTF-8 vaut son code.
std::string encoder(std::string texte, Encodage e);
std::string decoder(const std::string& octets, Encodage e);

// ---- les familles d'Unicode ----
enum class Famille : unsigned char {
    Autre, Majuscule, Minuscule, Lettre, Chiffre, Ponctuation, Blanc, Commande, Signe, Alterne
};
Famille familleDe(char16_t c);
inline bool estLettre(char16_t c) {
    const Famille f = familleDe(c);
    return f == Famille::Majuscule || f == Famille::Minuscule || f == Famille::Lettre;
}
// « isspace recognizes all Unicode whitespace characters ».
inline bool estBlanc(char16_t c) {
    return c < 128 ? c == ' ' || (c >= 9 && c <= 13) : familleDe(c) == Famille::Blanc;
}
// Ceux que strtrim, strip et deblank laissent : l'espace insécable est un
// « significant whitespace character » (pages strtrim et whitespacePattern).
inline bool blancSignificatif(char16_t c) {
    return c == 0x85 || c == 0xA0 || c == 0x2007 || c == 0x202F;
}
char16_t enMajuscule(char16_t c);
char16_t enMinuscule(char16_t c);
// La casse d'un char s'arrête au Latin-1 : « for character arrays, the upper
// function supports only Latin-1 character sets » ; celle d'une chaîne suit
// Unicode.
std::string majuscules(const std::string& s, bool latin1);
std::string minuscules(const std::string& s, bool latin1);

// ---- les tables (TablesUnicode.cpp) ----
struct SuiteFamille { char16_t debut; unsigned char famille; };
struct SuiteCasse { char16_t debut, fin; unsigned char pas; int ecart; };
extern const SuiteFamille suitesFamilles[];
extern const std::size_t suitesFamillesTaille;
extern const SuiteCasse suitesMajuscules[], suitesMinuscules[];
extern const std::size_t suitesMajusculesTaille, suitesMinusculesTaille;

}  // namespace matlibre
