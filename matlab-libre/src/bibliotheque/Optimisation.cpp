// Optimisation.cpp — zéros, minimisation, quadrature, équations différentielles.
#include <array>
#include <cctype>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <limits>
#include <ostream>

#include "matlibre/AlgebreLineaire.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Creux.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

// Enveloppe une poignée MATLAB en fonction C++ scalaire.
std::function<double(double)> fonctionScalaire(Interpreteur& it, const Valeur& f) {
    return [&it, f](double x) {
        std::vector<Valeur> a = {Valeur::scalaire(x)};
        auto r = it.appelerValeur(f, a, 1);
        if (r.empty()) return std::nan("");
        return r[0].re.empty() ? std::nan("") : r[0].re[0];
    };
}

std::function<Valeur(const Valeur&)> fonctionVectorielle(Interpreteur& it, const Valeur& f) {
    return [&it, f](const Valeur& x) {
        std::vector<Valeur> a = {x};
        auto r = it.appelerValeur(f, a, 1);
        return r.empty() ? Valeur::vide() : r[0];
    };
}

double lireOption(const std::vector<Valeur>& args, std::size_t debut, const char* nom,
                  double defaut) {
    for (std::size_t k = debut; k < args.size(); ++k) {
        if (!args[k].estStructure()) continue;
        if (args[k].aChamp(nom)) {
            Valeur v = args[k].champ(nom);
            if (!v.estVide()) return v.scal();
        }
    }
    return defaut;
}

// Un compte maximal : un nombre, ou le texte « 200*numberofvariables » que
// rend OPTIMSET pour la recherche par simplexe.
double compteOption(const Valeur& options, const char* nom, double defaut, std::size_t n) {
    if (!options.aChamp(nom)) return defaut;
    const Valeur v = options.champ(nom);
    if (v.estVide()) return defaut;
    if (!v.estTexte() && !v.estChaine()) return v.scal();
    double facteur = 0;
    if (std::sscanf(v.versTexte().c_str(), "%lf*numberofvariables", &facteur) == 1)
        return facteur * (double)n;
    erreur("MATLAB:optimfun:InvalidOption",
           formater("Option '%s' must be a number.", nom));
}

// --- les solveurs sans contrainte : arguments, options, compte rendu ----

// Ce que prennent fzero, fminbnd, fminsearch et fsolve : la fonction, ses
// points de départ, les options — ou une seule structure « problem » qui
// porte le tout, dans les champs CHAMPS.
struct Demande {
    Valeur fonction;
    std::vector<Valeur> points;
    Valeur options = Valeur::structureVide();
};

Demande lireDemande(Arguments args, const char* solveur, const std::vector<const char*>& champs) {
    Demande d;
    if (args.size() == 1 && args[0].estStructure()) {
        const Valeur& p = args[0];
        for (const char* nom : {"objective", "solver", "options"})
            if (!p.aChamp(nom))
                erreur(std::string("MATLAB:") + solveur + ":InvalidStructInput",
                       formater("The problem structure of %s must have the field '%s'.", solveur,
                                nom));
        d.fonction = p.champ("objective");
        for (const char* nom : champs) {
            if (!p.aChamp(nom))
                erreur(std::string("MATLAB:") + solveur + ":InvalidStructInput",
                       formater("The problem structure of %s must have the field '%s'.", solveur,
                                nom));
            d.points.push_back(p.champ(nom));
        }
        if (p.champ("options").estStructure()) d.options = p.champ("options");
        return d;
    }
    exigerArguments(args, 1 + champs.size(), 2 + champs.size(), solveur);
    d.fonction = args[0];
    for (std::size_t k = 1; k <= champs.size(); ++k) {
        exigerNumerique(args[k], solveur);
        d.points.push_back(args[k]);
    }
    if (args.size() > 1 + champs.size() && args.back().estStructure()) d.options = args.back();
    return d;
}

// Le suivi d'une recherche : ce que demandent Display et OutputFcn.
struct Suivi {
    Interpreteur& it;
    const Valeur& options;
    std::string affichage = "notify";

    Suivi(Interpreteur& interprete, const Valeur& o) : it(interprete), options(o) {
        if (o.aChamp("Display") && !o.champ("Display").estVide()) {
            affichage = o.champ("Display").versTexte();
            for (auto& c : affichage) c = (char)std::tolower((unsigned char)c);
        }
    }
    bool iterations() const { return affichage.rfind("iter", 0) == 0; }
    void ligne(const std::string& texte) const {
        if (iterations()) it.sortie() << texte << "\n";
    }
    // Le message de fin : toujours pour 'iter' et 'final', en cas d'échec
    // seulement pour 'notify', le défaut.
    void fin(const std::string& message, bool echec) const {
        if (iterations() || affichage.rfind("final", 0) == 0 ||
            (echec && affichage.rfind("notify", 0) == 0))
            it.sortie() << "\n" << message << "\n";
    }
    // « stop = outfun(x, optimValues, state) » : vrai arrête la recherche.
    bool arret(const Valeur& x, const std::vector<std::pair<const char*, Valeur>>& valeurs,
               const char* etat) const {
        if (!options.aChamp("OutputFcn")) return false;
        const Valeur f = options.champ("OutputFcn");
        if (f.estVide()) return false;
        Valeur o = Valeur::structureVide();
        for (const auto& [nom, v] : valeurs) o.poserChamp(nom, v);
        const std::vector<Valeur> fonctions =
            f.classe == Classe::Cellule ? f.cellules : std::vector<Valeur>{f};
        bool stop = false;
        for (const Valeur& une : fonctions) {
            const auto r = it.appelerValeur(une, {x, o, Valeur::texte(etat)}, 1);
            stop = stop || (!r.empty() && !r[0].estVide() && r[0].scal() != 0);
        }
        return stop;
    }
};

Valeur structureDe(const std::vector<std::pair<const char*, Valeur>>& champs) {
    Valeur o = Valeur::structureVide();
    for (const auto& [nom, v] : champs) o.poserChamp(nom, v);
    return o;
}

const char* kArretUtilisateur = "Optimization terminated prematurely by user.";

// fzero : l'encadrement s'élargit autour d'un point de départ seul, puis la
// méthode de Brent — bissection, sécante, interpolation quadratique inverse.
FONCTION(fnFzero) {
    INUTILISE
    const Demande d = lireDemande(args, "fzero", {"x0"});
    const Suivi suivi(it, d.options);
    const double tolX = lireOption({d.options}, 0, "TolX", 2.220446049250313e-16);
    int evaluations = 0;
    bool complexe = false;
    auto f = [&](double x) {
        auto r = it.appelerValeur(d.fonction, {Valeur::scalaire(x)}, 1);
        ++evaluations;
        if (r.empty() || r[0].re.empty()) return std::nan("");
        for (double v : r[0].im) complexe = complexe || v != 0;
        return r[0].re[0];
    };
    int recherches = 0, iterations = 0;
    double a, b = 0, fa, fb = 0;
    auto rendre = [&](double x, double fx, double drapeau, const std::string& message) {
        suivi.fin(message, drapeau < 0);
        return std::vector<Valeur>{
            Valeur::scalaire(x), Valeur::scalaire(fx), Valeur::scalaire(drapeau),
            structureDe({{"intervaliterations", Valeur::scalaire(recherches)},
                         {"iterations", Valeur::scalaire(iterations)},
                         {"funcCount", Valeur::scalaire(evaluations)},
                         {"algorithm", Valeur::texte("bisection, interpolation")},
                         {"message", Valeur::texte(message)}})};
    };
    auto suivre = [&](double x, double fx, const char* procede, const char* etat) {
        if (std::string(etat) == "iter")
            suivi.ligne(formater("%5d %15.6g %15.6g        %s", evaluations, x, fx, procede));
        return suivi.arret(Valeur::scalaire(x),
                           {{"funccount", Valeur::scalaire(evaluations)},
                            {"fval", Valeur::scalaire(fx)},
                            {"iteration", Valeur::scalaire(iterations)},
                            {"intervaliteration", Valeur::scalaire(recherches)},
                            {"procedure", Valeur::texte(procede)}},
                           etat);
    };
    const Valeur& x0 = d.points[0];
    for (double v : x0.re)
        if (!std::isfinite(v))
            erreur("MATLAB:fzero:Arg2NotFinite", "Second argument must be finite.");
    std::string intervalle;
    if (x0.nelem() == 2) {
        a = x0.re[0];
        b = x0.re[1];
        fa = f(a);
        fb = f(b);
        if (!std::isfinite(fa) || !std::isfinite(fb) || complexe)
            erreur("MATLAB:fzero:ValuesAtEndPtsComplexOrNotFinite",
                   "Function values at interval endpoints must be finite and real.");
        if (fa * fb > 0)
            erreur("MATLAB:fzero:ValuesAtEndPtsSameSign",
                   "Function values at the interval endpoints must differ in sign.");
        suivi.ligne("\n Func-count    x          f(x)             Procedure");
    } else if (x0.nelem() == 1) {
        const double depart = x0.scal();
        a = b = depart;
        fa = fb = f(depart);
        if (!std::isfinite(fa) || complexe)
            erreur("MATLAB:fzero:ValueAtInitGuessComplexOrNotFinite",
                   "Function value at starting guess must be finite and real.");
        if (fa != 0) {
            suivi.ligne(formater("\nSearch for an interval around %g containing a sign change:",
                                 depart));
            suivi.ligne(" Func-count    a          f(a)             b          f(b)        Procedure");
        }
        double pas = depart == 0 ? 1.0 / 50 : depart / 50;
        while (fa != 0 && fa * fb > 0) {
            ++recherches;
            pas *= std::sqrt(2.0);
            a = depart - pas;
            fa = f(a);
            if (std::isfinite(fa) && !complexe && fa * fb <= 0) break;
            b = depart + pas;
            fb = f(b);
            suivi.ligne(formater("%5d %13.6g %13.6g %13.6g %13.6g   search", evaluations, a, fa, b,
                                 fb));
            if (suivre(depart, fb, "search", "iter"))
                return rendre(NAN, NAN, -1, kArretUtilisateur);
            const std::string debut =
                "Exiting fzero: aborting search for an interval containing a sign change\n";
            if (complexe)
                return rendre(NAN, NAN, -4,
                              debut + "    because complex function value encountered during "
                                      "search.");
            if (!std::isfinite(a) || !std::isfinite(b))
                return rendre(NAN, NAN, -6,
                              debut + "    because no sign change is detected during search.\n"
                                      "Function may not have a root.");
            if (!std::isfinite(fa) || !std::isfinite(fb))
                return rendre(NAN, NAN, -3,
                              debut + "    because NaN or Inf function value encountered during "
                                      "search.");
        }
        suivi.ligne("\n Func-count    x          f(x)             Procedure");
    } else {
        erreur("MATLAB:fzero:LengthArg2", "Second argument must be of length 1 or 2.");
    }
    intervalle = formater("Zero found in the interval [%g, %g]", a, b);
    // L'ampleur de F au départ : loin au-dessus, on aura trouvé un pôle.
    const double ampleur = std::max(std::fabs(fa), std::fabs(fb));
    if (suivre(b, fb, "initial", "init")) return rendre(b, fb, -1, kArretUtilisateur);
    double c = a, fc = fb, ecart = 0, avant = 0;
    const char* procede = "initial";
    if (fa == 0) {
        std::swap(a, b);
        std::swap(fa, fb);
    }
    while (fb != 0 && a != b) {
        // B garde la meilleure valeur, C l'autre bout de l'encadrement.
        if ((fb > 0) == (fc > 0)) {
            c = a;
            fc = fa;
            ecart = b - a;
            avant = ecart;
        }
        if (std::fabs(fc) < std::fabs(fb)) {
            a = b;
            b = c;
            c = a;
            fa = fb;
            fb = fc;
            fc = fa;
        }
        const double m = 0.5 * (c - b);
        const double tolerance = 2.0 * tolX * std::max(std::fabs(b), 1.0);
        if (std::fabs(m) <= tolerance || fb == 0) break;
        if (suivre(b, fb, procede, "iter")) return rendre(b, fb, -1, kArretUtilisateur);
        if (std::fabs(avant) < tolerance || std::fabs(fa) <= std::fabs(fb)) {
            ecart = m;
            avant = m;
            procede = "bisection";
        } else {
            const double q0 = fb / fa;
            double p, q;
            if (a == c) {
                p = 2.0 * m * q0;
                q = 1.0 - q0;
            } else {
                const double r1 = fa / fc, r2 = fb / fc;
                p = q0 * (2.0 * m * r1 * (r1 - r2) - (b - a) * (r2 - 1.0));
                q = (r1 - 1.0) * (r2 - 1.0) * (q0 - 1.0);
            }
            if (p > 0) q = -q;
            else p = -p;
            if (2.0 * p < 3.0 * m * q - std::fabs(tolerance * q) &&
                p < std::fabs(0.5 * avant * q)) {
                avant = ecart;
                ecart = p / q;
                procede = "interpolation";
            } else {
                ecart = m;
                avant = m;
                procede = "bisection";
            }
        }
        a = b;
        fa = fb;
        if (std::fabs(ecart) > tolerance) b += ecart;
        else b += b > c ? -tolerance : tolerance;
        fb = f(b);
        ++iterations;
    }
    suivre(b, fb, procede, "iter");
    suivre(b, fb, procede, "done");
    if (std::fabs(fb) <= ampleur) return rendre(b, fb, 1, intervalle);
    return rendre(b, fb, -5,
                  formater("Current point x may be near a singular point. The interval [%g, %g]\n"
                           "reduced to the requested tolerance and the function changes sign in "
                           "the interval,\nbut f(x) increased in magnitude as the interval "
                           "reduced.",
                           x0.re[0], x0.re.back()));
}

