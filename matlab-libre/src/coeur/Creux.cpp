#include "matlibre/Creux.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <functional>
#include <memory>
#include <set>
#include <sstream>

#include "matlibre/AlgebreLineaire.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {

Valeur assurerDense(const Valeur& v) {
    if (!v.estCreux()) return v;
    return denseDepuisCreux(v);
}

Valeur creuxVide(int m, int n) {
    Valeur s;
    s.classe = Classe::Double;
    s.dims = {std::max(0, m), std::max(0, n)};
    s.creux = std::make_shared<DonneesCreuses>();
    s.creux->debutColonne.assign((std::size_t)std::max(0, n) + 1, 0);
    return s;
}

// Un creux range ses lignes et le compte de ses non-nuls sur des « int ».
[[noreturn]] static void creuxTropGrand() {
    erreur("MATLAB:pmaxsize", "Maximum variable size allowed by the program is exceeded.");
}

static int tailleCreuse(double n) {
    if (n > (double)INT_MAX) creuxTropGrand();
    return (int)n;
}

static bool classeCreuse(const Valeur& v) {
    return v.classe == Classe::Double || v.classe == Classe::Logique;
}

static const double* imaginaires(const DonneesCreuses& c) {
    return c.imaginaire.empty() ? nullptr : c.imaginaire.data();
}

namespace {

// Une matrice creuse qui se remplit colonne après colonne, chaque colonne
// par lignes croissantes ; les zéros posés ne se rangent pas.
class Batisseur {
public:
    Batisseur(int m, int n, Classe classe, bool complexe)
        : s_(creuxVide(m, n)), complexe_(complexe) {
        s_.classe = classe;
    }
    void reserver(std::size_t n) {
        s_.creux->ligne.reserve(n);
        s_.creux->valeur.reserve(n);
        if (complexe_) s_.creux->imaginaire.reserve(n);
    }
    void poser(int i, double re, double im = 0) {
        if (re == 0 && im == 0) return;
        s_.creux->ligne.push_back(i);
        s_.creux->valeur.push_back(re);
        if (complexe_) s_.creux->imaginaire.push_back(im);
    }
    // L'élément P d'une autre, à la ligne I.
    void copier(const DonneesCreuses& c, int p, int i) {
        poser(i, c.valeur[(std::size_t)p],
              c.imaginaire.empty() ? 0.0 : c.imaginaire[(std::size_t)p]);
    }
    void finColonne() {
        if (s_.creux->ligne.size() > (std::size_t)INT_MAX) creuxTropGrand();
        s_.creux->debutColonne[(std::size_t)++j_] = (int)s_.creux->ligne.size();
    }
    // Comme « compacter » : un complexe sans partie imaginaire est réel.
    Valeur finir() {
        auto& im = s_.creux->imaginaire;
        if (std::all_of(im.begin(), im.end(), [](double x) { return x == 0; })) im.clear();
        return std::move(s_);
    }

private:
    Valeur s_;
    bool complexe_;
    int j_ = 0;
};

}  // namespace

static bool complexeCreux(const Valeur& v) {
    return v.estCreux() ? !v.creux->imaginaire.empty() : v.estComplexe();
}

Valeur creuxDepuisDense(const Valeur& d, double tolerance) {
    if (d.estCreux()) return d;
    if (d.dims.size() > 2)
        erreur("MATLAB:sparse:ndArray", "N-D arrays cannot be converted to sparse.");
    const int m = d.nlignes(), n = d.ncolonnes();
    const bool complexe = d.estComplexe();
    const Classe classe = d.classe == Classe::Logique ? Classe::Logique : Classe::Double;
    Batisseur b(m, n, classe, complexe);
    std::size_t k = 0;
    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < m; ++i, ++k) {
            const double re = k < d.re.size() ? d.re[k] : 0.0;
            const double im = (complexe && k < d.im.size()) ? d.im[k] : 0.0;
            if (std::fabs(re) <= tolerance && std::fabs(im) <= tolerance) continue;
            b.poser(i, re, im);
        }
        b.finColonne();
    }
    return b.finir();
}

Valeur denseDepuisCreux(const Valeur& s) {
    if (!s.estCreux()) return s;
    const int m = s.nlignes(), n = s.ncolonnes();
    exigerTailleRaisonnable(s.dims);
    Valeur d = Valeur::matrice(m, n);
    d.classe = s.classe;
    const bool complexe = !s.creux->imaginaire.empty();
    if (complexe) d.assurerImaginaire();
    for (int j = 0; j < n; ++j)
        for (int p = s.creux->debutColonne[(std::size_t)j];
             p < s.creux->debutColonne[(std::size_t)j + 1]; ++p) {
            const std::size_t k =
                (std::size_t)s.creux->ligne[(std::size_t)p] + (std::size_t)j * (std::size_t)m;
            d.re[k] = s.creux->valeur[(std::size_t)p];
            if (complexe) d.im[k] = s.creux->imaginaire[(std::size_t)p];
        }
    return d;
}

// « sparse(i,j,v) » : les doublons s'additionnent, et se réunissent par un
// « ou » pour des logiques (« any function (for logical values) »). Les
// triplets se rangent par ligne, puis par colonne : O(nnz + m + n).
Valeur creuxDepuisTriplets(const Valeur& lignes, const Valeur& colonnes,
                           const Valeur& valeurs, int m, int n) {
    const std::size_t nz = std::max({lignes.nelem(), colonnes.nelem(), valeurs.nelem()});
    m = std::max(0, m);
    n = std::max(0, n);
    auto indice = [](const Valeur& v, std::size_t k, int borne) {
        const double x = v.re[v.nelem() == 1 ? 0 : k];
        if (!(x >= 1) || x > (double)borne)
            erreur("MATLAB:sparse:badSubscript", "Index exceeds matrix dimensions in sparse.");
        return (int)x - 1;
    };
    for (const Valeur* v : {&lignes, &colonnes, &valeurs})
        if (v->nelem() != 1 && v->nelem() != nz)
            erreur("MATLAB:sparse:vectorLengthsNotEqual", "Vectors must be the same lengths.");
    const bool complexe = valeurs.estComplexe(), logique = valeurs.classe == Classe::Logique;
    std::vector<int> is(nz), js(nz), ordreLigne(nz), ordre(nz);
    std::vector<std::size_t> parLigne((std::size_t)m + 1, 0), parColonne((std::size_t)n + 1, 0);
    if (nz > (std::size_t)INT_MAX) creuxTropGrand();
    for (std::size_t k = 0; k < nz; ++k) {
        is[k] = indice(lignes, k, m);
        js[k] = indice(colonnes, k, n);
        ++parLigne[(std::size_t)is[k] + 1];
        ++parColonne[(std::size_t)js[k] + 1];
    }
    for (std::size_t i = 0; i < (std::size_t)m; ++i) parLigne[i + 1] += parLigne[i];
    for (std::size_t j = 0; j < (std::size_t)n; ++j) parColonne[j + 1] += parColonne[j];
    const std::vector<std::size_t> fins = parColonne;
    for (std::size_t k = 0; k < nz; ++k) ordreLigne[parLigne[(std::size_t)is[k]]++] = (int)k;
    for (int k : ordreLigne) ordre[parColonne[(std::size_t)js[(std::size_t)k]]++] = k;
    Batisseur b(m, n, logique ? Classe::Logique : Classe::Double, complexe);
    b.reserver(nz);
    for (std::size_t j = 0; j < (std::size_t)n; ++j) {
        for (std::size_t q = fins[j]; q < fins[j + 1];) {
            const int i = is[(std::size_t)ordre[q]];
            double re = 0, im = 0;
            for (; q < fins[j + 1] && is[(std::size_t)ordre[q]] == i; ++q) {
                const std::size_t k = valeurs.nelem() == 1 ? 0 : (std::size_t)ordre[q];
                re += valeurs.re[k];
                if (complexe) im += valeurs.im[k];
            }
            b.poser(i, logique && re != 0 ? 1.0 : re, im);
        }
        b.finColonne();
    }
    return b.finir();
}

