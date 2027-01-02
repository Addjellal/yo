// Tableaux.cpp — réductions et manipulations de tableaux.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <complex>
#include <cstdlib>
#include <map>
#include <numeric>
#include <set>

#include "matlibre/AlgebreLineaire.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Creux.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

Valeur enDouble(const Valeur& v) {
    // Une cellule, une structure, un objet ou une poignee n'ont pas de
    // « re » : les parcourir sortait du tableau.
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Objet || v.classe == Classe::Fonction)
        erreur("MATLAB:UndefinedFunction",
               "Undefined function for input arguments of type '" + v.classeNom() + "'.");
    if (v.classe == Classe::Chaine || v.classe == Classe::Caractere) return versDouble(v);
    return v;
}

int dimensionArgument(std::vector<Valeur>& args, std::size_t position, const Valeur& v) {
    if (args.size() > position && !args[position].estVide() &&
        !(args[position].estTexte() || args[position].estChaine())) {
        exigerNumerique(args[position], "dim");
        int d = (int)args[position].scal() - 1;
        exigerDimension(d);
        return d;
    }
    return dimensionParDefaut(v);
}

bool omettreNaN(const std::vector<Valeur>& args) {
    for (const auto& a : args)
        if ((a.estTexte() || a.estChaine())) {
            std::string s = a.versTexte();
            if (s == "omitnan") return true;
        }
    return false;
}

// Une réduction le long d'une dimension de longueur nulle rend l'élément
// neutre à chaque place : prod(zeros(0, 3)) vaut ones(1, 3), all(zeros(0,
// 3)) true(1, 3). Le parcours des tranches n'en visite aucune : on remplit.
static Valeur remplirSiVide(Valeur r, const Valeur& v, int dim, double neutre) {
    Dims d = v.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    if (d[(std::size_t)dim] == 0)
        for (auto& x : r.re) x = neutre;
    return r;
}

// Un tableau vide ne se réduit à un scalaire que s'il est 0 x 0 et qu'on
// ne dit pas selon quelle dimension, ou qu'on les prend toutes : sum([])
// vaut 0, mais sum(zeros(0, 3)) vaut zeros(1, 3) et sum(zeros(0, 5), 2)
// zeros(0, 1), comme dans MATLAB.
static bool videScalaire(std::vector<Valeur>& args) {
    const Valeur& v = args[0];
    if (!v.estVide()) return false;
    bool dimDonnee = args.size() > 1 && !args[1].estVide() &&
                     !(args[1].estTexte() || args[1].estChaine());
    if (dimDonnee) return false;
    if (optionToutesDimensions(args)) return true;
    return v.dims.size() == 2 && v.dims[0] == 0 && v.dims[1] == 0;
}

Valeur reductionSomme(const Valeur& brut, int dim, bool produit, bool sansNaN) {
    Valeur v = enDouble(brut);
    if (v.estComplexe()) {
        Dims d = v.dims;
        while ((int)d.size() <= dim) d.push_back(1);
        Dims rd = d;
        rd[(std::size_t)dim] = 1;
        if (!produit) {
            // Une somme se decompose : parties reelle et imaginaire
            // s'additionnent chacune de leur cote.
            Valeur partieRe = v, partieIm = v;
            partieRe.im.clear();
            partieIm.re = v.im;
            partieIm.im.clear();
            Valeur sr = reductionSomme(partieRe, dim, false, sansNaN);
            Valeur si = reductionSomme(partieIm, dim, false, sansNaN);
            sr.assurerImaginaire();
            for (std::size_t k = 0; k < sr.re.size(); ++k) sr.im[k] = si.re[k];
            sr.compacter();
            return sr;
        }
        // Un produit, lui, ne se decompose pas : (a+ib)(c+id) melange les
        // deux parties. On multiplie donc en complexes.
        Valeur r = Valeur::matriceDims(rd);
        r.assurerImaginaire();
        std::size_t interne = 1;
        for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
        std::size_t taille = (std::size_t)d[(std::size_t)dim];
        std::size_t externe = (taille && interne) ? v.nelem() / (interne * taille) : 0;
        for (std::size_t a = 0; a < externe; ++a)
            for (std::size_t b = 0; b < interne; ++b) {
                std::complex<double> acc(1.0, 0.0);
                for (std::size_t i = 0; i < taille; ++i) {
                    std::size_t p = a * interne * taille + b + i * interne;
                    std::complex<double> z(v.re[p], v.im[p]);
                    if (sansNaN && (std::isnan(z.real()) || std::isnan(z.imag()))) continue;
                    acc *= z;
                }
                std::size_t q = a * interne + b;
                r.re[q] = acc.real();
                r.im[q] = acc.imag();
            }
        r.compacter();
        return r;
    }
    return remplirSiVide(reduire(v, dim, false, [produit, sansNaN](const std::vector<double>& t) {
        double acc = produit ? 1.0 : 0.0;
        for (double x : t) {
            if (sansNaN && std::isnan(x)) continue;
            if (produit) acc *= x;
            else acc += x;
        }
        return acc;
    }), v, dim, produit ? 1.0 : 0.0);
}

// La classe d'une somme ou d'un produit, comme MATLAB la fixe : un single
// reste single, tout le reste — entiers compris — donne un double
// (« default » ; sum d'une image uint8 ne sature pas à 255) ; « 'native' »
// garde la classe de l'entrée, « 'double' » impose le double.
static Classe classeReduction(const std::vector<Valeur>& args) {
    const Classe c = args[0].classe;
    std::string type = "default";
    for (std::size_t k = 1; k < args.size(); ++k)
        if (args[k].estTexte() || args[k].estChaine()) {
            const std::string t = args[k].versTexte();
            if (t == "double" || t == "native" || t == "default") type = t;
        }
    if (type == "double") return Classe::Double;
    if (c == Classe::Simple) return c;
    if (type == "native" && (classeEntiere(c) || c == Classe::Logique)) return c;
    return Classe::Double;
}

// Somme ou produit d'entiers dans leur classe (« 'native' ») : sur 128
// bits, exact — sum(int64([2^62 1]), 'native') garde son dernier chiffre —
// et saturé à chaque pas, dans l'ordre, comme cumsum : la documentation de
// sum prévient qu'un entier signé accumulé dans sa classe dépend de
// l'ordre des additions, ce que la saturation finale seule ne ferait pas.
static Valeur reductionEntiere(const Valeur& v, int dim, bool produit, Classe sortie) {
    Dims d = v.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    Dims rd = d;
    rd[(std::size_t)dim] = 1;
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
    const std::size_t taille = (std::size_t)d[(std::size_t)dim];
    std::size_t externe = 1;
    for (std::size_t k = (std::size_t)dim + 1; k < d.size(); ++k) externe *= (std::size_t)d[k];
    std::vector<Int128> valeurs(interne * externe, produit ? 1 : 0);
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b) {
            Int128 acc = produit ? 1 : 0;
            for (std::size_t i = 0; i < taille; ++i) {
                const Int128 x = entierExact(v, a * interne * taille + b + i * interne);
                acc = saturer128(produit ? produitSature(acc, x) : acc + x, sortie);
            }
            valeurs[a * interne + b] = acc;
        }
    Valeur r = valeurEntiers64(sortie, rd, valeurs);
    r.normaliserDims();
    return r;
}

// sum et prod : la réduction en double, puis la classe de MATLAB ; un
// tableau d'entiers non vide se réduit exactement, dans sa classe.
static Valeur sommeOuProduit(std::vector<Valeur>& args, bool produit) {
    const Classe sortie = classeReduction(args);
    if (videScalaire(args)) {
        Valeur r = Valeur::scalaire(produit ? 1 : 0);
        return sortie == Classe::Double ? r : appliquerClasse(r, sortie);
    }
    const bool toutes = optionToutesDimensions(args);
    const Valeur source = toutes ? aplatirColonne(args[0]) : args[0];
    const int dim = toutes ? 0 : dimensionArgument(args, 1, args[0]);
    if (classeEntiere(source.classe) && classeEntiere(sortie) && source.im.empty() &&
        !source.estVide())
        return reductionEntiere(source, dim, produit, sortie);
    Valeur r = reductionSomme(source, dim, produit, omettreNaN(args));
    return sortie == Classe::Double || r.classe == sortie ? r : appliquerClasse(r, sortie);
}

FONCTION(fnSum) {
    INUTILISE
    exigerArguments(args, 1, 4, "sum");
    return {sommeOuProduit(args, false)};
}
FONCTION(fnProd) {
    INUTILISE
    exigerArguments(args, 1, 4, "prod");
    return {sommeOuProduit(args, true)};
}

// Cumul d'un tableau d'entiers, dans sa classe : MATLAB rend un cumsum,
// cumprod, cummax ou cummin de la classe de l'entrée, et sature à chaque
// pas, dans l'ordre (la documentation de cumsum prévient que l'ordre des
// additions change le résultat d'un entier signé). Les valeurs exactes
// d'un int64 ou d'un uint64 y entrent sur 128 bits.
enum class Cumul { Somme, Produit };
static Valeur cumulEntier(const Valeur& v, int dim, Cumul op, bool inverse) {
    Dims d = v.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
    const std::size_t taille = (std::size_t)d[(std::size_t)dim];
    const std::size_t externe = (taille && interne) ? v.nelem() / (interne * taille) : 0;
    std::vector<Int128> valeurs(v.nelem());
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b) {
            Int128 acc = 0;
            for (std::size_t i = 0; i < taille; ++i) {
                const std::size_t p =
                    a * interne * taille + b + (inverse ? taille - 1 - i : i) * interne;
                const Int128 x = entierExact(v, p);
                if (i == 0) acc = x;
                else if (op == Cumul::Somme) acc = saturer128(acc + x, v.classe);
                else acc = saturer128(produitSature(acc, x), v.classe);
                valeurs[p] = acc;
            }
        }
    return valeurEntiers64(v.classe, v.dims, valeurs);
}

Valeur cumulatif(const Valeur& brut, int dim, bool produit, bool omettre = false,
                 bool inverse = false) {
    if (classeEntiere(brut.classe) && brut.im.empty())
        return cumulEntier(brut, dim, produit ? Cumul::Produit : Cumul::Somme, inverse);
    Valeur v = enDouble(brut);
    Valeur r = v;
    // La classe de l'entrée, sauf un logique (ou un texte) qui donne un double.
    const bool simple = brut.classe == Classe::Simple;
    r.classe = simple ? Classe::Simple : Classe::Double;
    Dims d = v.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
    std::size_t taille = (std::size_t)d[(std::size_t)dim];
    std::size_t externe = (taille && interne) ? v.nelem() / (interne * taille) : 0;
    if (v.estComplexe()) {
        // Le cumul porte sur les complexes entiers : pour un produit, les
        // parties reelle et imaginaire ne peuvent pas etre cumulees
        // separement.
        r.assurerImaginaire();
        for (std::size_t a = 0; a < externe; ++a)
            for (std::size_t b = 0; b < interne; ++b) {
                std::complex<double> acc = produit ? std::complex<double>(1.0, 0.0)
                                                   : std::complex<double>(0.0, 0.0);
                for (std::size_t i = 0; i < taille; ++i) {
                    std::size_t p =
                        a * interne * taille + b + (inverse ? taille - 1 - i : i) * interne;
                    std::complex<double> z(v.re[p], v.im[p]);
                    if (omettre && (std::isnan(z.real()) || std::isnan(z.imag())))
                        z = produit ? 1.0 : 0.0;
                    if (produit) acc *= z;
                    else acc += z;
                    r.re[p] = acc.real();
                    r.im[p] = acc.imag();
                }
            }
        r.compacter();
        return r;
    }
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b) {
            double acc = produit ? 1.0 : 0.0;
            for (std::size_t i = 0; i < taille; ++i) {
                std::size_t p =
                        a * interne * taille + b + (inverse ? taille - 1 - i : i) * interne;
                // « omitnan » traite un NaN comme un terme neutre : le
                // cumul reprend là où il en était au lieu de rester NaN
                // jusqu'au bout de la colonne.
                if (!(omettre && std::isnan(v.re[p]))) {
                    if (produit) acc *= v.re[p];
                    else acc += v.re[p];
                    // Un single cumule en simple précision, pas à pas.
                    if (simple) acc = (double)(float)acc;
                }
                r.re[p] = acc;
            }
        }
    return r;
}

