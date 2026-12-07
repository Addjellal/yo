// Entiers64.cpp — int64 et uint64 exacts (P43). Voir Entiers64.h.
#include "matlibre/Entiers64.h"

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