// La place de l'élément (i, j) parmi les non-nuls, ou -1.
static int placeCreuse(const DonneesCreuses& c, std::size_t i, std::size_t j) {
    const auto debut = c.ligne.begin() + c.debutColonne[j];
    const auto fin = c.ligne.begin() + c.debutColonne[j + 1];
    const auto p = std::lower_bound(debut, fin, (int)i);
    return p != fin && *p == (int)i ? (int)(p - c.ligne.begin()) : -1;
}

double elementCreux(const Valeur& s, int i, int j) {
    if (!s.estCreux()) {
        std::size_t k = (std::size_t)i + (std::size_t)j * (std::size_t)s.nlignes();
        return k < s.re.size() ? s.re[k] : 0.0;
    }
    const int p = placeCreuse(*s.creux, (std::size_t)i, (std::size_t)j);
    return p < 0 ? 0.0 : s.creux->valeur[(std::size_t)p];
}

std::size_t nombreNonNuls(const Valeur& s) {
    if (s.estCreux()) return s.creux->valeur.size();
    std::size_t n = 0;
    for (std::size_t k = 0; k < s.re.size(); ++k)
        if (s.re[k] != 0 || (!s.im.empty() && s.im[k] != 0)) ++n;
    return n;
}

Valeur valeursNonNulles(const Valeur& s) {
    Valeur v = Valeur::colonne(s.creux->valeur);
    v.dims = {(int)s.creux->valeur.size(), 1};
    if (!s.creux->imaginaire.empty()) v.im = s.creux->imaginaire;
    v.classe = s.classe;
    return v;
}

std::vector<std::size_t> positionsNonNulles(const Valeur& s) {
    std::vector<std::size_t> r;
    r.reserve(s.creux->ligne.size());
    for (std::size_t j = 0; j < (std::size_t)s.ncolonnes(); ++j)
        for (int p = s.creux->debutColonne[j]; p < s.creux->debutColonne[j + 1]; ++p)
            r.push_back((std::size_t)s.creux->ligne[(std::size_t)p] +
                        j * (std::size_t)s.nlignes());
    return r;
}

// Le motif de S avec d'autres valeurs, données par la colonne V.
static Valeur memeMotif(const Valeur& s, const Valeur& v) {
    const DonneesCreuses& c = *s.creux;
    Batisseur b(s.nlignes(), s.ncolonnes(), v.classe, v.estComplexe());
    b.reserver(c.ligne.size());
    for (std::size_t j = 0; j < (std::size_t)s.ncolonnes(); ++j) {
        for (int p = c.debutColonne[j]; p < c.debutColonne[j + 1]; ++p)
            b.poser(c.ligne[(std::size_t)p], v.re[(std::size_t)p],
                    v.im.empty() ? 0.0 : v.im[(std::size_t)p]);
        b.finColonne();
    }
    return b.finir();
}

Valeur transposeeCreuse(const Valeur& a, bool conjuguee) {
    const std::size_t m = (std::size_t)a.nlignes(), n = (std::size_t)a.ncolonnes();
    const DonneesCreuses& c = *a.creux;
    Valeur t = creuxVide((int)n, (int)m);
    t.classe = a.classe;
    DonneesCreuses& r = *t.creux;
    r.ligne.resize(c.ligne.size());
    r.valeur.resize(c.ligne.size());
    r.imaginaire.resize(c.imaginaire.size());
    for (int i : c.ligne) ++r.debutColonne[(std::size_t)i + 1];
    for (std::size_t i = 0; i < m; ++i) r.debutColonne[i + 1] += r.debutColonne[i];
    std::vector<int> libre(r.debutColonne.begin(), r.debutColonne.end() - 1);
    for (std::size_t j = 0; j < n; ++j)
        for (std::size_t p = (std::size_t)c.debutColonne[j]; p < (std::size_t)c.debutColonne[j + 1];
             ++p) {
            const std::size_t q = (std::size_t)libre[(std::size_t)c.ligne[p]]++;
            r.ligne[q] = (int)j;
            r.valeur[q] = c.valeur[p];
            if (!r.imaginaire.empty())
                r.imaginaire[q] = conjuguee ? -c.imaginaire[p] : c.imaginaire[p];
        }
    return t;
}

// Produit matriciel : creux si les deux facteurs le sont, plein si le second
// est plein. Chaque colonne ne visite que les lignes qu'elle touche.
Valeur produitCreux(const Valeur& a, const Valeur& b) {
    const int m = a.nlignes(), n = b.ncolonnes();
    if (a.ncolonnes() != b.nlignes())
        erreur("MATLAB:innerdim", "Incorrect dimensions for matrix multiplication.");
    const DonneesCreuses& ca = *a.creux;
    const double* ia = imaginaires(ca);
    const bool complexe = complexeCreux(a) || complexeCreux(b);
    if (!b.estCreux()) {
        exigerTailleRaisonnable({m, n});
        Valeur r = Valeur::matrice(m, n);
        if (complexe) r.assurerImaginaire();
        double* re = r.re.data();
        double* im = complexe ? r.im.data() : nullptr;
        std::size_t kb = 0;
        for (int j = 0; j < n; ++j, re += m, im += complexe ? m : 0)
            for (std::size_t p = 0; p < (std::size_t)b.nlignes(); ++p, ++kb) {
                const double u = b.re[kb], v = b.im.empty() ? 0.0 : b.im[kb];
                if (u == 0 && v == 0) continue;
                for (std::size_t q = (std::size_t)ca.debutColonne[p];
                     q < (std::size_t)ca.debutColonne[p + 1]; ++q) {
                    const int i = ca.ligne[q];
                    if (!complexe) {
                        re[i] += ca.valeur[q] * u;
                        continue;
                    }
                    const double x = ca.valeur[q], y = ia ? ia[q] : 0.0;
                    re[i] += x * u - y * v;
                    im[i] += x * v + y * u;
                }
            }
        r.compacter();
        return r;
    }
    const DonneesCreuses& cb = *b.creux;
    const double* ib = imaginaires(cb);
    std::vector<double> re((std::size_t)m, 0.0), im(complexe ? (std::size_t)m : 0, 0.0);
    std::vector<int> vueEn((std::size_t)m, -1), touchees;
    Batisseur r(m, n, Classe::Double, complexe);
    for (int j = 0; j < n; ++j) {
        touchees.clear();
        for (std::size_t pb = (std::size_t)cb.debutColonne[(std::size_t)j];
             pb < (std::size_t)cb.debutColonne[(std::size_t)j + 1]; ++pb) {
            const std::size_t p = (std::size_t)cb.ligne[pb];
            const double u = cb.valeur[pb], v = ib ? ib[pb] : 0.0;
            for (std::size_t q = (std::size_t)ca.debutColonne[p];
                 q < (std::size_t)ca.debutColonne[p + 1]; ++q) {
                const std::size_t i = (std::size_t)ca.ligne[q];
                if (vueEn[i] != j) {
                    vueEn[i] = j;
                    touchees.push_back((int)i);
                    re[i] = 0;
                    if (complexe) im[i] = 0;
                }
                const double x = ca.valeur[q], y = ia ? ia[q] : 0.0;
                re[i] += complexe ? x * u - y * v : x * u;
                if (complexe) im[i] += x * v + y * u;
            }
        }
        std::sort(touchees.begin(), touchees.end());
        for (int i : touchees)
            r.poser(i, re[(std::size_t)i], complexe ? im[(std::size_t)i] : 0.0);
        r.finColonne();
    }
    return r.finir();
}

// ------------------------------------------------- opérations terme à terme

static bool nulleEnZero(const Valeur& v) {
    return v.nelem() == 1 && v.scal() == 0 && v.scalIm() == 0;
}