static std::string minusculesAscii(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// cumsum(A,dim,direction,nanflag) : « reverse » cumule du dernier au
// premier, « omitnan » compte un NaN pour 0, ou 1 dans un produit.
static Valeur cumulAvecOptions(std::vector<Valeur>& args, bool produit) {
    const char* nom = produit ? "cumprod" : "cumsum";
    exigerArguments(args, 1, 5, nom);
    bool omettre = false, inverse = false;
    std::vector<Valeur> reste = {args[0]};
    for (std::size_t k = 1; k < args.size(); ++k) {
        if (!args[k].estTexte() && !args[k].estChaine()) {
            reste.push_back(args[k]);
            continue;
        }
        const std::string option = minusculesAscii(args[k].versTexte());
        if (option == "forward" || option == "reverse") inverse = option == "reverse";
        else if (option == "omitnan" || option == "omitmissing") omettre = true;
        else if (option == "includenan" || option == "includemissing") omettre = false;
        else
            erreur(std::string("MATLAB:") + nom + ":unknownOption",
                   "Unknown option '" + args[k].versTexte() + "'.");
    }
    exigerArguments(reste, 1, 2, nom);
    return cumulatif(args[0], dimensionArgument(reste, 1, args[0]), produit, omettre, inverse);
}

FONCTION(fnCumsum) {
    INUTILISE
    return {cumulAvecOptions(args, false)};
}
FONCTION(fnCumprod) {
    INUTILISE
    return {cumulAvecOptions(args, true)};
}

// Les options de max, min, cummax et cummin (pages max, min, cummax) :
// « omitnan » et « includenan », sous leurs quatre noms, « linear »,
// ComparisonMethod, et les dimensions.
struct OptionsExtremum {
    bool inclure = false;          // un manquant l'emporte
    bool lineaire = false;         // des indices linéaires dans A
    bool toutes = false;           // « all »
    bool inverse = false;          // « reverse » : du dernier au premier
    enum class Mesure { Auto, Reelle, Module } mesure = Mesure::Auto;
    std::vector<int> dims;         // vide : la première qui n'est pas 1
    bool module(bool complexe) const {
        return mesure == Mesure::Module || (mesure == Mesure::Auto && complexe);
    }
};

static OptionsExtremum lireOptionsExtremum(const std::vector<Valeur>& args, std::size_t depuis,
                                           const char* nom, bool cumul) {
    OptionsExtremum o;
    const std::string id = std::string("MATLAB:") + nom + ":unknownOption";
    for (std::size_t k = depuis; k < args.size(); ++k) {
        if (!args[k].estTexte() && !args[k].estChaine()) {
            if (args[k].estVide()) continue;
            if (cumul && args[k].nelem() != 1)
                erreur("MATLAB:getdimarg:dimensionMustBePositiveInteger",
                       "Dimension argument must be a positive integer scalar within indexing "
                       "range.");
            for (double x : enDouble(args[k]).re) {
                if (!(x >= 1) || x != std::floor(x) || x > 2147483647.0)
                    erreur("MATLAB:getdimarg:dimensionMustBePositiveInteger",
                           "Dimension argument must be a positive integer scalar within indexing "
                           "range.");
                const int d = (int)x - 1;
                if (std::find(o.dims.begin(), o.dims.end(), d) != o.dims.end())
                    erreur("MATLAB:getdimarg:vecDimsMustBeUniquePositiveIntegers",
                           "Vector of dimensions must contain unique positive integers.");
                o.dims.push_back(d);
            }
            continue;
        }
        const std::string option = minusculesAscii(args[k].versTexte());
        if (option == "omitnan" || option == "omitmissing" || option == "omitnat" ||
            option == "omitundefined") {
            o.inclure = false;
        } else if (option == "includenan" || option == "includemissing" ||
                   option == "includenat" || option == "includeundefined") {
            o.inclure = true;
        } else if (!cumul && option == "all") {
            o.toutes = true;
        } else if (!cumul && option == "linear") {
            o.lineaire = true;
        } else if (cumul && (option == "forward" || option == "reverse")) {
            o.inverse = option == "reverse";
        } else if (!cumul && option == "comparisonmethod") {
            if (k + 1 >= args.size())
                erreur(id, "Name-value arguments must come in pairs.");
            const std::string mesure = minusculesAscii(args[++k].versTexte());
            if (mesure == "auto") o.mesure = OptionsExtremum::Mesure::Auto;
            else if (mesure == "real") o.mesure = OptionsExtremum::Mesure::Reelle;
            else if (mesure == "abs") o.mesure = OptionsExtremum::Mesure::Module;
            else erreur(id, "'ComparisonMethod' must be 'auto', 'real', or 'abs'.");
        } else {
            erreur(id, "Unknown option '" + args[k].versTexte() + "'.");
        }
    }
    return o;
}

// X l'emporte-t-il sur Y ? Par le module, l'argument départageant les
// égalités ; ou par la partie réelle, puis l'imaginaire.
static bool depasse(std::complex<double> x, std::complex<double> y, bool module, bool maximum) {
    double a = module ? std::abs(x) : x.real(), b = module ? std::abs(y) : y.real();
    if (a == b) {
        a = module ? std::arg(x) : x.imag();
        b = module ? std::arg(y) : y.imag();
    }
    return maximum ? a > b : a < b;
}

static std::complex<double> complexeEn(const Valeur& v, std::size_t k) {
    return {v.re[k], v.im.empty() ? 0.0 : v.im[k]};
}
static bool manquant(std::complex<double> z) {
    return std::isnan(z.real()) || std::isnan(z.imag());
}

// max(A,B) élément par élément, avec toutes les options.
static Valeur extremumDeux(const Valeur& a, const Valeur& b, Classe cr, const OptionsExtremum& o,
                           bool maximum) {
    const Dims rd = dimsDiffusees(a.dims, b.dims);
    const bool complexe = a.estComplexe() || b.estComplexe();
    const bool module = o.module(complexe);
    Valeur r = Valeur::matriceDims(rd);
    if (complexe) r.assurerImaginaire();
    for (std::size_t k = 0; k < r.re.size(); ++k) {
        const std::complex<double> x = complexeEn(a, indexDiffuse(k, rd, a.dims));
        const std::complex<double> y = complexeEn(b, indexDiffuse(k, rd, b.dims));
        std::complex<double> z = x;
        if (manquant(x)) z = o.inclure ? x : y;
        else if (manquant(y)) z = o.inclure ? y : x;
        else if (depasse(y, x, module, maximum)) z = y;
        r.re[k] = z.real();
        if (complexe) r.im[k] = z.imag();
    }
    if (complexe) r.compacter();
    r.classe = Classe::Double;
    return convertirValeurVers(r, cr);
}

// max(A,[],dims,...) en une passe : chaque élément de A va à la case du
// résultat que donnent ses coordonnées hors des dimensions réduites.
static std::vector<Valeur> extremumReduit(const Valeur& v, const OptionsExtremum& o, int nargout,
                                          bool maximum) {
    Dims d = v.dims;
    std::vector<int> reduites = o.dims;
    if (reduites.empty()) reduites.push_back(dimensionParDefaut(v));
    for (int x : reduites)
        if ((std::size_t)x >= d.size() && x < 64) d.resize((std::size_t)x + 1, 1);
    Dims rd = d;
    std::vector<char> reduite(d.size(), 0);
    for (int x : reduites)
        if ((std::size_t)x < d.size()) {
            reduite[(std::size_t)x] = 1;
            if (d[(std::size_t)x] != 0) rd[(std::size_t)x] = 1;
        }
    const std::size_t n = produitDims(rd);
    constexpr std::size_t aucun = (std::size_t)-1;
    std::vector<std::size_t> place(n, aucun);
    Valeur idx = Valeur::matriceDims(rd);
    std::fill(idx.re.begin(), idx.re.end(), 1.0);
    const bool complexe = v.estComplexe(), module = o.module(complexe), exact = aEntiers64(v);
    // Le pas de chaque dimension dans le résultat et dans la tranche.
    std::vector<std::size_t> pasSortie(d.size(), 0), pasTranche(d.size(), 0), c(d.size(), 0);
    std::size_t ps = 1, pt = 1;
    for (std::size_t k = 0; k < d.size(); ++k) {
        if (reduite[k]) { pasTranche[k] = pt; pt *= (std::size_t)d[k]; }
        else { pasSortie[k] = ps; ps *= (std::size_t)d[k]; }
    }
    std::size_t sortie = 0, tranche = 0;
    const std::size_t total = n ? v.nelem() : 0;
    std::vector<std::size_t> premier;   // sans gagnant : le premier de la tranche
    if (total) premier.assign(n, aucun);
    for (std::size_t p = 0; p < total; ++p) {
        std::size_t& tenant = place[sortie];
        if (premier[sortie] == aucun) premier[sortie] = p;
        bool gagne;
        if (exact) {
            gagne = tenant == aucun ||
                    (maximum ? entierExact(v, p) > entierExact(v, tenant)
                             : entierExact(v, p) < entierExact(v, tenant));
        } else {
            const std::complex<double> x = complexeEn(v, p);
            if (manquant(x))
                gagne = o.inclure && (tenant == aucun || !manquant(complexeEn(v, tenant)));
            else if (tenant == aucun) gagne = true;
            else {
                const std::complex<double> y = complexeEn(v, tenant);
                gagne = !manquant(y) && depasse(x, y, module, maximum);
            }
        }
        if (gagne) {
            tenant = p;
            idx.re[sortie] = (double)((o.lineaire ? p : tranche) + 1);
        }
        for (std::size_t k = 0; k < d.size(); ++k) {
            sortie += pasSortie[k];
            tranche += pasTranche[k];
            if (++c[k] < (std::size_t)d[k]) break;
            c[k] = 0;
            sortie -= pasSortie[k] * (std::size_t)d[k];
            tranche -= pasTranche[k] * (std::size_t)d[k];
        }
    }
    Valeur res = Valeur::matriceDims(rd);
    if (complexe) res.assurerImaginaire();
    std::vector<Int128> exacts;
    if (exact) exacts.resize(n);
    for (std::size_t k = 0; k < n && total; ++k) {
        if (exact) {
            exacts[k] = entierExact(v, place[k]);
            continue;
        }
        res.re[k] = place[k] == aucun ? NAN : v.re[place[k]];
        if (complexe) res.im[k] = place[k] == aucun ? NAN : v.im[place[k]];
        if (place[k] == aucun && o.lineaire) idx.re[k] = (double)(premier[k] + 1);
    }
    if (exact) res = valeurEntiers64(v.classe, rd, exacts);
    else res.classe = v.classe == Classe::Logique ? Classe::Double : v.classe;
    res.normaliserDims();
    idx.normaliserDims();
    if (nargout >= 2) return {res, idx};
    return {res};
}

// max / min : trois formes documentées.
std::vector<Valeur> extremum(Interpreteur& it, std::vector<Valeur>& args, int nargout,
                             bool maximum) {
    (void)it;
    const char* nom = maximum ? "max" : "min";
    exigerArguments(args, 1, 8, nom);
    if (args.size() > 2) {
        const OptionsExtremum o = lireOptionsExtremum(args, 2, nom, false);
        const bool deux = !args[1].estVide();
        if (deux && (o.lineaire || o.toutes || !o.dims.empty()))
            erreur(std::string("MATLAB:") + nom + ":caseNotSupported",
                   std::string(maximum ? "MAX" : "MIN") +
                       " with two matrices to compare and a working dimension is not supported.");
        const bool speciale = o.inclure || o.mesure != OptionsExtremum::Mesure::Auto ||
                              o.dims.size() > 1 || o.lineaire;
        const Valeur a = enDouble(args[0]);
        if (deux) {
            const Valeur b = enDouble(args[1]);
            const Classe cr = classeResultat(args[0], args[1], nom);
            if (speciale && !classe64(cr)) return {extremumDeux(a, b, cr, o, maximum)};
            args.resize(2);
        } else if (o.toutes) {
            OptionsExtremum plat = o;
            plat.dims = {0};
            return extremumReduit(aplatirColonne(a), plat, nargout, maximum);
        } else if (speciale || a.estComplexe()) {
            return extremumReduit(a, o, nargout, maximum);
        } else {
            const Valeur dim = o.dims.empty() ? Valeur() : Valeur::scalaire(o.dims[0] + 1);
            args.resize(o.dims.empty() ? 1 : 2);
            if (!o.dims.empty()) args.push_back(dim);
        }
    } else if (args[0].estComplexe() || (args.size() == 2 && args[1].estComplexe())) {
        // Le module, puis l'argument : la page le dit des complexes.
        const Valeur a = enDouble(args[0]);
        if (args.size() == 1) return extremumReduit(a, OptionsExtremum(), nargout, maximum);
        if (!args[1].estVide())
            return {extremumDeux(a, enDouble(args[1]), classeResultat(args[0], args[1], nom),
                                 OptionsExtremum(), maximum)};
    }
    // « max(A, B) » aussi quand B est vide : le résultat l'est, à la taille que
    // donnent les deux. Des tailles sans rapport, « max([1 2 3], []) », restent
    // lues comme « max(A, [], dim) ».
    bool compatibles = args.size() == 2;
    if (compatibles)
        for (std::size_t k = 0; k < std::max(args[0].dims.size(), args[1].dims.size()); ++k) {
            const int da = k < args[0].dims.size() ? args[0].dims[k] : 1;
            const int db = k < args[1].dims.size() ? args[1].dims[k] : 1;
            compatibles = compatibles && (da == db || da == 1 || db == 1);
        }
    if (args.size() >= 2 && (!args[1].estVide() || compatibles)) {
        Valeur a = enDouble(args[0]), b = enDouble(args[1]);
        Classe cr = classeResultat(args[0], args[1], nom);
        // int64 et uint64 : la comparaison exacte, élément par élément ; un
        // NaN cède la place à l'autre, comme dans MATLAB.
        if (classe64(cr) && a.im.empty() && b.im.empty()) {
            const Dims rd = dimsDiffusees(a.dims, b.dims);
            std::vector<Int128> valeurs(produitDims(rd));
            for (std::size_t k = 0; k < valeurs.size(); ++k) {
                const std::size_t ia = indexDiffuse(k, rd, a.dims);
                const std::size_t ib = indexDiffuse(k, rd, b.dims);
                const bool nanA = !classeEntiere(a.classe) && std::isnan(a.re[ia]);
                const bool nanB = !classeEntiere(b.classe) && std::isnan(b.re[ib]);
                const Int128 x = classeEntiere(a.classe) ? saturer128(entierExact(a, ia), cr)
                                                         : depuisDouble(a.re[ia], cr);
                const Int128 y = classeEntiere(b.classe) ? saturer128(entierExact(b, ib), cr)
                                                         : depuisDouble(b.re[ib], cr);
                valeurs[k] = nanA ? y : nanB ? x : maximum ? std::max(x, y) : std::min(x, y);
            }
            return {valeurEntiers64(cr, rd, valeurs)};
        }
        return {diffuser(a, b,
                         [maximum](double x, double y) {
                             if (std::isnan(x)) return y;
                             if (std::isnan(y)) return x;
                             return maximum ? std::max(x, y) : std::min(x, y);
                         },
                         cr)};
    }
    Valeur v = enDouble(args[0]);
    if (v.estVide()) {
        // On ne rend l'indice que s'il est demande. Le rendre toujours
        // faisait de « max([]) » une liste de deux valeurs : passee en
        // argument, elle en comptait deux, et « isempty(max([])) »
        // echouait sur un « trop d'arguments » incomprehensible.
        //
        // La taille est celle de la page max : « If size(A,dim) is 0, then M
        // is an empty array with the same size as A », sinon 1 selon DIM ; et
        // sans DIM, la première dimension qui n'est pas 1.
        const std::size_t selon =
            (std::size_t)(args.size() >= 3 ? (int)args[2].scal() - 1 : dimensionParDefaut(v));
        Dims taille = v.dims;
        if (selon < taille.size() && taille[selon] != 0) taille[selon] = 1;
        Valeur m = Valeur::matriceDims(taille);
        const Valeur rangs = m;
        m.classe = v.classe == Classe::Logique ? Classe::Double : v.classe;
        if (nargout >= 2) return {m, rangs};
        return {m};
    }
    int dim = args.size() >= 3 ? (int)args[2].scal() - 1 : dimensionParDefaut(v);
    Dims d = v.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    Dims rd = d;
    rd[(std::size_t)dim] = 1;
    Valeur res = Valeur::matriceDims(rd);
    Valeur idx = Valeur::matriceDims(rd);
    res.classe = v.classe == Classe::Logique ? Classe::Double : v.classe;
    bool complexe = v.estComplexe();
    if (complexe) res.assurerImaginaire();
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
    std::size_t taille = (std::size_t)d[(std::size_t)dim];
    std::size_t externe = (taille && interne) ? v.nelem() / (interne * taille) : 0;
    // int64 et uint64 : les valeurs exactes départagent ce que les doubles
    // confondent (intmax et intmax - 1 ont le même double).
    const bool exact = aEntiers64(v);
    std::vector<Int128> exacts;
    if (exact) exacts.resize(produitDims(rd));
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b) {
            std::size_t meilleur = 0;
            double meilleureCle = NAN;
            bool trouve = false;
            if (exact) {
                Int128 meilleurExact = 0;
                for (std::size_t i = 0; i < taille; ++i) {
                    const Int128 x = entierExact(v, a * interne * taille + b + i * interne);
                    if (i == 0 || (maximum ? x > meilleurExact : x < meilleurExact)) {
                        meilleurExact = x;
                        meilleur = i;
                    }
                }
                exacts[a * interne + b] = meilleurExact;
                idx.re[a * interne + b] = (double)(meilleur + 1);
                continue;
            }
            for (std::size_t i = 0; i < taille; ++i) {
                std::size_t p = a * interne * taille + b + i * interne;
                double cle = complexe ? std::hypot(v.re[p], v.im[p]) : v.re[p];
                if (std::isnan(cle)) continue;
                if (!trouve || (maximum ? cle > meilleureCle : cle < meilleureCle)) {
                    meilleureCle = cle;
                    meilleur = i;
                    trouve = true;
                }
            }
            std::size_t sortiePos = a * interne + b;
            std::size_t source = a * interne * taille + b + meilleur * interne;
            res.re[sortiePos] = trouve ? v.re[source] : NAN;
            if (complexe) res.im[sortiePos] = trouve ? v.im[source] : NAN;
            idx.re[sortiePos] = (double)(meilleur + 1);
        }
    if (exact) res = valeurEntiers64(v.classe, rd, exacts);
    res.normaliserDims();
    idx.normaliserDims();
    if (nargout >= 2) return {res, idx};
    return {res};
}

