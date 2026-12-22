// Video.cpp — les vidéos AVI de VIDEOWRITER et VIDEOREADER, sans
// bibliothèque.
//
// Un AVI est un fichier RIFF : des blocs, chacun un nom de quatre lettres,
// une taille et des données. La liste « hdrl » décrit la vidéo et ses flux,
// la liste « movi » porte les images à la suite, « 00db » ou « 00dc », et
// « idx1 » en donne la place. Au-delà d'un gigaoctet, le fichier continue
// en segments « RIFF AVIX », dont l'index est dans l'en-tête et dans chaque
// segment (OpenDML, l'extension que lisent les lecteurs d'aujourd'hui).
//
// Trois contenus : les pixels non comprimés, en couleur (BVR, 24 bits) ou à
// palette (8 bits), lignes rangées depuis le bas et complétées à quatre
// octets ; et Motion JPEG, où chaque image est un fichier JPEG. En lecture,
// les images se trouvent en parcourant « movi », non par les index, qu'un
// enregistrement interrompu n'a pas.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Jpeg.h"

namespace matlibre {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

namespace {

void mettre16(std::string& s, unsigned v) {
    s.push_back((char)(v & 255));
    s.push_back((char)(v >> 8 & 255));
}
void mettre32(std::string& s, std::uint64_t v) {
    mettre16(s, (unsigned)(v & 0xFFFF));
    mettre16(s, (unsigned)(v >> 16 & 0xFFFF));
}
void mettre64(std::string& s, std::uint64_t v) {
    mettre32(s, v & 0xFFFFFFFFu);
    mettre32(s, v >> 32);
}
std::string bloc(const char* nom, const std::string& donnees) {
    std::string s(nom, 4);
    mettre32(s, donnees.size());
    s += donnees;
    if (donnees.size() % 2) s.push_back('\0');
    return s;
}
std::string liste(const char* genre, const std::string& donnees) {
    return bloc("LIST", std::string(genre, 4) + donnees);
}

enum class Contenu { Couleur, Palette, Jpeg };

// --- écriture ---------------------------------------------------------------

class EcrivainAvi {
public:
    EcrivainAvi(const std::string& nom, Contenu contenu, double cadence, int qualite,
                std::vector<unsigned char> palette, double segment)
        : nom_(nom), contenu_(contenu), cadence_(cadence), qualite_(qualite),
          palette_(std::move(palette)), segment_((std::uint64_t)segment) {
        f_.open(nom, std::ios::binary | std::ios::trunc);
        if (!f_)
            erreur("MATLAB:audiovideo:VideoWriter:fileNotWritable",
                   "Unable to open file '" + nom + "' for writing.");
    }
    ~EcrivainAvi() {
        try {
            fermer();
        } catch (...) {
            // un objet détruit ne peut plus le dire
        }
    }

    void image(const Valeur& x) {
        const int H = x.nlignes(), L = x.dims.size() >= 2 ? x.dims[1] : 1;
        if (images_ == 0 && segments_.empty()) {
            L_ = L;
            H_ = H;
            commencerSegment();
        }
        const std::string donnees = coder(x, H, L);
        // Un segment ne dépasse pas sa taille, index compris : au suivant.
        if (!places_.empty() && position() - segments_.back().debut + donnees.size() +
                                        24 * places_.size() + 200 > segment_)
            finirSegment(), commencerSegment();
        Place p;
        p.position = position();
        p.taille = donnees.size();
        places_.push_back(p);
        plusGrande_ = std::max<std::uint64_t>(plusGrande_, donnees.size());
        ecrire(bloc(contenu_ == Contenu::Jpeg ? "00dc" : "00db", donnees));
        ++images_;
    }

    // Les tailles et les index, que l'on ne connaît qu'à la fin.
    void fermer() {
        if (!f_.is_open()) return;
        if (segments_.empty()) commencerSegment();
        finirSegment();
        f_.seekp(0);
        ecrire(entete());
        f_.close();
        if (!f_) echec();
    }

private:
    struct Place {
        std::uint64_t position = 0, taille = 0;
    };
    struct Segment {
        std::uint64_t debut = 0;    // celui du RIFF
        std::uint64_t movi = 0;     // celui de la liste movi
        std::uint64_t index = 0, tailleIndex = 0;
        std::uint64_t taille = 0;   // tout le RIFF, son nom et sa taille compris
        std::uint64_t tailleMovi = 0;
        std::uint64_t images = 0;
    };

