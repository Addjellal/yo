// FonctionsSpeciales.cpp — Bessel, Hankel, Airy, exponentielle intégrale et
// erfcx, pour des arguments réels ou complexes et un ordre réel.
//
// Tout part de K, calculé par son intégrale sur un chemin qui suit
// l'argument de z :
//     K_nu(z) e^z = integrale de 0 a l'infini de
//                   exp(-z (ch w - 1)) ch(nu w) w'(t) dt,  w = t - i arg(z) th(t)
// Le trapèze y converge exponentiellement, pour |arg z| <= pi. I vient de sa
// série, de son rapport I_{nu+1}/I_nu et du wronskien, ou du prolongement de
// K ; J, Y, les fonctions de Hankel et d'Airy viennent de I et de K.
// Formules : NIST Digital Library of Mathematical Functions, 10.25 à 10.34,
// 9.6 et 6.9.

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

using C = std::complex<double>;
constexpr double PI = 3.14159265358979323846;
const C I1(0.0, 1.0);

// e^{i pi x}, exact aux multiples de 1/2.
C phase(double x) {
    double r = std::fmod(x, 2.0);
    if (r > 1) r -= 2;
    if (r <= -1) r += 2;
    const double a = std::fabs(r);
    double c = a < 0.25 ? std::cos(PI * a)
               : a > 0.75 ? -std::cos(PI * (1 - a))
                          : std::sin(PI * (0.5 - a));
    double s = a > 0.5 ? std::sin(PI * (1 - a)) : std::sin(PI * a);
    return C(c, r < 0 ? -s : s);
}

bool fini(C z) { return std::isfinite(z.real()) && std::isfinite(z.imag()); }

// K_nu(z) e^z et K_{nu+1}(z) e^z, pour nu >= 0, z non nul et |arg z| <= pi.
struct PaireK { C k0, k1; };

PaireK besselKDirect(double nu, C z) {
    const double module = std::abs(z), theta = std::arg(z);
    const int pas = (int)std::floor(nu + 0.5);
    const double mu = nu - pas;
    const double bout = 2 * std::asinh(std::sqrt(40.0 / module));
    const int n = std::max(90, (int)std::ceil(bout / 0.05));
    const double h = bout / n;
    C k0 = 0.5, k1 = 0.5;
    k0 *= C(1, -theta);
    k1 *= C(1, -theta);
    for (int j = 1; j <= n; ++j) {
        const double t = j * h;
        const double th = std::tanh(t), ch = std::cosh(t);
        const C w(t, -theta * th);
        const C derivee(1, -theta / (ch * ch));
        const C demi = std::sinh(w * 0.5);
        const C e = std::exp(-2.0 * z * demi * demi) * derivee;
        k0 += e * std::cosh(mu * w);
        k1 += e * std::cosh((mu + 1) * w);
    }
    k0 *= h;
    k1 *= h;
    for (int j = 1; j <= pas; ++j) {
        const C suivant = k0 + 2.0 * (mu + j) / z * k1;
        k0 = k1;
        k1 = suivant;
        if (!fini(k1)) break;
    }
    return {k0, k1};
}

PaireK besselK(double nu, C z);

