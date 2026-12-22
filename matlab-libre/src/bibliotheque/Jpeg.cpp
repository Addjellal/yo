// Jpeg.cpp — le codec JPEG de MatLibre, d'après la norme ITU-T T.81.
//
// Un fichier JPEG est une suite de segments, chacun annoncé par un
// marqueur FF xx : DQT porte les tables de quantification, DHT les codes
// de Huffman, SOF la taille et les composantes, SOS un balayage, dont
// suivent les données codées. La couleur y est écrite en luminance et
// deux chrominances (JFIF), celles-ci souvent à demi-résolution. Chaque
// carré de 8 × 8 échantillons passe par une transformée en cosinus, dont
// les coefficients sont divisés par la table de quantification, arrondis,
// parcourus en zigzag, et codés : un code de Huffman donne le nombre de
// zéros sautés et celui des bits du coefficient qui suit.
//
// En lecture : le mode de base, le séquentiel étendu à 8 bits et le
// progressif, où les coefficients arrivent en plusieurs balayages, par
// bandes et par bits. Le codage arithmétique, le mode sans perte et les
// 12 bits sont refusés. La chrominance est agrandie par le filtre
// triangulaire (3/4, 1/4) de la bibliothèque de l'IJG, que lisent la
// plupart des programmes ; la transformée, calculée en virgule flottante,
// peut différer de la sienne d'une unité.
//
// En écriture : le mode de base, avec les tables données en exemple par la
// norme (annexe K), pondérées par la qualité comme le fait l'IJG.
#include "matlibre/Jpeg.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <new>

#include "matlibre/Erreur.h"