    [[noreturn]] void echec() {
        erreur("MATLAB:audiovideo:VideoWriter:writeFailed",
               "Unable to write to file '" + nom_ + "'.");
    }
    std::uint64_t position() { return (std::uint64_t)f_.tellp(); }
    void ecrire(const std::string& s) {
        f_.write(s.data(), (std::streamsize)s.size());
        if (!f_) echec();
    }
    void corriger32(std::uint64_t ou, std::uint64_t v) {
        const std::uint64_t ici = position();
        std::string s;
        mettre32(s, v);
        f_.seekp((std::streamoff)ou);
        ecrire(s);
        f_.seekp((std::streamoff)ici);
    }

    int bits() const { return contenu_ == Contenu::Palette ? 8 : 24; }
    std::size_t octetsLigne() const { return ((std::size_t)L_ * (std::size_t)bits() + 31) / 32 * 4; }

    std::string coder(const Valeur& x, int H, int L) {
        const std::size_t h = (std::size_t)H, l = (std::size_t)L, plan = h * l;
        if (contenu_ == Contenu::Jpeg) {
            ImageOctets im;
            im.largeur = L;
            im.hauteur = H;
            im.canaux = 3;
            im.octets.resize(plan * 3);
            for (std::size_t c = 0; c < 3; ++c)
                for (std::size_t j = 0; j < l; ++j)
                    for (std::size_t i = 0; i < h; ++i)
                        im.octets[(i * l + j) * 3 + c] = (unsigned char)x.re[i + j * h + c * plan];
            return encoderJPEG(im, qualite_);
        }
        const std::size_t pas = octetsLigne();
        std::string s(pas * h, '\0');
        for (std::size_t i = 0; i < h; ++i) {
            char* ligne = &s[(h - 1 - i) * pas];
            for (std::size_t j = 0; j < l; ++j) {
                if (contenu_ == Contenu::Palette) {
                    ligne[j] = (char)(unsigned char)x.re[i + j * h];
                } else {
                    for (std::size_t c = 0; c < 3; ++c)
                        ligne[3 * j + c] = (char)(unsigned char)x.re[i + j * h + (2 - c) * plan];
                }
            }
        }
        return s;
    }

    void commencerSegment() {
        Segment g;
        g.debut = position();
        if (segments_.empty()) {
            ecrire(entete());
            g.movi = position() - 12;
        } else {
            std::string s("RIFF\0\0\0\0AVIXLIST\0\0\0\0movi", 24);
            ecrire(s);
            g.movi = g.debut + 12;
        }
        segments_.push_back(g);
        places_.clear();
    }

    void finirSegment() {
        Segment& g = segments_.back();
        // L'index du segment, à la fin de « movi ».
        std::string s;
        mettre16(s, 2);     // deux mots par entrée
        s.push_back('\0');
        s.push_back('\1');  // un index de blocs
        mettre32(s, places_.size());
        s += contenu_ == Contenu::Jpeg ? "00dc" : "00db";
        mettre64(s, g.debut);
        mettre32(s, 0);
        for (const Place& p : places_) {
            mettre32(s, p.position + 8 - g.debut);
            mettre32(s, p.taille);
        }
        g.index = position();
        const std::string index = bloc("ix00", s);
        g.tailleIndex = index.size();
        ecrire(index);
        g.images = places_.size();
        g.tailleMovi = position() - g.movi;
        if (segments_.size() == 1) {
            std::string ancien;
            for (const Place& p : places_) {
                ancien += contenu_ == Contenu::Jpeg ? "00dc" : "00db";
                mettre32(ancien, 0x10);   // une image clé
                mettre32(ancien, p.position - (g.movi + 8));
                mettre32(ancien, p.taille);
            }
            ecrire(bloc("idx1", ancien));
        }
        g.taille = position() - g.debut;
        corriger32(g.debut + 4, g.taille - 8);
        corriger32(g.movi + 4, g.tailleMovi - 8);
    }