// F appliquée à chaque élément. Quand F(0) vaut 0, seuls les non-nuls
// passent par elle, avec le calcul même du plein ; sinon rend faux.
static bool parNonNuls(const Valeur& s, const std::function<Valeur(const Valeur&)>& f,
                       Valeur& r) {
    Valeur zero = Valeur::scalaire(0);
    zero.classe = s.classe;
    if (!nulleEnZero(f(zero))) return false;
    const Valeur v = f(valeursNonNulles(s));
    if (!classeCreuse(v)) return false;
    r = memeMotif(s, v);
    return true;
}

// Une ligne ou une colonne creuse répétée jusqu'à M x N.
static Valeur etendreCreux(const Valeur& s, int m, int n) {
    if (s.nlignes() == m && s.ncolonnes() == n) return s;
    const DonneesCreuses& c = *s.creux;
    Batisseur b(m, n, s.classe, !c.imaginaire.empty());
    for (int j = 0; j < n; ++j) {
        const std::size_t js = s.ncolonnes() == 1 ? 0 : (std::size_t)j;
        for (int p = c.debutColonne[js]; p < c.debutColonne[js + 1]; ++p) {
            if (s.nlignes() == m) b.copier(c, p, c.ligne[(std::size_t)p]);
            else
                for (int i = 0; i < m; ++i) b.copier(c, p, i);
        }
        b.finColonne();
    }
    return b.finir();
}

// Deux creuses de même taille : F ne voit que les cases où l'une des deux
// porte un non-nul.
static Valeur parReunion(const Valeur& a, const Valeur& b, const FonctionDeux& f, bool& creuse) {
    const DonneesCreuses &ca = *a.creux, &cb = *b.creux;
    const std::size_t n = (std::size_t)a.ncolonnes();
    Valeur motif = creuxVide(a.nlignes(), a.ncolonnes());
    std::vector<double> xr, xi, yr, yi;
    auto prendre = [](const DonneesCreuses& c, int p, bool oui, std::vector<double>& re,
                      std::vector<double>& im) {
        re.push_back(oui ? c.valeur[(std::size_t)p] : 0.0);
        if (!c.imaginaire.empty()) im.push_back(oui ? c.imaginaire[(std::size_t)p] : 0.0);
    };
    for (std::size_t j = 0; j < n; ++j) {
        int p = ca.debutColonne[j], q = cb.debutColonne[j];
        const int finA = ca.debutColonne[j + 1], finB = cb.debutColonne[j + 1];
        while (p < finA || q < finB) {
            const int ia = p < finA ? ca.ligne[(std::size_t)p] : INT_MAX;
            const int ib = q < finB ? cb.ligne[(std::size_t)q] : INT_MAX;
            motif.creux->ligne.push_back(std::min(ia, ib));
            prendre(ca, p, ia <= ib, xr, xi);
            prendre(cb, q, ib <= ia, yr, yi);
            p += ia <= ib;
            q += ib <= ia;
        }
        if (motif.creux->ligne.size() > (std::size_t)INT_MAX) creuxTropGrand();
        motif.creux->debutColonne[j + 1] = (int)motif.creux->ligne.size();
    }
    const Dims forme{(int)xr.size(), 1};
    Valeur x, y;
    x.dims = y.dims = forme;
    x.classe = a.classe;
    y.classe = b.classe;
    x.re = std::move(xr);
    x.im = std::move(xi);
    y.re = std::move(yr);
    y.im = std::move(yi);
    const Valeur v = f(x, y);
    creuse = classeCreuse(v);
    return creuse ? memeMotif(motif, v) : v;
}

static bool tousFinis(const Valeur& v) {
    auto fini = [](double x) { return std::isfinite(x); };
    return std::all_of(v.re.cbegin(), v.re.cend(), fini) &&
           std::all_of(v.im.cbegin(), v.im.cend(), fini);
}

// S.*F et S&F, F pleine de même taille que S, ou une ligne ou une colonne :
// zéro partout où S est nulle, si F n'y porte ni Inf ni NaN.
static Valeur parMotif(const Valeur& s, const Valeur& f, const FonctionDeux& op,
                       bool sEnPremier) {
    const DonneesCreuses& c = *s.creux;
    Valeur y;
    y.classe = f.classe;
    y.dims = {(int)c.ligne.size(), 1};
    std::vector<double> re(c.ligne.size()), im(f.im.empty() ? 0 : c.ligne.size());
    const std::size_t pasI = f.nlignes() == 1 ? 0 : 1;
    const std::size_t pasJ = f.ncolonnes() == 1 ? 0 : (std::size_t)f.nlignes();
    for (std::size_t j = 0; j < (std::size_t)s.ncolonnes(); ++j)
        for (std::size_t p = (std::size_t)c.debutColonne[j]; p < (std::size_t)c.debutColonne[j + 1];
             ++p) {
            const std::size_t k = (std::size_t)c.ligne[p] * pasI + j * pasJ;
            re[p] = f.re[k];
            if (!im.empty()) im[p] = f.im[k];
        }
    y.re = std::move(re);
    y.im = std::move(im);
    const Valeur x = valeursNonNulles(s);
    return memeMotif(s, sEnPremier ? op(x, y) : op(y, x));
}

// Une opération terme à terme dont un opérande au moins est creux. Son
// résultat est creux si les deux le sont ; « for mixed operands, the result is
// full unless the operation preserves sparsity […] S.*F and S&F are sparse »
// (page Sparse Matrix Operations). CONJOINTE dit « .* » et « & ».
Valeur termeATermeCreux(const Valeur& a, const Valeur& b, const FonctionDeux& f,
                        bool conjointe) {
    const bool deux = a.estCreux() && b.estCreux();
    auto enPlein = [&]() {
        Valeur r = f(assurerDense(a), assurerDense(b));
        const bool creuse = (deux || conjointe) && classeCreuse(r) && r.dims.size() == 2;
        return creuse ? creuxDepuisDense(r) : r;
    };
    if (!classeCreuse(a) || !classeCreuse(b) || a.dims.size() > 2 || b.dims.size() > 2)
        return enPlein();
    Valeur r;
    // Un scalaire : F(s, c) pour chaque élément s.
    const bool scalaireA = a.estScalaire() && !(b.estScalaire() && a.estCreux());
    if (scalaireA || b.estScalaire()) {
        const Valeur& s = scalaireA ? b : a;
        const Valeur c = assurerDense(scalaireA ? a : b);
        if (s.estCreux() &&
            parNonNuls(s, [&](const Valeur& x) { return scalaireA ? f(c, x) : f(x, c); }, r))
            return r;
        return enPlein();
    }
    if ((a.estVide() || b.estVide()) && !memeDims(a.dims, b.dims)) return enPlein();
    const int m = std::max(a.nlignes(), b.nlignes()), n = std::max(a.ncolonnes(), b.ncolonnes());
    for (const Valeur* v : {&a, &b})
        if ((v->nlignes() != m && v->nlignes() != 1) ||
            (v->ncolonnes() != n && v->ncolonnes() != 1))
            erreur("MATLAB:sizeDimensionsMustMatch",
                   "Arrays have incompatible sizes for this operation.");
    auto entiere = [&](const Valeur& v) { return v.nlignes() == m && v.ncolonnes() == n; };
    if (conjointe && !(deux && entiere(a) && entiere(b))) {
        const bool motifA = a.estCreux() && entiere(a);
        const Valeur& s = motifA ? a : b;
        if (s.estCreux() && entiere(s)) {
            const Valeur autre = assurerDense(motifA ? b : a);
            if (tousFinis(autre)) return parMotif(s, autre, f, motifA);
        }
    }
    Valeur zeroA = Valeur::scalaire(0), zeroB = zeroA;
    zeroA.classe = a.classe;
    zeroB.classe = b.classe;
    if (!deux || !nulleEnZero(f(zeroA, zeroB))) return enPlein();
    bool creuse = false;
    r = parReunion(etendreCreux(a, m, n), etendreCreux(b, m, n), f, creuse);
    return creuse ? r : enPlein();
}

