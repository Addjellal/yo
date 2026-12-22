// Images.cpp — les formats PNG et JPEG, en lecture et en écriture, sans
// bibliothèque : le PNG ici, le JPEG dans Jpeg.cpp.
//
// Un PNG est une signature de huit octets suivie de morceaux (chunks) :
// IHDR dit la taille et la nature des pixels, PLTE porte une palette,
// tRNS une transparence, les IDAT les lignes de pixels — chacune précédée
// d'un octet de filtre — comprimées ensemble par zlib, et IEND termine.
// Le décodeur DEFLATE de Compression.h défait la compression ; le reste
// tient ici : les cinq filtres, l'entrelacement Adam7, les profondeurs de
// 1 à 16 bits, le gris, la couleur, la palette et l'alpha. C'est ce que
// décrit la spécification du W3C (PNG, deuxième édition).
//
// À l'écriture, chaque ligne prend celui des filtres qui rend ses octets
// les plus petits — l'heuristique que recommande la spécification —, et
// le tout passe par le compresseur de Compression.h.
//
// Ce que rendent les fonctions suit IMREAD et IMWRITE de MATLAB : un PNG
// de 1 bit devient un tableau logique, de 2 à 8 bits un uint8, de 16 bits
// un uint16 ; une image à palette rend ses indices, partant de zéro, et la
// palette en doubles de 0 à 1 ; l'alpha va dans une sortie à part.
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Compression.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Jpeg.h"

namespace matlibre {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

namespace {

const unsigned char kSignature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};

[[noreturn]] void invalide(const std::string& fichier, const std::string& pourquoi) {
    erreur("MATLAB:imagesci:png:invalidFile",
           "Unable to read the PNG file '" + fichier + "': " + pourquoi);
}

std::uint32_t lire32(const std::string& d, std::size_t p) {
    return ((std::uint32_t)(unsigned char)d[p] << 24) |
           ((std::uint32_t)(unsigned char)d[p + 1] << 16) |
           ((std::uint32_t)(unsigned char)d[p + 2] << 8) | (std::uint32_t)(unsigned char)d[p + 3];
}

void ecrire32(std::string& d, std::uint32_t v) {
    d.push_back((char)((v >> 24) & 0xFF));
    d.push_back((char)((v >> 16) & 0xFF));
    d.push_back((char)((v >> 8) & 0xFF));
    d.push_back((char)(v & 0xFF));
}

int paeth(int a, int b, int c) {
    const int p = a + b - c;
    const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
}

// Les sept passes d'Adam7 : départ et pas, en colonne puis en ligne.
struct Passe {
    int x0, y0, dx, dy;
};
const Passe kAdam7[7] = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4},
                         {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};

struct ImagePng {
    int largeur = 0, hauteur = 0, profondeur = 8, type = 0, canaux = 1;
    // échantillons bruts, rangés pixel par pixel, ligne par ligne
    std::vector<std::uint16_t> echantillons;
    std::vector<unsigned char> palette;   // RGB à la suite
    std::vector<unsigned char> alphaPalette;
};

