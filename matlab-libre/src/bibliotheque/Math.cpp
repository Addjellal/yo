// Math.cpp — fonctions mathématiques élémentaires, élément par élément.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <functional>
#include <cstdint>
#include <cstring>
#include <complex>

#include "matlibre/AlgebreLineaire.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/Unites.h"

namespace matlibre {
namespace {

using cplx = std::complex<double>;

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

Valeur appliquerComplexe(const Valeur& v, cplx (*f)(const cplx&)) {
    Valeur r = v;
    r.classe = (v.classe == Classe::Simple) ? Classe::Simple : Classe::Double;
    r.chaines.clear();
    r.assurerImaginaire();
    for (std::size_t k = 0; k < r.re.size(); ++k) {
        cplx z = f(cplx(v.re[k], v.im.empty() ? 0.0 : v.im[k]));
        r.re[k] = z.real();
        r.im[k] = z.imag();
    }
    r.compacter();
    return r;
}

Valeur numerique(const Valeur& v) {
    if (v.classe == Classe::Chaine) return versDouble(v);
    // Une cellule, une structure, un objet ou une poignee ne portent aucun
    // nombre : les laisser passer fabriquait une valeur dont « nelem »
    // annonce des elements que « re » n'a pas, et c'est son affichage qui
    // faisait tomber le programme.
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Objet || v.classe == Classe::Fonction)
        erreur("MATLAB:UndefinedFunction",
               "Undefined function for input arguments of type '" + v.classeNom() + "'.");
    return v;
}

// Applique f aux réels, g aux complexes ; bascule en complexe si besoin.
Valeur elementaire(const Valeur& brut, double (*f)(double), cplx (*g)(const cplx&),
                   bool (*besoinComplexe)(double)) {
    Valeur v = numerique(brut);
    if (v.estComplexe()) return appliquerComplexe(v, g);
    if (besoinComplexe) {
        for (double x : v.re)
            if (besoinComplexe(x)) return appliquerComplexe(v, g);
    }
    return appliquerReel(v, f);
}

bool negatif(double x) { return x < 0; }
bool horsUn(double x) { return x < -1 || x > 1; }
bool sousUn(double x) { return x < 1; }

// Le nom que voit l'utilisateur est celui de MATLAB : « fnGammaLn »
// devient « gammaln ». Le nom C++ passait tel quel dans le message
// (« Not enough input arguments to 'fnSin' »).
std::string nomMatlab(const char* nomFn) {
    std::string nom(nomFn + 2);
    for (char& c : nom) c = (char)std::tolower((unsigned char)c);
    return nom;
}

#define ELEMENTAIRE(nomFn, expr)                                     \
    FONCTION(nomFn) {                                                \
        INUTILISE                                                    \
        static const std::string nomVu = nomMatlab(#nomFn);          \
        exigerArguments(args, 1, 1, nomVu.c_str());                  \
        return {appliquerReel(numerique(args[0]),                    \
                              [](double x) { return (double)(expr); })}; \
    }

// La classe d'une partie ou d'un module : « single » le reste, le reste est
// en double. Les valeurs de R y sont arrondies.
static void classeDePartie(Valeur& r, Classe origine) {
    r.classe = origine == Classe::Simple ? Classe::Simple : Classe::Double;
    for (auto& x : r.re) x = saturer(x, r.classe);
}

FONCTION(fnAbs) {
    INUTILISE
    exigerArguments(args, 1, 1, "abs");
    const Valeur& v = numerique(args[0]);
    if (v.estComplexe()) {
        Valeur r = v;
        r.im.clear();
        for (std::size_t k = 0; k < r.re.size(); ++k) r.re[k] = std::hypot(v.re[k], v.im[k]);
        classeDePartie(r, v.classe);
        return {r};
    }
    // abs(intmin('int64')) sature à intmax, exactement.
    if (classe64(v.classe)) {
        std::vector<Int128> valeurs(v.re.size());
        for (std::size_t k = 0; k < valeurs.size(); ++k) {
            const Int128 x = entierExact(v, k);
            valeurs[k] = saturer128(x < 0 ? -x : x, v.classe);
        }
        return {valeurEntiers64(v.classe, v.dims, valeurs)};
    }
    return {appliquerReel(v, [](double x) { return std::fabs(x); })};
}

FONCTION(fnSign) {
    INUTILISE
    return {appliquerReel(numerique(args[0]),
                          [](double x) { return (double)((x > 0) - (x < 0)); })};
}

// La racine de la bibliothèque C, exacte sur les carrés parfaits. « std::sqrt »
// de la libc++ (macOS) passe par la forme polaire : sqrt(-36) y gagne une
// partie réelle de 3.7e-16.
static cplx racineComplexe(const cplx& z) {
    __extension__ _Complex double w;
    __real__ w = z.real();
    __imag__ w = z.imag();
    w = __builtin_csqrt(w);
    return {__real__ w, __imag__ w};
}

FONCTION(fnSqrt) {
    INUTILISE
    exigerArguments(args, 1, 1, "sqrt");
    return {elementaire(args[0], [](double x) { return std::sqrt(x); },
                        racineComplexe, negatif)};
}
FONCTION(fnExp) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::exp(x); },
                        [](const cplx& z) { return std::exp(z); }, nullptr)};
}
FONCTION(fnLog) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::log(x); },
                        [](const cplx& z) { return std::log(z); }, negatif)};
}
FONCTION(fnLog2) {
    exigerArguments(args, 1, 1, "log2");
    // Avec deux sorties, log2 rend la forme normalisee du flottant :
    // X = F * 2^E avec F dans [0.5, 1). C'est le « frexp » du C, que
    // MATLAB expose sous ce nom.
    if (nargout >= 2) {
        exigerNumerique(args[0], "log2");
        Valeur f = args[0];
        Valeur e = args[0];
        f.im.clear();
        e.im.clear();
        f.classe = Classe::Double;
        e.classe = Classe::Double;
        for (std::size_t k = 0; k < f.re.size(); ++k) {
            int exposant = 0;
            f.re[k] = std::frexp(args[0].re[k], &exposant);
            e.re[k] = (double)exposant;
        }
        return {f, e};
    }
    return {elementaire(args[0], [](double x) { return std::log2(x); },
                        [](const cplx& z) { return std::log(z) / std::log(cplx(2, 0)); },
                        negatif)};
}
FONCTION(fnLog10) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::log10(x); },
                        [](const cplx& z) { return std::log10(z); }, negatif)};
}
ELEMENTAIRE(fnLog1p, std::log1p(x))
ELEMENTAIRE(fnExpm1, std::expm1(x))
ELEMENTAIRE(fnSin, std::sin(x))
ELEMENTAIRE(fnCos, std::cos(x))
ELEMENTAIRE(fnTan, std::tan(x))
ELEMENTAIRE(fnSinh, std::sinh(x))
ELEMENTAIRE(fnCosh, std::cosh(x))
ELEMENTAIRE(fnTanh, std::tanh(x))
ELEMENTAIRE(fnAsinh, std::asinh(x))
ELEMENTAIRE(fnCot, 1.0 / std::tan(x))
ELEMENTAIRE(fnSec, 1.0 / std::cos(x))
ELEMENTAIRE(fnCsc, 1.0 / std::sin(x))
ELEMENTAIRE(fnCoth, 1.0 / std::tanh(x))
ELEMENTAIRE(fnSech, 1.0 / std::cosh(x))
ELEMENTAIRE(fnCsch, 1.0 / std::sinh(x))
ELEMENTAIRE(fnSind, std::sin(x * 3.14159265358979323846 / 180.0))
ELEMENTAIRE(fnCosd, std::cos(x * 3.14159265358979323846 / 180.0))
ELEMENTAIRE(fnTand, std::tan(x * 3.14159265358979323846 / 180.0))
ELEMENTAIRE(fnAsind, std::asin(x) * 180.0 / 3.14159265358979323846)
ELEMENTAIRE(fnAcosd, std::acos(x) * 180.0 / 3.14159265358979323846)
ELEMENTAIRE(fnAtand, std::atan(x) * 180.0 / 3.14159265358979323846)
ELEMENTAIRE(fnSecd, 1.0 / std::cos(x * 3.14159265358979323846 / 180.0))
ELEMENTAIRE(fnCscd, 1.0 / std::sin(x * 3.14159265358979323846 / 180.0))
ELEMENTAIRE(fnCotd, 1.0 / std::tan(x * 3.14159265358979323846 / 180.0))
ELEMENTAIRE(fnDeg2rad, x * 3.14159265358979323846 / 180.0)
ELEMENTAIRE(fnRad2deg, x * 180.0 / 3.14159265358979323846)
// L'arrondi d'un entier est lui-même : le refaire en double perdrait les
// derniers chiffres d'un int64.
ELEMENTAIRE(arrondiBas, std::floor(x))
ELEMENTAIRE(arrondiHaut, std::ceil(x))
ELEMENTAIRE(arrondiZero, std::trunc(x))
FONCTION(fnFloor) {
    if (!args.empty() && classeEntiere(args[0].classe)) return {args[0]};
    return arrondiBas(it, args, nargout);
}
FONCTION(fnCeil) {
    if (!args.empty() && classeEntiere(args[0].classe)) return {args[0]};
    return arrondiHaut(it, args, nargout);
}
FONCTION(fnFix) {
    if (!args.empty() && classeEntiere(args[0].classe)) return {args[0]};
    return arrondiZero(it, args, nargout);
}
ELEMENTAIRE(fnGammaLn, std::lgamma(x))
ELEMENTAIRE(fnGamma, std::tgamma(x))
ELEMENTAIRE(fnErf, std::erf(x))
ELEMENTAIRE(fnErfc, std::erfc(x))

