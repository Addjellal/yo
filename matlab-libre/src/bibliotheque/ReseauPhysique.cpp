// ReseauPhysique.cpp — un réseau de Simscape qui porte des éléments non
// linéaires.
//
// matlibre_sl_physique.m met un réseau en équations. Tout ce qui y est
// linéaire devient une représentation d'état ; chaque élément non linéaire
// — diode, interrupteur, transistor, butée, frottement — y laisse une
// conductance fixe G et un courant h en parallèle, et l'on mesure ce qui le
// commande :
//
//     x' = A x + B u + E h        l'état
//     y  = C x + D u + F h        les capteurs
//     v  = Cv x + Dv u + Fv h     les tensions (vitesses, positions) des éléments
//     h  = f(v, u) - G v          leurs lois
//
// Les deux dernières lignes sont l'équation algébrique du réseau : la
// méthode de Newton la résout pour v, à chaque évaluation. La conductance G
// ne change pas la solution ; elle garde un chemin à travers un élément
// ouvert, faute de quoi un pont de diodes couperait sa source du reste.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

using Vecteur = std::vector<double>;

// Une matrice rangée par colonnes dans le segment du bloc.
struct Matrice {
    const double* p = nullptr;
    std::size_t l = 0, c = 0;
    double operator()(std::size_t i, std::size_t j) const { return p[i + j * l]; }
    // y += M z
    void ajouter(const double* z, double* y) const {
        for (std::size_t j = 0; j < c; ++j)
            if (z[j] != 0)
                for (std::size_t i = 0; i < l; ++i) y[i] += p[i + j * l] * z[j];
    }
};

// --- les lois ----------------------------------------------------------------
//
// Chacune rend ses courants (ses efforts) f et leurs dérivées df, rangées
// par colonnes, en fonction des grandeurs v qui la commandent. Le dernier
// paramètre est toujours G, la conductance que la représentation d'état
// compte déjà. Les formules sont celles des pages de référence de Simscape ;
// ce qu'une page ne dit pas est signalé ici et dans hors-fonctions.md.

enum CodeLoi { kDiode = 1, kInterrupteur, kButee, kFrottement, kMosfet, kNpn, kConstante };

struct Loi {
    int code = 0;
    std::size_t h = 0, v = 0, commande = 0;
    const double* p = nullptr;
};
struct Taille {
    std::size_t h, v, parametres;
};
Taille tailleLoi(int code) {
    switch (code) {
        case kDiode: return {1, 1, 4};         // Vf, Ron, Goff, G
        case kInterrupteur: return {1, 1, 4};  // R fermé, G ouvert, seuil, G
        case kButee: return {1, 2, 9};         // gp, gn, Kp, Kn, Dp, Dn, modèle, transition, G
        case kFrottement: return {1, 1, 5};    // Fbrk, FC, f, vbrk, G
        case kMosfet: return {1, 2, 5};        // K, Vth, lambda, GMIN, G
        case kNpn: return {2, 2, 6};           // IS, BF, BR, 1/VA, kT/q, G
        case kConstante: return {1, 0, 1};     // la valeur : le terme fixe d'une tangente
        default: return {0, 0, (std::size_t)-1};
    }
}

// Le contact d'une butée, enfoncée de e à la vitesse w : raideur et
// amortissement. Modèle 1, à travers une région de transition ; 2, entiers dès
// la butée, amortis au retour ; 3, sans amortissement au retour.
//
// La page de la butée donne les équations des modèles 2 et 3. Du premier elle
// dit que l'effort monte « smoothly » à travers la région, que tout y est au
// bout de la région, et que l'amortissement ne dépasse jamais la raideur au
// retour ; elle n'écrit pas la courbe : c'est ici 3 z^2 - 2 z^3.
double contact(double e, double w, double K, double D, int modele, double region, double& de,
               double& dw) {
    de = dw = 0;
    if (!(e >= 0)) return 0;
    double part = 1, dpart = 0;
    if (modele == 1 && e < region) {
        const double z = e / region;
        part = z * z * (3 - 2 * z);
        dpart = 6 * z * (1 - z) / region;
    }
    if (modele == 3 && w < 0) D = 0;
    const double effort = part * (K * e + D * w);
    if (modele == 1 && effort < 0) return 0;
    de = part * K + dpart * (K * e + D * w);
    dw = part * D;
    return effort;
}

