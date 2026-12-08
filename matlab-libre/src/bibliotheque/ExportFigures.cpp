// ExportFigures.cpp — écrire une figure dans un fichier : print, saveas,
// exportgraphics.
//
// Deux formats : le SVG, vectoriel, que la toile SVG écrit, et le PNG, que
// la toile tramée (ToileImage.cpp) peint sans Qt — la console seule sait
// donc le faire. Les autres formats de MATLAB (JPEG, TIFF, PDF, EPS…) sont
// refusés par une erreur, plutôt qu'écrits dans un autre format sous leur
// nom.
//
// Tailles, d'après la documentation de MathWorks (pages print, saveas,
// exportgraphics et Figure Properties) : une figure enregistrée a la taille
// qu'elle a à l'écran (PaperPositionMode 'auto', le défaut depuis R2016a),
// un pixel d'écran valant 1/96 de pouce ; saveas trame à 150 points par
// pouce, exportgraphics aussi (Resolution, 150 par défaut), print à la
// résolution de « -r » (« -r0 » : celle de l'écran). La page de print ne
// dit pas sa résolution par défaut : MatLibre prend celle de saveas, 150
// (hors-fonctions.md).
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <new>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

// La résolution d'un écran pour MATLAB : un pixel vaut 1/96 de pouce.
constexpr double kPointsEcran = 96;
// Celle de saveas et d'exportgraphics.
constexpr double kPointsDefaut = 150;
// Au-delà, l'image tramée ne tiendrait plus raisonnablement en mémoire :
// la toile garde trois float par pixel, -RGBImage trois double de plus
// (30 millions de pixels : 360 Mo, puis 720 Mo). Une figure de 800 × 600
// passe jusqu'à 900 points par pouce.
constexpr double kPixelsMax = 30e6;
// La plus grande marge d'exportgraphics, en pixels : bien au-delà de tout
// usage, et loin de faire déborder la taille de l'image rognée.
constexpr double kMargeMax = 10000;