ImagePng decoder(const std::string& fichier, const std::string& d) {
    if (d.size() < 8 || d.compare(0, 8, std::string((const char*)kSignature, 8)) != 0)
        invalide(fichier, "it does not start with the PNG signature.");
    ImagePng im;
    std::string idat;
    bool entete = false, fin = false;
    int entrelace = 0;
    std::size_t p = 8;
    while (p + 12 <= d.size() && !fin) {
        const std::uint32_t longueur = lire32(d, p);
        if (longueur > d.size() - p - 12)
            invalide(fichier, "a chunk runs past the end of the file.");
        const std::string type = d.substr(p + 4, 4);
        const std::size_t debut = p + 8;
        const std::uint32_t crcLu = lire32(d, debut + longueur);
        const std::uint32_t crcVu =
            crc32((const unsigned char*)d.data() + p + 4, (std::size_t)longueur + 4);
        if (crcLu != crcVu) invalide(fichier, "the checksum of chunk '" + type + "' is wrong.");
        if (type == "IHDR") {
            if (longueur != 13) invalide(fichier, "the IHDR chunk is malformed.");
            im.largeur = (int)lire32(d, debut);
            im.hauteur = (int)lire32(d, debut + 4);
            im.profondeur = (unsigned char)d[debut + 8];
            im.type = (unsigned char)d[debut + 9];
            entrelace = (unsigned char)d[debut + 12];
            entete = true;
        } else if (type == "PLTE") {
            im.palette.assign(d.begin() + (std::ptrdiff_t)debut,
                              d.begin() + (std::ptrdiff_t)(debut + longueur));
        } else if (type == "tRNS") {
            im.alphaPalette.assign(d.begin() + (std::ptrdiff_t)debut,
                                   d.begin() + (std::ptrdiff_t)(debut + longueur));
        } else if (type == "IDAT") {
            idat.append(d, debut, longueur);
        } else if (type == "IEND") {
            fin = true;
        } else if ((type[0] & 0x20) == 0) {
            // Un morceau critique inconnu : la spécification dit de refuser.
            invalide(fichier, "it holds an unknown critical chunk '" + type + "'.");
        }
        p = debut + longueur + 4;
    }
    if (!entete) invalide(fichier, "the IHDR chunk is missing.");
    if (im.largeur <= 0 || im.hauteur <= 0 || im.largeur > (1 << 24) || im.hauteur > (1 << 24))
        invalide(fichier, "the image size is not valid.");
    switch (im.type) {
        case 0: im.canaux = 1; break;
        case 2: im.canaux = 3; break;
        case 3: im.canaux = 1; break;
        case 4: im.canaux = 2; break;
        case 6: im.canaux = 4; break;
        default: invalide(fichier, "the color type is not valid.");
    }
    const int pr = im.profondeur;
    const bool profondeurValide =
        (im.type == 0 && (pr == 1 || pr == 2 || pr == 4 || pr == 8 || pr == 16)) ||
        (im.type == 3 && (pr == 1 || pr == 2 || pr == 4 || pr == 8)) ||
        ((im.type == 2 || im.type == 4 || im.type == 6) && (pr == 8 || pr == 16));
    if (!profondeurValide) invalide(fichier, "the bit depth does not suit the color type.");
    if (im.type == 3 && im.palette.empty()) invalide(fichier, "the palette is missing.");
    const std::size_t pixels = (std::size_t)im.largeur * (std::size_t)im.hauteur;
    if (pixels > (std::size_t)1 << 32) invalide(fichier, "the image is too large.");
    if (idat.empty()) invalide(fichier, "it holds no image data (IDAT).");
    std::string brut;
    try {
        brut = inflaterZlib((const unsigned char*)idat.data(), idat.size(),
                            pixels * (std::size_t)im.canaux);
    } catch (const ErreurMatlab&) {
        invalide(fichier, "the compressed image data is damaged.");
    }
    const int bitsPixel = im.canaux * pr;
    const int pas = std::max(1, bitsPixel / 8);   // octets d'un pixel, pour les filtres
    im.echantillons.assign(pixels * (std::size_t)im.canaux, 0);
    std::size_t lu = 0;
    const int nPasses = entrelace ? 7 : 1;
    for (int passe = 0; passe < nPasses; ++passe) {
        const Passe ps = entrelace ? kAdam7[passe] : Passe{0, 0, 1, 1};
        const int l = im.largeur > ps.x0 ? (im.largeur - ps.x0 + ps.dx - 1) / ps.dx : 0;
        const int h = im.hauteur > ps.y0 ? (im.hauteur - ps.y0 + ps.dy - 1) / ps.dy : 0;
        if (l == 0 || h == 0) continue;
        const std::size_t octetsLigne = ((std::size_t)l * (std::size_t)bitsPixel + 7) / 8;
        std::vector<unsigned char> avant(octetsLigne, 0), ligne(octetsLigne);
        for (int y = 0; y < h; ++y) {
            if (lu + 1 + octetsLigne > brut.size())
                invalide(fichier, "the image data is truncated.");
            const int filtre = (unsigned char)brut[lu++];
            for (std::size_t k = 0; k < octetsLigne; ++k) {
                const int x = (unsigned char)brut[lu + k];
                const int a = k >= (std::size_t)pas ? ligne[k - (std::size_t)pas] : 0;
                const int b = avant[k];
                const int c = k >= (std::size_t)pas ? avant[k - (std::size_t)pas] : 0;
                int v = x;
                switch (filtre) {
                    case 0: break;
                    case 1: v = x + a; break;
                    case 2: v = x + b; break;
                    case 3: v = x + ((a + b) >> 1); break;
                    case 4: v = x + paeth(a, b, c); break;
                    default: invalide(fichier, "a row has an unknown filter type.");
                }
                ligne[k] = (unsigned char)(v & 0xFF);
            }
            lu += octetsLigne;
            for (int x = 0; x < l; ++x) {
                const std::size_t pixel =
                    (std::size_t)(ps.y0 + y * ps.dy) * (std::size_t)im.largeur +
                    (std::size_t)(ps.x0 + x * ps.dx);
                for (int c = 0; c < im.canaux; ++c) {
                    std::uint16_t v;
                    if (pr == 16) {
                        const std::size_t o =
                            ((std::size_t)x * (std::size_t)im.canaux + (std::size_t)c) * 2;
                        v = (std::uint16_t)((ligne[o] << 8) | ligne[o + 1]);
                    } else if (pr == 8) {
                        v = ligne[(std::size_t)x * (std::size_t)im.canaux + (std::size_t)c];
                    } else {
                        // moins d'un octet par pixel : un seul canal, bits de
                        // poids fort d'abord
                        const std::size_t bit = (std::size_t)x * (std::size_t)pr;
                        const int decalage = 8 - pr - (int)(bit % 8);
                        v = (std::uint16_t)((ligne[bit / 8] >> decalage) & ((1 << pr) - 1));
                    }
                    im.echantillons[pixel * (std::size_t)im.canaux + (std::size_t)c] = v;
                }
            }
            avant = ligne;
        }
    }
    return im;
}