    // Tout ce qui précède la première image. Sa taille ne dépend pas de ce
    // qu'on y écrit : il se réécrit à la fin, en place.
    std::string entete() {
        const std::uint64_t premier = segments_.empty() ? 0 : segments_[0].images;
        // La cadence en fraction : un entier, ou au millionième.
        std::uint64_t echelle = 1, rapport = (std::uint64_t)std::llround(cadence_);
        while (echelle < 1000000 &&
               std::fabs((double)rapport / (double)echelle - cadence_) > 1e-9 * cadence_ &&
               cadence_ * (double)echelle * 10 < 4e9) {
            echelle *= 10;
            rapport = (std::uint64_t)std::llround(cadence_ * (double)echelle);
        }
        rapport = std::max<std::uint64_t>(rapport, 1);
        std::string avih;
        mettre32(avih, (std::uint64_t)std::min(4294967295.0, std::round(1e6 / cadence_)));
        mettre32(avih, (std::uint64_t)std::min(4294967295.0,
                                               std::ceil((double)plusGrande_ * cadence_)));
        mettre32(avih, 0);
        mettre32(avih, 0x10);   // le fichier a un index
        mettre32(avih, premier);
        mettre32(avih, 0);
        mettre32(avih, 1);      // un flux
        mettre32(avih, plusGrande_);
        mettre32(avih, (std::uint64_t)L_);
        mettre32(avih, (std::uint64_t)H_);
        avih.append(16, '\0');

        std::string strh = contenu_ == Contenu::Jpeg ? "vidsMJPG" : "vidsDIB ";
        mettre32(strh, 0);
        mettre32(strh, 0);
        mettre32(strh, 0);
        mettre32(strh, echelle);
        mettre32(strh, rapport);
        mettre32(strh, 0);
        mettre32(strh, images_);
        mettre32(strh, plusGrande_);
        mettre32(strh, 0xFFFFFFFFu);
        mettre32(strh, 0);
        mettre16(strh, 0);
        mettre16(strh, 0);
        mettre16(strh, (unsigned)L_);
        mettre16(strh, (unsigned)H_);

        std::string strf;
        mettre32(strf, 40);
        mettre32(strf, (std::uint64_t)L_);
        mettre32(strf, (std::uint64_t)H_);
        mettre16(strf, 1);
        mettre16(strf, (unsigned)bits());
        if (contenu_ == Contenu::Jpeg) strf += "MJPG";
        else mettre32(strf, 0);
        mettre32(strf, octetsLigne() * (std::uint64_t)H_);
        mettre32(strf, 0);
        mettre32(strf, 0);
        mettre32(strf, contenu_ == Contenu::Palette ? 256 : 0);
        mettre32(strf, 0);
        if (contenu_ == Contenu::Palette)
            for (std::size_t k = 0; k < 256; ++k) {
                for (std::size_t c = 0; c < 3; ++c)
                    strf.push_back(3 * k + 2 < palette_.size() ? (char)palette_[3 * k + 2 - c]
                                                               : '\0');
                strf.push_back('\0');
            }

        constexpr std::size_t kSegments = 256;   // 256 Go au plus
        std::string indx;
        mettre16(indx, 4);
        indx.push_back('\0');
        indx.push_back('\0');   // un index d'index
        mettre32(indx, std::min(segments_.size(), kSegments));
        indx += contenu_ == Contenu::Jpeg ? "00dc" : "00db";
        indx.append(12, '\0');
        for (std::size_t k = 0; k < kSegments; ++k) {
            const Segment g = k < segments_.size() ? segments_[k] : Segment();
            mettre64(indx, g.index);
            mettre32(indx, g.tailleIndex);
            mettre32(indx, g.images);
        }
        std::string dmlh;
        mettre32(dmlh, images_);
        dmlh.append(244, '\0');

        const std::string hdrl =
            liste("hdrl", bloc("avih", avih) +
                              liste("strl", bloc("strh", strh) + bloc("strf", strf) +
                                                bloc("indx", indx)) +
                              liste("odml", bloc("dmlh", dmlh)));
        std::string s("RIFF", 4);
        mettre32(s, segments_.empty() ? 0 : segments_[0].taille - 8);
        s += "AVI ";
        s += hdrl;
        s += "LIST";
        mettre32(s, segments_.empty() ? 0 : segments_[0].tailleMovi - 8);
        s += "movi";
        return s;
    }