// « ~S » garde le rangement creux de S, comme toute fonction d'un argument.
Valeur negationCreuse(const Valeur& s) {
    const DonneesCreuses& c = *s.creux;
    for (double x : c.valeur)
        if (std::isnan(x)) return creuxDepuisDense(operationUnaire("~", assurerDense(s)));
    if (!c.imaginaire.empty()) return creuxDepuisDense(operationUnaire("~", assurerDense(s)));
    const int m = s.nlignes(), n = s.ncolonnes();
    const double nombre = (double)m * (double)n - (double)c.ligne.size();
    if (nombre > (double)INT_MAX) creuxTropGrand();
    Batisseur b(m, n, Classe::Logique, false);
    b.reserver((std::size_t)nombre);
    for (std::size_t j = 0; j < (std::size_t)n; ++j) {
        int p = c.debutColonne[j];
        for (int i = 0; i < m; ++i) {
            if (p < c.debutColonne[j + 1] && c.ligne[(std::size_t)p] == i) ++p;
            else b.poser(i, 1);
        }
        b.finColonne();
    }
    return b.finir();
}

// ------------------------------------------------ lecture, écriture, collage

// Les mêmes éléments, dans le même ordre, sous la forme M x N.
static Valeur reformerCreux(const Valeur& s, double m, double n) {
    Batisseur b(tailleCreuse(m), tailleCreuse(n), s.classe, complexeCreux(s));
    const DonneesCreuses& c = *s.creux;
    b.reserver(c.ligne.size());
    double j = 0;
    for (std::size_t js = 0; js < (std::size_t)s.ncolonnes(); ++js)
        for (int p = c.debutColonne[js]; p < c.debutColonne[js + 1]; ++p) {
            const double k = (double)c.ligne[(std::size_t)p] + (double)js * (double)s.nlignes();
            for (; (j + 1) * m <= k; ++j) b.finColonne();
            b.copier(c, p, (int)(k - j * m));
        }
    for (; j < n; ++j) b.finColonne();
    return b.finir();
}

// Les lignes et les colonnes demandées, dans l'ordre demandé et avec leurs
// répétitions ; un pointeur nul les prend toutes.
Valeur extraireCreux(const Valeur& s, const std::vector<std::size_t>* lignes,
                     const std::vector<std::size_t>* colonnes) {
    const DonneesCreuses& c = *s.creux;
    const std::size_t m = (std::size_t)s.nlignes();
    const std::size_t nr = lignes ? lignes->size() : m;
    const std::size_t nc = colonnes ? colonnes->size() : (std::size_t)s.ncolonnes();
    Batisseur b(tailleCreuse((double)nr), tailleCreuse((double)nc), s.classe, complexeCreux(s));
    // Peu de lignes : chacune se cherche dans sa colonne.
    const bool chercher = lignes && (double)nr * (double)nc <= (double)m + (double)c.ligne.size();
    const bool croissantes = !lignes || std::is_sorted(lignes->begin(), lignes->end());
    // Sinon, où va chaque ligne de S : les places suite[tete[i]] et suivantes.
    std::vector<int> tete, suite;
    if (lignes && !chercher) {
        tete.assign(m + 1, 0);
        suite.resize(nr);
        for (std::size_t i : *lignes) ++tete[i + 1];
        for (std::size_t i = 0; i < m; ++i) tete[i + 1] += tete[i];
        std::vector<int> libre(tete.begin(), tete.end() - 1);
        for (std::size_t k = 0; k < nr; ++k) suite[(std::size_t)libre[(*lignes)[k]]++] = (int)k;
    }
    std::vector<std::pair<int, int>> trouves;
    for (std::size_t k = 0; k < nc; ++k) {
        const std::size_t j = colonnes ? (*colonnes)[k] : k;
        if (!lignes) {
            for (int p = c.debutColonne[j]; p < c.debutColonne[j + 1]; ++p)
                b.copier(c, p, c.ligne[(std::size_t)p]);
        } else if (chercher) {
            for (std::size_t i = 0; i < nr; ++i) {
                const int p = placeCreuse(c, (*lignes)[i], j);
                if (p >= 0) b.copier(c, p, (int)i);
            }
        } else {
            trouves.clear();
            for (int p = c.debutColonne[j]; p < c.debutColonne[j + 1]; ++p) {
                const std::size_t i = (std::size_t)c.ligne[(std::size_t)p];
                for (int q = tete[i]; q < tete[i + 1]; ++q)
                    trouves.push_back({suite[(std::size_t)q], p});
            }
            if (!croissantes) std::sort(trouves.begin(), trouves.end());
            for (const auto& t : trouves) b.copier(c, t.second, t.first);
        }
        b.finColonne();
    }
    return b.finir();
}

// S(k), S(i,j), S(masque), S(:) ; faux pour ce qui n'est pas une matrice.
bool lireCreux(const Valeur& s, const std::vector<Valeur>& idx, Valeur& r) {
    const double m = s.nlignes(), n = s.ncolonnes();
    if (idx.size() == 2) {
        std::vector<std::size_t> p[2];
        const std::vector<std::size_t>* vise[2] = {nullptr, nullptr};
        for (std::size_t k = 0; k < 2; ++k) {
            if (estColonMagique(idx[k])) continue;
            const std::size_t taille = (std::size_t)s.dims[k];
            std::size_t borne = 0;
            p[k] = positionsIndice(idx[k], taille, false, borne);
            vise[k] = &p[k];
        }
        r = extraireCreux(s, vise[0], vise[1]);
        return true;
    }
    if (idx.size() != 1) return false;
    if (estColonMagique(idx[0])) {
        r = reformerCreux(s, m * n, 1);
        return true;
    }
    std::size_t borne = 0;
    const auto p = positionsIndice(idx[0], s.nelem(), false, borne);
    const Dims forme = formeLectureLineaire(s, idx[0], p.size());
    if (forme.size() != 2) return false;
    Batisseur b(forme[0], forme[1], s.classe, complexeCreux(s));
    std::size_t k = 0;
    for (int j = 0; j < forme[1]; ++j) {
        for (int i = 0; i < forme[0]; ++i, ++k) {
            const int q = placeCreuse(*s.creux, p[k] % (std::size_t)m, p[k] / (std::size_t)m);
            if (q >= 0) b.copier(*s.creux, q, i);
        }
        b.finColonne();
    }
    r = b.finir();
    return true;
}

// Une case à écrire : sa ligne et sa valeur.
namespace {
struct Case {
    int i;
    double re, im;
};
}  // namespace

// La colonne J de S (vide au-delà de la dernière), où les cases NEUVES, par
// lignes croissantes, remplacent ou complètent ; VISEE(i) dit qu'une ligne
// est réécrite, fût-ce par un zéro.
template <typename Visee>
static void reecrireColonne(Batisseur& b, const Valeur& s, std::size_t j,
                            const std::vector<Case>& neuves, const Visee& visee) {
    const DonneesCreuses& c = *s.creux;
    std::size_t q = 0;
    if (j < (std::size_t)s.ncolonnes())
        for (int p = c.debutColonne[j]; p < c.debutColonne[j + 1]; ++p) {
            const int i = c.ligne[(std::size_t)p];
            for (; q < neuves.size() && neuves[q].i < i; ++q)
                b.poser(neuves[q].i, neuves[q].re, neuves[q].im);
            if (!visee(i)) b.copier(c, p, i);
        }
    for (; q < neuves.size(); ++q) b.poser(neuves[q].i, neuves[q].re, neuves[q].im);
}