// Le message des recherches qui s'arrêtent à leur compte.
std::string messageCompte(bool evaluations, double f) {
    return formater("Exiting: Maximum number of %s has been exceeded\n"
                    "         - increase %s option.\n         Current function value: %f \n",
                    evaluations ? "function evaluations" : "iterations",
                    evaluations ? "MaxFunEvals" : "MaxIter", f);
}

// fminbnd : section dorée et interpolation parabolique (Brent ; Forsythe,
// Malcolm et Moler, « fmin »).
FONCTION(fnFminbnd) {
    INUTILISE
    const Demande d = lireDemande(args, "fminbnd", {"x1", "x2"});
    const Suivi suivi(it, d.options);
    const double tolX = lireOption({d.options}, 0, "TolX", 1e-4);
    const double maxEvaluations = lireOption({d.options}, 0, "MaxFunEvals", 500);
    const double maxIterations = lireOption({d.options}, 0, "MaxIter", 500);
    double a = d.points[0].scal(), b = d.points[1].scal();
    int evaluations = 0, iterations = 0;
    auto fonction = fonctionScalaire(it, d.fonction);
    auto f = [&](double x) {
        ++evaluations;
        return fonction(x);
    };
    auto rendre = [&](const Valeur& x, const Valeur& fx, double drapeau,
                      const std::string& message) {
        suivi.fin(message, drapeau <= 0);
        return std::vector<Valeur>{
            x, fx, Valeur::scalaire(drapeau),
            structureDe({{"iterations", Valeur::scalaire(iterations)},
                         {"funcCount", Valeur::scalaire(evaluations)},
                         {"algorithm",
                          Valeur::texte("golden section search, parabolic interpolation")},
                         {"message", Valeur::texte(message)}})};
    };
    if (a > b)
        return rendre(Valeur::vide(), Valeur::vide(), -2,
                      "Exiting: The bounds are inconsistent because x1 > x2.");
    const double dore = 0.5 * (3.0 - std::sqrt(5.0));
    const double racine = std::sqrt(2.220446049250313e-16);
    double x = a + dore * (b - a), v = x, w = x, ecart = 0, avant = 0;
    double fx = f(x), fv = fx, fw = fx;
    const char* procede = "initial";
    auto suivre = [&](const char* etat) {
        if (std::string(etat) != "done")
            suivi.ligne(formater("%5d %15.6g %15.6g        %s", evaluations, x, fx, procede));
        return suivi.arret(Valeur::scalaire(x),
                           {{"funccount", Valeur::scalaire(evaluations)},
                            {"fval", Valeur::scalaire(fx)},
                            {"iteration", Valeur::scalaire(iterations)},
                            {"procedure", Valeur::texte(procede)}},
                           etat);
    };
    suivi.ligne("\n Func-count     x          f(x)         Procedure");
    if (suivre("init"))
        return rendre(Valeur::scalaire(x), Valeur::scalaire(fx), -1, kArretUtilisateur);
    double milieu = 0.5 * (a + b);
    double tol1 = racine * std::fabs(x) + tolX / 3.0, tol2 = 2.0 * tol1;
    while (std::fabs(x - milieu) > tol2 - 0.5 * (b - a)) {
        bool dorer = true;
        if (std::fabs(avant) > tol1) {
            // la parabole par les trois meilleurs points
            double r = (x - w) * (fx - fv);
            double q = (x - v) * (fx - fw);
            double p = (x - v) * q - (x - w) * r;
            q = 2.0 * (q - r);
            if (q > 0) p = -p;
            q = std::fabs(q);
            r = avant;
            avant = ecart;
            if (std::fabs(p) < std::fabs(0.5 * q * r) && p > q * (a - x) && p < q * (b - x)) {
                ecart = p / q;
                const double u = x + ecart;
                if (u - a < tol2 || b - u < tol2) ecart = milieu >= x ? tol1 : -tol1;
                procede = "parabolic";
                dorer = false;
            }
        }
        if (dorer) {
            avant = x >= milieu ? a - x : b - x;
            ecart = dore * avant;
            procede = "golden";
        }
        const double u = x + (ecart >= 0 ? 1.0 : -1.0) * std::max(std::fabs(ecart), tol1);
        const double fu = f(u);
        ++iterations;
        if (fu <= fx) {
            (u >= x ? a : b) = x;
            v = w;
            fv = fw;
            w = x;
            fw = fx;
            x = u;
            fx = fu;
        } else {
            (u < x ? a : b) = u;
            if (fu <= fw || w == x) {
                v = w;
                fv = fw;
                w = u;
                fw = fu;
            } else if (fu <= fv || v == x || v == w) {
                v = u;
                fv = fu;
            }
        }
        milieu = 0.5 * (a + b);
        tol1 = racine * std::fabs(x) + tolX / 3.0;
        tol2 = 2.0 * tol1;
        if (suivre("iter"))
            return rendre(Valeur::scalaire(x), Valeur::scalaire(fx), -1, kArretUtilisateur);
        if (evaluations >= maxEvaluations || iterations >= maxIterations)
            return rendre(Valeur::scalaire(x), Valeur::scalaire(fx), 0,
                          messageCompte(evaluations >= maxEvaluations, fx));
    }
    suivre("done");
    return rendre(Valeur::scalaire(x), Valeur::scalaire(fx), 1,
                  formater("Optimization terminated:\n the current x satisfies the termination "
                           "criteria using OPTIONS.TolX of %e \n",
                           tolX));
}

// Nelder et Mead, dans la forme de Lagarias, Reeds, Wright et Wright que
// décrit la page « Optimizing Nonlinear Functions ».
FONCTION(fnFminsearch) {
    INUTILISE
    const Demande d = lireDemande(args, "fminsearch", {"x0"});
    const Suivi suivi(it, d.options);
    const Valeur x0 = versDouble(d.points[0]);
    const std::size_t n = x0.nelem();
    const double tolX = lireOption({d.options}, 0, "TolX", 1e-4);
    const double tolF = lireOption({d.options}, 0, "TolFun", 1e-4);
    const double maxIterations = compteOption(d.options, "MaxIter", 200.0 * (double)n, n);
    const double maxEvaluations = compteOption(d.options, "MaxFunEvals", 200.0 * (double)n, n);

    using Point = std::vector<double>;
    auto enValeur = [&](const Point& p) {
        Valeur v = x0;
        for (std::size_t k = 0; k < n; ++k) v.re[k] = p[k];
        return v;
    };
    int evaluations = 0, iterations = 0;
    auto evaluer = [&](const Point& p) {
        ++evaluations;
        const auto r = it.appelerValeur(d.fonction, {enValeur(p)}, 1);
        return r.empty() || r[0].re.empty() ? NAN : r[0].re[0];
    };
    std::vector<std::pair<double, Point>> simplexe;
    const char* procede = "";
    auto rendre = [&](double drapeau, const std::string& message) {
        suivi.fin(message, drapeau <= 0);
        return std::vector<Valeur>{
            enValeur(simplexe[0].second), Valeur::scalaire(simplexe[0].first),
            Valeur::scalaire(drapeau),
            structureDe({{"iterations", Valeur::scalaire(iterations)},
                         {"funcCount", Valeur::scalaire(evaluations)},
                         {"algorithm", Valeur::texte("Nelder-Mead simplex direct search")},
                         {"message", Valeur::texte(message)}})};
    };
    auto suivre = [&](const char* etat) {
        if (std::string(etat) != "done")
            suivi.ligne(formater("%5d        %5d     %12.6g         %s", iterations, evaluations,
                                 simplexe[0].first, procede));
        return suivi.arret(enValeur(simplexe[0].second),
                           {{"funccount", Valeur::scalaire(evaluations)},
                            {"fval", Valeur::scalaire(simplexe[0].first)},
                            {"iteration", Valeur::scalaire(iterations)},
                            {"procedure", Valeur::texte(procede)}},
                           etat);
    };
    auto ranger = [&] {
        // une valeur NaN est la pire de toutes
        std::stable_sort(simplexe.begin(), simplexe.end(), [](const auto& u, const auto& w) {
            return std::isnan(w.first) ? !std::isnan(u.first) : u.first < w.first;
        });
    };
    const Point base(x0.re.begin(), x0.re.end());
    simplexe.push_back({evaluer(base), base});
    suivi.ligne("\n Iteration   Func-count         f(x)         Procedure");
    if (suivre("init")) return rendre(-1, kArretUtilisateur);
    for (std::size_t k = 0; k < n; ++k) {
        Point p = base;
        p[k] = p[k] != 0 ? p[k] * 1.05 : 0.00025;
        const double fp = evaluer(p);
        simplexe.push_back({fp, p});
    }
    ranger();
    iterations = 1;
    procede = "initial simplex";
    if (suivre("iter")) return rendre(-1, kArretUtilisateur);
    auto ulp = [](double v) {
        v = std::fabs(v);
        return std::nextafter(v, std::numeric_limits<double>::infinity()) - v;
    };
    while (evaluations < maxEvaluations && iterations < maxIterations) {
        double ecartX = 0, ecartF = 0, plusGrand = 0;
        for (std::size_t j = 0; j < n; ++j)
            plusGrand = std::max(plusGrand, std::fabs(simplexe[0].second[j]));
        for (std::size_t k = 1; k <= n; ++k) {
            const double df = std::fabs(simplexe[k].first - simplexe[0].first);
            ecartF = std::isnan(df) ? std::numeric_limits<double>::infinity()
                                    : std::max(ecartF, df);
            for (std::size_t j = 0; j < n; ++j)
                ecartX = std::max(ecartX,
                                  std::fabs(simplexe[k].second[j] - simplexe[0].second[j]));
        }
        if (ecartF <= std::max(tolF, 10 * ulp(simplexe[0].first)) &&
            ecartX <= std::max(tolX, 10 * ulp(plusGrand))) {
            suivre("done");
            return rendre(1, formater("Optimization terminated:\n the current x satisfies the "
                                      "termination criteria using OPTIONS.TolX of %e \n and F(X) "
                                      "satisfies the convergence criteria using OPTIONS.TolFun of "
                                      "%e \n",
                                      tolX, tolF));
        }
        Point centre(n, 0.0);
        for (std::size_t k = 0; k < n; ++k)
            for (std::size_t j = 0; j < n; ++j) centre[j] += simplexe[k].second[j] / (double)n;
        const Point pire = simplexe[n].second;
        // le point à T fois l'écart du pire au centre, de l'autre côté
        auto vers = [&](double t) {
            Point p(n);
            for (std::size_t j = 0; j < n; ++j) p[j] = (1 + t) * centre[j] - t * pire[j];
            return p;
        };
        const Point reflechi = vers(1.0);
        const double fr = evaluer(reflechi);
        bool reduire = false;
        if (fr < simplexe[0].first) {
            const Point etendu = vers(2.0);
            const double fe = evaluer(etendu);
            procede = fe < fr ? "expand" : "reflect";
            simplexe[n] = fe < fr ? std::make_pair(fe, etendu) : std::make_pair(fr, reflechi);
        } else if (fr < simplexe[n - 1].first) {
            procede = "reflect";
            simplexe[n] = {fr, reflechi};
        } else if (fr < simplexe[n].first) {
            const Point dehors = vers(0.5);
            const double fc = evaluer(dehors);
            procede = "contract outside";
            if (fc <= fr) simplexe[n] = {fc, dehors};
            else reduire = true;
        } else {
            const Point dedans = vers(-0.5);
            const double fc = evaluer(dedans);
            procede = "contract inside";
            if (fc < simplexe[n].first) simplexe[n] = {fc, dedans};
            else reduire = true;
        }
        if (reduire) {
            procede = "shrink";
            for (std::size_t k = 1; k <= n; ++k) {
                for (std::size_t j = 0; j < n; ++j)
                    simplexe[k].second[j] =
                        simplexe[0].second[j] +
                        0.5 * (simplexe[k].second[j] - simplexe[0].second[j]);
                simplexe[k].first = evaluer(simplexe[k].second);
            }
        }
        ranger();
        ++iterations;
        if (suivre("iter")) return rendre(-1, kArretUtilisateur);
    }
    suivre("done");
    return rendre(0, messageCompte(evaluations >= maxEvaluations, simplexe[0].first));
}

