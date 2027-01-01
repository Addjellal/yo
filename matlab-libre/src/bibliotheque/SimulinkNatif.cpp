// SimulinkNatif.cpp — la passe de calcul d'un schéma-bloc, en C++.
//
// Le simulateur de Simulink est écrit en langage MATLAB
// (toolbox/simulink/matlibre_sl_executer.m) : à chaque étage du solveur, il
// calcule les blocs un à un. Les blocs arithmétiques — le plus grand nombre
// — se calculent ici, par les mêmes formules, dans le même ordre et donc au
// même bit près. Un bloc qui n'est pas d'ici, ou dont le cas demande un
// message, arrête la passe à son rang : le simulateur le calcule lui-même,
// puis rend la main.
//
// La règle à tenir en touchant ce fichier : une formule se recopie, elle ne
// se simplifie pas. « u + 0.0 » n'est pas « u » (−0 devient +0), et
// max(NaN, x) vaut x. tests/scripts/test_simulink_natif.m compare les deux
// calculs bit à bit.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "SimulinkNatif.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)

using namespace simulink;

// Une entrée ou un paramètre : un scalaire vaut pour toute la largeur.
struct Operande {
    const double* p = nullptr;
    std::size_t n = 0;
    double operator[](std::size_t i) const { return n == 1 ? p[0] : p[i]; }
};

double arrondir(double x) { return x < 0 ? -std::floor(-x + 0.5) : std::floor(x + 0.5); }
double tronquer(double x) { return x < 0 ? std::ceil(x) : std::floor(x); }
double reste(double x, double y) {
    if (y == 0) return std::nan("");
    const double r = std::fmod(x, y);
    return r == 0 ? 0.0 : r;
}
double comparer(int operateur, double a, double b) {
    switch (operateur) {
        case 1: return a == b;
        case 2: return a != b;
        case 3: return a < b;
        case 4: return a <= b;
        case 5: return a >= b;
        default: return a > b;
    }
}
bool estInstant(double t, double periode, double decalage) {
    if (!(periode > 0) || !std::isfinite(periode)) return true;
    const double rang = arrondir((t - decalage) / periode);
    return rang >= 0 &&
           std::fabs(t - decalage - rang * periode) <= 1e-10 * plusGrand(1, std::fabs(t));
}

class Moteur final : public Passe {
public:
    Moteur(Interpreteur& it, const Valeur& tables, const Valeur& parametres)
        : it_(it) {
        P_ = parametres.re.data();
        nP_ = parametres.re.size();
        // la longueur de chaque table, puis les tables bout à bout
        const std::size_t total = tables.re.size();
        std::size_t debut = (std::size_t)kNombre;
        for (int k = 0; k < kNombre && debut <= total; ++k) {
            const double n = tables.re[(std::size_t)k];
            t_[k] = tables.re.data() + debut;
            n_[k] = n >= 0 && n <= (double)(total - debut) ? (std::size_t)n : total + 1;
            debut += n_[k];
        }
        // une ligne par bloc, sauf celles des ports, des types et des listes
        bool justes = debut == total && n_[kDivers] >= 3 && n_[kEB] == n_[kEA] &&
                      n_[kPoB] == n_[kPoA];
        for (int k = kSub; k <= kRevient && justes; ++k)
            if (k != kEA && k != kEB && k != kPoA && k != kPoB && k != kType &&
                k != kFixes && k != kDivers)
                justes = n_[k] == n_[kCode];
        if (!justes)
            erreur("Simulink:natif:Tables", "matlibre_sl_natif: the run tables are not valid.");
        h_ = t_[kDivers][0];
        tDebut_ = t_[kDivers][1];
        fixe_ = t_[kDivers][2] != 0;
    }

    // Calcule les blocs de LISTE à partir du rang ICI ; rend le rang du
    // premier qui n'est pas d'ici, ou un de plus que la liste.
    std::size_t passe(const Valeur& liste, std::size_t ici, Valeur& V, Valeur& Z,
                      const Valeur& x, double t, bool majeur, const Valeur& touche) override {
        if (!brancher(V, Z, x)) return ici;
        aEcrire_ = &Z;
        bool detache = false;
        t_t = t;
        majeur_ = majeur;
        for (; ici <= liste.re.size(); ++ici) {
            const double rang = liste.re[ici - 1];
            if (rang < 0) {
                if (!resoudreBoucle((std::size_t)-rang, V, Z, x, t, majeur, touche)) return ici;
                v_ = V.re.data();
                detache = true;
                continue;
            }
            if (rang < 1 || rang > (double)n_[kCode]) return ici;
            const std::size_t k = (std::size_t)rang - 1;
            const int mode = entier(kMode, k);
            if (mode != 0) {
                if (!majeur) continue;
                if (mode == 2) {
                    const std::size_t g = (std::size_t)entier(kGrp, k);
                    if (g < 1 || g > touche.re.size()) return ici;
                    if (touche.re[g - 1] == 0) continue;
                }
            }
            if (t_[kOk][k] == 0) return ici;
            if (!detache) {
                v_ = V.re.data();
                detache = true;
            }
            if (!calculer(k)) return ici;
        }
        return ici;
    }

    // Les dérivées des états continus. SATURES est vide, ou dit quels états
    // sont tenus à leur borne.
    std::size_t derivees(std::size_t ici, Valeur& dx, const Valeur& V, const Valeur& x,
                         const Valeur& satures) override {
        Valeur Z;
        if (!brancher(V, Z, x) || dx.re.size() != nx_) return ici;
        double* d = nx_ ? dx.re.data() : nullptr;
        for (; ici <= n_[kContinus]; ++ici) {
            const std::size_t k = (std::size_t)t_[kContinus][ici - 1] - 1;
            if (k >= n_[kCode]) return ici;
            if (dort(k)) continue;
            if (!deriver(k, d, satures)) return ici;
        }
        return ici;
    }

    // L'avance des états discrets, à un pas majeur.
    std::size_t majs(std::size_t ici, const Valeur& V, Valeur& Z, double t,
                     const Valeur& touche) override {
        if (!brancher(V, Z, Valeur())) return ici;
        aEcrire_ = &Z;
        t_t = t;
        for (; ici <= n_[kAMettreAJour]; ++ici) {
            const std::size_t k = (std::size_t)t_[kAMettreAJour][ici - 1] - 1;
            if (k >= n_[kCode]) return ici;
            if (entier(kMode, k) == 2) {
                const std::size_t g = (std::size_t)entier(kGrp, k);
                if (g < 1 || g > touche.re.size()) return ici;
                if (touche.re[g - 1] == 0) continue;
            }
            if (dort(k)) continue;
            if (t_[kOk][k] == 0 || !avancer(k)) return ici;
        }
        return ici;
    }

private:
    Interpreteur& it_;

    // Une boucle algébrique : l'ordre de calcul de ses blocs, les signaux
    // inconnus, le bloc qui porte chacun, et la place du jacobien dans Z.
    struct BoucleAlgebrique {
        Valeur ordre;
        std::vector<std::size_t> z, bloc;
        std::size_t jA = 0;
    };
    std::vector<BoucleAlgebrique> boucles_;

    // kBoucles porte, pour chacune, trois longueurs puis ces trois listes.
    bool lireBoucles() {
        const double* d = t_[kBoucles];
        std::size_t q = 0;
        while (q + 3 <= n_[kBoucles]) {
            const std::size_t no = (std::size_t)d[q], nz = (std::size_t)d[q + 1];
            BoucleAlgebrique B;
            B.jA = (std::size_t)d[q + 2];
            q += 3;
            if (q + no + 2 * nz > n_[kBoucles]) return false;
            B.ordre = Valeur::matrice((int)no, 1);
            std::copy_n(d + q, no, B.ordre.re.begin());
            for (std::size_t i = 0; i < nz; ++i) {
                B.z.push_back((std::size_t)d[q + no + i]);
                B.bloc.push_back((std::size_t)d[q + no + nz + i]);
            }
            q += no + 2 * nz;
            boucles_.push_back(std::move(B));
        }
        return true;
    }

    // La boucle B, par la méthode de Newton (RESOUDREBOUCLE du simulateur).
    // Faux, et V et Z reviennent à ce qu'ils étaient : un bloc qui n'est pas
    // d'ici, une boucle singulière ou qui ne converge pas.
    bool resoudreBoucle(std::size_t b, Valeur& V, Valeur& Z, const Valeur& x, double t,
                        bool majeur, const Valeur& touche) {
        if (boucles_.empty() && !lireBoucles()) return false;
        if (b > boucles_.size()) return false;
        const std::vector<double> vAvant(V.re.begin(), V.re.end());
        const std::size_t debut = marque();
        const bool ouvert = ouvrirCarnet(true);
        const bool faite = newton(boucles_[b - 1], V, Z, x, t, majeur, touche);
        if (faite) {
            if (!ouvert) oublier(debut);
        } else {
            std::copy(vAvant.begin(), vAvant.end(), V.re.begin());
            revenir(Z, debut);
        }
        ouvrirCarnet(ouvert);
        return faite;
    }

    bool newton(const BoucleAlgebrique& B, Valeur& V, Valeur& Z, const Valeur& x, double t,
                bool majeur, const Valeur& touche) {
        std::vector<std::size_t> indices;
        for (std::size_t q = 0; q < B.z.size(); ++q) {
            if (B.bloc[q] < 1 || B.bloc[q] > n_[kCode] || B.z[q] < 1 || B.z[q] > V.re.size())
                return false;
            const std::size_t k = B.bloc[q] - 1;
            bool actif = true;
            if (entier(kMode, k) != 0) {
                const std::size_t g = rang(kGrp, k);
                if (entier(kMode, k) == 2 && (g < 1 || g > touche.re.size())) return false;
                actif = majeur && (entier(kMode, k) != 2 || touche.re[g - 1] != 0);
            }
            if (actif) indices.push_back(B.z[q] - 1);
        }
        const auto calculer = [&] {
            return passe(B.ordre, 1, V, Z, x, t, majeur, touche) > B.ordre.re.size();
        };
        if (indices.empty()) return calculer();
        const std::size_t nz = indices.size();
        const bool complet = nz == B.z.size();
        std::vector<double> z(nz), g(nz), d(nz);
        Valeur F = Valeur::matrice((int)nz, 1), J = Valeur::matrice((int)nz, (int)nz);
        const auto lire = [&](std::vector<double>& ou) {
            for (std::size_t i = 0; i < nz; ++i) ou[i] = V.re[indices[i]];
        };
        const auto ecrireEn = [&](const std::vector<double>& quoi) {
            double* v = V.re.data();
            for (std::size_t i = 0; i < nz; ++i) v[indices[i]] = quoi[i];
        };
        const auto norme = [&](const double* q) {
            double n = std::nan("");
            for (std::size_t i = 0; i < nz; ++i) n = plusGrand(n, std::fabs(q[i]));
            return n;
        };
        const auto finis = [](const Valeur& v) {
            return std::all_of(v.re.begin(), v.re.end(), [](double e) { return std::isfinite(e); });
        };
        const auto residu = [&] {
            lire(g);
            for (std::size_t i = 0; i < nz; ++i) F.re[i] = g[i] - z[i];
        };
        lire(z);
        if (!calculer()) return false;
        residu();
        if (B.jA < 1 || B.jA + nz * nz > Z.re.size()) return false;
        bool valide = complet && Z.re[B.jA - 1] != 0, neuf = false, converge = false;
        if (valide)
            for (std::size_t i = 0; i < nz * nz; ++i) J.re[i] = Z.re[B.jA + i];
        for (int iteration = 1; iteration <= 50; ++iteration) {
            if (norme(F.re.data()) <= 1e-10 * plusGrand(1, norme(g.data()))) {
                converge = true;
                break;
            }
            if (!finis(F)) break;
            if (!valide) {
                for (std::size_t j = 0; j < nz; ++j) {
                    std::vector<double> zp = z;
                    const double pas = std::sqrt(2.220446049250313e-16) *
                                       plusGrand(1, std::fabs(z[j]));
                    zp[j] = zp[j] + pas;
                    ecrireEn(zp);
                    if (!calculer()) return false;
                    lire(d);
                    for (std::size_t i = 0; i < nz; ++i)
                        J.re[i + j * nz] = ((d[i] - zp[i]) - F.re[i]) / pas;
                }
                valide = true;
                neuf = true;
                if (!finis(J)) return false;
                const std::vector<Valeur> r = it_.appeler("rcond", {J}, 1);
                if (r.empty() || r[0].scal() < 1e-14) return false;
            }
            const double avant = norme(F.re.data());
            const Valeur correction = operationBinaire("\\", J, F);
            if (correction.re.size() != nz || correction.estComplexe()) return false;
            for (std::size_t i = 0; i < nz; ++i) z[i] = z[i] - correction.re[i];
            ecrireEn(z);
            if (!calculer()) return false;
            residu();
            if (!neuf && norme(F.re.data()) > 0.5 * avant) valide = false;
            neuf = false;
        }
        if (!converge) return false;
        if (complet && valide) {
            aEcrire_ = &Z;
            nZ_ = Z.re.size();
            double* s = etatsAEcrire(B.jA, 1 + nz * nz);
            if (!s) return false;
            s[0] = 1;
            std::copy(J.re.begin(), J.re.end(), s + 1);
        }
        return true;
    }

