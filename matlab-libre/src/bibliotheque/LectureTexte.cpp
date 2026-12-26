// LectureTexte.cpp — textscan : les colonnes d'un texte ou d'un fichier,
// lues suivant un format.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/Unites.h"

namespace matlibre {
namespace {

// Un élément du format.
struct Champ {
    enum class Genre { Nombre, Base, Texte, Guillemets, Ensemble, Caracteres, Date, Duree,
                       Categorie, Litteral };
    Genre genre = Genre::Nombre;
    Classe classe = Classe::Double;
    int base = 10;            // 16 pour %x, 2 pour %b
    int largeur = -1;         // caractères au plus
    int precision = -1;       // chiffres lus après la virgule
    bool saute = false;       // « %* »
    bool exclu = false;       // « %[^…] »
    std::string texte;        // le littéral, le format d'une date
    std::u16string ensemble;
};

// Les valeurs lues d'un champ, une par ligne.
struct Colonne {
    std::vector<double> re, im;
    std::vector<Int128> exacts;
    std::vector<std::string> textes;
    std::size_t n = 0;
};

struct Options {
    std::vector<std::string> delimiteurs, finsDeLigne, commentaires, commeVides;
    std::string blancs = " \b\t", exposants = "eEdD";
    double vide = std::numeric_limits<double>::quiet_NaN();
    bool regroupe = false, delimiteursUnis = false, rendSurErreur = true, enChaines = false;
    int entetes = 0;
};

[[noreturn]] void formatInvalide(const std::string& format) {
    erreur("MATLAB:textscan:BadFormatString",
           "Invalid format specifier in the format '" + format + "'.");
}

// « %[a-z] » : les caractères de l'ensemble, plages déroulées.
std::u16string ensembleDe(const std::string& texte) {
    const std::u16string t = versUnites(texte);
    std::u16string r;
    for (std::size_t k = 0; k < t.size(); ++k) {
        if (k + 2 < t.size() && t[k + 1] == '-') {
            for (int c = t[k]; c <= t[k + 2]; ++c) r += (char16_t)c;
            k += 2;
        } else {
            r += t[k];
        }
    }
    return r;
}

std::vector<Champ> lireFormat(const std::string& f) {
    std::vector<Champ> champs;
    std::size_t p = 0;
    auto entier = [&](int& n) {
        if (p >= f.size() || !std::isdigit((unsigned char)f[p])) return;
        n = 0;
        while (p < f.size() && std::isdigit((unsigned char)f[p])) n = n * 10 + (f[p++] - '0');
    };
    auto classeEntierDe = [&](bool signe, int defaut) {
        int bits = defaut;
        for (int b : {8, 16, 32, 64}) {
            const std::string t = std::to_string(b);
            if (f.compare(p, t.size(), t) == 0) {
                bits = b;
                p += t.size();
                break;
            }
        }
        switch (bits) {
            case 8: return signe ? Classe::Int8 : Classe::UInt8;
            case 16: return signe ? Classe::Int16 : Classe::UInt16;
            case 32: return signe ? Classe::Int32 : Classe::UInt32;
            default: return signe ? Classe::Int64 : Classe::UInt64;
        }
    };
    while (p < f.size()) {
        if (std::isspace((unsigned char)f[p])) {
            ++p;
            continue;
        }
        Champ c;
        if (f[p] != '%' || (p + 1 < f.size() && f[p + 1] == '%')) {
            c.genre = Champ::Genre::Litteral;
            c.saute = true;
            while (p < f.size() && !std::isspace((unsigned char)f[p])) {
                if (f[p] == '%') {
                    if (p + 1 >= f.size() || f[p + 1] != '%') break;
                    ++p;
                }
                c.texte += f[p++];
            }
            champs.push_back(c);
            continue;
        }
        ++p;
        if (p < f.size() && f[p] == '*') {
            c.saute = true;
            ++p;
        }
        entier(c.largeur);
        if (p < f.size() && f[p] == '.') {
            ++p;
            c.precision = 0;
            entier(c.precision);
        }
        if (p >= f.size()) formatInvalide(f);
        const char lettre = f[p++];
        switch (lettre) {
            case 'd': c.classe = classeEntierDe(true, 32); break;
            case 'u': c.classe = classeEntierDe(false, 32); break;
            case 'n': break;
            case 'f':
                if (f.compare(p, 2, "32") == 0) {
                    c.classe = Classe::Simple;
                    p += 2;
                } else if (f.compare(p, 2, "64") == 0) {
                    p += 2;
                }
                break;
            case 'x':
            case 'b': {
                c.genre = Champ::Genre::Base;
                c.base = lettre == 'x' ? 16 : 2;
                c.classe = Classe::UInt64;
                if (p + 1 < f.size() && (f[p] == 'u' || f[p] == 's') &&
                    std::isdigit((unsigned char)f[p + 1])) {
                    const bool signe = f[p++] == 's';
                    c.classe = classeEntierDe(signe, 64);
                }
                break;
            }
            case 's': c.genre = Champ::Genre::Texte; break;
            case 'q': c.genre = Champ::Genre::Guillemets; break;
            case 'c': c.genre = Champ::Genre::Caracteres; break;
            case 'C': c.genre = Champ::Genre::Categorie; break;
            case 'D': c.genre = Champ::Genre::Date; break;
            case 'T': c.genre = Champ::Genre::Duree; break;
            case '{': {
                const std::size_t q = f.find('}', p);
                if (q == std::string::npos || q + 1 >= f.size() ||
                    (f[q + 1] != 'D' && f[q + 1] != 'T'))
                    formatInvalide(f);
                c.texte = f.substr(p, q - p);
                c.genre = f[q + 1] == 'D' ? Champ::Genre::Date : Champ::Genre::Duree;
                p = q + 2;
                break;
            }
            case '[': {
                c.genre = Champ::Genre::Ensemble;
                if (p < f.size() && f[p] == '^') {
                    c.exclu = true;
                    ++p;
                }
                // Un « ] » en tête fait partie de l'ensemble.
                const std::size_t q = f.find(']', p + 1);
                if (q == std::string::npos) formatInvalide(f);
                c.ensemble = ensembleDe(f.substr(p, q - p));
                p = q + 1;
                break;
            }
            default: formatInvalide(f);
        }
        champs.push_back(c);
    }
    return champs;
}

class Lecteur {
public:
    Lecteur(const std::string& texte, const Options& o) : t_(texte), o_(o) {
        auto separe = [&](const std::string& s) {
            for (const auto& d : o_.delimiteurs)
                if (d == s) return true;
            return false;
        };
        // Un délimiteur n'est plus un blanc.
        for (char c : o_.blancs)
            if (!separe(std::string(1, c))) blancs_ += c;
    }