namespace matlibre {
namespace {

[[noreturn]] void invalide(const std::string& fichier, const std::string& pourquoi) {
    erreur("MATLAB:imagesci:jpg:invalidFile",
           "Unable to read the JPEG file '" + fichier + "': " + pourquoi);
}

// Le rang, dans le carré, du k-ième coefficient du zigzag.
const int kZigzag[64] = {0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
                         12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
                         35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
                         58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

// Annexe K de la norme : tables de quantification (K.1, K.2), rangées
// ligne par ligne, et tables de Huffman (K.3 à K.6), par le nombre de
// codes de chaque longueur puis leurs symboles.
const int kQuantLuminance[64] = {
    16, 11, 10, 16, 24,  40,  51,  61,  12, 12, 14, 19, 26,  58,  60,  55,
    14, 13, 16, 24, 40,  57,  69,  56,  14, 17, 22, 29, 51,  87,  80,  62,
    18, 22, 37, 56, 68,  109, 103, 77,  24, 35, 55, 64, 81,  104, 113, 92,
    49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};
const int kQuantChrominance[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99,
    24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99};

struct DefinitionHuffman {
    std::array<unsigned char, 16> nombres;
    std::vector<unsigned char> symboles;
};

const DefinitionHuffman& huffmanStandard(bool alternatif, bool chrominance) {
    static const DefinitionHuffman dcL{{0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
                                       {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}};
    static const DefinitionHuffman dcC{{0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0},
                                       {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}};
    static const DefinitionHuffman acL{
        {0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7D},
        {0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51,
         0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1,
         0x15, 0x52, 0xD1, 0xF0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18,
         0x19, 0x1A, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
         0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57,
         0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75,
         0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x92,
         0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
         0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
         0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8,
         0xD9, 0xDA, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2,
         0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA}};
    static const DefinitionHuffman acC{
        {0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77},
        {0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07,
         0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09,
         0x23, 0x33, 0x52, 0xF0, 0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25,
         0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38,
         0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x53, 0x54, 0x55, 0x56,
         0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74,
         0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
         0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5,
         0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA,
         0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6,
         0xD7, 0xD8, 0xD9, 0xDA, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2,
         0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA}};
    if (alternatif) return chrominance ? acC : acL;
    return chrominance ? dcC : dcL;
}

// c(u)/2 cos((2x+1) u pi/16) : la transformée d'une ligne de huit.
struct Cosinus {
    float m[8][8];   // m[u][x]
    Cosinus() {
        const double pi = 3.14159265358979323846;
        for (int u = 0; u < 8; ++u)
            for (int x = 0; x < 8; ++x)
                m[u][x] = (float)((u == 0 ? std::sqrt(0.125) : 0.5) *
                                  std::cos((2 * x + 1) * u * pi / 16));
    }
};
const Cosinus& cosinus() {
    static const Cosinus c;
    return c;
}

unsigned char borner(int v) { return (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v); }

// --- lecture ----------------------------------------------------------------

struct TableHuffman {
    bool definie = false;
    // Les codes de huit bits au plus, d'un seul accès : longueur << 8 | symbole.
    std::array<std::uint16_t, 256> rapide{};
    std::array<int, 18> maxCode{};   // le plus grand code de chaque longueur, -1 sinon
    std::array<int, 18> decalage{};  // rang du symbole moins code
    std::vector<unsigned char> symboles;

    // Faux si les codes débordent de leur longueur.
    bool poser(const unsigned char* nombres, const unsigned char* s, std::size_t n) {
        symboles.assign(s, s + n);
        rapide.fill(0);
        int code = 0, rang = 0;
        for (int l = 1; l <= 16; ++l) {
            const int combien = nombres[l - 1];
            decalage[(std::size_t)l] = rang - code;
            if (code + combien > (1 << l)) return false;
            if (l <= 8)
                for (int k = 0; k < combien; ++k) {
                    const int debut = (code + k) << (8 - l);
                    for (int j = 0; j < (1 << (8 - l)); ++j)
                        rapide[(std::size_t)(debut + j)] =
                            (std::uint16_t)((l << 8) | symboles[(std::size_t)(rang + k)]);
                }
            code += combien;
            rang += combien;
            maxCode[(std::size_t)l] = combien ? code - 1 : -1;
            code <<= 1;
        }
        definie = true;
        return true;
    }
};

struct ComposanteLue {
    int id = 0, h = 1, v = 1, quant = 0;
    int largeur = 0, hauteur = 0;    // en échantillons
    int blocsL = 0, blocsH = 0;      // ce que parcourt un balayage à elle seule
    int rangeeL = 0, rangeeH = 0;    // ce qui est réservé : des MCU entiers
    int dc = 0, ac = 0;              // ses tables, pour le balayage en cours
    int predit = 0;
    std::vector<std::int16_t> coefficients;
    std::array<int, 64> table{};     // sa quantification, prise à son premier balayage
    bool tablePrise = false;
    std::int16_t* bloc(int x, int y) {
        return &coefficients[((std::size_t)y * (std::size_t)rangeeL + (std::size_t)x) * 64];
    }
};

class Lecteur {
public:
    Lecteur(const std::string& donnees, const std::string& fichier)
        : d_((const unsigned char*)donnees.data()), n_(donnees.size()), fichier_(fichier) {
        // Une image tirée d'une vidéo « Motion JPEG » omet souvent ses tables
        // de Huffman : ce sont celles de l'annexe K.
        for (int t = 0; t < 4; ++t)
            for (int a = 0; a < 2; ++a) {
                const DefinitionHuffman& h = huffmanStandard(a == 1, t % 2 == 1);
                huffman_[a][t].poser(h.nombres.data(), h.symboles.data(), h.symboles.size());
            }
    }

    // Les segments ; avec ENTETESEUL, jusqu'au premier balayage.
    void parcourir(bool enteteSeul) {
        if (n_ < 4 || d_[0] != 0xFF || d_[1] != 0xD8)
            invalide(fichier_, "it does not start with the JPEG signature.");
        p_ = 2;
        bool balayage = false;
        for (;;) {
            const int m = marqueurSuivant();
            if (m < 0) {   // la fin du fichier, sans EOI
                if (!balayage) invalide(fichier_, "it holds no image data.");
                tronque = true;
                return;
            }
            if (m == 0xD9) {
                if (!balayage) invalide(fichier_, "it holds no image data.");
                return;
            }
            if (m == 0x01 || (m >= 0xD0 && m <= 0xD8)) continue;   // sans contenu
            if (p_ + 2 > n_) {
                if (!balayage) invalide(fichier_, "it is truncated.");
                tronque = true;
                return;
            }
            const std::size_t longueur = (std::size_t)(d_[p_] << 8 | d_[p_ + 1]);
            if (longueur < 2 || p_ + longueur > n_) {
                if (!balayage) invalide(fichier_, "a segment runs past the end of the file.");
                tronque = true;
                return;
            }
            const unsigned char* s = d_ + p_ + 2;
            const std::size_t taille = longueur - 2;
            p_ += longueur;
            switch (m) {
                case 0xDB: lireQuantification(s, taille); break;
                case 0xC4: lireHuffman(s, taille); break;
                case 0xDD:
                    if (taille < 2) invalide(fichier_, "the restart interval is malformed.");
                    reprise_ = s[0] << 8 | s[1];
                    break;
                case 0xC0: case 0xC1: case 0xC2:
                    lireCadre(s, taille, m == 0xC2);
                    break;
                case 0xC3: case 0xC5: case 0xC6: case 0xC7: case 0xC9: case 0xCA: case 0xCB:
                case 0xCD: case 0xCE: case 0xCF:
                    invalide(fichier_, m >= 0xC9 ? "arithmetic coding is not supported."
                                                 : "lossless and hierarchical modes are not "
                                                   "supported.");
                case 0xE0: lireJfif(s, taille); break;
                case 0xE1: lireExif(s, taille); break;
                case 0xEE:
                    if (taille >= 12 && std::equal(s, s + 5, "Adobe")) adobe_ = s[11];
                    break;
                case 0xFE: entete.commentaires.emplace_back((const char*)s, taille); break;
                case 0xDA:
                    if (composantes.empty())
                        invalide(fichier_, "a scan comes before the frame header.");
                    if (enteteSeul) return;
                    if (entete.precision != 8)
                        invalide(fichier_, "only 8 bits per sample are supported, not " +
                                               std::to_string(entete.precision) + ".");
                    lireBalayage(s, taille);
                    balayage = true;
                    break;
                default: break;   // les autres ne changent pas les pixels
            }
        }
    }

    ImageOctets image();

    EnteteJpeg entete;
    std::vector<ComposanteLue> composantes;
    bool tronque = false;

private:
    // Le marqueur suivant, ou -1 à la fin du fichier. Les octets égarés
    // entre deux segments se sautent, comme le fait l'IJG.
    int marqueurSuivant() {
        while (p_ + 1 < n_) {
            if (d_[p_] == 0xFF && d_[p_ + 1] != 0x00 && d_[p_ + 1] != 0xFF) {
                p_ += 2;
                return d_[p_ - 1];
            }
            ++p_;
        }
        p_ = n_;
        return -1;
    }

    void lireQuantification(const unsigned char* s, std::size_t taille) {
        std::size_t k = 0;
        while (k < taille) {
            const int t = s[k] & 15, mots = s[k] >> 4;
            ++k;
            if (t > 3 || mots > 1 || k + (std::size_t)(64 << mots) > taille)
                invalide(fichier_, "a quantization table is malformed.");
            for (int j = 0; j < 64; ++j) {
                quant_[t][(std::size_t)kZigzag[j]] =
                    mots ? s[k + 2 * (std::size_t)j] << 8 | s[k + 2 * (std::size_t)j + 1]
                         : s[k + (std::size_t)j];
            }
            quantDefinie_[t] = true;
            k += (std::size_t)(64 << mots);
        }
    }

    void lireHuffman(const unsigned char* s, std::size_t taille) {
        std::size_t k = 0;
        while (k < taille) {
            if (k + 17 > taille) invalide(fichier_, "a Huffman table is malformed.");
            const int genre = s[k] >> 4, t = s[k] & 15;
            std::size_t n = 0;
            for (int j = 0; j < 16; ++j) n += s[k + 1 + (std::size_t)j];
            if (genre > 1 || t > 3 || n > 256 || k + 17 + n > taille ||
                !huffman_[genre][t].poser(s + k + 1, s + k + 17, n))
                invalide(fichier_, "a Huffman table is malformed.");
            k += 17 + n;
        }
    }

    void lireCadre(const unsigned char* s, std::size_t taille, bool progressif) {
        if (!composantes.empty()) invalide(fichier_, "it holds more than one frame header.");
        if (taille < 6 || taille < 6 + 3 * (std::size_t)s[5])
            invalide(fichier_, "the frame header is malformed.");
        entete.precision = s[0];
        entete.hauteur = s[1] << 8 | s[2];
        entete.largeur = s[3] << 8 | s[4];
        entete.canaux = s[5];
        entete.progressif = progressif;
        if (entete.largeur == 0 || entete.hauteur == 0)
            invalide(fichier_, "the image size is not valid.");
        if (entete.canaux != 1 && entete.canaux != 3 && entete.canaux != 4)
            invalide(fichier_, "it has " + std::to_string(entete.canaux) +
                                   " color components; 1, 3 or 4 are supported.");
        std::vector<ComposanteLue> lues((std::size_t)entete.canaux);
        for (int c = 0; c < entete.canaux; ++c) {
            ComposanteLue& k = lues[(std::size_t)c];
            k.id = s[6 + 3 * c];
            k.h = s[7 + 3 * c] >> 4;
            k.v = s[7 + 3 * c] & 15;
            k.quant = s[8 + 3 * c];
            if (k.h < 1 || k.h > 4 || k.v < 1 || k.v > 4 || k.quant > 3)
                invalide(fichier_, "the frame header is malformed.");
            hMax_ = std::max(hMax_, k.h);
            vMax_ = std::max(vMax_, k.v);
        }
        // Le code le plus court donne un bit par bloc et par composante : un
        // octet ne porte pas plus de quelques centaines de pixels. Une image
        // immense dans un fichier minuscule est un en-tête abîmé, et ses
        // coefficients prendraient toute la mémoire.
        const std::size_t pixels = (std::size_t)entete.largeur * (std::size_t)entete.hauteur;
        if (pixels > (std::size_t)1 << 26 && pixels / 2048 > n_)
            invalide(fichier_, "the file is far too short for the image size it declares.");
        mcuL_ = (entete.largeur + 8 * hMax_ - 1) / (8 * hMax_);
        mcuH_ = (entete.hauteur + 8 * vMax_ - 1) / (8 * vMax_);
        for (ComposanteLue& k : lues) {
            k.largeur = (entete.largeur * k.h + hMax_ - 1) / hMax_;
            k.hauteur = (entete.hauteur * k.v + vMax_ - 1) / vMax_;
            k.blocsL = (k.largeur + 7) / 8;
            k.blocsH = (k.hauteur + 7) / 8;
            k.rangeeL = mcuL_ * k.h;
            k.rangeeH = mcuH_ * k.v;
        }
        composantes = std::move(lues);
    }

    void lireJfif(const unsigned char* s, std::size_t taille) {
        if (taille < 12 || !std::equal(s, s + 5, "JFIF")) return;
        jfif_ = true;
        entete.uniteResolution = s[7];
        entete.resolutionX = s[8] << 8 | s[9];
        entete.resolutionY = s[10] << 8 | s[11];
    }

    // Exif : un petit fichier TIFF, dont on ne cherche que l'orientation.
    void lireExif(const unsigned char* s, std::size_t taille) {
        if (taille < 14 || !std::equal(s, s + 4, "Exif")) return;
        const unsigned char* t = s + 6;
        const std::size_t n = taille - 6;
        const bool petit = t[0] == 'I';
        auto deux = [&](std::size_t k) {
            return petit ? t[k + 1] << 8 | t[k] : t[k] << 8 | t[k + 1];
        };
        auto quatre = [&](std::size_t k) {
            return petit ? (std::size_t)deux(k + 2) << 16 | (std::size_t)deux(k)
                         : (std::size_t)deux(k) << 16 | (std::size_t)deux(k + 2);
        };
        const std::size_t repertoire = quatre(4);
        if (repertoire > n || repertoire + 2 > n) return;
        const int entrees = deux(repertoire);
        for (int k = 0; k < entrees; ++k) {
            const std::size_t e = repertoire + 2 + 12 * (std::size_t)k;
            if (e + 12 > n) return;
            if (deux(e) != 0x0112 || deux(e + 2) != 3) continue;
            const int o = deux(e + 8);
            if (o >= 1 && o <= 8) entete.orientation = o;
        }
    }

    // --- les bits d'un balayage ---

    // Un FF suivi de 00 est un octet de données ; suivi d'autre chose, un
    // marqueur, où les données s'arrêtent : des zéros les prolongent.
    void remplir() {
        while (nBits_ <= 24) {
            unsigned o = 0;
            if (!fini_ && q_ < n_) {
                o = d_[q_];
                if (o == 0xFF) {
                    std::size_t r = q_ + 1;
                    while (r < n_ && d_[r] == 0xFF) ++r;   // octets de remplissage
                    if (r < n_ && d_[r] == 0x00) {
                        q_ = r + 1;
                    } else {
                        fini_ = true;
                        o = 0;
                    }
                } else {
                    ++q_;
                }
            } else {
                fini_ = true;
            }
            if (fini_) ajoutes_ += 8;
            bits_ = bits_ << 8 | o;
            nBits_ += 8;
        }
    }
    int lireBits(int n) {
        if (n == 0) return 0;
        if (nBits_ < n) remplir();
        nBits_ -= n;
        return (int)(bits_ >> nBits_ & ((1u << n) - 1));
    }
    int lireSymbole(const TableHuffman& t) {
        if (nBits_ < 16) remplir();
        const std::uint16_t r = t.rapide[bits_ >> (nBits_ - 8) & 0xFF];
        if (r) {
            nBits_ -= r >> 8;
            return r & 0xFF;
        }
        int code = (int)(bits_ >> (nBits_ - 8) & 0xFF);
        for (int l = 9; l <= 16; ++l) {
            code = code << 1 | (int)(bits_ >> (nBits_ - l) & 1);
            if (t.maxCode[(std::size_t)l] >= 0 && code <= t.maxCode[(std::size_t)l]) {
                const int rang = code + t.decalage[(std::size_t)l];
                nBits_ -= l;
                if (rang < 0 || rang >= (int)t.symboles.size()) return 0;
                return t.symboles[(std::size_t)rang];
            }
        }
        // Un code qui n'existe pas : des données abîmées. L'IJG prévient et
        // continue avec un zéro.
        nBits_ -= 16;
        abime_ = true;
        return 0;
    }
    // La valeur signée de N bits : un premier bit nul dit un négatif.
    static int etendre(int v, int n) { return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
    int lireDifference(const TableHuffman& t) {
        const int n = std::min(lireSymbole(t), 15);
        return etendre(lireBits(n), n);
    }
    // Les données du balayage sont-elles épuisées ?
    bool epuise() const { return fini_ && nBits_ <= ajoutes_ - 8; }

    void lireBalayage(const unsigned char* s, std::size_t taille);
    void blocSequentiel(ComposanteLue& c, std::int16_t* b);
    void blocProgressif(ComposanteLue& c, std::int16_t* b);

    const unsigned char* d_;
    std::size_t n_, p_ = 0;
    std::string fichier_;
    std::array<std::array<int, 64>, 4> quant_{};
    std::array<bool, 4> quantDefinie_{};
    TableHuffman huffman_[2][4];
    int reprise_ = 0;
    int hMax_ = 1, vMax_ = 1, mcuL_ = 0, mcuH_ = 0;
    int adobe_ = -1;
    bool jfif_ = false;
    // le balayage en cours
    std::size_t q_ = 0;
    std::uint64_t bits_ = 0;
    int nBits_ = 0;
    long long ajoutes_ = 0;
    bool fini_ = false, abime_ = false;
    int ss_ = 0, se_ = 63, ah_ = 0, al_ = 0;
    int finBande_ = 0;   // les blocs restants d'une « fin de bande »
};

void Lecteur::blocSequentiel(ComposanteLue& c, std::int16_t* b) {
    c.predit += lireDifference(huffman_[0][c.dc]);
    b[0] = (std::int16_t)c.predit;
    const TableHuffman& ac = huffman_[1][c.ac];
    for (int k = 1; k < 64; ++k) {
        const int rs = lireSymbole(ac);
        const int n = rs & 15, zeros = rs >> 4;
        if (n == 0) {
            if (zeros != 15) break;
            k += 15;
            continue;
        }
        k += zeros;
        const int v = etendre(lireBits(n), n);
        if (k > 63) break;
        b[kZigzag[k]] = (std::int16_t)v;
    }
}

// Un balayage progressif donne une bande de coefficients (SS à SE), ses
// bits de poids fort d'abord (AH nul), puis un bit de plus à la fois.
void Lecteur::blocProgressif(ComposanteLue& c, std::int16_t* b) {
    if (ss_ == 0) {
        if (ah_ == 0) {
            c.predit += lireDifference(huffman_[0][c.dc]);
            b[0] = (std::int16_t)(c.predit * (1 << al_));
        } else if (lireBits(1)) {
            b[0] = (std::int16_t)(b[0] | 1 << al_);
        }
        return;
    }
    const TableHuffman& ac = huffman_[1][c.ac];
    if (ah_ == 0) {
        if (finBande_ > 0) {
            --finBande_;
            return;
        }
        for (int k = ss_; k <= se_; ++k) {
            const int rs = lireSymbole(ac);
            const int n = rs & 15, zeros = rs >> 4;
            if (n == 0) {
                if (zeros != 15) {
                    finBande_ = (1 << zeros) - 1 + lireBits(zeros);
                    break;
                }
                k += 15;
                continue;
            }
            k += zeros;
            const int v = etendre(lireBits(n), n);
            if (k > 63) break;
            b[kZigzag[k]] = (std::int16_t)(v * (1 << al_));
        }
        return;
    }
    // Le raffinement : chaque coefficient déjà connu reçoit un bit, au
    // passage ; un nouveau vaut plus ou moins un, au bit AL.
    const int un = 1 << al_;
    auto corriger = [&](std::int16_t& v) {
        if (lireBits(1) && (std::abs((int)v) & un) == 0) v = (std::int16_t)(v + (v > 0 ? un : -un));
    };
    int k = ss_;
    if (finBande_ == 0) {
        for (; k <= se_; ++k) {
            const int rs = lireSymbole(ac);
            int zeros = rs >> 4, nouveau = 0;
            if ((rs & 15) != 0) {
                nouveau = lireBits(1) ? un : -un;
            } else if (zeros != 15) {
                finBande_ = (1 << zeros) + lireBits(zeros);
                break;
            }
            for (; k <= se_; ++k) {
                std::int16_t& v = b[kZigzag[k]];
                if (v != 0) {
                    corriger(v);
                } else {
                    if (zeros == 0) {
                        if (nouveau) v = (std::int16_t)nouveau;
                        break;
                    }
                    --zeros;
                }
            }
        }
    }
    if (finBande_ > 0) {
        for (; k <= se_; ++k) {
            std::int16_t& v = b[kZigzag[k]];
            if (v != 0) corriger(v);
        }
        --finBande_;
    }
}

void Lecteur::lireBalayage(const unsigned char* s, std::size_t taille) {
    const int n = taille ? s[0] : 0;
    if (n < 1 || n > 4 || taille < 4 + 2 * (std::size_t)n)
        invalide(fichier_, "a scan header is malformed.");
    std::vector<ComposanteLue*> ici;
    int blocsMcu = 0;
    for (int k = 0; k < n; ++k) {
        ComposanteLue* trouvee = nullptr;
        for (ComposanteLue& c : composantes)
            if (c.id == s[1 + 2 * k] && std::find(ici.begin(), ici.end(), &c) == ici.end()) {
                trouvee = &c;
                break;
            }
        if (!trouvee) invalide(fichier_, "a scan names a component that does not exist.");
        trouvee->dc = s[2 + 2 * k] >> 4;
        trouvee->ac = s[2 + 2 * k] & 15;
        if (trouvee->dc > 3 || trouvee->ac > 3)
            invalide(fichier_, "a scan header is malformed.");
        blocsMcu += trouvee->h * trouvee->v;
        ici.push_back(trouvee);
    }
    if (n > 1 && blocsMcu > 10) invalide(fichier_, "a scan header is malformed.");
    ss_ = s[1 + 2 * n];
    se_ = s[2 + 2 * n];
    ah_ = s[3 + 2 * n] >> 4;
    al_ = s[3 + 2 * n] & 15;
    if (entete.progressif) {
        if (ss_ > se_ || se_ > 63 || al_ > 13 || (ss_ == 0 && se_ != 0) || (ss_ > 0 && n != 1))
            invalide(fichier_, "a progressive scan header is malformed.");
    } else {
        ss_ = 0;
        se_ = 63;
        ah_ = al_ = 0;
    }
    for (ComposanteLue* c : ici) {
        if (c->coefficients.empty()) {
            try {
                c->coefficients.assign((std::size_t)c->rangeeL * (std::size_t)c->rangeeH * 64, 0);
            } catch (const std::bad_alloc&) {
                erreur("MATLAB:nomem", "Out of memory.");
            }
        }
        // Une table peut être redéfinie d'un balayage à l'autre : celle
        // d'une composante est la première qu'elle rencontre.
        if (!c->tablePrise) {
            if (!quantDefinie_[(std::size_t)c->quant])
                invalide(fichier_, "a quantization table is missing.");
            c->table = quant_[(std::size_t)c->quant];
            c->tablePrise = true;
        }
    }
    q_ = p_;
    auto repartir = [&] {
        bits_ = 0;
        nBits_ = 0;
        ajoutes_ = 0;
        fini_ = false;
        finBande_ = 0;
        for (ComposanteLue* c : ici) c->predit = 0;
    };
    repartir();
    // Une composante seule se parcourt bloc par bloc ; plusieurs, par
    // unités (MCU) qui portent les blocs de chacune.
    const bool seule = n == 1;
    const int colonnes = seule ? ici[0]->blocsL : mcuL_;
    const int lignes = seule ? ici[0]->blocsH : mcuH_;
    long long avantReprise = reprise_;
    int attendu = 0;
    bool arrete = false;
    for (int y = 0; y < lignes && !arrete; ++y)
        for (int x = 0; x < colonnes; ++x) {
            if (reprise_ > 0 && avantReprise == 0) {
                // Le marqueur de reprise RSTn : tout repart de zéro. S'il en
                // manque, on suit celui qu'on trouve, sans sauter les autres
                // marqueurs.
                std::size_t r = q_;
                while (r + 1 < n_ && !(d_[r] == 0xFF && d_[r + 1] != 0 && d_[r + 1] != 0xFF)) ++r;
                if (r + 1 < n_ && d_[r + 1] >= 0xD0 && d_[r + 1] <= 0xD7) {
                    if ((d_[r + 1] & 7) != attendu) abime_ = true;
                    q_ = r + 2;
                    attendu = (attendu + 1) & 7;
                    repartir();
                }
                avantReprise = reprise_;
            }
            if (epuise() && finBande_ == 0) {   // plus rien à lire
                tronque = true;
                arrete = true;
                break;
            }
            if (seule) {
                ComposanteLue& c = *ici[0];
                if (entete.progressif) blocProgressif(c, c.bloc(x, y));
                else blocSequentiel(c, c.bloc(x, y));
            } else {
                for (ComposanteLue* c : ici)
                    for (int j = 0; j < c->v; ++j)
                        for (int i = 0; i < c->h; ++i) {
                            std::int16_t* b = c->bloc(x * c->h + i, y * c->v + j);
                            if (entete.progressif) blocProgressif(*c, b);
                            else blocSequentiel(*c, b);
                        }
            }
            --avantReprise;
        }
    p_ = q_;   // le marqueur suivant
}

// Les échantillons d'une composante, de sa taille à elle.
std::vector<unsigned char> reconstruire(ComposanteLue& c) {
    const Cosinus& t = cosinus();
    std::vector<unsigned char> plan((std::size_t)c.largeur * (std::size_t)c.hauteur, 128);
    if (c.coefficients.empty()) return plan;
    for (int by = 0; by < c.blocsH; ++by)
        for (int bx = 0; bx < c.blocsL; ++bx) {
            const std::int16_t* b = c.bloc(bx, by);
            float milieu[8][8], bloc[8][8];
            // D'abord selon les colonnes, puis selon les lignes ; une
            // fréquence nulle partout ne coûte rien.
            for (int u = 0; u < 8; ++u) {
                for (int y = 0; y < 8; ++y) milieu[y][u] = 0;
                for (int v = 0; v < 8; ++v) {
                    if (b[v * 8 + u] == 0) continue;
                    const float f = (float)b[v * 8 + u] * (float)c.table[(std::size_t)(v * 8 + u)];
                    for (int y = 0; y < 8; ++y) milieu[y][u] += f * t.m[v][y];
                }
            }
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 8; ++x) {
                    float s = 0;
                    for (int u = 0; u < 8; ++u) s += milieu[y][u] * t.m[u][x];
                    bloc[y][x] = s;
                }
            const int yFin = std::min(8, c.hauteur - by * 8), xFin = std::min(8, c.largeur - bx * 8);
            for (int y = 0; y < yFin; ++y)
                for (int x = 0; x < xFin; ++x) {
                    const float s = std::min(1e6f, std::max(-1e6f, bloc[y][x]));
                    plan[(std::size_t)(by * 8 + y) * (std::size_t)c.largeur +
                         (std::size_t)(bx * 8 + x)] = borner((int)std::lround(s) + 128);
                }
        }
    c.coefficients = std::vector<std::int16_t>();
    return plan;
}

// Agrandir PLAN (LP × HP) à L × H, FX fois en largeur et FY en hauteur. Le
// double suit le filtre triangulaire de l'IJG, dont les arrondis alternent ;
// les autres rapports répètent l'échantillon.
std::vector<unsigned char> agrandir(const std::vector<unsigned char>& plan, int lp, int hp, int L,
                                    int H, int hMax, int h, int vMax, int v) {
    const bool doubleX = hMax == 2 * h && lp > 2, doubleY = vMax == 2 * v;
    if (h == hMax && v == vMax) return plan;
    std::vector<unsigned char> r((std::size_t)L * (std::size_t)H);
    const bool doux = (doubleX && (doubleY || v == vMax)) || (h == hMax && doubleY);
    std::vector<int> somme((std::size_t)lp);
    for (int y = 0; y < H; ++y) {
        unsigned char* sortie = &r[(std::size_t)y * (std::size_t)L];
        const int yp = std::min(hp - 1, y * v / vMax);
        const unsigned char* pres = &plan[(std::size_t)yp * (std::size_t)lp];
        if (!doux) {
            for (int x = 0; x < L; ++x) sortie[x] = pres[std::min(lp - 1, x * h / hMax)];
            continue;
        }
        if (!doubleY) {
            for (int x = 0; x < L; ++x) {
                const int xp = x / 2, autre = x % 2 ? xp + 1 : xp - 1;
                if (autre < 0 || autre >= lp) sortie[x] = pres[xp];
                else sortie[x] = (unsigned char)((3 * pres[xp] + pres[autre] + 1 + x % 2) >> 2);
            }
            continue;
        }
        const int yAutre = std::min(hp - 1, std::max(0, y % 2 ? yp + 1 : yp - 1));
        const unsigned char* loin = &plan[(std::size_t)yAutre * (std::size_t)lp];
        if (!doubleX) {
            for (int x = 0; x < L; ++x)
                sortie[x] = (unsigned char)((3 * pres[x] + loin[x] + 1 + y % 2) >> 2);
            continue;
        }
        for (int x = 0; x < lp; ++x) somme[(std::size_t)x] = 3 * pres[x] + loin[x];
        for (int x = 0; x < L; ++x) {
            const int xp = x / 2, autre = x % 2 ? xp + 1 : xp - 1;
            const int ici = somme[(std::size_t)xp];
            const int cote = autre < 0 || autre >= lp ? ici : somme[(std::size_t)autre];
            sortie[x] = (unsigned char)((3 * ici + cote + 8 - x % 2) >> 4);
        }
    }
    return r;
}

ImageOctets Lecteur::image() {
    ImageOctets im;
    im.largeur = entete.largeur;
    im.hauteur = entete.hauteur;
    im.canaux = entete.canaux;
    const std::size_t pixels = (std::size_t)im.largeur * (std::size_t)im.hauteur;
    const std::size_t n = (std::size_t)im.canaux;
    im.octets.resize(pixels * n);
    for (std::size_t c = 0; c < n; ++c) {
        ComposanteLue& k = composantes[c];
        std::vector<unsigned char> plan = reconstruire(k);
        plan = agrandir(plan, k.largeur, k.hauteur, im.largeur, im.hauteur, hMax_, k.h, vMax_, k.v);
        for (std::size_t p = 0; p < pixels; ++p) im.octets[p * n + c] = plan[p];
    }
    // Luminance et chrominances, sauf si le fichier dit le contraire : le
    // segment d'Adobe d'abord, puis JFIF, puis le nom des composantes.
    bool ycc = false;
    if (im.canaux == 3) {
        if (jfif_) ycc = true;
        else if (adobe_ >= 0) ycc = adobe_ != 0;
        else ycc = !(composantes[0].id == 'R' && composantes[1].id == 'G' &&
                     composantes[2].id == 'B');
    } else if (im.canaux == 4) {
        ycc = adobe_ == 2;
    }
    if (ycc)
        for (std::size_t p = 0; p < pixels; ++p) {
            unsigned char* o = &im.octets[p * n];
            const int y = o[0], cb = o[1] - 128, cr = o[2] - 128;
            // 1,402 ; 0,344136 ; 0,714136 ; 1,772 : en 65536es, arrondis
            const int r = y + ((91881 * cr + 32768) >> 16);
            const int v = y + ((-22554 * cb - 46802 * cr + 32768) >> 16);
            const int b = y + ((116130 * cb + 32768) >> 16);
            o[0] = borner(r);
            o[1] = borner(v);
            o[2] = borner(b);
            if (im.canaux == 4)   // YCCK : ce sont les compléments
                for (int c = 0; c < 3; ++c) o[c] = (unsigned char)(255 - o[c]);
        }
    return im;
}

// --- écriture ---------------------------------------------------------------

struct CodesHuffman {
    std::array<std::uint16_t, 256> code{};
    std::array<unsigned char, 256> longueur{};
    explicit CodesHuffman(const DefinitionHuffman& h) {
        int c = 0;
        std::size_t rang = 0;
        for (int l = 1; l <= 16; ++l) {
            for (int k = 0; k < h.nombres[(std::size_t)l - 1]; ++k) {
                code[h.symboles[rang]] = (std::uint16_t)c++;
                longueur[h.symboles[rang++]] = (unsigned char)l;
            }
            c <<= 1;
        }
    }
};

class Ecrivain {
public:
    std::string sortie;
    void octet(int o) { sortie.push_back((char)o); }
    void mot(int v) {
        octet(v >> 8 & 255);
        octet(v & 255);
    }
    void bits(unsigned v, int n) {
        reserve_ = reserve_ << n | (v & ((1u << n) - 1));
        nReserve_ += n;
        while (nReserve_ >= 8) {
            nReserve_ -= 8;
            const int o = (int)(reserve_ >> nReserve_ & 255);
            octet(o);
            if (o == 255) octet(0);
        }
    }
    void finir() {   // le dernier octet se complète de uns
        if (nReserve_ > 0) bits(0x7F, 8 - nReserve_);
    }

    // Un carré d'échantillons déjà ramenés autour de zéro.
    void bloc(const float (&e)[8][8], const std::array<int, 64>& quant, int& predit,
              const CodesHuffman& dc, const CodesHuffman& ac) {
        const Cosinus& t = cosinus();
        float milieu[8][8];
        for (int y = 0; y < 8; ++y)
            for (int u = 0; u < 8; ++u) {
                float s = 0;
                for (int x = 0; x < 8; ++x) s += e[y][x] * t.m[u][x];
                milieu[y][u] = s;
            }
        int z[64];
        for (int k = 0; k < 64; ++k) {
            const int v = kZigzag[k] / 8, u = kZigzag[k] % 8;
            float s = 0;
            for (int y = 0; y < 8; ++y) s += milieu[y][u] * t.m[v][y];
            // Un coefficient d'un carré uni, nul en théorie, garde un résidu
            // d'arrondi : loin d'une demi-unité, il s'annule ici.
            z[k] = (int)std::lround(s / (float)quant[(std::size_t)kZigzag[k]]);
            const int maxi = k == 0 ? 2047 : 1023;   // ce que codent 11 et 10 bits
            z[k] = std::max(-maxi, std::min(maxi, z[k]));
        }
        coder(z[0] - predit, 0, dc);
        predit = z[0];
        int zeros = 0;
        for (int k = 1; k < 64; ++k) {
            if (z[k] == 0) {
                ++zeros;
                continue;
            }
            for (; zeros > 15; zeros -= 16) bits(ac.code[0xF0], ac.longueur[0xF0]);
            coder(z[k], zeros, ac);
            zeros = 0;
        }
        if (zeros > 0) bits(ac.code[0], ac.longueur[0]);
    }

private:
    void coder(int v, int zeros, const CodesHuffman& t) {
        int n = 0;
        for (int a = std::abs(v); a; a >>= 1) ++n;
        const std::size_t symbole = (std::size_t)(zeros << 4 | n);
        bits(t.code[symbole], t.longueur[symbole]);
        if (n) bits((unsigned)(v < 0 ? v - 1 : v), n);
    }
    std::uint64_t reserve_ = 0;
    int nReserve_ = 0;
};

std::array<int, 64> quantifier(const int (&base)[64], int qualite) {
    const int q = std::max(1, std::min(100, qualite));
    const int echelle = q < 50 ? 5000 / q : 200 - 2 * q;
    std::array<int, 64> r{};
    for (std::size_t k = 0; k < 64; ++k)
        r[k] = std::max(1, std::min(255, (base[k] * echelle + 50) / 100));
    return r;
}

}  // namespace

EnteteJpeg enteteJPEG(const std::string& donnees, const std::string& fichier) {
    Lecteur l(donnees, fichier);
    l.parcourir(true);
    return l.entete;
}

ImageOctets decoderJPEG(const std::string& donnees, const std::string& fichier, bool* tronque) {
    Lecteur l(donnees, fichier);
    l.parcourir(false);
    if (tronque) *tronque = l.tronque;
    try {
        return l.image();
    } catch (const std::bad_alloc&) {
        erreur("MATLAB:nomem", "Out of memory.");
    }
}

std::string encoderJPEG(const ImageOctets& image, int qualite,
                        const std::vector<std::string>& commentaires, int resolution) {
    const int L = image.largeur, H = image.hauteur, n = image.canaux;
    if (L < 1 || H < 1 || (n != 1 && n != 3))
        erreur("MATLAB:imagesci:writejpg:wrongImageDimensions",
               "The image must be M-by-N (grayscale) or M-by-N-by-3 (truecolor).");
    if (L > 65500 || H > 65500)
        erreur("MATLAB:imagesci:writejpg:imageTooLarge",
               "A JPEG image has at most 65500 rows and 65500 columns.");
    Ecrivain e;
    const std::array<int, 64> quant[2] = {quantifier(kQuantLuminance, qualite),
                                          quantifier(kQuantChrominance, qualite)};
    const int tables = n == 3 ? 2 : 1;
    e.mot(0xFFD8);
    e.mot(0xFFE0);
    e.mot(16);
    e.sortie.append("JFIF\0\x01\x01", 7);
    const int points = std::max(0, std::min(65535, resolution));
    e.octet(points ? 1 : 0);
    e.mot(points ? points : 1);
    e.mot(points ? points : 1);
    e.mot(0);   // sans vignette
    for (const std::string& c : commentaires) {
        const std::size_t taille = std::min<std::size_t>(c.size(), 65533);
        e.mot(0xFFFE);
        e.mot((int)taille + 2);
        e.sortie.append(c, 0, taille);
    }
    for (int t = 0; t < tables; ++t) {
        e.mot(0xFFDB);
        e.mot(67);
        e.octet(t);
        for (int k : kZigzag) e.octet(quant[t][(std::size_t)k]);
    }
    e.mot(0xFFC0);
    e.mot(8 + 3 * n);
    e.octet(8);
    e.mot(H);
    e.mot(L);
    e.octet(n);
    for (int c = 0; c < n; ++c) {
        e.octet(c + 1);
        e.octet(c == 0 && n == 3 ? 0x22 : 0x11);
        e.octet(c > 0 ? 1 : 0);
    }
    for (int t = 0; t < tables; ++t)
        for (int a = 0; a < 2; ++a) {
            const DefinitionHuffman& h = huffmanStandard(a == 1, t == 1);
            e.mot(0xFFC4);
            e.mot(19 + (int)h.symboles.size());
            e.octet(a << 4 | t);
            for (unsigned char o : h.nombres) e.octet(o);
            for (unsigned char o : h.symboles) e.octet(o);
        }
    e.mot(0xFFDA);
    e.mot(6 + 2 * n);
    e.octet(n);
    for (int c = 0; c < n; ++c) {
        e.octet(c + 1);
        e.octet(c > 0 ? 0x11 : 0x00);
    }
    e.octet(0);
    e.octet(63);
    e.octet(0);

    static const CodesHuffman codes[2][2] = {
        {CodesHuffman(huffmanStandard(false, false)), CodesHuffman(huffmanStandard(true, false))},
        {CodesHuffman(huffmanStandard(false, true)), CodesHuffman(huffmanStandard(true, true))}};
    int predit[3] = {0, 0, 0};
    float carre[8][8];
    // Hors de l'image, la dernière ligne et la dernière colonne se répètent.
    auto pixel = [&](int x, int y) {
        return &image.octets[((std::size_t)std::min(y, H - 1) * (std::size_t)L +
                              (std::size_t)std::min(x, L - 1)) * (std::size_t)n];
    };
    if (n == 1) {
        for (int by = 0; by < H; by += 8)
            for (int bx = 0; bx < L; bx += 8) {
                for (int y = 0; y < 8; ++y)
                    for (int x = 0; x < 8; ++x)
                        carre[y][x] = (float)(*pixel(bx + x, by + y) - 128);
                e.bloc(carre, quant[0], predit[0], codes[0][0], codes[0][1]);
            }
    } else {
        int ycc[3][16][16];
        for (int by = 0; by < H; by += 16)
            for (int bx = 0; bx < L; bx += 16) {
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const unsigned char* p = pixel(bx + x, by + y);
                        const int r = p[0], v = p[1], b = p[2];
                        // JFIF, en 65536es
                        ycc[0][y][x] = (19595 * r + 38470 * v + 7471 * b + 32768) >> 16;
                        ycc[1][y][x] =
                            (-11059 * r - 21709 * v + 32768 * b + (128 << 16) + 32767) >> 16;
                        ycc[2][y][x] =
                            (32768 * r - 27439 * v - 5329 * b + (128 << 16) + 32767) >> 16;
                    }
                for (int q = 0; q < 4; ++q) {
                    for (int y = 0; y < 8; ++y)
                        for (int x = 0; x < 8; ++x)
                            carre[y][x] =
                                (float)(ycc[0][(q / 2) * 8 + y][(q % 2) * 8 + x] - 128);
                    e.bloc(carre, quant[0], predit[0], codes[0][0], codes[0][1]);
                }
                for (int c = 1; c < 3; ++c) {
                    for (int y = 0; y < 8; ++y)
                        for (int x = 0; x < 8; ++x) {
                            // la moyenne de quatre, dont l'arrondi alterne
                            const int s = ycc[c][2 * y][2 * x] + ycc[c][2 * y][2 * x + 1] +
                                          ycc[c][2 * y + 1][2 * x] + ycc[c][2 * y + 1][2 * x + 1];
                            carre[y][x] = (float)(((s + 1 + x % 2) >> 2) - 128);
                        }
                    e.bloc(carre, quant[1], predit[c], codes[1][0], codes[1][1]);
                }
            }
    }
    e.finir();
    e.mot(0xFFD9);
    return e.sortie;
}

}  // namespace matlibre