FONCTION(fnMax) { return extremum(it, args, nargout, true); }
FONCTION(fnMin) { return extremum(it, args, nargout, false); }

// Le cumul d'un extremum, comme celui d'une somme : suivant une dimension,
// du premier au dernier ou l'inverse. Le résultat a la taille et la classe
// de l'entrée. En ignorant les manquants, ceux qui viennent avant le premier
// nombre le restent ; sans les ignorer, tout ce qui suit l'est.
static Valeur cumulExtremum(const Valeur& brut, const OptionsExtremum& o, bool maximum) {
    const Valeur v = enDouble(brut);
    Valeur r = v;
    r.classe = brut.classe == Classe::Caractere ? Classe::Double : brut.classe;
    const int dim = o.dims.empty() ? dimensionParDefaut(v) : o.dims[0];
    if ((std::size_t)dim >= v.dims.size()) return r;
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)v.dims[(std::size_t)k];
    const std::size_t taille = (std::size_t)v.dims[(std::size_t)dim];
    const std::size_t externe = (taille && interne) ? v.nelem() / (interne * taille) : 0;
    const bool complexe = v.estComplexe(), module = o.module(complexe), exact = aEntiers64(v);
    std::vector<Int128> exacts;
    if (exact) exacts.resize(v.nelem());
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b) {
            std::size_t tenant = (std::size_t)-1;
            for (std::size_t i = 0; i < taille; ++i) {
                const std::size_t p =
                    a * interne * taille + b + (o.inverse ? taille - 1 - i : i) * interne;
                if (exact) {
                    const Int128 x = entierExact(v, p);
                    if (i == 0 || (maximum ? x > entierExact(v, tenant) : x < entierExact(v, tenant)))
                        tenant = p;
                    exacts[p] = entierExact(v, tenant);
                    continue;
                }
                const std::complex<double> x = complexeEn(v, p);
                if (i == 0) tenant = p;
                else {
                    const std::complex<double> y = complexeEn(v, tenant);
                    if (manquant(y)) {
                        if (!o.inclure) tenant = p;
                    } else if (manquant(x) ? o.inclure : depasse(x, y, module, maximum)) {
                        tenant = p;
                    }
                }
                r.re[p] = v.re[tenant];
                if (complexe) r.im[p] = v.im[tenant];
            }
        }
    if (exact) return valeurEntiers64(v.classe, v.dims, exacts);
    return r;
}

FONCTION(fnCummax) {
    INUTILISE
    exigerArguments(args, 1, 6, "cummax");
    return {cumulExtremum(args[0], lireOptionsExtremum(args, 1, "cummax", true), true)};
}
FONCTION(fnCummin) {
    INUTILISE
    exigerArguments(args, 1, 6, "cummin");
    return {cumulExtremum(args[0], lireOptionsExtremum(args, 1, "cummin", true), false)};
}

// ------------------------------------------------------------------- tri

std::vector<Valeur> trier(std::vector<Valeur>& args, int nargout) {
    exigerArguments(args, 1, 7, "sort");
    const Valeur& v = args[0];
    bool descendant = false;
    int dim = -1;
    // Où vont les valeurs manquantes — NaN, <missing> : « 'auto' » les met
    // en dernier en ordre croissant, en premier en ordre décroissant.
    std::string place = "auto", mesure = "auto";
    for (std::size_t k = 1; k < args.size(); ++k) {
        if (args[k].estTexte() || args[k].estChaine()) {
            std::string mode = args[k].versTexte();
            for (auto& c : mode) c = (char)std::tolower((unsigned char)c);
            // Un mode inconnu ne se replie pas en silence sur le tri
            // croissant : « sort(x, 'decroissant') » rendait alors
            // l'inverse de ce qu'on demandait, sans rien dire.
            if (mode == "descend") {
                descendant = true;
            } else if (mode == "missingplacement" || mode == "comparisonmethod") {
                const bool ou = mode[0] == 'm';
                if (k + 1 >= args.size())
                    erreur("MATLAB:sort:nameValuePairs", "Name-value arguments must come in pairs.");
                std::string valeur = args[++k].versTexte();
                for (auto& c : valeur) c = (char)std::tolower((unsigned char)c);
                const bool admise = valeur == "auto" ||
                                    (ou ? valeur == "first" || valeur == "last"
                                        : valeur == "real" || valeur == "abs");
                if (!admise)
                    erreur("MATLAB:sort:invalidOption",
                           ou ? "'MissingPlacement' must be 'auto', 'first', or 'last'."
                              : "'ComparisonMethod' must be 'auto', 'real', or 'abs'.");
                (ou ? place : mesure) = valeur;
            } else if (mode != "ascend") {
                erreur("MATLAB:sort:invalidDirection",
                       "Invalid direction. Use 'ascend' or 'descend'.");
            }
        } else if (!args[k].estVide()) {
            dim = (int)args[k].scal() - 1;
        }
    }
    const bool manquantesDevant = place == "first" || (place == "auto" && descendant);
    if (v.classe == Classe::Cellule) {
        // Tri lexicographique de textes.
        std::size_t n = v.nelem();
        std::vector<std::size_t> ordre(n);
        std::iota(ordre.begin(), ordre.end(), 0);
        std::vector<std::string> cles(n);
        for (std::size_t k = 0; k < n; ++k) cles[k] = v.cellules[k].versTexte();
        std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t a, std::size_t b) {
            return descendant ? cles[a] > cles[b] : cles[a] < cles[b];
        });
        Valeur r = v;
        Valeur idx = Valeur::matriceDims(v.dims);
        for (std::size_t k = 0; k < n; ++k) {
            r.cellules[k] = v.cellules[ordre[k]];
            idx.re[k] = (double)(ordre[k] + 1);
        }
        if (nargout >= 2) return {r, idx};
        return {r};
    }
    if (dim < 0) dim = dimensionParDefaut(v);
    Dims d = v.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    Valeur r = v;
    Valeur idx = Valeur::matriceDims(d);
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
    std::size_t taille = (std::size_t)d[(std::size_t)dim];
    std::size_t externe = (taille && interne) ? v.nelem() / (interne * taille) : 0;
    if (v.classe == Classe::Chaine) {
        for (std::size_t a = 0; a < externe; ++a)
            for (std::size_t b = 0; b < interne; ++b) {
                auto place1 = [&](std::size_t i) { return a * interne * taille + b + i * interne; };
                std::vector<std::size_t> ordre(taille);
                std::iota(ordre.begin(), ordre.end(), 0);
                std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t x, std::size_t y) {
                    const std::string &p = v.chaines[place1(x)], &q = v.chaines[place1(y)];
                    const bool mp = chaineManquante(p), mq = chaineManquante(q);
                    if (mp || mq) return mp != mq && mp == manquantesDevant;
                    return descendant ? p > q : p < q;
                });
                for (std::size_t i = 0; i < taille; ++i) {
                    r.chaines[place1(i)] = v.chaines[place1(ordre[i])];
                    idx.re[place1(i)] = (double)(ordre[i] + 1);
                }
            }
        if (nargout >= 2) return {r, idx};
        return {r};
    }
    // « 'real' » range un complexe par sa partie réelle, puis imaginaire ;
    // « 'abs' » range un réel par sa valeur absolue.
    bool complexe = v.estComplexe();
    const bool parModule = mesure == "abs" || (mesure == "auto" && complexe);
    // int64 et uint64 : les valeurs exactes départagent ce que les doubles
    // confondent (intmax et intmax - 1 ont le même double).
    const bool exact = aEntiers64(v);
    std::vector<Int128> exacts(exact ? v.nelem() : 0);
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b) {
            std::vector<std::size_t> ordre(taille);
            std::iota(ordre.begin(), ordre.end(), 0);
            if (exact) {
                std::vector<Int128> cles(taille);
                for (std::size_t i = 0; i < taille; ++i)
                    cles[i] = entierExact(v, a * interne * taille + b + i * interne);
                const std::vector<Int128> valeurs = cles;
                if (parModule)
                    for (auto& x : cles) x = x < 0 ? -x : x;
                // Le tri est stable dans les deux sens, comme celui de MATLAB.
                std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t x, std::size_t y) {
                    return descendant ? cles[x] > cles[y] : cles[x] < cles[y];
                });
                for (std::size_t i = 0; i < taille; ++i) {
                    const std::size_t dst = a * interne * taille + b + i * interne;
                    exacts[dst] = valeurs[ordre[i]];
                    idx.re[dst] = (double)(ordre[i] + 1);
                }
                continue;
            }
            // Les clés, calculées une fois : le comparateur ne fait plus
            // que lire un tableau. Un complexe se range par module, puis
            // par angle dans ]-pi, pi] ; un NaN, réel ou complexe, est
            // « missing » : dernier en ordre croissant, premier en ordre
            // décroissant (MissingPlacement 'auto').
            std::vector<double> cles(taille), angles(complexe || parModule ? taille : 0);
            for (std::size_t i = 0; i < taille; ++i) {
                std::size_t p = a * interne * taille + b + i * interne;
                if (!complexe) {
                    cles[i] = parModule ? std::fabs(v.re[p]) : v.re[p];
                    // Deux réels de même module : l'angle, 0 puis pi.
                    if (parModule) angles[i] = v.re[p] < 0 ? std::acos(-1.0) : 0.0;
                } else if (std::isnan(v.re[p]) || std::isnan(v.im[p])) {
                    cles[i] = NAN;
                    angles[i] = 0.0;
                } else if (!parModule) {
                    cles[i] = v.re[p];
                    angles[i] = v.im[p];
                } else {
                    cles[i] = std::hypot(v.re[p], v.im[p]);
                    angles[i] = std::atan2(v.im[p], v.re[p]);
                }
            }
            std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t x, std::size_t y) {
                double cx = cles[x], cy = cles[y];
                if (std::isnan(cx) || std::isnan(cy))
                    return std::isnan(cx) != std::isnan(cy) &&
                           std::isnan(cx) == manquantesDevant;
                if (cx == cy && !angles.empty()) {
                    cx = angles[x];
                    cy = angles[y];
                }
                return descendant ? cx > cy : cx < cy;
            });
            for (std::size_t i = 0; i < taille; ++i) {
                std::size_t dst = a * interne * taille + b + i * interne;
                std::size_t src = a * interne * taille + b + ordre[i] * interne;
                r.re[dst] = v.re[src];
                if (complexe) r.im[dst] = v.im[src];
                idx.re[dst] = (double)(ordre[i] + 1);
            }
        }
    if (exact) r = valeurEntiers64(v.classe, v.dims, exacts);
    if (nargout >= 2) return {r, idx};
    return {r};
}

// Des poignées (objets graphiques, objets « handle »), sous forme de textes : la page unique
// accepte « a heterogeneous array [...] such as an array of graphics objects »,
// ismember « an array of handles to graphics objects », et leur ordre est
// « purely arbitrary » mais constant (page relationaloperators).
static Valeur clesPoignees(const Valeur& v) {
    Valeur r = Valeur::videClasse(Classe::Chaine);
    r.dims = v.dims;
    for (std::size_t k = 0; k < v.nelem(); ++k) {
        if (v.poigneeObjet) {
            // le même ordre que « < » : celui des adresses
            char cle[2 * sizeof(std::uintptr_t) + 1];
            std::snprintf(cle, sizeof cle, "%0*llx", (int)(2 * sizeof(std::uintptr_t)),
                          (unsigned long long)(std::uintptr_t)v.poigneeA(k).st.get());
            r.chaines.push_back(cle);
        } else {
            r.chaines.push_back(clePoigneeGraphique(v, k));
        }
    }
    return r;
}
static bool sontPoignees(const Valeur& v) {
    return v.classe == Classe::Objet && (v.poigneeObjet || estPoigneeGraphique(v));
}
// NOM (sort, unique) sur des poignées : la fonction range leurs textes, et ses
// rangs disent lesquelles prendre.
static std::vector<Valeur> rangerPoignees(Interpreteur& it, const char* nom,
                                          std::vector<Valeur>& args, int nargout) {
    const Valeur poignees = args[0];
    std::vector<Valeur> autres = args;
    autres[0] = clesPoignees(poignees);
    std::vector<Valeur> r = it.appeler(nom, autres, std::max(2, nargout));
    std::vector<Valeur> rangs = {r[1]};
    r[0] = it.indexerParDefaut(poignees, rangs, '(');
    r.resize((std::size_t)std::max(1, nargout));
    return r;
}