    std::size_t nV_ = 0, nZ_ = 0, nx_ = 0;
    double* v_ = nullptr;
    const double* z_ = nullptr;
    Valeur* aEcrire_ = nullptr;   // Z, pour qui y écrit
    const double* x_ = nullptr;
    double h_ = 0, tDebut_ = 0, t_t = 0;
    bool fixe_ = true, majeur_ = true;
    std::vector<double> y_;      // la sortie, avant qu'elle n'aille dans V
    std::vector<double> autre_;

    int entier(Table quoi, std::size_t k) const { return (int)t_[quoi][k]; }
    std::size_t rang(Table quoi, std::size_t k) const { return (std::size_t)t_[quoi][k]; }

    // Un signal complexe se calcule dans le simulateur.
    bool brancher(const Valeur& V, const Valeur& Z, const Valeur& x) {
        if (!V.im.empty() || !Z.im.empty() || !x.im.empty()) return false;
        nV_ = V.re.size();
        nZ_ = Z.re.size();
        nx_ = x.re.size();
        x_ = x.re.data();
        // Qui écrit dans V ou dans Z repose son pointeur, une fois le tampon
        // détaché, et seulement au moment d'y écrire : le simulateur garde le
        // sien, et la copie d'un grand retard coûterait plus que le calcul.
        v_ = const_cast<double*>(V.re.data());
        z_ = Z.re.data();
        return nV_ > 0;
    }

    bool dort(std::size_t k) const {
        const std::size_t g = rang(kGarde, k);
        if (g < 1 || g > n_[kCode]) return false;
        const std::size_t signal = rang(kOA, g - 1);
        return signal >= 1 && signal <= nV_ && v_[signal - 1] == 0;
    }

    // L'entrée J (à partir de 1) du bloc K.
    Operande entree(std::size_t k, std::size_t j) const {
        const std::size_t c = rang(kED, k) + j - 1;
        Operande u;
        if (c >= n_[kEA]) return u;
        const std::size_t a = (std::size_t)t_[kEA][c], b = (std::size_t)t_[kEB][c];
        if (a < 1 || b < a || b > nV_) return u;
        u.p = v_ + a - 1;
        u.n = b - a + 1;
        return u;
    }
    static bool convient(const Operande& u, std::size_t w) { return u.p && (u.n == 1 || u.n == w); }
    // Les états d'un bloc, pour les lire ; pour y écrire, le tampon se
    // détache d'abord, à la première écriture de l'appel.
    double* etatsAEcrire(std::size_t z, std::size_t n) {
        if (!(z >= 1 && z + n - 1 <= nZ_)) return nullptr;
        double* debut = aEcrire_->re.data();
        z_ = debut;
        noterAncien(debut, z - 1, n);
        return debut + z - 1;
    }
    const double* etats(std::size_t z, std::size_t n) const {
        return z >= 1 && z + n - 1 <= nZ_ ? z_ + z - 1 : nullptr;
    }

    // A x, par le produit même de l'interpréteur : BLAS n'additionne pas
    // toujours dans l'ordre.
    static bool produit(const double* A, int l, int c, const double* x, int m, int n,
                        std::vector<double>& r) {
        if (l == 1 && c == 1 && m == 1 && n == 1) {
            r.assign(1, A[0] * x[0]);
            return true;
        }
        Valeur a = Valeur::matrice(l, c), b = Valeur::matrice(m, n);
        std::copy(A, A + (std::size_t)l * (std::size_t)c, a.re.begin());
        std::copy(x, x + (std::size_t)m * (std::size_t)n, b.re.begin());
        const Valeur p = operationBinaire("*", a, b);
        if (p.estComplexe()) return false;
        r.assign(p.re.begin(), p.re.end());
        return true;
    }

    bool sortieEtat(std::size_t p, const double* xk, Operande u, std::size_t w) {
        const double* d = parametres(p, 3);
        if (!d) return false;
        const int nx = (int)d[0], ny = (int)d[1], nu = (int)d[2];
        const std::size_t n = (std::size_t)nx, m = (std::size_t)ny, r = (std::size_t)nu;
        const std::size_t taille = n * n + n * r + m * n + m * r;
        const double* A = taille ? parametres(p + 3, taille) : nullptr;
        if (!A || w != m || (u.n != 1 && u.n != r) || !u.p) return false;
        const double* C = A + n * n + n * r;
        const double* D = C + m * n;
        std::vector<double> uu(r);
        for (std::size_t i = 0; i < r; ++i) uu[i] = u.n == r ? u.p[i] : u.p[0] + 0.0;
        if (ny == 1 && nu == 1) {
            if (nx == 0) {
                y_[0] = D[0] * uu[0];
            } else {
                if (!produit(C, 1, nx, xk, nx, 1, autre_)) return false;
                y_[0] = autre_[0] + D[0] * uu[0];
            }
            return true;
        }
        std::vector<double> y;
        if (!produit(D, ny, nu, uu.data(), nu, 1, y)) return false;
        if (nx > 0) {
            if (!produit(C, ny, nx, xk, nx, 1, autre_)) return false;
            for (std::size_t i = 0; i < m; ++i) y_[i] = autre_[i] + y[i];
        } else {
            for (std::size_t i = 0; i < m; ++i) y_[i] = y[i];
        }
        return true;
    }

    bool deriveeEtat(std::size_t p, const double* xk, Operande u, double* dx) {
        const double* d = parametres(p, 3);
        if (!d) return false;
        const int nx = (int)d[0], nu = (int)d[2];
        const std::size_t n = (std::size_t)nx, r = (std::size_t)nu;
        const double* A = n ? parametres(p + 3, n * n + n * r) : nullptr;
        if (!A || !u.p || (u.n != 1 && u.n != r)) return false;
        const double* B = A + n * n;
        std::vector<double> uu(r), a, b;
        for (std::size_t i = 0; i < r; ++i) uu[i] = u.n == r ? u.p[i] : u.p[0] + 0.0;
        if (!produit(A, nx, nx, xk, nx, 1, a) || !produit(B, nx, nu, uu.data(), nu, 1, b))
            return false;
        for (std::size_t i = 0; i < n; ++i) dx[i] = a[i] + b[i];
        return true;
    }

    // Une valeur ramenée au type TYPE (CONVERTIRTYPE du simulateur) ; HORS
    // passe à vrai si elle déborde. Faux : le type n'est pas d'ici.
    bool convertir(double& valeur, int type, int arrondi, bool saturer, bool stocke,
                   bool& hors) const {
        double u = valeur;
        if (type > 200 || type == 1 || type == 2) return true;
        if (type == 3) {
            valeur = (double)(float)u;
            return true;
        }
        if (type == 10) {
            valeur = u != 0;
            return true;
        }
        double pente = 1, biais = 0, bas, haut;
        if (type > 100) {
            const std::size_t lignes = n_[kFixes] / 5, l = (std::size_t)(type - 101);
            if (l >= lignes) return false;
            const double* f = t_[kFixes];
            pente = f[l + 3 * lignes] * puissance(2.0, -f[l + 2 * lignes]);
            biais = f[l + 4 * lignes];
            if (!stocke) u = (u - biais) / pente;
            const double taille = f[l + lignes];
            if (f[l] != 0) {
                bas = -puissance(2.0, taille - 1);
                haut = puissance(2.0, taille - 1) - 1;
            } else {
                bas = 0;
                haut = puissance(2.0, taille) - 1;
            }
        } else {
            static const double bornes[6][2] = {{-128, 127}, {0, 255}, {-32768, 32767},
                                                {0, 65535}, {-2147483648.0, 2147483647.0},
                                                {0, 4294967295.0}};
            if (type < 4 || type > 9) return false;
            bas = bornes[type - 4][0];
            haut = bornes[type - 4][1];
        }
        double v;
        switch (arrondi) {
            case 2: v = std::floor(u + 0.5); break;
            case 3: v = arrondir(u); break;
            case 4: v = std::floor(u); break;
            case 5: v = std::ceil(u); break;
            case 6:
                v = arrondir(u);
                if (std::fabs(u - tronquer(u)) == 0.5) v = 2 * arrondir(u / 2);
                break;
            default: v = tronquer(u); break;
        }
        if (v < bas || v > haut) hors = true;
        double y = saturer ? plusPetit(plusGrand(v, bas), haut)
                           : modulo(v - bas, haut - bas + 1) + bas;
        if (std::isnan(u)) y = 0;
        valeur = y * pente + biais;
        return true;
    }

    // Les sorties du bloc, ramenées à leur type. Faux quand une valeur
    // déborde à un pas majeur : le simulateur refait le bloc, et le signale.
    bool convertirSorties(std::size_t k) {
        const std::size_t pd = rang(kPd, k);
        for (int q = 0; q < entier(kNOut, k); ++q) {
            const std::size_t gp = pd + (std::size_t)q - 1;
            if (gp >= n_[kType] || gp >= n_[kPoA]) return false;
            const int type = entier(kType, gp);
            if (type <= 2) continue;
            const std::size_t a = rang(kPoA, gp), b = rang(kPoB, gp);
            bool hors = false;
            for (std::size_t i = a; i <= b; ++i)
                if (!convertir(v_[i - 1], type, entier(kArrondi, k), t_[kSaturer][k] != 0, false,
                               hors))
                    return false;
            if (hors && majeur_) return false;
        }
        return true;
    }