// S(i,j) = x, un seul élément dans les bornes, sans reconstruire la matrice.
static bool ecrireUneCase(Valeur& s, std::size_t i, std::size_t j, double re, double im) {
    if (i >= (std::size_t)s.nlignes() || j >= (std::size_t)s.ncolonnes()) return false;
    if (s.creux.use_count() > 1) s.creux = std::make_shared<DonneesCreuses>(*s.creux);
    DonneesCreuses& c = *s.creux;
    if (im != 0 && c.imaginaire.empty()) c.imaginaire.assign(c.valeur.size(), 0.0);
    // Sans aucun non-nul, « imaginaire » reste vide même pour un complexe.
    const bool complexe = im != 0 || !c.imaginaire.empty(), nul = re == 0 && im == 0;
    int p = placeCreuse(c, i, j);
    const bool present = p >= 0;
    if (!present && nul) return true;
    if (present && !nul) {
        c.valeur[(std::size_t)p] = re;
        if (complexe) c.imaginaire[(std::size_t)p] = im;
    } else if (present) {
        c.ligne.erase(c.ligne.begin() + p);
        c.valeur.erase(c.valeur.begin() + p);
        if (complexe) c.imaginaire.erase(c.imaginaire.begin() + p);
    } else {
        if (c.ligne.size() >= (std::size_t)INT_MAX) creuxTropGrand();
        p = (int)(std::lower_bound(c.ligne.begin() + c.debutColonne[j],
                                   c.ligne.begin() + c.debutColonne[j + 1], (int)i) -
                  c.ligne.begin());
        c.ligne.insert(c.ligne.begin() + p, (int)i);
        c.valeur.insert(c.valeur.begin() + p, re);
        if (complexe) c.imaginaire.insert(c.imaginaire.begin() + p, im);
    }
    if (present != !nul)
        for (std::size_t k = j + 1; k < c.debutColonne.size(); ++k)
            c.debutColonne[k] += present ? -1 : 1;
    if (complexe && std::all_of(c.imaginaire.begin(), c.imaginaire.end(),
                                [](double x) { return x == 0; }))
        c.imaginaire.clear();
    return true;
}

// S(p(1)), S(p(2))... = v, p en positions linéaires ; le dernier écrit gagne.
static Valeur ecrireLineaire(const Valeur& s, int m, int n, const std::vector<std::size_t>& p,
                             const Valeur& v) {
    std::vector<std::size_t> ordre(p.size());
    for (std::size_t k = 0; k < p.size(); ++k) ordre[k] = k;
    if (!std::is_sorted(p.begin(), p.end()))
        std::stable_sort(ordre.begin(), ordre.end(),
                         [&p](std::size_t x, std::size_t y) { return p[x] < p[y]; });
    const bool seul = v.nelem() == 1;
    Batisseur b(m, n, s.classe, complexeCreux(s) || v.estComplexe());
    std::vector<Case> neuves;
    std::size_t q = 0;
    for (std::size_t j = 0; j < (std::size_t)n; ++j) {
        neuves.clear();
        for (; q < p.size() && p[ordre[q]] < (j + 1) * (std::size_t)m; ++q) {
            if (q + 1 < p.size() && p[ordre[q + 1]] == p[ordre[q]]) continue;
            const std::size_t k = seul ? 0 : ordre[q];
            neuves.push_back({(int)(p[ordre[q]] - j * (std::size_t)m), v.re[k],
                              v.im.empty() ? 0.0 : v.im[k]});
        }
        reecrireColonne(b, s, j, neuves, [&neuves](int i) {
            const auto c = std::lower_bound(neuves.begin(), neuves.end(), i,
                                            [](const Case& x, int y) { return x.i < y; });
            return c != neuves.end() && c->i == i;
        });
        b.finColonne();
    }
    return b.finir();
}

// Pour chaque place d'une dimension, le rang du dernier indice qui la vise,
// ou -1 ; un vecteur vide les vise toutes, dans l'ordre.
static std::vector<int> derniersRangs(const std::vector<std::size_t>* p, int taille) {
    std::vector<int> r;
    if (!p) return r;
    r.assign((std::size_t)taille, -1);
    for (std::size_t k = 0; k < p->size(); ++k) r[(*p)[k]] = (int)k;
    return r;
}

// S(i,j) = v, faux quand le chemin général doit s'en charger.
bool ecrireCreux(Valeur& s, const std::vector<Valeur>& idx, const Valeur& v) {
    if (!classeCreuse(v) || v.classe != s.classe || v.dims.size() > 2 || idx.empty() ||
        idx.size() > 2)
        return false;
    const int m = s.nlignes(), n = s.ncolonnes();
    const bool seul = v.nelem() == 1;
    std::vector<std::size_t> p[2];
    std::size_t borne[2] = {(std::size_t)m, (std::size_t)n};
    const std::vector<std::size_t>* vise[2] = {nullptr, nullptr};
    std::size_t nombre[2] = {(std::size_t)m, (std::size_t)n};
    if (idx.size() == 1 && !estColonMagique(idx[0])) {
        if (s.estVide()) return false;
        std::size_t fin = 0;
        p[0] = positionsIndice(idx[0], s.nelem(), true, fin);
        if (!seul && v.nelem() != p[0].size())
            erreur("MATLAB:subsassignnumelmismatch",
                   "Unable to perform assignment because the left and right sides have a "
                   "different number of elements.");
        int nm = m, nn = n;
        if (fin > s.nelem()) {
            if (m != 1 && n != 1)
                erreur("MATLAB:resizeMatrix",
                       "Unable to perform assignment because the indices on the left side "
                       "are not compatible with the size of the right side.");
            (n == 1 && m > 1 ? nm : nn) = tailleCreuse((double)fin);
        }
        if (p[0].size() == 1 &&
            ecrireUneCase(s, p[0][0] % (std::size_t)m, p[0][0] / (std::size_t)m, v.scal(),
                          v.scalIm()))
            return true;
        s = ecrireLineaire(s, nm, nn, p[0], assurerDense(v));
        return true;
    }
    if (idx.size() == 1 && s.estVide()) return false;
    if (idx.size() == 1 && !seul && v.nelem() != s.nelem())
        erreur("MATLAB:subsassignnumelmismatch",
               "Unable to perform assignment because the left and right sides have a "
               "different number of elements.");
    for (std::size_t k = 0; k < idx.size() && idx.size() == 2; ++k) {
        if (estColonMagique(idx[k])) {
            if (s.estVide()) return false;
            continue;
        }
        std::size_t fin = 0;
        p[k] = positionsIndice(idx[k], (std::size_t)s.dims[k], true, fin);
        borne[k] = std::max(borne[k], fin);
        vise[k] = &p[k];
        nombre[k] = p[k].size();
    }
    if (!seul && (double)v.nelem() != (double)nombre[0] * (double)nombre[1])
        erreur("MATLAB:subsassigndimmismatch",
               "Unable to perform assignment because the size of the left side is not "
               "compatible with the size of the right side.");
    if (vise[0] && vise[1] && nombre[0] == 1 && nombre[1] == 1 &&
        ecrireUneCase(s, p[0][0], p[1][0], v.scal(), v.scalIm()))
        return true;
    const int nm = tailleCreuse((double)borne[0]), nn = tailleCreuse((double)borne[1]);
    const std::vector<int> rangL = derniersRangs(vise[0], nm), rangC = derniersRangs(vise[1], nn);
    std::vector<std::pair<int, int>> lignes;  // chaque ligne visée, et son rang
    for (int i = 0; i < nm; ++i)
        if (!vise[0] || rangL[(std::size_t)i] >= 0)
            lignes.push_back({i, vise[0] ? rangL[(std::size_t)i] : i});
    // Une source creuse donne ses non-nuls seuls, sous la forme visée.
    const bool creuse = v.estCreux() && !seul;
    const Valeur source = creuse ? reformerCreux(v, (double)nombre[0], (double)nombre[1])
                                 : assurerDense(v);
    const bool nul = seul && source.scal() == 0 && source.scalIm() == 0;
    Batisseur b(nm, nn, s.classe, complexeCreux(s) || complexeCreux(v));
    std::vector<Case> neuves;
    for (std::size_t j = 0; j < (std::size_t)nn; ++j) {
        neuves.clear();
        const int rang = vise[1] ? rangC[j] : (int)j;
        if (rang >= 0 && creuse) {
            const DonneesCreuses& c = *source.creux;
            for (int q = c.debutColonne[(std::size_t)rang];
                 q < c.debutColonne[(std::size_t)rang + 1]; ++q) {
                const std::size_t r = (std::size_t)c.ligne[(std::size_t)q];
                const std::size_t i = vise[0] ? p[0][r] : r;
                if (vise[0] && rangL[i] != (int)r) continue;
                neuves.push_back({(int)i, c.valeur[(std::size_t)q],
                                  c.imaginaire.empty() ? 0.0 : c.imaginaire[(std::size_t)q]});
            }
            std::sort(neuves.begin(), neuves.end(),
                      [](const Case& x, const Case& y) { return x.i < y.i; });
        } else if (rang >= 0 && !nul) {
            for (const auto& l : lignes) {
                const std::size_t k =
                    seul ? 0 : (std::size_t)l.second + (std::size_t)rang * nombre[0];
                neuves.push_back({l.first, source.re[k], source.im.empty() ? 0.0 : source.im[k]});
            }
        }
        reecrireColonne(b, s, j, neuves, [&](int i) {
            return rang >= 0 && (!vise[0] || rangL[(std::size_t)i] >= 0);
        });
        b.finColonne();
    }
    s = b.finir();
    return true;
}