    // Lit au plus N fois les CHAMPS ; rend la position atteinte.
    std::size_t lire(const std::vector<Champ>& champs, double n, std::vector<Colonne>& colonnes) {
        for (int k = 0; k < o_.entetes && p_ < t_.size(); ++k) sauterLigne();
        for (double ligne = 0; ligne < n; ++ligne) {
            sauterVides(true);
            if (p_ >= t_.size()) break;
            const std::size_t depart = p_;
            finLue_ = false;
            for (std::size_t k = 0; k < champs.size(); ++k) {
                Champ::Genre g = champs[k].genre;
                if (k > 0 && p_ >= t_.size() && g != Champ::Genre::Litteral) {
                    // Une dernière ligne incomplète, finie par un saut de
                    // ligne ou un délimiteur : des champs vides.
                    if (o_.delimiteurs.empty() || !finLue_) return p_;
                    videDans(champs[k], colonnes[k]);
                    continue;
                }
                const std::size_t avant = p_;
                if (!champ(champs[k], colonnes[k])) {
                    p_ = avant;
                    if (!o_.rendSurErreur)
                        erreur("MATLAB:textscan:handleErrorAndShowInfo",
                               "Mismatch between file and format character vector.\n"
                               "Trouble reading field number " +
                                   std::to_string(k + 1) + " at character " +
                                   std::to_string(p_ + 1) + ".");
                    return p_;
                }
                // Une ligne plus courte que le format : ses champs manquants
                // sont vides, la ligne suivante commence une autre rangée.
                if (ligneFinie_ && !o_.delimiteurs.empty()) {
                    while (++k < champs.size()) videDans(champs[k], colonnes[k]);
                    break;
                }
            }
            if (p_ == depart) break;
            ++rangees_;
        }
        return p_;
    }
    double rangees() const { return rangees_; }   // celles qui sont entières

private:
    const std::string& t_;
    const Options& o_;
    std::string blancs_;
    std::size_t p_ = 0;
    bool finLue_ = false;     // le champ précédent a consommé un délimiteur ou une fin de ligne
    bool ligneFinie_ = false;   // … une fin de ligne
    double rangees_ = 0;