    // Le mode d'un bloc surveillé, à pas variable (NOTERMODE).
    bool noterMode(std::size_t k, std::size_t w) {
        const std::size_t p = rang(kPA, k);
        double* m = etatsAEcrire(rang(kZmA, k), w);
        const Operande u = entree(k, 1);
        if (!m || !convient(u, w)) return false;
        const int sub = entier(kSub, k);
        switch (entier(kCode, k)) {
            case 23:
                for (std::size_t i = 0; i < w; ++i) m[i] = 2 * (double)(u[i] + 0.0 >= 0) - 1;
                return true;
            case 24:
            case 47:
                for (std::size_t i = 0; i < w; ++i) m[i] = signe(u[i]);
                return true;
            case 51: {
                const Operande b = entree(k, 2);
                if (!convient(b, w)) return false;
                for (std::size_t i = 0; i < w; ++i) m[i] = comparer(sub, u[i], b[i]);
                return true;
            }
            case 52: {
                const double* c = parametres(p, w);
                if (!c) return false;
                for (std::size_t i = 0; i < w; ++i) m[i] = comparer(sub, u[i], c[i]);
                return true;
            }
            case 53:
                for (std::size_t i = 0; i < w; ++i) m[i] = comparer(sub, u[i], 0);
                return true;
            case 27: {
                const double* c = parametres(p, 1);
                if (!c) return false;
                const std::size_t nIn = (std::size_t)*c;
                for (std::size_t j = 1; j <= nIn; ++j)
                    if (!convient(entree(k, j), w)) return false;
                for (std::size_t i = 0; i < w; ++i) {
                    std::size_t meilleur = 1;
                    double cle = NAN;
                    for (std::size_t j = 1; j <= nIn; ++j) {
                        const double v = entree(k, j)[i];
                        if (std::isnan(v)) continue;
                        if (std::isnan(cle) || (sub == 1 ? v < cle : v > cle)) {
                            cle = v;
                            meilleur = j;
                        }
                    }
                    m[i] = (double)meilleur;
                }
                return true;
            }
            case 40:
            case 41: {
                const double* c = parametres(p, 2 * w);
                if (!c) return false;
                for (std::size_t i = 0; i < w; ++i)
                    m[i] = (double)(u[i] > c[i]) - (double)(u[i] < c[w + i]);
                return true;
            }
            case 60: {
                const Operande u2 = entree(k, 2);
                const double* c = parametres(p, 1);
                if (!c || !convient(u2, w)) return false;
                Operande seuil;
                seuil.n = (std::size_t)*c;
                seuil.p = parametres(p + 1, seuil.n);
                if (!convient(seuil, w)) return false;
                for (std::size_t i = 0; i < w; ++i)
                    m[i] = sub == 1 ? u2[i] >= seuil[i] : sub == 2 ? u2[i] > seuil[i] : u2[i] != 0;
                return true;
            }
            default: return false;
        }
    }

    // La sortie d'un bloc surveillé à un pas mineur (SORTIEGELEE).
    bool sortieGelee(std::size_t k, std::size_t w) {
        const std::size_t p = rang(kPA, k);
        const double* m = etats(rang(kZmA, k), w);
        const Operande u = entree(k, 1);
        if (!m || !convient(u, w)) return false;
        switch (entier(kCode, k)) {
            case 23:
                for (std::size_t i = 0; i < w; ++i) y_[i] = m[i] * (u[i] + 0.0);
                return true;
            case 24:
            case 51:
            case 52:
            case 53:
                for (std::size_t i = 0; i < w; ++i) y_[i] = m[i];
                return true;
            case 27:
                for (std::size_t i = 0; i < w; ++i) {
                    const Operande e = entree(k, (std::size_t)m[i]);
                    if (!convient(e, w)) return false;
                    y_[i] = e[i] + 0.0;
                }
                return true;
            case 40:
            case 41:
            case 47: {
                const double* c = parametres(p, 2 * w);
                if (!c) return false;
                const int code = entier(kCode, k);
                for (std::size_t i = 0; i < w; ++i) {
                    const double e = u[i] + 0.0;
                    if (code == 40) y_[i] = m[i] > 0 ? c[i] : m[i] < 0 ? c[w + i] : e;
                    else if (code == 41) y_[i] = m[i] > 0 ? e - c[i] : m[i] < 0 ? e - c[w + i] : 0;
                    else y_[i] = m[i] * c[i] + c[w + i] * e;
                }
                return true;
            }
            case 60: {
                const Operande u3 = entree(k, 3);
                if (!convient(u3, w)) return false;
                for (std::size_t i = 0; i < w; ++i) y_[i] = (m[i] != 0 ? u[i] : u3[i]) + 0.0;
                return true;
            }
            default: return false;
        }
    }

    void ecrire(std::size_t a, std::size_t w) {
        for (std::size_t i = 0; i < w; ++i) v_[a - 1 + i] = y_[i];
    }

    bool calculer(std::size_t k) {
        const std::size_t a = rang(kOA, k), b = rang(kOB, k);
        const int code = entier(kCode, k);
        if (dort(k)) {
            // la sortie d'un sous-système à l'arrêt revient à sa valeur
            // initiale, ou tient celle du dernier pas majeur où il a calculé
            const std::size_t initiale = rang(kRevient, k), tenue = rang(kTenue, k);
            if (code == 113) {
                v_[a - 1] = 0;
            } else if (initiale > 0) {
                if (initiale + b - a > n_[kInitiales]) return false;
                std::copy_n(t_[kInitiales] + initiale - 1, b - a + 1, v_ + a - 1);
            } else if (tenue > 0) {
                const double* s = etats(tenue, b - a + 1);
                if (!s) return false;
                std::copy_n(s, b - a + 1, v_ + a - 1);
            }
            return true;
        }
        const bool sortie = a >= 1 && b >= a && b <= nV_;
        const std::size_t w = sortie ? b - a + 1 : 0;
        y_.resize(std::max<std::size_t>(w, 1));
        if (t_[kGele][k] != 0) {
            if (!majeur_) {
                if (!sortieGelee(k, w)) return false;
                ecrire(a, w);
                return true;
            }
            if (!noterMode(k, w)) return false;
        }
        bool pose = true;
        if (code >= 60 && code != 70 && code != 76) {
            const int r = structure(k, code, a, w);
            if (r == 0) return false;
            pose = r == 1;
        } else if (!sortie || !elementaire(k, code, w)) {
            return false;
        }
        if (pose) {
            if (!sortie) return false;
            ecrire(a, w);
        }
        return t_[kCast][k] == 0 || convertirSorties(k);
    }

