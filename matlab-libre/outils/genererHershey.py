#!/usr/bin/env python3
"""Ecrit src/graphique/PoliceHershey.cpp depuis les fichiers .jhf des polices Hershey.

Usage : python3 -I outils/genererHershey.py DOSSIER_JHF > src/graphique/PoliceHershey.cpp

DOSSIER_JHF contient futural.jhf, greeks.jhf, mathlow.jhf et symbolic.jhf de la
distribution USENET des polices Hershey (mod.sources, 1986, donnees mises en
forme par James Hurt), telle que la garde Jeff Epler :
https://emergent.unpythonic.net/software/hershey (archive hershey.zip).

Chaque glyphe garde le codage de cette distribution : deux caracteres par
point, chacun decale de « R » (82) ; le premier couple donne les bornes
gauche et droite, « R» (espace puis R) leve la plume. Le texte du glyphe
est recopie tel quel, seul le caractere de MatLibre qui y mene est ajoute.
"""
import os
import sys


def lire(chemin):
    """Les glyphes d'un .jhf, dans l'ordre : une ligne par glyphe, coupee a 72
    colonnes dans la distribution d'origine (les suites se recollent)."""
    glyphes = []
    courant = None
    with open(chemin, encoding="latin-1") as f:
        for ligne in f.read().split("\n"):
            if courant is None:
                if len(ligne) < 8:
                    continue
                courant = ligne
            else:
                courant += ligne
            n = int(courant[5:8])
            if len(courant) >= 8 + 2 * n:
                glyphes.append(courant[8:8 + 2 * n])
                courant = None
    return glyphes


def main():
    dossier = sys.argv[1]
    police = {nom: lire(os.path.join(dossier, nom + ".jhf"))
              for nom in ("futural", "greeks", "mathlow", "symbolic")}
    for nom, glyphes in police.items():
        assert len(glyphes) == 96, (nom, len(glyphes))

    def glyphe(nom, ascii_):
        return police[nom][ascii_ - 32]

    table = {}
    # L'ASCII imprimable : la romaine simple (« futural »).
    for c in range(32, 127):
        table[c] = glyphe("futural", c)
    # Le grec simple : les majuscules aux places de A..X, les minuscules
    # a celles de a..x, dans l'ordre de l'alphabet grec.
    majuscules = [c for c in range(0x391, 0x3AA) if c != 0x3A2]
    minuscules = [c for c in range(0x3B1, 0x3CA) if c != 0x3C2]
    for k, c in enumerate(majuscules):
        table[c] = glyphe("greeks", 65 + k)
    for k, c in enumerate(minuscules):
        table[c] = glyphe("greeks", 97 + k)
    variantes = {0x3C2: 0x3C3, 0x3F5: 0x3B5, 0x3D1: 0x3B8, 0x3D5: 0x3C6,
                 0x3D6: 0x3C0, 0x3D2: 0x3A5, 0xB5: 0x3BC}
    for c, modele in variantes.items():
        table[c] = table[modele]
    # Les symboles mathematiques (« mathlow »), aux places ou la
    # distribution les a mis.
    maths = {0xB1: 33, 0x2213: 34, 0xD7: 35, 0xB7: 36, 0x22C5: 36, 0x2022: 36,
             0x2264: 38, 0x2265: 39, 0x220F: 58, 0x2211: 59, 0x2260: 63,
             0x2261: 64, 0x221D: 94, 0x221E: 95, 0xB0: 96, 0xBA: 96, 0x221A: 98,
             0x2282: 100, 0x222A: 101, 0x2283: 102, 0x2229: 103, 0x2208: 104,
             0x2192: 105, 0x2191: 106, 0x2190: 107, 0x2193: 108, 0x2202: 109,
             0x2207: 110, 0x222B: 112, 0x2203: 118, 0x2135: 119, 0xF7: 120,
             0x2225: 121, 0x22A5: 122, 0x2220: 124, 0x2234: 126, 0x223C: 127}
    for c, place in maths.items():
        table[c] = glyphe("mathlow", place)
    table[0x2212] = table[ord("-")]   # le signe moins
    # Les couleurs des cartes (« symbolic »).
    for c, place in {0x2660: 109, 0x2665: 110, 0x2666: 111, 0x2663: 112}.items():
        table[c] = glyphe("symbolic", place)

    print(ENTETE)
    print("const GlypheHershey kGlyphes[] = {")
    for c in sorted(table):
        brut = table[c]
        morceaux = [brut[k:k + 44] for k in range(0, len(brut), 44)]
        morceaux = [m.replace("\\", "\\\\").replace('"', '\\"').replace("?", "\\?")
                    for m in morceaux]
        print("    {0x%04X," % c)
        for k, m in enumerate(morceaux):
            fin = "}," if k == len(morceaux) - 1 else ""
            print('     "%s"%s' % (m, fin))
    print("};")
    print(PIED)


ENTETE = """// PoliceHershey.cpp — les glyphes de la police de traits Hershey.
//
// Fichier ecrit par outils/genererHershey.py ; ne pas le modifier a la main.
//
// Les polices Hershey ont ete dessinees par le Dr A. V. Hershey au National
// Bureau of Standards des Etats-Unis (1967) ; elles sont du domaine public.
// Les donnees viennent de la distribution USENET de 1986 (mod.sources),
// dont la licence est dans licences/Hershey.txt, avec les remerciements
// qu'elle demande :
//   - The Hershey Fonts were originally created by Dr. A. V. Hershey while
//     working at the U. S. National Bureau of Standards.
//   - The format of the Font data in this distribution was originally
//     created by James Hurt, Cognition, Inc., 900 Technology Park Drive,
//     Billerica, MA 01821 (mit-eddie!ci-dandelion!hurt).
// Polices reprises : romaine simple (futural), grecque simple (greeks),
// symboles mathematiques (mathlow), couleurs des cartes (symbolic).
//
// Un glyphe : deux caracteres par point, decales de « R » ; le premier
// couple donne les bornes gauche et droite, « R» leve la plume.
#include <algorithm>

#include "PoliceHershey.h"

namespace matlibre {

namespace {
"""

PIED = """}  // namespace

const char* glypheHershey(char32_t c) {
    const GlypheHershey* fin = kGlyphes + sizeof(kGlyphes) / sizeof(kGlyphes[0]);
    const GlypheHershey* g = std::lower_bound(
        kGlyphes, fin, c, [](const GlypheHershey& a, char32_t b) { return a.code < b; });
    return g != fin && g->code == c ? g->donnees : nullptr;
}

}  // namespace matlibre"""

if __name__ == "__main__":
    main()