    std::size_t finDeLigne(std::size_t p) const {
        if (p >= t_.size()) return 0;
        if (!o_.finsDeLigne.empty()) {
            for (const auto& f : o_.finsDeLigne)
                if (!f.empty() && t_.compare(p, f.size(), f) == 0) return f.size();
            return 0;
        }
        if (t_[p] == '\n') return 1;
        if (t_[p] == '\r') return p + 1 < t_.size() && t_[p + 1] == '\n' ? 2 : 1;
        return 0;
    }
    std::size_t delimiteur(std::size_t p) const {
        std::size_t long_ = 0;
        for (const auto& d : o_.delimiteurs)
            if (d.size() > long_ && t_.compare(p, d.size(), d) == 0) long_ = d.size();
        return p < t_.size() ? long_ : 0;
    }
    bool blanc(std::size_t p) const {
        return p < t_.size() && blancs_.find(t_[p]) != std::string::npos;
    }
    void sauterLigne() {
        while (p_ < t_.size()) {
            const std::size_t f = finDeLigne(p_);
            p_ += f ? f : 1;
            if (f) return;
        }
    }
    bool sauterCommentaire() {
        if (o_.commentaires.empty() || o_.commentaires[0].empty() ||
            t_.compare(p_, o_.commentaires[0].size(), o_.commentaires[0]) != 0)
            return false;
        if (o_.commentaires.size() == 1) {
            while (p_ < t_.size() && !finDeLigne(p_)) ++p_;
        } else {
            const std::size_t q =
                t_.find(o_.commentaires[1], p_ + o_.commentaires[0].size());
            p_ = q == std::string::npos ? t_.size() : q + o_.commentaires[1].size();
        }
        return true;
    }
    // Les blancs, les commentaires et, si LIGNES, les fins de ligne.
    void sauterVides(bool lignes) {
        for (;;) {
            while (blanc(p_)) ++p_;
            if (p_ >= t_.size()) return;
            if (sauterCommentaire()) continue;
            const std::size_t f = lignes ? finDeLigne(p_) : 0;
            if (!f) return;
            p_ += f;
        }
    }
    // La fin du champ de texte qui commence en P.
    std::size_t finDuChamp(std::size_t p) const {
        while (p < t_.size() && !finDeLigne(p) && !delimiteur(p) &&
               !(o_.delimiteurs.empty() && blanc(p)))
            ++p;
        return p;
    }
    // Ce qui sépare un champ du suivant.
    void separer() {
        finLue_ = false;
        if (o_.delimiteurs.empty()) {
            // Entre deux champs, les blancs et les fins de ligne ne
            // comptent pas : le champ suivant les saute.
            return;
        }
        const std::size_t avant = p_;
        while (blanc(p_)) ++p_;
        if (std::size_t d = delimiteur(p_)) {
            p_ += d;
            finLue_ = true;
            while (o_.delimiteursUnis) {
                while (blanc(p_)) ++p_;
                d = delimiteur(p_);
                if (!d) break;
                p_ += d;
            }
        } else if (std::size_t f = finDeLigne(p_)) {
            p_ += f;
            finLue_ = ligneFinie_ = true;
        } else if (p_ < t_.size()) {
            p_ = avant;
        }
    }

    void nombreDans(const Champ& c, Colonne& col, double x, double y) const {
        ++col.n;
        if (classe64(c.classe)) {
            col.exacts.push_back(std::isfinite(x) ? (Int128)std::nearbyint(x) : (Int128)0);
            return;
        }
        col.re.push_back(classeEntiere(c.classe) ? saturer(std::isnan(x) ? 0.0 : x, c.classe) : x);
        if (y != 0 || !col.im.empty()) {
            col.im.resize(col.re.size(), 0.0);
            col.im.back() = y;
        }
    }
    void videDans(const Champ& c, Colonne& col) const {
        if (c.saute) return;
        if (c.genre == Champ::Genre::Nombre || c.genre == Champ::Genre::Base) {
            nombreDans(c, col, o_.vide, 0);
        } else {
            ++col.n;
            col.textes.push_back(c.genre == Champ::Genre::Caracteres
                                     ? std::string((std::size_t)std::max(c.largeur, 1), '\0')
                                     : std::string());
        }
    }