    // Les blocs élément par élément : la sortie va dans y_.
    bool elementaire(std::size_t k, int code, std::size_t w) {
        const std::size_t p = rang(kPA, k), z = rang(kZA, k);
        const int sub = entier(kSub, k);
        double* y = y_.data();
        const double t = t_t;
        Operande u;
        if (code >= 20) {
            u = entree(k, 1);
            if (!u.p) return false;
        }
        // Largeur de l'entrée : les blocs qui la réduisent la lisent entière.
        const bool large = u.n == 1 || u.n == w;
#define POUR for (std::size_t i = 0; i < w; ++i)
#define PARAMETRES(nom, n)                   \
    const double* nom = parametres(p, (n));  \
    if (!nom) return false
#define ETATS(nom, n)                  \
    const double* nom = etats(z, (n)); \
    if (!nom) return false
        switch (code) {
            case 1: { PARAMETRES(c, w); POUR y[i] = c[i]; return true; }
            case 2: {
                PARAMETRES(c, 3 * w);
                POUR y[i] = t >= c[i] ? c[2 * w + i] : c[w + i];
                return true;
            }
            case 3: {
                PARAMETRES(c, 3 * w);
                POUR y[i] = t < c[w + i] ? c[2 * w + i] : c[i] * (t - c[w + i]) + c[2 * w + i];
                return true;
            }
            case 4: {
                PARAMETRES(c, 4 * w);
                POUR y[i] = c[i] * std::sin(c[w + i] * t + c[2 * w + i]) + c[3 * w + i];
                return true;
            }
            case 5:
            case 6: POUR y[i] = t; return true;
            case 7: {
                PARAMETRES(c, sub == 1 ? 4 * w : 4 * w + 1);
                POUR {
                    const double periode = c[w + i], largeur = c[2 * w + i], retard = c[3 * w + i];
                    bool allume;
                    if (sub == 1) {
                        const double phase = t - retard;
                        const double nombre = std::floor(phase / periode + 1e-9);
                        const double dans = phase - nombre * periode;
                        allume = phase >= -1e-9 * periode &&
                                 dans < largeur / 100 * periode - 1e-9 * periode;
                    } else {
                        const double r = arrondir((t - tDebut_) / c[4 * w]);
                        allume = r >= retard && modulo(r - retard, periode) < largeur;
                    }
                    y[i] = c[i] * (double)allume;
                }
                return true;
            }
            case 8: POUR y[i] = 0; return true;
            case 9: {
                const double* c = parametres(p, 1);
                if (!c || w != 1) return false;
                const std::size_t nt = (std::size_t)*c;
                c = nt >= 2 ? parametres(p + 1, 2 * nt) : nullptr;
                if (!c) return false;
                const double* yv = c + nt;
                const double s = c[0] + modulo(t - c[0], c[nt - 1] - c[0]);
                std::size_t j = 0;
                while (j + 1 < nt && c[j + 1] <= s) ++j;
                y[0] = j + 1 >= nt ? yv[nt - 1]
                                   : yv[j] + (yv[j + 1] - yv[j]) * (s - c[j]) / (c[j + 1] - c[j]);
                return true;
            }
            case 10:
            case 11: { ETATS(s, 2 * w); POUR y[i] = s[w + i]; return true; }
            case 12: { PARAMETRES(c, w); POUR y[i] = c[i]; return true; }
            case 14: {
                const Operande e = entree(k, 1);
                if (!convient(e, w)) return false;
                POUR y[i] = e[i];
                return true;
            }
            case 15: {
                PARAMETRES(c, 3 * w);
                const double pi = 3.14159265358979323846;
                POUR y[i] = std::sin(2 * pi *
                                     (c[i] * t + (c[2 * w + i] - c[i]) / (2 * c[w + i]) *
                                                     puissance(t, 2.0)));
                return true;
            }
            case 16:
            case 17: { ETATS(s, 1); if (w != 1) return false; y[0] = s[0]; return true; }
            case 18: {
                if (sub < 1 || sub > 3) return false;
                PARAMETRES(c, 2 * w);
                double* s = sub > 1 && !fixe_ ? etatsAEcrire(z, w) : nullptr;
                if (sub > 1 && !fixe_ && !s) return false;
                const double pi = 3.14159265358979323846;
                POUR {
                    const double tours = c[w + i] * t / (2 * pi);
                    if (sub == 1) {
                        y[i] = c[i] * std::sin(2 * pi * tours);
                        continue;
                    }
                    const double phase = tours + 0.5;
                    double morceau = sub == 2 ? std::floor(2 * tours + 1e-9)
                                              : std::floor(phase + 1e-9);
                    if (s) {
                        if (majeur_) s[i] = morceau;
                        else morceau = s[i];
                    }
                    y[i] = sub == 2 ? c[i] * (1 - 2 * modulo(morceau, 2))
                                    : c[i] * (2 * (phase - morceau) - 1);
                }
                return true;
            }
            case 19: {
                ETATS(s, 1);
                const double* c = s[0] >= 0 ? parametres(p + 1 + (std::size_t)s[0], 1) : nullptr;
                if (!c || w != 1) return false;
                y[0] = c[0];
                return true;
            }
            case 20: return gain(p, sub, u, w);
            case 21: {
                const double* c = parametres(p, 1);
                const std::size_t nIn = c ? (std::size_t)*c : 0;
                c = nIn ? parametres(p + 1, nIn) : nullptr;
                if (!c) return false;
                if (nIn == 1) {
                    if (w != 1) return false;
                    double s = 0;
                    for (std::size_t i = 0; i < u.n; ++i) s += u.p[i];
                    y[0] = c[0] > 0 ? s : -s;
                    return true;
                }
                if (!large) return false;
                POUR y[i] = c[0] > 0 ? u[i] : -u[i];
                for (std::size_t j = 2; j <= nIn; ++j) {
                    const Operande e = entree(k, j);
                    if (!convient(e, w)) return false;
                    if (c[j - 1] > 0) POUR y[i] = y[i] + e[i];
                    else POUR y[i] = y[i] - e[i];
                }
                return true;
            }
            case 22: {
                const double* c = parametres(p, 1);
                const std::size_t nIn = c ? (std::size_t)*c : 0;
                c = nIn ? parametres(p + 1, nIn + 1) : nullptr;
                if (!c || c[nIn] != 0) return false;   // le produit de matrices
                if (nIn == 1) {
                    if (w != 1) return false;
                    double s = 1;
                    for (std::size_t i = 0; i < u.n; ++i) s *= u.p[i];
                    y[0] = c[0] > 0 ? s : 1 / s;
                    return true;
                }
                if (!large) return false;
                POUR y[i] = c[0] > 0 ? u[i] : 1 / u[i];
                for (std::size_t j = 2; j <= nIn; ++j) {
                    const Operande e = entree(k, j);
                    if (!convient(e, w)) return false;
                    if (c[j - 1] > 0) POUR y[i] = y[i] * e[i];
                    else POUR y[i] = y[i] / e[i];
                }
                return true;
            }
            case 23: if (!large) return false; POUR y[i] = std::fabs(u[i]); return true;
            case 24: if (!large) return false; POUR y[i] = signe(u[i]); return true;
            case 25: return large && fonctionMath(k, sub, u, w);
            case 26: return large && trigonometrie(k, sub, u, w);
            case 27: {
                PARAMETRES(c, 1);
                const std::size_t nIn = (std::size_t)*c;
                if (nIn == 1) {
                    if (w != 1) return false;
                    double m = NAN;
                    for (std::size_t i = 0; i < u.n; ++i)
                        if (!std::isnan(u.p[i]) &&
                            (std::isnan(m) || (sub == 1 ? u.p[i] < m : u.p[i] > m)))
                            m = u.p[i];
                    y[0] = m;
                    return true;
                }
                if (!large) return false;
                POUR y[i] = u[i];
                for (std::size_t j = 2; j <= nIn; ++j) {
                    const Operande e = entree(k, j);
                    if (!convient(e, w)) return false;
                    POUR y[i] = sub == 1 ? plusPetit(y[i], e[i]) : plusGrand(y[i], e[i]);
                }
                return true;
            }
            case 28: {
                PARAMETRES(c, w);
                if (!large) return false;
                POUR y[i] = u[i] + c[i];
                return true;
            }
            case 29: {
                const Operande e = entree(k, 2);
                if (!e.p || w != 1) return false;
                const std::size_t n = std::max(u.n, e.n);
                if ((u.n != 1 && u.n != n) || (e.n != 1 && e.n != n)) return false;
                double s = 0;
                for (std::size_t i = 0; i < n; ++i) s += u[i] * e[i];
                y[0] = s;
                return true;
            }
            case 30: if (!large) return false; POUR y[i] = -u[i]; return true;
            case 31:
                if (!large) return false;
                POUR y[i] = sub == 1 ? std::floor(u[i]) : sub == 2 ? std::ceil(u[i])
                          : sub == 3 ? arrondir(u[i]) : tronquer(u[i]);
                return true;
            case 32: {
                const double* c = parametres(p, 1);
                const std::size_t nc = c ? (std::size_t)*c : 0;
                c = nc ? parametres(p + 1, nc) : nullptr;
                if (!c || !large) return false;
                POUR {
                    double r = c[0];
                    for (std::size_t j = 1; j < nc; ++j) r = r * u[i] + c[j];
                    y[i] = r;
                }
                return true;
            }
            case 33:
                if (!large) return false;
                POUR {
                    const double r = u[i] < 0 ? NAN : std::sqrt(std::fabs(u[i]));
                    y[i] = sub == 1 ? r : sub == 2 ? signe(u[i]) * std::sqrt(std::fabs(u[i])) : 1 / r;
                }
                return true;
            case 34: {
                PARAMETRES(c, 5);
                if (!large || c[0] > 200) return false;
                bool hors = false;
                POUR {
                    double e = u[i];
                    const int type = (int)c[4];
                    if (c[3] != 0 && type > 100) {
                        // l'entier que le signal stocke (Stored Integer)
                        const std::size_t lignes = n_[kFixes] / 5, l = (std::size_t)(type - 101);
                        if (l >= lignes) return false;
                        const double* f = t_[kFixes];
                        e = arrondir((e - f[l + 4 * lignes]) /
                                     (f[l + 3 * lignes] * puissance(2.0, -f[l + 2 * lignes])));
                    }
                    if (!convertir(e, (int)c[0], (int)c[1], c[2] != 0, c[3] != 0, hors))
                        return false;
                    y[i] = e;
                }
                return !(hors && majeur_);
            }
            case 35: {
                PARAMETRES(c, w);
                if (!large) return false;
                POUR y[i] = u[i] * (double)(u[i] <= c[i]);
                return true;
            }
            case 36: {
                PARAMETRES(c, 2 * w + 2);
                if (!large) return false;
                POUR y[i] = (c[2 * w] != 0 ? u[i] <= c[i] : u[i] < c[i]) &&
                            (c[2 * w + 1] != 0 ? u[i] >= c[w + i] : u[i] > c[w + i]);
                return true;
            }
            case 37:
            case 38: {
                const Operande v = entree(k, 2), bas = entree(k, 3);
                if (!large || !convient(v, w) || !convient(bas, w)) return false;
                if (code == 37) POUR y[i] = plusPetit(plusGrand(v[i], bas[i]), u[i]);
                else POUR y[i] = (double)(v[i] > u[i]) * (v[i] - u[i]) +
                                 (double)(v[i] < bas[i]) * (v[i] - bas[i]);
                return true;
            }
            case 39: {
                const Operande e = sub >= 1 ? entree(k, (std::size_t)sub) : Operande();
                if (!convient(e, w)) return false;
                POUR y[i] = e[i];
                return true;
            }
            case 40:
            case 41: {
                PARAMETRES(c, 2 * w);
                if (!large) return false;
                if (w == 1) {
                    if (code == 40) y[0] = u[0] > c[0] ? c[0] : u[0] < c[1] ? c[1] : u[0];
                    else y[0] = u[0] > c[0] ? u[0] - c[0] : u[0] < c[1] ? u[0] - c[1] : 0;
                } else if (code == 40) {
                    POUR y[i] = plusPetit(plusGrand(u[i], c[w + i]), c[i]);
                } else {
                    POUR y[i] = (double)(u[i] > c[i]) * (u[i] - c[i]) +
                                (double)(u[i] < c[w + i]) * (u[i] - c[w + i]);
                }
                return true;
            }
            case 42: {
                PARAMETRES(c, 4 * w);
                ETATS(s, w);
                if (!large) return false;
                POUR y[i] = modeRelais(c, w, i, u[i], s[i]) == 1 ? c[2 * w + i] : c[3 * w + i];
                return true;
            }
            case 43: {
                PARAMETRES(c, w);
                if (!large) return false;
                POUR y[i] = c[i] * arrondir(u[i] / c[i]);
                return true;
            }
            case 44: {
                PARAMETRES(c, 2 * w);
                ETATS(s, 2 + w);
                if (!large) return false;
                const double dt = s[0] == 0 || fixe_ ? h_ : t - s[1];
                POUR {
                    const double e = w == 1 ? u[i] : u[i] + 0.0, avant = s[2 + i];
                    const double pente = (e - avant) / dt;
                    double r = e;
                    if (w == 1) {
                        if (pente > c[0]) r = avant + dt * c[0];
                        else if (pente < c[1]) r = avant + dt * c[1];
                    } else {
                        if (pente > c[i]) r = avant + dt * c[i];
                        if (pente < c[w + i]) r = avant + dt * c[w + i];
                    }
                    y[i] = r;
                }
                return true;
            }
            case 45: {
                PARAMETRES(c, w);
                ETATS(s, 1 + w);
                if (!large) return false;
                POUR {
                    const double ecart = u[i] - c[i], avant = s[1 + i];
                    const bool montee = avant < 0 && ecart >= 0, descente = avant > 0 && ecart <= 0;
                    y[i] = s[0] == 0 ? ecart == 0
                         : sub == 1 ? montee : sub == 2 ? descente : montee || descente;
                }
                return true;
            }
            case 46: {
                PARAMETRES(c, w);
                ETATS(s, w);
                if (!large) return false;
                POUR {
                    const double demi = c[i] / 2, avant = s[i];
                    y[i] = u[i] < avant - demi ? (u[i] + 0.0) + demi
                         : u[i] > avant + demi ? (u[i] + 0.0) - demi : avant;
                }
                return true;
            }
            case 47: {
                PARAMETRES(c, 2 * w);
                if (!large) return false;
                POUR y[i] = signe(u[i]) * (c[w + i] * std::fabs(u[i]) + c[i]);
                return true;
            }
            case 48: return large && table1(p, u, w);
            case 49: return table2(p, u, entree(k, 2), w);
            case 50: return logique(k, p, sub, u, w);
            case 51: {
                const Operande e = entree(k, 2);
                if (!large || !convient(e, w)) return false;
                POUR y[i] = comparer(sub, u[i], e[i]);
                return true;
            }
            case 52: {
                PARAMETRES(c, w);
                if (!large) return false;
                POUR y[i] = comparer(sub, u[i], c[i]);
                return true;
            }
            case 53: if (!large) return false; POUR y[i] = comparer(sub, u[i], 0); return true;
            case 54:
            case 55:
            case 56: {
                ETATS(s, w);
                if (!large) return false;
                POUR y[i] = code == 54 ? u[i] != s[i] : code == 55 ? u[i] > s[i] : u[i] < s[i];
                return true;
            }
            case 57: {
                PARAMETRES(c, w);
                ETATS(s, 1);
                if (!large) return false;
                POUR y[i] = s[0] == 0 ? c[i] : u[i];
                return true;
            }
            case 58: { PARAMETRES(c, 1); if (w != 1) return false; y[0] = c[0]; return true; }
            case 59: {
                PARAMETRES(c, 2);
                const double* s = c[0] >= 1 && c[0] <= (double)n_[kZA] && c[1] >= 1
                                      ? etats(rang(kZA, (std::size_t)c[0] - 1), (std::size_t)c[1])
                                      : nullptr;
                const Operande e{s, (std::size_t)c[1]};
                if (!convient(e, w)) return false;
                POUR y[i] = e[i];
                return true;
            }
            case 70: {
                PARAMETRES(c, 1);
                const double* s = etatsContinus(k, w);
                if (!s || entier(kNOut, k) > 1) return false;
                if (t_[kEnroule][k] != 0) {
                    POUR y[i] = s[i];
                    return enrouler(k, y, w);
                }
                if (c[0] == 0) {
                    POUR y[i] = s[i];
                    return true;
                }
                c = parametres(p + 1, 2 * w);
                if (!c) return false;
                POUR y[i] = plusPetit(plusGrand(s[i], c[w + i]), c[i]);
                return true;
            }
            case 76: {
                PARAMETRES(c, 4 * w);
                const double* s = etatsContinus(k, 2 * w);
                if (!s || !large) return false;
                POUR y[i] = c[i] * u[i] + s[i] + c[3 * w + i] * (c[2 * w + i] * u[i] - s[w + i]);
                return true;
            }
            default: return false;
        }
    }