// fsolve : Newton, amorti par la longueur de son pas ; quand cette direction
// ne réduit rien, celle de Levenberg et Marquardt.
FONCTION(fnFsolve) {
    INUTILISE
    const Demande d = lireDemande(args, "fsolve", {"x0"});
    const Suivi suivi(it, d.options);
    auto option = [&](const char* neuf, const char* ancien, double defaut) {
        return lireOption({d.options}, 0, neuf, lireOption({d.options}, 0, ancien, defaut));
    };
    Valeur x = versDouble(d.points[0]);
    const std::size_t n = x.nelem();
    const double tolPas = option("StepTolerance", "TolX", 1e-6);
    const double tolOrdre = option("OptimalityTolerance", "TolFun", 1e-6);
    const double maxIterations = option("MaxIterations", "MaxIter", 400);
    const double maxEvaluations =
        option("MaxFunctionEvaluations", "MaxFunEvals", 100.0 * (double)n);
    bool jacobienDonne = false;
    for (const char* nom : {"SpecifyObjectiveGradient", "Jacobian"})
        if (d.options.aChamp(nom)) {
            const Valeur v = d.options.champ(nom);
            jacobienDonne = jacobienDonne ||
                            (v.estTexte() || v.estChaine() ? v.versTexte() == "on"
                                                           : !v.estVide() && v.scal() != 0);
        }
    int evaluations = 0, iterations = 0;
    Valeur J;
    auto f = [&](const Valeur& p, bool avecJacobien) {
        ++evaluations;
        auto r = it.appelerValeur(d.fonction, {p}, avecJacobien && jacobienDonne ? 2 : 1);
        if (r.empty()) return Valeur::vide();
        if (avecJacobien && jacobienDonne) {
            if (r.size() < 2)
                erreur("optim:fsolve:MissingJacobian",
                       "The objective function must return the Jacobian as a second output.");
            J = versDouble(r[1].estCreux() ? denseDepuisCreux(r[1]) : r[1]);
            const std::size_t lignes = r[0].nelem();
            if (J.nelem() != lignes * n || J.re.size() < lignes * n || J.dims.size() != 2 ||
                (std::size_t)J.dims[0] != lignes)
                erreur("optim:fsolve:InvalidJacobian",
                       formater("The Jacobian returned by the objective function must be %zu-by-%zu: "
                                "one row per equation, one column per variable.",
                                lignes, n));
        }
        return r[0];
    };
    auto carre = [](const Valeur& v) {
        double s = 0;
        for (double e : v.re) s += e * e;
        for (double e : v.im) s += e * e;
        return s;
    };
    auto jacobien = [&](const Valeur& p, const Valeur& fp) {
        if (jacobienDonne) return;
        const std::size_t m = fp.nelem();
        J = Valeur::matrice((int)m, (int)n);
        for (std::size_t j = 0; j < n; ++j) {
            Valeur voisin = p;
            const double h = 1e-7 * std::max(1.0, std::fabs(p.re[j]));
            voisin.re[j] += h;
            const Valeur fv = f(voisin, false);
            for (std::size_t i = 0; i < m && i < fv.re.size(); ++i)
                J.re[i + j * m] = (fv.re[i] - fp.re[i]) / h;
        }
    };
    // Le pas p qui réduit |J p + F|² + amorti |p|², par moindres carrés : le
    // système garde le plein rang même quand J ne l'a pas.
    auto direction = [&](const Valeur& fx, double amorti) {
        const std::size_t m = fx.nelem();
        Valeur A = Valeur::matrice((int)(m + n), (int)n), b = Valeur::matrice((int)(m + n), 1);
        for (std::size_t j = 0; j < n; ++j) {
            for (std::size_t i = 0; i < m; ++i) A.re[i + j * (m + n)] = J.re[i + j * m];
            A.re[m + j + j * (m + n)] = std::sqrt(amorti);
        }
        for (std::size_t i = 0; i < m; ++i) b.re[i] = -fx.re[i];
        return divisionGauche(A, b);
    };
    auto ordre = [&](const Valeur& fx) {
        double g = 0;
        const std::size_t m = fx.nelem();
        for (std::size_t j = 0; j < n; ++j) {
            double s = 0;
            for (std::size_t i = 0; i < m; ++i) s += J.re[i + j * m] * fx.re[i];
            g = std::max(g, std::fabs(s));
        }
        return g;
    };
    Valeur fx = f(x, true);
    if (fx.re.empty() || !std::isfinite(carre(fx)))
        erreur("optim:trustnleqn:UsrObjUndefAtX0",
               "Objective function is returning undefined values at initial point. FSOLVE cannot "
               "continue.");
    double somme = carre(fx), longueurPas = 0, drapeau = -2;
    jacobien(x, fx);
    auto suivre = [&](const char* etat) {
        if (std::string(etat) != "done")
            suivi.ligne(formater("%6d %11d %15.6g %14.6g %14.3g", iterations, evaluations, somme,
                                 longueurPas, ordre(fx)));
        return suivi.arret(x,
                           {{"iteration", Valeur::scalaire(iterations)},
                            {"funccount", Valeur::scalaire(evaluations)},
                            {"fval", fx},
                            {"stepsize", Valeur::scalaire(longueurPas)},
                            {"firstorderopt", Valeur::scalaire(ordre(fx))}},
                           etat);
    };
    suivi.ligne("\n Iteration  Func-count      ||f(x)||^2           step     optimality");
    bool stop = suivre("init");
    while (!stop && std::sqrt(somme) >= 1e-13) {
        if (iterations >= maxIterations || evaluations >= maxEvaluations) {
            drapeau = 0;
            break;
        }
        double ampleur = 0;
        for (double v : J.re) ampleur += v * v;
        if (!std::isfinite(ampleur) || ampleur == 0) break;
        bool mieux = false;
        // d'abord Newton, raccourci au besoin ; puis des pas amortis
        for (double amorti = 1e-20 * ampleur; amorti <= 1e6 * ampleur && !mieux;
             amorti = amorti < 1e-10 * ampleur ? 1e-3 * ampleur : amorti * 10) {
            const Valeur pas = direction(fx, amorti);
            const bool newton = amorti < 1e-10 * ampleur;
            for (double t = 1; t > (newton ? 1e-3 : 0.9) && !mieux; t /= 2) {
                Valeur essai = x;
                double norme = 0;
                for (std::size_t j = 0; j < n; ++j) {
                    essai.re[j] += t * pas.re[j];
                    norme += t * t * pas.re[j] * pas.re[j];
                }
                if (!std::isfinite(norme)) continue;
                const Valeur avant = J;
                const Valeur fe = f(essai, true);
                const double nouvelle = carre(fe);
                if (fe.nelem() == fx.nelem() && nouvelle < somme) {
                    mieux = true;
                    x = essai;
                    fx = fe;
                    somme = nouvelle;
                    longueurPas = std::sqrt(norme);
                } else {
                    J = avant;
                }
            }
        }
        if (!mieux) break;
        ++iterations;
        jacobien(x, fx);
        stop = suivre("iter");
    }
    suivre("done");
    const double premier = ordre(fx);
    std::string message;
    if (stop) {
        drapeau = -1;
        message = kArretUtilisateur;
    } else if (std::sqrt(somme) < 1e-6) {
        drapeau = 1;
        message = "Equation solved.\n\nfsolve completed because the vector of function values is "
                  "near zero\nas measured by the value of the function tolerance, and\nthe "
                  "problem appears regular as measured by the gradient.";
    } else if (drapeau == 0) {
        message = "Solver stopped prematurely.\n\nfsolve stopped because it exceeded the iteration "
                  "limit or the function evaluation limit.";
    } else {
        message = formater("No solution found.\n\nfsolve stopped because the last step was "
                           "ineffective or the problem appears regular as measured by the "
                           "gradient,\nbut the vector of function values is not near zero "
                           "(StepTolerance = %g, OptimalityTolerance = %g).",
                           tolPas, tolOrdre);
    }
    suivi.fin(message, false);
    return {x, fx, Valeur::scalaire(drapeau),
            structureDe({{"iterations", Valeur::scalaire(iterations)},
                         {"funcCount", Valeur::scalaire(evaluations)},
                         {"algorithm", Valeur::texte("damped Newton, Levenberg-Marquardt")},
                         {"cgiterations", Valeur::vide()},
                         {"stepsize", Valeur::scalaire(longueurPas)},
                         {"firstorderopt", Valeur::scalaire(premier)},
                         {"message", Valeur::texte(message)}}),
            J};
}

// Quadrature adaptative de Simpson.
double simpsonAdaptatif(const std::function<double(double)>& f, double a, double b, double eps,
                        double total, double fa, double fm, double fb, int profondeur) {
    double c = 0.5 * (a + b);
    double d = 0.5 * (a + c), e = 0.5 * (c + b);
    double fd = f(d), fe = f(e);
    double gauche = (c - a) / 6 * (fa + 4 * fd + fm);
    double droite = (b - c) / 6 * (fm + 4 * fe + fb);
    double ecart = gauche + droite - total;
    // Un ecart qui n'est pas fini ne diminuera jamais : subdiviser
    // dedoublerait le travail a chaque niveau, sans fin utile.
    if (profondeur <= 0 || !std::isfinite(ecart) || std::fabs(ecart) <= 15 * eps)
        return gauche + droite + (std::isfinite(ecart) ? ecart / 15 : 0.0);
    return simpsonAdaptatif(f, a, c, eps / 2, gauche, fa, fd, fm, profondeur - 1) +
           simpsonAdaptatif(f, c, b, eps / 2, droite, fm, fe, fb, profondeur - 1);
}

FONCTION(fnIntegral) {
    INUTILISE
    exigerArguments(args, 3, 0, "integral");
    auto brut = fonctionVectorielle(it, args[0]);
    auto f = [&](double x) {
        Valeur r = brut(Valeur::scalaire(x));
        return r.re.empty() ? 0.0 : r.re[0];
    };
    double a = args[1].scal(), b = args[2].scal();
    if (a == b) return {Valeur::scalaire(0)};
    double signe = 1.0;
    if (a > b) {
        std::swap(a, b);
        signe = -1.0;
    }

    // MATLAB accepte les bornes infinies. On ramene l'intervalle a un
    // segment borne par changement de variable, et l'on rend zero aux
    // extremites : c'est la que le jacobien explose, et c'est la que
    // l'integrande doit s'annuler plus vite pour que l'integrale existe.
    std::function<double(double)> g = f;
    bool aInfini = std::isinf(a), bInfini = std::isinf(b);
    if (aInfini && bInfini) {
        // x = t/(1-t^2), t dans (-1,1).
        g = [f](double t) {
            double u = 1 - t * t;
            if (std::fabs(u) < 1e-15) return 0.0;
            double v = f(t / u) * (1 + t * t) / (u * u);
            return std::isfinite(v) ? v : 0.0;
        };
        a = -1;
        b = 1;
    } else if (bInfini) {
        // x = a + t/(1-t), t dans [0,1).
        double base = a;
        g = [f, base](double t) {
            double u = 1 - t;
            if (u < 1e-15) return 0.0;
            double v = f(base + t / u) / (u * u);
            return std::isfinite(v) ? v : 0.0;
        };
        a = 0;
        b = 1;
    } else if (aInfini) {
        // x = b - t/(1-t), t dans [0,1) ; les deux changements de signe
        // s'annulent, l'integrale garde son sens de parcours.
        double base = b;
        g = [f, base](double t) {
            double u = 1 - t;
            if (u < 1e-15) return 0.0;
            double v = f(base - t / u) / (u * u);
            return std::isfinite(v) ? v : 0.0;
        };
        a = 0;
        b = 1;
    }

    double fa = g(a), fb = g(b), fm = g(0.5 * (a + b));
    double total = (b - a) / 6 * (fa + 4 * fm + fb);
    double v = simpsonAdaptatif(g, a, b, 1e-10, total, fa, fm, fb, 50);
    return {Valeur::scalaire(signe * v)};
}

FONCTION(fnQuad) {
    INUTILISE
    return fnIntegral(it, args, nargout);
}

FONCTION(fnQuadgk) {
    INUTILISE
    return fnIntegral(it, args, nargout);
}

// Noeuds et poids de Gauss-Legendre sur [-1,1], calcules et non recopies :
// les noeuds sont les racines du polynome de Legendre de degre n, trouvees
// par Newton depuis l'approximation de Tchebychev, et le poids en chaque
// racine vaut 2/((1-x^2) P'(x)^2). Une regle a n points integre exactement
// tout polynome de degre 2n-1 : c'est deux fois mieux qu'une regle a pas
// fixe du meme cout, et c'est toute la raison de la construire.
void gaussLegendre(int n, std::vector<double>& x, std::vector<double>& w) {
    x.assign((std::size_t)n, 0.0);
    w.assign((std::size_t)n, 0.0);
    for (int i = 0; i < n; ++i) {
        double z = std::cos(M_PI * (i + 0.75) / (n + 0.5));
        double pp = 0;
        for (int iteration = 0; iteration < 100; ++iteration) {
            double p0 = 1, p1 = 0;
            for (int j = 0; j < n; ++j) {
                double p2 = p1;
                p1 = p0;
                p0 = ((2 * j + 1) * z * p1 - j * p2) / (j + 1);
            }
            pp = n * (z * p0 - p1) / (z * z - 1);
            double dz = p0 / pp;
            z -= dz;
            if (std::fabs(dz) < 1e-15) break;
        }
        x[(std::size_t)i] = z;
        w[(std::size_t)i] = 2.0 / ((1 - z * z) * pp * pp);
    }
}

// La regle tensorielle sur une grille de panneaux : chaque panneau recoit
// la regle de Gauss, et le decoupage rattrape ce que la regle seule ne
// peut pas — une fonction qui varie vite sur l'intervalle entier.
double integrerTensoriel(Interpreteur& it, const Valeur& f,
                         const std::vector<double>& bornes, int dimensions,
                         int points, int panneaux) {
    std::vector<double> noeuds, poids;
    gaussLegendre(points, noeuds, poids);
    std::vector<double> pas((std::size_t)dimensions);
    for (int d = 0; d < dimensions; ++d)
        pas[(std::size_t)d] =
            (bornes[(std::size_t)(2 * d + 1)] - bornes[(std::size_t)(2 * d)]) / panneaux;
    long long total = 1;
    for (int d = 0; d < dimensions; ++d) total *= (long long)panneaux * points;
    double somme = 0;
    std::vector<int> compteurs((std::size_t)dimensions, 0);
    for (long long k = 0; k < total; ++k) {
        long long reste = k;
        double produit = 1;
        std::vector<Valeur> arguments;
        for (int d = 0; d < dimensions; ++d) {
            int index = (int)(reste % ((long long)panneaux * points));
            reste /= (long long)panneaux * points;
            int panneau = index / points;
            int point = index % points;
            double a = bornes[(std::size_t)(2 * d)] + panneau * pas[(std::size_t)d];
            double milieu = a + pas[(std::size_t)d] / 2;
            double demi = pas[(std::size_t)d] / 2;
            arguments.push_back(
                Valeur::scalaire(milieu + demi * noeuds[(std::size_t)point]));
            produit *= poids[(std::size_t)point] * demi;
        }
        auto r = it.appelerValeur(f, arguments, 1);
        double v = r.empty() || r[0].re.empty() ? 0.0 : r[0].re[0];
        somme += produit * v;
    }
    (void)compteurs;
    return somme;
}