    // Un nombre réel, dans la limite de FIN et de PRECISION chiffres après
    // la virgule.
    bool reel(std::size_t& p, std::size_t fin, int precision, double& x,
              std::string* chiffres) const {
        std::size_t q = p;
        std::string net;
        if (q < fin && (t_[q] == '+' || t_[q] == '-')) net += t_[q++];
        auto mot = [&](const char* m) {
            if (q + 3 > fin) return false;
            for (std::size_t k = 0; k < 3; ++k)
                if (std::tolower((unsigned char)t_[q + k]) != m[k]) return false;
            return true;
        };
        if (mot("nan") || mot("inf")) {
            const bool nan = mot("nan");
            x = nan ? std::numeric_limits<double>::quiet_NaN()
                    : (net == "-" ? -1 : 1) * std::numeric_limits<double>::infinity();
            p = q + 3;
            return true;
        }
        bool chiffre = false;
        while (q < fin && std::isdigit((unsigned char)t_[q])) {
            net += t_[q++];
            chiffre = true;
        }
        bool entier = true;
        if (q < fin && t_[q] == '.' &&
            (chiffre || (q + 1 < fin && std::isdigit((unsigned char)t_[q + 1])))) {
            entier = false;
            net += t_[q++];
            for (int n = 0; q < fin && std::isdigit((unsigned char)t_[q]) &&
                            (precision < 0 || n < precision);
                 ++n) {
                net += t_[q++];
                chiffre = true;
            }
        }
        if (!chiffre) return false;
        if (q < fin && o_.exposants.find(t_[q]) != std::string::npos) {
            std::size_t e = q + 1;
            std::string exposant = "e";
            if (e < fin && (t_[e] == '+' || t_[e] == '-')) exposant += t_[e++];
            const std::size_t debut = e;
            while (e < fin && std::isdigit((unsigned char)t_[e])) exposant += t_[e++];
            if (e > debut) {
                net += exposant;
                q = e;
                entier = false;
            }
        }
        x = std::strtod(net.c_str(), nullptr);
        if (chiffres) *chiffres = entier ? net : std::string();
        p = q;
        return true;
    }

    bool commeVide(std::size_t p) const {
        if (o_.commeVides.empty()) return false;
        std::string s = t_.substr(p, finDuChamp(p) - p);
        while (!s.empty() && blancs_.find(s.back()) != std::string::npos) s.pop_back();
        return std::find(o_.commeVides.begin(), o_.commeVides.end(), s) != o_.commeVides.end();
    }