// I_nu(z) e^{-z}, pour nu >= 0 et Re z >= 0.
C besselI(double nu, C z) {
    const double module = std::abs(z);
    if (module == 0) return nu == 0 ? 1.0 : 0.0;
    if (module < 2 || module * module / 4 <= nu + 1) {
        const C q = z * z / 4.0;
        C terme = 1, somme = 1;
        for (int k = 1; k < 500; ++k) {
            terme *= q / (k * (nu + k));
            somme += terme;
            if (std::abs(terme) < 1e-17 * std::abs(somme)) break;
        }
        C devant;
        const double g = nu < 170 ? std::tgamma(nu + 1) : INFINITY;
        const double p = std::pow(module / 2, nu);
        if (std::isfinite(g) && p > 1e-290 && p < 1e290)
            devant = p / g * std::exp(C(0, nu * std::arg(z)));
        else
            devant = std::exp(nu * std::log(z / 2.0) - std::lgamma(nu + 1));
        return devant * somme * std::exp(-z);
    }
    if (module > 30 && nu * nu < module) {
        // K_nu(z e^{i pi}) = e^{-i nu pi} K_nu(z) - i pi I_nu(z), pour arg z <= 0.
        const bool haut = z.imag() > 0;
        const C s = haut ? std::conj(z) : z;
        const C oppose(-s.real(), s.imag() == 0 ? 0.0 : -s.imag());
        C r = (phase(-nu) * besselK(nu, s).k0 * std::exp(-2.0 * s) - besselKDirect(nu, oppose).k0) /
              (PI * I1);
        return haut ? std::conj(r) : r;
    }
    // I_{nu+1}/I_nu par sa fraction continue (Lentz), puis le wronskien.
    const double minuscule = 1e-290;
    C f = minuscule, c = f, d = 0;
    for (long k = 1; k < 20000000; ++k) {
        const C b = 2.0 * (nu + (double)k) / z;
        d = b + d;
        if (std::abs(d) < minuscule) d = minuscule;
        c = b + 1.0 / c;
        if (std::abs(c) < minuscule) c = minuscule;
        d = 1.0 / d;
        const C delta = c * d;
        f *= delta;
        if (std::abs(delta - 1.0) < 1e-16) break;
    }
    const PaireK k = besselK(nu, z);
    if (!fini(k.k1)) return 0.0;
    return 1.0 / (z * (k.k1 + f * k.k0));
}

// K par sa récurrence tant que K y domine : à gauche, pour un ordre élevé,
// c'est I qui domine, et le prolongement le dit.
PaireK besselK(double nu, C z) {
    if (z.real() >= 0 || nu < 0.5) return besselKDirect(nu, z);
    const C s = -z;
    const double sens = std::signbit(z.imag()) ? -1 : 1;
    const PaireK k = besselKDirect(nu, s);
    const C e = std::exp(-2.0 * s);
    const auto prolonger = [&](double ordre, C valeur) {
        return phase(-sens * ordre) * valeur * e - sens * PI * I1 * besselI(ordre, s);
    };
    return {prolonger(nu, k.k0), prolonger(nu + 1, k.k1)};
}

// K_nu(w) e^w, où w = -i z et z parcourt tout le plan coupé : arg w peut
// descendre jusqu'à -3 pi/2.
C hankelK(double nu, C z) {
    const C w(z.imag(), -z.real());
    const bool audela = z.real() < 0 && std::signbit(z.imag());
    if (!audela) return besselK(nu, w).k0;
    const C s = -w;
    return phase(nu) * besselK(nu, s).k0 * std::exp(-2.0 * s) + PI * I1 * besselI(nu, s);
}

// H1_nu(z) e^{-iz}, nu de signe quelconque.
C hankel1(double nu, C z) {
    const double a = std::fabs(nu);
    C h = 2.0 / (PI * I1) * phase(-a / 2) * hankelK(a, z);
    return nu < 0 ? phase(a) * h : h;    // H1_{-nu} = e^{i nu pi} H1_nu
}

// J_nu(z), multiplié par e^{-|Im z|} si REDUIT, pour nu >= 0.
C besselJ(double nu, C z, bool reduit) {
    if (std::signbit(z.imag())) return std::conj(besselJ(nu, std::conj(z), reduit));
    const C w(z.imag(), -z.real());
    const C e = reduit ? std::exp(C(0, w.imag())) : std::exp(w);
    return phase(nu / 2) * besselI(nu, w) * e;
}

C besselY(double nu, C z, bool reduit) {
    if (std::signbit(z.imag())) return std::conj(besselY(nu, std::conj(z), reduit));
    const C e = reduit ? std::exp(C(-2 * z.imag(), z.real())) : std::exp(C(-z.imag(), z.real()));
    const C h = hankel1(nu, z) * e;
    if (z.imag() == 0 && z.real() > 0) return h.imag();
    return -I1 * (h - besselJ(nu, z, reduit));
}

bool entier(double x) { return x == std::floor(x); }

