// ImagesApp.cpp — « uiimage » et « uihyperlink » : une image et un lien, que
// l'on clique.
//
// Une image vient d'un fichier, que le bureau lit, ou d'un tableau : ses
// pixels partent alors avec le contrôle (PixelsApp), partagés et jamais
// modifiés. Ouvrir l'adresse d'URL est l'affaire du bureau ; le rappel part
// ensuite (« This callback executes after the URL opens »).
//
// Les propriétés suivent les pages Image et Hyperlink de MathWorks.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <string>

#include "ControlesInternes.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Creux.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

using namespace controles;

namespace {

// Le violet d'un lien suivi : la page dit « The default color is purple ».
const double VIOLET[3] = {128 / 255.0, 0, 128 / 255.0};
// Le bleu d'un lien, celui des images de la page uihyperlink (#0066CB).
const double BLEU[3] = {0, 102 / 255.0, 203 / 255.0};

// Le plus grand nombre d'un tableau d'image : 255 pour des uint8, 1 pour des
// réels ou des logiques (page « Working with Image Types in MATLAB »).
double blancDe(Classe c) {
    if (c == Classe::UInt8) return 255;
    if (c == Classe::UInt16) return 65535;
    return 1;
}

}  // namespace

namespace controles {

std::shared_ptr<const PixelsApp> pixelsOuErreur(const Valeur& donnee, const std::string& nom) {
    const Valeur v = assurerDense(donnee);
    const bool classe = v.classe == Classe::Double || v.classe == Classe::Simple ||
                        v.classe == Classe::Logique || v.classe == Classe::UInt8 ||
                        v.classe == Classe::UInt16;
    const std::size_t plans = v.dims.size() < 3 ? 1 : (std::size_t)v.dims[2];
    if (!classe || v.estComplexe() || v.dims.size() > 3 || (plans != 1 && plans != 3))
        erreur("MATLAB:hg:InvalidProperty",
               "Invalid value for '" + nom + "' property: specify an image file, an "
               "m-by-n-by-3 truecolor image array, or an m-by-n grayscale image array.");
    auto image = std::make_shared<PixelsApp>();
    image->hauteur = v.dims[0];
    image->largeur = v.dims[1];
    const std::size_t m = (std::size_t)image->hauteur, n = (std::size_t)image->largeur;
    image->rvba.resize(4 * m * n);
    const double blanc = blancDe(v.classe);
    for (std::size_t i = 0; i < m; ++i)
        for (std::size_t j = 0; j < n; ++j) {
            unsigned char* p = &image->rvba[4 * (i * n + j)];
            bool vide = false;
            for (std::size_t k = 0; k < 3; ++k) {
                const double x = v.re[i + m * (j + n * (plans == 3 ? k : 0))] / blanc;
                vide = vide || std::isnan(x);
                p[k] = std::isnan(x) ? 0
                                     : (unsigned char)std::lround(
                                           255 * std::min(1.0, std::max(0.0, x)));
            }
            p[3] = vide ? 0 : 255;   // un NaN laisse voir le fond
        }
    return image;
}

void poserIcone(Interpreteur& it, Controle& c, const Valeur& v, const std::string& nom) {
    if (v.estTexte() || v.estChaine()) {
        const std::string source = v.versTexte(), fichier = fichierImage(it, source);
        c.icone = fichier.empty() ? source : fichier;
        c.app.pixels.reset();
        return;
    }
    if (v.estVide() ? !v.estNumerique() : v.dims.size() != 3)
        erreur("MATLAB:hg:InvalidProperty",
               "Invalid value for '" + nom + "' property: specify " +
                   (nom == "CData" ? "" : "an image file or ") +
                   "an m-by-n-by-3 truecolor image array.");
    c.app.pixels = v.estVide() ? nullptr : pixelsOuErreur(v, nom);
    c.icone.clear();
}

std::string fichierImage(Interpreteur& it, const std::string& nom) {
    namespace fs = std::filesystem;
    const std::string trouve = fichierSurChemin(it, nom);
    if (!trouve.empty()) return trouve;
    std::error_code ec;
    return fs::is_regular_file(nom, ec) ? fs::absolute(nom, ec).string() : std::string();
}

bool estImageOuLien(GenreControle g) {
    return g == GenreControle::AppImage || g == GenreControle::AppLien;
}

bool lireImageLien(const Controle& c, const std::string& nom, Valeur& sortie) {
    if (nom == "URL") sortie = Valeur::texte(c.app.adresse);
    else if (nom == "AltText") sortie = Valeur::texte(c.app.description);
    else if (nom == "ScaleMethod") sortie = Valeur::texte(c.app.miseEchelle);
    else if (nom == "VisitedColor")
        sortie = c.app.couleur == "none" ? Valeur::texte("none")
                                         : tripletDe(c.app.couleur, VIOLET);
    else if (nom == "FontColor") sortie = tripletDe(c.couleurTexte, BLEU);
    else if (nom == "BackgroundColor" && (c.couleurFond.empty() || c.couleurFond == "none"))
        sortie = Valeur::texte("none");
    else return false;
    return true;
}

bool ecrireImageLien(Interpreteur& it, Figure& f, Controle& c, const std::string& nom,
                     const Valeur& v) {
    if (nom == "ImageSource") {
        ValeursControle& vals = valeursDe(f, c.identifiant);
        if (v.estTexte() || v.estChaine()) {
            const std::string source = v.versTexte();
            // La valeur par défaut s'écrit ' ' dans la page.
            const bool vide = source.find_first_not_of(' ') == std::string::npos;
            const std::string fichier = vide ? std::string() : fichierImage(it, source);
            if (!vide && fichier.empty())
                erreur("MATLAB:hg:InvalidProperty",
                       "Invalid value for 'ImageSource' property: cannot find the image file '" +
                           source + "'.");
            c.icone = fichier;
            c.app.pixels.reset();
            vals.autres[nom] = Valeur::texte(source);
            return true;
        }
        c.app.pixels = v.estVide() ? nullptr : pixelsOuErreur(v, nom);
        c.icone.clear();
        vals.autres[nom] = v.estVide() ? Valeur::texte("") : v;
        return true;
    }
    if (nom == "ScaleMethod") {
        c.app.miseEchelle = choix(v, nom, {"fit", "fill", "none", "scaledown", "scaleup",
                                           "stretch"});
        return true;
    }
    if (nom == "URL") { c.app.adresse = texteOuErreur(v, nom); return true; }
    if (nom == "AltText") { c.app.description = texteOuErreur(v, nom); return true; }
    if (nom == "VisitedColor") { c.app.couleur = couleurOuErreur(v, nom, true); return true; }
    if (nom == "BackgroundColor") {
        c.couleurFond = couleurOuErreur(v, nom, true);
        return true;
    }
    return false;
}

void executerEvenementImageLien(Interpreteur& it, const std::shared_ptr<Figure>& f,
                                const EvenementControle& e) {
    Controle* c = trouverControle(*f, e.controle);
    if (!c) return;
    const Valeur source = poigneeControle(e.figure, *c);
    if (c->genre == GenreControle::AppImage) {
        lancerRappelApp(it, e.figure, e.controle, "ImageClickedFcn", source,
                        donneesEvenement("matlab.ui.eventdata.ImageClickedData", source,
                                         "ImageClicked"));
        return;
    }
    if (!c->app.suivi) {
        c->app.suivi = true;   // il prend VisitedColor
        ++c->revision;
    }
    lancerRappelApp(it, e.figure, e.controle, "HyperlinkClickedFcn", source,
                    donneesEvenement("matlab.ui.eventdata.HyperlinkClickedData", source,
                                     "HyperlinkClicked"));
}

}  // namespace controles

}  // namespace matlibre