    bool champ(const Champ& c, Colonne& col) {
        const bool separateur = !o_.delimiteurs.empty();
        ligneFinie_ = false;
        if (c.genre == Champ::Genre::Caracteres) {
            const std::size_t n = (std::size_t)std::max(c.largeur, 1);
            const std::string pris = debutUnites(t_, p_, n);
            if (compterUnites(pris) < n) return false;
            p_ += pris.size();
            deposer(c, col, pris);
            separer();
            return true;
        }
        // Avec un délimiteur, une fin de ligne juste après lui ferme un
        // champ vide ; sans, elle n'est qu'un blanc.
        const bool ensembleBlanc =
            c.genre == Champ::Genre::Ensemble && blanc(p_) && dansEnsemble(c, p_) > 0;
        // « %*[^\n] », le reste de la ligne, ne passe pas à la suivante.
        const bool resteDeLigne = c.genre == Champ::Genre::Ensemble && c.exclu &&
                                  c.ensemble.find(u'\n') != std::u16string::npos;
        if (!ensembleBlanc) sauterVides(!separateur && !resteDeLigne);
        if (resteDeLigne && !separateur && (p_ >= t_.size() || finDeLigne(p_))) {
            videDans(c, col);
            return true;
        }
        if (c.genre == Champ::Genre::Litteral) {
            if (t_.compare(p_, c.texte.size(), c.texte) != 0) return false;
            p_ += c.texte.size();
            return true;
        }
        if (p_ >= t_.size() && !(separateur && finLue_)) return false;
        if (separateur && (p_ >= t_.size() || delimiteur(p_) || finDeLigne(p_))) {
            videDans(c, col);
            separer();
            return true;
        }
        const std::size_t borne = c.largeur > 0
                                      ? p_ + debutUnites(t_, p_, (std::size_t)c.largeur).size()
                                      : t_.size();
        switch (c.genre) {
            case Champ::Genre::Nombre: {
                if (commeVide(p_)) {
                    p_ = finDuChamp(p_);
                    videDans(c, col);
                    break;
                }
                double x = 0, y = 0;
                std::string chiffres;
                std::size_t q = p_;
                if (!reel(q, borne, c.precision, x, &chiffres)) return false;
                // « 1+2i », sans blanc, ou « 2i ».
                auto unite = [&](std::size_t r) {
                    return r < borne && (t_[r] == 'i' || t_[r] == 'j');
                };
                if (c.classe == Classe::Double || c.classe == Classe::Simple) {
                    std::size_t r = q;
                    if (unite(q)) {
                        y = x;
                        x = 0;
                        ++q;
                    } else if (r < borne && (t_[r] == '+' || t_[r] == '-') &&
                               reel(r, borne, c.precision, y, nullptr) && unite(r)) {
                        q = r + 1;
                    } else {
                        y = 0;
                    }
                }
                p_ = q;
                if (c.saute) break;
                if (classe64(c.classe) && !chiffres.empty()) {
                    ++col.n;
                    col.exacts.push_back(entierDe(chiffres, c.classe));
                } else {
                    nombreDans(c, col, x, y);
                }
                break;
            }
            case Champ::Genre::Base: {
                if (commeVide(p_)) {
                    p_ = finDuChamp(p_);
                    videDans(c, col);
                    break;
                }
                std::size_t q = p_;
                const char marque = c.base == 16 ? 'x' : 'b';
                if (q + 1 < borne && t_[q] == '0' &&
                    std::tolower((unsigned char)t_[q + 1]) == marque)
                    q += 2;
                unsigned long long x = 0;
                const std::size_t debut = q;
                for (; q < borne; ++q) {
                    const int ch = std::tolower((unsigned char)t_[q]);
                    const int v = ch >= '0' && ch <= '9'   ? ch - '0'
                                  : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10
                                                           : 99;
                    if (v >= c.base) break;
                    x = x * (unsigned long long)c.base + (unsigned long long)v;
                }
                if (q == debut) return false;
                p_ = q;
                if (c.saute) break;
                ++col.n;
                // Un type signé relit les bits : 0xFF en « %xs8 » vaut -1.
                Int128 valeur = (Int128)x;
                switch (c.classe) {
                    case Classe::Int8: valeur = (signed char)x; break;
                    case Classe::Int16: valeur = (short)x; break;
                    case Classe::Int32: valeur = (int)x; break;
                    case Classe::Int64: valeur = (long long)x; break;
                    default: break;
                }
                if (classe64(c.classe)) col.exacts.push_back(valeur);
                else col.re.push_back(saturer((double)valeur, c.classe));
                break;
            }
            case Champ::Genre::Ensemble: {
                std::size_t q = p_;
                while (q < borne && !finDeLigne(q)) {
                    const std::size_t pas = dansEnsemble(c, q);
                    if (pas == 0) break;
                    q += pas;
                }
                if (q == p_) return false;
                deposer(c, col, t_.substr(p_, q - p_));
                p_ = q;
                break;
            }
            case Champ::Genre::Guillemets:
                if (t_[p_] == '"') {
                    std::string s;
                    std::size_t q = p_ + 1;
                    for (; q < t_.size(); ++q) {
                        if (t_[q] == '"') {
                            if (q + 1 < t_.size() && t_[q + 1] == '"') ++q;
                            else break;
                        }
                        s += t_[q];
                    }
                    if (c.largeur > 0) s = debutUnites(s, 0, (std::size_t)c.largeur);
                    deposer(c, col, s);
                    p_ = std::min(q + 1, t_.size());
                    break;
                }
                [[fallthrough]];
            default: {
                std::size_t q = finDuChamp(p_);
                // Un format de date qui a des espaces en lit autant.
                if (!separateur &&
                    (c.genre == Champ::Genre::Date || c.genre == Champ::Genre::Duree))
                    for (auto r = std::count(c.texte.begin(), c.texte.end(), ' '); r > 0; --r) {
                        while (blanc(q)) ++q;
                        q = finDuChamp(q);
                    }
                q = std::min(q, borne);
                deposer(c, col, t_.substr(p_, q - p_));
                p_ = q;
                break;
            }
        }
        separer();
        return true;
    }