// Les quatre fonctions, pour tout ordre réel ; GENRE vaut 'J', 'Y', 'I' ou 'K'.
C bessel(char genre, double nu, C z, bool reduit) {
    if (std::isnan(nu) || std::isnan(z.real()) || std::isnan(z.imag())) return std::nan("");
    const double a = std::fabs(nu), x = z.real();
    const bool reel = z.imag() == 0;
    if (std::isinf(x) && reel) {
        if (genre == 'J' || genre == 'Y') return 0.0;
        if (genre == 'K') return x > 0 ? C(0.0) : C(-INFINITY, 0);
        if (reduit) return 0.0;
        return x > 0 || std::fmod(a, 2) == 0 ? INFINITY : -INFINITY;
    }
    if (z == C(0.0)) {
        if (genre == 'K') return INFINITY;
        if (genre == 'Y') return -INFINITY;
        if (nu == 0) return 1.0;
        return nu > 0 || entier(nu) ? 0.0 : INFINITY;
    }
    if (genre == 'K') {
        C k = besselK(a, z).k0;
        if (!fini(k)) return x > 0 && reel ? C(INFINITY) : k;
        if (reel && x > 0) return reduit ? k.real() : k.real() * std::exp(-x);
        return reduit ? k : k * std::exp(-z);
    }
    if (genre == 'I') {
        const bool gauche = x < 0;
        const C s = gauche ? -z : z;
        C i = besselI(a, s) * (reduit ? std::exp(C(0, s.imag())) : std::exp(s));
        if (reel) i = besselI(a, s).real() * (reduit ? 1.0 : std::exp(s.real()));
        if (nu < 0 && !entier(nu)) {
            // I_{-nu} = I_nu + (2/pi) sin(nu pi) K_nu
            C k = besselK(a, s).k0 * std::exp(reduit ? -s - s.real() : -s);
            if (reel) k = k.real();
            i += 2 / PI * phase(a).imag() * k;
        }
        // I_nu(z e^{i pi}) = e^{i nu pi} I_nu(z), quel que soit le signe de nu.
        if (gauche) i *= std::signbit(z.imag()) ? phase(-nu) : phase(nu);
        return reel && entier(nu) ? C(i.real()) : i;
    }
    C r;
    if (nu >= 0 || (genre == 'J' && entier(nu))) {
        r = genre == 'J' ? besselJ(a, z, reduit) : besselY(a, z, reduit);
        if (nu < 0 && std::fmod(a, 2) != 0) r = -r;
    } else {
        const C p = phase(a);
        const C j = p.real() == 0 && genre == 'J' ? C(0.0) : besselJ(a, z, reduit);
        const C y = besselY(a, z, reduit);
        r = genre == 'J' ? p.real() * j - p.imag() * y
                         : p.imag() * j + (p.real() == 0 ? C(0.0) : p.real() * y);
    }
    if (reel && (x > 0 || (genre == 'J' && entier(nu)))) return r.real();
    return r;
}

// Ai(z) e^{zeta}, zeta = 2/3 z^{3/2}, et sa dérivée, pour |arg z| <= 2 pi/3.
C airyPrincipal(bool derivee, C z, C& zeta) {
    zeta = 2.0 / 3.0 * z * std::sqrt(z);
    if (std::abs(z) < 1e-30)
        return derivee ? -0.258819403792806798405 : 0.355028053887817239260;
    if (derivee) return -z / (PI * std::sqrt(3.0)) * besselK(2.0 / 3.0, zeta).k0;
    return std::sqrt(z / 3.0) / PI * besselK(1.0 / 3.0, zeta).k0;
}

C airyA(bool derivee, C z, C echelle) {
    C zeta;
    if (std::fabs(std::arg(z)) <= 2 * PI / 3) {
        const C a = airyPrincipal(derivee, z, zeta);    // qui pose zeta
        return a * std::exp(echelle - zeta);
    }
    // Ai(z) = -(w Ai(w z) + w^2 Ai(w^2 z)), w = e^{2 i pi/3}
    const C w = phase(2.0 / 3.0), v = std::conj(w);
    C a = airyPrincipal(derivee, w * z, zeta);
    a *= std::exp(echelle - zeta);
    C b = airyPrincipal(derivee, v * z, zeta);
    b *= std::exp(echelle - zeta);
    return derivee ? -(v * a + w * b) : -(w * a + v * b);
}