FONCTION(fnIntegral2) {
    INUTILISE
    exigerArguments(args, 5, 5, "integral2");
    std::vector<double> bornes = {args[1].scal(), args[2].scal(),
                                  args[3].scal(), args[4].scal()};
    return {Valeur::scalaire(integrerTensoriel(it, args[0], bornes, 2, 10, 12))};
}

FONCTION(fnIntegral3) {
    INUTILISE
    exigerArguments(args, 7, 7, "integral3");
    std::vector<double> bornes = {args[1].scal(), args[2].scal(),
                                  args[3].scal(), args[4].scal(),
                                  args[5].scal(), args[6].scal()};
    return {Valeur::scalaire(integrerTensoriel(it, args[0], bornes, 3, 8, 6))};
}

FONCTION(fnQuad2d) {
    INUTILISE
    exigerArguments(args, 5, 5, "quad2d");
    std::vector<double> bornes = {args[1].scal(), args[2].scal(),
                                  args[3].scal(), args[4].scal()};
    return {Valeur::scalaire(integrerTensoriel(it, args[0], bornes, 2, 10, 12))};
}

// Resolution d'un systeme dense, definie plus bas avec les methodes
// implicites : la matrice de masse en a besoin ici.
bool resoudreDense(std::vector<double>& a, std::vector<double>& b, std::size_t n);

// Lecture d'une option qui n'est pas un scalaire : matrice de masse,
// jacobienne fournie, fonction d'evenements.
Valeur lireOptionValeur(const std::vector<Valeur>& args, std::size_t debut, const char* nom) {
    for (std::size_t k = debut; k < args.size(); ++k) {
        if (!args[k].estStructure()) continue;
        if (args[k].aChamp(nom)) return args[k].champ(nom);
    }
    return Valeur::vide();
}

// Detection d'evenements. La fonction rend trois vecteurs : la valeur
// dont on cherche l'annulation, un drapeau d'arret et un sens de
// traversee (+1 montant, -1 descendant, 0 les deux).
struct EvenementsEDO {
    Interpreteur* it = nullptr;
    Valeur f;
    bool actif = false;
    std::vector<double> terminal;
    std::vector<double> direction;

    std::vector<double> valeurs(double t, const Valeur& y) {
        std::vector<Valeur> a = {Valeur::scalaire(t), y};
        auto r = it->appelerValeur(f, a, 3);
        if (r.empty())
            erreur("MATLAB:ode:BadEvents", "The events function returned nothing.");
        Valeur v = versDouble(r[0]);
        std::vector<double> g(v.re.begin(), v.re.end());
        if (terminal.size() != g.size()) {
            terminal.assign(g.size(), 0.0);
            direction.assign(g.size(), 0.0);
            if (r.size() > 1) {
                Valeur d = versDouble(r[1]);
                for (std::size_t k = 0; k < g.size() && k < d.re.size(); ++k)
                    terminal[k] = d.re[k];
            }
            if (r.size() > 2) {
                Valeur d = versDouble(r[2]);
                for (std::size_t k = 0; k < g.size() && k < d.re.size(); ++k)
                    direction[k] = d.re[k];
            }
        }
        return g;
    }
};

// Dormand-Prince 4(5), le cœur de ode45.
std::vector<Valeur> resoudreEDO(Interpreteur& it, std::vector<Valeur>& args, int nargout,
                                bool ordreFaible) {
    exigerArguments(args, 3, 4, "ode45");
    Valeur f = args[0];
    const Valeur& intervalle = args[1];
    Valeur y = versDouble(args[2]);
    std::size_t n = y.nelem();
    double t0 = intervalle.re[0];
    double tf = intervalle.re[intervalle.nelem() - 1];
    std::vector<double> pointsDemandes;
    if (intervalle.nelem() > 2)
        for (std::size_t k = 0; k < intervalle.nelem(); ++k)
            pointsDemandes.push_back(intervalle.re[k]);
    double tolRelative = lireOption(args, 3, "RelTol", 1e-6);
    double tolAbsolue = lireOption(args, 3, "AbsTol", 1e-9);
    double sens = (tf >= t0) ? 1.0 : -1.0;
    double etendue = std::fabs(tf - t0);
    double hMax = lireOption(args, 3, "MaxStep", etendue > 0 ? etendue / 10.0 : 1.0);
    double hInitial = lireOption(args, 3, "InitialStep", 0.0);
    int raffinement = (int)lireOption(args, 3, "Refine", 4.0);
    if (raffinement < 1) raffinement = 1;

    // Masse : le systeme s'ecrit M(t,y) y' = f(t,y). On resout donc a
    // chaque evaluation, ce qui suppose M inversible — les problemes
    // algebro-differentiels, ou M est singuliere, ne sont pas traites.
    Valeur masse = lireOptionValeur(args, 3, "Mass");
    bool masseConstante = !masse.estVide() && !masse.estFonction();
    std::vector<double> facteurMasse;
    auto appliquerMasse = [&](double t, const Valeur& etat, Valeur& d) {
        if (masse.estVide()) return;
        Valeur M;
        if (masseConstante) {
            M = versDouble(masse);
        } else {
            std::vector<Valeur> a = {Valeur::scalaire(t), etat};
            auto r = it.appelerValeur(masse, a, 1);
            if (r.empty()) erreur("MATLAB:ode:BadMass", "The mass function returned nothing.");
            M = versDouble(r[0]);
        }
        std::vector<double> A(M.re.begin(), M.re.end());
        std::vector<double> b(d.re.begin(), d.re.end());
        if (A.size() != n * n) erreur("MATLAB:ode:BadMass", "The mass matrix has the wrong size.");
        if (!resoudreDense(A, b, n))
            erreur("MATLAB:ode:SingularMass", "The mass matrix is singular.");
        for (std::size_t k = 0; k < n; ++k) d.re[k] = b[k];
    };

    auto derivee = [&](double t, const Valeur& etat) {
        std::vector<Valeur> a = {Valeur::scalaire(t), etat};
        auto r = it.appelerValeur(f, a, 1);
        if (r.empty()) erreur("MATLAB:ode45:BadFunction", "The ODE function returned nothing.");
        Valeur d = versDouble(r[0]);
        d.dims = {(int)n, 1};
        d.re.resize(n, 0.0);
        appliquerMasse(t, etat, d);
        return d;
    };
    auto combiner = [](const Valeur& a, const Valeur& b, double coefficient) {
        Valeur r = a;
        for (std::size_t k = 0; k < r.re.size() && k < b.re.size(); ++k)
            r.re[k] += coefficient * b.re[k];
        return r;
    };

    EvenementsEDO evenements;
    Valeur fonctionEvenements = lireOptionValeur(args, 3, "Events");
    if (!fonctionEvenements.estVide()) {
        evenements.it = &it;
        evenements.f = fonctionEvenements;
        evenements.actif = true;
    }

    static const double a2 = 1.0 / 5, a3 = 3.0 / 10, a4 = 4.0 / 5, a5 = 8.0 / 9;
    // Coefficients de la sortie dense d'ordre cinq (Hairer, Norsett, Wanner).
    static const double d1 = -12715105075.0 / 11282082432.0;
    static const double d3 = 87487479700.0 / 32700410799.0;
    static const double d4 = -10690763975.0 / 1880347072.0;
    static const double d5 = 701980252875.0 / 199316789632.0;
    static const double d6 = -1453857185.0 / 822651844.0;
    static const double d7 = 69997945.0 / 29380423.0;

    std::vector<double> temps = {t0};
    std::vector<Valeur> etats = {y};
    // Cinq vecteurs de coefficients par pas accepte : ils permettent
    // d'evaluer la solution partout dans le pas, a l'ordre cinq.
    std::vector<std::array<std::vector<double>, 5>> coefficients;
    std::vector<double> hPas;

    double h = hInitial;
    if (!(h > 0)) h = (tf - t0) / 100.0;
    if (h == 0) h = 1e-3;
    if (std::fabs(h) > hMax) h = sens * hMax;
    double t = t0;
    int pas = 0;

    std::vector<double> gPrecedent;
    if (evenements.actif) gPrecedent = evenements.valeurs(t0, y);
    std::vector<double> tEvenements;
    std::vector<Valeur> yEvenements;
    std::vector<double> iEvenements;
    bool arret = false;

    // Interpolation dans le pas courant, formule de Hairer.
    auto interpoler = [&](const std::array<std::vector<double>, 5>& c, double theta) {
        Valeur r = y;
        r.re.assign(n, 0.0);
        double s = 1.0 - theta;
        for (std::size_t i = 0; i < n; ++i)
            r.re[i] = c[0][i] + theta * (c[1][i] + s * (c[2][i] + theta * (c[3][i] + s * c[4][i])));
        return r;
    };

    while (!arret && (tf - t) * sens > 0 && pas < 200000) {
        ++pas;
        if ((t + h - tf) * sens > 0) h = tf - t;
        Valeur k1 = derivee(t, y);
        Valeur k2 = derivee(t + a2 * h, combiner(y, k1, h / 5));
        Valeur y3 = y;
        for (std::size_t i = 0; i < y3.re.size(); ++i)
            y3.re[i] += h * (3.0 / 40 * k1.re[i] + 9.0 / 40 * k2.re[i]);
        Valeur k3 = derivee(t + a3 * h, y3);
        Valeur y4 = y;
        for (std::size_t i = 0; i < y4.re.size(); ++i)
            y4.re[i] += h * (44.0 / 45 * k1.re[i] - 56.0 / 15 * k2.re[i] + 32.0 / 9 * k3.re[i]);
        Valeur k4 = derivee(t + a4 * h, y4);
        Valeur y5 = y;
        for (std::size_t i = 0; i < y5.re.size(); ++i)
            y5.re[i] += h * (19372.0 / 6561 * k1.re[i] - 25360.0 / 2187 * k2.re[i] +
                             64448.0 / 6561 * k3.re[i] - 212.0 / 729 * k4.re[i]);
        Valeur k5 = derivee(t + a5 * h, y5);
        Valeur y6 = y;
        for (std::size_t i = 0; i < y6.re.size(); ++i)
            y6.re[i] += h * (9017.0 / 3168 * k1.re[i] - 355.0 / 33 * k2.re[i] +
                             46732.0 / 5247 * k3.re[i] + 49.0 / 176 * k4.re[i] -
                             5103.0 / 18656 * k5.re[i]);
        Valeur k6 = derivee(t + h, y6);
        Valeur suivant = y;
        for (std::size_t i = 0; i < suivant.re.size(); ++i)
            suivant.re[i] += h * (35.0 / 384 * k1.re[i] + 500.0 / 1113 * k3.re[i] +
                                  125.0 / 192 * k4.re[i] - 2187.0 / 6784 * k5.re[i] +
                                  11.0 / 84 * k6.re[i]);
        Valeur k7 = derivee(t + h, suivant);
        double erreurMax = 0;
        for (std::size_t i = 0; i < suivant.re.size(); ++i) {
            double estimation =
                h * (71.0 / 57600 * k1.re[i] - 71.0 / 16695 * k3.re[i] +
                     71.0 / 1920 * k4.re[i] - 17253.0 / 339200 * k5.re[i] +
                     22.0 / 525 * k6.re[i] - 1.0 / 40 * k7.re[i]);
            double echelle = tolAbsolue + tolRelative * std::max(std::fabs(y.re[i]),
                                                                 std::fabs(suivant.re[i]));
            if (!std::isfinite(estimation)) { erreurMax = INFINITY; break; }
            erreurMax = std::max(erreurMax, std::fabs(estimation) / echelle);
        }
        if (erreurMax <= 1.0 || std::fabs(h) < 1e-14) {
            std::array<std::vector<double>, 5> c;
            for (int j = 0; j < 5; ++j) c[j].assign(n, 0.0);
            for (std::size_t i = 0; i < n; ++i) {
                double delta = suivant.re[i] - y.re[i];
                c[0][i] = y.re[i];
                c[1][i] = delta;
                c[2][i] = h * k1.re[i] - delta;
                c[3][i] = delta - h * k7.re[i] - c[2][i];
                c[4][i] = h * (d1 * k1.re[i] + d3 * k3.re[i] + d4 * k4.re[i] +
                               d5 * k5.re[i] + d6 * k6.re[i] + d7 * k7.re[i]);
            }
            double tSuivant = t + h;
            if (evenements.actif) {
                std::vector<double> gSuivant = evenements.valeurs(tSuivant, suivant);
                double thetaArret = 2.0;
                for (std::size_t e = 0; e < gSuivant.size() && e < gPrecedent.size(); ++e) {
                    double avant = gPrecedent[e], apres = gSuivant[e];
                    bool traverse = (avant == 0.0 && pas > 1) ? false
                                                             : (avant * apres < 0.0 || apres == 0.0);
                    if (!traverse) continue;
                    double sensTraversee = (apres > avant) ? 1.0 : -1.0;
                    double voulu = e < evenements.direction.size() ? evenements.direction[e] : 0.0;
                    if (voulu != 0.0 && voulu != sensTraversee) continue;
                    // Dichotomie sur l'interpolant : la racine est
                    // localisee a la precision machine sans nouveau pas.
                    double bas = 0.0, haut = 1.0;
                    double gBas = avant;
                    for (int iter = 0; iter < 60; ++iter) {
                        double milieu = (bas + haut) / 2;
                        Valeur yMilieu = interpoler(c, milieu);
                        std::vector<double> gMilieu =
                            evenements.valeurs(t + milieu * h, yMilieu);
                        if (gMilieu[e] == 0.0) { bas = milieu; haut = milieu; break; }
                        if (gBas * gMilieu[e] < 0) {
                            haut = milieu;
                        } else {
                            bas = milieu;
                            gBas = gMilieu[e];
                        }
                    }
                    double theta = (bas + haut) / 2;
                    Valeur yRacine = interpoler(c, theta);
                    tEvenements.push_back(t + theta * h);
                    yEvenements.push_back(yRacine);
                    iEvenements.push_back((double)(e + 1));
                    double estArret = e < evenements.terminal.size() ? evenements.terminal[e] : 0.0;
                    if (estArret != 0.0) thetaArret = std::min(thetaArret, theta);
                }
                gPrecedent = gSuivant;
                if (thetaArret <= 1.0) {
                    // Le pas est tronque a l'instant de l'evenement.
                    Valeur yArret = interpoler(c, thetaArret);
                    double tArret = t + thetaArret * h;
                    for (std::size_t i = 0; i < n; ++i) {
                        double delta = yArret.re[i] - y.re[i];
                        c[1][i] *= thetaArret;
                        c[2][i] = thetaArret * (h * k1.re[i]) - delta;
                        c[3][i] = delta - c[1][i] - c[2][i];
                        c[4][i] = 0.0;
                        c[1][i] = delta;
                    }
                    hPas.push_back(thetaArret * h);
                    coefficients.push_back(c);
                    t = tArret;
                    y = yArret;
                    temps.push_back(t);
                    etats.push_back(y);
                    arret = true;
                    break;
                }
            }
            hPas.push_back(h);
            coefficients.push_back(c);
            t = tSuivant;
            y = suivant;
            temps.push_back(t);
            etats.push_back(y);
        }
        double facteur = (erreurMax == 0) ? 5.0 : 0.9 * std::pow(1.0 / erreurMax, 0.2);
        if (!std::isfinite(facteur)) facteur = 0.1;
        facteur = std::min(5.0, std::max(0.1, facteur));
        h *= ordreFaible ? std::min(facteur, 2.0) : facteur;
        if (std::fabs(h) > hMax) h = sens * hMax;
    }

    // Evaluation de la solution dense en un instant quelconque.
    auto evaluerDense = [&](double td) {
        if (coefficients.empty()) return etats[0];
        std::size_t k = 0;
        while (k + 1 < temps.size() && (td - temps[k + 1]) * sens > 0) ++k;
        if (k >= coefficients.size()) k = coefficients.size() - 1;
        double theta = (hPas[k] == 0) ? 0.0 : (td - temps[k]) / hPas[k];
        return interpoler(coefficients[k], theta);
    };

    std::vector<double> tSortie;
    std::vector<Valeur> ySortie;
    if (!pointsDemandes.empty()) {
        for (double td : pointsDemandes) {
            tSortie.push_back(td);
            ySortie.push_back(evaluerDense(td));
        }
    } else if (raffinement > 1 && temps.size() > 1) {
        // Refine points intermediaires par pas, comme MATLAB : la sortie
        // suit la courbe au lieu de la relier par des cordes.
        tSortie.push_back(temps[0]);
        ySortie.push_back(etats[0]);
        for (std::size_t k = 0; k + 1 < temps.size(); ++k) {
            for (int r = 1; r <= raffinement; ++r) {
                double theta = (double)r / raffinement;
                tSortie.push_back(temps[k] + theta * hPas[k]);
                ySortie.push_back(interpoler(coefficients[k], theta));
            }
        }
    } else {
        tSortie = temps;
        ySortie = etats;
    }
    Valeur Y = Valeur::matrice((int)tSortie.size(), (int)n);
    for (std::size_t i = 0; i < ySortie.size(); ++i)
        for (std::size_t j = 0; j < n; ++j)
            Y.re[i + j * tSortie.size()] = ySortie[i].re[j];
    if (nargout <= 1) {
        Valeur sol = Valeur::structureVide();
        sol.poserChamp("solver", Valeur::texte(ordreFaible ? "ode23" : "ode45"));
        sol.poserChamp("x", Valeur::ligne(temps));
        Valeur Ycomplet = Valeur::matrice((int)n, (int)temps.size());
        for (std::size_t i = 0; i < temps.size(); ++i)
            for (std::size_t j = 0; j < n; ++j)
                Ycomplet.re[j + i * n] = etats[i].re[j];
        sol.poserChamp("y", Ycomplet);
        // Coefficients de la sortie dense, ranges en cinq matrices n x pas.
        Valeur donnees = Valeur::structureVide();
        for (int j = 0; j < 5; ++j) {
            Valeur C = Valeur::matrice((int)n, (int)coefficients.size());
            for (std::size_t k = 0; k < coefficients.size(); ++k)
                for (std::size_t i = 0; i < n; ++i)
                    C.re[i + k * n] = coefficients[k][j][i];
            donnees.poserChamp(std::string("c") + char('1' + j), C);
        }
        donnees.poserChamp("h", Valeur::ligne(hPas));
        sol.poserChamp("idata", donnees);
        if (!tEvenements.empty()) {
            sol.poserChamp("xe", Valeur::ligne(tEvenements));
            Valeur Ye = Valeur::matrice((int)n, (int)tEvenements.size());
            for (std::size_t i = 0; i < tEvenements.size(); ++i)
                for (std::size_t j = 0; j < n; ++j)
                    Ye.re[j + i * n] = yEvenements[i].re[j];
            sol.poserChamp("ye", Ye);
            sol.poserChamp("ie", Valeur::ligne(iEvenements));
        }
        return {sol};
    }
    std::vector<Valeur> sorties{Valeur::colonne(tSortie), Y};
    if (nargout >= 3) {
        sorties.push_back(Valeur::colonne(tEvenements));
        Valeur Ye = Valeur::matrice((int)tEvenements.size(), (int)n);
        for (std::size_t i = 0; i < tEvenements.size(); ++i)
            for (std::size_t j = 0; j < n; ++j)
                Ye.re[i + j * tEvenements.size()] = yEvenements[i].re[j];
        sorties.push_back(Ye);
        sorties.push_back(Valeur::colonne(iEvenements));
    }
    return sorties;
}