    std::string nom_;
    Contenu contenu_;
    double cadence_;
    int qualite_;
    std::vector<unsigned char> palette_;
    std::uint64_t segment_;
    std::ofstream f_;
    int L_ = 0, H_ = 0;
    std::uint64_t images_ = 0, plusGrande_ = 0;
    std::vector<Segment> segments_;
    std::vector<Place> places_;   // celles du segment en cours
};

// --- lecture ----------------------------------------------------------------

class LecteurAvi {
public:
    explicit LecteurAvi(const std::string& nom) : nom_(nom) {
        f_.open(nom, std::ios::binary);
        if (!f_)
            erreur("MATLAB:audiovideo:VideoReader:FileNotFound",
                   "The filename specified was not found in the MATLAB path.");
        f_.seekg(0, std::ios::end);
        fin_ = (std::uint64_t)f_.tellg();
        const std::string debut = lire(0, 12);
        if (debut.size() < 12 || debut.compare(0, 4, "RIFF") != 0 ||
            debut.compare(8, 4, "AVI ") != 0)
            refuser("MatLibre reads AVI files only, uncompressed or Motion JPEG.");
        for (std::uint64_t p = 0; p + 12 <= fin_;) {
            const std::string t = lire(p, 12);
            if (t.compare(0, 4, "RIFF") != 0) break;
            const std::uint64_t taille = entier(t, 4);
            // Un enregistrement interrompu n'a pas sa taille : jusqu'au bout.
            const std::uint64_t bout = taille < 4 ? fin_ : std::min(fin_, p + 8 + taille);
            parcourir(p + 12, bout, 0);
            p = bout + bout % 2;
        }
        if (flux < 0) refuser("it holds no video stream.");
        if (!contenuConnu_)
            refuser("its frames are compressed with '" + codec +
                    "'; MatLibre reads uncompressed and Motion JPEG videos.");
        if (L < 1 || H < 1 || L > 65500 || H > 65500) refuser("the frame size is not valid.");
    }

    std::string nom_;
    int flux = -1;
    int L = 0, H = 0, bits = 0;
    double cadence = 0;
    std::string codec;
    Contenu contenu = Contenu::Couleur;
    std::vector<unsigned char> palette;   // RVB à la suite
    struct Place {
        std::uint64_t position, taille;
    };
    std::vector<Place> images;

    // L'image de rang K, en RVB ou en indices ; une image vide répète la
    // précédente.
    ImageOctets image(std::size_t k) {
        while (k > 0 && images[k].taille == 0) --k;
        const Place& p = images[k];
        const std::string d = lire(p.position, p.taille);
        ImageOctets im;
        if (contenu == Contenu::Jpeg) {
            if (d.empty()) refuser("frame " + std::to_string(k + 1) + " is empty.");
            im = decoderJPEG(d, nom_);
            if (im.largeur != L || im.hauteur != H || im.canaux == 4)
                refuser("frame " + std::to_string(k + 1) + " does not have the size of the video.");
            if (im.canaux == 1) {   // en gris : trois fois le même plan
                ImageOctets couleur = im;
                couleur.canaux = 3;
                couleur.octets.resize(im.octets.size() * 3);
                for (std::size_t q = 0; q < couleur.octets.size(); ++q)
                    couleur.octets[q] = im.octets[q / 3];
                im = std::move(couleur);
            }
            return im;
        }
        const std::size_t h = (std::size_t)H, l = (std::size_t)L;
        const std::size_t pas = (l * (std::size_t)bits + 31) / 32 * 4;
        if (d.size() < pas * h) refuser("frame " + std::to_string(k + 1) + " is truncated.");
        im.largeur = L;
        im.hauteur = H;
        im.canaux = contenu == Contenu::Palette ? 1 : 3;
        im.octets.resize(h * l * (std::size_t)im.canaux);
        const std::size_t octets = (std::size_t)bits / 8;
        for (std::size_t i = 0; i < h; ++i) {
            const char* ligne = &d[(depuisLeHaut_ ? i : h - 1 - i) * pas];
            for (std::size_t j = 0; j < l; ++j) {
                if (im.canaux == 1) {
                    im.octets[i * l + j] = (unsigned char)ligne[j];
                } else {
                    for (std::size_t c = 0; c < 3; ++c)
                        im.octets[(i * l + j) * 3 + c] = (unsigned char)ligne[octets * j + 2 - c];
                }
            }
        }
        return im;
    }

private:
    [[noreturn]] void refuser(const std::string& pourquoi) {
        erreur("MATLAB:audiovideo:VideoReader:InitializationFailed",
               "Unable to read the video file '" + nom_ + "': " + pourquoi);
    }
    std::string lire(std::uint64_t ou, std::uint64_t combien) {
        if (ou >= fin_) return std::string();
        combien = std::min(combien, fin_ - ou);
        std::string s((std::size_t)combien, '\0');
        f_.clear();
        f_.seekg((std::streamoff)ou);
        f_.read(&s[0], (std::streamsize)combien);
        s.resize((std::size_t)std::max<std::streamsize>(0, f_.gcount()));
        return s;
    }
    static std::uint32_t entier(const std::string& s, std::size_t k) {
        std::uint32_t v = 0;
        for (std::size_t j = 0; j < 4; ++j)
            if (k + j < s.size()) v |= (std::uint32_t)(unsigned char)s[k + j] << (8 * j);
        return v;
    }