FONCTION(fnAsin) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::asin(x); },
                        [](const cplx& z) { return std::asin(z); }, horsUn)};
}
FONCTION(fnAcos) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::acos(x); },
                        [](const cplx& z) { return std::acos(z); }, horsUn)};
}
FONCTION(fnAtan) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::atan(x); },
                        [](const cplx& z) { return std::atan(z); }, nullptr)};
}
FONCTION(fnAcosh) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::acosh(x); },
                        [](const cplx& z) { return std::acosh(z); }, sousUn)};
}
FONCTION(fnAtanh) {
    INUTILISE
    return {elementaire(args[0], [](double x) { return std::atanh(x); },
                        [](const cplx& z) { return std::atanh(z); }, horsUn)};
}

FONCTION(fnRound) {
    INUTILISE
    exigerArguments(args, 1, 2, "round");
    int chiffres = args.size() > 1 ? (int)args[1].scal() : 0;
    if (classeEntiere(args[0].classe) && args[0].im.empty()) {
        if (chiffres >= 0) return {args[0]};
        // round(X, -2) : à la centaine, sur les entiers eux-mêmes
        Int128 pas = 1;
        for (int k = 0; k < std::min(-chiffres, 25); ++k) pas *= 10;
        Valeur r = args[0];
        std::vector<Int128> exacts(r.re.size());
        for (std::size_t k = 0; k < exacts.size(); ++k)
            exacts[k] = saturer128(quotientArrondi(entierExact(args[0], k), pas) * pas, r.classe);
        if (classe64(r.classe)) return {valeurEntiers64(r.classe, r.dims, exacts)};
        for (std::size_t k = 0; k < exacts.size(); ++k) r.re[k] = (double)exacts[k];
        return {r};
    }
    double echelle = std::pow(10.0, chiffres);
    Valeur v = numerique(args[0]);
    Valeur r = appliquerReel(v, [echelle](double x) {
        double y = x * echelle;
        double a = (y < 0) ? -std::floor(-y + 0.5) : std::floor(y + 0.5);
        return a / echelle;
    });
    if (v.estComplexe()) {
        r.im = v.im;
        for (auto& x : r.im) {
            double y = x * echelle;
            x = ((y < 0) ? -std::floor(-y + 0.5) : std::floor(y + 0.5)) / echelle;
        }
    }
    return {r};
}

FONCTION(fnAtan2) {
    INUTILISE
    exigerArguments(args, 2, 2, "atan2");
    return {diffuser(numerique(args[0]), numerique(args[1]),
                     [](double y, double x) { return std::atan2(y, x); }, Classe::Double)};
}
FONCTION(fnAtan2d) {
    INUTILISE
    exigerArguments(args, 2, 2, "atan2d");
    return {diffuser(numerique(args[0]), numerique(args[1]),
                     [](double y, double x) {
                         return std::atan2(y, x) * 180.0 / 3.14159265358979323846;
                     },
                     Classe::Double)};
}

FONCTION(fnHypot) {
    INUTILISE
    exigerArguments(args, 2, 2, "hypot");
    return {diffuser(numerique(args[0]), numerique(args[1]),
                     [](double a, double b) { return std::hypot(a, b); }, Classe::Double)};
}

// mod et rem en double : le calcul de toujours, et le secours du calcul
// entier exact quand un opérande est un double fractionnaire.
static double modDouble(double x, double y) {
    if (y == 0) return x;
    double r = std::fmod(x, y);
    if (r != 0 && ((r < 0) != (y < 0))) r += y;
    // fmod(-4, 2) rend le zero negatif : MATLAB rend le zero tout court, et
    // 1/mod(-4,2) vaut donc plus l'infini, non moins.
    if (r == 0) return 0.0;
    return r;
}

static double remDouble(double x, double y) {
    if (y == 0) return std::nan("");
    double r = std::fmod(x, y);
    if (r == 0) return 0.0;   // jamais le zero negatif
    return r;
}

// mod et rem d'un int64 ou d'un uint64 se calculent sur 128 bits : un double
// ne tient pas leurs derniers chiffres. « mod(a,0) returns a » ; rem(a,0)
// est NaN, que la classe entière range en 0.
FONCTION(fnMod) {
    INUTILISE
    exigerArguments(args, 2, 2, "mod");
    const Valeur a = numerique(args[0]), b = numerique(args[1]);
    const Classe cr = classeResultat(args[0], args[1], "mod");
    if (classe64(cr) && a.im.empty() && b.im.empty())
        return {diffuser64(a, b, cr,
                           [](const OperandeEntier& x, const OperandeEntier& y, Int128& r) {
                               if (!x.entier || !y.entier) return false;
                               if (y.n == 0) {
                                   r = x.n;
                                   return true;
                               }
                               r = x.n % y.n;
                               if (r != 0 && ((r < 0) != (y.n < 0))) r += y.n;
                               return true;
                           },
                           modDouble)};
    return {diffuser(a, b, modDouble, cr)};
}

FONCTION(fnRem) {
    INUTILISE
    exigerArguments(args, 2, 2, "rem");
    const Valeur a = numerique(args[0]), b = numerique(args[1]);
    const Classe cr = classeResultat(args[0], args[1], "rem");
    if (classe64(cr) && a.im.empty() && b.im.empty())
        return {diffuser64(a, b, cr,
                           [](const OperandeEntier& x, const OperandeEntier& y, Int128& r) {
                               if (!x.entier || !y.entier) return false;
                               r = y.n == 0 ? 0 : x.n % y.n;
                               return true;
                           },
                           remDouble)};
    return {diffuser(a, b, remDouble, cr)};
}

// idivide : la division entière, arrondie vers zéro par défaut ('fix'). La
// page de MathWorks fixe les opérandes permis : deux tableaux de la même
// classe entière, ou un entier et un double scalaire — « but not int64 or
// uint64 ». Le quotient se calcule exactement sur 128 bits, l'arrondi
// choisi une fois pour toutes, avant la boucle.
FONCTION(fnIdivide) {
    INUTILISE
    exigerArguments(args, 2, 3, "idivide");
    Arrondi mode = Arrondi::Zero;
    if (args.size() > 2) {
        const std::string m = args[2].versTexte();
        if (m == "fix") mode = Arrondi::Zero;
        else if (m == "round") mode = Arrondi::Proche;
        else if (m == "floor") mode = Arrondi::Bas;
        else if (m == "ceil") mode = Arrondi::Haut;
        else
            erreur("MatLibre:idivide:arrondiInconnu",
                   "Invalid rounding option. Use 'fix', 'round', 'floor', or 'ceil'.");
    }
    const Valeur& a = args[0];
    const Valeur& b = args[1];
    const bool entierA = classeEntiere(a.classe), entierB = classeEntiere(b.classe);
    if (!entierA && !entierB)
        erreur("MatLibre:idivide:entierRequis",
               "At least one input must belong to an integer class.");
    if (a.estComplexe() || b.estComplexe())
        erreur("MatLibre:idivide:complexe", "Complex integer division is not supported.");
    if (!entierA || !entierB) {
        const Valeur& autre = entierA ? b : a;
        const Valeur& entier = entierA ? a : b;
        if (autre.classe != Classe::Double || !autre.estScalaire())
            erreur("MatLibre:idivide:operandes",
                   "Inputs must belong to the same integer class, or one of them must be a "
                   "scalar double.");
        if (classe64(entier.classe))
            erreur("MatLibre:idivide:double64",
                   "A scalar double cannot be combined with int64 or uint64 in idivide.");
    }
    const Classe cr = classeResultat(a, b, "idivide");
    return {diffuser64(a, b, cr,
                       [mode](const OperandeEntier& x, const OperandeEntier& y, Int128& r) {
                           if (!x.entier || !y.entier) return false;
                           r = diviserEntier(x.n, y.n, mode);
                           return true;
                       },
                       [mode](double x, double y) {
                           const double q = x / y;
                           if (mode == Arrondi::Haut) return std::ceil(q);
                           if (mode == Arrondi::Bas) return std::floor(q);
                           if (mode == Arrondi::Proche) return std::round(q);
                           return std::trunc(q);
                       })};
}