// Evaluation d'une solution rendue par un solveur, en des instants
// quelconques.
FONCTION(fnDeval) {
    INUTILISE
    exigerArguments(args, 2, 3, "deval");
    Valeur sol = args[0];
    Valeur points = versDouble(args[1]);
    std::size_t indexComposante = 0;
    bool uneComposante = false;
    if (args.size() > 2 && !args[2].estVide()) {
        indexComposante = (std::size_t)args[2].scal();
        uneComposante = true;
    }
    if (!sol.estStructure() || !sol.aChamp("x") || !sol.aChamp("y"))
        erreur("MATLAB:deval:BadSolution", "The first argument must be a solution structure.");
    Valeur X = versDouble(sol.champ("x"));
    Valeur Y = versDouble(sol.champ("y"));
    std::size_t n = (std::size_t)Y.nlignes();
    std::size_t nPas = X.nelem();
    std::vector<double> temps(X.re.begin(), X.re.end());
    bool dense = sol.aChamp("idata");
    Valeur idata;
    if (dense) idata = sol.champ("idata");
    bool cinqCoefficients = dense && idata.estStructure() && idata.aChamp("c1") && idata.aChamp("h");
    bool hermite = dense && idata.estStructure() && idata.aChamp("yp");
    std::size_t nSortie = uneComposante ? 1 : n;
    Valeur R = Valeur::matrice((int)nSortie, (int)points.nelem());
    for (std::size_t q = 0; q < points.nelem(); ++q) {
        double td = points.re[q];
        std::size_t k = 0;
        double sens = (nPas > 1 && temps.back() < temps.front()) ? -1.0 : 1.0;
        while (k + 1 < nPas && (td - temps[k + 1]) * sens > 0) ++k;
        std::vector<double> valeur(n, 0.0);
        if (cinqCoefficients) {
            Valeur h = versDouble(idata.champ("h"));
            std::size_t kc = std::min(k, (std::size_t)std::max<int>(0, (int)h.nelem() - 1));
            double pasCourant = h.nelem() ? h.re[kc] : 0.0;
            double theta = (pasCourant == 0) ? 0.0 : (td - temps[kc]) / pasCourant;
            double s = 1.0 - theta;
            std::vector<Valeur> C;
            for (int j = 0; j < 5; ++j)
                C.push_back(versDouble(idata.champ(std::string("c") + char('1' + j))));
            for (std::size_t i = 0; i < n; ++i) {
                double c1 = C[0].re[i + kc * n], c2 = C[1].re[i + kc * n];
                double c3 = C[2].re[i + kc * n], c4 = C[3].re[i + kc * n];
                double c5 = C[4].re[i + kc * n];
                valeur[i] = c1 + theta * (c2 + s * (c3 + theta * (c4 + s * c5)));
            }
        } else if (hermite) {
            // Cubique d'Hermite : elle raccorde valeurs et derivees aux
            // deux bouts du pas, donc elle est exacte a l'ordre trois.
            Valeur YP = versDouble(idata.champ("yp"));
            std::size_t k1 = std::min(k + 1, nPas - 1);
            double large = temps[k1] - temps[k];
            double theta = (large == 0) ? 0.0 : (td - temps[k]) / large;
            double h00 = (1 + 2 * theta) * (1 - theta) * (1 - theta);
            double h10 = theta * (1 - theta) * (1 - theta);
            double h01 = theta * theta * (3 - 2 * theta);
            double h11 = theta * theta * (theta - 1);
            for (std::size_t i = 0; i < n; ++i)
                valeur[i] = h00 * Y.re[i + k * n] + h10 * large * YP.re[i + k * n] +
                            h01 * Y.re[i + k1 * n] + h11 * large * YP.re[i + k1 * n];
        } else {
            // Interpolation lineaire entre les deux pas encadrants, faute
            // de coefficients de sortie dense.
            std::size_t k1 = std::min(k + 1, nPas - 1);
            double denominateur = temps[k1] - temps[k];
            double frac = (denominateur == 0) ? 0.0 : (td - temps[k]) / denominateur;
            for (std::size_t i = 0; i < n; ++i)
                valeur[i] = Y.re[i + k * n] + frac * (Y.re[i + k1 * n] - Y.re[i + k * n]);
        }
        if (uneComposante) {
            if (indexComposante < 1 || indexComposante > n)
                erreur("MATLAB:deval:BadIndex", "Component index out of range.");
            R.re[q] = valeur[indexComposante - 1];
        } else {
            for (std::size_t i = 0; i < n; ++i) R.re[i + q * nSortie] = valeur[i];
        }
    }
    return {R};
}

// -------------------------------------------- equations differentielles raides
//
// Un probleme est raide quand ses echelles de temps sont tres separees :
// un solveur explicite y prend alors des pas dictes par la stabilite et
// non par la precision, et n'avance plus. Les methodes qui suivent sont
// implicites. Chaque pas resout un systeme non lineaire par Newton, avec
// une jacobienne calculee par differences finies avant.

// Elimination de Gauss a pivot partiel. La matrice est rangee par
// colonnes ; la permutation des lignes reste logique, on ne deplace rien.
bool resoudreDense(std::vector<double>& a, std::vector<double>& b, std::size_t n) {
    std::vector<std::size_t> ordre(n);
    for (std::size_t i = 0; i < n; ++i) ordre[i] = i;
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t meilleur = k;
        double pivot = std::fabs(a[ordre[k] + k * n]);
        for (std::size_t i = k + 1; i < n; ++i) {
            double v = std::fabs(a[ordre[i] + k * n]);
            if (v > pivot) {
                pivot = v;
                meilleur = i;
            }
        }
        if (!(pivot > 0.0)) return false;
        std::swap(ordre[k], ordre[meilleur]);
        for (std::size_t i = k + 1; i < n; ++i) {
            double facteur = a[ordre[i] + k * n] / a[ordre[k] + k * n];
            for (std::size_t j = k + 1; j < n; ++j)
                a[ordre[i] + j * n] -= facteur * a[ordre[k] + j * n];
            b[ordre[i]] -= facteur * b[ordre[k]];
        }
    }
    std::vector<double> x(n, 0.0);
    for (std::size_t ii = n; ii-- > 0;) {
        double somme = b[ordre[ii]];
        for (std::size_t j = ii + 1; j < n; ++j) somme -= a[ordre[ii] + j * n] * x[j];
        x[ii] = somme / a[ordre[ii] + ii * n];
    }
    b = x;
    return true;
}

struct EDORaide {
    Interpreteur* it = nullptr;
    Valeur f;
    std::size_t n = 0;
    // Masse : le systeme s'ecrit M(t,y) y' = f(t,y).
    Valeur masse;
    bool masseConstante = false;
    // Jacobienne fournie par l'utilisateur : matrice constante, ou
    // fonction de (t,y). Sans elle, elle est calculee par differences.
    Valeur jacobienneFournie;
    // Motif de creux : les entrees hors motif sont structurellement
    // nulles, et les colonnes qui ne se recouvrent pas se calculent d'une
    // seule evaluation.
    std::vector<char> motif;