// L'exponentielle d'une jonction, prolongée par des droites au-delà de 40 et en
// deçà de -39, comme le dit la page du transistor NPN.
double jonction(double x, double& d) {
    if (x > 40) {
        d = std::exp(40.0);
        return (x - 39) * d;
    }
    if (x < -39) {
        d = std::exp(-39.0);
        return (x + 40) * d;
    }
    return d = std::exp(x);
}

// Le canal d'un MOSFET pour une tension drain-source positive ou nulle.
double canal(double vgs, double vds, const double* p, double& dg, double& dd) {
    const double K = p[0], lambda = p[2], v = vgs - p[1], m = 1 + lambda * vds;
    dg = dd = 0;
    if (!(v > 0)) return 0;
    if (vds < v) {
        const double i = K * (v * vds - vds * vds / 2);
        dg = K * vds * m;
        dd = K * (v - vds) * m + i * lambda;
        return i * m;
    }
    dg = K * v * m;
    dd = K / 2 * v * v * lambda;
    return K / 2 * v * v * m;
}

void appliquerLoi(const Loi& loi, const double* v, double commande, double* f, double* df) {
    const double* p = loi.p;
    switch (loi.code) {
        case kDiode: {
            const double Vf = p[0], Ron = p[1], Goff = p[2], G = p[3];
            if (v[0] >= Vf) {
                f[0] = (v[0] - Vf * (1 - Ron * Goff)) / Ron - G * v[0];
                df[0] = 1 / Ron - G;
            } else {
                f[0] = (Goff - G) * v[0];
                df[0] = Goff - G;
            }
            return;
        }
        case kInterrupteur: {
            // fermé quand la commande dépasse strictement le seuil
            df[0] = (commande > p[2] ? 1 / p[0] : p[1]) - p[3];
            f[0] = df[0] * v[0];
            return;
        }
        case kButee: {
            const double w = v[0], x = v[1];
            const int modele = (int)p[6];
            double eHaut, eBas, dHaut, dBas;
            const double haut = contact(x - p[0], w, p[2], p[4], modele, p[7], eHaut, dHaut);
            const double bas = contact(p[1] - x, -w, p[3], p[5], modele, p[7], eBas, dBas);
            f[0] = haut - bas - p[8] * w;
            df[0] = dHaut + dBas - p[8];
            df[1] = eHaut + eBas;
            return;
        }
        case kFrottement: {
            const double vSt = p[3] * std::sqrt(2.0), vCoul = p[3] / 10;
            const double z = v[0] / vSt, a = std::sqrt(2 * std::exp(1.0)) * (p[0] - p[1]);
            const double e = std::exp(-z * z), th = std::tanh(v[0] / vCoul);
            f[0] = a * e * z + p[1] * th + (p[2] - p[4]) * v[0];
            df[0] = a * e * (1 - 2 * z * z) / vSt + p[1] * (1 - th * th) / vCoul + p[2] - p[4];
            return;
        }
        case kMosfet: {
            // La page écrit le courant pour une tension drain-source positive.
            // En dessous, le canal, symétrique, échange son drain et sa source.
            double dg, dd;
            if (v[1] >= 0) {
                f[0] = canal(v[0], v[1], p, dg, dd);
                df[0] = dg;
                df[1] = dd;
            } else {
                f[0] = -canal(v[0] - v[1], -v[1], p, dg, dd);
                df[0] = -dg;
                df[1] = dg + dd;
            }
            f[0] += (p[3] - p[4]) * v[1];
            df[1] += p[3] - p[4];
            return;
        }
        case kNpn: {
            // courant de la base à l'émetteur : IB + IC ; de la base au
            // collecteur : -IC
            const double IS = p[0], iBF = 1 / p[1], iBR = 1 / p[2], iVA = p[3], VT = p[4];
            double dE, dC;
            const double eE = jonction(v[0] / VT, dE), eC = jonction(v[1] / VT, dC);
            dE /= VT;
            dC /= VT;
            const double m = 1 - v[1] * iVA;
            const double IC = IS * ((eE - eC) * m - iBR * (eC - 1));
            const double IB = IS * (iBF * (eE - 1) + iBR * (eC - 1));
            const double dICe = IS * dE * m;
            const double dICc = IS * (-dC * m - (eE - eC) * iVA - iBR * dC);
            f[0] = IB + IC - p[5] * v[0];
            f[1] = -IC - p[5] * v[1];
            df[0] = IS * iBF * dE + dICe - p[5];
            df[1] = -dICe;
            df[2] = IS * iBR * dC + dICc;
            df[3] = -dICc - p[5];
            return;
        }
        case kConstante: f[0] = p[0]; return;
    }
}