    const double* etatsContinus(std::size_t k, std::size_t n) const {
        const std::size_t a = rang(kXA, k), b = rang(kXB, k);
        return a >= 1 && b <= nx_ && b >= a && b - a + 1 == n ? x_ + a - 1 : nullptr;
    }

    static double modeRelais(const double* c, std::size_t w, std::size_t i, double u, double etat) {
        if (u <= c[w + i]) etat = 0;
        if (u >= c[i]) etat = 1;
        return etat;
    }

    bool gain(std::size_t p, int sub, Operande u, std::size_t w) {
        const double* c = parametres(p, 3);
        if (!c) return false;
        const int l = (int)c[0], n = (int)c[1], q = (int)c[2];
        const std::size_t nK = (std::size_t)l * (std::size_t)n;
        const double* K = nK ? parametres(p + 3, nK) : nullptr;
        if (!K) return false;
        double* y = y_.data();
        if (nK == 1) {
            if (u.n != 1 && u.n != w) return false;
            POUR y[i] = K[0] * u[i];
            return true;
        }
        if (sub == 1) {
            const Operande g{K, nK};
            if ((u.n != 1 && u.n != w) || !convient(g, w)) return false;
            POUR y[i] = g[i] * u[i];
            return true;
        }
        const bool gauche = sub == 2 || sub == 4;
        const int longueur = gauche ? n : l;
        if (u.n != 1 && (double)u.n != (double)longueur * q) return false;
        const int m = u.n == 1 ? 1 : longueur;
        const bool fait = gauche ? produit(K, l, n, u.p, m, q, autre_)
                                 : produit(u.p, q, m, K, l, n, autre_);
        if (!fait || (autre_.size() != w && autre_.size() != 1)) return false;
        POUR y[i] = autre_.size() == 1 ? autre_[0] : autre_[i];
        return true;
    }

    bool fonctionMath(std::size_t k, int sub, Operande u, std::size_t w) {
        double* y = y_.data();
        Operande e;
        if (sub == 8 || (sub >= 11 && sub <= 13)) {
            e = entree(k, 2);
            if (!convient(e, w)) return false;
        }
        switch (sub) {
            case 1: POUR y[i] = std::exp(u[i]); return true;
            case 2: POUR y[i] = u[i] < 0 ? NAN : std::log(std::fabs(u[i])); return true;
            case 3: POUR y[i] = puissance(10.0, u[i]); return true;
            case 4: POUR y[i] = u[i] < 0 ? NAN : std::log10(std::fabs(u[i])); return true;
            case 5: POUR y[i] = u[i] * u[i]; return true;
            case 6: POUR y[i] = puissance(u[i], 2.0); return true;
            case 7: POUR y[i] = u[i] < 0 ? NAN : std::sqrt(std::fabs(u[i])); return true;
            case 8:
                // une puissance complexe se calcule dans le simulateur
                POUR if (u[i] < 0 && e[i] != std::floor(e[i])) return false;
                POUR y[i] = puissance(u[i], e[i]);
                return true;
            case 9: POUR y[i] = u[i]; return true;
            case 10: POUR y[i] = 1 / u[i]; return true;
            case 11: POUR y[i] = std::hypot(u[i], e[i]); return true;
            case 12: POUR y[i] = reste(u[i], e[i]); return true;
            case 13: POUR y[i] = modulo(u[i], e[i]); return true;
            case 14:
            case 15: {
                const double* c = parametres(rang(kPA, k), 2);
                if (!c) return false;
                const std::size_t l = (std::size_t)c[0], n = (std::size_t)c[1];
                if (l * n != w || u.n != w) return false;
                for (std::size_t i = 0; i < l; ++i)
                    for (std::size_t j = 0; j < n; ++j) y[j + i * n] = u.p[i + j * l];
                return true;
            }
            default: return false;
        }
    }

    bool trigonometrie(std::size_t k, int sub, Operande u, std::size_t w) {
        double* y = y_.data();
        const auto borne = [](double x) { return plusGrand(plusPetit(x, 1), -1); };
        switch (sub) {
            case 1: POUR y[i] = std::sin(u[i]); return true;
            case 2: POUR y[i] = std::cos(u[i]); return true;
            case 3: POUR y[i] = std::tan(u[i]); return true;
            case 4: POUR y[i] = std::fabs(u[i]) > 1 ? NAN : std::asin(borne(u[i])); return true;
            case 5: POUR y[i] = std::fabs(u[i]) > 1 ? NAN : std::acos(borne(u[i])); return true;
            case 6: POUR y[i] = std::atan(u[i]); return true;
            case 7: {
                const Operande e = entree(k, 2);
                if (!convient(e, w)) return false;
                POUR y[i] = std::atan2(u[i], e[i]);
                return true;
            }
            case 8: POUR y[i] = std::sinh(u[i]); return true;
            case 9: POUR y[i] = std::cosh(u[i]); return true;
            case 10: POUR y[i] = std::tanh(u[i]); return true;
            case 11: POUR y[i] = std::asinh(u[i]); return true;
            case 12: POUR y[i] = u[i] < 1 ? NAN : std::acosh(plusGrand(u[i], 1)); return true;
            case 13: POUR y[i] = std::fabs(u[i]) > 1 ? NAN : std::atanh(borne(u[i])); return true;
            case 14: {   // sincos : deux sorties
                const std::size_t gp = rang(kPd, k);
                if (gp >= n_[kPoA]) return false;
                const std::size_t oa = rang(kPoA, gp), ob = rang(kPoB, gp);
                if (oa < 1 || ob > nV_ || ob - oa + 1 != w) return false;
                autre_.assign(w, 0.0);
                POUR autre_[i] = std::cos(u[i]);
                POUR y[i] = std::sin(u[i]);
                POUR v_[oa - 1 + i] = autre_[i];
                return true;
            }
            default: return false;   // une sortie complexe
        }
    }

    bool table1(std::size_t p, Operande u, std::size_t w) {
        const double* c = parametres(p, 3);
        const std::size_t nb = c ? (std::size_t)c[0] : 0;
        const double* xs = nb ? parametres(p + 3, 2 * nb) : nullptr;
        if (!xs) return false;
        const int methode = (int)c[1];
        const bool tenue = c[2] == 1 || methode == 2 || methode == 3;
        std::vector<Valeur> a(4);
        a[0] = Valeur::colonne(std::vector<double>(xs, xs + nb));
        a[1] = Valeur::colonne(std::vector<double>(xs + nb, xs + 2 * nb));
        a[2] = Valeur::matrice((int)w, 1);
        for (std::size_t i = 0; i < w; ++i)
            a[2].re[i] = tenue ? plusPetit(plusGrand(u[i], xs[0]), xs[nb - 1]) : u[i];
        a[3] = Valeur::texte(methode == 2 ? "previous" : methode == 3 ? "nearest" : "linear");
        if (!tenue) a.push_back(Valeur::texte("extrap"));
        const std::vector<Valeur> r = it_.appeler("interp1", a, 1);
        if (r.empty() || r[0].re.size() != w || r[0].estComplexe()) return false;
        POUR y_[i] = r[0].re[i];
        return true;
    }

    bool table2(std::size_t p, Operande u1, Operande u2, std::size_t w) {
        const double* c = parametres(p, 2);
        if (!c || !convient(u1, w) || !convient(u2, w)) return false;
        const std::size_t nr = (std::size_t)c[0], ns = (std::size_t)c[1];
        const double* r = nr > 1 && ns > 1 ? parametres(p + 2, nr + ns + nr * ns) : nullptr;
        if (!r) return false;
        const double* s = r + nr;
        const double* table = s + ns;
        POUR {
            const double a = plusPetit(plusGrand(u1[i] + 0.0, r[0]), r[nr - 1]);
            const double b = plusPetit(plusGrand(u2[i] + 0.0, s[0]), s[ns - 1]);
            std::size_t i1 = 0, j1 = 0;
            while (i1 + 2 < nr && r[i1 + 1] <= a) ++i1;
            while (j1 + 2 < ns && s[j1 + 1] <= b) ++j1;
            const double fa = (a - r[i1]) / (r[i1 + 1] - r[i1]);
            const double fb = (b - s[j1]) / (s[j1 + 1] - s[j1]);
            const double t11 = table[j1 * nr + i1], t21 = table[j1 * nr + i1 + 1];
            const double t12 = table[(j1 + 1) * nr + i1], t22 = table[(j1 + 1) * nr + i1 + 1];
            y_[i] = (1 - fa) * (1 - fb) * t11 + fa * (1 - fb) * t21 + (1 - fa) * fb * t12 +
                    fa * fb * t22;
        }
        return true;
    }

    bool logique(std::size_t k, std::size_t p, int sub, Operande u, std::size_t w) {
        double* y = y_.data();
        if (sub == 7) {
            if (u.n != 1 && u.n != w) return false;
            POUR y[i] = u[i] == 0;
            return true;
        }
        const double* c = parametres(p, 1);
        if (!c) return false;
        const std::size_t nIn = (std::size_t)*c;
        const bool et = sub == 1 || sub == 3, ou = sub == 2 || sub == 4;
        const bool inverse = sub == 3 || sub == 4 || sub == 6;
        const auto ajouter = [&](bool r, bool b) { return et ? r && b : ou ? r || b : r != b; };
        if (nIn == 1) {
            if (w != 1) return false;
            bool r = et;
            for (std::size_t i = 0; i < u.n; ++i) r = ajouter(r, u.p[i] != 0);
            y[0] = r != inverse;
            return true;
        }
        for (std::size_t j = 1; j <= nIn; ++j)
            if (!convient(entree(k, j), w)) return false;
        POUR {
            bool r = u[i] != 0;
            for (std::size_t j = 2; j <= nIn; ++j) r = ajouter(r, entree(k, j)[i] != 0);
            y[i] = r != inverse;
        }
        return true;
    }