std::string enMinuscules(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

bool estTexte(const Valeur& v) { return v.estTexte() || v.estChaine(); }

std::string extensionDe(const std::string& nom) {
    auto point = nom.find_last_of('.');
    auto barre = nom.find_last_of("/\\");
    if (point == std::string::npos) return "";
    if (barre != std::string::npos && point < barre) return "";
    return enMinuscules(nom.substr(point + 1));
}

// Ce qu'écrit un format : « svg » ou « png », vide s'il n'est pas géré.
std::string formatGere(const std::string& format) {
    if (format == "svg") return "svg";
    if (format == "png") return "png";
    return "";
}

// La figure que désigne une poignée : son numéro, l'objet figure, ou
// n'importe quel objet graphique (sa figure). AXE reçoit l'identifiant de
// l'axe quand c'est un axe.
std::shared_ptr<Figure> figureDesignee(Interpreteur& it, const Valeur& v, const char* fonction,
                                       int* axe = nullptr) {
    int numero = -1;
    if (v.estNumerique() && v.estScalaire() && v.re[0] == std::floor(v.re[0]) && v.re[0] > 0 &&
        v.re[0] <= 2147483647.0) {
        numero = (int)v.re[0];
    } else if (v.classe == Classe::Objet && v.estScalaire() && v.aChamp("NumeroFigure")) {
        numero = (int)v.champ("NumeroFigure", 0).scal();
        if (axe && v.nomObjet == "matlab.graphics.axis.Axes")
            *axe = (int)v.champ("NumeroAxe", 0).scal();
    }
    auto trouve = it.figures.find(numero);
    if (numero < 0 || trouve == it.figures.end() || !trouve->second)
        erreur("MATLAB:class:InvalidHandle",
               std::string("Invalid or deleted object: ") + fonction +
                   " needs a figure or a graphics object.");
    return trouve->second;
}

ImageRVB tramer(const Figure& figure, double points) {
    const double echelle = points / kPointsEcran;
    // Chaque côté compte au moins un pixel, comme dans tramerFigure : une
    // hauteur nulle ne doit pas faire passer une largeur démesurée.
    const double pixels = std::max(1.0, figure.largeur * echelle) *
                          std::max(1.0, figure.hauteur * echelle);
    if (!(pixels <= kPixelsMax))
        erreur("MatLibre:print:ImageTropGrande",
               "The image at " + formater("%g", points) + " DPI would have " +
                   formater("%.0f", pixels) + " pixels; MatLibre writes at most " +
                   formater("%.0f", kPixelsMax) + ". Use a lower resolution.");
    try {
        return tramerFigure(figure, echelle);
    } catch (const std::bad_alloc&) {
        erreur("MATLAB:nomem", "Out of memory.");
    }
}

void ecrireFichier(const std::string& fichier, const std::string& contenu,
                   const char* fonction) {
    std::ofstream f(fichier, std::ios::binary);
    if (f) f.write(contenu.data(), (std::streamsize)contenu.size());
    if (!f)
        erreur(std::string("MATLAB:") + fonction + ":CannotOpen",
               "Unable to write '" + fichier + "'.");
}

void ecrireFigure(const Figure& figure, const std::string& fichier, const std::string& format,
                  double points, const char* fonction) {
    if (format == "png") ecrireFichier(fichier, encoderPNG(tramer(figure, points)), fonction);
    else ecrireFichier(fichier, rendreSVG(figure), fonction);
}

void refuserFormat(const std::string& format, const char* fonction) {
    erreur(std::string("MATLAB:") + fonction + ":UnsupportedFormat",
           "MatLibre saves figures as PNG or SVG; the '" + format +
               "' format is not supported. Give a file name ending in .png or .svg.");
}

// L'image tramée en tableau uint8 M×N×3, comme « print('-RGBImage') ».
Valeur imageEnValeur(const ImageRVB& im) {
    Valeur v = Valeur::matriceDims({im.hauteur, im.largeur, 3});
    v.classe = Classe::UInt8;
    const std::size_t plan = (std::size_t)im.hauteur * (std::size_t)im.largeur;
    for (int y = 0; y < im.hauteur; ++y)
        for (int x = 0; x < im.largeur; ++x)
            for (int c = 0; c < 3; ++c)
                v.re[(std::size_t)y + (std::size_t)x * (std::size_t)im.hauteur +
                     (std::size_t)c * plan] =
                    im.pixels[((std::size_t)y * (std::size_t)im.largeur + (std::size_t)x) * 3 +
                              (std::size_t)c];
    return v;
}

}  // namespace

