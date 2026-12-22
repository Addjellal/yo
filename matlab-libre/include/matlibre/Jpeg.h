// Jpeg.h — le format JPEG (ITU-T T.81), en lecture et en écriture, sans
// bibliothèque : IMREAD, IMWRITE, PRINT et les vidéos « Motion JPEG ».
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace matlibre {

// Des échantillons de 8 bits, pixel par pixel, ligne par ligne depuis le
// haut : gris (un canal), RVB (trois) ou CMJN (quatre).
struct ImageOctets {
    int largeur = 0, hauteur = 0, canaux = 0;
    std::vector<unsigned char> octets;
};

// Ce que dit l'en-tête d'un fichier, sans décoder ses pixels.
struct EnteteJpeg {
    int largeur = 0, hauteur = 0, canaux = 0;
    int precision = 8;           // bits par échantillon
    bool progressif = false;
    int orientation = 1;         // l'étiquette Exif, 1 si elle manque
    double resolutionX = 0, resolutionY = 0;   // 0 : le fichier n'en dit rien
    int uniteResolution = 0;     // 1 : par pouce, 2 : par centimètre
    std::vector<std::string> commentaires;
};

// Les deux lèvent une ErreurMatlab : « Unable to read the JPEG file ... ».
EnteteJpeg enteteJPEG(const std::string& donnees, const std::string& fichier);
// TRONQUE dit que les données s'arrêtent avant la fin de l'image : ce qui
// manque est gris, comme le rend libjpeg.
ImageOctets decoderJPEG(const std::string& donnees, const std::string& fichier,
                        bool* tronque = nullptr);

// Un ou trois canaux. QUALITE va de 0 à 100, sur l'échelle de la
// bibliothèque de l'IJG ; la couleur est sous-échantillonnée deux fois
// dans chaque sens, comme elle le fait. RESOLUTION, en points par pouce,
// va dans l'en-tête JFIF si elle n'est pas nulle.
std::string encoderJPEG(const ImageOctets& image, int qualite,
                        const std::vector<std::string>& commentaires = {},
                        int resolution = 0);

}  // namespace matlibre
