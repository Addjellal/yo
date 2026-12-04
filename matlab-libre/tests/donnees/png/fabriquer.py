"""Fabrique les PNG de référence de test_images.m avec Pillow.

Un codeur indépendant de MatLibre : ce que MatLibre relit de ces fichiers
doit être exactement les pixels calculés ici, par la même formule que le
test. Les tailles sont impaires (13 lignes, 17 colonnes) pour éprouver
les bords des passes d'Adam7.

    python3 tests/donnees/png/fabriquer.py tests/donnees/png
"""
import struct
import sys
import zlib
from pathlib import Path

from PIL import Image

H, L = 13, 17
dossier = Path(sys.argv[1])


def valeur(i, j, k=0, m=256):
    return (i * 7 + j * 13 + k * 31) % m


def ecrire(nom, mode, pixels, **options):
    im = Image.new(mode, (L, H))
    im.putdata(pixels)
    im.save(dossier / nom, **options)


def entrelace(nom, canaux, type_couleur):
    """Pillow n'écrit pas l'entrelacement Adam7 : le voici écrit à la main,
    filtre Paeth sur chaque ligne, d'après la spécification du W3C."""
    passes = [(0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4),
              (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)]

    def paeth(a, b, c):
        p = a + b - c
        pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
        return a if pa <= pb and pa <= pc else (b if pb <= pc else c)

    brut = bytearray()
    for x0, y0, dx, dy in passes:
        colonnes = list(range(x0, L, dx))
        if not colonnes:
            continue
        avant = None
        for i in range(y0, H, dy):
            ligne = bytes(valeur(i, j, k) for j in colonnes for k in range(canaux))
            if avant is None:
                avant = bytes(len(ligne))
            filtree = bytearray()
            for n, octet in enumerate(ligne):
                a = ligne[n - canaux] if n >= canaux else 0
                c = avant[n - canaux] if n >= canaux else 0
                filtree.append((octet - paeth(a, avant[n], c)) & 0xFF)
            brut += bytes([4]) + filtree
            avant = ligne

    def morceau(type_, donnees):
        return (struct.pack(">I", len(donnees)) + type_ + donnees +
                struct.pack(">I", zlib.crc32(type_ + donnees) & 0xFFFFFFFF))

    entete = struct.pack(">IIBBBBB", L, H, 8, type_couleur, 0, 0, 1)
    (dossier / nom).write_bytes(b"\x89PNG\r\n\x1a\n" + morceau(b"IHDR", entete) +
                                morceau(b"IDAT", zlib.compress(bytes(brut), 9)) +
                                morceau(b"IEND", b""))


gris = [valeur(i, j) for i in range(H) for j in range(L)]
ecrire("gris8.png", "L", gris)
entrelace("gris8_entrelace.png", 1, 0)
ecrire("rvb.png", "RGB", [tuple(valeur(i, j, k) for k in range(3))
                          for i in range(H) for j in range(L)])
entrelace("rvb_entrelace.png", 3, 2)
ecrire("rvba.png", "RGBA", [tuple(valeur(i, j, k) for k in range(4))
                            for i in range(H) for j in range(L)])
ecrire("gris_alpha.png", "LA", [(valeur(i, j), valeur(i, j, 1))
                                for i in range(H) for j in range(L)])
ecrire("gris16.png", "I;16", [valeur(i, j, 0, 65536) * 251 % 65536
                              for i in range(H) for j in range(L)])
ecrire("binaire.png", "1", [255 * (valeur(i, j) % 2) for i in range(H) for j in range(L)])
# Une palette de seize couleurs, en 4 bits
palette = Image.new("P", (L, H))
palette.putpalette([v for k in range(16) for v in (k * 16, 255 - k * 16, (k * 37) % 256)])
palette.putdata([valeur(i, j, 0, 16) for i in range(H) for j in range(L)])
palette.save(dossier / "palette4.png", bits=4)