C airy(int k, C z, bool reduit) {
    if (std::isnan(z.real()) || std::isnan(z.imag())) return std::nan("");
    const bool derivee = k % 2 == 1;
    const C zeta = 2.0 / 3.0 * z * std::sqrt(z);
    C r;
    if (k < 2) {
        r = airyA(derivee, z, reduit ? zeta : C(0.0));
    } else {
        // Bi(z) = e^{i pi/6} Ai(z e^{2 i pi/3}) + e^{-i pi/6} Ai(z e^{-2 i pi/3})
        const C w = phase(2.0 / 3.0), v = std::conj(w);
        const C e = reduit ? C(-std::fabs(zeta.real())) : C(0.0);
        const C p = derivee ? phase(5.0 / 6.0) : phase(1.0 / 6.0);
        r = p * airyA(derivee, w * z, e) + std::conj(p) * airyA(derivee, v * z, e);
    }
    if (z.imag() == 0 && (k >= 2 || !reduit || z.real() >= 0)) return r.real();
    return r;
}

// E1(z), coupée le long des réels négatifs.
C exponentielleIntegrale(C z) {
    const double x = z.real(), module = std::abs(z);
    if (std::isnan(x) || std::isnan(z.imag())) return std::nan("");
    if (module == 0) return INFINITY;
    if (std::isinf(x) && z.imag() == 0) return x > 0 ? C(0.0) : C(-INFINITY, -PI);
    if (module <= 2 || (x < 0 && module + x < 1)) {
        C terme = 1, somme = 0;
        for (int k = 1; k < 5000; ++k) {
            terme *= -z / (double)k;
            somme += terme / (double)k;
            if (std::abs(terme) < 1e-17 * std::abs(somme) * k) break;
        }
        return -0.57721566490153286061 - std::log(z) - somme;
    }
    // e^{-z} / (z+1 - 1/(z+3 - 4/(z+5 - ...))), par Lentz.
    C b = z + 1.0, c = 1e290, d = 1.0 / b, f = d;
    for (int k = 1; k < 10000; ++k) {
        const double a = -(double)k * k;
        b += 2.0;
        d = 1.0 / (a * d + b);
        c = b + a / c;
        const C delta = c * d;
        f *= delta;
        if (std::abs(delta - 1.0) < 1e-16) break;
    }
    return f * std::exp(-z);
}

// exp(x^2) erfc(x), sans débordement.
double erfcReduite(double x) {
    if (std::isnan(x)) return x;
    if (x < 2) {
        // x^2 en deux morceaux : l'arrondi du carré serait multiplié par l'exponentielle.
        const double carre = x * x, reste = std::fma(x, x, -carre);
        if (carre > 709) return INFINITY;
        return std::exp(carre) * (1 + reste) * std::erfc(x);
    }
    if (std::isinf(x)) return 0.0;
    if (x > 1e8) return 1 / (x * std::sqrt(PI));
    // 1/sqrt(pi) / (x + (1/2)/(x + 1/(x + (3/2)/(x + ...)))), par Lentz.
    double f = x, c = x, d = 0;
    for (int k = 1; k < 5000; ++k) {
        d = 1 / (x + 0.5 * k * d);
        c = x + 0.5 * k / c;
        const double delta = c * d;
        f *= delta;
        if (std::fabs(delta - 1) < 1e-16) break;
    }
    return 1 / (std::sqrt(PI) * f);
}

// L'argument NOM(X) en nombres : une cellule, une structure, un objet ou une
// poignée n'en portent pas.
Valeur nombres(const Valeur& v, const char* nom) {
    if (v.classe == Classe::Chaine || v.classe == Classe::Cellule ||
        v.classe == Classe::Structure || v.classe == Classe::Objet || v.classe == Classe::Fonction)
        erreur("MATLAB:UndefinedFunction",
               formater("Undefined function '%s' for input arguments of this type.", nom));
    return v;
}

// L'option « scale » : 0 ou 1.
bool echelle(const std::vector<Valeur>& args, std::size_t rang, const char* nom) {
    if (args.size() <= rang) return false;
    const double e = argScalaire(args, rang, nom);
    if (e != 0 && e != 1)
        erreur(formater("MATLAB:%s:InvalidScale", nom), "Scale must be 0 or 1.");
    return e == 1;
}

std::vector<Valeur> appelBessel(const std::vector<Valeur>& args, char genre, const char* nom) {
    exigerArguments(args, 2, 3, nom);
    const bool reduit = echelle(args, 2, nom);
    return {diffuserComplexe(nombres(args[0], nom), nombres(args[1], nom),
                             [genre, reduit](double nu, double, double x, double y, double& a,
                                             double& b) {
                                 const C r = bessel(genre, nu, C(x, y), reduit);
                                 a = r.real();
                                 b = r.imag();
                             },
                             args[0].classe == Classe::Simple || args[1].classe == Classe::Simple
                                 ? Classe::Simple
                                 : Classe::Double)};
}