    // Les blocs qui aiguillent, assemblent ou tiennent. Rend 0 si le bloc
    // n'est pas d'ici, 1 si sa sortie est dans y_, 2 si elle est écrite.
    int structure(std::size_t k, int code, std::size_t a, std::size_t w) {
        const std::size_t p = rang(kPA, k), z = rang(kZA, k);
        const int sub = entier(kSub, k);
        double* y = y_.data();
        const double t = t_t;
        const Operande u = entree(k, 1);
        switch (code) {
            case 60: {
                const Operande u2 = entree(k, 2), u3 = entree(k, 3);
                const double* c = parametres(p, 1);
                if (!c || !w || !u2.p || !convient(u, w) || !convient(u3, w)) return 0;
                Operande seuil;
                seuil.n = (std::size_t)*c;
                seuil.p = seuil.n ? parametres(p + 1, seuil.n) : nullptr;
                if (!seuil.p) return 0;
                const std::size_t n = sub == 1 || sub == 2 ? std::max(u2.n, seuil.n) : u2.n;
                if ((n != 1 && n != w) || !convient(u2, n) || (sub <= 2 && !convient(seuil, n)))
                    return 0;
                const auto passe = [&](std::size_t i) {
                    return sub == 1 ? u2[i] >= seuil[i] : sub == 2 ? u2[i] > seuil[i] : u2[i] != 0;
                };
                if (n == 1) {
                    const Operande e = passe(0) ? u : u3;
                    POUR y[i] = e[i];
                } else {
                    POUR y[i] = (passe(i) ? u[i] : u3[i]) + 0.0;
                }
                return 1;
            }
            case 61: {
                const double* c = parametres(p, 6);
                if (!c || !u.p) return 0;
                const std::size_t donnees = (std::size_t)c[0];
                const double commande = tronquer(u.p[0]);
                const double plus = c[3];
                if (donnees == 1 && c[2] == 0 && plus == 0) {
                    const Operande e = entree(k, 2);
                    const double r = commande + c[1];
                    if (!e.p || w != 1 || !(r >= 1 && r <= (double)e.n)) return 0;
                    y[0] = e.p[(std::size_t)r - 1];
                    return 1;
                }
                double r = 0;
                if (c[2] != 0) {
                    std::size_t q = p + 6;
                    for (std::size_t j = 1; j <= donnees && r == 0; ++j) {
                        const double* n = parametres(q, 1);
                        if (!n) return 0;
                        const std::size_t m = (std::size_t)*n;
                        const double* s = m ? parametres(q + 1, m) : n;
                        if (!s) return 0;
                        for (std::size_t i = 0; i < m; ++i)
                            if (s[i] == commande) r = (double)j;
                        q += m + 1;
                    }
                } else if (commande + c[1] >= 1 && commande + c[1] <= (double)donnees) {
                    r = commande + c[1];
                }
                if (r == 0) {
                    if (c[4] > 0) return 0;   // le simulateur le signale
                    r = (double)donnees + plus;
                }
                const Operande e = entree(k, 1 + (std::size_t)r);
                if (!w || !convient(e, w)) return 0;
                POUR y[i] = e[i];
                return 1;
            }
            case 62:
            case 65: {
                if (code == 65 && sub == 2) return 0;
                std::size_t pos = 0;
                for (std::size_t j = 1; j <= rang(kNIn, k); ++j) {
                    const Operande e = entree(k, j);
                    if (!e.p || pos + e.n > w) return 0;
                    for (std::size_t i = 0; i < e.n; ++i) y[pos++] = e.p[i];
                }
                return pos == w ? 1 : 0;
            }
            case 63: {
                const std::size_t n = rang(kNOut, k), pd = rang(kPd, k);
                const double* c = parametres(p, 2 * n);
                if (!c || !u.p) return 0;
                for (std::size_t j = 0; j < n; ++j) {
                    const std::size_t oa = rang(kPoA, pd - 1 + j), ob = rang(kPoB, pd - 1 + j);
                    const std::size_t da = (std::size_t)c[2 * j], db = (std::size_t)c[2 * j + 1];
                    if (da < 1 || db < da || db > u.n || ob - oa != db - da || ob > nV_) return 0;
                    for (std::size_t i = 0; i <= ob - oa; ++i) v_[oa - 1 + i] = u.p[da - 1 + i];
                }
                return 2;
            }
            case 64: {
                const double* c = parametres(p, 1);
                if (!c || !w || !u.p || (std::size_t)*c != w) return 0;
                c = parametres(p + 1, w);
                if (!c) return 0;
                POUR if (c[i] < 1 || c[i] > (double)u.n) return 0;
                POUR y[i] = u.p[(std::size_t)c[i] - 1];
                return 1;
            }
            case 66:
            case 82:
                if (!w || !convient(u, w)) return 0;
                POUR y[i] = u[i];
                return 1;
            case 68: {
                const double* c = parametres(p, 1);
                if (!c) return 0;
                const std::size_t pd = rang(kPd, k);
                for (std::size_t j = 0; j < (std::size_t)*c; ++j) {
                    const std::size_t oa = rang(kPoA, pd - 1 + j), ob = rang(kPoB, pd - 1 + j);
                    const Operande e = entree(k, j + 1);
                    if (oa < 1 || ob < oa || ob > nV_ || !convient(e, ob - oa + 1)) return 0;
                    const double seul = e.p[0];
                    for (std::size_t i = 0; i <= ob - oa; ++i)
                        v_[oa - 1 + i] = e.n == 1 ? seul : e.p[i];
                }
                if (majeur_ && rang(kTenue, k) > 0) {
                    double* s = etatsAEcrire(rang(kTenue, k), w);
                    if (!s) return 0;
                    std::copy_n(v_ + a - 1, w, s);
                }
                return 2;
            }
            case 69: {
                if (!majeur_) return 2;
                const double* c = parametres(p, 3);
                if (!c || c[0] < 1 || c[0] > (double)n_[kZA] || c[1] < 1) return 0;
                const std::size_t largeur = (std::size_t)c[1];
                // c[2] : le rang de l'ecrivain quand la memoire se journalise,
                // qui garde alors son dernier ecrivain et le compte des ecritures
                const bool journal = c[2] > 0;
                double* s = etatsAEcrire(rang(kZA, (std::size_t)c[0] - 1),
                                         largeur + (journal ? 2 : 0));
                if (!s || !convient(u, largeur)) return 0;
                for (std::size_t i = 0; i < largeur; ++i) s[i] = u[i] + 0.0;
                if (journal) {
                    s[largeur] = c[2];
                    s[largeur + 1] += 1;
                }
                return 2;
            }
            case 71: {
                const double* s = etats(z, 2 + w);
                if (!w || !s || !convient(u, w)) return 0;
                const double dt = fixe_ ? h_ : t - s[1];
                POUR y[i] = s[0] == 0 ? 0 : (u[i] - s[2 + i]) / dt;
                return 1;
            }
            case 72:
            case 73:
            case 74: {
                static const double zero = 0;
                const std::size_t xa = rang(kXA, k), xb = rang(kXB, k);
                const double* c = parametres(p, 1);
                if (!c || !w || (xa > 0 && (xb > nx_ || xb < xa))) return 0;
                if ((std::size_t)*c != (xa > 0 ? xb - xa + 1 : 0)) return 0;
                const Operande e = t_[kDirect][k] != 0 ? u : Operande{&zero, 1};
                return sortieEtat(p, xa > 0 ? x_ + xa - 1 : nullptr, e, w) ? 1 : 0;
            }
            case 75: {
                const double* c = parametres(p, 1);
                if (!c || !w) return 0;
                if (c[0] == 0) {
                    if (!convient(u, w)) return 0;
                    POUR y[i] = u[i];
                    return 1;
                }
                return fixe_ && retardPur(p, z, w) ? 1 : 0;
            }
            case 79: {
                const double* c = parametres(p, 1);
                // le bloc relit sa propre sortie : une conversion refaite
                // la compterait deux fois
                if (!c || !w || !convient(u, w) || t_[kCast][k] != 0) return 0;
                POUR y[i] = c[0] != 0 ? u[i] : v_[a - 1 + i] + u[i];
                return 1;
            }
            case 80: {
                const double* c = parametres(p, 1);
                if (!c || !w) return 0;
                if (c[0] == 0) {
                    if (!convient(u, w)) return 0;
                    POUR y[i] = u[i];
                    return 1;
                }
                const double* s = etats(z, 1);
                if (t_[kRetardAvance][k] != 0 || !s || s[0] < 1) return 0;
                s = etats(z + 1 + ((std::size_t)s[0] - 1) * w, w);
                if (!s) return 0;
                POUR y[i] = s[i];
                return 1;
            }
            case 81: {
                const double* s = etats(z, w);
                if (!w || !s) return 0;
                POUR y[i] = s[i];
                return 1;
            }
            case 83: {
                const double* c = parametres(p, 3 + 2 * w);
                const double* s = etats(z, w);
                if (!w || !c || !s || entier(kNOut, k) > 1) return 0;
                const int methode = (int)c[1];
                if (methode != 1 && !convient(u, w)) return 0;
                POUR {
                    double r = s[i];
                    if (methode == 2) r = s[i] + c[0] * u[i];
                    else if (methode != 1) r = s[i] + c[0] * u[i] / 2;
                    if (c[2] != 0) r = plusPetit(plusGrand(r, c[3 + w + i]), c[3 + i]);
                    y[i] = r;
                }
                return 1;
            }
            case 84:
            case 85: return w && u.n == w && sortieFiltre(p, z, u, w) ? 1 : 0;
            case 86: {
                static const double zero = 0;
                const double* c = parametres(p, 1);
                if (!c || !w) return 0;
                const std::size_t n = (std::size_t)*c;
                const double* s = n ? etats(z, n) : &zero;
                if (!s) return 0;
                const Operande e = t_[kDirect][k] != 0 ? u : Operande{&zero, 1};
                return sortieEtat(p, s, e, w) ? 1 : 0;
            }
            case 87:
            case 89: {
                const double* c = code == 87 ? parametres(p, w) : nullptr;
                const double* s = etats(z, w);
                if (!w || !s || !convient(u, w) || (code == 87 && !c)) return 0;
                POUR y[i] = c ? c[i] * u[i] - s[i] : u[i] - s[i];
                return 1;
            }
            case 88: {
                const double* c = parametres(p, 3);
                if (!c || !u.p) return 0;
                const std::size_t n = (std::size_t)c[0];
                const double* s = etats(z, n);
                if (!s || w != n + (c[2] != 0 ? 1 : 0)) return 0;
                for (std::size_t i = 0; i < n; ++i) y[i] = s[i];
                if (c[2] != 0) y[n] = u.p[0];
                if (c[1] != 0) std::reverse(y, y + w);
                return 1;
            }
            case 96: {
                // une assertion qui tient ; celle qui tombe, le simulateur la dit
                const double* c = parametres(p, 3);
                if (!c) return 0;
                return c[0] == 0 || !majeur_ || tient(k, p, (int)c[2]) ? 2 : 0;
            }
            case 95: {
                if (!u.p || nZ_ < 1) return 0;
                for (std::size_t i = 0; i < u.n; ++i)
                    if (u.p[i] != 0) *etatsAEcrire(1, 1) = 1;
                return 2;
            }
            case 112: {
                const double* c = parametres(p, 1);
                if (!c || !w) return 0;
                const std::size_t nIn = (std::size_t)*c;
                c = parametres(p, 1 + w + nIn);
                if (!c) return 0;
                POUR y[i] = v_[a - 1 + i];
                bool ecrit = false;
                for (std::size_t j = 1; j <= nIn; ++j) {
                    const std::size_t g = (std::size_t)c[w + j];
                    if (g > n_[kOA]) return 0;
                    if (g != 0 && v_[rang(kOA, g - 1) - 1] == 0) continue;
                    const Operande e = entree(k, j);
                    if (!convient(e, w)) return 0;
                    POUR y[i] = e[i] + 0.0;
                    ecrit = true;
                }
                return ecrit ? 1 : 2;
            }
            case 113: return garde(k, p, z, y) && w == 1 ? 1 : 0;
            case 118: {
                if (!w) return 0;
                if (sub == 1) {
                    if (!convient(u, w)) return 0;
                    POUR y[i] = u[i];
                    return 1;
                }
                const double* c = parametres(p, 2);
                const double* s = etats(z, 2 * w);
                if (!c || !s) return 0;
                const bool lent = estInstant(t, c[0], c[1]);
                POUR y[i] = lent ? s[w + i] : s[i];
                return 1;
            }
            case 120: {
                const double* c = parametres(p, 3);
                if (!c || !w || !convient(u, w)) return 0;
                const double lignes = c[1], colonnes = c[0] == 1 ? 1 : c[2];
                const double* table = lignes * colonnes >= 1
                                          ? parametres(p + 3, (std::size_t)(lignes * colonnes))
                                          : nullptr;
                const Operande e = c[0] == 1 ? u : entree(k, 2);
                if (!table || !convient(e, w)) return 0;
                POUR {
                    double r = plusPetit(plusGrand(std::floor(u[i]), 0), lignes - 1);
                    if (c[0] != 1)
                        r = r + plusPetit(plusGrand(std::floor(e[i]), 0), colonnes - 1) * lignes;
                    y[i] = table[(std::size_t)r];
                }
                return 1;
            }
            case 121: {
                const double* c = parametres(p, 1);
                if (!c || u.n != w || !w) return 0;
                const std::size_t n = (std::size_t)*c;
                c = parametres(p, 1 + 2 * n);
                if (!c) return 0;
                POUR y[i] = u.p[i];
                for (std::size_t j = 1; j <= n; ++j) {
                    const std::size_t debut = (std::size_t)c[2 * j - 1];
                    const std::size_t largeur = (std::size_t)c[2 * j];
                    const Operande e = entree(k, 1 + j);
                    if (debut < 1 || debut + largeur - 1 > w || !convient(e, largeur)) return 0;
                    for (std::size_t i = 0; i < largeur; ++i) y[debut - 1 + i] = e[i];
                }
                return 1;
            }
            case 122: {
                std::size_t q = p;
                for (std::size_t j = 0; j < rang(kNOut, k); ++j) {
                    const std::size_t oa = rang(kPoA, rang(kPd, k) - 1 + j);
                    const std::size_t ob = rang(kPoB, rang(kPd, k) - 1 + j);
                    const double* c = parametres(q, ob - oa + 1);
                    if (!c || ob > nV_) return 0;
                    for (std::size_t i = 0; i <= ob - oa; ++i) v_[oa - 1 + i] = c[i];
                    q += ob - oa + 1;
                }
                return 2;
            }
            default: return 0;
        }
    }