FONCTION(fnSort) {
    INUTILISE
    if (!args.empty() && sontPoignees(args[0]) &&
        (args[0].nlignes() == 1 || args[0].ncolonnes() == 1))
        return rangerPoignees(it, "sort", args, nargout);
    exigerSansObjet(args[0], "sort");
    return trier(args, nargout);
}

FONCTION(fnSortrows) {
    INUTILISE
    exigerArguments(args, 1, 2, "sortrows");
    exigerNumerique(args[0], "sortrows");
    if (args.size() > 1) exigerNumerique(args[1], "sortrows");
    const Valeur& v = args[0];
    int l = v.nlignes(), c = v.ncolonnes();
    std::vector<int> colonnes;
    if (args.size() > 1)
        for (std::size_t k = 0; k < args[1].nelem(); ++k) {
            // « a nonzero integer scalar or vector of nonzero integers » ;
            // une colonne hors du tableau faisait lire hors de ses bornes.
            const double col = args[1].re[k];
            if (col != std::floor(col) || col == 0 || std::fabs(col) > c)
                erreur("MatLibre:sortrows:colonne",
                       "Column sorting vector must contain nonzero integers whose absolute "
                       "value does not exceed the number of columns.");
            colonnes.push_back((int)col);
        }
    else
        for (int k = 1; k <= c; ++k) colonnes.push_back(k);
    std::vector<std::size_t> ordre((std::size_t)l);
    std::iota(ordre.begin(), ordre.end(), 0);
    const bool exact = aEntiers64(v);
    if (exact) {
        // int64 et uint64 : les lignes se comparent sur leurs valeurs exactes.
        std::vector<Int128> cles(v.nelem());
        for (std::size_t k = 0; k < cles.size(); ++k) cles[k] = entierExact(v, k);
        std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t a, std::size_t b) {
            for (int col : colonnes) {
                const std::size_t j = (std::size_t)(std::abs(col) - 1) * (std::size_t)l;
                const Int128 x = cles[a + j], y = cles[b + j];
                if (x == y) continue;
                return col > 0 ? x < y : x > y;
            }
            return false;
        });
    } else {
        std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t a, std::size_t b) {
            for (int col : colonnes) {
                int j = std::abs(col) - 1;
                double x = v.re[a + (std::size_t)j * l], y = v.re[b + (std::size_t)j * l];
                if (x == y) continue;
                return col > 0 ? x < y : x > y;
            }
            return false;
        });
    }
    Valeur r = v;
    std::vector<std::pair<const Valeur*, std::size_t>> origines(exact ? v.nelem() : 0);
    for (int j = 0; j < c; ++j)
        for (int i = 0; i < l; ++i) {
            const std::size_t dst = (std::size_t)i + (std::size_t)j * l;
            const std::size_t src = ordre[(std::size_t)i] + (std::size_t)j * l;
            r.re[dst] = v.re[src];
            if (exact) origines[dst] = {&v, src};
        }
    if (exact) reporterOrigines(r, origines);
    std::vector<double> indices((std::size_t)l);
    for (int i = 0; i < l; ++i) indices[(std::size_t)i] = (double)(ordre[(std::size_t)i] + 1);
    if (nargout >= 2) return {r, Valeur::colonne(indices)};
    return {r};
}

// ------------------------------------------------------------------ find

FONCTION(fnFind) {
    INUTILISE
    exigerArguments(args, 1, 3, "find");
    const Valeur& v = args[0];
    std::size_t limite = args.size() > 1 ? (std::size_t)args[1].scal() : (std::size_t)-1;
    bool depuisFin = args.size() > 2 && args[2].versTexte() == "last";
    std::vector<std::size_t> trouves;
    // Un creux ne montre que ses non-nuls, rangés dans l'ordre de find ; ses
    // indices sont pleins.
    const Valeur nonNuls = v.estCreux() ? valeursNonNulles(v) : Valeur();
    if (v.estCreux()) trouves = positionsNonNulles(v);
    const std::size_t tous = trouves.size();
    for (std::size_t k = 0; k < v.nelem() && !v.estCreux(); ++k) {
        double x = v.re.empty() ? 0.0 : v.re[k];
        double y = v.im.empty() ? 0.0 : v.im[k];
        if (x != 0.0 || y != 0.0) trouves.push_back(k);
    }
    if (limite != (std::size_t)-1 && trouves.size() > limite) {
        if (depuisFin) trouves.erase(trouves.begin(), trouves.end() - (long)limite);
        else trouves.resize(limite);
    }
    bool ligne = v.dims.size() == 2 && v.dims[0] == 1 && v.dims[1] != 1;
    // « k is an empty row vector or empty column vector when X […] has no
    // nonzero elements […] an empty matrix [] when X is an empty matrix [] or a
    // scalar zero » (page find).
    const bool nulle = v.estScalaire() || (v.nlignes() == 0 && v.ncolonnes() == 0);
    auto fabriquer = [&](const std::vector<double>& x) {
        Valeur r = ligne ? Valeur::ligne(x) : Valeur::colonne(x);
        if (x.empty()) r.dims = nulle ? Dims{0, 0} : ligne ? Dims{1, 0} : Dims{0, 1};
        return r;
    };
    if (nargout <= 1) {
        std::vector<double> idx;
        for (auto k : trouves) idx.push_back((double)(k + 1));
        return {fabriquer(idx)};
    }
    int l = v.nlignes();
    std::vector<double> is, js;
    for (auto k : trouves) {
        is.push_back((double)(k % (std::size_t)std::max(1, l) + 1));
        js.push_back((double)(k / (std::size_t)std::max(1, l) + 1));
    }
    if (nargout == 2) return {fabriquer(is), fabriquer(js)};
    Valeur i = fabriquer(is);
    const Dims forme = i.dims;
    if (v.estCreux()) {
        for (std::size_t k = 0; k < trouves.size(); ++k)
            trouves[k] = k + (depuisFin ? tous - trouves.size() : 0);
        return {i, fabriquer(js), cueillir(nonNuls, trouves, forme)};
    }
    return {i, fabriquer(js), cueillir(v, trouves, forme)};
}

// any et all ne regardent que si un élément est nul : un complexe ne l'est que
// par ses deux parties, et un NaN reste un NaN.
static Valeur sansArgument(Valeur v) {
    if (v.im.empty()) return v;
    for (std::size_t k = 0; k < v.re.size(); ++k)
        v.re[k] = std::isnan(v.im[k]) ? v.im[k] : v.re[k] == 0 ? v.im[k] : v.re[k];
    v.im.clear();
    return v;
}

FONCTION(fnAny) {
    INUTILISE
    exigerArguments(args, 1, 2, "any");
    Valeur v = sansArgument(enDouble(args[0]));
    if (videScalaire(args)) return {Valeur::booleen(false)};
    if (optionToutesDimensions(args)) v = aplatirColonne(v);
    if (v.estVecteur() && (args.size() < 2 || optionToutesDimensions(args))) {
        for (std::size_t k = 0; k < v.re.size(); ++k)
            if (v.re[k] != 0 && !std::isnan(v.re[k])) return {Valeur::booleen(true)};
        return {Valeur::booleen(false)};
    }
    int dim = dimensionArgument(args, 1, v);
    Valeur r = reduire(v, dim, false, [](const std::vector<double>& t) {
        for (double x : t)
            if (x != 0 && !std::isnan(x)) return 1.0;
        return 0.0;
    });
    r.classe = Classe::Logique;
    return {r};
}

FONCTION(fnAll) {
    INUTILISE
    exigerArguments(args, 1, 2, "all");
    Valeur v = sansArgument(enDouble(args[0]));
    if (videScalaire(args)) return {Valeur::booleen(true)};
    if (optionToutesDimensions(args)) v = aplatirColonne(v);
    if (v.estVecteur() && (args.size() < 2 || optionToutesDimensions(args))) {
        for (std::size_t k = 0; k < v.re.size(); ++k)
            if (v.re[k] == 0) return {Valeur::booleen(false)};
        return {Valeur::booleen(true)};
    }
    int dim = dimensionArgument(args, 1, v);
    Valeur r = remplirSiVide(reduire(v, dim, false, [](const std::vector<double>& t) {
        for (double x : t)
            if (x == 0) return 0.0;
        return 1.0;
    }), v, dim, 1.0);
    r.classe = Classe::Logique;
    return {r};
}

FONCTION(fnNnz) {
    INUTILISE
    std::size_t n = 0;
    for (std::size_t k = 0; k < args[0].re.size(); ++k)
        if (args[0].re[k] != 0 || (!args[0].im.empty() && args[0].im[k] != 0)) ++n;
    return {Valeur::scalaire((double)n)};
}

// diff d'un tableau d'entiers : X(2:end) - X(1:end-1) dans sa classe, comme
// la soustraction de MATLAB — saturée, exacte pour un int64 —, et non un
// double.
static Valeur differenceEntiere(const Valeur& v, int dim) {
    Dims d = v.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    Dims rd = d;
    rd[(std::size_t)dim] -= 1;
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
    const std::size_t taille = (std::size_t)d[(std::size_t)dim];
    const std::size_t externe = interne ? v.nelem() / (interne * taille) : 0;
    std::vector<Int128> valeurs(produitDims(rd));
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b)
            for (std::size_t i = 0; i + 1 < taille; ++i) {
                const std::size_t p = a * interne * taille + b + i * interne;
                valeurs[a * interne * (taille - 1) + b + i * interne] =
                    saturer128(entierExact(v, p + interne) - entierExact(v, p), v.classe);
            }
    Valeur r = valeurEntiers64(v.classe, rd, valeurs);
    r.normaliserDims();
    return r;
}

FONCTION(fnDiff) {
    INUTILISE
    exigerArguments(args, 1, 3, "diff");
    const bool entier = classeEntiere(args[0].classe) && args[0].im.empty();
    Valeur v = entier ? args[0] : enDouble(args[0]);
    int ordre = args.size() > 1 && !args[1].estVide() ? (int)args[1].scal() : 1;
    int dim = args.size() > 2 ? (int)args[2].scal() - 1 : dimensionParDefaut(v);
    for (int tour = 0; tour < ordre; ++tour) {
        Dims d = v.dims;
        while ((int)d.size() <= dim) d.push_back(1);
        if (d[(std::size_t)dim] <= 1) {
            Dims vide = d;
            vide[(std::size_t)dim] = 0;
            const Classe classe = entier ? v.classe : Classe::Double;
            v = Valeur::matriceDims(vide);
            v.classe = classe;
            break;
        }
        if (entier) {
            v = differenceEntiere(v, dim);
            continue;
        }
        Dims rd = d;
        rd[(std::size_t)dim] -= 1;
        Valeur r = Valeur::matriceDims(rd);
        std::size_t interne = 1;
        for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
        std::size_t taille = (std::size_t)d[(std::size_t)dim];
        std::size_t externe = interne ? v.nelem() / (interne * taille) : 0;
        for (std::size_t a = 0; a < externe; ++a)
            for (std::size_t b = 0; b < interne; ++b)
                for (std::size_t i = 0; i + 1 < taille; ++i) {
                    std::size_t p = a * interne * taille + b + i * interne;
                    std::size_t q = p + interne;
                    std::size_t dst = a * interne * (taille - 1) + b + i * interne;
                    r.re[dst] = v.re[q] - v.re[p];
                }
        v = r;
    }
    // Un single reste single, comme la soustraction le garde.
    if (args[0].classe == Classe::Simple) return {appliquerClasse(v, Classe::Simple)};
    return {v};
}

// -------------------------------------------------------------- ensembles

// La clé d'un élément d'ensemble : un texte, ou un nombre. Un int64 ou un
// uint64 porte ses 64 bits exacts, que le double ne tient pas. Un NaN
// n'est égal à rien, pas même à un autre NaN — « union treats NaN values
// as distinct » —, et se range après tous les nombres : chaque clé NaN
// reçoit un rang qui lui est propre, qui la départage des autres.
struct CleValeur {
    bool texte = false;
    bool exact = false;       // int64, uint64 : la valeur exacte dans « bits »
    bool nonSigne = false;
    bool nan = false;         // un NaN : son rang dans « bits »
    double nombre = 0;
    unsigned long long bits = 0;
    std::string chaine;
    Int128 entier() const { return nonSigne ? (Int128)bits : (Int128)(long long)bits; }
    // La comparaison exacte d'un int64 à un autre nombre.
    int comparerExact(const CleValeur& o) const {
        auto operande = [](const CleValeur& c) {
            if (!c.exact) return operandeDouble(c.nombre);
            OperandeEntier e;
            e.n = c.entier();
            return e;
        };
        return comparerEntier(operande(*this), operande(o));
    }
    bool operator<(const CleValeur& o) const {
        if (texte != o.texte) return texte < o.texte;
        if (texte && !nan && !o.nan) return chaine < o.chaine;
        if (nan || o.nan) return nan != o.nan ? o.nan : bits < o.bits;
        if (exact || o.exact) return comparerExact(o) < 0;
        return nombre < o.nombre;
    }
    bool operator==(const CleValeur& o) const {
        if (texte != o.texte) return false;
        if (texte && !nan && !o.nan) return chaine == o.chaine;
        if (nan || o.nan) return nan && o.nan && bits == o.bits;
        if (exact || o.exact) return comparerExact(o) == 0;
        return nombre == o.nombre;
    }
};