// print(nom), print(nom,'-dpng'), print(f,...), print('-f2',...),
// print(...,'-r300'), cdata = print('-RGBImage').
FONCTION(fnPrint) {
    INUTILISE
    std::shared_ptr<Figure> figure;
    std::string fichier, format;
    double points = kPointsDefaut;
    bool image = false;
    for (std::size_t k = 0; k < args.size(); ++k) {
        const Valeur& a = args[k];
        if (!estTexte(a)) {
            if (k > 0 || figure)
                erreur("MatLibre:print:Option", "Invalid argument to print.");
            figure = figureDesignee(it, a, "print");
            continue;
        }
        const std::string s = a.versTexte();
        if (s.size() > 1 && s[0] == '-') {
            const std::string option = enMinuscules(s);
            if (option.compare(0, 2, "-d") == 0) {
                format = option.substr(2);
            } else if (option.compare(0, 2, "-r") == 0 && option != "-rgbimage") {
                char* fin = nullptr;
                double r = std::strtod(option.c_str() + 2, &fin);
                if (option.size() == 2 || *fin != '\0' || !(r >= 0) || !std::isfinite(r))
                    erreur("MatLibre:print:Resolution",
                           "Resolution must be specified as -r followed by a nonnegative "
                           "number, for example -r300.");
                points = r == 0 ? kPointsEcran : r;
            } else if (option.compare(0, 2, "-f") == 0 && option.size() > 2 &&
                       std::isdigit((unsigned char)option[2])) {
                figure = figureDesignee(it, Valeur::scalaire(std::atof(option.c_str() + 2)),
                                        "print");
            } else if (option == "-rgbimage") {
                image = true;
            } else if (option == "-clipboard") {
                erreur("MATLAB:print:UnsupportedFormat",
                       "MatLibre cannot copy a figure to the clipboard; save it to a file.");
            }
            // Les autres options (-vector, -image, -painters, -opengl,
            // -fillpage, -bestfit, -noui, -loose) ne changent rien à un PNG
            // ou un SVG écrit à la taille de la figure.
            continue;
        }
        fichier = s;
    }
    if (!figure) figure = figureCourante(it);
    if (image) {
        if (!fichier.empty())
            erreur("MatLibre:print:Option", "-RGBImage does not take a file name.");
        return {imageEnValeur(tramer(*figure, points))};
    }
    if (fichier.empty())
        erreur("MatLibre:print:Imprimante",
               "MatLibre cannot send a figure to a printer; give a file name, for example "
               "print('figure.png','-dpng').");
    const std::string extension = extensionDe(fichier);
    const std::string choisi = format.empty() ? (extension.empty() ? "svg" : extension) : format;
    if (formatGere(choisi).empty()) refuserFormat(choisi, "print");
    // « Si le nom n'a pas d'extension, print ajoute celle du format. »
    if (extension.empty()) fichier += "." + choisi;
    ecrireFigure(*figure, fichier, choisi, points, "print");
    return {};
}

// saveas(h, nom) et saveas(h, nom, format) : H désigne la figure, ou
// n'importe quel objet qu'elle porte ; l'image est tramée à 150 points
// par pouce.
FONCTION(fnSaveas) {
    INUTILISE
    exigerArguments(args, 2, 3, "saveas");
    auto figure = figureDesignee(it, args[0], "saveas");
    if (!estTexte(args[1]))
        erreur("MatLibre:saveas:Nom", "Invalid filename.");
    std::string fichier = args[1].versTexte();
    const std::string extension = extensionDe(fichier);
    std::string format;
    if (args.size() > 2) {
        if (!estTexte(args[2]))
            erreur("MatLibre:saveas:Format", "Invalid format.");
        format = enMinuscules(args[2].versTexte());
    }
    // Sans extension ni format, MATLAB écrit un .fig ; MatLibre, qui n'a
    // pas ce format, écrit le SVG (hors-fonctions.md).
    const std::string choisi = !format.empty() ? format : extension.empty() ? "svg" : extension;
    if (formatGere(choisi).empty()) refuserFormat(choisi, "saveas");
    if (extension.empty()) fichier += "." + choisi;
    ecrireFigure(*figure, fichier, choisi, kPointsDefaut, "saveas");
    return {};
}

