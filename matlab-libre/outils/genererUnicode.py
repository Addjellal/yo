#!/usr/bin/env python3
"""Écrit src/coeur/TablesUnicode.cpp : la famille et la casse des caractères
du plan de base, tirées du module unicodedata de Python.

    python3 outils/genererUnicode.py > src/coeur/TablesUnicode.cpp

Une famille par suite de codes ; la casse par suites de même écart. Les
suites où majuscules et minuscules alternent (« Ā ā Ă ă ») n'en font qu'une.
"""
import sys
import unicodedata

(AUTRE, MAJUSCULE, MINUSCULE, LETTRE, CHIFFRE,
 PONCTUATION, BLANC, COMMANDE, SIGNE, ALTERNE) = range(10)
# La propriété White_Space d'Unicode, que Python ne donne pas telle quelle.
BLANCS = {9, 10, 11, 12, 13, 32, 133, 160, 0x1680, *range(0x2000, 0x200B), 0x2028, 0x2029, 0x202F,
          0x205F, 0x3000}


def famille(c):
    if c in BLANCS:
        return BLANC
    k = unicodedata.category(chr(c))
    if k == 'Lu':
        return MAJUSCULE
    if k == 'Ll':
        return MINUSCULE
    if k[0] == 'L':
        return LETTRE
    if k == 'Nd':
        return CHIFFRE
    if k[0] == 'P':
        return PONCTUATION
    if k == 'Cc':
        return COMMANDE
    if k[0] in 'SMN':
        return SIGNE
    return AUTRE


def suites():
    f = [famille(c) for c in range(0x10000)]
    r, c = [], 0
    while c < 0x10000:
        fin = c
        while fin + 1 < 0x10000 and f[fin + 1] == f[c]:
            fin += 1
        alterne = c
        while alterne + 1 < 0x10000 and f[alterne:alterne + 2] == [MAJUSCULE, MINUSCULE]:
            alterne += 2
        if alterne - c > fin + 1 - c and alterne - c >= 4:
            r.append((c, ALTERNE))
            c = alterne
        else:
            r.append((c, f[c]))
            c = fin + 1
    return r


def casse(convertir):
    """(debut, fin, pas, ecart) des codes que CONVERTIR change, un pour un."""
    ecarts = {}
    for c in range(0x80, 0x10000):
        if 0xD800 <= c < 0xE000:
            continue
        t = convertir(chr(c))
        if len(t) == 1 and ord(t) != c and ord(t) < 0x10000:
            ecarts[c] = ord(t) - c
    r, reste = [], sorted(ecarts)
    vus = set()
    for c in reste:
        if c in vus:
            continue
        meilleur = (c, 1)
        for pas in (1, 2):
            fin = c
            while ecarts.get(fin + pas) == ecarts[c] and fin + pas not in vus:
                fin += pas
            if fin > meilleur[0]:
                meilleur = (fin, pas)
        fin, pas = meilleur
        vus.update(range(c, fin + 1, pas))
        r.append((c, fin, pas, ecarts[c]))
    return r


def ecrire(nom, genre, lignes):
    print(f'const {genre} {nom}[] = {{')
    ligne = '   '
    for morceau in lignes:
        if len(ligne) + len(morceau) + 1 > 98:
            print(ligne)
            ligne = '   '
        ligne += ' ' + morceau
    print(ligne)
    print('};')
    print(f'const std::size_t {nom}Taille = sizeof {nom} / sizeof {nom}[0];')
    print()


def principal():
    print('// TablesUnicode.cpp — écrit par outils/genererUnicode.py : ne pas modifier à la main.')
    print(f'// Unicode {unicodedata.unidata_version}, le plan de base.')
    print('#include "matlibre/Unites.h"')
    print()
    print('namespace matlibre {')
    print()
    ecrire('suitesFamilles', 'SuiteFamille', [f'{{{c}, {f}}},' for c, f in suites()])
    ecrire('suitesMajuscules', 'SuiteCasse',
           [f'{{{a}, {b}, {p}, {e}}},' for a, b, p, e in casse(str.upper)])
    ecrire('suitesMinuscules', 'SuiteCasse',
           [f'{{{a}, {b}, {p}, {e}}},' for a, b, p, e in casse(str.lower)])
    print('}  // namespace matlibre')
    return 0


sys.exit(principal())