CleValeur cleDe(const Valeur& v, std::size_t k) {
    static std::atomic<unsigned long long> rangsNaN{0};
    CleValeur c;
    if (v.classe == Classe::Cellule) {
        c.texte = true;
        c.chaine = v.cellules[k].versTexte();
    } else if (v.classe == Classe::Chaine) {
        c.texte = true;
        c.chaine = v.chaines[k];
        // Chaque chaîne manquante est distincte de toutes, comme NaN.
        if (chaineManquante(c.chaine)) {
            c.nan = true;
            c.bits = ++rangsNaN;
        }
    } else {
        c.nombre = v.re.empty() ? 0 : v.re[k];
        if (classe64(v.classe) && v.im.empty()) {
            const Int128 x = entierExact(v, k);
            c.exact = true;
            c.nonSigne = v.classe == Classe::UInt64;
            c.bits = c.nonSigne ? (unsigned long long)x : (unsigned long long)(long long)x;
        } else if (std::isnan(c.nombre)) {
            c.nan = true;
            c.bits = ++rangsNaN;
        }
    }
    return c;
}

// Quand l'un des ensembles est une cellule ou un tableau de chaînes, un
// tableau de caractères compte pour un seul élément : « ismember('b',
// {'a','b'}) » est vrai, alors que « ismember('abc','bcd') » compare les
// codes un à un.
bool ensembleDeTextes(const Valeur& v) {
    return v.classe == Classe::Cellule || v.classe == Classe::Chaine;
}

std::vector<CleValeur> clesDe(const Valeur& v, bool commeTexte) {
    std::vector<CleValeur> cles;
    cles.reserve(v.nelem());
    if (commeTexte && v.classe == Classe::Caractere) {
        CleValeur c;
        c.texte = true;
        c.chaine = v.versTexte();
        cles.push_back(c);
        return cles;
    }
    for (std::size_t k = 0; k < v.nelem(); ++k) cles.push_back(cleDe(v, k));
    return cles;
}

Valeur elementDe(const Valeur& v, const std::vector<std::size_t>& indices, bool colonne) {
    Valeur r;
    if (v.classe == Classe::Cellule) {
        r = Valeur::celluleDims(colonne ? Dims{(int)indices.size(), 1}
                                        : Dims{1, (int)indices.size()});
        for (std::size_t k = 0; k < indices.size(); ++k) r.cellules[k] = v.cellules[indices[k]];
        return r;
    }
    if (v.classe == Classe::Chaine) {
        r.classe = Classe::Chaine;
        r.dims = colonne ? Dims{(int)indices.size(), 1} : Dims{1, (int)indices.size()};
        for (auto i : indices) r.chaines.push_back(v.chaines[i]);
        return r;
    }
    std::vector<double> x;
    for (auto i : indices) x.push_back(v.re[i]);
    r = colonne ? Valeur::colonne(x) : Valeur::ligne(x);
    r.classe = v.classe == Classe::Logique ? Classe::Logique : v.classe;
    if (v.estComplexe()) {
        r.im.resize(indices.size());
        for (std::size_t k = 0; k < indices.size(); ++k) r.im[k] = v.im[indices[k]];
    }
    if (aEntiers64(v)) {
        std::vector<std::pair<const Valeur*, std::size_t>> origines;
        for (auto i : indices) origines.push_back({&v, i});
        reporterOrigines(r, origines);
    }
    return r;
}

// unique(A,'rows') : les lignes entieres sont les elements a comparer.
// Le tri se fait sur la suite des colonnes, dans l'ordre lexicographique,
// et le resultat garde une ligne par valeur distincte.
// Un NaN se range après tous les nombres ; deux NaN, entre eux, ne se
// départagent pas (le tri est stable).
static bool avantTotal(double x, double y) { return !std::isnan(x) && (std::isnan(y) || x < y); }
static bool avantTotal(Int128 x, Int128 y) { return x < y; }
static bool estNaN(double x) { return std::isnan(x); }
static bool estNaN(Int128) { return false; }

// Un complexe se range comme le range SORT : par module, puis par angle
// dans ]-pi, pi] ; deux valeurs distinctes que ces doubles confondraient
// se départagent par leurs parties, pour que les égales se suivent. Une
// partie NaN en fait une valeur manquante : dernière, distincte de tout.
struct CleComplexe {
    double re = 0.0, im = 0.0, module = 0.0, angle = 0.0;
    bool manque = false;
    bool operator<(const CleComplexe& o) const {
        return re < o.re || (re == o.re && im < o.im);
    }
};
static CleComplexe cleComplexe(const Valeur& v, std::size_t k) {
    CleComplexe c;
    c.re = v.re[k];
    c.im = v.estComplexe() ? v.im[k] : 0.0;
    c.manque = std::isnan(c.re) || std::isnan(c.im);
    if (!c.manque) {
        c.module = std::hypot(c.re, c.im);
        c.angle = std::atan2(c.im, c.re);
    }
    return c;
}
static bool avantTotal(const CleComplexe& x, const CleComplexe& y) {
    if (x.manque || y.manque) return !x.manque && y.manque;
    if (x.module != y.module) return x.module < y.module;
    if (x.angle != y.angle) return x.angle < y.angle;
    return x < y;
}
static bool estNaN(const CleComplexe& x) { return x.manque; }

// La clé d'une ligne est un vecteur de doubles, ou, pour un int64 ou un
// uint64, de ses valeurs exactes. Une ligne qui porte un NaN n'est égale à
// aucune autre, comme MATLAB tient ses NaN pour distincts.
template <class Element>
static std::vector<Valeur> uniqueParLignesAvec(const Valeur& v, bool stable, int nargout,
                                               const std::function<Element(std::size_t)>& lire) {
    int m = v.nlignes(), c = v.ncolonnes();
    std::vector<std::vector<Element>> lignes((std::size_t)m, std::vector<Element>((std::size_t)c));
    std::vector<bool> avecNaN((std::size_t)m, false);
    for (int i = 0; i < m; ++i)
        for (int j = 0; j < c; ++j) {
            const Element x = lire((std::size_t)i + (std::size_t)j * m);
            lignes[(std::size_t)i][(std::size_t)j] = x;
            if (estNaN(x)) avecNaN[(std::size_t)i] = true;
        }
    std::vector<int> ordre((std::size_t)m);
    std::iota(ordre.begin(), ordre.end(), 0);
    if (!stable)
        std::stable_sort(ordre.begin(), ordre.end(), [&](int a, int b) {
            const auto& la = lignes[(std::size_t)a];
            const auto& lb = lignes[(std::size_t)b];
            for (std::size_t j = 0; j < la.size(); ++j) {
                if (avantTotal(la[j], lb[j])) return true;
                if (avantTotal(lb[j], la[j])) return false;
            }
            return false;
        });
    std::vector<int> gardes;
    std::vector<double> ic((std::size_t)m, 0.0);
    std::map<std::vector<Element>, std::size_t> vues;
    for (int i : ordre) {
        const std::vector<Element>& cle = lignes[(std::size_t)i];
        auto trouve = avecNaN[(std::size_t)i] ? vues.end() : vues.find(cle);
        if (trouve == vues.end()) {
            if (!avecNaN[(std::size_t)i]) vues[cle] = gardes.size();
            gardes.push_back(i);
            ic[(std::size_t)i] = (double)gardes.size();
        } else {
            ic[(std::size_t)i] = (double)(trouve->second + 1);
        }
    }
    Valeur u = Valeur::matrice((int)gardes.size(), c);
    u.classe = v.classe;
    std::vector<std::pair<const Valeur*, std::size_t>> origines(u.re.size());
    for (std::size_t k = 0; k < gardes.size(); ++k)
        for (int j = 0; j < c; ++j) {
            const std::size_t src = (std::size_t)gardes[k] + (std::size_t)j * m;
            u.re[k + (std::size_t)j * gardes.size()] = v.re[src];
            origines[k + (std::size_t)j * gardes.size()] = {&v, src};
        }
    if (v.estComplexe()) {
        u.im.resize(u.re.size());
        for (std::size_t k = 0; k < gardes.size(); ++k)
            for (int j = 0; j < c; ++j)
                u.im[k + (std::size_t)j * gardes.size()] =
                    v.im[(std::size_t)gardes[k] + (std::size_t)j * m];
    }
    if (aEntiers64(v)) reporterOrigines(u, origines);
    std::vector<double> ia;
    for (int g : gardes) ia.push_back((double)(g + 1));
    if (nargout <= 1) return {u};
    if (nargout == 2) return {u, Valeur::colonne(ia)};
    return {u, Valeur::colonne(ia), Valeur::colonne(ic)};
}

std::vector<Valeur> uniqueParLignes(const Valeur& v, bool stable, int nargout) {
    if (aEntiers64(v))
        return uniqueParLignesAvec<Int128>(v, stable, nargout,
                                           [&](std::size_t k) { return entierExact(v, k); });
    if (v.estComplexe())
        return uniqueParLignesAvec<CleComplexe>(
            v, stable, nargout, [&](std::size_t k) { return cleComplexe(v, k); });
    return uniqueParLignesAvec<double>(v, stable, nargout,
                                       [&](std::size_t k) { return v.re[k]; });
}

FONCTION(fnUnique) {
    INUTILISE
    exigerArguments(args, 1, 3, "unique");
    if (sontPoignees(args[0])) return rangerPoignees(it, "unique", args, nargout);
    exigerSansObjet(args[0], "unique");
    const Valeur& v = args[0];
    bool stable = false, parLignes = false, derniers = false;
    for (std::size_t k = 1; k < args.size(); ++k) {
        const std::string opt =
            args[k].estTexte() || args[k].estChaine() ? args[k].versTexte() : std::string();
        if (opt == "stable" || opt == "sorted") stable = opt == "stable";
        else if (opt == "first" || opt == "last") derniers = opt == "last";
        else if (opt == "rows") parLignes = true;
        else
            erreur("MATLAB:UNIQUE:UnknownInput",
                   "MatLibre supports the options 'rows', 'stable', 'sorted', 'first' and "
                   "'last' of unique.");
    }
    // IA désigne la première occurrence de chaque valeur, ou la dernière.
    auto rendre = [&](std::vector<Valeur> r) {
        if (derniers)
            for (std::size_t k = 0; k < r[2].re.size(); ++k)
                r[1].re[(std::size_t)r[2].re[k] - 1] = (double)(k + 1);
        r.resize((std::size_t)std::min(3, std::max(1, nargout)));
        return r;
    };
    if (parLignes) return rendre(uniqueParLignes(v, stable, derniers ? 3 : nargout));
    std::size_t n = v.nelem();
    std::vector<std::size_t> ordre(n);
    std::iota(ordre.begin(), ordre.end(), 0);
    std::vector<std::size_t> gardes;
    std::vector<double> ic(n, 0);
    const bool nombres =
        v.classe != Classe::Cellule && v.classe != Classe::Chaine && !classe64(v.classe);
    if (nombres && v.estComplexe()) {
        // Des complexes : rangés comme SORT les range, égaux quand leurs
        // deux parties le sont ; la partie imaginaire suit dans C.
        std::vector<CleComplexe> cles(n);
        for (std::size_t k = 0; k < n; ++k) cles[k] = cleComplexe(v, k);
        auto egales = [&](std::size_t a, std::size_t b) {
            return !cles[a].manque && !cles[b].manque && cles[a].re == cles[b].re &&
                   cles[a].im == cles[b].im;
        };
        if (!stable) {
            std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t a, std::size_t b) {
                return avantTotal(cles[a], cles[b]);
            });
            for (std::size_t k : ordre) {
                if (gardes.empty() || !egales(k, gardes.back())) gardes.push_back(k);
                ic[k] = (double)gardes.size();
            }
        } else {
            std::map<CleComplexe, std::size_t> vues;
            for (std::size_t k : ordre) {
                auto trouve = cles[k].manque ? vues.end() : vues.find(cles[k]);
                if (trouve == vues.end()) {
                    if (!cles[k].manque) vues[cles[k]] = gardes.size();
                    gardes.push_back(k);
                    ic[k] = (double)gardes.size();
                } else {
                    ic[k] = (double)(trouve->second + 1);
                }
            }
        }
    } else if (nombres) {
        // Des doubles (ou ce qui s'y range exactement) : le tri lit les
        // valeurs elles-mêmes. Un NaN se range en dernier et n'est égal à
        // rien ; triées, les valeurs égales se suivent.
        const TamponDouble& re = v.re;
        if (!stable) {
            std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t a, std::size_t b) {
                return avantTotal(re[a], re[b]);
            });
            for (std::size_t k : ordre) {
                const double x = re[k];
                if (gardes.empty() || std::isnan(x) || x != re[gardes.back()])
                    gardes.push_back(k);
                ic[k] = (double)gardes.size();
            }
        } else {
            std::map<double, std::size_t> vues;
            for (std::size_t k : ordre) {
                const double x = re[k];
                auto trouve = std::isnan(x) ? vues.end() : vues.find(x);
                if (trouve == vues.end()) {
                    if (!std::isnan(x)) vues[x] = gardes.size();
                    gardes.push_back(k);
                    ic[k] = (double)gardes.size();
                } else {
                    ic[k] = (double)(trouve->second + 1);
                }
            }
        }
    } else {
        // Les clés, calculées une fois : un NaN garde ainsi le même rang tout
        // au long du tri et de la recherche.
        const std::vector<CleValeur> cles = clesDe(v, false);
        if (!stable)
            std::stable_sort(ordre.begin(), ordre.end(),
                             [&](std::size_t a, std::size_t b) { return cles[a] < cles[b]; });
        std::map<CleValeur, std::size_t> vues;
        for (std::size_t k : ordre) {
            const CleValeur& c = cles[k];
            auto trouve = vues.find(c);
            if (trouve == vues.end()) {
                vues[c] = gardes.size();
                gardes.push_back(k);
                ic[k] = (double)gardes.size();
            } else {
                ic[k] = (double)(trouve->second + 1);
            }
        }
    }
    bool colonne = !(v.dims.size() == 2 && v.dims[0] == 1);
    Valeur u = elementDe(v, gardes, colonne);
    std::vector<double> ia;
    for (auto g : gardes) ia.push_back((double)(g + 1));
    // IA et IC sont toujours des colonnes, quelle que soit la forme de
    // l'entree : c'est la regle de MATLAB, et elle compte — « x(ia) »
    // rendait une ligne la ou le code appelant attendait une colonne.
    if (nargout <= 1) return {u};
    return rendre({u, Valeur::colonne(ia), Valeur::colonne(ic)});
}