std::string lireFichierBinaire(const std::string& nom) {
    std::ifstream f(nom, std::ios::binary);
    if (!f)
        erreur("MATLAB:imagesci:imread:fileDoesNotExist", "File \"" + nom + "\" does not exist.");
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

Valeur tableau(Classe classe, const Dims& dims) {
    Valeur v = Valeur::matriceDims(dims, 0.0);
    v.classe = classe;
    return v;
}

}  // namespace

// [X, MAP, ALPHA] = MATLIBRE_PNG_LIRE(FICHIER)
FONCTION(fnPngLire) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_png_lire");
    const std::string fichier = args[0].versTexte();
    const ImagePng im = decoder(fichier, lireFichierBinaire(fichier));
    const int H = im.hauteur, L = im.largeur;
    const std::size_t HL = (std::size_t)H * (std::size_t)L;
    const bool couleur = im.type == 2 || im.type == 6;
    const bool alpha = im.type == 4 || im.type == 6;
    const Classe classe = im.profondeur == 16  ? Classe::UInt16
                          : im.profondeur == 1 && im.type == 0 ? Classe::Logique
                                                               : Classe::UInt8;
    Valeur X = tableau(classe, couleur ? Dims{H, L, 3} : Dims{H, L});
    Valeur A = alpha ? tableau(classe, Dims{H, L}) : Valeur::vide();
    const int plans = couleur ? 3 : 1;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < L; ++x) {
            const std::size_t pixel = (std::size_t)y * (std::size_t)L + (std::size_t)x;
            const std::size_t ici = (std::size_t)y + (std::size_t)x * (std::size_t)H;
            for (int c = 0; c < plans; ++c)
                X.re[ici + (std::size_t)c * HL] =
                    im.echantillons[pixel * (std::size_t)im.canaux + (std::size_t)c];
            if (alpha)
                A.re[ici] = im.echantillons[pixel * (std::size_t)im.canaux +
                                            (std::size_t)(im.canaux - 1)];
        }
    Valeur palette = Valeur::vide();
    if (im.type == 3) {
        const int n = (int)(im.palette.size() / 3);
        palette = Valeur::matrice(n, 3);
        for (int k = 0; k < n; ++k)
            for (int c = 0; c < 3; ++c)
                palette.re[(std::size_t)k + (std::size_t)c * (std::size_t)n] =
                    im.palette[(std::size_t)k * 3 + (std::size_t)c] / 255.0;
    }
    return {X, palette, A};
}