// Où une loi casse : la tension de seuil d'une diode, la commande d'un
// interrupteur, les bornes d'une butée sans transition. Les autres lois sont
// lisses.
void seuilsLoi(const Loi& loi, const double* v, double commande, std::vector<double>& g) {
    const double* p = loi.p;
    if (loi.code == kDiode) {
        g.push_back(v[0] - p[0]);
    } else if (loi.code == kInterrupteur) {
        g.push_back(commande - p[2]);
    } else if (loi.code == kButee && p[6] != 1) {
        g.push_back(v[1] - p[0]);
        g.push_back(v[1] - p[1]);
    }
}

// Le réseau que décrit un segment de paramètres :
//   [nx; ny; nu; nh; nv; nombre de lois;
//    A; B; E; C; D; F; Cv; Dv; Fv;
//    puis, pour chaque loi : code; premier h; premier v; rang de sa commande
//    dans u (0 : aucune); nombre de paramètres; paramètres]
class Reseau {
public:
    Reseau(const Valeur& P, double rang) {
        const double* d = P.re.data();
        const std::size_t total = P.re.size();
        std::size_t ici = rang >= 1 ? (std::size_t)rang - 1 : total;
        auto entier = [&]() -> std::size_t {
            if (ici >= total || !(d[ici] >= 0 && d[ici] < 1e9)) faux();
            return (std::size_t)d[ici++];
        };
        nx = entier();
        ny = entier();
        nu = entier();
        nh = entier();
        nv = entier();
        const std::size_t nombre = entier();
        auto matrice = [&](std::size_t l, std::size_t c) {
            if (l * c > total - ici) faux();
            Matrice m{d + ici, l, c};
            ici += l * c;
            return m;
        };
        A = matrice(nx, nx);
        B = matrice(nx, nu);
        E = matrice(nx, nh);
        C = matrice(ny, nx);
        D = matrice(ny, nu);
        F = matrice(ny, nh);
        Cv = matrice(nv, nx);
        Dv = matrice(nv, nu);
        Fv = matrice(nv, nh);
        for (std::size_t k = 0; k < nombre; ++k) {
            Loi loi;
            loi.code = (int)entier();
            loi.h = entier() - 1;
            loi.v = entier() - 1;
            loi.commande = entier();
            const std::size_t n = entier();
            if (n > total - ici) faux();
            loi.p = d + ici;
            ici += n;
            const Taille t = tailleLoi(loi.code);
            if (n != t.parametres || loi.h + t.h > nh || loi.v + t.v > nv || loi.commande > nu)
                faux();
            lois.push_back(loi);
        }
    }

    // Les tensions et les courants des éléments, pour l'état x et l'entrée u.
    void resoudre(const double* x, const double* u) {
        Vecteur v0(nv, 0.0);
        Cv.ajouter(x, v0.data());
        Dv.ajouter(u, v0.data());
        u_ = u;
        // un étage d'essai du solveur peut partir à l'infini : le réseau rend
        // alors NaN, et le solveur réduit son pas
        for (double e : v0)
            if (!std::isfinite(e)) {
                v.assign(nv, std::numeric_limits<double>::quiet_NaN());
                h.assign(nh, std::numeric_limits<double>::quiet_NaN());
                return;
            }
        Vecteur essai = v0;
        // Newton depuis les tensions sans courant ; s'il se perd, on monte
        // les sources peu à peu, chaque solution donnant le départ de la
        // suivante.
        if (newton(v0, essai)) {
            v = essai;
            courants(v, h, nullptr);
            return;
        }
        essai.assign(nv, 0.0);
        Vecteur r0;
        residu(essai, v0, r0);
        double fait = 0, pas = 0.125;
        while (fait < 1) {
            const double vise = std::min(1.0, fait + pas);
            Vecteur cible(nv), suivant = essai;
            for (std::size_t i = 0; i < nv; ++i) cible[i] = v0[i] + (1 - vise) * r0[i];
            if (newton(cible, suivant)) {
                essai = suivant;
                fait = vise;
                pas *= 2;
            } else {
                pas /= 4;
                if (pas < 1e-9)
                    erreur("Simscape:Network:NonlinearSolver",
                           "The nonlinear equations of the physical network could not be "
                           "solved: Newton's method does not converge.");
            }
        }
        v = essai;
        courants(v, h, nullptr);
    }