    void parcourir(std::uint64_t p, std::uint64_t bout, int profondeur) {
        while (p + 8 <= bout) {
            const std::string t = lire(p, 12);
            if (t.size() < 8) return;
            const std::string nom = t.substr(0, 4);
            std::uint64_t taille = entier(t, 4);
            const bool estListe = nom == "LIST" && t.size() == 12;
            if (estListe && taille < 4) taille = bout - p - 8;   // jamais refermée
            const std::uint64_t finBloc = std::min(bout, p + 8 + taille);
            if (estListe) {
                const std::string genre = t.substr(8);
                if (genre == "strl") ++nFlux_;
                if (genre != "INFO" && profondeur < 8)
                    parcourir(p + 12, finBloc, profondeur + 1);
            } else if (nom == "strh") {
                const std::string s = lire(p + 8, std::min<std::uint64_t>(taille, 64));
                if (flux < 0 && s.compare(0, 4, "vids") == 0 && nFlux_ >= 0) {
                    flux = nFlux_;
                    const double echelle = entier(s, 20), rapport = entier(s, 24);
                    cadence = echelle > 0 && rapport > 0 ? rapport / echelle : 30;
                }
            } else if (nom == "strf" && flux >= 0 && nFlux_ == flux && L == 0) {
                lireFormat(lire(p + 8, std::min<std::uint64_t>(taille, 40 + 1024)));
            } else if (flux >= 0 && nom[0] == (char)('0' + flux / 10) &&
                       nom[1] == (char)('0' + flux % 10) &&
                       (nom.compare(2, 2, "dc") == 0 || nom.compare(2, 2, "db") == 0)) {
                if (p + 8 + taille <= fin_) images.push_back({p + 8, taille});
            }
            p = p + 8 + taille + taille % 2;
        }
    }

    void lireFormat(const std::string& s) {
        if (s.size() < 40) return;
        const std::int32_t hauteur = (std::int32_t)entier(s, 8);
        L = (int)std::min<std::uint32_t>(entier(s, 4), 1u << 30);
        H = hauteur == INT32_MIN ? 0 : std::abs(hauteur);
        depuisLeHaut_ = hauteur < 0;
        bits = (unsigned char)s[14] | (unsigned char)s[15] << 8;
        const std::uint32_t compression = entier(s, 16);
        codec = s.substr(16, 4);
        std::string majuscules = codec;
        for (char& c : majuscules)
            if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        if (majuscules == "MJPG" || majuscules == "JPEG" || majuscules == "AVRN") {
            contenu = Contenu::Jpeg;
            contenuConnu_ = true;
        } else if (compression == 0 || majuscules == "DIB " || majuscules == "RGB ") {
            contenuConnu_ = bits == 8 || bits == 24 || bits == 32;
            contenu = bits == 8 ? Contenu::Palette : Contenu::Couleur;
            if (!contenuConnu_) codec = std::to_string(bits) + "-bit RGB";
        } else {
            for (char& c : codec)
                if (c < 32 || c > 126) c = '?';
        }
        if (contenu == Contenu::Palette && contenuConnu_) {
            std::uint32_t n = entier(s, 32);
            if (n == 0 || n > 256) n = 256;
            const std::size_t debut = std::min<std::size_t>(entier(s, 0), s.size());
            for (std::uint32_t k = 0; k < n; ++k)
                for (std::size_t c = 0; c < 3; ++c) {
                    const std::size_t o = debut + 4 * (std::size_t)k + 2 - c;
                    palette.push_back(o < s.size() ? (unsigned char)s[o] : 0);
                }
        }
    }