namespace {

// Les octets d'une ligne filtrés par FILTRE, la ligne d'avant étant AVANT.
std::vector<unsigned char> filtrer(int filtre, const std::vector<unsigned char>& ligne,
                                   const std::vector<unsigned char>& avant, int pas) {
    std::vector<unsigned char> f(ligne.size());
    for (std::size_t k = 0; k < ligne.size(); ++k) {
        const int a = k >= (std::size_t)pas ? ligne[k - (std::size_t)pas] : 0;
        const int b = avant[k];
        const int c = k >= (std::size_t)pas ? avant[k - (std::size_t)pas] : 0;
        int predit = 0;
        switch (filtre) {
            case 1: predit = a; break;
            case 2: predit = b; break;
            case 3: predit = (a + b) >> 1; break;
            case 4: predit = paeth(a, b, c); break;
            default: break;
        }
        f[k] = (unsigned char)((ligne[k] - predit) & 0xFF);
    }
    return f;
}

void morceau(std::string& sortie, const char* type, const std::string& donnees) {
    ecrire32(sortie, (std::uint32_t)donnees.size());
    std::string corps(type, 4);
    corps += donnees;
    sortie += corps;
    ecrire32(sortie, crc32((const unsigned char*)corps.data(), corps.size()));
}

// Ajoute une ligne à BRUT, précédée de son filtre : celui qui la rend la
// plus « petite », la somme des octets lus comme signés — l'heuristique de
// la spécification. AVANT devient la ligne.
void ajouterLigneFiltree(std::string& brut, const std::vector<unsigned char>& ligne,
                         std::vector<unsigned char>& avant, int pas) {
    int meilleur = 0;
    long plusPetit = -1;
    std::vector<unsigned char> retenue;
    for (int filtre = 0; filtre <= 4; ++filtre) {
        std::vector<unsigned char> f = filtrer(filtre, ligne, avant, pas);
        long somme = 0;
        for (unsigned char o : f) somme += o < 128 ? o : 256 - o;
        if (plusPetit < 0 || somme < plusPetit) {
            plusPetit = somme;
            meilleur = filtre;
            retenue = std::move(f);
        }
    }
    brut.push_back((char)meilleur);
    brut.append((const char*)retenue.data(), retenue.size());
    avant = ligne;
}

// Le fichier : signature, en-tête, palette s'il y en a une, données
// comprimées, fin.
std::string assemblerPNG(int L, int H, int profondeur, int type, const std::string& plte,
                         const std::string& brut) {
    std::string sortie((const char*)kSignature, 8);
    std::string ihdr;
    ecrire32(ihdr, (std::uint32_t)L);
    ecrire32(ihdr, (std::uint32_t)H);
    ihdr.push_back((char)profondeur);
    ihdr.push_back((char)type);
    ihdr.push_back(0);   // compression DEFLATE
    ihdr.push_back(0);   // filtres adaptatifs
    ihdr.push_back(0);   // sans entrelacement
    morceau(sortie, "IHDR", ihdr);
    if (!plte.empty()) morceau(sortie, "PLTE", plte);
    morceau(sortie, "IDAT", comprimerZlib(brut));
    morceau(sortie, "IEND", std::string());
    return sortie;
}

}  // namespace