    std::size_t nx = 0, ny = 0, nu = 0, nh = 0, nv = 0;
    Matrice A, B, E, C, D, F, Cv, Dv, Fv;
    std::vector<Loi> lois;
    Vecteur v, h;

    // Le réseau linéarisé autour de x et de u, sous la forme d'un autre
    // segment : ses matrices, et le terme fixe qui le fait passer par ce point.
    Vecteur tangente(const double* x, const double* u) const {
        Vecteur i, H;
        courants(v, i, &H);
        // dv = (I - Fv H)^-1 [Cv Dv], dh = H dv
        const std::size_t n = nx + nu;
        Vecteur J = jacobienne(H), dh(nh * n, 0.0), dv(nv);
        for (std::size_t c = 0; c < n; ++c) {
            for (std::size_t a = 0; a < nv; ++a) dv[a] = c < nx ? Cv(a, c) : Dv(a, c - nx);
            if (nv > 0 && !resoudreLineaire(J, dv))
                dv.assign(nv, std::numeric_limits<double>::quiet_NaN());
            Matrice{H.data(), nh, nv}.ajouter(dv.data(), dh.data() + c * nh);
        }
        Vecteur s = {(double)nx, (double)ny, (double)nu, 1, 0, 1};
        etage(s, A, B, E, dh, x, u);
        etage(s, C, D, F, dh, x, u);
        for (double e : {(double)kConstante, 1.0, 1.0, 0.0, 1.0, 1.0}) s.push_back(e);
        return s;
    }

    // Ce que surveille la détection des passages par zéro.
    Vecteur passages() const {
        Vecteur g;
        for (const Loi& loi : lois)
            seuilsLoi(loi, v.data() + loi.v, commande(loi), g);
        return g;
    }

private:
    const double* u_ = nullptr;

    [[noreturn]] static void faux() {
        erreur("Simulink:natif:Tables", "matlibre_sl_reseau: the network tables are not valid.");
    }
    double commande(const Loi& loi) const { return loi.commande ? u_[loi.commande - 1] : 0.0; }

    // h = f(v) - G v, et sa dérivée par rapport à v (nh x nv, par colonnes).
    void courants(const Vecteur& tensions, Vecteur& i, Vecteur* derivee) const {
        i.assign(nh, 0.0);
        if (derivee) derivee->assign(nh * nv, 0.0);
        for (const Loi& loi : lois) {
            const Taille t = tailleLoi(loi.code);
            double f[2] = {0, 0}, df[4] = {0, 0, 0, 0};
            appliquerLoi(loi, tensions.data() + loi.v, commande(loi), f, df);
            for (std::size_t a = 0; a < t.h; ++a) {
                i[loi.h + a] = f[a];
                if (derivee)
                    for (std::size_t b = 0; b < t.v; ++b)
                        (*derivee)[loi.h + a + (loi.v + b) * nh] = df[a + b * t.h];
            }
        }
    }

    // I - Fv dh/dv
    Vecteur jacobienne(const Vecteur& derivee) const {
        Vecteur J(nv * nv);
        for (std::size_t b = 0; b < nv; ++b)
            for (std::size_t a = 0; a < nv; ++a) {
                double s = a == b ? 1.0 : 0.0;
                for (std::size_t j = 0; j < nh; ++j) s -= Fv(a, j) * derivee[j + b * nh];
                J[a + b * nv] = s;
            }
        return J;
    }