// [A B] ou [A; B], toutes des matrices de tailles accordées.
Valeur collerCreux(const std::vector<Valeur>& elements, int dimension, Classe classe) {
    std::vector<Valeur> s;
    double m = 0, n = 0;
    std::size_t nnz = 0;
    bool complexe = false;
    for (const Valeur& e : elements) {
        s.push_back(creuxDepuisDense(e));
        m = dimension == 0 ? m + e.nlignes() : e.nlignes();
        n = dimension == 1 ? n + e.ncolonnes() : e.ncolonnes();
        nnz += s.back().creux->ligne.size();
        complexe = complexe || complexeCreux(e);
    }
    Batisseur b(tailleCreuse(m), tailleCreuse(n), classe, complexe);
    b.reserver(nnz);
    auto colonne = [&b](const Valeur& v, std::size_t j, int decalage) {
        for (int p = v.creux->debutColonne[j]; p < v.creux->debutColonne[j + 1]; ++p)
            b.copier(*v.creux, p, v.creux->ligne[(std::size_t)p] + decalage);
    };
    if (dimension == 1) {
        for (const Valeur& v : s)
            for (std::size_t j = 0; j < (std::size_t)v.ncolonnes(); ++j) {
                colonne(v, j, 0);
                b.finColonne();
            }
        return b.finir();
    }
    for (std::size_t j = 0; j < (std::size_t)n; ++j) {
        int decalage = 0;
        for (const Valeur& v : s) {
            colonne(v, j, decalage);
            decalage += v.nlignes();
        }
        b.finColonne();
    }
    return b.finir();
}

// -------------------------------------------------- fonctions de la matrice

// sum, max, min, any, all : la dimension qu'on réduit, 0, 1 ou 2 pour toutes ;
// faux pour une forme d'appel que le plein doit lire.
static bool dimensionReduite(const Valeur& s, const std::vector<Valeur>& args, std::size_t depuis,
                             int& dim, bool& omettre) {
    dim = s.nlignes() == 1 ? 1 : 0;
    omettre = false;
    for (std::size_t k = depuis; k < args.size(); ++k) {
        if (args[k].estTexte() || args[k].estChaine()) {
            const std::string option = args[k].versTexte();
            if (option == "all") dim = 2;
            else if (option == "omitnan") omettre = true;
            else if (option != "includenan" && option != "default" && option != "double")
                return false;
        } else {
            if (k != depuis || args[k].nelem() != 1 || args[k].scalIm() != 0) return false;
            const double d = args[k].scal();
            if (d != 1 && d != 2) return false;
            dim = (int)d - 1;
        }
    }
    return true;
}

static Valeur enReduction(std::vector<double> re, std::vector<double> im, int dim, Classe classe) {
    Valeur r = dim == 1 ? Valeur::colonne(re) : Valeur::ligne(re);
    r.dims = dim == 1 ? Dims{(int)re.size(), 1} : Dims{1, (int)re.size()};
    r.im = std::move(im);
    r.classe = classe;
    return creuxDepuisDense(r);
}

// La tranche où tombe l'élément (i, j), et le nombre de tranches.
static std::size_t tranche(int dim, int i, std::size_t j) {
    return dim == 0 ? j : dim == 1 ? (std::size_t)i : 0;
}
static std::size_t nombreTranches(const Valeur& s, int dim) {
    return dim == 0 ? (std::size_t)s.ncolonnes() : dim == 1 ? (std::size_t)s.nlignes() : 1;
}

template <typename Visite>
static void parcourirCreux(const Valeur& s, const Visite& visite) {
    for (std::size_t j = 0; j < (std::size_t)s.ncolonnes(); ++j)
        for (int p = s.creux->debutColonne[j]; p < s.creux->debutColonne[j + 1]; ++p)
            visite(s.creux->ligne[(std::size_t)p], j, (std::size_t)p);
}

static bool sommeDeCreux(const std::vector<Valeur>& args, Valeur& r) {
    const Valeur& s = args[0];
    int dim = 0;
    bool omettre = false;
    if (!dimensionReduite(s, args, 1, dim, omettre)) return false;
    const std::size_t n = nombreTranches(s, dim);
    const DonneesCreuses& c = *s.creux;
    std::vector<double> re(n, 0.0), im(c.imaginaire.empty() ? 0 : n, 0.0);
    parcourirCreux(s, [&](int i, std::size_t j, std::size_t p) {
        const std::size_t k = tranche(dim, i, j);
        if (!omettre || !std::isnan(c.valeur[p])) re[k] += c.valeur[p];
        if (!im.empty() && (!omettre || !std::isnan(c.imaginaire[p]))) im[k] += c.imaginaire[p];
    });
    r = enReduction(std::move(re), std::move(im), dim, Classe::Double);
    return true;
}

static bool quantificateurCreux(const std::vector<Valeur>& args, bool tous, Valeur& r) {
    const Valeur& s = args[0];
    int dim = 0;
    bool omettre = false;
    if (args.size() > 2 || !dimensionReduite(s, args, 1, dim, omettre) || omettre) return false;
    const DonneesCreuses& c = *s.creux;
    std::vector<double> compte(nombreTranches(s, dim), 0.0);
    // « any ignores entries of A that are NaN » ; all les tient pour vraies.
    parcourirCreux(s, [&](int i, std::size_t j, std::size_t p) {
        if (tous || !(std::isnan(c.valeur[p]) ||
                      (!c.imaginaire.empty() && std::isnan(c.imaginaire[p]))))
            ++compte[tranche(dim, i, j)];
    });
    const double plein = (double)s.nelem() / (double)compte.size();
    for (double& x : compte) x = tous ? x == plein : x > 0;
    r = enReduction(std::move(compte), {}, dim, Classe::Logique);
    return true;
}