    // Combien d'octets tient le caractère en Q, ou zéro s'il n'est pas de ceux
    // que « %[…] » prend.
    std::size_t dansEnsemble(const Champ& c, std::size_t q) const {
        const std::string un = debutUnites(t_, q, 1);
        for (char16_t u : versUnites(un))
            if ((c.ensemble.find(u) != std::u16string::npos) == c.exclu) return 0;
        return un.size();
    }

    static void deposer(const Champ& c, Colonne& col, const std::string& s) {
        if (c.saute) return;
        ++col.n;
        col.textes.push_back(s);
    }

    static Int128 entierDe(const std::string& chiffres, Classe classe) {
        Int128 x = 0;
        const bool negatif = chiffres[0] == '-';
        for (char ch : chiffres)
            if (ch >= '0' && ch <= '9' && x < ((Int128)1 << 100)) x = x * 10 + (ch - '0');
        if (negatif) x = -x;
        const Int128 un = 1;
        const Int128 mini = classe == Classe::Int64 ? -(un << 63) : (Int128)0;
        const Int128 maxi = classe == Classe::Int64 ? (un << 63) - 1 : (un << 64) - 1;
        return std::min(std::max(x, mini), maxi);
    }
};

// Un format de date qui lit un décalage : Z, x ou X hors des apostrophes.
bool porteDecalage(const std::string& format) {
    bool entre = false;
    for (char ch : format) {
        if (ch == '\'') entre = !entre;
        else if (!entre && (ch == 'Z' || ch == 'x' || ch == 'X')) return true;
    }
    return false;
}

Valeur colonneDe(Interpreteur& it, const Champ& c, Colonne& col, const Options& o) {
    const Dims d{(int)col.n, 1};
    auto textes = [&](bool enChaines) {
        Valeur r;
        if (enChaines) {
            r.classe = Classe::Chaine;
            r.dims = d;
            r.chaines = col.textes;
            return r;
        }
        r = Valeur::celluleDims(d);
        for (std::size_t k = 0; k < col.n; ++k) r.cellules[k] = Valeur::texte(col.textes[k]);
        return r;
    };
    auto convertir = [&](const char* fonction) {
        std::vector<Valeur> args{textes(false)};
        if (!c.texte.empty()) {
            args.push_back(Valeur::texte("InputFormat"));
            args.push_back(Valeur::texte(c.texte));
        }
        if (c.genre == Champ::Genre::Date && porteDecalage(c.texte)) {
            // textscan n'a pas d'option « TimeZone » : un décalage écrit dans
            // le texte ramène au temps universel.
            args.push_back(Valeur::texte("TimeZone"));
            args.push_back(Valeur::texte("UTC"));
        }
        if (col.n == 0) args.resize(1);
        return it.appeler(fonction, args, 1).at(0);
    };
    switch (c.genre) {
        case Champ::Genre::Nombre:
        case Champ::Genre::Base: {
            if (classe64(c.classe)) return valeurEntiers64(c.classe, d, col.exacts);
            Valeur r = Valeur::matriceDims(d);
            r.classe = c.classe;
            r.re = col.re;
            r.im = col.im;
            if (c.classe == Classe::Simple) {
                for (auto& x : r.re) x = (double)(float)x;
                for (auto& x : r.im) x = (double)(float)x;
            }
            return r;
        }
        case Champ::Genre::Caracteres: {
            const std::size_t n = (std::size_t)std::max(c.largeur, 1);
            Valeur r = Valeur::matriceDims({(int)col.n, (int)n});
            r.classe = Classe::Caractere;
            for (std::size_t i = 0; i < col.n; ++i) {
                const std::u16string u = versUnites(col.textes[i]);
                for (std::size_t j = 0; j < n && j < u.size(); ++j)
                    r.re[i + j * col.n] = (double)u[j];
            }
            return r;
        }
        case Champ::Genre::Date:
            // Une date illisible donne NaT, même si toutes le sont : une
            // erreur perdrait les autres colonnes.
            try {
                return convertir("datetime");
            } catch (const ErreurMatlab& e) {
                if (e.identifiant != "MATLAB:datetime:ParseErr") throw;
                return it.appeler("NaT", {Valeur::scalaire((double)col.n), Valeur::scalaire(1.0)},
                                  1).at(0);
            }
        case Champ::Genre::Duree: return convertir("duration");
        case Champ::Genre::Categorie: return it.appeler("categorical", {textes(false)}, 1).at(0);
        default: return textes(o.enChaines);
    }
}

std::vector<std::string> listeTextes(const Valeur& v) {
    std::vector<std::string> r;
    if (v.classe == Classe::Cellule) {
        for (const auto& c : v.cellules) r.push_back(c.versTexte());
    } else if (v.classe == Classe::Chaine) {
        r = v.chaines;
    } else if (!v.estVide()) {
        r.push_back(v.versTexte());
    }
    return r;
}

// « \t », « \n » écrits avec leur barre.
std::string sequences(const std::string& s) {
    std::string r;
    for (std::size_t k = 0; k < s.size(); ++k) {
        if (s[k] != '\\' || k + 1 >= s.size()) {
            r += s[k];
            continue;
        }
        switch (s[++k]) {
            case 'n': r += '\n'; break;
            case 't': r += '\t'; break;
            case 'r': r += '\r'; break;
            case 'b': r += '\b'; break;
            case '\\': r += '\\'; break;
            default: r += '\\'; r += s[k];
        }
    }
    return r;
}

std::vector<Valeur> fnTextscan(Interpreteur& it, Arguments args, int nargout) {
    if (args.empty()) erreur("MATLAB:minrhs", "Not enough input arguments.");
    const bool fichier = !args[0].estTexte() && !args[0].estChaine();
    std::size_t k = 1;
    std::string format = "%f";
    double n = std::numeric_limits<double>::infinity();
    static const std::set<std::string> noms = {
        "collectoutput", "commentstyle", "datelocale", "delimiter", "emptyvalue", "endofline",
        "expchars", "headerlines", "multipledelimsasone", "returnonerror", "treatasempty",
        "whitespace", "texttype"};
    auto minuscule = [](std::string s) {
        for (auto& c : s) c = (char)std::tolower((unsigned char)c);
        return s;
    };
    if (k < args.size() && (args[k].estTexte() || args[k].estChaine()) &&
        !noms.count(minuscule(args[k].versTexte()))) {
        if (!args[k].estVide()) format = args[k].versTexte();
        ++k;
    }
    if (k < args.size() && !args[k].estTexte() && !args[k].estChaine()) {
        if (!args[k].estVide() && args[k].scal() >= 0) n = args[k].scal();
        ++k;
    }
    Options o;
    for (; k < args.size(); k += 2) {
        const std::string nom = minuscule(args[k].versTexte());
        if (!noms.count(nom))
            erreur("MATLAB:textscan:UnknownOption",
                   "Unknown option '" + args[k].versTexte() + "'.");
        if (k + 1 >= args.size())
            erreur("MATLAB:textscan:ParamValuePairs", "Name-value arguments must come in pairs.");
        const Valeur& v = args[k + 1];
        const bool texte = v.estTexte() || v.estChaine();
        if (nom == "collectoutput") o.regroupe = v.vrai();
        else if (nom == "multipledelimsasone") o.delimiteursUnis = v.vrai();
        else if (nom == "returnonerror") o.rendSurErreur = v.vrai();
        else if (nom == "headerlines") o.entetes = (int)v.scal();
        else if (nom == "emptyvalue") o.vide = v.scal();
        else if (nom == "whitespace") o.blancs = sequences(v.versTexte());
        else if (nom == "expchars") o.exposants = v.versTexte();
        else if (nom == "commentstyle") o.commentaires = listeTextes(v);
        else if (nom == "treatasempty") o.commeVides = listeTextes(v);
        else if (nom == "texttype") o.enChaines = minuscule(v.versTexte()) == "string";
        else if (nom == "endofline") {
            const std::string f = sequences(v.versTexte());
            if (f != "\r\n") o.finsDeLigne = {f};
        } else if (nom == "delimiter") {
            // Plusieurs caractères entre apostrophes sont autant de
            // délimiteurs ; une cellule en donne qui ont plusieurs lettres.
            if (texte && v.nelem() > 0 && !v.estChaine()) {
                for (char c : sequences(v.versTexte())) o.delimiteurs.push_back({c});
            } else {
                for (const auto& d : listeTextes(v)) o.delimiteurs.push_back(sequences(d));
            }
        }
    }
    const std::vector<Champ> champs = lireFormat(sequences(format));
    std::string contenu;
    double depart = 0;
    bool entier = true;   // CONTENU va jusqu'à la fin du fichier
    Encodage encodage = Encodage::Utf8;
    // Le fichier se lit par blocs : ses octets y passent par un tableau de
    // nombres, huit fois plus gros qu'eux.
    auto completer = [&](std::size_t voulu) {
        const std::size_t bloc = 1 << 20;
        while (!entier && contenu.size() < voulu) {
            const std::size_t demande = std::min(bloc, voulu - contenu.size());
            const Valeur v = it.appeler("fread", {args[0], Valeur::ligne({1, (double)demande}),
                                                  Valeur::texte("uint8")}, 1).at(0);
            std::string lu(v.nelem(), '\0');
            for (std::size_t k = 0; k < lu.size(); ++k) lu[k] = (char)(unsigned char)v.re[k];
            // Hors UTF-8, un octet est un caractère.
            contenu += encodage == Encodage::Utf8 ? lu : decoder(lu, encodage);
            entier = lu.size() < demande;
        }
    };
    if (fichier) {
        depart = it.appeler("ftell", {args[0]}, 1).at(0).scal();
        encodage = encodageNomme(it.appeler("fopen", {args[0]}, 4).at(3).versTexte());
        entier = false;
        completer(std::isfinite(n) ? (std::size_t)1 << 16 : std::string::npos);
    } else {
        contenu = args[0].versTexte();
    }
    std::vector<Colonne> colonnes;
    std::size_t atteinte = 0;
    for (;;) {
        colonnes.assign(champs.size(), Colonne());
        Lecteur lecteur(contenu, o);
        try {
            atteinte = lecteur.lire(champs, n, colonnes);
        } catch (const ErreurMatlab&) {
            if (entier) throw;
        }
        // N rangées lues, et de la marge après la dernière : le début du
        // fichier suffit. Sinon on relit avec deux fois plus de texte.
        if (entier || (lecteur.rangees() >= n && atteinte + 256 < contenu.size())) break;
        completer(2 * contenu.size());
    }
    const bool toutLu = atteinte == contenu.size();
    // Dans le texte, des caractères ; dans le fichier, ses octets.
    if (!fichier || encodage != Encodage::Utf8)
        atteinte = compterUnites(contenu.substr(0, atteinte));
    if (fichier)
        it.appeler("fseek", {args[0], Valeur::scalaire(depart + (double)atteinte),
                             Valeur::texte("bof")}, 1);
    // Tout est lu : « feof » doit le dire, ce que fseek vient d'effacer.
    if (fichier && entier && toutLu)
        it.appeler("fread", {args[0], Valeur::scalaire(1)}, 1);
    std::vector<Valeur> sorties;
    for (std::size_t c = 0; c < champs.size(); ++c) {
        if (champs[c].saute) continue;
        Valeur v = colonneDe(it, champs[c], colonnes[c], o);
        if (o.regroupe && !sorties.empty() && sorties.back().classe == v.classe &&
            v.classe != Classe::Objet && sorties.back().dims[0] == v.dims[0])
            sorties.back() = concatener({sorties.back(), v}, 1);
        else
            sorties.push_back(v);
    }
    Valeur r = Valeur::celluleDims({1, (int)sorties.size()});
    for (std::size_t c = 0; c < sorties.size(); ++c) r.cellules[c] = sorties[c];
    if (nargout < 2) return {r};
    return {r, Valeur::scalaire(depart + (double)atteinte)};
}

}  // namespace

void enregistrerLectureTexte(Interpreteur& it) {
    it.enregistrer("textscan", fnTextscan, "es",
                   "textscan  Lit les colonnes d'un texte ou d'un fichier suivant un format.");
}

}  // namespace matlibre