    // [X + Z dh/dx, Y + Z dh/du, reste] : X x + Y u + Z h, linéarisé.
    void etage(Vecteur& s, const Matrice& X, const Matrice& Y, const Matrice& Z,
               const Vecteur& dh, const double* x, const double* u) const {
        const std::size_t l = X.l;
        Vecteur reste(l, 0.0);
        Z.ajouter(h.data(), reste.data());
        for (std::size_t c = 0; c < nx + nu; ++c) {
            Vecteur ajout(l, 0.0);
            Z.ajouter(dh.data() + c * nh, ajout.data());
            const double z = c < nx ? x[c] : u[c - nx];
            for (std::size_t a = 0; a < l; ++a) {
                reste[a] -= ajout[a] * z;
                s.push_back((c < nx ? X(a, c) : Y(a, c - nx)) + ajout[a]);
            }
        }
        s.insert(s.end(), reste.begin(), reste.end());
    }

    // R = v - v0 - Fv h(v) ; rend aussi, par composante, la taille des termes
    // qui s'y retranchent, ceux d'une loi compris — au seuil d'une diode, son
    // courant est la différence de deux ampères : l'arrondi ne permet pas de
    // faire mieux.
    Vecteur residu(const Vecteur& tensions, const Vecteur& v0, Vecteur& r,
                   Vecteur* derivee = nullptr) const {
        Vecteur i, H, termes(nh, 0.0);
        courants(tensions, i, &H);
        for (std::size_t b = 0; b < nv; ++b)
            for (std::size_t j = 0; j < nh; ++j)
                termes[j] += std::fabs(H[j + b * nh] * tensions[b]);
        r.resize(nv);
        Vecteur taille(nv);
        for (std::size_t a = 0; a < nv; ++a) {
            double somme = 0, grand = std::fabs(tensions[a]) + std::fabs(v0[a]);
            for (std::size_t j = 0; j < nh; ++j) {
                const double terme = Fv(a, j) * i[j];
                somme += terme;
                grand += std::fabs(terme) + std::fabs(Fv(a, j)) * termes[j];
            }
            r[a] = tensions[a] - v0[a] - somme;
            taille[a] = grand;
        }
        if (derivee) derivee->swap(H);
        return taille;
    }

    static double norme(const Vecteur& r) {
        double s = 0;
        for (double e : r) s = std::max(s, std::isnan(e) ? HUGE_VAL : std::fabs(e));
        return s;
    }

    // Le pas entier d'abord : des lois faites de droites tombent juste en
    // quelques tours, même au seuil d'une diode, où un pas raccourci
    // piétinerait. S'il tourne en rond, le pas amorti.
    bool newton(const Vecteur& v0, Vecteur& tensions) const {
        Vecteur essai = tensions;
        if (iterer(v0, essai, false)) {
            tensions.swap(essai);
            return true;
        }
        return iterer(v0, tensions, true);
    }

    bool iterer(const Vecteur& v0, Vecteur& tensions, bool amorti) const {
        constexpr double eps = std::numeric_limits<double>::epsilon();
        Vecteur r, derivee, pas(nv), essai(nv), rEssai;
        Vecteur taille = residu(tensions, v0, r, &derivee);
        for (int tour = 0; tour < (amorti ? 200 : 50); ++tour) {
            bool fini = true;
            for (std::size_t a = 0; a < nv; ++a)
                if (!(std::fabs(r[a]) <= 4 * eps * taille[a])) fini = false;
            if (fini) return true;
            for (std::size_t a = 0; a < nv; ++a) pas[a] = -r[a];
            if (!resoudreLineaire(jacobienne(derivee), pas)) return false;
            bool minuscule = true;
            for (std::size_t a = 0; a < nv; ++a)
                if (!(std::fabs(pas[a]) <= 1e-13 * std::fabs(tensions[a]))) minuscule = false;
            const double avant = norme(r);
            double t = 1;
            bool mieux = false;
            for (int coupe = 0; coupe < 30; ++coupe, t /= 2) {
                for (std::size_t a = 0; a < nv; ++a) essai[a] = tensions[a] + t * pas[a];
                Vecteur tailleEssai = residu(essai, v0, rEssai, &derivee);
                if (norme(rEssai) < avant || (!amorti && !minuscule)) {
                    taille.swap(tailleEssai);
                    mieux = true;
                    break;
                }
            }
            if (!mieux) {
                // plus rien à gagner : l'arrondi, si le pas ou l'écart l'est
                residu(tensions, v0, r, &derivee);
                return minuscule || petitEcart(r, taille);
            }
            tensions.swap(essai);
            r.swap(rEssai);
            if (minuscule) return true;
        }
        return petitEcart(r, taille);
    }