// max(S), min(S,[],dim), max(S,[],'all') : le meilleur des non-nuls et du
// premier zéro de chaque tranche. Les égalités vont au premier, un NaN cède,
// un complexe se compare par son module puis son argument, comme en plein.
static bool extremumCreux(const std::vector<Valeur>& args, int nargout, bool maximum,
                          std::vector<Valeur>& sorties) {
    if (args.size() == 2 || (args.size() > 2 && !args[1].estVide())) return false;
    int dim = 0;
    bool omettre = false;
    if (!dimensionReduite(args[0], args, 2, dim, omettre)) return false;
    for (std::size_t k = 2; k < args.size(); ++k)
        if (args[k].estTexte() || args[k].estChaine())
            if (args[k].versTexte() != "all" && args[k].versTexte() != "omitnan") return false;
    // Selon les lignes, la transposée range chaque tranche à la suite.
    const Valeur s = dim == 1 ? transposeeCreuse(args[0], false) : args[0];
    const DonneesCreuses& c = *s.creux;
    const bool complexe = !c.imaginaire.empty();
    const std::size_t m = (std::size_t)s.nlignes(), n = (std::size_t)s.ncolonnes();
    const std::size_t tranches = dim == 2 ? 1 : n;
    std::vector<double> re(tranches, NAN), im(complexe ? tranches : 0, NAN), rang(tranches, 1.0);
    auto cle = [&](double x, double y) {
        return complexe ? std::pair<double, double>(std::hypot(x, y), std::atan2(y, x))
                        : std::pair<double, double>(x, 0.0);
    };
    for (std::size_t t = 0; t < tranches; ++t) {
        bool trouve = false, zero = false;
        std::pair<double, double> meilleur;
        auto essayer = [&](double x, double y, std::size_t k) {
            if (std::isnan(x) || std::isnan(y)) return;
            const auto candidat = cle(x, y);
            if (trouve && !(maximum ? candidat > meilleur : candidat < meilleur)) return;
            trouve = true;
            meilleur = candidat;
            re[t] = x;
            if (complexe) im[t] = y;
            rang[t] = (double)k + 1;
        };
        std::size_t attendu = 0;  // la prochaine place si rien ne manquait
        for (std::size_t j = dim == 2 ? 0 : t; j < (dim == 2 ? n : t + 1); ++j)
            for (std::size_t p = (std::size_t)c.debutColonne[j];
                 p < (std::size_t)c.debutColonne[j + 1]; ++p) {
                const std::size_t k = (std::size_t)c.ligne[p] + (dim == 2 ? j * m : 0);
                if (!zero && k != attendu) {
                    essayer(0, 0, attendu);
                    zero = true;
                }
                essayer(c.valeur[p], complexe ? c.imaginaire[p] : 0.0, k);
                attendu = k + 1;
            }
        if (!zero && attendu < (dim == 2 ? m * n : m)) essayer(0, 0, attendu);
    }
    sorties = {enReduction(std::move(re), std::move(im), dim, Classe::Double)};
    if (nargout >= 2) {
        Valeur k = dim == 1 ? Valeur::colonne(rang) : Valeur::ligne(rang);
        sorties.push_back(std::move(k));
    }
    return true;
}

static Valeur diagonaleCreuse(const Valeur& s, int k) {
    const DonneesCreuses& c = *s.creux;
    if (s.estVecteur()) {
        const int n = tailleCreuse((double)s.nelem() + std::fabs((double)k));
        std::vector<int> place((std::size_t)n, -1);
        parcourirCreux(s, [&](int i, std::size_t j, std::size_t p) {
            place[(std::size_t)i + j + (std::size_t)std::max(k, 0)] = (int)p;
        });
        Batisseur b(n, n, s.classe, complexeCreux(s));
        for (int j = 0; j < n; ++j) {
            if (place[(std::size_t)j] >= 0) b.copier(c, place[(std::size_t)j], j - k);
            b.finColonne();
        }
        return b.finir();
    }
    const int debut = std::max(0, -k);
    const int longueur = (int)std::max(
        0.0, std::min((double)s.nlignes(), (double)s.ncolonnes() - (double)k) - (double)debut);
    Batisseur b(longueur, longueur > 0 ? 1 : 0, s.classe, complexeCreux(s));
    for (int i = 0; i < longueur; ++i) {
        const int p = placeCreuse(c, (std::size_t)(debut + i), (std::size_t)(debut + i + k));
        if (p >= 0) b.copier(c, p, i);
    }
    if (longueur > 0) b.finColonne();
    return b.finir();
}

static Valeur triangleCreux(const Valeur& s, int k, bool superieur) {
    const DonneesCreuses& c = *s.creux;
    Batisseur b(s.nlignes(), s.ncolonnes(), s.classe, complexeCreux(s));
    for (std::size_t j = 0; j < (std::size_t)s.ncolonnes(); ++j) {
        for (int p = c.debutColonne[j]; p < c.debutColonne[j + 1]; ++p) {
            const int i = c.ligne[(std::size_t)p];
            const double ecart = (double)j - (double)i;
            if (superieur ? ecart >= k : ecart <= k) b.copier(c, p, i);
        }
        b.finColonne();
    }
    return b.finir();
}

// « If either A or B is sparse, […] the result is also sparse » (page kron).
static Valeur kroneckerCreux(const Valeur& pa, const Valeur& pb) {
    const Valeur a = creuxDepuisDense(pa), b = creuxDepuisDense(pb);
    const DonneesCreuses &ca = *a.creux, &cb = *b.creux;
    const bool complexe = complexeCreux(a) || complexeCreux(b);
    const int mb = b.nlignes();
    Batisseur r(tailleCreuse((double)a.nlignes() * mb),
                tailleCreuse((double)a.ncolonnes() * b.ncolonnes()), Classe::Double, complexe);
    if ((double)ca.ligne.size() * (double)cb.ligne.size() > (double)INT_MAX) creuxTropGrand();
    r.reserver(ca.ligne.size() * cb.ligne.size());
    for (std::size_t j = 0; j < (std::size_t)a.ncolonnes(); ++j)
        for (std::size_t q = 0; q < (std::size_t)b.ncolonnes(); ++q) {
            for (std::size_t p = (std::size_t)ca.debutColonne[j];
                 p < (std::size_t)ca.debutColonne[j + 1]; ++p)
                for (std::size_t k = (std::size_t)cb.debutColonne[q];
                     k < (std::size_t)cb.debutColonne[q + 1]; ++k) {
                    const double x = ca.valeur[p], u = cb.valeur[k];
                    const double y = ca.imaginaire.empty() ? 0.0 : ca.imaginaire[p];
                    const double v = cb.imaginaire.empty() ? 0.0 : cb.imaginaire[k];
                    r.poser(ca.ligne[p] * mb + cb.ligne[k], x * u - y * v,
                            complexe ? x * v + y * u : 0.0);
                }
            r.finColonne();
        }
    return r.finir();
}

// Les fonctions d'un élément qui laissent zéro à zéro : elles ne voient que
// les non-nuls.
static bool elementaire(const std::string& nom) {
    static const std::set<std::string> noms = {
        "abs",  "real",  "imag", "conj",  "sign",  "sqrt",  "floor", "ceil",  "round", "fix",
        "sin",  "tan",   "sinh", "tanh",  "asin",  "atan",  "asinh", "atanh", "expm1", "log1p",
        "isnan", "isinf", "double", "logical"};
    return noms.count(nom) != 0;
}

// Les fonctions qui rendent une matrice du rangement de leur argument :
// « unary functions that accept a matrix and return a matrix or vector preserve
// the storage class of the operand […] Columnwise functions such as max and sum
// also return sparse vectors » (page Sparse Matrix Operations).
static bool gardeCreux(const std::string& nom) {
    static const std::set<std::string> noms = {"sum", "max", "min", "any", "all", "diag",
                                               "tril", "triu", "kron"};
    return noms.count(nom) != 0 || elementaire(nom);
}