std::string encoderPNG(const ImageRVB& image) {
    const std::size_t octetsLigne = (std::size_t)image.largeur * 3;
    std::string brut;
    brut.reserve((octetsLigne + 1) * (std::size_t)image.hauteur);
    std::vector<unsigned char> avant(octetsLigne, 0), ligne(octetsLigne);
    for (int y = 0; y < image.hauteur; ++y) {
        const unsigned char* debut = image.pixels.data() + (std::size_t)y * octetsLigne;
        ligne.assign(debut, debut + octetsLigne);
        ajouterLigneFiltree(brut, ligne, avant, 3);
    }
    return assemblerPNG(image.largeur, image.hauteur, 8, 2, std::string(), brut);
}

// MATLIBRE_PNG_ECRIRE(X, FICHIER, MAP, ALPHA) : X est déjà de la classe
// de son stockage — logique (1 bit), uint8 ou uint16 —, ou, avec une
// palette MAP, des indices partant de zéro. IMWRITE fait les conversions.
FONCTION(fnPngEcrire) {
    INUTILISE
    exigerArguments(args, 2, 4, "matlibre_png_ecrire");
    const Valeur& X = args[0];
    const std::string fichier = args[1].versTexte();
    const Valeur palette = args.size() > 2 ? args[2] : Valeur::vide();
    const Valeur alpha = args.size() > 3 ? args[3] : Valeur::vide();
    if (X.dims.size() > 3 || (X.dims.size() == 3 && X.dims[2] != 3 && X.dims[2] != 1))
        erreur("MATLAB:imagesci:writepng:wrongImageDimensions",
               "The image must be M-by-N (grayscale or indexed) or M-by-N-by-3 (truecolor).");
    const int H = X.nlignes();
    const int L = X.dims.size() >= 2 ? X.dims[1] : 1;
    if (H <= 0 || L <= 0) erreur("MATLAB:imagesci:writepng:emptyImage", "The image is empty.");
    const bool couleur = X.dims.size() == 3 && X.dims[2] == 3;
    const bool indexee = !palette.estVide();
    const bool avecAlpha = !alpha.estVide();
    if (indexee && couleur)
        erreur("MATLAB:imagesci:writepng:badIndexed", "An indexed image must be M-by-N.");
    if (avecAlpha && (alpha.nlignes() != H || (int)(alpha.nelem() / (std::size_t)H) != L))
        erreur("MATLAB:imagesci:writepng:badAlpha",
               "The alpha data must be the size of the image, M-by-N.");
    int profondeur = X.classe == Classe::UInt16 ? 16 : X.classe == Classe::Logique ? 1 : 8;
    if (avecAlpha && profondeur == 1) profondeur = 8;   // gris et alpha : 8 bits au moins
    if (indexee) profondeur = 8;
    const int type = indexee ? 3 : couleur ? (avecAlpha ? 6 : 2) : (avecAlpha ? 4 : 0);
    const int canaux = type == 2 ? 3 : type == 6 ? 4 : type == 4 ? 2 : 1;
    const double maxi = profondeur == 16 ? 65535.0 : profondeur == 1 ? 1.0 : 255.0;
    const std::size_t HL = (std::size_t)H * (std::size_t)L;
    auto echantillon = [&](const Valeur& v, std::size_t k, bool logique) {
        double e = v.re[k];
        if (logique && profondeur > 1) e = e != 0 ? maxi : 0;
        if (!(e >= 0)) e = 0;
        if (e > maxi) e = maxi;
        return (std::uint32_t)std::lround(e);
    };
    const int bitsPixel = canaux * profondeur;
    const int pas = std::max(1, bitsPixel / 8);
    const std::size_t octetsLigne = ((std::size_t)L * (std::size_t)bitsPixel + 7) / 8;
    std::string brut;
    brut.reserve((octetsLigne + 1) * (std::size_t)H);
    std::vector<unsigned char> avant(octetsLigne, 0), ligne(octetsLigne);
    for (int y = 0; y < H; ++y) {
        std::fill(ligne.begin(), ligne.end(), 0);
        for (int x = 0; x < L; ++x) {
            const std::size_t ici = (std::size_t)y + (std::size_t)x * (std::size_t)H;
            for (int c = 0; c < canaux; ++c) {
                std::uint32_t e;
                if (avecAlpha && c == canaux - 1)
                    e = echantillon(alpha, ici, alpha.classe == Classe::Logique);
                else
                    e = echantillon(X, ici + (std::size_t)c * HL, X.classe == Classe::Logique);
                if (profondeur == 16) {
                    const std::size_t o =
                        ((std::size_t)x * (std::size_t)canaux + (std::size_t)c) * 2;
                    ligne[o] = (unsigned char)(e >> 8);
                    ligne[o + 1] = (unsigned char)(e & 0xFF);
                } else if (profondeur == 8) {
                    ligne[(std::size_t)x * (std::size_t)canaux + (std::size_t)c] = (unsigned char)e;
                } else if (e) {
                    ligne[(std::size_t)x / 8] |= (unsigned char)(0x80 >> (x % 8));
                }
            }
        }
        ajouterLigneFiltree(brut, ligne, avant, pas);
    }
    std::string plte;
    if (indexee) {
        const int n = palette.nlignes();
        if (n < 1 || n > 256 || palette.nelem() != (std::size_t)n * 3)
            erreur("MATLAB:imagesci:writepng:badColormap",
                   "The colormap must be an N-by-3 array with N from 1 to 256.");
        for (int k = 0; k < n; ++k)
            for (int c = 0; c < 3; ++c) {
                double v = palette.re[(std::size_t)k + (std::size_t)c * (std::size_t)n];
                v = std::min(1.0, std::max(0.0, std::isnan(v) ? 0.0 : v));
                plte.push_back((char)std::lround(v * 255.0));
            }
    }
    const std::string sortie = assemblerPNG(L, H, profondeur, type, plte, brut);
    std::ofstream f(fichier, std::ios::binary);
    if (!f)
        erreur("MATLAB:imagesci:imwrite:fileOpen",
               "Unable to open file \"" + fichier + "\" for writing.");
    f.write(sortie.data(), (std::streamsize)sortie.size());
    if (!f)
        erreur("MATLAB:imagesci:imwrite:fileWrite", "Unable to write file \"" + fichier + "\".");
    return {};
}