// ---------------------------------------------- union, intersect, setdiff
//
// Les éléments comparés sont les valeurs une à une, ou, avec 'rows', les
// lignes entières. Le résultat est trié (défaut, 'sorted') ou dans l'ordre
// d'apparition ('stable'). Comme dans MATLAB, IA et IB sont toujours des
// colonnes, et C n'est une ligne que si les entrées en sont (les deux pour
// union et intersect, A pour setdiff).

struct OptionsEnsemble {
    bool lignes = false;
    bool stable = false;
};

static OptionsEnsemble lireOptionsEnsemble(const std::vector<Valeur>& args, std::size_t debut,
                                           const char* nom) {
    OptionsEnsemble o;
    for (std::size_t k = debut; k < args.size(); ++k) {
        if (!(args[k].estTexte() || args[k].estChaine()))
            erreur(formater("MATLAB:%s:UnknownInput", nom),
                   formater("Unknown input to %s : options are 'rows', 'stable', 'sorted'.", nom));
        std::string t = args[k].versTexte();
        std::transform(t.begin(), t.end(), t.begin(),
                       [](unsigned char c) { return (char)std::tolower(c); });
        if (t == "rows") o.lignes = true;
        else if (t == "stable") o.stable = true;
        else if (t == "sorted") o.stable = false;
        else if (t == "legacy")
            erreur(formater("MATLAB:%s:LegacyNotSupported", nom),
                   std::string("The 'legacy' flag is not supported."));
        else
            erreur(formater("MATLAB:%s:UnknownFlag", nom),
                   formater("Unknown flag '%s' to %s.", t.c_str(), nom));
    }
    return o;
}

static bool estZeroParZeroEnsemble(const Valeur& v) {
    return v.dims.size() == 2 && v.dims[0] == 0 && v.dims[1] == 0;
}

static bool estLigneEnsemble(const Valeur& v) {
    return v.dims.size() == 2 && v.dims[0] == 1;
}

// Un texte seul face à une cellule de textes compte pour un élément.
static Valeur commeEnsemble(const Valeur& v, bool commeTexte) {
    if (commeTexte && v.classe == Classe::Caractere) {
        Valeur c = Valeur::celluleDims(Dims{1, 1});
        c.cellules[0] = v;
        return c;
    }
    return v;
}

struct ElementsEnsemble {
    const Valeur* v = nullptr;
    bool lignes = false;
    std::size_t nombre() const {
        if (!lignes) return v->nelem();
        return estZeroParZeroEnsemble(*v) ? 0 : (std::size_t)v->nlignes();
    }
    std::vector<CleValeur> cle(std::size_t i) const {
        if (!lignes) return {cleDe(*v, i)};
        const std::size_t m = (std::size_t)v->nlignes(), c = (std::size_t)v->ncolonnes();
        std::vector<CleValeur> r(c);
        for (std::size_t j = 0; j < c; ++j) r[j] = cleDe(*v, i + j * m);
        return r;
    }
};

using ElementSource = std::pair<const Valeur*, std::size_t>;

// Le résultat, élément par élément ou ligne par ligne, depuis A ou B.
static Valeur rassemblerEnsemble(const std::vector<ElementSource>& elements, const Valeur& a,
                                 const Valeur& b, bool lignes, bool enLigne) {
    const Valeur& modele = (a.nelem() > 0 || b.nelem() == 0) ? a : b;
    const std::size_t k = elements.size();
    if (lignes) {
        const int c = estZeroParZeroEnsemble(a) ? b.ncolonnes() : a.ncolonnes();
        Valeur r = Valeur::matrice((int)k, c);
        r.classe = modele.classe;
        std::vector<ElementSource> origines(r.re.size());
        for (std::size_t i = 0; i < k; ++i) {
            const Valeur& src = *elements[i].first;
            const std::size_t m = (std::size_t)src.nlignes();
            for (int j = 0; j < c; ++j) {
                const std::size_t p = elements[i].second + (std::size_t)j * m;
                r.re[i + (std::size_t)j * k] = src.re[p];
                origines[i + (std::size_t)j * k] = {&src, p};
            }
        }
        reporterOrigines(r, origines);
        return r;
    }
    const Dims forme = enLigne ? Dims{1, (int)k} : Dims{(int)k, 1};
    if (modele.classe == Classe::Cellule) {
        Valeur r = Valeur::celluleDims(forme);
        for (std::size_t i = 0; i < k; ++i)
            r.cellules[i] = elements[i].first->cellules[elements[i].second];
        return r;
    }
    if (modele.classe == Classe::Chaine) {
        Valeur r;
        r.classe = Classe::Chaine;
        r.dims = forme;
        for (const auto& e : elements) r.chaines.push_back(e.first->chaines[e.second]);
        return r;
    }
    Valeur r = Valeur::matriceDims(forme);
    r.classe = modele.classe;
    for (std::size_t i = 0; i < k; ++i) r.re[i] = elements[i].first->re[elements[i].second];
    // int64, uint64 : les valeurs exactes, d'après leurs sources.
    reporterOrigines(r, elements);
    return r;
}

FONCTION(fnIsmember) {
    INUTILISE
    exigerArguments(args, 2, 4, "ismember");
    if (sontPoignees(args[0]) && sontPoignees(args[1])) {
        std::vector<Valeur> textes = args;
        textes[0] = clesPoignees(args[0]);
        textes[1] = clesPoignees(args[1]);
        return it.appeler("ismember", textes, nargout);
    }
    const Valeur& a = args[0];
    const Valeur& b = args[1];
    OptionsEnsemble options = lireOptionsEnsemble(args, 2, "ismember");
    if (a.estComplexe() || b.estComplexe())
        erreur("MATLAB:ismember:ComplexNotSupported",
               "Complex inputs are not supported yet.");
    if (options.lignes) {
        // Une ligne de A est membre si elle est une ligne de B ; LOCB est
        // le plus petit rang de cette ligne dans B.
        if (a.classe == Classe::Cellule || b.classe == Classe::Cellule)
            erreur("MATLAB:ismember:RowsFlagAndCell",
                   "The 'rows' flag is not supported for cell array inputs.");
        if (!estZeroParZeroEnsemble(a) && !estZeroParZeroEnsemble(b) &&
            a.ncolonnes() != b.ncolonnes())
            erreur("MATLAB:ismember:AandBColnumAgree",
                   "A and B must have the same number of columns.");
        ElementsEnsemble ea{&a, true}, eb{&b, true};
        std::map<std::vector<CleValeur>, std::size_t> premierB;
        for (std::size_t k = 0; k < eb.nombre(); ++k) premierB.emplace(eb.cle(k), k + 1);
        const std::size_t na = ea.nombre();
        Valeur r = Valeur::matrice((int)na, 1);
        r.classe = Classe::Logique;
        Valeur pos = Valeur::matrice((int)na, 1);
        for (std::size_t k = 0; k < na; ++k) {
            auto t = premierB.find(ea.cle(k));
            r.re[k] = t == premierB.end() ? 0 : 1;
            pos.re[k] = t == premierB.end() ? 0 : (double)t->second;
        }
        if (nargout >= 2) return {r, pos};
        return {r};
    }
    bool commeTexte = ensembleDeTextes(a) || ensembleDeTextes(b);
    // Des doubles des deux côtés : la table se fait sur les valeurs
    // elles-mêmes ; un NaN n'est membre de rien.
    if (!commeTexte && a.classe != Classe::Cellule && b.classe != Classe::Cellule &&
        !classe64(a.classe) && !classe64(b.classe)) {
        std::map<double, std::size_t> premier;
        for (std::size_t k = 0; k < b.nelem(); ++k) {
            const double x = b.re.empty() ? 0.0 : b.re[k];
            if (!std::isnan(x)) premier.emplace(x, k + 1);
        }
        Valeur r = Valeur::matriceDims(a.dims);
        r.classe = Classe::Logique;
        Valeur pos = Valeur::matriceDims(a.dims);
        for (std::size_t k = 0; k < a.nelem(); ++k) {
            const double x = a.re.empty() ? 0.0 : a.re[k];
            auto t = std::isnan(x) ? premier.end() : premier.find(x);
            r.re[k] = t == premier.end() ? 0 : 1;
            pos.re[k] = t == premier.end() ? 0 : (double)t->second;
        }
        if (nargout >= 2) return {r, pos};
        return {r};
    }
    std::vector<CleValeur> clesA = clesDe(a, commeTexte);
    std::vector<CleValeur> clesB = clesDe(b, commeTexte);
    std::map<CleValeur, std::size_t> table;
    for (std::size_t k = 0; k < clesB.size(); ++k)
        if (!table.count(clesB[k])) table[clesB[k]] = k + 1;
    Dims forme = (clesA.size() == a.nelem()) ? a.dims : Dims{1, 1};
    Valeur r = Valeur::matriceDims(forme);
    r.classe = Classe::Logique;
    Valeur pos = Valeur::matriceDims(forme);
    r.re.assign(clesA.size(), 0.0);
    pos.re.assign(clesA.size(), 0.0);
    for (std::size_t k = 0; k < clesA.size(); ++k) {
        auto t = table.find(clesA[k]);
        r.re[k] = t == table.end() ? 0 : 1;
        pos.re[k] = t == table.end() ? 0 : (double)t->second;
    }
    if (nargout >= 2) return {r, pos};
    return {r};
}

std::vector<Valeur> operationEnsemble(std::vector<Valeur>& args, int nargout, int genre) {
    static const char* noms[] = {"union", "intersect", "setdiff"};
    const char* nom = noms[genre];
    OptionsEnsemble options = lireOptionsEnsemble(args, 2, nom);
    // Une cellule et un tableau de nombres ne se melangent pas : le
    // resultat aurait des elements des deux, et l'un des deux n'a pas de
    // cellules ou pas de reels a offrir. MATLAB le refuse aussi.
    bool commeTexte = ensembleDeTextes(args[0]) || ensembleDeTextes(args[1]);
    Valeur a = commeEnsemble(args[0], commeTexte);
    Valeur b = commeEnsemble(args[1], commeTexte);
    // Un entier mêlé à un double : « If you combine a char or nondouble
    // numeric class with double, then C is the same class as the
    // nondouble input » (union, intersect) ; « The class of C is the same as
    // the class of A » (setdiff). Le double est donc d'abord ramené dans la
    // classe entière, arrondi et saturé : union(int64([1 3]), [2.6 3.4]) n'a
    // ainsi que deux éléments.
    auto ramener = [](Valeur& cible, Classe c) {
        if (cible.classe == Classe::Double && !cible.estComplexe())
            cible = appliquerClasse(cible, c);
    };
    if (classeEntiere(a.classe)) ramener(b, a.classe);
    if (classeEntiere(b.classe) && genre != 2) ramener(a, b.classe);
    const bool aVideNumerique = a.nelem() == 0 && a.classe != Classe::Cellule;
    const bool bVideNumerique = b.nelem() == 0 && b.classe != Classe::Cellule;
    if ((a.classe == Classe::Cellule) != (b.classe == Classe::Cellule) && !aVideNumerique &&
        !bVideNumerique)
        erreur("MATLAB:CELLFUN:NotACell",
               "Inputs must be of the same class : either both cell arrays of character "
               "vectors, or both numeric.");
    if (a.estComplexe() || b.estComplexe())
        erreur(formater("MATLAB:%s:ComplexNotSupported", nom),
               std::string("Complex inputs are not supported yet."));
    if (options.lignes) {
        if (a.classe == Classe::Cellule || b.classe == Classe::Cellule)
            erreur(formater("MATLAB:%s:RowsFlagAndCell", nom),
                   "The 'rows' flag is not supported for cell array inputs.");
        if (a.dims.size() > 2 || b.dims.size() > 2)
            erreur(formater("MATLAB:%s:NotAMatrix", nom),
                   "Inputs must be 2-D matrices with 'rows'.");
        if (!estZeroParZeroEnsemble(a) && !estZeroParZeroEnsemble(b) &&
            a.ncolonnes() != b.ncolonnes())
            erreur(formater("MATLAB:%s:AandBColnumAgree", nom),
                   "A and B must have the same number of columns.");
    }
    ElementsEnsemble ea{&a, options.lignes}, eb{&b, options.lignes};
    const std::size_t na = ea.nombre(), nb = eb.nombre();

    // Premières positions de chaque clé dans B (et dans A).
    std::map<std::vector<CleValeur>, std::size_t> premierB, premierA;
    for (std::size_t k = 0; k < nb; ++k) premierB.emplace(eb.cle(k), k);
    for (std::size_t k = 0; k < na; ++k) premierA.emplace(ea.cle(k), k);

    // Les candidats, dans l'ordre d'apparition, sans doublon.
    std::vector<ElementSource> resultat;
    std::vector<std::vector<CleValeur>> cles;
    std::set<std::vector<CleValeur>> deja;
    auto prendre = [&](const ElementsEnsemble& e, std::size_t k) {
        std::vector<CleValeur> c = e.cle(k);
        if (deja.count(c)) return;
        deja.insert(c);
        resultat.push_back({e.v, k});
        cles.push_back(std::move(c));
    };
    for (std::size_t k = 0; k < na; ++k) {
        bool dansB = premierB.count(ea.cle(k)) > 0;
        if (genre == 0 || (genre == 1 && dansB) || (genre == 2 && !dansB)) prendre(ea, k);
    }
    if (genre == 0)
        for (std::size_t k = 0; k < nb; ++k) prendre(eb, k);
    if (!options.stable) {
        std::vector<std::size_t> ordre(resultat.size());
        std::iota(ordre.begin(), ordre.end(), 0);
        std::stable_sort(ordre.begin(), ordre.end(),
                         [&](std::size_t x, std::size_t y) { return cles[x] < cles[y]; });
        std::vector<ElementSource> trie;
        for (auto i : ordre) trie.push_back(resultat[i]);
        resultat.swap(trie);
    }

    bool enLigne;
    if (genre == 2) {
        enLigne = estLigneEnsemble(a);
    } else {
        enLigne = (estLigneEnsemble(a) || estZeroParZeroEnsemble(a)) &&
                  (estLigneEnsemble(b) || estZeroParZeroEnsemble(b)) &&
                  !(estZeroParZeroEnsemble(a) && estZeroParZeroEnsemble(b));
    }
    Valeur c = rassemblerEnsemble(resultat, a, b, options.lignes, enLigne);
    if (!options.lignes && resultat.empty() && estZeroParZeroEnsemble(a) &&
        (genre == 2 || estZeroParZeroEnsemble(b)))
        c.dims = Dims{0, 0};

    std::vector<double> ia, ib;
    for (const auto& e : resultat) {
        if (e.first == &a) {
            ia.push_back((double)(e.second + 1));
            if (genre == 1) {
                auto t = premierB.find(ea.cle(e.second));
                ib.push_back((double)(t->second + 1));
            }
        } else {
            ib.push_back((double)(e.second + 1));
        }
    }
    std::vector<Valeur> sorties{c};
    if (nargout >= 2) sorties.push_back(Valeur::colonne(ia));
    // « setdiff » n'a pas de troisieme sortie : ses elements ne sont, par
    // definition, dans aucune position de B.
    if (nargout >= 3 && genre != 2) sorties.push_back(Valeur::colonne(ib));
    return sorties;
}