    std::vector<double> evaluer(double t, const std::vector<double>& y) {
        std::vector<Valeur> a = {Valeur::scalaire(t), Valeur::colonne(y)};
        auto r = it->appelerValeur(f, a, 1);
        if (r.empty()) erreur("MATLAB:ode:BadFunction", "The ODE function returned nothing.");
        Valeur d = versDouble(r[0]);
        std::vector<double> s(n, 0.0);
        for (std::size_t k = 0; k < n && k < d.re.size(); ++k) s[k] = d.re[k];
        appliquerMasse(t, y, s);
        return s;
    }

    void appliquerMasse(double t, const std::vector<double>& y, std::vector<double>& s) {
        if (masse.estVide()) return;
        Valeur M;
        if (masseConstante) {
            M = versDouble(masse);
        } else {
            std::vector<Valeur> a = {Valeur::scalaire(t), Valeur::colonne(y)};
            auto r = it->appelerValeur(masse, a, 1);
            if (r.empty()) erreur("MATLAB:ode:BadMass", "The mass function returned nothing.");
            M = versDouble(r[0]);
        }
        if (M.re.size() != n * n)
            erreur("MATLAB:ode:BadMass", "The mass matrix has the wrong size.");
        std::vector<double> A(M.re.begin(), M.re.end());
        if (!resoudreDense(A, s, n))
            erreur("MATLAB:ode:SingularMass", "The mass matrix is singular.");
    }

    // Jacobienne par differences avant. Le pas suit MATLAB : racine de
    // l'epsilon machine, mise a l'echelle de la composante. Quand
    // l'utilisateur la fournit, on la prend telle quelle ; quand il donne
    // un motif de creux, les colonnes disjointes sont groupees, ce qui
    // ramene le nombre d'evaluations au nombre de groupes.
    void jacobienne(double t, const std::vector<double>& y, const std::vector<double>& f0,
                    std::vector<double>& J) {
        if (!jacobienneFournie.estVide()) {
            Valeur Jv;
            if (jacobienneFournie.estFonction()) {
                std::vector<Valeur> a = {Valeur::scalaire(t), Valeur::colonne(y)};
                auto r = it->appelerValeur(jacobienneFournie, a, 1);
                if (r.empty())
                    erreur("MATLAB:ode:BadJacobian", "The Jacobian function returned nothing.");
                Jv = versDouble(r[0]);
            } else {
                Jv = versDouble(jacobienneFournie);
            }
            if (Jv.re.size() != n * n)
                erreur("MATLAB:ode:BadJacobian", "The Jacobian has the wrong size.");
            J.assign(Jv.re.begin(), Jv.re.end());
            return;
        }
        J.assign(n * n, 0.0);
        std::vector<std::vector<std::size_t>> groupes = grouperColonnes();
        std::vector<double> yp = y;
        for (const auto& groupe : groupes) {
            std::vector<double> pasParColonne(groupe.size(), 0.0);
            std::vector<double> effectifs(groupe.size(), 0.0);
            for (std::size_t g = 0; g < groupe.size(); ++g) {
                std::size_t j = groupe[g];
                double sauve = y[j];
                double pas = 1.4901161193847656e-08 * std::max(std::fabs(sauve), 1e-3);
                yp[j] = sauve + pas;
                effectifs[g] = yp[j] - sauve;   // le pas reellement pris apres arrondi
                pasParColonne[g] = pas;
            }
            std::vector<double> f1 = evaluer(t, yp);
            for (std::size_t g = 0; g < groupe.size(); ++g) {
                std::size_t j = groupe[g];
                yp[j] = y[j];
                for (std::size_t i = 0; i < n; ++i) {
                    if (!motif.empty() && !motif[i + j * n]) continue;
                    J[i + j * n] = (f1[i] - f0[i]) / effectifs[g];
                }
            }
        }
    }

    // Groupement de colonnes : deux colonnes dont les lignes non nulles
    // sont disjointes peuvent etre perturbees ensemble sans se melanger.
    std::vector<std::vector<std::size_t>> grouperColonnes() {
        std::vector<std::vector<std::size_t>> groupes;
        if (motif.empty()) {
            for (std::size_t j = 0; j < n; ++j) groupes.push_back({j});
            return groupes;
        }
        std::vector<std::vector<char>> occupees;
        for (std::size_t j = 0; j < n; ++j) {
            bool place = false;
            for (std::size_t g = 0; g < groupes.size() && !place; ++g) {
                bool libre = true;
                for (std::size_t i = 0; i < n && libre; ++i)
                    if (motif[i + j * n] && occupees[g][i]) libre = false;
                if (libre) {
                    groupes[g].push_back(j);
                    for (std::size_t i = 0; i < n; ++i)
                        if (motif[i + j * n]) occupees[g][i] = 1;
                    place = true;
                }
            }
            if (!place) {
                groupes.push_back({j});
                occupees.push_back(std::vector<char>(n, 0));
                for (std::size_t i = 0; i < n; ++i)
                    if (motif[i + j * n]) occupees.back()[i] = 1;
            }
        }
        return groupes;
    }

    double deriveeTemps(double t, const std::vector<double>& y,
                        const std::vector<double>& f0, std::vector<double>& T) {
        double pas = 1.4901161193847656e-08 * std::max(std::fabs(t), 1e-3);
        std::vector<double> f1 = evaluer(t + pas, y);
        T.assign(n, 0.0);
        for (std::size_t i = 0; i < n; ++i) T[i] = (f1[i] - f0[i]) / pas;
        return pas;
    }
};

double normeEchelle(const std::vector<double>& e, const std::vector<double>& y,
                    const std::vector<double>& yPrecedent, double tolRel, double tolAbs) {
    double pire = 0.0;
    for (std::size_t i = 0; i < e.size(); ++i) {
        if (!std::isfinite(e[i])) return INFINITY;   // un NaN n'est pas une petite erreur
        double echelle = tolAbs + tolRel * std::max(std::fabs(y[i]), std::fabs(yPrecedent[i]));
        pire = std::max(pire, std::fabs(e[i]) / echelle);
    }
    return pire;
}

// Poids de la derivee du polynome de Lagrange au premier noeud : c'est ce
// qui donne les coefficients d'une BDF a pas variable, sans supposer un
// pas constant ni redemarrer a l'ordre 1 apres chaque changement de pas.
void poidsBDF(const std::vector<double>& noeuds, std::vector<double>& alpha) {
    std::size_t m = noeuds.size();
    alpha.assign(m, 0.0);
    double t0 = noeuds[0];
    double somme = 0.0;
    for (std::size_t j = 1; j < m; ++j) somme += 1.0 / (t0 - noeuds[j]);
    alpha[0] = somme;
    for (std::size_t i = 1; i < m; ++i) {
        double haut = 1.0, bas = 1.0;
        for (std::size_t j = 1; j < m; ++j)
            if (j != i) haut *= (t0 - noeuds[j]);
        for (std::size_t j = 0; j < m; ++j)
            if (j != i) bas *= (noeuds[i] - noeuds[j]);
        alpha[i] = haut / bas;
    }
}

// Valeur en T du polynome interpolant les couples (noeuds, valeurs).
void extrapolerLagrange(const std::vector<double>& noeuds,
                        const std::vector<std::vector<double>>& valeurs, double t,
                        std::vector<double>& sortie) {
    std::size_t m = noeuds.size();
    std::size_t n = valeurs.empty() ? 0 : valeurs[0].size();
    sortie.assign(n, 0.0);
    for (std::size_t i = 0; i < m; ++i) {
        double poids = 1.0;
        for (std::size_t j = 0; j < m; ++j)
            if (j != i) poids *= (t - noeuds[j]) / (noeuds[i] - noeuds[j]);
        for (std::size_t k = 0; k < n; ++k) sortie[k] += poids * valeurs[i][k];
    }
}

enum class MethodeRaide { BDF, Rosenbrock, Trapeze, TrBdf2 };