FONCTION(fnPowerFn) {
    INUTILISE
    exigerArguments(args, 2, 2, "power");
    return {operationBinaire(".^", args[0], args[1])};
}
FONCTION(fnMpower) { INUTILISE return {operationBinaire("^", args[0], args[1])}; }
FONCTION(fnPlus) { INUTILISE return {operationBinaire("+", args[0], args[1])}; }
FONCTION(fnMinus) { INUTILISE return {operationBinaire("-", args[0], args[1])}; }
FONCTION(fnTimes) { INUTILISE return {operationBinaire(".*", args[0], args[1])}; }
FONCTION(fnMtimes) { INUTILISE return {operationBinaire("*", args[0], args[1])}; }
FONCTION(fnRdivide) { INUTILISE return {operationBinaire("./", args[0], args[1])}; }
FONCTION(fnLdivide) { INUTILISE return {operationBinaire(".\\", args[0], args[1])}; }
FONCTION(fnMrdivide) { INUTILISE return {operationBinaire("/", args[0], args[1])}; }
FONCTION(fnMldivide) { INUTILISE return {operationBinaire("\\", args[0], args[1])}; }
FONCTION(fnUminus) { INUTILISE return {operationUnaire("-", args[0])}; }
FONCTION(fnUplus) { INUTILISE return {args[0]}; }
FONCTION(fnNot) { INUTILISE return {operationUnaire("~", args[0])}; }
FONCTION(fnAnd) { INUTILISE return {operationBinaire("&", args[0], args[1])}; }
FONCTION(fnOr) { INUTILISE return {operationBinaire("|", args[0], args[1])}; }
FONCTION(fnXor) {
    INUTILISE
    return {diffuser(args[0], args[1],
                     [](double x, double y) { return (double)((x != 0) != (y != 0)); },
                     Classe::Logique, true)};
}
FONCTION(fnEq) { INUTILISE return {operationBinaire("==", args[0], args[1])}; }
FONCTION(fnNe) { INUTILISE return {operationBinaire("~=", args[0], args[1])}; }
FONCTION(fnLt) { INUTILISE return {operationBinaire("<", args[0], args[1])}; }
FONCTION(fnLe) { INUTILISE return {operationBinaire("<=", args[0], args[1])}; }
FONCTION(fnGt) { INUTILISE return {operationBinaire(">", args[0], args[1])}; }
FONCTION(fnGe) { INUTILISE return {operationBinaire(">=", args[0], args[1])}; }

FONCTION(fnReal) {
    INUTILISE
    Valeur r = numerique(args[0]);
    r.im.clear();
    return {r};
}
FONCTION(fnImag) {
    INUTILISE
    Valeur v = numerique(args[0]);
    Valeur r = v;
    if (v.im.empty()) std::fill(r.re.begin(), r.re.end(), 0.0);
    else r.re = v.im;
    r.im.clear();
    classeDePartie(r, v.classe);
    return {r};
}
FONCTION(fnConj) {
    INUTILISE
    Valeur r = numerique(args[0]);
    for (auto& x : r.im) x = -x;
    return {r};
}
FONCTION(fnAngle) {
    INUTILISE
    Valeur v = numerique(args[0]);
    Valeur r = v;
    for (std::size_t k = 0; k < r.re.size(); ++k)
        r.re[k] = std::atan2(v.im.empty() ? 0.0 : v.im[k], v.re[k]);
    r.im.clear();
    classeDePartie(r, v.classe);
    return {r};
}

FONCTION(fnIsnan) {
    INUTILISE
    Valeur v = numerique(args[0]);
    Valeur r = v;
    r.classe = Classe::Logique;
    for (std::size_t k = 0; k < r.re.size(); ++k)
        r.re[k] = (std::isnan(v.re[k]) || (!v.im.empty() && std::isnan(v.im[k]))) ? 1 : 0;
    r.im.clear();
    return {r};
}
FONCTION(fnIsinf) {
    INUTILISE
    Valeur v = numerique(args[0]);
    Valeur r = v;
    r.classe = Classe::Logique;
    for (std::size_t k = 0; k < r.re.size(); ++k)
        r.re[k] = (std::isinf(v.re[k]) || (!v.im.empty() && std::isinf(v.im[k]))) ? 1 : 0;
    r.im.clear();
    return {r};
}
FONCTION(fnIsfinite) {
    INUTILISE
    Valeur v = numerique(args[0]);
    Valeur r = v;
    r.classe = Classe::Logique;
    for (std::size_t k = 0; k < r.re.size(); ++k)
        r.re[k] = (std::isfinite(v.re[k]) && (v.im.empty() || std::isfinite(v.im[k]))) ? 1 : 0;
    r.im.clear();
    return {r};
}

// -------------------------------------------------------- arithmétique entière

FONCTION(fnGcd) {
    exigerArguments(args, 2, 2, "gcd");
    // [G,U,V] = GCD(A,B) rend en plus les coefficients de Bezout :
    // U*A + V*B = G. L'algorithme d'Euclide etendu les donne sans frais.
    if (nargout >= 2) {
        exigerNumerique(args[0], "gcd");
        exigerNumerique(args[1], "gcd");
        auto bezout = [](double da, double db, double& u, double& v) {
            long long a = (long long)da, b = (long long)db;
            long long u0 = 1, u1 = 0, v0 = 0, v1 = 1;
            long long x = a, y = b;
            while (y != 0) {
                long long q = x / y;
                long long r = x - q * y;
                x = y;
                y = r;
                long long ut = u0 - q * u1;
                u0 = u1;
                u1 = ut;
                long long vt = v0 - q * v1;
                v0 = v1;
                v1 = vt;
            }
            if (x < 0) { x = -x; u0 = -u0; v0 = -v0; }
            u = (double)u0;
            v = (double)v0;
            return (double)x;
        };
        Classe classe = classeResultat(args[0], args[1], "gcd");
        Valeur g = diffuser(args[0], args[1],
                            [&](double a, double b) {
                                double u, v;
                                return bezout(a, b, u, v);
                            },
                            classe);
        Valeur u = diffuser(args[0], args[1],
                            [&](double a, double b) {
                                double cu, cv;
                                bezout(a, b, cu, cv);
                                return cu;
                            },
                            classe);
        Valeur v = diffuser(args[0], args[1],
                            [&](double a, double b) {
                                double cu, cv;
                                bezout(a, b, cu, cv);
                                return cv;
                            },
                            classe);
        return {g, u, v};
    }
    return {diffuser(args[0], args[1],
                     [](double a, double b) {
                         long long x = (long long)std::llabs((long long)a);
                         long long y = (long long)std::llabs((long long)b);
                         while (y) {
                             long long t = x % y;
                             x = y;
                             y = t;
                         }
                         return (double)x;
                     },
                     classeResultat(args[0], args[1], "gcd"))};
}

FONCTION(fnLcm) {
    INUTILISE
    exigerArguments(args, 2, 2, "lcm");
    return {diffuser(args[0], args[1],
                     [](double a, double b) {
                         long long x = std::llabs((long long)a), y = std::llabs((long long)b);
                         if (!x || !y) return 0.0;
                         long long g = x, h = y;
                         while (h) {
                             long long t = g % h;
                             g = h;
                             h = t;
                         }
                         return (double)(x / g * y);
                     },
                     classeResultat(args[0], args[1], "lcm"))};
}

FONCTION(fnFactorial) {
    INUTILISE
    return {appliquerReel(numerique(args[0]),
                          [](double x) { return std::tgamma(std::floor(x) + 1.0); })};
}

FONCTION(fnNchoosek) {
    INUTILISE
    exigerArguments(args, 2, 2, "nchoosek");
    exigerNumerique(args[0], "nchoosek");
    exigerNumerique(args[1], "nchoosek");
    if (args[0].nelem() > 1) {
        // Toutes les combinaisons de k éléments.
        int n = (int)args[0].nelem(), k = (int)args[1].scal();
        if (args[1].scal() != std::floor(args[1].scal()) || k < 0 || k > n)
            erreur("MATLAB:nchoosek:InvalidArg",
                   "K must be an integer between 0 and N.");
        std::vector<int> indices((std::size_t)k);
        for (int i = 0; i < k; ++i) indices[(std::size_t)i] = i;
        std::vector<std::vector<double>> lignes;
        if (k >= 0 && k <= n) {
            for (;;) {
                std::vector<double> ligne;
                for (int i = 0; i < k; ++i)
                    ligne.push_back(args[0].re[(std::size_t)indices[(std::size_t)i]]);
                lignes.push_back(ligne);
                int i = k - 1;
                while (i >= 0 && indices[(std::size_t)i] == n - k + i) --i;
                if (i < 0) break;
                ++indices[(std::size_t)i];
                for (int j = i + 1; j < k; ++j)
                    indices[(std::size_t)j] = indices[(std::size_t)j - 1] + 1;
            }
        }
        Valeur r = Valeur::matrice((int)lignes.size(), k);
        for (std::size_t i = 0; i < lignes.size(); ++i)
            for (int j = 0; j < k; ++j)
                r.re[i + (std::size_t)j * lignes.size()] = lignes[i][(std::size_t)j];
        return {r};
    }
    double n = argScalaire(args, 0, "nchoosek"), k = argScalaire(args, 1, "nchoosek");
    // Le coefficient binomial n'est defini que pour 0 <= K <= N entiers.
    // Ailleurs, la formule par les gammas rendait zero — un nombre qu'on
    // peut croire, alors qu'il n'y a rien a compter.
    if (n != std::floor(n) || k != std::floor(k) || n < 0 || k < 0 || k > n)
        erreur("MATLAB:nchoosek:InvalidArg",
               "K must be an integer between 0 and N.");
    double r = std::round(std::exp(std::lgamma(n + 1) - std::lgamma(k + 1) -
                                   std::lgamma(n - k + 1)));
    return {Valeur::scalaire(r)};
}