FONCTION(fnUnion) {
    INUTILISE
    exigerArguments(args, 2, 4, "union");
    exigerSansObjet(args[0], "union");
    exigerSansObjet(args[1], "union");
    return operationEnsemble(args, nargout, 0);
}
FONCTION(fnIntersect) {
    INUTILISE
    exigerArguments(args, 2, 4, "intersect");
    exigerSansObjet(args[0], "intersect");
    exigerSansObjet(args[1], "intersect");
    return operationEnsemble(args, nargout, 1);
}
FONCTION(fnSetdiff) {
    INUTILISE
    exigerArguments(args, 2, 4, "setdiff");
    exigerSansObjet(args[0], "setdiff");
    if (args.size() > 1) exigerSansObjet(args[1], "setdiff");
    return operationEnsemble(args, nargout, 2);
}

// ------------------------------------------------------------- matrices

FONCTION(fnDiag) {
    INUTILISE
    exigerArguments(args, 1, 2, "diag");
    // « diag(v) […] with the elements of vector v on the main diagonal » : ces
    // éléments gardent leur classe, logique, caractère ou entier.
    enDouble(args[0]);
    const Valeur v = args[0].classe == Classe::Chaine ? enDouble(args[0]) : args[0];
    int k = args.size() > 1 ? (int)args[1].scal() : 0;
    std::vector<std::size_t> rangs;
    if (v.estVecteur() || v.estScalaire()) {
        int n = (int)v.nelem() + std::abs(k);
        rangs.assign((std::size_t)n * (std::size_t)n, HORS);
        for (std::size_t i = 0; i < v.nelem(); ++i) {
            int li = (int)i + (k < 0 ? -k : 0);
            int co = (int)i + (k > 0 ? k : 0);
            rangs[(std::size_t)li + (std::size_t)co * (std::size_t)n] = i;
        }
        return {cueillir(v, rangs, {n, n})};
    }
    int l = v.nlignes(), c = v.ncolonnes();
    for (int i = 0; i < l; ++i) {
        int j = i + k;
        if (j < 0 || j >= c) continue;
        rangs.push_back((std::size_t)i + (std::size_t)j * (std::size_t)l);
    }
    return {cueillir(v, rangs, {(int)rangs.size(), rangs.empty() ? 0 : 1})};
}

FONCTION(fnTriu) {
    INUTILISE
    exigerArguments(args, 1, 2, "triu");
    exigerNumerique(args[0], "triu");
    Valeur v = args[0];
    int k = args.size() > 1 ? (int)args[1].scal() : 0;
    int l = v.nlignes(), c = v.ncolonnes();
    for (int j = 0; j < c; ++j)
        for (int i = 0; i < l; ++i)
            if (j - i < k) {
                v.re[(std::size_t)i + (std::size_t)j * l] = 0;
                if (!v.im.empty()) v.im[(std::size_t)i + (std::size_t)j * l] = 0;
            }
    if (aEntiers64(args[0])) {
        std::vector<Int128> exacts(v.re.size());
        for (std::size_t p = 0; p < exacts.size(); ++p)
            exacts[p] = v.re[p] == 0 ? 0 : entierExact(args[0], p);
        poserEntiers64(v, exacts);
    }
    return {v};
}

FONCTION(fnTril) {
    INUTILISE
    exigerArguments(args, 1, 2, "tril");
    exigerNumerique(args[0], "tril");
    Valeur v = args[0];
    int k = args.size() > 1 ? (int)args[1].scal() : 0;
    int l = v.nlignes(), c = v.ncolonnes();
    for (int j = 0; j < c; ++j)
        for (int i = 0; i < l; ++i)
            if (j - i > k) {
                v.re[(std::size_t)i + (std::size_t)j * l] = 0;
                if (!v.im.empty()) v.im[(std::size_t)i + (std::size_t)j * l] = 0;
            }
    if (aEntiers64(args[0])) {
        std::vector<Int128> exacts(v.re.size());
        for (std::size_t p = 0; p < exacts.size(); ++p)
            exacts[p] = v.re[p] == 0 ? 0 : entierExact(args[0], p);
        poserEntiers64(v, exacts);
    }
    return {v};
}

FONCTION(fnKron) {
    INUTILISE
    exigerArguments(args, 2, 2, "kron");
    const Valeur& a = enDouble(args[0]);
    const Valeur& b = enDouble(args[1]);
    int la = a.nlignes(), ca = a.ncolonnes(), lb = b.nlignes(), cb = b.ncolonnes();
    if (classeEntiere(a.classe) || classeEntiere(b.classe) || a.classe == Classe::Simple ||
        b.classe == Classe::Simple) {
        // Chaque élément est un produit de MATLAB : sa classe, sa saturation,
        // ses 64 bits exacts.
        const Dims rd{la * lb, ca * cb};
        std::vector<std::size_t> ra, rb;
        ra.reserve(produitDims(rd));
        rb.reserve(produitDims(rd));
        for (int j = 0; j < ca; ++j)
            for (int q = 0; q < cb; ++q)
                for (int i = 0; i < la; ++i)
                    for (int p = 0; p < lb; ++p) {
                        ra.push_back((std::size_t)i + (std::size_t)j * (std::size_t)la);
                        rb.push_back((std::size_t)p + (std::size_t)q * (std::size_t)lb);
                    }
        return {operationBinaire(".*", cueillir(a, ra, rd), cueillir(b, rb, rd))};
    }
    Valeur r = Valeur::matrice(la * lb, ca * cb);
    // Un facteur complexe donne un produit complexe : (x+iy)(u+iv).
    bool complexe = a.estComplexe() || b.estComplexe();
    if (complexe) r.im.assign(r.re.size(), 0.0);
    for (int i = 0; i < la; ++i)
        for (int j = 0; j < ca; ++j)
            for (int p = 0; p < lb; ++p)
                for (int q = 0; q < cb; ++q) {
                    std::size_t ia = (std::size_t)i + (std::size_t)j * la;
                    std::size_t ib = (std::size_t)p + (std::size_t)q * lb;
                    std::size_t ir = (std::size_t)(i * lb + p) +
                                     (std::size_t)(j * cb + q) * (la * lb);
                    double ar = a.re[ia], br = b.re[ib];
                    double ai = a.im.empty() ? 0.0 : a.im[ia];
                    double bi = b.im.empty() ? 0.0 : b.im[ib];
                    r.re[ir] = ar * br - ai * bi;
                    if (complexe) r.im[ir] = ar * bi + ai * br;
                }
    if (complexe) r.compacter();
    return {r};
}

FONCTION(fnCross) {
    INUTILISE
    exigerArguments(args, 2, 3, "cross");
    Valeur a = enDouble(args[0]);
    Valeur b = enDouble(args[1]);
    // Deux vecteurs à trois éléments, l'un ligne et l'autre colonne : le
    // résultat prend la forme du premier, comme dans MATLAB.
    if (a.nelem() == 3 && b.nelem() == 3 && a.estVecteur() && b.estVecteur()) b.dims = a.dims;
    if (a.dims != b.dims)
        erreur("MATLAB:cross:InvalidDimAorB", "A and B must be of the same size.");
    // La dimension : celle donnée, ou la première de longueur trois.
    int dim = -1;
    if (args.size() > 2) {
        dim = (int)args[2].scal() - 1;
        if (dim < 0 || dim >= (int)a.dims.size() || a.dims[(std::size_t)dim] != 3)
            erreur("MATLAB:cross:InvalidDimAorBForCrossProd",
                   "A and B must be of length 3 in the dimension in which the cross product "
                   "is taken.");
    } else {
        for (std::size_t d = 0; d < a.dims.size(); ++d)
            if (a.dims[d] == 3) { dim = (int)d; break; }
        if (dim < 0)
            erreur("MATLAB:cross:InvalidDimAorBForCrossProd",
                   "A and B must have at least one dimension of length 3.");
    }
    std::size_t pas = 1;
    for (int d = 0; d < dim; ++d) pas *= (std::size_t)a.dims[(std::size_t)d];
    std::size_t n = a.nelem();
    bool complexe = a.estComplexe() || b.estComplexe();
    Valeur r = a;
    r.re.assign(n, 0.0);
    r.im.assign(complexe ? n : 0, 0.0);
    auto lire = [](const Valeur& v, std::size_t k) {
        return std::complex<double>(v.re[k], v.im.empty() ? 0.0 : v.im[k]);
    };
    // Chaque fibre de longueur trois le long de dim : base + k*pas.
    for (std::size_t base = 0; base < n; ++base) {
        if ((base / pas) % 3 != 0) continue;
        std::size_t i0 = base, i1 = base + pas, i2 = base + 2 * pas;
        auto a0 = lire(a, i0), a1 = lire(a, i1), a2 = lire(a, i2);
        auto b0 = lire(b, i0), b1 = lire(b, i1), b2 = lire(b, i2);
        std::complex<double> c[3] = {a1 * b2 - a2 * b1, a2 * b0 - a0 * b2, a0 * b1 - a1 * b0};
        std::size_t indices[3] = {i0, i1, i2};
        for (int k = 0; k < 3; ++k) {
            r.re[indices[k]] = c[k].real();
            if (complexe) r.im[indices[k]] = c[k].imag();
        }
    }
    r.compacter();
    return {r};
}

FONCTION(fnDot) {
    INUTILISE
    exigerArguments(args, 2, 3, "dot");
    const Valeur& a = enDouble(args[0]);
    const Valeur& b = enDouble(args[1]);
    if (a.estVecteur() && b.estVecteur()) {
        double sr = 0, si = 0;
        for (std::size_t k = 0; k < a.nelem() && k < b.nelem(); ++k) {
            double ar = a.re[k], ai = a.im.empty() ? 0 : -a.im[k];
            double br = b.re[k], bi = b.im.empty() ? 0 : b.im[k];
            sr += ar * br - ai * bi;
            si += ar * bi + ai * br;
        }
        return {si == 0 ? Valeur::scalaire(sr) : Valeur::complexe(sr, si)};
    }
    Valeur produit = operationBinaire(".*", a, b);
    return {reduire(produit, dimensionParDefaut(produit), false,
                    [](const std::vector<double>& t) {
                        double s = 0;
                        for (double x : t) s += x;
                        return s;
                    })};
}

// accumarray(IND,DONNEES,TAILLE,F,REMPLISSAGE,CREUX), d'après la page
// accumarray : chaque ligne d'IND est un indice à autant de dimensions que
// de colonnes, une cellule de vecteurs en donne les colonnes. La somme de
// doubles se fait ici ; F, une autre classe ou un résultat creux passent par
// matlibre_accumuler.
FONCTION(fnAccumarray) {
    INUTILISE
    exigerArguments(args, 2, 6, "accumarray");
    std::vector<Valeur> colonnes;
    if (args[0].estCellule()) {
        for (const auto& c : args[0].cellules) colonnes.push_back(enDouble(c));
        for (const auto& c : colonnes)
            if (c.nelem() != colonnes[0].nelem())
                erreur("MATLAB:accumarray:sizeMismatch",
                       "The vectors of the indices must have the same length.");
    } else {
        const Valeur ind = enDouble(args[0]);
        // La page dit d'un vecteur qu'il a la longueur des données : une
        // ligne de cette longueur se lit comme une colonne.
        const bool ligne = ind.nlignes() == 1 && ind.ncolonnes() > 1 &&
                           args[1].nelem() == ind.nelem();
        const int l = ligne ? ind.ncolonnes() : ind.nlignes();
        const int c = ligne ? 1 : (ind.nlignes() ? (int)(ind.nelem() / (std::size_t)l) : 1);
        for (int k = 0; k < c; ++k) {
            Valeur colonne = Valeur::matrice(l, 1);
            for (int i = 0; i < l; ++i) colonne.re[(std::size_t)i] = ind.re[(std::size_t)(i + k * l)];
            colonnes.push_back(colonne);
        }
    }
    if (colonnes.empty()) colonnes.push_back(Valeur::matrice(0, 1));
    const std::size_t n = colonnes[0].nelem();
    if (args[1].nelem() != 1 && args[1].nelem() != n)
        erreur("MATLAB:accumarray:sizeMismatch",
               "The data must be a scalar, or have one element per row of the indices.");
    // La taille : le plus grand indice de chaque dimension, ou SZ.
    Dims taille;
    for (const auto& c : colonnes) {
        double haut = 0;
        for (double v : c.re) {
            if (!(v >= 1) || v != std::floor(v) || v > 2147483647.0)
                erreur("MATLAB:accumarray:nonPosIntIndValues",
                       "The indices must be positive integers.");
            haut = std::max(haut, v);
        }
        taille.push_back((int)haut);
    }
    const bool fournie = args.size() > 2 && !args[2].estVide();
    if (fournie) {
        const Valeur sz = enDouble(args[2]);
        const std::size_t d = std::max(sz.nelem(), taille.size());
        const bool assez = sz.nelem() == taille.size() ||
                           (taille.size() == 1 && sz.nelem() == 2);
        taille.resize(d, 1);
        for (std::size_t k = 0; k < sz.nelem(); ++k)
            if (!assez || !(sz.re[k] >= taille[k]) || sz.re[k] != std::floor(sz.re[k]))
                erreur("MATLAB:accumarray:sizeTooSmall",
                       "The output size must have one dimension per column of the indices, and "
                       "match or exceed the largest index of each.");
            else
                taille[k] = (int)sz.re[k];
    }
    if (taille.size() == 1) taille.push_back(1);
    Valeur rangs = Valeur::matrice((int)n, 1);
    double pas = 1;
    for (std::size_t c = 0; c < colonnes.size(); ++c) {
        for (std::size_t k = 0; k < n; ++k) rangs.re[k] += (colonnes[c].re[k] - 1) * pas;
        pas *= taille[c];
    }
    const Valeur& donnees = args[1];
    const bool somme = args.size() < 4 || args[3].estVide();
    const bool remplir = args.size() > 4 && !args[4].estVide();
    const bool creux = args.size() > 5 && enDouble(args[5]).scal() != 0;
    const bool simple = donnees.im.empty() && !donnees.estCreux() &&
                        (donnees.classe == Classe::Double || donnees.classe == Classe::Logique);
    if (!somme || remplir || creux || !simple) {
        for (double& v : rangs.re) v += 1;
        const std::vector<double> dims(taille.begin(), taille.end());
        return it.appeler("matlibre_accumuler",
                          {rangs, donnees, Valeur::ligne(dims),
                           somme ? Valeur::vide() : args[3],
                           remplir ? args[4] : Valeur::vide(), Valeur::booleen(creux)},
                          1);
    }
    Valeur r = Valeur::matriceDims(taille);
    for (std::size_t k = 0; k < n; ++k)
        r.re[(std::size_t)rangs.re[k]] += donnees.re[donnees.nelem() == 1 ? 0 : k];
    return {r};
}