std::vector<Valeur> resoudreEDORaide(Interpreteur& it, std::vector<Valeur>& args, int nargout,
                                     MethodeRaide methode, const char* nom) {
    exigerArguments(args, 3, 4, nom);
    EDORaide p;
    p.it = &it;
    p.f = args[0];
    const Valeur& intervalle = args[1];
    Valeur depart = versDouble(args[2]);
    p.n = depart.nelem();
    if (p.n == 0) erreur("MATLAB:ode:EmptyInitial", "The initial condition is empty.");
    std::vector<double> y(p.n, 0.0);
    for (std::size_t k = 0; k < p.n; ++k) y[k] = depart.re[k];

    double t0 = intervalle.re[0];
    double tf = intervalle.re[intervalle.nelem() - 1];
    std::vector<double> pointsDemandes;
    if (intervalle.nelem() > 2)
        for (std::size_t k = 0; k < intervalle.nelem(); ++k)
            pointsDemandes.push_back(intervalle.re[k]);
    // Les tolerances par defaut sont celles des autres solveurs du module.
    double tolRel = lireOption(args, 3, "RelTol", 1e-6);
    double tolAbs = lireOption(args, 3, "AbsTol", 1e-9);
    double sens = (tf >= t0) ? 1.0 : -1.0;
    double etendue = std::fabs(tf - t0);
    double hMax = lireOption(args, 3, "MaxStep", etendue > 0 ? etendue / 10.0 : 1.0);
    double h = lireOption(args, 3, "InitialStep", 0.0);
    if (!(h > 0)) h = std::min(hMax, etendue > 0 ? etendue / 1000.0 : 1e-3);
    if (h <= 0) h = 1e-3;
    int ordreMaximum = (int)lireOption(args, 3, "MaxOrder", 5.0);
    ordreMaximum = std::min(5, std::max(1, ordreMaximum));

    // Masse, jacobienne fournie et motif de creux.
    p.masse = lireOptionValeur(args, 3, "Mass");
    p.masseConstante = !p.masse.estVide() && !p.masse.estFonction();
    p.jacobienneFournie = lireOptionValeur(args, 3, "Jacobian");
    Valeur motif = lireOptionValeur(args, 3, "JPattern");
    if (!motif.estVide()) {
        Valeur M = versDouble(motif);
        if (M.re.size() == p.n * p.n) {
            p.motif.assign(p.n * p.n, 0);
            for (std::size_t k = 0; k < p.n * p.n; ++k)
                p.motif[k] = (M.re[k] != 0.0) ? 1 : 0;
        }
    }
    // Evenements : meme convention que pour ode45.
    EvenementsEDO evenements;
    Valeur fonctionEvenements = lireOptionValeur(args, 3, "Events");
    if (!fonctionEvenements.estVide()) {
        evenements.it = &it;
        evenements.f = fonctionEvenements;
        evenements.actif = true;
    }
    std::vector<double> gPrecedent;
    if (evenements.actif) gPrecedent = evenements.valeurs(t0, Valeur::colonne(y));
    std::vector<double> tEvenements;
    std::vector<std::vector<double>> yEvenements;
    std::vector<double> iEvenements;
    bool arretEvenement = false;

    std::vector<double> temps = {t0};
    std::vector<std::vector<double>> etats = {y};
    std::vector<double> f0 = p.evaluer(t0, y);
    // Les derivees aux points de sortie permettent une interpolation
    // cubique d'Hermite, exacte a l'ordre trois, la ou une corde ne l'est
    // qu'a l'ordre un.
    std::vector<std::vector<double>> derivees = {f0};
    std::vector<double> J, T, alpha, prediction;

    const double d = 1.0 / (2.0 + std::sqrt(2.0));       // Rosenbrock (2,3)
    const double e32 = 6.0 + std::sqrt(2.0);
    const double gamma = 2.0 - std::sqrt(2.0);           // TR-BDF2

    // Toutes les methodes implicites d'ici resolvent la meme forme :
    //     c0 * x - coefF * f(t1, x) = reste.
    // Newton s'arrete des qu'il diverge : raccourcir le pas rend la
    // matrice c0*I - coefF*J diagonalement dominante, et fait mieux que
    // s'acharner sur une jacobienne perimee.
    auto newton = [&](double c0, double coefF, double t1, const std::vector<double>& reste,
                      std::vector<double>& x) -> bool {
        double amplitudePrecedente = INFINITY;
        for (int iteration = 0; iteration < 20; ++iteration) {
            std::vector<double> fCourant = p.evaluer(t1, x);
            for (std::size_t i = 0; i < p.n; ++i)
                if (!std::isfinite(fCourant[i])) return false;
            std::vector<double> M(p.n * p.n, 0.0), correction(p.n, 0.0);
            for (std::size_t i = 0; i < p.n; ++i)
                for (std::size_t j = 0; j < p.n; ++j)
                    M[i + j * p.n] = (i == j ? c0 : 0.0) - coefF * J[i + j * p.n];
            for (std::size_t i = 0; i < p.n; ++i)
                correction[i] = -(c0 * x[i] - coefF * fCourant[i] - reste[i]);
            if (!resoudreDense(M, correction, p.n)) return false;
            double amplitude = 0.0;
            for (std::size_t i = 0; i < p.n; ++i) {
                x[i] += correction[i];
                if (!std::isfinite(x[i])) return false;
                double echelle = tolAbs + tolRel * std::fabs(x[i]);
                amplitude = std::max(amplitude, std::fabs(correction[i]) / echelle);
            }
            if (amplitude < 0.05) return true;
            if (iteration > 0 && amplitude > 2.0 * amplitudePrecedente) return false;
            amplitudePrecedente = amplitude;
        }
        return false;
    };

    double t = t0;
    int pasFaits = 0;
    int refusConsecutifs = 0;
    // La BDF n'est zero-stable a l'ordre eleve que si les pas voisins se
    // ressemblent. On ne monte donc en ordre qu'apres autant de pas
    // acceptes que d'ordre vise, et le compteur repart de zero des qu'un
    // pas est refuse.
    int pasStables = 0;
    const int maxPas = 500000;
    while ((tf - t) * sens > 1e-14 * std::max(1.0, std::fabs(tf)) && pasFaits < maxPas) {
        if ((t + sens * h - tf) * sens > 0) h = std::fabs(tf - t);
        double pas = sens * h;
        if (t + pas == t)
            erreur("MATLAB:ode:UnableToMeetTolerances",
                   "Unable to meet integration tolerances without reducing the step size "
                   "below the smallest value allowed.");
        std::vector<double> yNouveau = y, erreurLocale(p.n, 0.0);
        bool reussi = false;
        int ordre = 1;

        p.jacobienne(t, y, f0, J);

        if (methode == MethodeRaide::Rosenbrock) {
            ordre = 2;
            p.deriveeTemps(t, y, f0, T);
            std::vector<double> W(p.n * p.n, 0.0);
            for (std::size_t i = 0; i < p.n; ++i)
                for (std::size_t j = 0; j < p.n; ++j)
                    W[i + j * p.n] = (i == j ? 1.0 : 0.0) - pas * d * J[i + j * p.n];
            std::vector<double> k1(p.n);
            for (std::size_t i = 0; i < p.n; ++i) k1[i] = f0[i] + pas * d * T[i];
            std::vector<double> copie = W;
            if (resoudreDense(copie, k1, p.n)) {
                std::vector<double> milieu(p.n);
                for (std::size_t i = 0; i < p.n; ++i) milieu[i] = y[i] + 0.5 * pas * k1[i];
                std::vector<double> f1 = p.evaluer(t + 0.5 * pas, milieu);
                std::vector<double> k2(p.n);
                for (std::size_t i = 0; i < p.n; ++i) k2[i] = f1[i] - k1[i];
                copie = W;
                if (resoudreDense(copie, k2, p.n)) {
                    for (std::size_t i = 0; i < p.n; ++i) k2[i] += k1[i];
                    for (std::size_t i = 0; i < p.n; ++i) yNouveau[i] = y[i] + pas * k2[i];
                    std::vector<double> f2 = p.evaluer(t + pas, yNouveau);
                    std::vector<double> k3(p.n);
                    for (std::size_t i = 0; i < p.n; ++i)
                        k3[i] = f2[i] - e32 * (k2[i] - f1[i]) - 2.0 * (k1[i] - f0[i]) +
                                pas * d * T[i];
                    copie = W;
                    if (resoudreDense(copie, k3, p.n)) {
                        for (std::size_t i = 0; i < p.n; ++i)
                            erreurLocale[i] = pas / 6.0 * (k1[i] - 2.0 * k2[i] + k3[i]);
                        reussi = true;
                    }
                }
            }
        } else if (methode == MethodeRaide::BDF) {
            std::size_t dispo = temps.size();
            std::size_t k = std::min<std::size_t>((std::size_t)ordreMaximum, dispo);
            k = std::min<std::size_t>(k, (std::size_t)pasStables + 1);
            if (k < 1) k = 1;
            ordre = (int)k;
            double t1 = t + pas;
            std::vector<double> noeuds = {t1};
            for (std::size_t j = 0; j < k; ++j) noeuds.push_back(temps[temps.size() - 1 - j]);
            poidsBDF(noeuds, alpha);
            std::vector<double> reste(p.n, 0.0);
            for (std::size_t i = 0; i < p.n; ++i) {
                double somme = 0.0;
                for (std::size_t j = 1; j < alpha.size(); ++j)
                    somme += alpha[j] * etats[etats.size() - j][i];
                reste[i] = -somme;
            }
            // Predicteur : le polynome passant par les k+1 derniers points,
            // extrapole en t1. Son erreur est du meme ordre que celle du
            // correcteur, ce qui en fait une estimation de l'erreur locale.
            std::size_t m = std::min<std::size_t>(k + 1, dispo);
            std::vector<double> noeudsPred(m);
            std::vector<std::vector<double>> valeursPred(m);
            for (std::size_t j = 0; j < m; ++j) {
                noeudsPred[j] = temps[temps.size() - 1 - j];
                valeursPred[j] = etats[etats.size() - 1 - j];
            }
            extrapolerLagrange(noeudsPred, valeursPred, t1, prediction);
            yNouveau = prediction;
            if (newton(alpha[0], 1.0, t1, reste, yNouveau)) {
                for (std::size_t i = 0; i < p.n; ++i)
                    erreurLocale[i] = (yNouveau[i] - prediction[i]) / (ordre + 1.0);
                reussi = true;
            }
        } else {
            ordre = 2;
            double t1 = t + pas;
            std::vector<double> reste(p.n, 0.0);
            double c0 = 1.0, coefF = 0.5 * pas;
            if (methode == MethodeRaide::Trapeze) {
                for (std::size_t i = 0; i < p.n; ++i) reste[i] = y[i] + 0.5 * pas * f0[i];
            } else {
                // TR-BDF2 : trapeze jusqu'a t + gamma*h, puis BDF2 sur le
                // reste du pas. Les deux etages partagent la jacobienne.
                double h1 = gamma * pas;
                std::vector<double> restePremier(p.n), yEtoile = y;
                for (std::size_t i = 0; i < p.n; ++i)
                    restePremier[i] = y[i] + 0.5 * h1 * f0[i];
                if (!newton(1.0, 0.5 * h1, t + h1, restePremier, yEtoile)) {
                    ++refusConsecutifs;
                    pasStables = 0;
                    h *= 0.25;
                    if (refusConsecutifs > 200)
                        erreur("MATLAB:ode:UnableToMeetTolerances",
                               "Unable to meet integration tolerances without reducing the "
                               "step size below the smallest value allowed.");
                    continue;
                }
                double denom = gamma * (2.0 - gamma);
                coefF = (1.0 - gamma) / (2.0 - gamma) * pas;
                for (std::size_t i = 0; i < p.n; ++i)
                    reste[i] = yEtoile[i] / denom -
                               ((1.0 - gamma) * (1.0 - gamma) / denom) * y[i];
            }
            yNouveau = y;
            if (newton(c0, coefF, t1, reste, yNouveau)) {
                // Euler implicite au meme pas donne la solution d'ordre
                // un. L'ecart majore l'erreur locale du schema d'ordre
                // deux : l'estimation est prudente, le pas retenu plus
                // court que necessaire.
                std::vector<double> yEuler = yNouveau;
                if (newton(1.0, pas, t1, y, yEuler)) {
                    for (std::size_t i = 0; i < p.n; ++i)
                        erreurLocale[i] = 0.25 * (yNouveau[i] - yEuler[i]);
                    reussi = true;
                }
            }
        }

        if (reussi)
            for (std::size_t i = 0; i < p.n; ++i)
                if (!std::isfinite(yNouveau[i])) reussi = false;

        double mesure = reussi ? normeEchelle(erreurLocale, yNouveau, y, tolRel, tolAbs)
                               : INFINITY;
        static const bool tracer = std::getenv("MATLIBRE_ODE_TRACE") != nullptr;
        if (tracer)
            std::fprintf(stderr, "%s t=%.6g h=%.3g ordre=%d mesure=%.3g %s\n", nom, t, h, ordre,
                         mesure, (reussi && mesure <= 1.0) ? "ok" : "refuse");

        if (reussi && mesure <= 1.0) {
            double tNouveau = t + pas;
            std::vector<double> fNouveau = p.evaluer(tNouveau, yNouveau);
            // Interpolation cubique d'Hermite dans le pas qui vient d'etre
            // accepte : elle sert a placer les evenements.
            auto interpolerPas = [&](double theta) {
                std::vector<double> r(p.n, 0.0);
                double h00 = (1 + 2 * theta) * (1 - theta) * (1 - theta);
                double h10 = theta * (1 - theta) * (1 - theta);
                double h01 = theta * theta * (3 - 2 * theta);
                double h11 = theta * theta * (theta - 1);
                for (std::size_t i = 0; i < p.n; ++i)
                    r[i] = h00 * y[i] + h10 * pas * f0[i] + h01 * yNouveau[i] +
                           h11 * pas * fNouveau[i];
                return r;
            };
            if (evenements.actif) {
                std::vector<double> gSuivant =
                    evenements.valeurs(tNouveau, Valeur::colonne(yNouveau));
                double thetaArret = 2.0;
                for (std::size_t e = 0; e < gSuivant.size() && e < gPrecedent.size(); ++e) {
                    double avant = gPrecedent[e], apres = gSuivant[e];
                    bool traverse = (avant == 0.0 && pasFaits > 0)
                                        ? false
                                        : (avant * apres < 0.0 || apres == 0.0);
                    if (!traverse) continue;
                    double sensTraversee = (apres > avant) ? 1.0 : -1.0;
                    double voulu =
                        e < evenements.direction.size() ? evenements.direction[e] : 0.0;
                    if (voulu != 0.0 && voulu != sensTraversee) continue;
                    double bas = 0.0, haut = 1.0, gBas = avant;
                    for (int iter = 0; iter < 60; ++iter) {
                        double milieu = (bas + haut) / 2;
                        std::vector<double> yMilieu = interpolerPas(milieu);
                        std::vector<double> gMilieu =
                            evenements.valeurs(t + milieu * pas, Valeur::colonne(yMilieu));
                        if (gMilieu[e] == 0.0) { bas = milieu; haut = milieu; break; }
                        if (gBas * gMilieu[e] < 0) {
                            haut = milieu;
                        } else {
                            bas = milieu;
                            gBas = gMilieu[e];
                        }
                    }
                    double theta = (bas + haut) / 2;
                    tEvenements.push_back(t + theta * pas);
                    yEvenements.push_back(interpolerPas(theta));
                    iEvenements.push_back((double)(e + 1));
                    double estArret =
                        e < evenements.terminal.size() ? evenements.terminal[e] : 0.0;
                    if (estArret != 0.0) thetaArret = std::min(thetaArret, theta);
                }
                gPrecedent = gSuivant;
                if (thetaArret <= 1.0) {
                    std::vector<double> yArret = interpolerPas(thetaArret);
                    t = t + thetaArret * pas;
                    y = yArret;
                    f0 = p.evaluer(t, y);
                    temps.push_back(t);
                    etats.push_back(y);
                    derivees.push_back(f0);
                    ++pasFaits;
                    arretEvenement = true;
                    break;
                }
            }
            t = tNouveau;
            y = yNouveau;
            f0 = fNouveau;
            temps.push_back(t);
            etats.push_back(y);
            derivees.push_back(f0);
            ++pasFaits;
            refusConsecutifs = 0;
            ++pasStables;
            double exposant = 1.0 / (ordre + 1.0);
            double facteur = (mesure <= 0) ? 5.0 : 0.9 * std::pow(1.0 / mesure, exposant);
            double plafond = (methode == MethodeRaide::BDF) ? 2.0 : 5.0;
            facteur = std::min(plafond, std::max(0.2, facteur));
            // Bande morte autour de 1 : laisser le pas tranquille aide la
            // stabilite de la BDF et evite de recalculer pour rien.
            if (facteur > 1.0 && facteur < 1.2) facteur = 1.0;
            if (facteur < 1.0 && facteur > 0.9) facteur = 1.0;
            h *= facteur;
            if (h > hMax) h = hMax;
        } else {
            ++refusConsecutifs;
            pasStables = 0;
            double facteur = std::isfinite(mesure)
                                 ? 0.9 * std::pow(1.0 / mesure, 1.0 / (ordre + 1.0))
                                 : 0.25;
            h *= std::min(0.9, std::max(0.1, facteur));
            if (refusConsecutifs > 200)
                erreur("MATLAB:ode:UnableToMeetTolerances",
                       "Unable to meet integration tolerances without reducing the step size "
                       "below the smallest value allowed.");
        }
    }

    // Sortie : les pas internes, ou les instants demandes par interpolation
    // lineaire entre deux pas.
    std::vector<double> tSortie;
    std::vector<std::vector<double>> ySortie;
    if (pointsDemandes.empty()) {
        tSortie = temps;
        ySortie = etats;
    } else {
        for (double td : pointsDemandes) {
            std::size_t k = 0;
            while (k + 1 < temps.size() && (temps[k + 1] - td) * sens < 0) ++k;
            if (k + 1 >= temps.size()) {
                ySortie.push_back(etats.back());
            } else {
                double large = temps[k + 1] - temps[k];
                double theta = (large == 0.0) ? 0.0 : (td - temps[k]) / large;
                double h00 = (1 + 2 * theta) * (1 - theta) * (1 - theta);
                double h10 = theta * (1 - theta) * (1 - theta);
                double h01 = theta * theta * (3 - 2 * theta);
                double h11 = theta * theta * (theta - 1);
                std::vector<double> interp(p.n, 0.0);
                for (std::size_t i = 0; i < p.n; ++i)
                    interp[i] = h00 * etats[k][i] + h10 * large * derivees[k][i] +
                                h01 * etats[k + 1][i] + h11 * large * derivees[k + 1][i];
                ySortie.push_back(interp);
            }
            tSortie.push_back(td);
        }
    }
    Valeur Y = Valeur::matrice((int)tSortie.size(), (int)p.n);
    for (std::size_t i = 0; i < ySortie.size(); ++i)
        for (std::size_t j = 0; j < p.n; ++j)
            Y.re[i + j * tSortie.size()] = ySortie[i][j];
    if (nargout <= 1) {
        Valeur sol = Valeur::structureVide();
        sol.poserChamp("solver", Valeur::texte(nom));
        sol.poserChamp("x", Valeur::ligne(temps));
        Valeur Ycomplet = Valeur::matrice((int)p.n, (int)temps.size());
        for (std::size_t i = 0; i < temps.size(); ++i)
            for (std::size_t j = 0; j < p.n; ++j)
                Ycomplet.re[j + i * p.n] = etats[i][j];
        sol.poserChamp("y", Ycomplet);
        // Derivees aux memes instants : DEVAL s'en sert pour interpoler
        // par Hermite au lieu de relier les points par des cordes.
        Valeur YP = Valeur::matrice((int)p.n, (int)temps.size());
        for (std::size_t i = 0; i < temps.size(); ++i)
            for (std::size_t j = 0; j < p.n; ++j)
                YP.re[j + i * p.n] = derivees[i][j];
        Valeur donnees = Valeur::structureVide();
        donnees.poserChamp("yp", YP);
        sol.poserChamp("idata", donnees);
        if (!tEvenements.empty()) {
            sol.poserChamp("xe", Valeur::ligne(tEvenements));
            Valeur Ye = Valeur::matrice((int)p.n, (int)tEvenements.size());
            for (std::size_t i = 0; i < tEvenements.size(); ++i)
                for (std::size_t j = 0; j < p.n; ++j)
                    Ye.re[j + i * p.n] = yEvenements[i][j];
            sol.poserChamp("ye", Ye);
            sol.poserChamp("ie", Valeur::ligne(iEvenements));
        }
        return {sol};
    }
    std::vector<Valeur> sorties{Valeur::colonne(tSortie), Y};
    if (nargout >= 3) {
        sorties.push_back(Valeur::colonne(tEvenements));
        Valeur Ye = Valeur::matrice((int)tEvenements.size(), (int)p.n);
        for (std::size_t i = 0; i < tEvenements.size(); ++i)
            for (std::size_t j = 0; j < p.n; ++j)
                Ye.re[i + j * tEvenements.size()] = yEvenements[i][j];
        sorties.push_back(Ye);
        sorties.push_back(Valeur::colonne(iEvenements));
    }
    (void)arretEvenement;
    return sorties;
}