    // Ce que vérifie une assertion (VERIFIE) : que son entrée ne s'annule
    // pas, ou que le signal reste dans ses bornes, réglées ou reçues.
    bool tient(std::size_t k, std::size_t p, int genre) const {
        const Operande premiere = entree(k, 1);
        if (!premiere.p) return false;
        if (genre == 0) {
            for (std::size_t i = 0; i < premiere.n; ++i)
                if (premiere.p[i] == 0) return false;
            return true;
        }
        Operande u = premiere, bas, haut;
        bool minInclus = false, maxInclus = false;
        if (genre >= 1 && genre <= 4) {
            const double* c = parametres(p, 7);
            if (!c) return false;
            minInclus = c[3] != 0;
            maxInclus = c[4] != 0;
            bas.n = (std::size_t)c[5];
            bas.p = bas.n ? parametres(p + 6, bas.n) : nullptr;
            c = parametres(p + 6 + bas.n, 1);
            if (!c) return false;
            haut.n = (std::size_t)*c;
            haut.p = haut.n ? parametres(p + 7 + bas.n, haut.n) : nullptr;
        } else if (genre == 5 || genre == 8) {
            haut = premiere;
            u = entree(k, 2);
            bas = entree(k, 3);
            minInclus = maxInclus = genre == 8;
        } else {
            u = entree(k, 2);
            (genre == 6 ? bas : haut) = premiere;
        }
        const bool parBas = genre != 3 && genre != 7, parHaut = genre != 2 && genre != 6;
        const std::size_t n = std::max(u.n, std::max(parBas ? bas.n : 1, parHaut ? haut.n : 1));
        if (!convient(u, n) || (parBas && !convient(bas, n)) || (parHaut && !convient(haut, n)))
            return false;
        for (std::size_t i = 0; i < n; ++i) {
            bool ok;
            if (genre == 4 || genre == 8)   // hors de l'intervalle
                ok = u[i] < bas[i] || (minInclus && u[i] == bas[i]) || u[i] > haut[i] ||
                     (maxInclus && u[i] == haut[i]);
            else
                ok = (!parBas || u[i] > bas[i] || (minInclus && u[i] == bas[i])) &&
                     (!parHaut || u[i] < haut[i] || (maxInclus && u[i] == haut[i]));
            if (!ok) return false;
        }
        return true;
    }

    // Le tirage suivant (MATLIBRE_SL_HASARD) : Park et Miller, Box et Muller.
    static void tirer(double* s, std::size_t w, bool gaussien, const double* un, const double* deux,
                      double signeUn) {
        const double m = 2147483647, pi = 3.14159265358979323846;
        for (std::size_t i = 0; i < w; ++i) {
            double e = modulo(16807 * s[i], m);
            const double u1 = e / m, a = signeUn < 0 ? -un[i] : un[i];
            if (gaussien) {
                e = modulo(16807 * e, m);
                const double u2 = e / m;
                s[w + i] = a + std::sqrt(deux[i]) * std::sqrt(-2 * std::log(u1)) *
                                   std::cos(2 * pi * u2);
            } else {
                s[w + i] = a + (deux[i] - a) * u1;
            }
            s[i] = e;
        }
    }

    // La garde d'un sous-système conditionnel (GARDEACTIVE).
    bool garde(std::size_t k, std::size_t p, std::size_t z, double* y) const {
        const double* c = parametres(p, 3);
        if (!c) return false;
        bool active = true;
        std::size_t r = 0;
        if (c[0] != 0) {
            const Operande u = entree(k, ++r);
            if (!u.p) return false;
            active = false;
            for (std::size_t i = 0; i < u.n; ++i) active = active || u.p[i] > 0;
        }
        const int front = (int)c[1];
        if (front > 0) {
            const Operande u = entree(k, ++r);
            if (!u.p) return false;
            bool declenche = false;
            if (front == 4) {
                for (std::size_t i = 0; i < u.n; ++i) declenche = declenche || u.p[i] != 0;
            } else {
                const double* s = etats(z, 1);
                if (!s) return false;
                if (s[0] != 0) {
                    s = etats(z, 2 + u.n);
                    if (!s) return false;
                    for (std::size_t i = 0; i < u.n; ++i) {
                        const double avant = s[2 + i], v = u.p[i];
                        const bool monte = (avant < 0 && v >= 0) || (avant == 0 && v > 0);
                        const bool descend = (avant > 0 && v <= 0) || (avant == 0 && v < 0);
                        declenche = declenche || (front != 2 && monte) || (front != 1 && descend);
                    }
                }
            }
            active = active && declenche;
        }
        if (c[2] != 0) {
            const Operande u = entree(k, 1);
            if (!u.p) return false;
            active = u.p[0] != 0;
        }
        y[0] = active;
        return true;
    }

    bool retardPur(std::size_t p, std::size_t z, std::size_t w) {
        const double* c = parametres(p, 2 + w);
        const double* s = etats(z, 1);
        if (!c || !s) return false;
        const double retard = c[0], longueur = c[1], pousses = s[0];
        double q = (t_t - retard - tDebut_) / h_;
        const double qr = arrondir(q);
        if (std::fabs(q - qr) < 1e-9) q = qr;
        if (q < 0 || pousses == 0) {
            POUR y_[i] = c[2 + i];
            return true;
        }
        double j0 = std::floor(q);
        const double f = q - j0, recent = pousses - 1;
        const auto echantillon = [&](double j) {
            return etats(z + 1 + (std::size_t)modulo(j, longueur) * w, w);
        };
        if (j0 >= recent) {
            const double* e = echantillon(recent);
            if (!e) return false;
            POUR y_[i] = e[i];
            return true;
        }
        j0 = plusGrand(j0, pousses - longueur);
        const double* e = echantillon(j0);
        const double* suivant = f > 0 ? echantillon(j0 + 1) : e;
        if (!e || !suivant) return false;
        POUR y_[i] = f > 0 ? (1 - f) * e[i] + f * suivant[i] : e[i];
        return true;
    }

    bool sortieFiltre(std::size_t p, std::size_t z, Operande u, std::size_t w) {
        const double* c = parametres(p, 2);
        if (!c) return false;
        const std::size_t m = (std::size_t)c[0];
        const double b0 = c[1];
        if (m == 0) {
            POUR y_[i] = b0 * u.p[i];
            return true;
        }
        c = parametres(p, 3 + 2 * m);
        const double* s = etats(z, m * w);
        if (!c || !s) return false;
        std::vector<double> parB;
        if (!produit(c + 2, 1, (int)m, s, (int)m, (int)w, parB)) return false;
        if (b0 != 0) {
            if (!produit(c + 3 + m, 1, (int)m, s, (int)m, (int)w, autre_)) return false;
            POUR y_[i] = b0 * (u.p[i] - autre_[i]) + parB[i];
        } else {
            POUR y_[i] = parB[i];
        }
        return true;
    }