    std::ifstream f_;
    std::uint64_t fin_ = 0;
    int nFlux_ = -1;
    bool contenuConnu_ = false, depuisLeHaut_ = false;
};

// Les vidéos ouvertes, par numéro : l'objet du langage ne porte que lui.
struct Registre {
    std::mutex verrou;
    int suivant = 1;
    std::map<int, std::shared_ptr<EcrivainAvi>> ecrits;
    std::map<int, std::shared_ptr<LecteurAvi>> lus;
};
Registre& registre() {
    static Registre r;
    return r;
}

template <class T>
std::shared_ptr<T> trouver(std::map<int, std::shared_ptr<T>>& table, const Valeur& v) {
    std::lock_guard<std::mutex> garde(registre().verrou);
    auto k = table.find((int)v.scal());
    if (k == table.end())
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    return k->second;
}

// Referme et oublie la vidéo ID ; sans effet la seconde fois.
void refermer(int id) {
    std::shared_ptr<EcrivainAvi> e;
    std::shared_ptr<LecteurAvi> l;
    {
        Registre& r = registre();
        std::lock_guard<std::mutex> garde(r.verrou);
        auto k = r.ecrits.find(id);
        if (k != r.ecrits.end()) {
            e = std::move(k->second);
            r.ecrits.erase(k);
        }
        auto q = r.lus.find(id);
        if (q != r.lus.end()) {
            l = std::move(q->second);
            r.lus.erase(q);
        }
    }
    if (e) e->fermer();
}

// Une poignée de fonction dont la destruction referme la vidéo : l'objet du
// langage la garde, et le fichier se finit quand il disparaît.
Valeur jetonDe(int id) {
    std::shared_ptr<Fonction> jeton(new Fonction, [id](Fonction* f) {
        try {
            refermer(id);
        } catch (...) {
            // plus personne à qui le dire
        }
        delete f;
    });
    jeton->nom = "video";
    return Valeur::poignee(jeton);
}

}  // namespace

// [ID, JETON] = MATLIBRE_AVI_CREER(FICHIER, CONTENU, CADENCE, QUALITE, PALETTE, SEGMENT) :
// CONTENU vaut 'couleur', 'palette' ou 'jpeg', PALETTE est N×3 de 0 à 1, et
// SEGMENT la plus grande taille d'un RIFF, en octets.
FONCTION(fnAviCreer) {
    INUTILISE
    exigerArguments(args, 6, 6, "matlibre_avi_creer");
    const std::string c = args[1].versTexte();
    const Valeur& p = args[4];
    std::vector<unsigned char> palette;
    const std::size_t n = p.nelem() / 3;
    for (std::size_t k = 0; k < n; ++k)
        for (std::size_t j = 0; j < 3; ++j)
            palette.push_back(
                (unsigned char)std::lround(255 * std::min(1.0, std::max(0.0, p.re[k + j * n]))));
    auto e = std::make_shared<EcrivainAvi>(
        args[0].versTexte(),
        c == "jpeg" ? Contenu::Jpeg : c == "palette" ? Contenu::Palette : Contenu::Couleur,
        args[2].scal(), (int)std::lround(args[3].scal()), palette, args[5].scal());
    int id;
    {
        Registre& r = registre();
        std::lock_guard<std::mutex> garde(r.verrou);
        id = r.suivant++;
        r.ecrits[id] = e;
    }
    return {Valeur::scalaire(id), jetonDe(id)};
}

// MATLIBRE_AVI_AJOUTER(ID, X) : X est uint8, H×L ou H×L×3, de la taille des
// autres ; WRITEVIDEO l'a vérifié.
FONCTION(fnAviAjouter) {
    INUTILISE
    exigerArguments(args, 2, 2, "matlibre_avi_ajouter");
    trouver(registre().ecrits, args[0])->image(args[1]);
    return {};
}

// [S, JETON] = MATLIBRE_AVI_OUVRIR(FICHIER) : ce qu'en dit VIDEOREADER.
FONCTION(fnAviOuvrir) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_avi_ouvrir");
    auto l = std::make_shared<LecteurAvi>(args[0].versTexte());
    Registre& r = registre();
    Valeur s = Valeur::structureVide();
    int id;
    {
        std::lock_guard<std::mutex> garde(r.verrou);
        id = r.suivant++;
        r.lus[id] = l;
    }
    s.poserChamp("Id", Valeur::scalaire(id));
    s.poserChamp("Width", Valeur::scalaire(l->L));
    s.poserChamp("Height", Valeur::scalaire(l->H));
    s.poserChamp("FrameRate", Valeur::scalaire(l->cadence));
    s.poserChamp("NumFrames", Valeur::scalaire((double)l->images.size()));
    s.poserChamp("BitsPerPixel",
                 Valeur::scalaire(l->contenu == Contenu::Jpeg ? 24 : l->bits == 32 ? 24 : l->bits));
    const int n = (int)(l->palette.size() / 3);
    Valeur p = Valeur::matrice(n, n ? 3 : 0);
    for (int k = 0; k < n; ++k)
        for (int c = 0; c < 3; ++c)
            p.re[(std::size_t)k + (std::size_t)c * (std::size_t)n] =
                l->palette[(std::size_t)k * 3 + (std::size_t)c] / 255.0;
    s.poserChamp("Colormap", p);
    return {s, jetonDe(id)};
}