    static bool petitEcart(const Vecteur& r, const Vecteur& taille) {
        for (std::size_t a = 0; a < r.size(); ++a)
            if (!(std::fabs(r[a]) <= 1e-12 * taille[a])) return false;
        return true;
    }

    // Élimination de Gauss à pivot partiel, sur les lignes mises à l'échelle.
    bool resoudreLineaire(Vecteur J, Vecteur& b) const {
        const std::size_t n = nv;
        for (std::size_t i = 0; i < n; ++i) {
            double grand = 0;
            for (std::size_t j = 0; j < n; ++j) grand = std::max(grand, std::fabs(J[i + j * n]));
            if (!(grand > 0) || !std::isfinite(grand)) return false;
            for (std::size_t j = 0; j < n; ++j) J[i + j * n] /= grand;
            b[i] /= grand;
        }
        for (std::size_t k = 0; k < n; ++k) {
            std::size_t p = k;
            for (std::size_t i = k + 1; i < n; ++i)
                if (std::fabs(J[i + k * n]) > std::fabs(J[p + k * n])) p = i;
            if (J[p + k * n] == 0) return false;
            if (p != k) {
                for (std::size_t j = k; j < n; ++j) std::swap(J[k + j * n], J[p + j * n]);
                std::swap(b[k], b[p]);
            }
            for (std::size_t i = k + 1; i < n; ++i) {
                const double f = J[i + k * n] / J[k + k * n];
                if (f == 0) continue;
                for (std::size_t j = k + 1; j < n; ++j) J[i + j * n] -= f * J[k + j * n];
                b[i] -= f * b[k];
            }
        }
        for (std::size_t k = n; k-- > 0;) {
            for (std::size_t j = k + 1; j < n; ++j) b[k] -= J[k + j * n] * b[j];
            b[k] /= J[k + k * n];
            if (!std::isfinite(b[k])) return false;
        }
        return true;
    }
};

// [y, dx, g] = matlibre_sl_reseau(P, p, x, u) : les sorties, les dérivées de
// l'état, et ce que surveille la détection des passages par zéro.
// segment = matlibre_sl_reseau(P, p, x, u, 'tangente') : le réseau linéarisé
// autour de ce point, que les solveurs implicites dérivent. Un décalage fini
// de l'état ferait basculer une diode bloquée, dont le courant tient en
// quelques nanoampères.
std::vector<Valeur> fnReseau(Interpreteur& it, Arguments args, int nargout) {
    (void)it;
    exigerArguments(args, 4, 5, "matlibre_sl_reseau");
    Reseau reseau(args[0], args[1].scal());
    Vecteur x = args[2].re, u = args[3].re;
    if (u.size() == 1 && reseau.nu > 1) u.assign(reseau.nu, u[0]);
    if (x.size() != reseau.nx || u.size() != reseau.nu)
        erreur("Simulink:natif:Tables", "matlibre_sl_reseau: the network tables are not valid.");
    reseau.resoudre(x.data(), u.data());
    std::vector<Valeur> sorties;
    if (args.size() > 4) {
        sorties.push_back(Valeur::colonne(reseau.tangente(x.data(), u.data())));
        return sorties;
    }
    Vecteur y(reseau.ny, 0.0);
    reseau.C.ajouter(x.data(), y.data());
    reseau.D.ajouter(u.data(), y.data());
    reseau.F.ajouter(reseau.h.data(), y.data());
    sorties.push_back(Valeur::colonne(y));
    if (nargout > 1) {
        Vecteur dx(reseau.nx, 0.0);
        reseau.A.ajouter(x.data(), dx.data());
        reseau.B.ajouter(u.data(), dx.data());
        reseau.E.ajouter(reseau.h.data(), dx.data());
        sorties.push_back(Valeur::colonne(dx));
    }
    if (nargout > 2) sorties.push_back(Valeur::colonne(reseau.passages()));
    return sorties;
}

}  // namespace

void enregistrerReseauPhysique(Interpreteur& it) {
    it.enregistrer("matlibre_sl_reseau", fnReseau, "math",
                   "matlibre_sl_reseau  Un reseau physique non lineaire.");
}

}  // namespace matlibre