FONCTION(fnPrimes) {
    INUTILISE
    long long n = (long long)argScalaire(args, 0, "primes");
    std::vector<bool> crible((std::size_t)std::max(0LL, n + 1), true);
    std::vector<double> sortie;
    for (long long p = 2; p <= n; ++p) {
        if (!crible[(std::size_t)p]) continue;
        sortie.push_back((double)p);
        for (long long q = p * p; q <= n; q += p) crible[(std::size_t)q] = false;
    }
    return {Valeur::ligne(sortie)};
}

FONCTION(fnIsprime) {
    INUTILISE
    return {appliquerClasse(appliquerReel(numerique(args[0]),
                                          [](double x) {
                                              long long n = (long long)x;
                                              if (n < 2) return 0.0;
                                              for (long long d = 2; d * d <= n; ++d)
                                                  if (n % d == 0) return 0.0;
                                              return 1.0;
                                          }),
                            Classe::Logique)};
}

FONCTION(fnFactor) {
    INUTILISE
    exigerArguments(args, 1, 1, "factor");
    exigerNumerique(args[0], "factor");
    // Ce qui n'est pas un entier positif n'a pas de decomposition. Sans ce
    // controle, factor(2.5) rendait 2 et factor(0) rendait la liste vide,
    // dont le produit vaut un : deux reponses vraisemblables et fausses.
    if (args[0].nelem() != 1)
        erreur("MATLAB:factor:needPositiveInteger",
               "Input must be a positive integer scalar.");
    double x = args[0].re[0];
    if (!std::isfinite(x) || x < 1 || x != std::floor(x) || x > 9.007199254740992e15)
        erreur("MATLAB:factor:needPositiveInteger",
               "Input must be a positive integer scalar.");
    long long n = (long long)x;
    std::vector<double> f;
    for (long long d = 2; d * d <= n; ++d)
        while (n % d == 0) {
            f.push_back((double)d);
            n /= d;
        }
    // Ce qui reste apres la racine est premier : s'il ne l'etait pas, il
    // porterait un facteur sous la racine, deja retire.
    if (n > 1) f.push_back((double)n);
    return {Valeur::ligne(f)};
}

FONCTION(fnNthroot) {
    INUTILISE
    exigerArguments(args, 2, 2, "nthroot");
    // Une cellule, une structure ou une poignée ne portent pas de nombres :
    // la boucle ci-dessous lisait « re » au-delà de sa fin (plantage,
    // outils/eprouverNatives.sh), et un N vide faisait déborder nelem() - 1.
    exigerNumerique(args[0], "nthroot");
    exigerNumerique(args[1], "nthroot");
    if (args[1].nelem() == 0 && args[0].nelem() > 0)
        erreur("MATLAB:dimagree", "Matrix dimensions must agree.");
    // NTHROOT rend la racine reelle. Un negatif n'en a une que si N est
    // impair : sinon std::pow rendait NaN, ce qui ressemble a un resultat
    // et n'en est pas un. MATLAB refuse, et dit pourquoi.
    for (std::size_t k = 0; k < args[0].nelem(); ++k) {
        double x = args[0].re[k];
        double n = args[1].re[std::min(k, args[1].nelem() - 1)];
        if (x < 0 && (n == std::floor(n) ? std::fmod(n, 2.0) == 0.0 : true))
            erreur("MATLAB:nthroot:negativeXevenN",
                   "If X is negative, N must be an odd integer.");
    }
    return {diffuser(args[0], args[1],
                     [](double x, double n) {
                         if (x < 0 && std::fmod(n, 2.0) == 1.0)
                             return -std::pow(-x, 1.0 / n);
                         return std::pow(x, 1.0 / n);
                     },
                     Classe::Double)};
}

// ----------------------------------------------------------------- bits
//
// Les opérations sur les bits se font dans un type entier : celui des
// opérandes, ou, pour des doubles, le type supposé (« assumedtype ») —
// 'uint64' par défaut : « If A is a double array, and assumedtype is not
// specified, then MATLAB treats A as an unsigned 64-bit integer ». Un double
// doit alors porter un entier de ce type. Un entier signé s'y écrit en
// complément à deux. Les calculs se font sur les valeurs exactes, sur 128
// bits : un int64 ou un uint64 garde ses 64 bits.

namespace {

struct TypeBits {
    Classe classe = Classe::UInt64;
    int largeur = 64;
    bool signe = false;
    Int128 bas = 0, haut = 0;   // les bornes du type
};

TypeBits typeBits(Classe c) {
    TypeBits t;
    t.classe = c;
    switch (c) {
        case Classe::Int8: case Classe::UInt8: t.largeur = 8; break;
        case Classe::Int16: case Classe::UInt16: t.largeur = 16; break;
        case Classe::Int32: case Classe::UInt32: t.largeur = 32; break;
        default: t.largeur = 64; break;
    }
    t.signe = c == Classe::Int8 || c == Classe::Int16 || c == Classe::Int32 ||
              c == Classe::Int64;
    const Int128 grand = (Int128)1 << 100;
    t.bas = saturer128(-grand, c);
    t.haut = saturer128(grand, c);
    return t;
}

// Le type supposé, nommé : les huit classes entières, et elles seules.
Classe classeSupposee(const Valeur& v, const char* fonction) {
    static const std::pair<const char*, Classe> noms[] = {
        {"int8", Classe::Int8},     {"uint8", Classe::UInt8},   {"int16", Classe::Int16},
        {"uint16", Classe::UInt16}, {"int32", Classe::Int32},   {"uint32", Classe::UInt32},
        {"int64", Classe::Int64},   {"uint64", Classe::UInt64}};
    if (v.estTexte() || v.estChaine()) {
        const std::string nom = v.versTexte();
        for (const auto& n : noms)
            if (nom == n.first) return n.second;
    }
    erreur(std::string("MatLibre:") + fonction + ":typeSuppose",
           "ASSUMEDTYPE must be 'int8', 'uint8', 'int16', 'uint16', 'int32', 'uint32', "
           "'int64', or 'uint64'.");
}

// Le type d'une opération sur A (et B) : la classe entière des opérandes,
// ou le type supposé SUPPOSE (nul : 'uint64') pour des doubles. Un entier
// n'admet que son propre type supposé.
TypeBits typeOperation(Classe classe, const Valeur* suppose, const char* fonction) {
    if (classeEntiere(classe)) {
        if (suppose && classeSupposee(*suppose, fonction) != classe)
            erreur(std::string("MatLibre:") + fonction + ":typeSuppose",
                   "ASSUMEDTYPE must match the integer class of the input.");
        return typeBits(classe);
    }
    return typeBits(suppose ? classeSupposee(*suppose, fonction) : Classe::UInt64);
}

// L'élément K de V, comme entier du type T : exact pour un entier ; un
// double doit être un entier dans les bornes du type.
Int128 entierDuType(const Valeur& v, std::size_t k, const TypeBits& t, const char* fonction) {
    if (classeEntiere(v.classe)) return entierExact(v, k);
    const OperandeEntier o = operandeDouble(v.re.empty() ? 0.0 : v.re[k]);
    if (!o.entier || o.n < t.bas || o.n > t.haut)
        erreur(std::string("MatLibre:") + fonction + ":horsType",
               "Double inputs must have integer values in the range of ASSUMEDTYPE.");
    return o.n;
}

// Ramène un motif de bits à la largeur du type, et le lit en complément à
// deux si le type est signé : les bits qui débordent sont perdus.
Int128 tronquer(Int128 x, const TypeBits& t) {
    const UInt128 masque = ((UInt128)1 << t.largeur) - 1;
    const UInt128 motif = (UInt128)x & masque;
    if (t.signe && (motif >> (t.largeur - 1)) & 1) return (Int128)motif - ((Int128)1 << t.largeur);
    return (Int128)motif;
}

// Le résultat, de la classe de sortie : la classe entière (exacte pour un
// int64), ou un double.
Valeur resultatBits(Classe sortie, const Dims& dims, const std::vector<Int128>& valeurs) {
    if (classeEntiere(sortie)) {
        Valeur r = valeurEntiers64(sortie, dims, valeurs);
        r.normaliserDims();
        return r;
    }
    Valeur r = Valeur::matriceDims(dims);
    for (std::size_t k = 0; k < valeurs.size(); ++k) r.re[k] = (double)valeurs[k];
    r.normaliserDims();
    return r;
}

// bitand, bitor, bitxor : A et B de même type, ou l'un double ; le
// résultat est de la classe entière, ou double pour deux doubles.
Valeur operationBits(std::vector<Valeur>& args, const char* fonction,
                     Int128 (*f)(Int128, Int128)) {
    exigerArguments(args, 2, 3, fonction);
    exigerNumerique(args[0], fonction);
    exigerNumerique(args[1], fonction);
    const Valeur& a = args[0];
    const Valeur& b = args[1];
    const Classe sortie = classeResultat(a, b, fonction);
    const TypeBits t = typeOperation(sortie, args.size() > 2 ? &args[2] : nullptr, fonction);
    const Dims rd = dimsDiffusees(a.dims, b.dims);
    std::vector<Int128> valeurs(produitDims(rd));
    for (std::size_t k = 0; k < valeurs.size(); ++k)
        valeurs[k] = f(entierDuType(a, indexDiffuse(k, rd, a.dims), t, fonction),
                       entierDuType(b, indexDiffuse(k, rd, b.dims), t, fonction));
    return resultatBits(classeEntiere(sortie) ? sortie : Classe::Double, rd, valeurs);
}

}  // namespace