    bool deriver(std::size_t k, double* dx, const Valeur& satures) {
        const std::size_t xa = rang(kXA, k), xb = rang(kXB, k), p = rang(kPA, k);
        const Operande u = entree(k, 1);
        if (xa < 1 || xb < xa || xb > nx_ || !u.p) return false;
        const std::size_t n = xb - xa + 1;
        double* d = dx + xa - 1;
        const double* s = x_ + xa - 1;
        switch (entier(kCode, k)) {
            case 70: {
                const double* c = parametres(p, 2 * n + 2);
                if (!c || c[2 * n + 1] == 5 || !convient(u, n)) return false;
                if (c[0] == 0) {
                    for (std::size_t i = 0; i < n; ++i) d[i] = u[i];
                    return true;
                }
                if (!satures.re.empty() && satures.re.size() != nx_) return false;
                for (std::size_t i = 0; i < n; ++i) {
                    double r = u[i] + 0.0;
                    if (!satures.re.empty()) {
                        if (satures.re[xa - 1 + i] != 0) r = 0;
                    } else {
                        if (s[i] >= c[1 + i] && r > 0) r = 0;
                        if (s[i] <= c[1 + n + i] && r < 0) r = 0;
                    }
                    d[i] = r;
                }
                return true;
            }
            case 72:
            case 73:
            case 74: {
                const double* c = parametres(p, 1);
                return c && (std::size_t)*c == n && deriveeEtat(p, s, u, d);
            }
            case 76: {
                const std::size_t w = n / 2;
                const double* c = parametres(p, 4 * w);
                if (!c || !convient(u, w)) return false;
                POUR {
                    d[i] = c[w + i] * u[i];
                    d[w + i] = c[3 * w + i] * (c[2 * w + i] * u[i] - s[w + i]);
                }
                return true;
            }
            default: return false;
        }
    }

    bool avancer(std::size_t k) {
        const std::size_t p = rang(kPA, k), z = rang(kZA, k), a = rang(kOA, k), b = rang(kOB, k);
        const std::size_t w = a >= 1 && b >= a && b <= nV_ ? b - a + 1 : 0;
        const Operande u = entree(k, 1);
        const int code = entier(kCode, k);
        if (!w || !u.p) return false;
        const double* sortie = v_ + a - 1;
        switch (code) {
            case 10:
            case 11: {
                const double* c = parametres(p, 1 + 2 * w);
                double* s = etatsAEcrire(z, 2 * w);
                if (!c || !s) return false;
                const bool gaussien = c[0] != 0;
                if (gaussien)   // une variance négative ferait un complexe
                    POUR if (!(c[1 + w + i] >= 0)) return false;
                tirer(s, w, gaussien, c + 1, c + 1 + w, 1);
                return true;
            }
            case 18: {
                const double* c = parametres(p, w);
                double* s = etatsAEcrire(z, 2 * w);
                if (!c || !s) return false;
                tirer(s, w, false, c, c, -1);
                return true;
            }
            case 113: {
                const double* c = parametres(p, 5);
                if (!c) return false;
                const std::size_t largeur = c[4] > 0 ? (std::size_t)c[4] : 0;
                double* s = etatsAEcrire(z, 2 + largeur);
                if (!s) return false;
                const Operande front = entree(k, 1 + (std::size_t)(c[0] != 0));
                if (largeur && front.n != largeur) return false;
                const double* f = parametres(p + 5, 1);
                if (!f) return false;
                if (*f != 0) {
                    const double* l = parametres(p + 6, 1);
                    const std::size_t n = l ? (std::size_t)*l : 0;
                    const Operande e = entree(k, 1 + (std::size_t)(c[0] != 0) +
                                                     (std::size_t)(c[1] > 0) +
                                                     (std::size_t)(c[2] != 0));
                    double* d = etatsAEcrire(z + 2 + largeur, n);
                    if (!n || e.n != n || !d) return false;
                    for (std::size_t i = 0; i < n; ++i) d[i] = e.p[i];
                }
                s[0] = 1;
                s[1] = sortie[0];
                for (std::size_t i = 0; i < largeur; ++i) s[2 + i] = front.p[i];
                return true;
            }
            case 16:
            case 19: {
                const double* c = parametres(p, 1);
                double* s = etatsAEcrire(z, 1);
                if (!c || !s) return false;
                s[0] = modulo(s[0] + 1, c[0]);
                return true;
            }
            case 17: {
                const double* c = parametres(p, 1);
                double* s = etatsAEcrire(z, 1);
                if (!c || !s) return false;
                s[0] = s[0] >= c[0] ? 0 : s[0] + 1;
                return true;
            }
            case 42: {
                const double* c = parametres(p, 4 * w);
                double* s = etatsAEcrire(z, w);
                if (!c || !s || !convient(u, w)) return false;
                POUR s[i] = modeRelais(c, w, i, u[i], s[i]);
                return true;
            }
            case 44: {
                double* s = etatsAEcrire(z, 2 + w);
                if (!s) return false;
                s[0] = 1;
                s[1] = t_t;
                POUR s[2 + i] = sortie[i];
                return true;
            }
            case 45: {
                const double* c = parametres(p, w);
                double* s = etatsAEcrire(z, 1 + w);
                if (!c || !s || !convient(u, w)) return false;
                s[0] = 1;
                POUR s[1 + i] = u[i] - c[i];
                return true;
            }
            case 46: {
                double* s = etatsAEcrire(z, w);
                if (!s) return false;
                POUR s[i] = sortie[i];
                return true;
            }
            case 54:
            case 55:
            case 56:
            case 81:
            case 89: {
                double* s = etatsAEcrire(z, w);
                if (!s || !convient(u, w)) return false;
                POUR s[i] = u[i];
                return true;
            }
            case 57: {
                double* s = etatsAEcrire(z, 1);
                if (!s) return false;
                s[0] = 1;
                return true;
            }
            case 71: {
                double* s = etatsAEcrire(z, 2 + u.n);
                if (!s) return false;
                s[0] = 1;
                s[1] = t_t;
                for (std::size_t i = 0; i < u.n; ++i) s[2 + i] = u.p[i];
                return true;
            }
            case 75: {
                const double* c = parametres(p, 2);
                double* s = etatsAEcrire(z, 1);
                if (!fixe_ || !c || !s || !convient(u, w)) return false;
                double* e = etatsAEcrire(z + 1 + (std::size_t)modulo(s[0], c[1]) * w, w);
                if (!e) return false;
                POUR e[i] = u[i];
                s[0] = s[0] + 1;
                return true;
            }
            case 80: {
                const double* c = parametres(p, 1);
                double* s = etatsAEcrire(z, 1);
                if (t_[kRetardAvance][k] != 0 || !c || !s || s[0] < 1 || !convient(u, w))
                    return false;
                double* e = etatsAEcrire(z + 1 + ((std::size_t)s[0] - 1) * w, w);
                if (!e) return false;
                POUR e[i] = u[i];
                s[0] = modulo(s[0], c[0]) + 1;
                return true;
            }
            case 83: {
                const double* c = parametres(p, 3 + 2 * w);
                double* s = etatsAEcrire(z, w);
                if (!c || !s || !convient(u, w)) return false;
                const int methode = (int)c[1];
                POUR {
                    double r = methode == 1 ? s[i] + c[0] * u[i]
                             : methode == 2 ? sortie[i] : sortie[i] + c[0] * u[i] / 2;
                    if (c[2] != 0) r = plusPetit(plusGrand(r, c[3 + w + i]), c[3 + i]);
                    s[i] = r;
                }
                return true;
            }
            case 84:
            case 85: {
                const double* c = parametres(p, 1);
                if (!c) return false;
                const std::size_t m = (std::size_t)*c, n = u.n;
                if (m == 0) return true;
                c = parametres(p, 3 + 2 * m);
                double* s = etatsAEcrire(z, m * n);
                if (!c || !s || !produit(c + 3 + m, 1, (int)m, s, (int)m, (int)n, autre_))
                    return false;
                for (std::size_t j = 0; j < n; ++j) {
                    double* e = s + j * m;
                    for (std::size_t i = m - 1; i > 0; --i) e[i] = e[i - 1];
                    e[0] = u.p[j] - autre_[j];
                }
                return true;
            }
            case 86: {
                const double* c = parametres(p, 1);
                if (!c) return false;
                const std::size_t n = (std::size_t)*c;
                if (n == 0) return true;
                double* s = etatsAEcrire(z, n);
                if (!s) return false;
                std::vector<double> suivant(n);
                if (!deriveeEtat(p, s, u, suivant.data())) return false;
                std::copy(suivant.begin(), suivant.end(), s);
                return true;
            }
            case 87: {
                const double* c = parametres(p, w);
                double* s = etatsAEcrire(z, w);
                if (!c || !s || !convient(u, w)) return false;
                POUR s[i] = c[i] * u[i];
                return true;
            }
            case 88: {
                const double* c = parametres(p, 1);
                const std::size_t n = c ? (std::size_t)*c : 0;
                double* s = n ? etatsAEcrire(z, n) : nullptr;
                if (!s) return false;
                for (std::size_t i = 0; i + 1 < n; ++i) s[i] = s[i + 1];
                s[n - 1] = u.p[0];
                return true;
            }
            case 118: {
                const double* c = parametres(p, 2);
                double* s = etatsAEcrire(z, 2 * w);
                if (!c || !s || !convient(u, w)) return false;
                if (estInstant(t_t, c[0], c[1]))
                    POUR {
                        s[i] = s[w + i];
                        s[w + i] = u[i];
                    }
                return true;
            }
            default: return false;
        }
    }
#undef POUR
#undef PARAMETRES
#undef ETATS
};

std::size_t rangDe(const Valeur& v) {
    const double r = v.scal();
    if (!(r >= 1)) erreur("Simulink:natif:Rang", "matlibre_sl_natif: the position must be at least 1.");
    return (std::size_t)r;
}

FONCTION(fnNatif) {
    (void)nargout;
    exigerArguments(args, 6, 40, "matlibre_sl_natif");
    const std::string action = args[0].versTexte();
    if (action == "pasfixes") return pasFixes(it, args);
    if (action == "pasvariables") return pasVariables(it, args);
    Moteur moteur(it, args[1], args[2]);
    if (action == "passe") {
        exigerArguments(args, 11, 11, "matlibre_sl_natif");
        Valeur V = std::move(args[5]), Z = std::move(args[6]);
        const std::size_t ici = moteur.passe(args[3], rangDe(args[4]), V, Z, args[7],
                                             args[8].scal(), args[9].vrai(), args[10]);
        return {std::move(V), std::move(Z), Valeur::scalaire((double)ici)};
    }
    if (action == "derivees") {
        exigerArguments(args, 8, 8, "matlibre_sl_natif");
        Valeur dx = std::move(args[4]);
        const std::size_t ici = moteur.derivees(rangDe(args[3]), dx, args[5], args[6], args[7]);
        return {std::move(dx), Valeur::scalaire((double)ici)};
    }
    if (action == "majs") {
        exigerArguments(args, 8, 8, "matlibre_sl_natif");
        Valeur Z = std::move(args[5]);
        const std::size_t ici = moteur.majs(rangDe(args[3]), args[4], Z, args[6].scal(), args[7]);
        return {std::move(Z), Valeur::scalaire((double)ici)};
    }
    erreur("Simulink:natif:Action", "matlibre_sl_natif: unknown action '" + action + "'.");
}

}  // namespace

std::unique_ptr<simulink::Passe> simulink::nouvellePasse(Interpreteur& it, const Valeur& tables,
                                                         const Valeur& parametres) {
    return std::make_unique<Moteur>(it, tables, parametres);
}

void enregistrerSimulinkNatif(Interpreteur& it) {
    it.enregistrer("matlibre_sl_natif", fnNatif, "math",
                   "matlibre_sl_natif  Les blocs arithmetiques d'un schema-bloc.");
}

}  // namespace matlibre