// X = MATLIBRE_AVI_LIRE(ID, PREMIERE, DERNIERE) : les images de ces rangs,
// H×L×C×N en uint8.
FONCTION(fnAviLire) {
    INUTILISE
    exigerArguments(args, 3, 3, "matlibre_avi_lire");
    auto l = trouver(registre().lus, args[0]);
    const double a = args[1].scal(), b = args[2].scal();
    if (!(a >= 1) || !(b >= a) || !(b <= (double)l->images.size()))
        erreur("MATLAB:audiovideo:VideoReader:invalidFrame",
               "The specified frame index is out of range.");
    const std::size_t premiere = (std::size_t)a - 1, n = (std::size_t)(b - a) + 1;
    const std::size_t h = (std::size_t)l->H, w = (std::size_t)l->L;
    const std::size_t canaux = l->contenu == Contenu::Palette ? 1 : 3;
    Dims d{l->H, l->L, (int)canaux, (int)n};
    if (n == 1) d.pop_back();
    if (n == 1 && canaux == 1) d.pop_back();
    Valeur v = Valeur::matriceDims(d);
    v.classe = Classe::UInt8;
    for (std::size_t k = 0; k < n; ++k) {
        verifierInterruption();
        const ImageOctets im = l->image(premiere + k);
        double* sortie = &v.re[k * h * w * canaux];
        for (std::size_t c = 0; c < canaux; ++c)
            for (std::size_t j = 0; j < w; ++j)
                for (std::size_t i = 0; i < h; ++i)
                    sortie[i + j * h + c * h * w] = im.octets[(i * w + j) * canaux + c];
    }
    return {v};
}

// MATLIBRE_AVI_FERMER(ID) : referme ; sans effet la seconde fois.
FONCTION(fnAviFermer) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_avi_fermer");
    refermer((int)args[0].scal());
    return {};
}

void enregistrerVideo(Interpreteur& it) {
    it.enregistrer("matlibre_avi_creer", fnAviCreer, "images",
                   "matlibre_avi_creer  Cree une video AVI (interne a VIDEOWRITER).");
    it.enregistrer("matlibre_avi_ajouter", fnAviAjouter, "images",
                   "matlibre_avi_ajouter  Ajoute une image a une video (interne a VIDEOWRITER).");
    it.enregistrer("matlibre_avi_ouvrir", fnAviOuvrir, "images",
                   "matlibre_avi_ouvrir  Ouvre une video AVI (interne a VIDEOREADER).");
    it.enregistrer("matlibre_avi_lire", fnAviLire, "images",
                   "matlibre_avi_lire  Lit des images d'une video (interne a VIDEOREADER).");
    it.enregistrer("matlibre_avi_fermer", fnAviFermer, "images",
                   "matlibre_avi_fermer  Referme une video (interne a VIDEOWRITER).");
}

}  // namespace matlibre