FONCTION(fnBesselj) { INUTILISE return appelBessel(args, 'J', "besselj"); }
FONCTION(fnBessely) { INUTILISE return appelBessel(args, 'Y', "bessely"); }
FONCTION(fnBesseli) { INUTILISE return appelBessel(args, 'I', "besseli"); }
FONCTION(fnBesselk) { INUTILISE return appelBessel(args, 'K', "besselk"); }

Classe simpleOuDouble(const Valeur& v) {
    return v.classe == Classe::Simple ? Classe::Simple : Classe::Double;
}

FONCTION(fnBesselh) {
    INUTILISE
    exigerArguments(args, 2, 4, "besselh");
    const double espece = args.size() > 2 ? argScalaire(args, 1, "besselh") : 1;
    if (espece != 1 && espece != 2)
        erreur("MATLAB:besselh:InvalidKind", "K must be 1 or 2.");
    const bool reduit = echelle(args, 3, "besselh");
    const Valeur z = nombres(args.size() > 2 ? args[2] : args[1], "besselh");
    return {diffuserComplexe(nombres(args[0], "besselh"), z,
                             [espece, reduit](double nu, double, double x, double y, double& a,
                                              double& b) {
                                 C s(x, y);
                                 if (s == C(0.0)) {
                                     a = std::nan("");
                                     b = std::nan("");
                                     return;
                                 }
                                 // H2(z) = conj(H1(conj z))
                                 if (espece == 2) s = std::conj(s);
                                 C h = hankel1(nu, s);
                                 if (!reduit) h *= std::exp(I1 * s);
                                 a = h.real();
                                 b = espece == 2 ? -h.imag() : h.imag();
                             },
                             simpleOuDouble(z))};
}

FONCTION(fnAiry) {
    INUTILISE
    exigerArguments(args, 1, 3, "airy");
    const double k = args.size() > 1 ? argScalaire(args, 0, "airy") : 0;
    if (k != 0 && k != 1 && k != 2 && k != 3)
        erreur("MATLAB:airy:InvalidK", "K must be 0, 1, 2, or 3.");
    const bool reduit = echelle(args, 2, "airy");
    const Valeur z = nombres(args.size() > 1 ? args[1] : args[0], "airy");
    return {diffuserComplexe(z, Valeur::scalaire(0),
                             [k, reduit](double x, double y, double, double, double& a,
                                         double& b) {
                                 const C r = airy((int)k, C(x, y), reduit);
                                 a = r.real();
                                 b = r.imag();
                             },
                             simpleOuDouble(z))};
}

FONCTION(fnExpint) {
    INUTILISE
    exigerArguments(args, 1, 1, "expint");
    return {diffuserComplexe(nombres(args[0], "expint"), Valeur::scalaire(0),
                             [](double x, double y, double, double, double& a, double& b) {
                                 const C r = exponentielleIntegrale(C(x, y));
                                 a = r.real();
                                 b = r.imag();
                             },
                             simpleOuDouble(args[0]))};
}

FONCTION(fnErfcx) {
    INUTILISE
    exigerArguments(args, 1, 1, "erfcx");
    return {appliquerReel(nombres(args[0], "erfcx"), [](double x) { return erfcReduite(x); })};
}

}  // namespace

void enregistrerFonctionsSpeciales(Interpreteur& it) {
    it.enregistrer("besselj", fnBesselj, "math", "besselj  Bessel de premiere espece.");
    it.enregistrer("bessely", fnBessely, "math", "bessely  Bessel de seconde espece.");
    it.enregistrer("besseli", fnBesseli, "math", "besseli  Bessel modifiee de premiere espece.");
    it.enregistrer("besselk", fnBesselk, "math", "besselk  Bessel modifiee de seconde espece.");
    it.enregistrer("besselh", fnBesselh, "math", "besselh  Fonctions de Hankel.");
    it.enregistrer("airy", fnAiry, "math", "airy  Fonctions d'Airy.");
    it.enregistrer("expint", fnExpint, "math", "expint  Exponentielle integrale E1.");
    it.enregistrer("erfcx", fnErfcx, "math", "erfcx  exp(x^2)*erfc(x), sans debordement.");
}

}  // namespace matlibre
