// Entiers64.cpp — int64 et uint64 exacts (P43). Voir Entiers64.h.
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Operations.h"

#include <cmath>
#include <memory>

namespace matlibre {

namespace {
const Int128 MIN_I64 = -(Int128)9223372036854775807LL - 1;
const Int128 MAX_I64 = (Int128)9223372036854775807LL;
const Int128 MAX_U64 = (Int128)18446744073709551615ULL;
}  // namespace

bool classe64(Classe c) { return c == Classe::Int64 || c == Classe::UInt64; }

bool aEntiers64(const Valeur& v) {
    return classe64(v.classe) && v.im.empty() && v.re.entiers64() != nullptr;
}

Int128 saturer128(Int128 x, Classe c) {
    Int128 bas, haut;
    switch (c) {
        case Classe::Int64: bas = MIN_I64; haut = MAX_I64; break;
        case Classe::UInt64: bas = 0; haut = MAX_U64; break;
        default:
            bas = (Int128)borneBasse(c);
            haut = (Int128)borneHaute(c);
            break;
    }
    return x < bas ? bas : (x > haut ? haut : x);
}

Int128 depuisDouble(double x, Classe c) {
    if (std::isnan(x)) return 0;
    // 2^126 dépasse toutes les bornes : inutile de convertir au-delà.
    if (x >= 8.5e37) return saturer128(MAX_U64 + 1, c);
    if (x <= -8.5e37) return saturer128(MIN_I64 - 1, c);
    const double arrondi = x < 0 ? -std::floor(-x + 0.5) : std::floor(x + 0.5);
    return saturer128((Int128)arrondi, c);
}

Int128 entierExact(const Valeur& v, std::size_t k) {
    if (const Entiers64* e = classe64(v.classe) && v.im.empty() ? v.re.entiers64() : nullptr) {
        const unsigned long long b = e->bits[k];
        const Int128 x = e->nonSigne ? (Int128)b : (Int128)(long long)b;
        return saturer128(x, v.classe);
    }
    const double x = k < v.re.size() ? v.re[k] : 0.0;
    if (classeEntiere(v.classe)) return depuisDouble(x, v.classe);
    return std::isfinite(x) && std::fabs(x) < 8.5e37 ? (Int128)x : 0;
}

void poserEntiers64(Valeur& v, const std::vector<Int128>& valeurs) {
    auto e = std::make_shared<Entiers64>();
    e->nonSigne = v.classe == Classe::UInt64;
    e->bits.resize(valeurs.size());
    for (std::size_t k = 0; k < valeurs.size(); ++k)
        e->bits[k] = e->nonSigne ? (unsigned long long)valeurs[k]
                                 : (unsigned long long)(long long)valeurs[k];
    v.re.poserEntiers64(std::move(e));
}

Valeur valeurEntiers64(Classe c, const Dims& dims, const std::vector<Int128>& valeurs) {
    Valeur v;
    v.classe = c;
    v.dims = dims;
    std::vector<double> approches(valeurs.size());
    for (std::size_t k = 0; k < valeurs.size(); ++k) approches[k] = (double)valeurs[k];
    v.re = std::move(approches);
    if (classe64(c)) poserEntiers64(v, valeurs);
    return v;
}

Valeur ombre(const Valeur& v, double premier) {
    Valeur o;
    o.classe = Classe::Double;
    o.dims = v.dims;
    const std::size_t n = v.nelem();
    std::vector<double> numeros(n);
    for (std::size_t k = 0; k < n; ++k) numeros[k] = premier + (double)k;
    o.re = std::move(numeros);
    return o;
}

bool sourceEntiers64(const std::vector<const Valeur*>& sources) {
    for (const Valeur* s : sources)
        if (s && aEntiers64(*s)) return true;
    return false;
}

void reporterEntiers64(Valeur& resultat, const Valeur& numeros,
                       const std::vector<const Valeur*>& sources,
                       const std::vector<double>& premiers) {
    if (!classe64(resultat.classe) || !resultat.im.empty()) return;
    const std::size_t n = resultat.re.size();
    if (numeros.re.size() != n) return;   // l'ombre n'a pas suivi : on n'invente rien
    std::vector<Int128> valeurs(n, 0);
    for (std::size_t k = 0; k < n; ++k) {
        const double code = numeros.re[k];
        if (code <= 0) continue;          // remplissage : zéro
        for (std::size_t j = 0; j < sources.size(); ++j) {
            const Valeur* s = sources[j];
            if (!s || code < premiers[j] || code >= premiers[j] + (double)s->nelem()) continue;
            const std::size_t i = (std::size_t)(code - premiers[j]);
            valeurs[k] = classeEntiere(s->classe)
                             ? saturer128(entierExact(*s, i), resultat.classe)
                             : depuisDouble(i < s->re.size() ? s->re[i] : 0.0, resultat.classe);
            break;
        }
    }
    poserEntiers64(resultat, valeurs);
}

OperandeEntier operandeEntier(const Valeur& v, std::size_t k) {
    OperandeEntier o;
    if (classeEntiere(v.classe)) {
        o.n = entierExact(v, k);
        return o;
    }
    return operandeDouble(v.re.empty() ? 0.0 : v.re[k]);
}

OperandeEntier operandeDouble(double x) {
    OperandeEntier o;
    o.d = x;
    if (std::isfinite(x) && x == std::floor(x) && std::fabs(x) < 8.5e37) o.n = (Int128)x;
    else o.entier = false;
    return o;
}

// Arrondi de MATLAB d'un quotient exact q = a / b : au plus près, la moitié
// loin de zéro.
Int128 quotientArrondi(Int128 a, Int128 b) {
    Int128 q = a / b, r = a % b;
    Int128 deuxR = r < 0 ? -2 * r : 2 * r, absB = b < 0 ? -b : b;
    if (deuxR >= absB) q += ((a < 0) != (b < 0)) ? -1 : 1;
    return q;
}

// Le produit, ou sa saturation quand il déborde 128 bits (deux uint64
// proches de 2^64).
Int128 produitSature(Int128 a, Int128 b) {
    Int128 r;
    if (__builtin_mul_overflow(a, b, &r)) {
        const Int128 grand = (Int128)1 << 100;
        return ((a < 0) != (b < 0)) ? -grand : grand;
    }
    return r;
}

// -1, 0, 1 selon que x est plus petit, égal ou plus grand que y ; 2 si
// l'un est NaN.
int comparerEntier(const OperandeEntier& x, const OperandeEntier& y) {
    if (x.entier && y.entier) return x.n < y.n ? -1 : (x.n > y.n ? 1 : 0);
    if (!x.entier && !y.entier) {
        if (std::isnan(x.d) || std::isnan(y.d)) return 2;
        return x.d < y.d ? -1 : (x.d > y.d ? 1 : 0);
    }
    const bool inverse = !x.entier;            // on compare n à d
    const Int128 n = inverse ? y.n : x.n;
    const double d = inverse ? x.d : y.d;
    int c;
    if (std::isnan(d)) return 2;
    if (d >= 8.5e37) c = -1;
    else if (d <= -8.5e37) c = 1;
    else c = n <= (Int128)std::floor(d) ? -1 : 1;  // d n'est pas entier : n ≠ d
    return inverse ? -c : c;
}

void reporterOrigines(Valeur& r,
                      const std::vector<std::pair<const Valeur*, std::size_t>>& origines) {
    if (!classe64(r.classe) || !r.im.empty() || origines.size() != r.re.size()) return;
    std::vector<Int128> valeurs(origines.size());
    for (std::size_t k = 0; k < origines.size(); ++k) {
        const Valeur& s = *origines[k].first;
        const std::size_t i = origines[k].second;
        valeurs[k] = classeEntiere(s.classe)
                         ? saturer128(entierExact(s, i), r.classe)
                         : depuisDouble(i < s.re.size() ? s.re[i] : 0.0, r.classe);
    }
    Valeur exact = valeurEntiers64(r.classe, r.dims, valeurs);
    r = std::move(exact);
}

Valeur cueillir(const Valeur& v, const std::vector<std::size_t>& rangs, const Dims& dims) {
    Valeur r = Valeur::matriceDims(dims);
    r.classe = v.classe;
    const std::size_t n = r.re.size();
    for (std::size_t k = 0; k < n; ++k) r.re[k] = rangs[k] == HORS ? 0.0 : v.re[rangs[k]];
    if (!v.im.empty()) {
        r.im.assign(n, 0.0);
        for (std::size_t k = 0; k < n; ++k)
            if (rangs[k] != HORS) r.im[k] = v.im[rangs[k]];
    }
    if (aEntiers64(v) && r.im.empty()) {
        std::vector<Int128> exacts(n);
        for (std::size_t k = 0; k < n; ++k)
            exacts[k] = rangs[k] == HORS ? 0 : entierExact(v, rangs[k]);
        poserEntiers64(r, exacts);
    }
    return r;
}

Int128 diviserEntier(Int128 a, Int128 b, Arrondi m) {
    if (b == 0) {
        const Int128 grand = (Int128)1 << 100;
        return a > 0 ? grand : (a < 0 ? -grand : 0);
    }
    if (m == Arrondi::Proche) return quotientArrondi(a, b);
    Int128 q = a / b;                     // vers zéro
    const Int128 r = a % b;
    if (r != 0 && m == Arrondi::Bas && (r < 0) != (b < 0)) q -= 1;
    if (r != 0 && m == Arrondi::Haut && (r < 0) == (b < 0)) q += 1;
    return q;
}

Valeur diffuser64(const Valeur& a, const Valeur& b, Classe cr, const CalculEntier& exact,
                  const std::function<double(double, double)>& secours) {
    const Dims rd = dimsDiffusees(a.dims, b.dims);
    std::vector<Int128> valeurs(produitDims(rd));
    for (std::size_t k = 0; k < valeurs.size(); ++k) {
        const std::size_t ia = indexDiffuse(k, rd, a.dims), ib = indexDiffuse(k, rd, b.dims);
        Int128 r;
        if (!exact(operandeEntier(a, ia), operandeEntier(b, ib), r)) {
            const double x = a.re.empty() ? 0.0 : a.re[ia], y = b.re.empty() ? 0.0 : b.re[ib];
            r = depuisDouble(secours(x, y), cr);
        }
        valeurs[k] = saturer128(r, cr);
    }
    Valeur v = valeurEntiers64(cr, rd, valeurs);
    v.normaliserDims();
    return v;
}

bool plageEntiere(const Valeur& debut, const Valeur& pas, const Valeur& fin, PlageEntiere& p) {
    const Valeur* operandes[3] = {&debut, &pas, &fin};
    const Valeur* entier = nullptr;
    for (const Valeur* o : operandes) {
        if (!classeEntiere(o->classe)) continue;
        if (entier && entier->classe != o->classe)
            erreur("MatLibre:colon:classes",
                   "Colon operands must be of the same integer class, or doubles.");
        entier = o;
    }
    if (!entier) return false;
    p.classe = entier->classe;
    p.nombre = 0;
    for (const Valeur* o : operandes)
        if (!classeEntiere(o->classe) && !o->re.empty() && std::isnan(o->re[0])) return true;
    auto valeur = [&](const Valeur& o, Classe c) {
        if (classeEntiere(o.classe)) return entierExact(o, 0);
        return depuisDouble(o.re.empty() ? 0.0 : o.re[0], c);
    };
    const Int128 a = valeur(debut, p.classe), b = valeur(fin, p.classe);
    p.debut = a;
    // Le pas s'arrondit sans saturer dans la classe : il peut être négatif
    // pour une classe non signée, ou dépasser intmax('int64') dans une plage
    // uint64. Au-delà de 2^65, il ne laisse que le début, comme un infini.
    Int128 s;
    if (classeEntiere(pas.classe)) {
        s = entierExact(pas, 0);
    } else {
        const double x = pas.re.empty() ? 0.0 : pas.re[0];
        const double borne = 36893488147419103232.0;   // 2^65
        const double arrondi = x < 0 ? -std::floor(-x + 0.5) : std::floor(x + 0.5);
        s = arrondi >= borne ? ((Int128)1 << 65)
            : arrondi <= -borne ? -((Int128)1 << 65) : (Int128)arrondi;
    }
    p.pas = s;
    if (s == 0 || (s > 0 && a > b) || (s < 0 && a < b)) return true;
    p.nombre = (b - a) / s + 1;
    return true;
}

std::string texteEntier(Int128 x) {
    if (x == 0) return "0";
    const bool negatif = x < 0;
    // -2^127 n'a pas d'opposé, mais aucun int64 ni uint64 n'en approche.
    UInt128 u = negatif ? (UInt128)(-x) : (UInt128)x;
    std::string chiffres;
    while (u > 0) {
        chiffres.insert(chiffres.begin(), (char)('0' + (int)(u % 10)));
        u /= 10;
    }
    return negatif ? "-" + chiffres : chiffres;
}

}  // namespace matlibre