// Sur des entiers en complément à deux, les opérations de 128 bits rendent
// le motif juste : bitand(-5, 6, 'int8') vaut 2, bitor -1, bitxor -3.
FONCTION(fnBitand) {
    INUTILISE
    return {operationBits(args, "bitand", [](Int128 x, Int128 y) { return x & y; })};
}
FONCTION(fnBitor) {
    INUTILISE
    return {operationBits(args, "bitor", [](Int128 x, Int128 y) { return x | y; })};
}
FONCTION(fnBitxor) {
    INUTILISE
    return {operationBits(args, "bitxor", [](Int128 x, Int128 y) { return x ^ y; })};
}

// bitshift(A,K) décale de K bits vers la gauche, de -K vers la droite. À
// gauche, « Any overflow bits are truncated » et le bit de signe n'est pas
// gardé (bitshift(6,5,'int8') vaut -64) ; à droite, le décalage est
// arithmétique : il arrondit vers moins l'infini.
FONCTION(fnBitshift) {
    INUTILISE
    exigerArguments(args, 2, 3, "bitshift");
    exigerNumerique(args[0], "bitshift");
    exigerNumerique(args[1], "bitshift");
    const Valeur& a = args[0];
    const Valeur& k = args[1];
    const Classe sortie = classeEntiere(a.classe) ? a.classe : Classe::Double;
    const TypeBits t = typeOperation(a.classe, args.size() > 2 ? &args[2] : nullptr, "bitshift");
    const Dims rd = dimsDiffusees(a.dims, k.dims);
    std::vector<Int128> valeurs(produitDims(rd));
    for (std::size_t i = 0; i < valeurs.size(); ++i) {
        const Int128 x = entierDuType(a, indexDiffuse(i, rd, a.dims), t, "bitshift");
        const OperandeEntier d = operandeEntier(k, indexDiffuse(i, rd, k.dims));
        if (!d.entier)
            erreur("MatLibre:bitshift:decalage", "K must be an integer.");
        if (d.n >= t.largeur) valeurs[i] = 0;
        else if (d.n >= 0) valeurs[i] = tronquer((Int128)((UInt128)x << (int)d.n), t);
        else if (d.n <= -t.largeur) valeurs[i] = x < 0 ? -1 : 0;
        else valeurs[i] = x >> (int)(-d.n);   // arithmétique : vers moins l'infini
    }
    return {resultatBits(sortie, rd, valeurs)};
}

// Le rang d'un bit se compte a partir de un, pour le bit de poids
// faible : bitget(5,1) vaut 1 et bitget(5,3) vaut 1, puisque cinq s'ecrit
// 101. Il va de 1 a la largeur du type (64 pour un double, lu comme
// uint64) ; hors de la, il est refuse.
static int rangBit(const OperandeEntier& r, const TypeBits& t, const char* fonction) {
    if (!r.entier || r.n < 1 || r.n > t.largeur)
        erreur(std::string("MATLAB:") + fonction + ":InvalidBitIndex",
               "Bit position must be an integer between 1 and the number of bits of the "
               "type.");
    return (int)r.n;
}

FONCTION(fnBitget) {
    INUTILISE
    exigerArguments(args, 2, 3, "bitget");
    exigerNumerique(args[0], "bitget");
    exigerNumerique(args[1], "bitget");
    const Valeur& a = args[0];
    const Valeur& rang = args[1];
    const TypeBits t = typeOperation(a.classe, args.size() > 2 ? &args[2] : nullptr, "bitget");
    const Dims rd = dimsDiffusees(a.dims, rang.dims);
    std::vector<Int128> valeurs(produitDims(rd));
    for (std::size_t i = 0; i < valeurs.size(); ++i) {
        const Int128 x = entierDuType(a, indexDiffuse(i, rd, a.dims), t, "bitget");
        const int r = rangBit(operandeEntier(rang, indexDiffuse(i, rd, rang.dims)), t, "bitget");
        valeurs[i] = (x >> (r - 1)) & 1;   // le complément à deux, pour un négatif
    }
    return {resultatBits(classeEntiere(a.classe) ? a.classe : Classe::Double, rd, valeurs)};
}

// bitset(A,RANG) met le bit a un ; bitset(A,RANG,V) lui donne la valeur V,
// zero ou non nul. Le type du resultat est celui de A : poser un bit ne
// change pas la classe de ce qu'on modifie ; dans un type signe, le bit de
// poids fort est celui du signe.
FONCTION(fnBitset) {
    INUTILISE
    exigerArguments(args, 2, 4, "bitset");
    exigerNumerique(args[0], "bitset");
    exigerNumerique(args[1], "bitset");
    const bool aValeur = args.size() > 2 && !args[2].estTexte() && !args[2].estChaine();
    const std::size_t indiceType = aValeur ? 3 : 2;
    if (aValeur) exigerNumerique(args[2], "bitset");
    const Valeur& a = args[0];
    const Valeur& rang = args[1];
    const Valeur v = aValeur ? args[2] : Valeur::scalaire(1.0);
    const TypeBits t =
        typeOperation(a.classe, args.size() > indiceType ? &args[indiceType] : nullptr, "bitset");
    const Dims rd = dimsDiffusees(dimsDiffusees(a.dims, rang.dims), v.dims);
    std::vector<Int128> valeurs(produitDims(rd));
    for (std::size_t i = 0; i < valeurs.size(); ++i) {
        const Int128 x = entierDuType(a, indexDiffuse(i, rd, a.dims), t, "bitset");
        const int r = rangBit(operandeEntier(rang, indexDiffuse(i, rd, rang.dims)), t, "bitset");
        const std::size_t iv = indexDiffuse(i, rd, v.dims);
        const bool un = v.re.empty() ? false : v.re[iv] != 0.0;
        const Int128 bit = (Int128)1 << (r - 1);
        valeurs[i] = tronquer(un ? (x | bit) : (x & ~bit), t);
    }
    return {resultatBits(classeEntiere(a.classe) ? a.classe : Classe::Double, rd, valeurs)};
}

// bitcmp(A) : le complément, dans la largeur du type — bitcmp(uint8(15))
// vaut 240, bitcmp(int8(-11)) vaut 10, et bitcmp(0), lu comme un uint64,
// vaut 2^64 - 1.
FONCTION(fnBitcmp) {
    INUTILISE
    exigerArguments(args, 1, 2, "bitcmp");
    exigerNumerique(args[0], "bitcmp");
    const Valeur& a = args[0];
    const TypeBits t = typeOperation(a.classe, args.size() > 1 ? &args[1] : nullptr, "bitcmp");
    std::vector<Int128> valeurs(a.nelem());
    for (std::size_t k = 0; k < valeurs.size(); ++k)
        valeurs[k] = tronquer(~entierDuType(a, k, t, "bitcmp"), t);
    return {resultatBits(classeEntiere(a.classe) ? a.classe : Classe::Double, a.dims, valeurs)};
}

// ---------------------------------------------------------- représentations

// dec2bin et dec2hex. Une ligne par élément, toutes de la largeur de la plus
// longue ; un nombre négatif s'écrit « using their two's complement binary
// values », sur 8, 16, 32 ou 64 bits, le plus petit des quatre où tiennent
// tous les nombres du tableau, comme les exemples de la page (dec2bin(-16)
// vaut '11110000') ; un positif se complète par des zéros, un négatif par des
// uns, ou des F. dec2bin tronque un nombre fractionnaire (« always to the
// nearest integer less than or equal to that element »), dec2hex le refuse.
std::vector<Valeur> ecrireBase(std::vector<Valeur>& args, const char* nom, int bitsParChiffre) {
    exigerArguments(args, 1, 2, nom);
    const std::string prefixe = std::string("MatLibre:") + nom;
    const Valeur d = args[0].estChaine() ? versDouble(args[0]) : args[0];
    exigerNumerique(d, nom);
    if (d.estComplexe()) erreur(prefixe + ":complexe", "Input must be real.");
    std::size_t largeur = 1;
    if (args.size() > 1) {
        const double n = argScalaire(args, 1, nom);
        if (!(n >= 0) || n != std::floor(n) || n > 1e6)
            erreur(prefixe + ":largeur",
                   "The minimum number of digits must be a nonnegative integer.");
        largeur = (std::size_t)n;
    }
    const Int128 bas = -((Int128)1 << 63), haut = ((Int128)1 << 64) - 1;
    std::vector<Int128> n(d.nelem());
    Int128 minimum = 0;
    for (std::size_t k = 0; k < n.size(); ++k) {
        if (classeEntiere(d.classe)) {
            n[k] = entierExact(d, k);
        } else {
            const double x = std::floor(d.re[k]);
            if (bitsParChiffre == 4 && x != d.re[k])
                erreur(prefixe + ":fraction", "Input must contain integer values.");
            if (!(x >= (double)bas && x < 18446744073709551616.0))
                erreur(prefixe + ":bornes",
                       "Input values must be between intmin('int64') and intmax('uint64').");
            n[k] = (Int128)x;
        }
        minimum = std::min(minimum, n[k]);
    }
    int taille = 8;
    while (minimum < -((Int128)1 << (taille - 1))) taille *= 2;
    std::vector<std::string> textes(n.size());
    std::size_t plusLong = largeur;
    for (std::size_t k = 0; k < n.size(); ++k) {
        UInt128 x = (UInt128)(n[k] < 0 ? n[k] + ((Int128)1 << taille) : std::min(n[k], haut));
        std::string& s = textes[k];
        for (; x != 0; x >>= bitsParChiffre)
            s += "0123456789ABCDEF"[(unsigned)(x & (((UInt128)1 << bitsParChiffre) - 1))];
        std::reverse(s.begin(), s.end());
        // « dec2bin(0,0) returns '0' rather than a 1x0 character vector »
        if (s.empty()) s = "0";
        plusLong = std::max(plusLong, s.size());
    }
    if (n.empty()) plusLong = 0;
    Valeur r = Valeur::matrice((int)n.size(), (int)plusLong);
    r.classe = Classe::Caractere;
    for (std::size_t k = 0; k < n.size(); ++k) {
        const char remplir = n[k] >= 0 ? '0' : bitsParChiffre == 1 ? '1' : 'F';
        const std::string s = std::string(plusLong - textes[k].size(), remplir) + textes[k];
        for (std::size_t c = 0; c < s.size(); ++c)
            r.re[k + c * n.size()] = (double)(unsigned char)s[c];
    }
    return {r};
}