FONCTION(fnHistc) {
    INUTILISE
    exigerArguments(args, 2, 3, "histc");
    const Valeur& x = enDouble(args[0]);
    const Valeur& bords = enDouble(args[1]);
    std::size_t nb = bords.nelem();
    Valeur r = Valeur::matriceDims(bords.dims);
    for (std::size_t k = 0; k < x.nelem(); ++k) {
        double v = x.re[k];
        for (std::size_t b = 0; b < nb; ++b) {
            bool dedans = (b + 1 < nb) ? (v >= bords.re[b] && v < bords.re[b + 1])
                                       : (v == bords.re[b]);
            if (dedans) {
                r.re[b] += 1;
                break;
            }
        }
    }
    return {r};
}

// Demele les arguments de TRAPZ et CUMTRAPZ. Avec deux arguments, un
// second scalaire est la dimension — « trapz(Y, 2) » — et un second
// tableau est l'ordonnee — « trapz(X, Y) ». Sans cette distinction,
// « trapz(ones(3,4), 2) » prenait 2 pour une abscisse et rendait un
// scalaire nul.
static void demelerTrapz(Arguments& args, const char* nom, Valeur& y,
                         std::vector<double>& x, int& dim) {
    exigerNumerique(args[0], nom);
    bool abscissesDonnees = false;
    if (args.size() >= 3) {
        exigerNumerique(args[1], nom);
        abscissesDonnees = true;
        dim = (int)args[2].scal() - 1;
    } else if (args.size() == 2) {
        exigerNumerique(args[1], nom);
        if (args[1].nelem() == 1 && args[0].nelem() != 1) {
            dim = (int)args[1].scal() - 1;
        } else {
            abscissesDonnees = true;
            dim = -1;
        }
    } else {
        dim = -1;
    }
    y = enDouble(abscissesDonnees ? args[1] : args[0]);
    if (dim < 0) dim = dimensionParDefaut(y);
    Dims d = y.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    std::size_t taille = (std::size_t)d[(std::size_t)dim];
    x.clear();
    if (abscissesDonnees) {
        const Valeur& a = enDouble(args[0]);
        if (a.nelem() == taille)
            for (std::size_t k = 0; k < a.nelem(); ++k) x.push_back(a.re[k]);
        else if (a.nelem() == y.nelem())
            for (std::size_t k = 0; k < taille; ++k) x.push_back(a.re[k]);
        else
            erreur("MATLAB:trapz:LengthXmismatchY",
                   "LENGTH(X) must equal the length of Y along the integration dimension.");
    } else {
        for (std::size_t k = 0; k < taille; ++k) x.push_back((double)(k + 1));
    }
}

FONCTION(fnCumtrapz) {
    INUTILISE
    exigerArguments(args, 1, 3, "cumtrapz");
    Valeur y;
    std::vector<double> xDemele;
    int dimDemelee = -1;
    demelerTrapz(args, "cumtrapz", y, xDemele, dimDemelee);
    // Une matrice s'integre colonne par colonne, comme CUMSUM.
    if (!y.estVecteur() && !y.estScalaire()) {
        Dims d = y.dims;
        while ((int)d.size() <= dimDemelee) d.push_back(1);
        std::size_t interne = 1;
        for (int k = 0; k < dimDemelee; ++k) interne *= (std::size_t)d[(std::size_t)k];
        std::size_t taille = (std::size_t)d[(std::size_t)dimDemelee];
        std::size_t externe = (taille && interne) ? y.nelem() / (interne * taille) : 0;
        Valeur r = y;
        r.classe = Classe::Double;
        bool complexe = y.estComplexe();
        if (complexe) r.assurerImaginaire();
        for (std::size_t a = 0; a < externe; ++a)
            for (std::size_t b = 0; b < interne; ++b) {
                double s = 0, si = 0;
                std::size_t premier = a * interne * taille + b;
                r.re[premier] = 0;
                if (complexe) r.im[premier] = 0;
                for (std::size_t i = 1; i < taille; ++i) {
                    std::size_t p = premier + i * interne;
                    std::size_t q = p - interne;
                    double pas = 0.5 * (xDemele[i] - xDemele[i - 1]);
                    s += pas * (y.re[p] + y.re[q]);
                    if (complexe) si += pas * (y.im[p] + y.im[q]);
                    r.re[p] = s;
                    if (complexe) r.im[p] = si;
                }
            }
        r.compacter();
        return {r};
    }
    const std::vector<double>& x = xDemele;
    std::vector<double> r(y.nelem(), 0.0);
    for (std::size_t k = 1; k < y.nelem(); ++k)
        r[k] = r[k - 1] + 0.5 * (x[k] - x[k - 1]) * (y.re[k] + y.re[k - 1]);
    Valeur sortie = y.estColonne() ? Valeur::colonne(r) : Valeur::ligne(r);
    // La partie imaginaire s'integre comme la reelle : l'oublier rendait
    // muette l'integration d'un signal analytique ou d'une ondelette
    // complexe.
    if (y.estComplexe()) {
        std::vector<double> ri(y.nelem(), 0.0);
        for (std::size_t k = 1; k < y.nelem(); ++k)
            ri[k] = ri[k - 1] + 0.5 * (x[k] - x[k - 1]) * (y.im[k] + y.im[k - 1]);
        sortie.im = ri;
    }
    return {sortie};
}

FONCTION(fnTrapz) {
    INUTILISE
    exigerArguments(args, 1, 3, "trapz");
    Valeur y;
    std::vector<double> x;
    int dim = -1;
    demelerTrapz(args, "trapz", y, x, dim);
    Dims d = y.dims;
    while ((int)d.size() <= dim) d.push_back(1);
    Dims rd = d;
    rd[(std::size_t)dim] = 1;
    std::size_t interne = 1;
    for (int k = 0; k < dim; ++k) interne *= (std::size_t)d[(std::size_t)k];
    std::size_t taille = (std::size_t)d[(std::size_t)dim];
    std::size_t externe = (taille && interne) ? y.nelem() / (interne * taille) : 0;
    Valeur r = Valeur::matriceDims(rd);
    bool complexe = y.estComplexe();
    if (complexe) r.assurerImaginaire();
    for (std::size_t a = 0; a < externe; ++a)
        for (std::size_t b = 0; b < interne; ++b) {
            double s = 0, si = 0;
            for (std::size_t i = 1; i < taille; ++i) {
                std::size_t p = a * interne * taille + b + i * interne;
                std::size_t q = p - interne;
                double pas = 0.5 * (x[i] - x[i - 1]);
                s += pas * (y.re[p] + y.re[q]);
                if (complexe) si += pas * (y.im[p] + y.im[q]);
            }
            std::size_t sortie = a * interne + b;
            r.re[sortie] = s;
            if (complexe) r.im[sortie] = si;
        }
    r.compacter();
    return {r};
}

FONCTION(fnMagic) {
    INUTILISE
    int n = (int)argScalaire(args, 0, "magic");
    Valeur r = Valeur::matrice(n, n);
    auto poser = [&](int i, int j, double v) { r.re[(std::size_t)i + (std::size_t)j * n] = v; };
    if (n % 2 == 1) {
        int i = 0, j = n / 2;
        for (int k = 1; k <= n * n; ++k) {
            poser(i, j, k);
            int ni = (i - 1 + n) % n, nj = (j + 1) % n;
            if (r.re[(std::size_t)ni + (std::size_t)nj * n] != 0) {
                ni = (i + 1) % n;
                nj = j;
            }
            i = ni;
            j = nj;
        }
    } else if (n % 4 == 0) {
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                int v = i * n + j + 1;
                bool garde = ((i % 4 == 0 || i % 4 == 3) && (j % 4 == 0 || j % 4 == 3)) ||
                             ((i % 4 == 1 || i % 4 == 2) && (j % 4 == 1 || j % 4 == 2));
                poser(i, j, garde ? (n * n + 1 - v) : v);
            }
    } else {
        // Méthode LUX pour n = 4k+2.
        int m = n / 2;
        Valeur base = Valeur::matrice(m, m);
        int i = 0, j = m / 2;
        for (int k = 1; k <= m * m; ++k) {
            base.re[(std::size_t)i + (std::size_t)j * m] = k;
            int ni = (i - 1 + m) % m, nj = (j + 1) % m;
            if (base.re[(std::size_t)ni + (std::size_t)nj * m] != 0) {
                ni = (i + 1) % m;
                nj = j;
            }
            i = ni;
            j = nj;
        }
        int k = (n - 2) / 4;
        for (int a = 0; a < m; ++a)
            for (int b = 0; b < m; ++b) {
                double v = base.re[(std::size_t)a + (std::size_t)b * m];
                poser(a, b, v);
                poser(a + m, b + m, v + m * m);
                poser(a, b + m, v + 2 * m * m);
                poser(a + m, b, v + 3 * m * m);
            }
        for (int a = 0; a < m; ++a) {
            for (int b = 0; b < k; ++b) {
                int col = (a == m / 2) ? b + m / 2 : b;
                if (col < m) {
                    double t = r.re[(std::size_t)a + (std::size_t)col * n];
                    r.re[(std::size_t)a + (std::size_t)col * n] =
                        r.re[(std::size_t)(a + m) + (std::size_t)col * n];
                    r.re[(std::size_t)(a + m) + (std::size_t)col * n] = t;
                }
            }
            for (int b = 0; b < k - 1; ++b) {
                int col = n - 1 - b;
                double t = r.re[(std::size_t)a + (std::size_t)col * n];
                r.re[(std::size_t)a + (std::size_t)col * n] =
                    r.re[(std::size_t)(a + m) + (std::size_t)col * n];
                r.re[(std::size_t)(a + m) + (std::size_t)col * n] = t;
            }
        }
    }
    return {r};
}

}  // namespace

void enregistrerTableaux(Interpreteur& it) {
    it.enregistrer("sum", fnSum, "tableaux", "sum  Somme des elements.");
    it.enregistrer("prod", fnProd, "tableaux", "prod  Produit des elements.");
    it.enregistrer("cumsum", fnCumsum, "tableaux", "cumsum  Somme cumulee.");
    it.enregistrer("cumprod", fnCumprod, "tableaux", "cumprod  Produit cumule.");
    it.enregistrer("max", fnMax, "tableaux", "max  Plus grand element, avec son indice.");
    it.enregistrer("min", fnMin, "tableaux", "min  Plus petit element, avec son indice.");
    it.enregistrer("cummax", fnCummax, "tableaux", "cummax  Maximum cumule.");
    it.enregistrer("cummin", fnCummin, "tableaux", "cummin  Minimum cumule.");
    it.enregistrer("sort", fnSort, "tableaux", "sort  Tri croissant ou decroissant.");
    it.enregistrer("sortrows", fnSortrows, "tableaux", "sortrows  Tri des lignes d'une matrice.");
    it.enregistrer("find", fnFind, "tableaux", "find  Indices des elements non nuls.");
    it.enregistrer("any", fnAny, "tableaux", "any  Vrai si au moins un element est vrai.");
    it.enregistrer("all", fnAll, "tableaux", "all  Vrai si tous les elements sont vrais.");
    it.enregistrer("nnz", fnNnz, "tableaux", "nnz  Nombre d'elements non nuls.");
    it.enregistrer("diff", fnDiff, "tableaux", "diff  Differences successives.");
    it.enregistrer("unique", fnUnique, "tableaux", "unique  Valeurs distinctes triees.");
    it.enregistrer("ismember", fnIsmember, "tableaux", "ismember  Appartenance a un ensemble.");
    it.enregistrer("union", fnUnion, "tableaux", "union  Reunion de deux ensembles.");
    it.enregistrer("intersect", fnIntersect, "tableaux", "intersect  Intersection.");
    it.enregistrer("setdiff", fnSetdiff, "tableaux", "setdiff  Difference ensembliste.");
    it.enregistrer("diag", fnDiag, "tableaux", "diag  Diagonale ou matrice diagonale.");
    it.enregistrer("triu", fnTriu, "tableaux", "triu  Partie triangulaire superieure.");
    it.enregistrer("tril", fnTril, "tableaux", "tril  Partie triangulaire inferieure.");
    it.enregistrer("kron", fnKron, "tableaux", "kron  Produit de Kronecker.");
    it.enregistrer("cross", fnCross, "tableaux", "cross  Produit vectoriel.");
    it.enregistrer("dot", suitSimple<fnDot, 2>, "tableaux", "dot  Produit scalaire.");
    it.enregistrer("accumarray", fnAccumarray, "tableaux", "accumarray  Accumulation par indice.");
    it.enregistrer("histc", fnHistc, "tableaux", "histc  Comptage par intervalles.");
    it.enregistrer("trapz", fnTrapz, "tableaux", "trapz  Integration par trapezes.");
    it.enregistrer("cumtrapz", fnCumtrapz, "tableaux", "cumtrapz  Integration cumulee.");
    it.enregistrer("magic", fnMagic, "tableaux", "magic  Carre magique d'ordre n.");
}

}  // namespace matlibre