// --- JPEG -------------------------------------------------------------------

Valeur imageOctetsEnValeur(const ImageOctets& im) {
    const std::size_t H = (std::size_t)im.hauteur, L = (std::size_t)im.largeur;
    const std::size_t n = (std::size_t)im.canaux;
    Valeur X = tableau(Classe::UInt8, n == 1 ? Dims{im.hauteur, im.largeur}
                                             : Dims{im.hauteur, im.largeur, im.canaux});
    for (std::size_t c = 0; c < n; ++c)
        for (std::size_t x = 0; x < L; ++x)
            for (std::size_t y = 0; y < H; ++y)
                X.re[y + x * H + c * H * L] = im.octets[(y * L + x) * n + c];
    return X;
}

ImageOctets valeurEnImageOctets(const Valeur& X) {
    ImageOctets im;
    im.hauteur = X.nlignes();
    im.largeur = X.dims.size() >= 2 ? X.dims[1] : 1;
    im.canaux = X.dims.size() >= 3 ? X.dims[2] : 1;
    if (X.classe != Classe::UInt8 || X.dims.size() > 3 || (im.canaux != 1 && im.canaux != 3) ||
        im.hauteur < 1 || im.largeur < 1)
        erreur("MATLAB:imagesci:writejpg:wrongImageDimensions",
               "The image must be M-by-N (grayscale) or M-by-N-by-3 (truecolor).");
    const std::size_t H = (std::size_t)im.hauteur, L = (std::size_t)im.largeur;
    const std::size_t n = (std::size_t)im.canaux;
    im.octets.resize(H * L * n);
    for (std::size_t c = 0; c < n; ++c)
        for (std::size_t x = 0; x < L; ++x)
            for (std::size_t y = 0; y < H; ++y)
                im.octets[(y * L + x) * n + c] = (unsigned char)X.re[y + x * H + c * H * L];
    return im;
}