// bin2dec et hex2dec : un double, même au-delà de flintmax, où ils
// préviennent. Un préfixe (0b, 0x) et un suffixe (u8 à s64) sont admis :
// « bin2dec('0b11111111s8') » vaut -1. La page ne dit rien d'un caractère
// étranger, il est refusé.
double lireBase(const std::string& brut, const char* nom, int bitsParChiffre, bool& grand) {
    std::string s;
    for (char c : brut)
        if (!std::isspace((unsigned char)c)) s += (char)std::tolower((unsigned char)c);
    const std::string ecrit = s;
    if (s.size() > 1 && s[0] == '0' && s[1] == (bitsParChiffre == 1 ? 'b' : 'x')) s.erase(0, 2);
    int signe = 0;
    const std::size_t marque = s.find_first_of("us");
    if (marque != std::string::npos) {
        const std::string t = s.substr(marque + 1);
        signe = t == "8" ? 8 : t == "16" ? 16 : t == "32" ? 32 : t == "64" ? 64 : -1;
        if (s[marque] == 'u') signe = signe < 0 ? -1 : 0;
        s.erase(marque);
    }
    double v = 0;
    UInt128 exact = 0;
    bool juste = signe >= 0;
    for (char c : s) {
        const int chiffre = std::isdigit((unsigned char)c) ? c - '0'
                            : c >= 'a' && c <= 'f'         ? c - 'a' + 10
                                                           : 99;
        if (chiffre >= (1 << bitsParChiffre)) juste = false;
        v = v * (double)(1 << bitsParChiffre) + chiffre;
        exact = (exact << bitsParChiffre) | (UInt128)(unsigned)chiffre;
    }
    if (!juste)
        erreur(std::string("MatLibre:") + nom + ":chiffres",
               "'" + brut + "' is not a " + (bitsParChiffre == 1 ? "binary" : "hexadecimal") +
                   " number.");
    if (signe > 0 && v < 18446744073709551616.0 && exact >= (UInt128)1 << (signe - 1))
        v = (double)((Int128)exact - ((Int128)1 << signe));
    else if (exact < (UInt128)1 << 100 && v < 1e30)
        v = (double)exact;  // arrondi une fois, non chiffre après chiffre
    if (std::fabs(v) >= 9007199254740992.0) grand = true;
    return v;
}

std::vector<Valeur> lireBases(Interpreteur& it, std::vector<Valeur>& args, const char* nom,
                              int bitsParChiffre) {
    exigerArguments(args, 1, 1, nom);
    const Valeur& v = args[0];
    std::vector<std::string> textes;
    Dims dims{1, 1};
    if (v.estTexte()) {
        textes = lignesDeTexte(v);
        dims = {std::max(v.nlignes(), 1), 1};
        textes.resize((std::size_t)dims[0]);
    } else if (v.estChaine()) {
        dims = v.dims;
        textes = v.chaines;
    } else if (v.classe == Classe::Cellule) {
        dims = v.dims;
        for (std::size_t k = 0; k < v.cellules.size(); ++k) textes.push_back(argTexte(v.cellules, k, nom));
    } else {
        textes.push_back(argTexte(args, 0, nom));
    }
    Valeur r = Valeur::matriceDims(dims);
    bool grand = false;
    for (std::size_t k = 0; k < textes.size(); ++k)
        r.re[k] = lireBase(textes[k], nom, bitsParChiffre, grand);
    if (grand)
        it.appeler("warning",
                   {Valeur::texte(std::string("MatLibre:") + nom + ":flintmax"),
                    Valeur::texte("Values at or above flintmax might not be represented "
                                  "exactly as floating-point values.")},
                   0);
    return {r};
}

FONCTION(fnDec2bin) { INUTILISE return ecrireBase(args, "dec2bin", 1); }
FONCTION(fnDec2hex) { INUTILISE return ecrireBase(args, "dec2hex", 4); }
FONCTION(fnBin2dec) { INUTILISE return lireBases(it, args, "bin2dec", 1); }
FONCTION(fnHex2dec) { INUTILISE return lireBases(it, args, "hex2dec", 4); }

// ------------------------------------------------------- fonctions spéciales

double betaFn(double a, double b) {
    return std::exp(std::lgamma(a) + std::lgamma(b) - std::lgamma(a + b));
}

FONCTION(fnBeta) {
    INUTILISE
    exigerArguments(args, 2, 2, "beta");
    return {diffuser(args[0], args[1], [](double a, double b) { return betaFn(a, b); },
                     Classe::Double)};
}

FONCTION(fnBetaln) {
    INUTILISE
    exigerArguments(args, 2, 2, "betaln");
    // Le logarithme passe par gammaln : la fonction bêta déborde vite,
    // son logarithme non.
    return {diffuser(args[0], args[1],
                     [](double a, double b) {
                         return std::lgamma(a) + std::lgamma(b) - std::lgamma(a + b);
                     },
                     Classe::Double)};
}

// Fonction digamma : derivee logarithmique de gamma. On remonte
// l'argument par la recurrence psi(x+1) = psi(x) + 1/x jusqu'a un domaine
// ou le developpement asymptotique d'Euler-Maclaurin converge.
double digammaFn(double x) {
    if (std::isnan(x)) return x;
    if (x == 0.0) return -INFINITY;
    if (x < 0.0 && x == std::floor(x)) return NAN;  // poles aux entiers negatifs
    if (x < 0.0) {
        // Reflexion : psi(1-x) - psi(x) = pi cot(pi x).
        return digammaFn(1.0 - x) - 3.14159265358979323846 / std::tan(3.14159265358979323846 * x);
    }
    double r = 0.0;
    while (x < 10.0) {
        r -= 1.0 / x;
        x += 1.0;
    }
    double f = 1.0 / (x * x);
    double serie = f * (-1.0 / 12.0 +
                   f * (1.0 / 120.0 +
                   f * (-1.0 / 252.0 +
                   f * (1.0 / 240.0 +
                   f * (-1.0 / 132.0 +
                   f * (691.0 / 32760.0))))));
    return r + std::log(x) - 0.5 / x + serie;
}

// Zeta de Hurwitz par Euler-Maclaurin, pour les polygamma d'ordre >= 1.
static double zetaHurwitz(double s, double a) {
    const int N = 12;
    double somme = 0.0;
    for (int k = 0; k < N; ++k) somme += std::pow(a + k, -s);
    double b = a + N;
    somme += std::pow(b, 1.0 - s) / (s - 1.0) + 0.5 * std::pow(b, -s);
    // Termes de Bernoulli : B2/2! , B4/4! , B6/6! , B8/8! , B10/10!.
    static const double coef[5] = {1.0 / 12.0, -1.0 / 720.0, 1.0 / 30240.0,
                                   -1.0 / 1209600.0, 1.0 / 47900160.0};
    double montant = s * std::pow(b, -s - 1.0);
    for (int j = 0; j < 5; ++j) {
        somme += coef[j] * montant;
        // Passage du terme 2j au terme 2j+2 : facteur (s+2j)(s+2j+1)/b^2.
        double e = s + 2.0 * j + 1.0;
        montant *= (e) * (e + 1.0) / (b * b);
    }
    return somme;
}

// Polygamma d'ordre k : psi^(k)(x) = (-1)^(k+1) k! zeta(k+1, x).
double polygammaFn(int k, double x) {
    if (k == 0) return digammaFn(x);
    if (std::isnan(x)) return x;
    if (x <= 0.0 && x == std::floor(x)) return NAN;
    double signe = (k % 2 == 0) ? -1.0 : 1.0;
    return signe * std::exp(std::lgamma((double)k + 1.0)) * zetaHurwitz((double)k + 1.0, x);
}

FONCTION(fnPsi) {
    INUTILISE
    exigerArguments(args, 1, 2, "psi");
    if (args.size() == 1)
        return {appliquerReel(numerique(args[0]), [](double x) { return digammaFn(x); })};
    // psi(K,X) : derivee K-ieme, K entier positif ou nul.
    double kk = argScalaire(args, 0, "psi");
    if (kk < 0 || kk != std::floor(kk))
        throw ErreurMatlab("MATLAB:psi:kMustBeNonNegativeInteger",
                           "K must be a nonnegative integer.");
    int k = (int)kk;
    return {appliquerReel(numerique(args[1]), [k](double x) { return polygammaFn(k, x); })};
}

