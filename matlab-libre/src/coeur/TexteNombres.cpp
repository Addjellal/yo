// TexteNombres.cpp — voir TexteNombres.h.
#include "matlibre/TexteNombres.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>

#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"

namespace matlibre {

using cplx = std::complex<double>;

const std::string texteManquant("\xFF\xFE\xFF");

// Un nombre, avec CHIFFRES significatifs s'il n'est pas entier.
static std::string texteReel(double x, int chiffres) {
    if (std::isnan(x)) return "NaN";
    if (std::isinf(x)) return x < 0 ? "-Inf" : "Inf";
    if (x == std::floor(x) && std::fabs(x) < 1e15) return formater("%.0f", x == 0 ? 0.0 : x);
    return formater("%.*g", chiffres, x);
}

Valeur enChaines(const Valeur& v) {
    if (v.classe == Classe::Chaine) return v;
    if (v.classe == Classe::Structure || v.classe == Classe::Objet ||
        v.classe == Classe::Fonction)
        erreur("MATLAB:invalidConversion",
               formater("Conversion to string from %s is not possible.", v.classeNom().c_str()));
    Valeur r;
    r.classe = Classe::Chaine;
    if (v.classe == Classe::Cellule) {
        r.dims = v.dims;
        for (const auto& c : v.cellules) {
            const Valeur t = enChaines(c);
            // Une case vide, [] ou '', est la chaîne vide.
            if (t.chaines.size() > 1)
                erreur("MATLAB:string:MustBeCellOfScalars",
                       "Each cell must contain a value that converts to a string scalar.");
            r.chaines.push_back(t.chaines.empty() ? std::string() : t.chaines[0]);
        }
        return r;
    }
    if (v.classe == Classe::Caractere) {
        // Une ligne de caractères, une chaîne ; '' est la chaîne vide.
        if (v.estVide() || v.estLigne()) return Valeur::chaine(v.versTexte());
        const std::size_t l = (std::size_t)v.dims[0], c = v.nelem() / l;
        r.dims = {(int)l, 1};
        r.chaines.assign(l, std::string(c, ' '));
        for (std::size_t j = 0; j < c; ++j)
            for (std::size_t i = 0; i < l; ++i) r.chaines[i][j] = (char)(int)v.re[i + j * l];
        return r;
    }
    r.dims = v.dims;
    const std::size_t n = v.nelem();
    r.chaines.resize(n);
    if (v.classe == Classe::Logique) {
        for (std::size_t k = 0; k < n; ++k) r.chaines[k] = v.re[k] != 0 ? "true" : "false";
        return r;
    }
    if (classe64(v.classe) && v.im.empty()) {
        for (std::size_t k = 0; k < n; ++k) r.chaines[k] = texteEntier(entierExact(v, k));
        return r;
    }
    // « Output format and precision equivalent to using num2str » : quatre
    // décimales au plus grand des nombres, cinq chiffres au moins ; c'est
    // ce qui écrit string([256 pi 8.9e-3]) "256" "3.141593" "0.0089".
    double plus = 0;
    for (double x : v.re)
        if (std::isfinite(x)) plus = std::max(plus, std::fabs(x));
    for (double x : v.im)
        if (std::isfinite(x)) plus = std::max(plus, std::fabs(x));
    int chiffres = 5;
    if (plus > 0) chiffres = std::clamp((int)std::floor(std::log10(plus)) + 5, 5, 16);
    for (std::size_t k = 0; k < n; ++k) {
        if (v.im.empty()) {
            // « Converted missing values, such as NaN, [...] display as
            // <missing>. »
            r.chaines[k] = std::isnan(v.re[k]) ? texteManquant : texteReel(v.re[k], chiffres);
        } else if (std::isnan(v.re[k]) || std::isnan(v.im[k])) {
            r.chaines[k] = texteManquant;
        } else {
            const double b = v.im[k];
            r.chaines[k] = texteReel(v.re[k], chiffres) + (std::signbit(b) ? "-" : "+") +
                           texteReel(std::fabs(b), chiffres) + "i";
        }
    }
    return r;
}

namespace {

// Lit un nombre réel de T à partir de P : signe, chiffres — des virgules
// peuvent séparer les milliers —, point, exposant, ou Inf et NaN.
bool lireReel(const std::string& t, std::size_t& p, double& x) {
    std::size_t q = p;
    double signe = 1;
    if (q < t.size() && (t[q] == '+' || t[q] == '-')) {
        if (t[q] == '-') signe = -1;
        ++q;
        while (q < t.size() && t[q] == ' ') ++q;
    }
    auto mot = [&](const char* m) {
        for (std::size_t k = 0; k < 3; ++k)
            if (q + k >= t.size() || std::tolower((unsigned char)t[q + k]) != m[k]) return false;
        return true;
    };
    if (mot("inf") || mot("nan")) {
        x = mot("inf") ? signe * std::numeric_limits<double>::infinity()
                       : std::numeric_limits<double>::quiet_NaN();
        p = q + 3;
        return true;
    }
    std::string net;
    bool chiffre = false, point = false;
    for (; q < t.size(); ++q) {
        const char c = t[q];
        if (c >= '0' && c <= '9') {
            chiffre = true;
            net += c;
        } else if (c == '.' && !point) {
            point = true;
            net += c;
        } else if (c == ',' && chiffre && !point) {
            continue;
        } else {
            break;
        }
    }
    if (!chiffre) return false;
    if (q < t.size() && std::string("eEdD").find(t[q]) != std::string::npos) {
        std::size_t e = q + 1;
        std::string exposant = "e";
        if (e < t.size() && (t[e] == '+' || t[e] == '-')) exposant += t[e++];
        const std::size_t debut = e;
        while (e < t.size() && t[e] >= '0' && t[e] <= '9') exposant += t[e++];
        if (e > debut) {
            net += exposant;
            q = e;
        }
    }
    x = signe * std::strtod(net.c_str(), nullptr);
    p = q;
    return true;
}

}  // namespace

bool nombreDeTexte(const std::string& entree, cplx& z) {
    std::size_t a = 0, b = entree.size();
    while (a < b && std::isspace((unsigned char)entree[a])) ++a;
    while (b > a && std::isspace((unsigned char)entree[b - 1])) --b;
    const std::string t = entree.substr(a, b - a);
    std::size_t p = 0;
    auto blancs = [&] {
        while (p < t.size() && t[p] == ' ') ++p;
    };
    auto unite = [&] {
        blancs();
        std::size_t q = p;
        if (q < t.size() && t[q] == '*') ++q;
        if (q < t.size() && (t[q] == 'i' || t[q] == 'j')) {
            p = q + 1;
            return true;
        }
        return false;
    };
    // Un terme : « 3.5 », « 2i », « -i ».
    auto terme = [&](double& x, bool& imaginaire) {
        blancs();
        if (lireReel(t, p, x)) {
            const std::size_t apres = p;
            imaginaire = unite();
            if (!imaginaire) p = apres;
            return true;
        }
        double signe = 1;
        if (p < t.size() && (t[p] == '+' || t[p] == '-')) signe = t[p++] == '-' ? -1 : 1;
        x = signe;
        imaginaire = unite();
        return imaginaire;
    };
    if (t.empty()) return false;
    double x = 0, y = 0;
    bool xi = false, yi = false;
    if (!terme(x, xi)) return false;
    blancs();
    if (p == t.size()) {
        z = xi ? cplx(0, x) : cplx(x, 0);
        return true;
    }
    if (t[p] != '+' && t[p] != '-') return false;
    if (!terme(y, yi) || xi == yi) return false;
    blancs();
    if (p != t.size()) return false;
    z = xi ? cplx(y, x) : cplx(x, y);
    return true;
}

Valeur nombresDeTextes(const std::vector<std::string>& t, const Dims& d) {
    Valeur r = Valeur::matriceDims(d, std::numeric_limits<double>::quiet_NaN());
    for (std::size_t k = 0; k < t.size() && k < r.re.size(); ++k) {
        cplx z;
        if (!nombreDeTexte(t[k], z)) continue;
        r.re[k] = z.real();
        if (z.imag() != 0 && r.im.empty()) r.im.assign(r.re.size(), 0.0);
        if (!r.im.empty()) r.im[k] = z.imag();
    }
    return r;
}

}  // namespace matlibre