FONCTION(fnOde15s) {
    return resoudreEDORaide(it, args, nargout, MethodeRaide::BDF, "ode15s");
}
FONCTION(fnOde23s) {
    return resoudreEDORaide(it, args, nargout, MethodeRaide::Rosenbrock, "ode23s");
}
FONCTION(fnOde23t) {
    return resoudreEDORaide(it, args, nargout, MethodeRaide::Trapeze, "ode23t");
}
FONCTION(fnOde23tb) {
    return resoudreEDORaide(it, args, nargout, MethodeRaide::TrBdf2, "ode23tb");
}

FONCTION(fnOde45) { return resoudreEDO(it, args, nargout, false); }
FONCTION(fnOde23) { return resoudreEDO(it, args, nargout, true); }

// Noms canoniques des options des solveurs d'EDO. MATLAB accepte
// n'importe quelle casse ; on ramene donc chaque nom a sa forme
// officielle avant de le ranger, sans quoi odeset('reltol',...) serait
// silencieusement ignore par le solveur.
const std::vector<const char*>& nomsOptionsEDO() {
    static const std::vector<const char*> noms = {
        "RelTol", "AbsTol", "NormControl", "OutputFcn", "OutputSel", "Refine",
        "Stats", "InitialStep", "MaxStep", "Events", "Jacobian", "JPattern",
        "Vectorized", "Mass", "MStateDependence", "MvPattern", "MassSingular",
        "InitialSlope", "MaxOrder", "BDF", "NonNegative"};
    return noms;
}

std::string canoniserOptionEDO(const std::string& nom) {
    for (const char* candidat : nomsOptionsEDO()) {
        std::string c = candidat;
        if (c.size() != nom.size()) continue;
        bool egal = true;
        for (std::size_t k = 0; k < c.size() && egal; ++k)
            if (std::tolower((unsigned char)c[k]) != std::tolower((unsigned char)nom[k]))
                egal = false;
        if (egal) return c;
    }
    return nom;
}

FONCTION(fnOdeget) {
    INUTILISE
    exigerArguments(args, 2, 3, "odeget");
    std::string nom = canoniserOptionEDO(args[1].versTexte());
    if (args[0].estStructure() && args[0].aChamp(nom)) {
        Valeur v = args[0].champ(nom);
        if (!v.estVide()) return {v};
    }
    if (args.size() > 2) return {args[2]};
    return {Valeur::vide()};
}

FONCTION(fnOdeset) {
    INUTILISE
    Valeur o = Valeur::structureVide();
    std::size_t debut = 0;
    // odeset(anciennes, 'Nom', valeur, ...) part des anciennes options.
    if (!args.empty() && args[0].estStructure()) {
        o = args[0];
        debut = 1;
    }
    if (args.size() == debut && nargout == 0) {
        for (const char* nom : nomsOptionsEDO()) it.sortie() << nom << "\n";
        return {};
    }
    for (std::size_t k = debut; k + 1 < args.size(); k += 2)
        o.poserChamp(canoniserOptionEDO(args[k].versTexte()), args[k + 1]);
    return {o};
}

// Les noms d'OPTIMSET, reconnus sans égard à la casse et par leur début.
std::string canoniserOptionOptim(const std::string& nom) {
    static const std::vector<const char*> noms = {
        "Display", "MaxFunEvals", "MaxIter", "TolFun", "TolX", "FunValCheck", "OutputFcn",
        "PlotFcns", "TolCon", "TypicalX", "Algorithm", "GradObj", "GradConstr", "Hessian",
        "Jacobian", "LargeScale", "DerivativeCheck", "Diagnostics", "DiffMaxChange",
        "DiffMinChange", "FinDiffType", "UseParallel", "ObjectiveLimit"};
    auto commence = [&](const char* candidat, bool entier) {
        const std::string c = candidat;
        if (c.size() < nom.size() || (entier && c.size() != nom.size())) return false;
        for (std::size_t k = 0; k < nom.size(); ++k)
            if (std::tolower((unsigned char)c[k]) != std::tolower((unsigned char)nom[k]))
                return false;
        return true;
    };
    for (const char* c : noms)
        if (commence(c, true)) return c;
    std::string trouve;
    if (nom.size() > 2)
        for (const char* c : noms)
            if (commence(c, false)) {
                if (!trouve.empty()) return nom;
                trouve = c;
            }
    return trouve.empty() ? nom : trouve;
}

FONCTION(fnOptimset) {
    INUTILISE
    Valeur o = Valeur::structureVide();
    std::size_t debut = 0;
    if (args.size() == 1 && (args[0].estTexte() || args[0].estChaine() ||
                             args[0].classe == Classe::Fonction)) {
        // « optimset(optimfun) » : les réglages de cette fonction, donnée par
        // son nom ou par sa poignée, à leur défaut
        const std::string f = args[0].classe == Classe::Fonction
                                  ? (args[0].fn ? args[0].fn->nom : "")
                                  : args[0].versTexte();
        o.poserChamp("Display", Valeur::texte("notify"));
        if (f == "fzero") {
            o.poserChamp("TolX", Valeur::scalaire(2.220446049250313e-16));
        } else if (f == "fminbnd") {
            o.poserChamp("MaxFunEvals", Valeur::scalaire(500));
            o.poserChamp("MaxIter", Valeur::scalaire(500));
            o.poserChamp("TolX", Valeur::scalaire(1e-4));
        } else if (f == "fminsearch") {
            o.poserChamp("MaxFunEvals", Valeur::texte("200*numberofvariables"));
            o.poserChamp("MaxIter", Valeur::texte("200*numberofvariables"));
            o.poserChamp("TolFun", Valeur::scalaire(1e-4));
            o.poserChamp("TolX", Valeur::scalaire(1e-4));
        }
        return {o};
    }
    // « optimset(oldopts, 'Nom', valeur) » et « optimset(oldopts, newopts) »
    if (!args.empty() && args[0].estStructure()) {
        o = args[0];
        debut = 1;
        if (args.size() > 1 && args[1].estStructure()) {
            for (const auto& nom : args[1].champs())
                if (!args[1].champ(nom).estVide()) o.poserChamp(nom, args[1].champ(nom));
            debut = 2;
        }
    }
    if ((args.size() - debut) % 2 != 0)
        erreur("MATLAB:optimset:ArgNameValueMismatch",
               "Arguments must occur in name-value pairs.");
    for (std::size_t k = debut; k + 1 < args.size(); k += 2)
        o.poserChamp(canoniserOptionOptim(args[k].versTexte()), args[k + 1]);
    return {o};
}

FONCTION(fnOptimget) {
    INUTILISE
    exigerArguments(args, 2, 3, "optimget");
    const std::string nom = canoniserOptionOptim(args[1].versTexte());
    if (args[0].estStructure() && args[0].aChamp(nom) && !args[0].champ(nom).estVide())
        return {args[0].champ(nom)};
    return {args.size() > 2 ? args[2] : Valeur::vide()};
}

FONCTION(fnLsqnonneg) {
    INUTILISE
    exigerArguments(args, 2, 3, "lsqnonneg");
    exigerNumerique(args[0], "lsqnonneg");
    // Algorithme de Lawson-Hanson, version simple.
    const Valeur& A = args[0];
    const Valeur& b = args[1];
    int n = A.ncolonnes();
    Valeur x = Valeur::matrice(n, 1);
    for (int iteration = 0; iteration < 100; ++iteration) {
        Valeur residu = operationBinaire("-", b, produitMatrice(A, x));
        Valeur gradient = produitMatrice(transposer(A, true), residu);
        int meilleur = -1;
        double valeur = 1e-12;
        for (int k = 0; k < n; ++k)
            if (x.re[(std::size_t)k] == 0 && gradient.re[(std::size_t)k] > valeur) {
                valeur = gradient.re[(std::size_t)k];
                meilleur = k;
            }
        if (meilleur < 0) break;
        x.re[(std::size_t)meilleur] = 1e-8;
        Valeur solution = divisionGauche(A, b);
        for (int k = 0; k < n; ++k)
            x.re[(std::size_t)k] = std::max(0.0, solution.re[(std::size_t)k]);
    }
    // MATLAB rend aussi la norme du residu, le residu lui-meme et un
    // drapeau : un appel qui les demande ne doit pas echouer faute de
    // sorties.
    if (nargout >= 2) {
        Valeur residu = operationBinaire("-", b, produitMatrice(A, x));
        double carre = 0;
        for (double v : residu.re) carre += v * v;
        std::vector<Valeur> sorties = {x, Valeur::scalaire(carre), residu,
                                       Valeur::scalaire(1.0)};
        sorties.resize((std::size_t)std::max(nargout, 1));
        return sorties;
    }
    return {x};
}

}  // namespace

void enregistrerOptimisation(Interpreteur& it) {
    it.enregistrer("fzero", fnFzero, "optimisation", "fzero  Zero d'une fonction scalaire.");
    it.enregistrer("fminbnd", fnFminbnd, "optimisation", "fminbnd  Minimum sur un intervalle.");
    it.enregistrer("fminsearch", fnFminsearch, "optimisation",
                   "fminsearch  Minimisation sans derivees (Nelder-Mead).");
    it.enregistrer("fsolve", fnFsolve, "optimisation", "fsolve  Systeme d'equations non lineaires.");
    it.enregistrer("integral", fnIntegral, "optimisation", "integral  Quadrature adaptative.");
    it.enregistrer("quad", fnQuad, "optimisation", "quad  Quadrature de Simpson adaptative.");
    it.enregistrer("quadgk", fnQuadgk, "optimisation", "quadgk  Quadrature adaptative.");
    it.enregistrer("integral2", fnIntegral2, "optimisation", "integral2  Integrale double.");
    it.enregistrer("integral3", fnIntegral3, "optimisation",
                   "integral3  Integrale triple sur un pave.");
    it.enregistrer("quad2d", fnQuad2d, "optimisation",
                   "quad2d  Integrale double, nom historique d'integral2.");
    it.enregistrer("ode45", fnOde45, "optimisation", "ode45  Runge-Kutta Dormand-Prince 4(5).");
    it.enregistrer("ode23", fnOde23, "optimisation", "ode23  Runge-Kutta d'ordre 2(3).");
    it.enregistrer("ode113", fnOde45, "optimisation", "ode113  Solveur a pas variable.");
    it.enregistrer("odeset", fnOdeset, "optimisation", "odeset  Options des solveurs d'EDO.");
    it.enregistrer("ode15s", fnOde15s, "optimisation",
                   "ode15s  Solveur raide, BDF a pas et ordre variables.");
    it.enregistrer("ode23s", fnOde23s, "optimisation",
                   "ode23s  Solveur raide, Rosenbrock modifie (2,3).");
    it.enregistrer("ode23t", fnOde23t, "optimisation",
                   "ode23t  Solveur peu raide, regle des trapezes.");
    it.enregistrer("ode23tb", fnOde23tb, "optimisation",
                   "ode23tb  Solveur raide, trapeze puis BDF2.");
    it.enregistrer("odeget", fnOdeget, "optimisation", "odeget  Lit une option d'EDO.");
    it.enregistrer("deval", fnDeval, "optimisation", "deval  Evalue une solution d'EDO.");
    it.enregistrer("optimset", fnOptimset, "optimisation", "optimset  Options d'optimisation.");
    it.enregistrer("optimget", fnOptimget, "optimisation", "optimget  Lit une option.");
    it.enregistrer("lsqnonneg", suitSimple<fnLsqnonneg, 2, 24>, "optimisation",
                   "lsqnonneg  Moindres carres a coefficients positifs.");
}

}  // namespace matlibre