// erfc(x) = y : x = -quantileNormal(y/2)/sqrt(2). Défini sur [0,2].
double erfcinvFn(double y) {
    if (std::isnan(y) || y < 0 || y > 2) return std::nan("");
    if (y == 0) return INFINITY;
    if (y == 2) return -INFINITY;
    if (y > 1) return -erfcinvFn(2.0 - y);  // 2-y exact ici
    double x = -quantileNormal(y / 2.0) / std::sqrt(2.0);
    return x == 0 ? 0.0 : x;  // erfcinv(1) vaut 0, non -0
}

// erf(x) = y. Près de zéro, Newton sur erf, juste à toute échelle ; au-delà
// de 1/2, par erfcinv(1-|y|), où 1-|y| est exact.
double erfinvFn(double y) {
    if (std::isnan(y) || y < -1 || y > 1) return std::nan("");
    if (y == -1) return -INFINITY;
    if (y == 1) return INFINITY;
    if (std::fabs(y) >= 0.5) return std::copysign(erfcinvFn(1.0 - std::fabs(y)), y);
    const double racinePi = std::sqrt(3.14159265358979323846);
    double x = racinePi / 2.0 * y * (1.0 + 3.14159265358979323846 * y * y / 12.0);
    for (int k = 0; k < 6; ++k) {
        double pas = (std::erf(x) - y) / (2.0 / racinePi * std::exp(-x * x));
        x -= pas;
        if (std::fabs(pas) <= 1e-17 * std::fabs(x)) break;
    }
    return x;
}

FONCTION(fnErfinv) {
    INUTILISE
    return {appliquerReel(numerique(args[0]), [](double x) { return erfinvFn(x); })};
}
FONCTION(fnErfcinv) {
    INUTILISE
    return {appliquerReel(numerique(args[0]), [](double x) { return erfcinvFn(x); })};
}

// Fraction continue de Lentz pour la fonction beta incomplete.
double betaFractionContinue(double x, double a, double b) {
    const int maxIterations = 300;
    const double eps = 1e-15;
    const double minuscule = 1e-300;
    double qab = a + b, qap = a + 1, qam = a - 1;
    double c = 1.0;
    double d = 1.0 - qab * x / qap;
    if (std::fabs(d) < minuscule) d = minuscule;
    d = 1.0 / d;
    double h = d;
    for (int m = 1; m <= maxIterations; ++m) {
        int m2 = 2 * m;
        double aa = m * (b - m) * x / ((qam + m2) * (a + m2));
        d = 1.0 + aa * d;
        if (std::fabs(d) < minuscule) d = minuscule;
        c = 1.0 + aa / c;
        if (std::fabs(c) < minuscule) c = minuscule;
        d = 1.0 / d;
        h *= d * c;
        aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2));
        d = 1.0 + aa * d;
        if (std::fabs(d) < minuscule) d = minuscule;
        c = 1.0 + aa / c;
        if (std::fabs(c) < minuscule) c = minuscule;
        d = 1.0 / d;
        double del = d * c;
        h *= del;
        if (std::fabs(del - 1.0) < eps) break;
    }
    return h;
}

// I_x(a,b) et 1 - I_x(a,b) : la queue la plus petite est calculée
// directement, l'autre par complément, si bien qu'une p-valeur de 1e-12
// garde tous ses chiffres au lieu de naître d'une soustraction.
static void betaIncompleteDeux(double x, double a, double b, double& p, double& q) {
    if (std::isnan(x) || std::isnan(a) || std::isnan(b) || a < 0 || b < 0) {
        p = q = std::nan("");
        return;
    }
    if (x <= 0) {
        p = 0.0;
        q = 1.0;
        return;
    }
    if (x >= 1) {
        p = 1.0;
        q = 0.0;
        return;
    }
    double lbeta = std::lgamma(a) + std::lgamma(b) - std::lgamma(a + b);
    double devant = std::exp(a * std::log(x) + b * std::log1p(-x) - lbeta);
    if (x < (a + 1) / (a + b + 2)) {
        p = devant * betaFractionContinue(x, a, b) / a;
        q = 1.0 - p;
    } else {
        q = devant * betaFractionContinue(1 - x, b, a) / b;
        p = 1.0 - q;
    }
}

// P(a,x) et Q(a,x) = 1 - P(a,x), la plus petite calculée directement :
// la série sous a+1, la fraction continue au-delà.
static void gammaIncompleteDeux(double x, double a, double& p, double& q) {
    if (std::isnan(x) || std::isnan(a) || a < 0) {
        p = q = std::nan("");
        return;
    }
    if (x <= 0) {
        p = 0.0;
        q = 1.0;
        return;
    }
    if (std::isinf(x)) {
        p = 1.0;
        q = 0.0;
        return;
    }
    if (a == 0) {
        p = 1.0;
        q = 0.0;
        return;
    }
    if (x < a + 1) {
        double somme = 1.0 / a;
        double terme = somme;
        for (int n = 1; n < 2000; ++n) {
            terme *= x / (a + n);
            somme += terme;
            if (std::fabs(terme) < std::fabs(somme) * 1e-16) break;
        }
        p = somme * std::exp(-x + a * std::log(x) - std::lgamma(a));
        q = 1.0 - p;
        return;
    }
    const double minuscule = 1e-300;
    double b = x + 1 - a;
    double c = 1e300;
    double d = 1.0 / b;
    double h = d;
    for (int i = 1; i < 2000; ++i) {
        double an = -i * (i - a);
        b += 2.0;
        d = an * d + b;
        if (std::fabs(d) < minuscule) d = minuscule;
        c = b + an / c;
        if (std::fabs(c) < minuscule) c = minuscule;
        d = 1.0 / d;
        double del = d * c;
        h *= del;
        if (std::fabs(del - 1.0) < 1e-16) break;
    }
    q = std::exp(-x + a * std::log(x) - std::lgamma(a)) * h;
    p = 1.0 - q;
}

// Queue demandée : « lower » (défaut) ou « upper ».
static bool queueSuperieure(const std::vector<Valeur>& args, std::size_t rang, const char* nom) {
    if (args.size() <= rang) return false;
    std::string t = args[rang].versTexte();
    if (t == "upper") return true;
    if (t == "lower") return false;
    erreur(formater("MATLAB:%s:InvalidTail", nom), "Tail must be \"lower\" or \"upper\".");
    return false;
}

FONCTION(fnBetainc) {
    INUTILISE
    exigerArguments(args, 3, 4, "betainc");
    bool superieure = queueSuperieure(args, 3, "betainc");
    return {appliquerParElements({args[0], args[1], args[2]}, "betainc",
                                 [superieure](const double* v) {
                                     double p, q;
                                     betaIncompleteDeux(v[0], v[1], v[2], p, q);
                                     return superieure ? q : p;
                                 })};
}

FONCTION(fnGammainc) {
    INUTILISE
    exigerArguments(args, 2, 3, "gammainc");
    bool superieure = queueSuperieure(args, 2, "gammainc");
    return {appliquerParElements({args[0], args[1]}, "gammainc", [superieure](const double* v) {
        double p, q;
        gammaIncompleteDeux(v[0], v[1], p, q);
        return superieure ? q : p;
    })};
}

// Le x de [0, maximum] où F, croissante, atteint sa cible. La dichotomie se
// fait sur l'écriture binaire de x : 64 pas donnent tous les chiffres, aussi
// près de zéro que l'on soit.
double inverserCroissante(const std::function<bool(double)>& atteinte, double maximum) {
    std::uint64_t bas = 0, haut = 0;
    std::memcpy(&haut, &maximum, sizeof haut);
    while (bas < haut) {
        const std::uint64_t milieu = bas + (haut - bas) / 2;
        double x = 0;
        std::memcpy(&x, &milieu, sizeof x);
        if (atteinte(x)) haut = milieu;
        else bas = milieu + 1;
    }
    double x = 0;
    std::memcpy(&x, &bas, sizeof x);
    return x;
}

FONCTION(fnGammaincinv) {
    INUTILISE
    exigerArguments(args, 2, 3, "gammaincinv");
    const bool superieure = queueSuperieure(args, 2, "gammaincinv");
    return {appliquerParElements({args[0], args[1]}, "gammaincinv", [superieure](const double* v) {
        const double y = v[0], a = v[1];
        if (!(y >= 0 && y <= 1) || !(a >= 0)) return std::nan("");
        if (y == (superieure ? 0.0 : 1.0)) return (double)INFINITY;
        if (y == (superieure ? 1.0 : 0.0) || a == 0) return 0.0;
        return inverserCroissante(
            [&](double x) {
                double p, q;
                gammaIncompleteDeux(x, a, p, q);
                return superieure ? q <= y : p >= y;
            },
            std::numeric_limits<double>::max());
    })};
}

FONCTION(fnBetaincinv) {
    INUTILISE
    exigerArguments(args, 3, 4, "betaincinv");
    const bool superieure = queueSuperieure(args, 3, "betaincinv");
    return {appliquerParElements(
        {args[0], args[1], args[2]}, "betaincinv", [superieure](const double* v) {
            const double y = v[0], a = v[1], b = v[2];
            if (!(y >= 0 && y <= 1) || !(a >= 0) || !(b >= 0)) return std::nan("");
            if (y == 0) return superieure ? 1.0 : 0.0;
            if (y == 1) return superieure ? 0.0 : 1.0;
            return inverserCroissante(
                [&](double x) {
                    double p, q;
                    betaIncompleteDeux(x, a, b, p, q);
                    return superieure ? q <= y : p >= y;
                },
                1.0);
        })};
}