// [X, TRONQUE, ORIENTATION] = MATLIBRE_JPEG_LIRE(FICHIER)
FONCTION(fnJpegLire) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_jpeg_lire");
    const std::string fichier = args[0].versTexte();
    const std::string donnees = lireFichierBinaire(fichier);
    bool tronque = false;
    const ImageOctets im = decoderJPEG(donnees, fichier, &tronque);
    return {imageOctetsEnValeur(im), Valeur::booleen(tronque),
            Valeur::scalaire(enteteJPEG(donnees, fichier).orientation)};
}

// S = MATLIBRE_JPEG_ENTETE(FICHIER) : ce qu'en dit IMFINFO.
FONCTION(fnJpegEntete) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_jpeg_entete");
    const std::string fichier = args[0].versTexte();
    const EnteteJpeg e = enteteJPEG(lireFichierBinaire(fichier), fichier);
    Valeur s = Valeur::structureVide();
    s.poserChamp("Width", Valeur::scalaire(e.largeur));
    s.poserChamp("Height", Valeur::scalaire(e.hauteur));
    s.poserChamp("NumberOfSamples", Valeur::scalaire(e.canaux));
    s.poserChamp("Precision", Valeur::scalaire(e.precision));
    s.poserChamp("Progressive", Valeur::booleen(e.progressif));
    s.poserChamp("Orientation", Valeur::scalaire(e.orientation));
    Valeur c = Valeur::celluleDims({(int)e.commentaires.size(), e.commentaires.empty() ? 0 : 1});
    for (std::size_t k = 0; k < e.commentaires.size(); ++k)
        c.cellules[k] = Valeur::texte(e.commentaires[k]);
    s.poserChamp("Comment", c);
    return {s};
}

// MATLIBRE_JPEG_ECRIRE(X, FICHIER, QUALITE, COMMENTAIRES) : X est uint8,
// COMMENTAIRES une cellule de textes. Sans FICHIER (vide), rend les octets.
FONCTION(fnJpegEcrire) {
    INUTILISE
    exigerArguments(args, 3, 4, "matlibre_jpeg_ecrire");
    std::vector<std::string> commentaires;
    if (args.size() > 3)
        for (const Valeur& c : args[3].cellules) commentaires.push_back(c.versTexte());
    const std::string sortie =
        encoderJPEG(valeurEnImageOctets(args[0]), (int)std::lround(args[2].scal()), commentaires);
    const std::string fichier = args[1].versTexte();
    if (fichier.empty()) {
        Valeur v = tableau(Classe::UInt8, {(int)sortie.size(), 1});
        for (std::size_t k = 0; k < sortie.size(); ++k) v.re[k] = (unsigned char)sortie[k];
        return {v};
    }
    std::ofstream f(fichier, std::ios::binary);
    if (!f)
        erreur("MATLAB:imagesci:imwrite:fileOpen",
               "Unable to open file \"" + fichier + "\" for writing.");
    f.write(sortie.data(), (std::streamsize)sortie.size());
    if (!f)
        erreur("MATLAB:imagesci:imwrite:fileWrite", "Unable to write file \"" + fichier + "\".");
    return {};
}

void enregistrerImages(Interpreteur& it) {
    it.enregistrer("matlibre_png_lire", fnPngLire, "images",
                   "matlibre_png_lire  Lit un fichier PNG (interne a IMREAD).");
    it.enregistrer("matlibre_png_ecrire", fnPngEcrire, "images",
                   "matlibre_png_ecrire  Ecrit un fichier PNG (interne a IMWRITE).");
    it.enregistrer("matlibre_jpeg_lire", fnJpegLire, "images",
                   "matlibre_jpeg_lire  Lit un fichier JPEG (interne a IMREAD).");
    it.enregistrer("matlibre_jpeg_entete", fnJpegEntete, "images",
                   "matlibre_jpeg_entete  L'en-tete d'un JPEG (interne a IMFINFO).");
    it.enregistrer("matlibre_jpeg_ecrire", fnJpegEcrire, "images",
                   "matlibre_jpeg_ecrire  Ecrit un fichier JPEG (interne a IMWRITE).");
}

}  // namespace matlibre