// exportgraphics(obj, nom, 'Resolution', r, 'BackgroundColor', c,
// 'Padding', p) : l'axe ou la figure, rogné au plus près de ce qu'il
// montre.
FONCTION(fnExportgraphics) {
    INUTILISE
    if (args.size() < 1) erreur("MATLAB:minrhs", "Not enough input arguments.");
    // « exportgraphics(nom) » : la figure courante, une commodité.
    std::size_t premier = 0;
    std::shared_ptr<Figure> figure;
    int axe = 0;
    if (estTexte(args[0])) {
        figure = figureCourante(it);
    } else {
        figure = figureDesignee(it, args[0], "exportgraphics", &axe);
        premier = 1;
    }
    if (args.size() <= premier || !estTexte(args[premier]))
        erreur("MATLAB:minrhs", "Not enough input arguments.");
    const std::string fichier = args[premier].versTexte();
    if ((args.size() - premier - 1) % 2 != 0)
        erreur("MatLibre:exportgraphics:NomValeur",
               "Name-value arguments must come in pairs.");
    double points = kPointsDefaut;
    std::string fond = figure->couleur.empty() ? std::string("#FFFFFF") : figure->couleur;
    double marge = -1;   // « tight »
    bool commeLaFigure = false;
    for (std::size_t k = premier + 1; k + 1 < args.size(); k += 2) {
        if (!estTexte(args[k]))
            erreur("MatLibre:exportgraphics:NomValeur", "Invalid name-value argument.");
        const std::string nom = enMinuscules(args[k].versTexte());
        const Valeur& v = args[k + 1];
        if (nom == "resolution") {
            if (!v.estNumerique() || !v.estScalaire() || !(v.re[0] >= 1) ||
                v.re[0] != std::floor(v.re[0]))
                erreur("MatLibre:exportgraphics:Resolution",
                       "Resolution must be a whole number greater than or equal to 1.");
            points = v.re[0];
        } else if (nom == "backgroundcolor") {
            std::string t = estTexte(v) ? enMinuscules(v.versTexte()) : std::string();
            if (t == "current") continue;
            // « none » : blanc dans une image ; MATLAB rend un SVG transparent,
            // MatLibre le peint en blanc aussi (hors-fonctions.md).
            std::string c = t == "none" ? std::string("#FFFFFF") : couleurDepuisValeur(v);
            if (c.empty() || c == "none")
                erreur("MatLibre:exportgraphics:Fond",
                       "BackgroundColor must be 'current', 'none', an RGB triplet, a "
                       "hexadecimal color code or a color name.");
            fond = c;
        } else if (nom == "padding") {
            std::string t = estTexte(v) ? enMinuscules(v.versTexte()) : std::string();
            if (t == "tight") marge = -1;
            else if (t == "figure") commeLaFigure = true;
            else if (v.estNumerique() && v.estScalaire() && v.re[0] >= 0 &&
                     v.re[0] <= kMargeMax)
                marge = v.re[0];
            else
                erreur("MatLibre:exportgraphics:Marge",
                       "Padding must be 'tight', 'figure' or a number of pixels from 0 to " +
                           formater("%.0f", kMargeMax) + ".");
        } else if (nom == "contenttype") {
            std::string t = estTexte(v) ? enMinuscules(v.versTexte()) : std::string();
            if (t != "auto" && t != "image" && t != "vector")
                erreur("MatLibre:exportgraphics:Contenu",
                       "ContentType must be 'auto', 'vector' or 'image'.");
            if (t == "vector" && extensionDe(fichier) == "png")
                erreur("MatLibre:exportgraphics:Contenu",
                       "ContentType 'vector' is not supported for PNG files.");
        } else if (nom == "colorspace") {
            if (!estTexte(v) || enMinuscules(v.versTexte()) != "rgb")
                erreur("MatLibre:exportgraphics:Colorspace",
                       "MatLibre exports in the 'rgb' color space only.");
        } else if (nom == "append") {
            if (!(v.estNumerique() || v.classe == Classe::Logique) || !v.estScalaire() ||
                v.re[0] != 0)
                erreur("MatLibre:exportgraphics:Append",
                       "Append is supported only for PDF and GIF files, which MatLibre does "
                       "not write.");
        } else {
            erreur("MatLibre:exportgraphics:Option",
                   "MatLibre does not support the '" + args[k].versTexte() +
                       "' argument of exportgraphics.");
        }
    }
    const std::string extension = extensionDe(fichier);
    if (extension.empty())
        erreur("MatLibre:exportgraphics:Nom",
               "The file name must include an extension, for example 'figure.png'.");
    if (formatGere(extension).empty()) refuserFormat(extension, "exportgraphics");

    // Ce qui est exporté : la figure, ou l'axe seul — les autres axes
    // retirés d'une copie de la figure.
    Figure copie = *figure;
    if (axe != 0) {
        copie.axes.clear();
        for (const auto& a : figure->axes)
            if (a && a->identifiant == axe) copie.axes.push_back(a);
        if (copie.axes.empty())
            erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    }
    copie.couleur = fond;
    if (extension == "svg") {
        ecrireFichier(fichier, rendreSVG(copie), "exportgraphics");
        return {};
    }
    ImageRVB im = tramer(copie, points);
    if (!commeLaFigure) {
        // Rogné au plus près de ce qui diffère du fond, avec une fine
        // marge (« tight ») ou celle demandée, en pixels de l'image.
        // Le fond tel que la toile le peint — quelle que soit l'écriture de
        // la couleur ('#00F', '#0000FF', 'y') : la figure sans ses axes,
        // tramée à un pixel sur son petit côté.
        Figure vide = copie;
        vide.axes.clear();
        const ImageRVB pixel =
            tramerFigure(vide, 1.0 / std::max(1, std::min(vide.largeur, vide.hauteur)));
        const unsigned char rvb[3] = {pixel.pixels[0], pixel.pixels[1], pixel.pixels[2]};
        int x0 = im.largeur, y0 = im.hauteur, x1 = -1, y1 = -1;
        for (int y = 0; y < im.hauteur; ++y)
            for (int x = 0; x < im.largeur; ++x) {
                const unsigned char* p =
                    &im.pixels[((std::size_t)y * (std::size_t)im.largeur + (std::size_t)x) * 3];
                if (p[0] != rvb[0] || p[1] != rvb[1] || p[2] != rvb[2]) {
                    x0 = std::min(x0, x);
                    x1 = std::max(x1, x);
                    y0 = std::min(y0, y);
                    y1 = std::max(y1, y);
                }
            }
        if (x1 >= 0) {
            const int m = marge < 0 ? (int)std::lround(3 * points / kPointsEcran)
                                    : (int)std::lround(marge);
            if (((double)(x1 - x0) + 1 + 2.0 * m) * ((double)(y1 - y0) + 1 + 2.0 * m) >
                kPixelsMax)
                erreur("MatLibre:print:ImageTropGrande",
                       "The exported image would have more than " +
                           formater("%.0f", kPixelsMax) + " pixels. Use a smaller Padding.");
            ImageRVB rogne;
            rogne.largeur = x1 - x0 + 1 + 2 * m;
            rogne.hauteur = y1 - y0 + 1 + 2 * m;
            rogne.pixels.resize((std::size_t)rogne.largeur * (std::size_t)rogne.hauteur * 3);
            for (std::size_t k = 0; k < rogne.pixels.size(); k += 3) {
                rogne.pixels[k] = rvb[0];
                rogne.pixels[k + 1] = rvb[1];
                rogne.pixels[k + 2] = rvb[2];
            }
            for (int y = y0; y <= y1; ++y)
                std::copy_n(&im.pixels[((std::size_t)y * (std::size_t)im.largeur +
                                        (std::size_t)x0) * 3],
                            (std::size_t)(x1 - x0 + 1) * 3,
                            &rogne.pixels[((std::size_t)(y - y0 + m) * (std::size_t)rogne.largeur +
                                           (std::size_t)m) * 3]);
            im = std::move(rogne);
        }
    }
    ecrireFichier(fichier, encoderPNG(im), "exportgraphics");
    return {};
}

void enregistrerExportFigures(Interpreteur& it) {
    it.enregistrer("print", fnPrint, "graphique",
                   "print  Enregistre la figure dans un fichier PNG ou SVG.");
    it.enregistrer("saveas", fnSaveas, "graphique", "saveas  Enregistre la figure.");
    it.enregistrer("exportgraphics", fnExportgraphics, "graphique",
                   "exportgraphics  Enregistre un axe ou une figure, rogne au plus pres.");
}

}  // namespace matlibre