FONCTION(fnSincFn) {
    INUTILISE
    return {appliquerReel(numerique(args[0]), [](double x) {
        if (x == 0) return 1.0;
        double t = 3.14159265358979323846 * x;
        return std::sin(t) / t;
    })};
}

}  // namespace

void enregistrerMath(Interpreteur& it) {
    struct Entree {
        const char* nom;
        Builtin f;
        const char* aide;
    };
    static const Entree table[] = {
        {"abs", fnAbs, "abs  Valeur absolue, module d'un complexe."},
        {"sign", fnSign, "sign  Signe : -1, 0 ou 1."},
        {"sqrt", fnSqrt, "sqrt  Racine carree (complexe si l'argument est negatif)."},
        {"exp", fnExp, "exp  Exponentielle."},
        {"log", fnLog, "log  Logarithme naturel."},
        {"log2", fnLog2, "log2  Logarithme en base 2."},
        {"log10", fnLog10, "log10  Logarithme decimal."},
        {"log1p", fnLog1p, "log1p  log(1+x), precis pres de zero."},
        {"expm1", fnExpm1, "expm1  exp(x)-1, precis pres de zero."},
        {"sin", fnSin, "sin  Sinus (radians)."},
        {"cos", fnCos, "cos  Cosinus (radians)."},
        {"tan", fnTan, "tan  Tangente (radians)."},
        {"asin", fnAsin, "asin  Arc sinus."},
        {"acos", fnAcos, "acos  Arc cosinus."},
        {"atan", fnAtan, "atan  Arc tangente."},
        {"atan2", fnAtan2, "atan2  Arc tangente a quatre quadrants."},
        {"atan2d", fnAtan2d, "atan2d  Arc tangente a quatre quadrants, en degres."},
        {"sinh", fnSinh, "sinh  Sinus hyperbolique."},
        {"cosh", fnCosh, "cosh  Cosinus hyperbolique."},
        {"tanh", fnTanh, "tanh  Tangente hyperbolique."},
        {"asinh", fnAsinh, "asinh  Arc sinus hyperbolique."},
        {"acosh", fnAcosh, "acosh  Arc cosinus hyperbolique."},
        {"atanh", fnAtanh, "atanh  Arc tangente hyperbolique."},
        {"cot", fnCot, "cot  Cotangente."},
        {"sec", fnSec, "sec  Secante."},
        {"csc", fnCsc, "csc  Cosecante."},
        {"coth", fnCoth, "coth  Cotangente hyperbolique."},
        {"sech", fnSech, "sech  Secante hyperbolique."},
        {"csch", fnCsch, "csch  Cosecante hyperbolique."},
        {"sind", fnSind, "sind  Sinus en degres."},
        {"cosd", fnCosd, "cosd  Cosinus en degres."},
        {"tand", fnTand, "tand  Tangente en degres."},
        {"asind", fnAsind, "asind  Arc sinus, en degres."},
        {"acosd", fnAcosd, "acosd  Arc cosinus, en degres."},
        {"atand", fnAtand, "atand  Arc tangente, en degres."},
        {"secd", fnSecd, "secd  Secante en degres."},
        {"cscd", fnCscd, "cscd  Cosecante en degres."},
        {"cotd", fnCotd, "cotd  Cotangente en degres."},
        {"deg2rad", fnDeg2rad, "deg2rad  Degres vers radians."},
        {"rad2deg", fnRad2deg, "rad2deg  Radians vers degres."},
        {"floor", fnFloor, "floor  Arrondi vers moins l'infini."},
        {"ceil", fnCeil, "ceil  Arrondi vers plus l'infini."},
        {"fix", fnFix, "fix  Arrondi vers zero."},
        {"round", fnRound, "round  Arrondi au plus proche."},
        {"hypot", fnHypot, "hypot  sqrt(a^2+b^2) sans debordement."},
        {"mod", fnMod, "mod  Modulo, du signe du diviseur."},
        {"rem", fnRem, "rem  Reste, du signe du dividende."},
        {"idivide", fnIdivide, "idivide  Division entiere avec mode d'arrondi."},
        {"power", fnPowerFn, "power  Puissance element par element."},
        {"mpower", fnMpower, "mpower  Puissance matricielle."},
        {"plus", fnPlus, "plus  Addition."},
        {"minus", fnMinus, "minus  Soustraction."},
        {"times", fnTimes, "times  Produit element par element."},
        {"mtimes", fnMtimes, "mtimes  Produit matriciel."},
        {"rdivide", fnRdivide, "rdivide  Division a droite element par element."},
        {"ldivide", fnLdivide, "ldivide  Division a gauche element par element."},
        {"mrdivide", fnMrdivide, "mrdivide  Division matricielle a droite."},
        {"mldivide", fnMldivide, "mldivide  Division matricielle a gauche."},
        {"uminus", fnUminus, "uminus  Moins unaire."},
        {"uplus", fnUplus, "uplus  Plus unaire."},
        {"not", fnNot, "not  Negation logique."},
        {"and", fnAnd, "and  Et logique."},
        {"or", fnOr, "or  Ou logique."},
        {"xor", fnXor, "xor  Ou exclusif."},
        {"eq", fnEq, "eq  Egalite."},
        {"ne", fnNe, "ne  Difference."},
        {"lt", fnLt, "lt  Strictement inferieur."},
        {"le", fnLe, "le  Inferieur ou egal."},
        {"gt", fnGt, "gt  Strictement superieur."},
        {"ge", fnGe, "ge  Superieur ou egal."},
        {"real", fnReal, "real  Partie reelle."},
        {"imag", fnImag, "imag  Partie imaginaire."},
        {"conj", fnConj, "conj  Conjugue complexe."},
        {"angle", fnAngle, "angle  Argument d'un complexe."},
        {"arg", fnAngle, "arg  Argument d'un complexe."},
        {"isnan", fnIsnan, "isnan  Vrai pour les NaN."},
        {"isinf", fnIsinf, "isinf  Vrai pour les infinis."},
        {"isfinite", fnIsfinite, "isfinite  Vrai pour les valeurs finies."},
        {"gcd", fnGcd, "gcd  Plus grand commun diviseur."},
        {"lcm", fnLcm, "lcm  Plus petit commun multiple."},
        {"factorial", fnFactorial, "factorial  Factorielle."},
        {"nchoosek", fnNchoosek, "nchoosek  Coefficient binomial ou combinaisons."},
        {"primes", fnPrimes, "primes  Nombres premiers jusqu'a n."},
        {"isprime", fnIsprime, "isprime  Test de primalite."},
        {"factor", fnFactor, "factor  Decomposition en facteurs premiers."},
        {"nthroot", fnNthroot, "nthroot  Racine n-ieme reelle."},
        {"bitand", fnBitand, "bitand  Et binaire."},
        {"bitor", fnBitor, "bitor  Ou binaire."},
        {"bitxor", fnBitxor, "bitxor  Ou exclusif binaire."},
        {"bitget", fnBitget, "bitget  Valeur d'un bit, rang compte depuis le poids faible."},
        {"bitset", fnBitset, "bitset  Pose un bit a zero ou a un."},
        {"bitshift", fnBitshift, "bitshift  Decalage binaire."},
        {"bitcmp", fnBitcmp, "bitcmp  Complement binaire."},
        {"dec2bin", fnDec2bin, "dec2bin  Entier vers chaine binaire."},
        {"bin2dec", fnBin2dec, "bin2dec  Chaine binaire vers entier."},
        {"dec2hex", fnDec2hex, "dec2hex  Entier vers chaine hexadecimale."},
        {"hex2dec", fnHex2dec, "hex2dec  Chaine hexadecimale vers entier."},
        {"gamma", fnGamma, "gamma  Fonction gamma."},
        {"gammaln", fnGammaLn, "gammaln  Logarithme de la fonction gamma."},
        {"beta", fnBeta, "beta  Fonction beta."},
        {"betaln", fnBetaln, "betaln  Logarithme de la fonction beta."},
        {"erf", fnErf, "erf  Fonction d'erreur."},
        {"erfc", fnErfc, "erfc  Fonction d'erreur complementaire."},
        {"erfinv", fnErfinv, "erfinv  Reciproque de erf."},
        {"erfcinv", fnErfcinv, "erfcinv  Reciproque de erfc."},
        {"sinc", fnSincFn, "sinc  sin(pi x)/(pi x)."},
        {"betainc", fnBetainc, "betainc  Fonction beta incomplete regularisee."},
        {"betaincinv", fnBetaincinv, "betaincinv  Reciproque de betainc."},
        {"gammaincinv", fnGammaincinv, "gammaincinv  Reciproque de gammainc."},
        {"gammainc", fnGammainc, "gammainc  Fonction gamma incomplete regularisee."},
        {"psi", fnPsi, "psi  Fonction digamma et polygamma."},
    };
    for (const auto& e : table) it.enregistrer(e.nom, e.f, "math", e.aide);
}

}  // namespace matlibre