// Faux quand la fonction n'a pas de forme creuse pour ces arguments.
static bool calculerCreux(const std::string& nom, std::vector<Valeur>& args, int nargout,
                          const FonctionPleine& pleine, std::vector<Valeur>& sorties) {
    const Valeur& s = args[0];
    Valeur r;
    const auto une = [&](bool faite) {
        if (faite) sorties = {r};
        return faite;
    };
    if (nom == "kron") {
        for (const Valeur& a : args)
            if (args.size() != 2 || !classeCreuse(a) || a.dims.size() > 2 ||
                !tousFinis(a.estCreux() ? valeursNonNulles(a) : a))
                return false;
        r = kroneckerCreux(args[0], args[1]);
        return une(true);
    }
    if ((nom == "max" || nom == "min") && args.size() == 2) {
        r = termeATermeCreux(args[0], args[1], [&pleine](const Valeur& x, const Valeur& y) {
            return pleine({x, y}, 1)[0];
        }, false);
        return une(true);
    }
    if (!s.estCreux() || s.estVide()) return false;
    if (elementaire(nom))
        return args.size() == 1 &&
               une(parNonNuls(s, [&pleine](const Valeur& x) { return pleine({x}, 1)[0]; }, r));
    if (nom == "sum") return une(sommeDeCreux(args, r));
    if (nom == "any" || nom == "all") return une(quantificateurCreux(args, nom == "all", r));
    if (nom == "max" || nom == "min") return extremumCreux(args, nargout, nom == "max", sorties);
    int k = 0;
    if (args.size() == 2) {
        if (!args[1].estNumerique() || args[1].nelem() != 1) return false;
        const double x = args[1].scal();
        if (x != std::floor(x) || std::fabs(x) > 1e9) return false;
        k = (int)x;
    } else if (args.size() > 2) {
        return false;
    }
    r = nom == "diag" ? diagonaleCreuse(s, k) : triangleCreux(s, k, nom == "triu");
    return une(true);
}

bool appelCreux(const std::string& nom, std::vector<Valeur>& args, int nargout,
                const FonctionPleine& pleine, std::vector<Valeur>& sorties) {
    if (args.empty() || !gardeCreux(nom)) return false;
    if (calculerCreux(nom, args, nargout, pleine, sorties)) return true;
    const bool creuse = args[0].estCreux() || nom == "kron";
    std::vector<Valeur> denses;
    for (const Valeur& a : args) denses.push_back(assurerDense(a));
    sorties = pleine(std::move(denses), nargout);
    if (creuse && !sorties.empty() && classeCreuse(sorties[0]) && sorties[0].dims.size() == 2)
        sorties[0] = creuxDepuisDense(sorties[0]);
    return true;
}

// Résolution : élimination de Gauss creuse pour les petits systèmes,
// gradient bi-conjugué stabilisé au-delà. Le préconditionneur est la
// diagonale, ce qui suffit aux matrices bien échelonnées.
static bool bicgstab(const Valeur& A, const std::vector<double>& b, std::vector<double>& x,
                     int maxIterations, double tolerance) {
    std::size_t n = b.size();
    auto multiplier = [&](const std::vector<double>& v) {
        std::vector<double> y(n, 0.0);
        for (int j = 0; j < (int)n; ++j) {
            for (int p = A.creux->debutColonne[(std::size_t)j];
                 p < A.creux->debutColonne[(std::size_t)j + 1]; ++p)
                y[(std::size_t)A.creux->ligne[(std::size_t)p]] +=
                    A.creux->valeur[(std::size_t)p] * v[(std::size_t)j];
        }
        return y;
    };
    std::vector<double> diagonale(n, 1.0);
    for (int j = 0; j < (int)n; ++j) {
        double d = elementCreux(A, j, j);
        diagonale[(std::size_t)j] = (d == 0) ? 1.0 : d;
    }
    x.assign(n, 0.0);
    std::vector<double> r = b;
    std::vector<double> r0 = r;
    std::vector<double> p(n, 0.0), v(n, 0.0), s(n), t(n);
    double rho = 1, alpha = 1, omega = 1;
    double normeB = 0;
    for (double x2 : b) normeB += x2 * x2;
    normeB = std::sqrt(normeB);
    if (normeB == 0) return true;
    for (int iteration = 0; iteration < maxIterations; ++iteration) {
        double rhoNouveau = 0;
        for (std::size_t k = 0; k < n; ++k) rhoNouveau += r0[k] * r[k];
        if (rhoNouveau == 0) return false;
        double beta = (rhoNouveau / rho) * (alpha / omega);
        for (std::size_t k = 0; k < n; ++k) p[k] = r[k] + beta * (p[k] - omega * v[k]);
        std::vector<double> phat(n);
        for (std::size_t k = 0; k < n; ++k) phat[k] = p[k] / diagonale[k];
        v = multiplier(phat);
        double denominateur = 0;
        for (std::size_t k = 0; k < n; ++k) denominateur += r0[k] * v[k];
        if (denominateur == 0) return false;
        alpha = rhoNouveau / denominateur;
        for (std::size_t k = 0; k < n; ++k) s[k] = r[k] - alpha * v[k];
        std::vector<double> shat(n);
        for (std::size_t k = 0; k < n; ++k) shat[k] = s[k] / diagonale[k];
        t = multiplier(shat);
        double tt = 0, ts = 0;
        for (std::size_t k = 0; k < n; ++k) {
            tt += t[k] * t[k];
            ts += t[k] * s[k];
        }
        omega = (tt == 0) ? 0 : ts / tt;
        for (std::size_t k = 0; k < n; ++k) x[k] += alpha * phat[k] + omega * shat[k];
        for (std::size_t k = 0; k < n; ++k) r[k] = s[k] - omega * t[k];
        double normeR = 0;
        for (std::size_t k = 0; k < n; ++k) normeR += r[k] * r[k];
        if (std::sqrt(normeR) <= tolerance * normeB) return true;
        rho = rhoNouveau;
        if (omega == 0) return false;
    }
    return false;
}

Valeur resoudreCreux(const Valeur& a, const Valeur& b) {
    int n = a.nlignes();
    if (a.ncolonnes() != n || b.nlignes() != n)
        return divisionGauche(assurerDense(a), assurerDense(b));
    // Petits systèmes : la factorisation dense est plus sûre et plus rapide ;
    // le gradient, lui, ne sait que les réels.
    if (n <= 200 || complexeCreux(a) || complexeCreux(b))
        return divisionGauche(assurerDense(a), assurerDense(b));
    Valeur second = assurerDense(b);
    Valeur x = Valeur::matrice(n, second.ncolonnes());
    for (int c = 0; c < second.ncolonnes(); ++c) {
        std::vector<double> colonne((std::size_t)n);
        for (int i = 0; i < n; ++i)
            colonne[(std::size_t)i] = second.re[(std::size_t)i + (std::size_t)c * n];
        std::vector<double> solution;
        if (!bicgstab(a, colonne, solution, 20 * n, 1e-12))
            return divisionGauche(assurerDense(a), second);
        for (int i = 0; i < n; ++i)
            x.re[(std::size_t)i + (std::size_t)c * n] = solution[(std::size_t)i];
    }
    return x;
}

std::string rendreCreux(const Valeur& s) {
    std::ostringstream out;
    int n = s.ncolonnes();
    if (s.creux->valeur.empty()) {
        out << formater("   All zero sparse: %dx%d\n", s.nlignes(), n);
        return out.str();
    }
    for (int j = 0; j < n; ++j) {
        for (int p = s.creux->debutColonne[(std::size_t)j];
             p < s.creux->debutColonne[(std::size_t)j + 1]; ++p) {
            double v = s.creux->valeur[(std::size_t)p];
            std::string texte;
            if (!s.creux->imaginaire.empty()) {
                const double w = s.creux->imaginaire[(std::size_t)p];
                texte = formater("%.4f %c %.4fi", v, std::signbit(w) ? '-' : '+', std::fabs(w));
            } else if (v == std::floor(v) && std::fabs(v) < 1e15) texte = formater("%.0f", v);
            else texte = formater("%.4f", v);
            out << formater("   (%d,%d)%*s%s\n", s.creux->ligne[(std::size_t)p] + 1, j + 1,
                            8, "", texte.c_str());
        }
    }
    return out.str();
}

}  // namespace matlibre
