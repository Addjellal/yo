// Base.cpp — création de tableaux, tailles, classes et conversions.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <random>
#include <map>
#include <set>
#include <sstream>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Creux.h"
#include "matlibre/Erreur.h"
#include "matlibre/Unites.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

// Sépare une éventuelle classe finale : zeros(3,'int32'), ou un modèle dont
// prendre la classe : zeros(3,'like',P). COMPLEXE et CREUX disent, si on les
// demande, que le modèle l'est : le résultat doit l'être aussi.
Classe extraireClasse(std::vector<Valeur>& args, Classe defaut, bool* complexe = nullptr,
                      bool* creux = nullptr) {
    if (args.empty()) return defaut;
    if (args.size() >= 2) {
        const Valeur& mot = args[args.size() - 2];
        if ((mot.estTexte() || mot.estChaine()) && minuscules(mot.versTexte(), false) == "like") {
            const Valeur modele = args.back();
            const Classe c = modele.classe;
            if (c != Classe::Double && c != Classe::Simple && c != Classe::Logique &&
                !classeEntiere(c))
                erreur("MATLAB:like:UnsupportedClass",
                       "The prototype given after 'like' must be a numeric or logical array.");
            args.resize(args.size() - 2);
            for (Valeur& a : args) a = assurerDense(a);
            if (complexe) *complexe = !modele.im.empty();
            if (creux) *creux = modele.estCreux();
            return c;
        }
    }
    const Valeur& dernier = args.back();
    if (dernier.estTexte() || dernier.estChaine()) {
        bool trouve = false;
        std::string nom = dernier.versTexte();
        Classe c = classeDepuisNom(nom, &trouve);
        if (trouve) {
            args.pop_back();
            return c;
        }
    }
    return defaut;
}

FONCTION(fnSize) {
    INUTILISE
    exigerArguments(args, 1, 3, "size");
    for (std::size_t k = 1; k < args.size(); ++k) exigerNumerique(args[k], "size");
    Dims d = args[0].dims;
    while (d.size() < 2) d.push_back(1);
    if (args.size() >= 2) {
        std::vector<double> sorties;
        const Valeur& sel = args[1];
        for (std::size_t k = 0; k < sel.nelem(); ++k) {
            int dim = (int)sel.re[k];
            sorties.push_back(dim >= 1 && dim <= (int)d.size() ? d[(std::size_t)dim - 1] : 1);
        }
        if (sorties.size() == 1) return {Valeur::scalaire(sorties[0])};
        return {Valeur::ligne(sorties)};
    }
    if (nargout <= 1) {
        std::vector<double> v(d.begin(), d.end());
        return {Valeur::ligne(v)};
    }
    std::vector<Valeur> sorties;
    for (int k = 0; k < nargout; ++k) {
        if (k == nargout - 1) {
            double reste = 1;
            for (std::size_t j = (std::size_t)k; j < d.size(); ++j) reste *= d[j];
            sorties.push_back(Valeur::scalaire((std::size_t)k < d.size() ? reste : 1));
        } else {
            sorties.push_back(
                Valeur::scalaire((std::size_t)k < d.size() ? d[(std::size_t)k] : 1));
        }
    }
    return sorties;
}

FONCTION(fnNumel) {
    INUTILISE
    exigerArguments(args, 1, 0, "numel");
    return {Valeur::scalaire((double)args[0].nelem())};
}

FONCTION(fnLength) {
    INUTILISE
    exigerArguments(args, 1, 1, "length");
    if (args[0].nelem() == 0) return {Valeur::scalaire(0)};
    int m = 0;
    for (int d : args[0].dims) m = std::max(m, d);
    return {Valeur::scalaire(m)};
}

FONCTION(fnNdims) {
    INUTILISE
    exigerArguments(args, 1, 1, "ndims");
    return {Valeur::scalaire((double)std::max<std::size_t>(2, args[0].dims.size()))};
}

FONCTION(fnIsempty) {
    INUTILISE
    exigerArguments(args, 1, 1, "isempty");
    return {Valeur::booleen(args[0].nelem() == 0)};
}

FONCTION(fnIsscalar) {
    INUTILISE
    return {Valeur::booleen(args[0].nelem() == 1)};
}
FONCTION(fnIsvector) {
    INUTILISE
    const Valeur& v = args[0];
    return {Valeur::booleen(v.dims.size() == 2 && (v.dims[0] == 1 || v.dims[1] == 1) &&
                            v.nelem() >= 1)};
}
FONCTION(fnIsrow) {
    INUTILISE
    return {Valeur::booleen(args[0].dims.size() == 2 && args[0].dims[0] == 1)};
}
FONCTION(fnIscolumn) {
    INUTILISE
    return {Valeur::booleen(args[0].dims.size() == 2 && args[0].dims[1] == 1)};
}
FONCTION(fnIsmatrix) {
    INUTILISE
    return {Valeur::booleen(args[0].dims.size() <= 2)};
}

Valeur remplir(std::vector<Valeur>& args, double valeur, Classe defaut) {
    bool complexe = false, creux = false;
    Classe c = extraireClasse(args, defaut, &complexe, &creux);
    Dims d = dimsDepuisArguments(args, 0, args.size());
    if (creux && valeur == 0 && d.size() == 2) return creuxVide(d[0], d[1]);
    Valeur v = Valeur::matriceDims(d, valeur);
    v.classe = c;
    if (complexe) v.im.assign(v.re.size(), 0.0);
    return v;
}

FONCTION(fnZeros) { INUTILISE return {remplir(args, 0.0, Classe::Double)}; }
FONCTION(fnOnes) { INUTILISE return {remplir(args, 1.0, Classe::Double)}; }
FONCTION(fnTrue) { INUTILISE return {remplir(args, 1.0, Classe::Logique)}; }
FONCTION(fnFalse) { INUTILISE return {remplir(args, 0.0, Classe::Logique)}; }
FONCTION(fnNan) { INUTILISE return {remplir(args, NAN, Classe::Double)}; }
FONCTION(fnInf) { INUTILISE return {remplir(args, INFINITY, Classe::Double)}; }

FONCTION(fnEye) {
    INUTILISE
    bool complexe = false, creux = false;
    Classe c = extraireClasse(args, Classe::Double, &complexe, &creux);
    Dims d = dimsDepuisArguments(args, 0, args.size());
    if (args.empty()) d = Dims{1, 1};
    Valeur v = Valeur::matrice(d[0], d[1]);
    v.classe = c;
    for (int k = 0; k < std::min(d[0], d[1]); ++k)
        v.re[(std::size_t)k + (std::size_t)k * d[0]] = 1.0;
    if (creux) return {creuxDepuisDense(v)};
    if (complexe) v.im.assign(v.re.size(), 0.0);
    return {v};
}

FONCTION(fnPi) { INUTILISE return {Valeur::scalaire(3.14159265358979323846)}; }
FONCTION(fnE) { INUTILISE return {Valeur::scalaire(2.71828182845904523536)}; }
FONCTION(fnEps) {
    INUTILISE
    if (args.empty()) return {Valeur::scalaire(2.220446049250313e-16)};
    if (args[0].estTexte() || args[0].estChaine()) {
        std::string s = args[0].versTexte();
        if (s == "single") {
            Valeur v = Valeur::scalaire(1.1920929e-07);
            v.classe = Classe::Simple;
            return {v};
        }
        return {Valeur::scalaire(2.220446049250313e-16)};
    }
    return {appliquerReel(args[0], [](double x) {
        if (x == 0) return 4.940656458412465e-324;
        double e = std::floor(std::log2(std::fabs(x)));
        return std::pow(2.0, e - 52.0);
    })};
}
FONCTION(fnRealmax) { INUTILISE return {Valeur::scalaire(1.7976931348623157e308)}; }
FONCTION(fnRealmin) { INUTILISE return {Valeur::scalaire(2.2250738585072014e-308)}; }
FONCTION(fnFlintmax) { INUTILISE return {Valeur::scalaire(9007199254740992.0)}; }
FONCTION(fnImaginaire) { INUTILISE return {Valeur::complexe(0, 1)}; }

FONCTION(fnIntmax) {
    INUTILISE
    std::string nom = args.empty() ? "int32" : args[0].versTexte();
    bool trouve;
    Classe c = classeDepuisNom(nom, &trouve);
    if (!trouve || !classeEntiere(c))
        erreur("MATLAB:intmax:invalidClassName", "Invalid integer class name.");
    // int64 et uint64 : la borne exacte, 2^63 - 1 et non le double 2^63.
    if (classe64(c)) return {appliquerClasse(Valeur::scalaire(borneHaute(c)), c)};
    Valeur v = Valeur::scalaire(borneHaute(c));
    v.classe = c;
    return {v};
}
FONCTION(fnIntmin) {
    INUTILISE
    std::string nom = args.empty() ? "int32" : args[0].versTexte();
    bool trouve;
    Classe c = classeDepuisNom(nom, &trouve);
    if (!trouve || !classeEntiere(c))
        erreur("MATLAB:intmin:invalidClassName", "Invalid integer class name.");
    // int64 et uint64 : la borne exacte, 2^63 - 1 et non le double 2^63.
    if (classe64(c)) return {appliquerClasse(Valeur::scalaire(borneBasse(c)), c)};
    Valeur v = Valeur::scalaire(borneBasse(c));
    v.classe = c;
    return {v};
}

// ------------------------------------------------------------- aléatoire

// La graine d'un appel historique, rand('seed', g) ou rand('twister', g).
bool ancienneGraine(Interpreteur& it, const Arguments& args) {
    if (args.empty() || !(args[0].estTexte() || args[0].estChaine())) return false;
    std::string quoi = args[0].versTexte();
    if (quoi != "seed" && quoi != "state" && quoi != "twister") return false;
    double graine = args.size() > 1 && args[1].nelem() >= 1 ? args[1].scal() : 0.0;
    it.generateur.initialiser((std::uint32_t)graine);
    return true;
}

FONCTION(fnRand) {
    INUTILISE
    if (ancienneGraine(it, args)) return {};
    Classe c = extraireClasse(args, Classe::Double);
    Dims d = dimsDepuisArguments(args, 0, args.size());
    Valeur v = Valeur::matriceDims(d);
    for (auto& x : v.re) x = it.generateur.uniforme();
    if (c == Classe::Simple)
        for (auto& x : v.re) x = (double)(float)x;
    v.classe = c;
    return {v};
}

FONCTION(fnRandn) {
    INUTILISE
    if (ancienneGraine(it, args)) return {};
    Classe c = extraireClasse(args, Classe::Double);
    Dims d = dimsDepuisArguments(args, 0, args.size());
    Valeur v = Valeur::matriceDims(d);
    for (auto& x : v.re) x = it.generateur.normale();
    if (c == Classe::Simple)
        for (auto& x : v.re) x = (double)(float)x;
    v.classe = c;
    return {v};
}

// randi([bas haut]) : bas - 1 + ceil(u (haut - bas + 1)), ce que fait
// MATLAB — rng default puis randi(10,1,5) rend 9 10 2 10 7.
FONCTION(fnRandi) {
    INUTILISE
    exigerArguments(args, 1, 0, "randi");
    for (std::size_t k = 0; k < args.size(); ++k)
        if (!(args[k].estTexte() || args[k].estChaine())) exigerNumerique(args[k], "randi");
    Classe c = extraireClasse(args, Classe::Double);
    double bas = 1, haut = 1;
    if (args[0].nelem() >= 2) {
        bas = args[0].re[0];
        haut = args[0].re[1];
    } else {
        haut = args[0].scal();
    }
    if (!(haut >= bas) || bas != std::floor(bas) || haut != std::floor(haut))
        erreur("MATLAB:randi:invalidLimits",
               "The first input must be a positive integer, or a pair of increasing integers.");
    Dims d = dimsDepuisArguments(args, 1, args.size());
    if (args.size() == 1) d = Dims{1, 1};
    Valeur v = Valeur::matriceDims(d);
    double etendue = haut - bas + 1;
    for (auto& x : v.re) x = bas - 1 + std::ceil(it.generateur.uniforme() * etendue);
    v.classe = c;
    return {v};
}

// randperm(n) : l'ordre qui trie n tirages de rand, comme MATLAB — rng
// default puis randperm(8) rend 6 3 7 8 5 1 2 4. randperm(n,k) en garde
// les k premiers.
FONCTION(fnRandperm) {
    INUTILISE
    exigerArguments(args, 1, 2, "randperm");
    int n = (int)argScalaire(args, 0, "randperm");
    int k = args.size() > 1 ? (int)args[1].scal() : n;
    if (n < 0 || k < 0 || k > n)
        erreur("MATLAB:randperm:inputKTooLarge", "K must be less than or equal to N.");
    std::vector<std::pair<double, int>> tirages((std::size_t)n);
    for (int i = 0; i < n; ++i) tirages[(std::size_t)i] = {it.generateur.uniforme(), i + 1};
    std::stable_sort(tirages.begin(), tirages.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<double> v((std::size_t)k);
    for (int i = 0; i < k; ++i) v[(std::size_t)i] = tirages[(std::size_t)i].second;
    return {Valeur::ligne(v)};
}

// L'état du générateur, comme le champ State de rng : 625 entiers.
static Valeur etatGenerateur(const GenerateurMatlab& g) {
    auto e = g.etat();
    Valeur v = Valeur::matrice((int)e.size(), 1);
    for (std::size_t k = 0; k < e.size(); ++k) v.re[k] = e[k];
    v.classe = Classe::UInt32;
    return v;
}

static void restaurerGenerateur(GenerateurMatlab& g, const Valeur& etat) {
    if (etat.nelem() != 625)
        erreur("MATLAB:rng:badState",
               "The state of the 'twister' generator must have 625 elements.");
    std::array<std::uint32_t, 625> e{};
    for (std::size_t k = 0; k < 625; ++k) e[k] = (std::uint32_t)etat.re[k];
    g.restaurer(e);
}

// rng(graine), rng(graine,'twister'), rng('default'), rng('shuffle'),
// rng(S), S = rng : comme MATLAB, avec son générateur 'twister' — les
// autres (philox, threefry, combRecursive...) sont refusés en le disant.
FONCTION(fnRng) {
    // Propre au fil : le générateur appartient à chaque interpréteur, la
    // graine qu'on en rapporte aussi — sinon les travailleurs d'un parfor
    // l'écrivaient ensemble, sans verrou.
    static thread_local double dernierGerme = 0.0;
    auto rendreEtat = [&]() {
        Valeur s;
        s.classe = Classe::Structure;
        s.dims = {1, 1};
        s.st = std::make_shared<ChampsStructure>();
        s.st->ordre = {"Type", "Seed", "State"};
        s.st->champs["Type"] = {Valeur::texte("twister")};
        s.st->champs["Seed"] = {Valeur::scalaire(dernierGerme)};
        s.st->champs["State"] = {etatGenerateur(it.generateur)};
        return s;
    };
    if (args.empty()) {
        if (nargout >= 1) return {rendreEtat()};
        return {};
    }
    Valeur avant;
    if (nargout >= 1) avant = rendreEtat();
    if (args[0].classe == Classe::Structure) {
        // rng(S) restitue un état rendu par un appel précédent.
        if (!args[0].st) erreur("MATLAB:rng:badState", "rng : structure vide.");
        auto etat = args[0].st->champs.find("State");
        if (etat == args[0].st->champs.end() || etat->second.empty())
            erreur("MATLAB:rng:badState", "The settings structure must have a State field.");
        restaurerGenerateur(it.generateur, etat->second[0]);
        auto germe = args[0].st->champs.find("Seed");
        if (germe != args[0].st->champs.end() && !germe->second.empty() &&
            germe->second[0].nelem() == 1)
            dernierGerme = germe->second[0].re[0];
        if (nargout >= 1) return {avant};
        return {};
    }
    std::size_t suivant = 1;
    if (args[0].estTexte() || args[0].estChaine()) {
        std::string s = args[0].versTexte();
        if (s == "default") {
            it.generateur.initialiser(0);
            dernierGerme = 0;
        } else if (s == "shuffle") {
            std::uint32_t germe = std::random_device{}();
            it.generateur.initialiser(germe);
            dernierGerme = germe;
        } else {
            erreur("MATLAB:rng:badFirstOpt",
                   "First input must be a seed, 'default', 'shuffle', or a settings structure.");
        }
    } else {
        double germe = args[0].scal();
        if (!(germe >= 0) || germe != std::floor(germe) || germe > 4294967295.0)
            erreur("MATLAB:rng:badSeed",
                   "The seed must be a nonnegative integer less than 2^32.");
        it.generateur.initialiser((std::uint32_t)germe);
        dernierGerme = germe;
    }
    if (args.size() > suivant) {
        std::string genre = args[suivant].versTexte();
        if (genre != "twister")
            erreur("MatLibre:rng:Generateur",
                   "MatLibre ne fournit que le générateur 'twister' de MATLAB, non '" + genre +
                       "'.");
    }
    if (nargout >= 1) return {avant};
    return {};
}

// ----------------------------------------------------------- constructions

FONCTION(fnLinspace) {
    INUTILISE
    exigerArguments(args, 2, 3, "linspace");
    double a = argScalaire(args, 0, "linspace");
    double b = argScalaire(args, 1, "linspace");
    int n = args.size() > 2 ? (int)args[2].scal() : 100;
    if (n < 1) return {Valeur::matrice(1, 0)};
    std::vector<double> v((std::size_t)n);
    if (n == 1) {
        v[0] = b;
    } else {
        for (int k = 0; k < n; ++k) v[(std::size_t)k] = a + (b - a) * k / (n - 1);
        // MATLAB garantit les deux bouts exacts. Le calcul par le pas les
        // manquait du dernier bit, et « discretize » rejetait alors le
        // maximum des donnees, hors de la derniere classe.
        v[0] = a;
        v[(std::size_t)n - 1] = b;
    }
    return {Valeur::ligne(v)};
}

FONCTION(fnLogspace) {
    INUTILISE
    exigerArguments(args, 2, 3, "logspace");
    double a = argScalaire(args, 0, "logspace");
    double b = argScalaire(args, 1, "logspace");
    int n = args.size() > 2 ? (int)args[2].scal() : 50;
    std::vector<double> v((std::size_t)std::max(0, n));
    for (int k = 0; k < n; ++k)
        v[(std::size_t)k] = std::pow(10.0, n == 1 ? b : a + (b - a) * k / (n - 1));
    return {Valeur::ligne(v)};
}

FONCTION(fnColon) {
    INUTILISE
    exigerArguments(args, 2, 3, "colon");
    if (args.size() == 2) return {construirePlage(args[0], Valeur::scalaire(1), args[1])};
    return {construirePlage(args[0], args[1], args[2])};
}

FONCTION(fnRepmat) {
    INUTILISE
    exigerArguments(args, 2, 0, "repmat");
    // Les structures et les objets sont admis — MATLAB les repete comme
    // n'importe quel tableau. Les copies d'un objet « handle » designent
    // toutes le meme.
    if (args[0].classe == Classe::Fonction)
        erreur("MATLAB:UndefinedFunction",
               formater("Undefined function '%s' for input arguments of type '%s'.",
                        "repmat", args[0].classeNom().c_str()));
    const Valeur& v = args[0];
    Dims rep = dimsDepuisArguments(args, 1, args.size());
    std::size_t nd = std::max(v.dims.size(), rep.size());
    Dims vd = v.dims, rd(nd, 1);
    vd.resize(nd, 1);
    rep.resize(nd, 1);
    for (std::size_t k = 0; k < nd; ++k) rd[k] = vd[k] * rep[k];
    Valeur r = v;
    const bool poignees = v.classe == Classe::Objet && v.poigneeObjet;
    r.versTableauPoignees();
    r.dims = rd;
    std::size_t n = produitDims(rd);
    switch (v.classe) {
        case Classe::Cellule: r.cellules.assign(n, Valeur::vide()); break;
        case Classe::Chaine: r.chaines.assign(n, std::string()); break;
        case Classe::Structure:
        case Classe::Objet:
            if (poignees) {
                r.cellules.assign(n, Valeur::vide());
                break;
            }
            r.detacherStructure();
            for (auto& kv : r.st->champs) kv.second.assign(n, Valeur::vide());
            break;
        default:
            r.re.assign(n, 0.0);
            if (!v.im.empty()) r.im.assign(n, 0.0);
            break;
    }
    std::vector<std::size_t> pasSrc(nd, 1);
    for (std::size_t k = 1; k < nd; ++k) pasSrc[k] = pasSrc[k - 1] * (std::size_t)vd[k - 1];
    const bool exact = aEntiers64(v);
    std::vector<Int128> exacts(exact ? n : 0);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t reste = k, src = 0;
        for (std::size_t d = 0; d < nd; ++d) {
            std::size_t coord = reste % (std::size_t)std::max(1, rd[d]);
            reste /= (std::size_t)std::max(1, rd[d]);
            src += (coord % (std::size_t)std::max(1, vd[d])) * pasSrc[d];
        }
        if (exact) exacts[k] = entierExact(v, src);
        switch (v.classe) {
            case Classe::Cellule: r.cellules[k] = v.cellules[src]; break;
            case Classe::Chaine: r.chaines[k] = v.chaines[src]; break;
            case Classe::Structure:
            case Classe::Objet:
                if (poignees) {
                    r.cellules[k] = v.poigneeA(src);
                    break;
                }
                for (auto& kv : r.st->champs) {
                    const auto& source = v.st->champs.at(kv.first);
                    kv.second[k] = src < source.size() ? source[src] : Valeur::vide();
                }
                break;
            default:
                r.re[k] = v.re[src];
                if (!r.im.empty()) r.im[k] = v.im[src];
                break;
        }
    }
    if (exact) poserEntiers64(r, exacts);
    r.normaliserDims();
    r.simplifierPoignees();  // « repmat(h, 1, 1) » est h
    return {r};
}

FONCTION(fnCat) {
    INUTILISE
    exigerArguments(args, 1, 0, "cat");
    int dim = (int)argScalaire(args, 0, "cat") - 1;
    std::vector<Valeur> reste(args.begin() + 1, args.end());
    return {concatener(reste, std::max(0, dim))};
}
FONCTION(fnHorzcat) { INUTILISE return {concatener(args, 1)}; }
FONCTION(fnVertcat) { INUTILISE return {concatener(args, 0)}; }

FONCTION(fnReshape) {
    INUTILISE
    exigerArguments(args, 2, 0, "reshape");
    // Un tableau de structures ou d'objets se remet en forme comme un
    // autre : ses elements gardent leur ordre, seules les dimensions
    // changent. Une poignee de fonction n'a pas de tableau.
    if (args[0].classe == Classe::Fonction)
        erreur("MATLAB:UndefinedFunction",
               formater("Undefined function '%s' for input arguments of type '%s'.",
                        "reshape", args[0].classeNom().c_str()));
    for (std::size_t k = 1; k < args.size(); ++k) exigerNumerique(args[k], "reshape");
    Dims d;
    int inconnue = -1;
    if (args.size() == 2) {
        for (std::size_t k = 0; k < args[1].nelem(); ++k) d.push_back((int)args[1].re[k]);
    } else {
        for (std::size_t k = 1; k < args.size(); ++k) {
            if (args[k].estVide()) {
                inconnue = (int)d.size();
                d.push_back(1);
            } else {
                d.push_back((int)args[k].scal());
            }
        }
    }
    if (inconnue >= 0) {
        std::size_t autres = 1;
        for (std::size_t k = 0; k < d.size(); ++k)
            if ((int)k != inconnue) autres *= (std::size_t)d[k];
        d[(std::size_t)inconnue] = autres ? (int)(args[0].nelem() / autres) : 0;
    }
    return {reshaperVers(args[0], d)};
}

// PERMUTE, FLIP, ROT90... ne font que ranger autrement les elements d'un
// tableau. Pour un tableau de structures ou d'objets, on range donc les
// rangs, et c'est l'indexation qui deplace les elements : FAIRE rend, d'un
// tableau de nombres, le tableau range.
template <typename F>
Valeur rangerAutrement(Interpreteur& it, const Valeur& v, F faire) {
    if (aEntiers64(v)) {
        // Un int64 au-delà de 2^53 : les rangs se rangent, les valeurs suivent.
        Valeur rangs = Valeur::matriceDims(v.dims);
        for (std::size_t k = 0; k < rangs.re.size(); ++k) rangs.re[k] = (double)k;
        rangs = faire(rangs);
        return cueillir(v, std::vector<std::size_t>(rangs.re.begin(), rangs.re.end()), rangs.dims);
    }
    if (!v.estStructure()) return faire(v);
    // Une table, une date : la classe range ses elements a sa facon, et
    // l'objet n'est pas le tableau qu'il parait.
    const auto def = v.classe == Classe::Objet ? it.classeDe(v) : nullptr;
    if (def && def->aMethode("subsref"))
        erreur("MATLAB:UndefinedFunction",
               "Undefined function for input arguments of type '" + v.classeNom() + "'.");
    Valeur rangs = Valeur::matriceDims(v.dims);
    for (std::size_t k = 0; k < rangs.re.size(); ++k) rangs.re[k] = (double)(k + 1);
    rangs = faire(rangs);
    const Dims forme = rangs.dims;
    std::vector<Valeur> idx{std::move(rangs)};
    return reshaperVers(it.indexer(v, idx, '('), forme);
}

FONCTION(fnPermute) {
    INUTILISE
    exigerArguments(args, 2, 2, "permute");
    exigerSansFonction(args[0], "permute");
    if (args.size() > 1) exigerNumerique(args[1], "permute");
    exigerPermutation(args[1], args[0], "permute");
    std::vector<int> ordre;
    for (std::size_t k = 0; k < args[1].nelem(); ++k) ordre.push_back((int)args[1].re[k] - 1);
    return {rangerAutrement(it, args[0], [&](const Valeur& v) { return permuterDims(v, ordre); })};
}

FONCTION(fnIpermute) {
    INUTILISE
    exigerArguments(args, 2, 2, "ipermute");
    exigerSansFonction(args[0], "ipermute");
    if (args.size() > 1) exigerNumerique(args[1], "ipermute");
    exigerPermutation(args[1], args[0], "ipermute");
    std::vector<int> ordre((std::size_t)args[1].nelem());
    for (std::size_t k = 0; k < args[1].nelem(); ++k)
        ordre[(std::size_t)((int)args[1].re[k] - 1)] = (int)k;
    return {rangerAutrement(it, args[0], [&](const Valeur& v) { return permuterDims(v, ordre); })};
}

FONCTION(fnSqueeze) {
    INUTILISE
    exigerArguments(args, 1, 1, "squeeze");
    Dims d;
    for (int x : args[0].dims)
        if (x != 1) d.push_back(x);
    while (d.size() < 2) d.push_back(1);
    if (args[0].dims.size() <= 2) return {args[0]};
    return {reshaperVers(args[0], d)};
}

FONCTION(fnCircshift) {
    INUTILISE
    exigerArguments(args, 2, 3, "circshift");
    exigerSansFonction(args[0], "circshift");
    for (std::size_t k = 1; k < args.size(); ++k) exigerNumerique(args[k], "circshift");
    // Un decalage fractionnaire n'a pas de sens : il etait tronque en
    // silence, si bien que circshift(x, 1.5) decalait de un sans le dire.
    for (std::size_t k = 0; k < args[1].nelem(); ++k)
        if (args[1].re[k] != std::floor(args[1].re[k]) || !std::isfinite(args[1].re[k]))
            erreur("MATLAB:circshift:InvalidShiftType",
                   "Shift amount must consist of integers.");
    return {rangerAutrement(it, args[0], [&](const Valeur& v) {
        Dims d = v.dims;
        std::vector<int> decalages(d.size(), 0);
        if (args.size() >= 3) {
            int dim = (int)args[2].scal() - 1;
            if (dim >= 0 && dim < (int)d.size()) decalages[(std::size_t)dim] = (int)args[1].scal();
        } else if (args[1].nelem() == 1) {
            int dim = dimensionParDefaut(v);
            decalages[(std::size_t)dim] = (int)args[1].scal();
        } else {
            for (std::size_t k = 0; k < args[1].nelem() && k < d.size(); ++k)
                decalages[k] = (int)args[1].re[k];
        }
        Valeur r = v;
        std::size_t n = v.nelem();
        std::vector<std::size_t> pas(d.size(), 1);
        for (std::size_t k = 1; k < d.size(); ++k) pas[k] = pas[k - 1] * (std::size_t)d[k - 1];
        for (std::size_t k = 0; k < n; ++k) {
            std::size_t reste = k, src = 0;
            for (std::size_t dd = 0; dd < d.size(); ++dd) {
                long long taille = std::max(1, d[dd]);
                long long coord = (long long)(reste % (std::size_t)taille);
                reste /= (std::size_t)taille;
                long long o = ((coord - decalages[dd]) % taille + taille) % taille;
                src += (std::size_t)o * pas[dd];
            }
            switch (v.classe) {
                case Classe::Cellule: r.cellules[k] = v.cellules[src]; break;
                case Classe::Chaine: r.chaines[k] = v.chaines[src]; break;
                default:
                    r.re[k] = v.re[src];
                    if (!r.im.empty()) r.im[k] = v.im[src];
                    break;
            }
        }
        return r;
    })};
}

Valeur retourner(const Valeur& v, int dimension) {
    Dims d = v.dims;
    while ((int)d.size() <= dimension) d.push_back(1);
    Valeur r = v;
    std::size_t n = v.nelem();
    std::vector<std::size_t> pas(d.size(), 1);
    for (std::size_t k = 1; k < d.size(); ++k) pas[k] = pas[k - 1] * (std::size_t)d[k - 1];
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t reste = k, src = 0;
        for (std::size_t dd = 0; dd < d.size(); ++dd) {
            std::size_t taille = (std::size_t)std::max(1, d[dd]);
            std::size_t coord = reste % taille;
            reste /= taille;
            std::size_t o = ((int)dd == dimension) ? taille - 1 - coord : coord;
            src += o * pas[dd];
        }
        switch (v.classe) {
            case Classe::Cellule: r.cellules[k] = v.cellules[src]; break;
            case Classe::Chaine: r.chaines[k] = v.chaines[src]; break;
            default:
                r.re[k] = v.re[src];
                if (!r.im.empty()) r.im[k] = v.im[src];
                break;
        }
    }
    return r;
}

FONCTION(fnFlip) {
    INUTILISE
    exigerArguments(args, 1, 2, "flip");
    exigerSansFonction(args[0], "flip");
    int dim = args.size() > 1 ? (int)args[1].scal() - 1 : dimensionParDefaut(args[0]);
    return {rangerAutrement(it, args[0], [&](const Valeur& v) { return retourner(v, dim); })};
}
FONCTION(fnFliplr) {
    INUTILISE
    exigerSansFonction(args[0], "fliplr");
    return {rangerAutrement(it, args[0], [](const Valeur& v) { return retourner(v, 1); })};
}
FONCTION(fnFlipud) {
    INUTILISE
    exigerSansFonction(args[0], "flipud");
    return {rangerAutrement(it, args[0], [](const Valeur& v) { return retourner(v, 0); })};
}

FONCTION(fnRot90) {
    INUTILISE
    exigerArguments(args, 1, 2, "rot90");
    exigerSansFonction(args[0], "rot90");
    int k = args.size() > 1 ? ((int)args[1].scal() % 4 + 4) % 4 : 1;
    return {rangerAutrement(it, args[0], [k](Valeur v) {
        for (int i = 0; i < k; ++i) v = retourner(transposer(v, false), 0);
        return v;
    })};
}

FONCTION(fnTranspose) {
    INUTILISE
    exigerArguments(args, 1, 1, "transpose");
    exigerSansFonction(args[0], "transpose");
    return {transposer(args[0], false)};
}
FONCTION(fnCtranspose) {
    INUTILISE
    exigerSansFonction(args[0], "ctranspose");
    return {transposer(args[0], true)};
}

FONCTION(fnMeshgrid) {
    INUTILISE
    exigerArguments(args, 1, 3, "meshgrid");
    for (std::size_t k = 0; k < args.size(); ++k) exigerNumerique(args[k], "meshgrid");
    Valeur x = args[0];
    Valeur y = args.size() > 1 ? args[1] : args[0];
    int nx = (int)x.nelem(), ny = (int)y.nelem();
    Valeur X = Valeur::matrice(ny, nx), Y = Valeur::matrice(ny, nx);
    for (int j = 0; j < nx; ++j)
        for (int i = 0; i < ny; ++i) {
            X.re[(std::size_t)i + (std::size_t)j * ny] = x.re[(std::size_t)j];
            Y.re[(std::size_t)i + (std::size_t)j * ny] = y.re[(std::size_t)i];
        }
    // « [X,Y,Z] = meshgrid(x) » : le meme vecteur sert aux trois axes,
    // comme dans MATLAB. Il fallait auparavant l'ecrire trois fois.
    if (nargout > 2) {
        const Valeur& z = args.size() > 2 ? args[2] : args[0];
        int nz = (int)z.nelem();
        Dims d{ny, nx, nz};
        Valeur X3 = Valeur::matriceDims(d), Y3 = Valeur::matriceDims(d), Z3 =
            Valeur::matriceDims(d);
        for (int k = 0; k < nz; ++k)
            for (int j = 0; j < nx; ++j)
                for (int i = 0; i < ny; ++i) {
                    std::size_t p = (std::size_t)i + (std::size_t)j * ny +
                                    (std::size_t)k * ny * nx;
                    X3.re[p] = x.re[(std::size_t)j];
                    Y3.re[p] = y.re[(std::size_t)i];
                    Z3.re[p] = z.re[(std::size_t)k];
                }
        return {X3, Y3, Z3};
    }
    if (nargout <= 1) return {X};
    return {X, Y};
}

FONCTION(fnNdgrid) {
    INUTILISE
    exigerArguments(args, 1, 0, "ndgrid");
    for (std::size_t k = 0; k < args.size(); ++k) exigerNumerique(args[k], "ndgrid");
    // « [X,Y,Z] = ndgrid(x) » repete le meme vecteur autant de fois qu'on
    // demande de sorties ; MatLibre s'arretait a deux dimensions.
    std::vector<Valeur> vecteurs(args.begin(), args.end());
    std::size_t combien = std::max<std::size_t>(vecteurs.size(),
                                                (std::size_t)std::max(nargout, 1));
    if (vecteurs.size() == 1)
        while (vecteurs.size() < combien) vecteurs.push_back(vecteurs[0]);
    combien = vecteurs.size();
    Dims d;
    for (const auto& v : vecteurs) d.push_back((int)v.nelem());
    while (d.size() < 2) d.push_back(1);
    std::size_t total = produitDims(d);
    std::vector<Valeur> sorties;
    for (std::size_t axe = 0; axe < combien; ++axe) {
        Valeur G = Valeur::matriceDims(d);
        std::size_t interne = 1;
        for (std::size_t k = 0; k < axe; ++k) interne *= (std::size_t)d[k];
        std::size_t taille = (std::size_t)d[axe];
        for (std::size_t p = 0; p < total; ++p) {
            std::size_t coordonnee = (p / interne) % taille;
            G.re[p] = vecteurs[axe].re[coordonnee];
        }
        sorties.push_back(G);
    }
    if (nargout <= 1) return {sorties[0]};
    sorties.resize(std::max<std::size_t>(1, (std::size_t)nargout));
    return sorties;
}

FONCTION(fnSub2ind) {
    INUTILISE
    exigerArguments(args, 2, 0, "sub2ind");
    for (std::size_t k = 0; k < args.size(); ++k) exigerNumerique(args[k], "sub2ind");
    Dims d;
    for (std::size_t k = 0; k < args[0].nelem(); ++k) d.push_back((int)args[0].re[k]);
    std::size_t n = args[1].nelem();
    Valeur r = args[1];
    r.classe = Classe::Double;
    for (std::size_t e = 0; e < n; ++e) {
        std::size_t idx = 0, pas = 1;
        for (std::size_t k = 1; k < args.size(); ++k) {
            std::size_t coord = (std::size_t)args[k].re[e] - 1;
            idx += coord * pas;
            pas *= (std::size_t)(k - 1 < d.size() ? d[k - 1] : 1);
        }
        r.re[e] = (double)(idx + 1);
    }
    return {r};
}

FONCTION(fnInd2sub) {
    INUTILISE
    exigerArguments(args, 2, 2, "ind2sub");
    exigerNumerique(args[0], "ind2sub");
    exigerNumerique(args[1], "ind2sub");
    Dims d;
    for (std::size_t k = 0; k < args[0].nelem(); ++k) d.push_back((int)args[0].re[k]);
    int sorties = std::max(1, nargout);
    std::vector<Valeur> res;
    for (int k = 0; k < sorties; ++k) res.push_back(args[1]);
    for (std::size_t e = 0; e < args[1].nelem(); ++e) {
        std::size_t reste = (std::size_t)args[1].re[e] - 1;
        for (int k = 0; k < sorties; ++k) {
            std::size_t taille = (std::size_t)((std::size_t)k < d.size() ? d[(std::size_t)k] : 1);
            if (k == sorties - 1) {
                res[(std::size_t)k].re[e] = (double)(reste + 1);
            } else {
                res[(std::size_t)k].re[e] = (double)(reste % taille + 1);
                reste /= taille;
            }
        }
    }
    for (auto& v : res) v.classe = Classe::Double;
    return res;
}

// ------------------------------------------------------------- classes

// « substruct('()', {2}, '.', 'champ') » : la structure d'acces que
// recoivent subsref et subsasgn, ecrite a la main.
FONCTION(fnSubstruct) {
    INUTILISE
    if (args.size() % 2 != 0)
        erreur("MATLAB:substruct:invalidNumInputs",
               "SUBSTRUCT takes pairs of a type and its subscripts.");
    std::size_t n = args.size() / 2;
    Valeur s = Valeur::structureVide();
    s.dims = {1, (int)n};
    s.st = std::make_shared<ChampsStructure>();
    s.st->ordre = {"type", "subs"};
    s.st->champs["type"] = std::vector<Valeur>(n, Valeur::vide());
    s.st->champs["subs"] = std::vector<Valeur>(n, Valeur::vide());
    for (std::size_t k = 0; k < n; ++k) {
        std::string genre = args[2 * k].versTexte();
        if (genre != "()" && genre != "{}" && genre != ".")
            erreur("MATLAB:substruct:badSubscriptType",
                   "The subscript type must be '()', '{}' or '.'.");
        s.st->champs["type"][k] = Valeur::texte(genre);
        s.st->champs["subs"][k] = args[2 * k + 1];
    }
    return {s};
}

// « subsref(v, s) » : l'indexation ecrite comme une donnee.
//
// s est un tableau 1xN de structures « type » et « subs », celui que
// fabrique SUBSTRUCT : type vaut '.', '()' ou '{}', subs le nom du champ
// ou la cellule des indices. C'est ce que recoit la methode « subsref »
// d'une classe, et ce dont elle a besoin pour poursuivre la chaine
// qu'elle n'a pas traitee elle-meme.
//
// L'indexation faite ici est celle par defaut : appeler subsref sur un
// objet ne rappelle pas la methode de sa classe, ce qui bouclerait. C'est
// le comportement de « builtin('subsref', …) » de MATLAB.
FONCTION(fnSubsref) {
    exigerArguments(args, 2, 2, "subsref");
    Valeur courant = args[0];
    const Valeur& chaine = args[1];
    std::size_t n = chaine.nelem();
    if (!chaine.estStructure() || !chaine.aChamp("type") || !chaine.aChamp("subs"))
        erreur("MATLAB:subsref:invalidSubscript",
               "The second argument to subsref must be a substruct with fields "
               "'type' and 'subs'.");
    for (std::size_t k = 0; k < n; ++k) {
        if (k > 0 && courant.classe == Classe::Objet && courant.nelem() == 1) {
            // Un autre objet, trouve en chemin, dont la classe definit
            // subsref : c'est elle qui lit la suite. Dans
            // « ds.getElement(1).Values.Data », la timetable ne porte pas de
            // propriete Data, sa methode la trouve parmi ses variables.
            const auto def = it.classeDe(courant);
            if (def && def->aMethode("subsref") && !it.dansMethodeDe(courant.nomObjet)) {
                Valeur rangs = Valeur::matriceDims({1, (int)(n - k)});
                for (std::size_t r = k; r < n; ++r) rangs.re[r - k] = (double)(r + 1);
                std::vector<Valeur> idx{std::move(rangs)};
                const Valeur suite = it.indexer(chaine, idx, '(');
                return it.appelerMethode(courant, "subsref", {suite}, nargout);
            }
        }
        std::string genre = chaine.champ("type", k).versTexte();
        const Valeur& subs = chaine.champ("subs", k);
        if (genre == ".") {
            std::string nom = subs.versTexte();
            if (courant.classe == Classe::Objet) {
                courant = it.lireProprieteObjet(courant, nom);
            } else if (courant.estStructure() && k + 1 == n && nargout > 1 &&
                       courant.nelem() > 1) {
                // « [a, b, c] = subsref(s, substruct('.', 'f')) » sur un
                // tableau de structures : la liste des champs, un par
                // élément, comme « s.f ».
                if (!courant.aChamp(nom))
                    erreur("MATLAB:nonExistentField",
                           "Reference to non-existent field '" + nom + "'.");
                std::vector<Valeur> liste;
                for (std::size_t e = 0; e < courant.nelem(); ++e)
                    liste.push_back(courant.champ(nom, e));
                return liste;
            } else if (courant.estStructure()) {
                courant = courant.champ(nom);
            } else {
                erreur("MATLAB:nonStrucReference",
                       "Dot indexing is not supported for variables of this type.");
            }
            continue;
        }
        std::vector<Valeur> idx;
        if (subs.classe == Classe::Cellule) idx = subs.cellules;
        else idx.push_back(subs);
        char lettre = genre == "{}" ? '{' : '(';
        if (k + 1 == n && nargout > 1) {
            auto liste = it.indexerListeParDefaut(courant, idx, lettre);
            if ((int)liste.size() >= nargout) return liste;
        }
        courant = it.indexerParDefaut(courant, idx, lettre);
    }
    return {courant};
}

// « subsasgn(v, s, x) » : l'affectation indexee ecrite comme une donnee.
// C'est le pendant de SUBSREF, et ce dont a besoin la methode subsasgn
// d'une classe pour poursuivre la chaine qu'elle n'a pas traitee.
//
// Comme pour subsref, l'affectation faite ici est celle par defaut :
// elle ne rappelle pas la methode de la classe, ce qui bouclerait.
Valeur affecterChaine(Interpreteur& it, Valeur base, const Valeur& chaine, std::size_t k,
                      const Valeur& v) {
    std::size_t n = chaine.nelem();
    if (k >= n) return v;
    std::string genre = chaine.champ("type", k).versTexte();
    const Valeur& subs = chaine.champ("subs", k);
    if (genre == ".") {
        std::string nom = subs.versTexte();
        if (base.classe == Classe::Objet) {
            Valeur sous = k + 1 < n ? it.lireProprieteObjet(base, nom) : Valeur();
            return it.ecrireProprieteObjet(base, nom, affecterChaine(it, sous, chaine, k + 1, v));
        }
        if (!base.estStructure()) {
            if (base.nelem() != 0)
                erreur("MATLAB:index:expected_one_output_from_expression",
                       "Dot indexing is not supported for variables of this type.");
            base = Valeur::structureVide();
        }
        Valeur sous = base.aChamp(nom) ? base.champ(nom) : Valeur();
        base.poserChamp(nom, affecterChaine(it, sous, chaine, k + 1, v));
        return base;
    }
    std::vector<Valeur> idx;
    if (subs.classe == Classe::Cellule) idx = subs.cellules;
    else idx.push_back(subs);
    char lettre = genre == "{}" ? '{' : '(';
    Valeur nouvelle = v;
    if (k + 1 < n) {
        Valeur sous = it.indexerParDefaut(base, idx, lettre);
        nouvelle = affecterChaine(it, sous, chaine, k + 1, v);
    }
    return it.ecrireIndex(base, idx, nouvelle, lettre);
}

FONCTION(fnSubsasgn) {
    INUTILISE
    exigerArguments(args, 3, 3, "subsasgn");
    const Valeur& chaine = args[1];
    if (!chaine.estStructure() || !chaine.aChamp("type") || !chaine.aChamp("subs"))
        erreur("MATLAB:subsasgn:invalidSubscript",
               "The second argument to subsasgn must be a substruct with fields "
               "'type' and 'subs'.");
    return {affecterChaine(it, args[0], chaine, 0, args[2])};
}

FONCTION(fnClass) {
    INUTILISE
    exigerArguments(args, 1, 1, "class");
    // L'élément d'un tableau de poignées mêlées a sa propre classe.
    if (args[0].nelem() == 1 && estPoigneeGraphique(args[0]))
        return {Valeur::texte(classeElementGraphique(args[0], 0))};
    return {Valeur::texte(args[0].classeNom())};
}

FONCTION(fnIsa) {
    INUTILISE
    exigerArguments(args, 2, 2, "isa");
    std::string cible = args[1].versTexte();
    std::string reelle = args[0].classeNom();
    if (cible == reelle) return {Valeur::booleen(true)};
    // L'élément d'un tableau de poignées mêlées est de sa propre classe.
    if (args[0].nelem() == 1 && estPoigneeGraphique(args[0]) &&
        cible == classeElementGraphique(args[0], 0))
        return {Valeur::booleen(true)};
    // Un objet est aussi de la classe de chacun de ses ancetres : c'est
    // tout le propos de l'heritage, et « isa » est la ou on le lit.
    if (args[0].classe == Classe::Objet) {
        auto def = it.classeDefinie(reelle);
        if (def)
            for (const auto& ancetre : def->ancetres)
                if (ancetre == cible) return {Valeur::booleen(true)};
        // Un objet graphique et une containers.Map, partagés par référence,
        // n'ont pas de classdef où lire « handle ».
        if (cible == "handle" && (it.estCarte(args[0]) || estPoigneeGraphique(args[0])))
            return {Valeur::booleen(true)};
    }
    if (cible == "numeric") return {Valeur::booleen(args[0].estNumerique())};
    if (cible == "float")
        return {Valeur::booleen(args[0].classe == Classe::Double ||
                                args[0].classe == Classe::Simple)};
    if (cible == "integer") return {Valeur::booleen(classeEntiere(args[0].classe))};
    return {Valeur::booleen(false)};
}

// Les classes dont une classe descend, la plus proche d'abord. MATLAB
// rend les ancetres transitifs, pas seulement les parents immediats.
FONCTION(fnSuperclasses) {
    INUTILISE
    exigerArguments(args, 1, 1, "superclasses");
    std::string nom = args[0].classe == Classe::Caractere || args[0].classe == Classe::Chaine
                          ? args[0].versTexte()
                          : args[0].classeNom();
    auto def = it.classeDefinie(nom);
    Valeur r = Valeur::celluleDims({0, 1});
    if (!def) return {r};
    std::vector<std::string> vus;
    for (const auto& ancetre : def->ancetres) {
        bool deja = false;
        for (const auto& q : vus) deja = deja || q == ancetre;
        if (!deja) vus.push_back(ancetre);
    }
    r = Valeur::celluleDims({static_cast<int>(vus.size()), 1});
    for (std::size_t k = 0; k < vus.size(); ++k) r.cellules[k] = Valeur::texte(vus[k]);
    return {r};
}

Valeur convertirVers(const Valeur& v, Classe c) {
    if (c == Classe::Cellule) {
        if (v.classe == Classe::Cellule) return v;
        Valeur r = Valeur::celluleDims(v.dims);
        for (std::size_t k = 0; k < v.nelem(); ++k) r.cellules[k] = extraireElement(v, k);
        return r;
    }
    if (c == Classe::Chaine) {
        return enChaines(v);
    }
    if (c == Classe::Caractere && v.classe == Classe::Chaine) {
        for (const auto& t : v.chaines)
            if (chaineManquante(t))
                erreur("MATLAB:string:CannotConvertMissingElementToChar",
                       "Conversion from <missing> to character vector is not supported.");
        // char("2D") rend le texte, pas le code numerique : c'est une
        // conversion de representation, pas de valeur. Un tableau de
        // chaines devient une matrice de caracteres completee par des
        // blancs, comme dans MATLAB.
        if (v.nelem() == 1) return Valeur::texte(v.chaines.empty() ? "" : v.chaines[0]);
        return matriceTexte(v.chaines);
    }
    Valeur base = v;
    if (v.classe == Classe::Chaine) {
        // "3.5" devient 3.5 ; un texte qui n'est pas un nombre, NaN.
        base = nombresDeTextes(v.chaines, v.dims);
    }
    // Une structure, un objet ou une poignee ne portent aucun nombre :
    // les convertir donnait une valeur numerique sans donnees, dont la
    // premiere lecture sortait du tableau. MATLAB refuse, en nommant les
    // deux classes.
    // Une figure se convertit en son numéro (« double(gcf) »).
    if (v.classe == Classe::Objet && v.nomObjet == "matlab.ui.Figure" &&
        classeNumerique(c))
        return appliquerClasse(versDouble(v), c);
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Objet || v.classe == Classe::Fonction) {
        Valeur cible;
        cible.classe = c;
        erreur("MATLAB:invalidConversion",
               formater("Conversion to %s from %s is not possible.",
                        cible.classeNom().c_str(), v.classeNom().c_str()));
    }
    // « Complex values and NaNs cannot be converted to logical values and
    // result in a conversion error » (page de logical).
    if (c == Classe::Logique && base.classe != Classe::Logique && !base.estCreux()) {
        if (!base.im.empty())
            erreur("MATLAB:nologicalcomplex", "Complex values cannot be converted to logicals.");
        for (double x : base.re)
            if (std::isnan(x))
                erreur("MATLAB:nologicalnan", "NaN values cannot be converted to logicals.");
    }
    return appliquerClasse(base, c);
}

// La largeur en octets d'une classe, telle que « typecast » la voit.
std::size_t octetsDe(Classe c) {
    switch (c) {
        case Classe::Logique: case Classe::Int8: case Classe::UInt8: return 1;
        case Classe::Caractere: case Classe::Int16: case Classe::UInt16: return 2;
        case Classe::Simple: case Classe::Int32: case Classe::UInt32: return 4;
        default: return 8;
    }
}

// Ecrit un element dans sa representation binaire, et le relit dans une
// autre classe : c'est tout ce que fait « typecast ». Les octets ne sont
// pas convertis, ils sont relus autrement.
template <class T>
static void ecrireOctets(T v, unsigned char* p) {
    std::memcpy(p, &v, sizeof(T));
}

template <class T>
static T lireOctets(const unsigned char* p) {
    T v;
    std::memcpy(&v, p, sizeof(T));
    return v;
}

static void versOctets(double x, Classe c, unsigned char* p) {
    switch (c) {
        case Classe::Logique: case Classe::UInt8: ecrireOctets((std::uint8_t)x, p); break;
        case Classe::Int8: ecrireOctets((std::int8_t)x, p); break;
        case Classe::Caractere: case Classe::UInt16: ecrireOctets((std::uint16_t)x, p); break;
        case Classe::Int16: ecrireOctets((std::int16_t)x, p); break;
        case Classe::UInt32: ecrireOctets((std::uint32_t)x, p); break;
        case Classe::Int32: ecrireOctets((std::int32_t)x, p); break;
        case Classe::Simple: ecrireOctets((float)x, p); break;
        default: ecrireOctets(x, p); break;
    }
}

static double depuisOctets(const unsigned char* p, Classe c) {
    switch (c) {
        case Classe::Logique: case Classe::UInt8: return lireOctets<std::uint8_t>(p);
        case Classe::Int8: return lireOctets<std::int8_t>(p);
        case Classe::Caractere: case Classe::UInt16: return lireOctets<std::uint16_t>(p);
        case Classe::Int16: return lireOctets<std::int16_t>(p);
        case Classe::UInt32: return lireOctets<std::uint32_t>(p);
        case Classe::Int32: return lireOctets<std::int32_t>(p);
        case Classe::Simple: return lireOctets<float>(p);
        default: return lireOctets<double>(p);
    }
}

FONCTION(fnTypecast) {
    INUTILISE
    exigerArguments(args, 2, 2, "typecast");
    exigerNumerique(args[0], "typecast");
    const Valeur& v = args[0];
    if (v.estComplexe())
        erreur("MATLAB:typecast:complexInput", "TYPECAST does not support complex values.");
    bool trouve = false;
    Classe cible = classeDepuisNom(args[1].versTexte(), &trouve);
    if (!trouve || cible == Classe::Cellule || cible == Classe::Structure)
        erreur("MATLAB:typecast:invalidOutputClass",
               "The output class of TYPECAST must be a numeric or logical class.");
    std::size_t largeurEntree = octetsDe(v.classe);
    std::size_t largeurSortie = octetsDe(cible);
    std::size_t total = v.nelem() * largeurEntree;
    if (total % largeurSortie != 0)
        erreur("MATLAB:typecast:notEnoughInputElements",
               formater("The number of bytes of the input (%zu) is not a multiple of the "
                        "size of the output class (%zu).", total, largeurSortie));
    std::vector<unsigned char> octets(total);
    // Un int64 ou un uint64 donne ses 64 bits exacts, en complément à deux :
    // son double n'en tient que 53, et le convertir au-delà de 2^63 serait
    // un comportement indéfini.
    const bool entree64 = classe64(v.classe);
    for (std::size_t k = 0; k < v.nelem(); ++k) {
        unsigned char* p = octets.data() + k * largeurEntree;
        if (entree64) ecrireOctets((std::uint64_t)entierExact(v, k), p);
        else versOctets(v.re[k], v.classe, p);
    }
    std::size_t n = total / largeurSortie;
    // MATLAB rend une colonne quand l'entree en est une, une ligne sinon.
    // Un scalaire n'est pas une colonne a ce titre : « typecast(uint32(1),
    // 'uint8') » rend 1x4.
    bool colonne = v.dims.size() == 2 && v.dims[1] == 1 && v.dims[0] > 1;
    const Dims forme = colonne ? Dims{(int)n, 1} : Dims{1, (int)n};
    if (classe64(cible)) {
        std::vector<Int128> valeurs(n);
        for (std::size_t k = 0; k < n; ++k) {
            const unsigned char* p = octets.data() + k * largeurSortie;
            valeurs[k] = cible == Classe::UInt64 ? (Int128)lireOctets<std::uint64_t>(p)
                                                 : (Int128)lireOctets<std::int64_t>(p);
        }
        return {valeurEntiers64(cible, forme, valeurs)};
    }
    Valeur r = Valeur::matriceDims(forme);
    for (std::size_t k = 0; k < n; ++k)
        r.re[k] = depuisOctets(octets.data() + k * largeurSortie, cible);
    r.classe = cible;
    return {r};
}

FONCTION(fnCast) {
    INUTILISE
    exigerArguments(args, 2, 3, "cast");
    // MATLAB : « cast(X,'like',p) » convertit X dans la classe de p. C'est
    // la forme qu'on ecrit dans du code destine a la generation, ou la
    // classe cible n'est connue qu'a travers un prototype.
    std::string mode = args[1].versTexte();
    for (auto& c : mode) c = (char)std::tolower((unsigned char)c);
    if (mode == "like") {
        if (args.size() < 3)
            erreur("MATLAB:minrhs", "Not enough input arguments.");
        return {convertirVers(args[0], args[2].classe)};
    }
    bool trouve;
    Classe c = classeDepuisNom(args[1].versTexte(), &trouve);
    if (!trouve) erreur("MATLAB:cast:invalidClass", "Invalid class name.");
    return {convertirVers(args[0], c)};
}

// Les lignes de texte que porte une valeur : une par ligne d'un tableau de
// caracteres, une par element d'une cellule ou d'un tableau de strings.
static void lignesTexte(const Valeur& v, std::vector<std::string>& sortie) {
    if (v.classe == Classe::Cellule) {
        for (const auto& c : v.cellules) lignesTexte(c, sortie);
        return;
    }
    if (v.classe == Classe::Chaine) {
        for (const auto& s : v.chaines) {
            if (chaineManquante(s))
                erreur("MATLAB:string:CannotConvertMissingElementToChar",
                       "Conversion from <missing> to character vector is not supported.");
            sortie.push_back(s);
        }
        return;
    }
    if (v.classe == Classe::Caractere && v.nlignes() > 1) {
        for (auto& s : lignesDeTexte(v)) sortie.push_back(std::move(s));
        return;
    }
    // Des nombres : ce sont les codes des caracteres.
    sortie.push_back(convertirVers(v, Classe::Caractere).versTexte());
}

// MATLAB : « char(S1,S2,...) » et « char(C) » empilent les textes en
// lignes, completees d'espaces jusqu'a la plus longue. Avec un seul
// argument qui n'est ni cellule ni string, c'est la conversion ordinaire.
FONCTION(fnChar) {
    INUTILISE
    if (args.empty()) return {Valeur::videClasse(Classe::Caractere)};
    if (args.size() == 1 && args[0].classe != Classe::Cellule &&
        args[0].classe != Classe::Chaine)
        return {convertirVers(args[0], Classe::Caractere)};
    std::vector<std::string> lignes;
    for (const auto& a : args) lignesTexte(a, lignes);
    if (lignes.empty()) return {Valeur::texte("")};
    std::size_t largeur = 0;
    for (const auto& l : lignes) largeur = std::max(largeur, l.size());
    // Des lignes toutes vides : char("") est un tableau de caractères vide,
    // non un double vide qu'aurait laissé la concaténation.
    if (largeur == 0) {
        if (lignes.size() == 1) return {Valeur::videClasse(Classe::Caractere)};
        Valeur v = Valeur::matrice((int)lignes.size(), 0);
        v.classe = Classe::Caractere;
        return {v};
    }
    return {matriceTexte(lignes)};
}

template <Classe C>
FONCTION(fnConversion) {
    INUTILISE
    if (args.empty()) return {Valeur::videClasse(C)};
    return {convertirVers(args[0], C)};
}

FONCTION(fnComplexe) {
    INUTILISE
    exigerArguments(args, 1, 2, "complex");
    Valeur a = args[0];
    Valeur b = args.size() > 1 ? args[1] : Valeur::scalaire(0);
    Valeur r = diffuserComplexe(a, b, [](double ar, double, double br, double, double& rr,
                                         double& ri) {
        rr = ar;
        ri = br;
    });
    // complex() force le stockage complexe : contrairement à une addition,
    // MATLAB ne laisse pas tomber une partie imaginaire nulle. C'est ce qui
    // fait que isreal(complex(0,0)) est faux, et c'est ainsi qu'on déclare
    // une variable complexe avant une boucle pour la génération de code.
    if (r.im.empty() && !r.re.empty()) r.im.assign(r.re.size(), 0.0);
    if (a.classe == Classe::Simple && (args.size() < 2 || b.classe == Classe::Simple))
        r.classe = Classe::Simple;
    return {r};
}

FONCTION(fnIsnumeric) { INUTILISE return {Valeur::booleen(args[0].estNumerique())}; }
FONCTION(fnIschar) { INUTILISE return {Valeur::booleen(args[0].classe == Classe::Caractere)}; }
FONCTION(fnIsstring) { INUTILISE return {Valeur::booleen(args[0].classe == Classe::Chaine)}; }
FONCTION(fnIslogical) { INUTILISE return {Valeur::booleen(args[0].classe == Classe::Logique)}; }
FONCTION(fnIscell) { INUTILISE return {Valeur::booleen(args[0].classe == Classe::Cellule)}; }
FONCTION(fnIsstruct) {
    INUTILISE
    return {Valeur::booleen(args[0].classe == Classe::Structure)};
}
FONCTION(fnIsreal) {
    INUTILISE
    const Valeur& v = args[0];
    return {Valeur::booleen(v.estCreux() ? v.creux->imaginaire.empty() : v.estReel())};
}
FONCTION(fnIsfloat) {
    INUTILISE
    return {Valeur::booleen(args[0].classe == Classe::Double ||
                            args[0].classe == Classe::Simple)};
}
FONCTION(fnIsinteger) { INUTILISE return {Valeur::booleen(classeEntiere(args[0].classe))}; }
FONCTION(fnIsobject) { INUTILISE return {Valeur::booleen(args[0].classe == Classe::Objet)}; }
FONCTION(fnIsFonction) {
    INUTILISE
    return {Valeur::booleen(args[0].classe == Classe::Fonction)};
}

// Les mêmes nombres aux mêmes places ; un zéro rangé ne compte pas.
static bool creusesEgales(const DonneesCreuses& a, const DonneesCreuses& b, bool nanEgaux) {
    auto lire = [](const DonneesCreuses& c, std::size_t colonne) {
        std::map<int, std::pair<double, double>> l;
        for (int k = c.debutColonne[colonne]; k < c.debutColonne[colonne + 1]; ++k) {
            const std::size_t i = (std::size_t)k;
            const double im = c.imaginaire.empty() ? 0.0 : c.imaginaire[i];
            if (c.valeur[i] != 0 || im != 0) l[c.ligne[i]] = {c.valeur[i], im};
        }
        return l;
    };
    auto pareils = [nanEgaux](double x, double y) {
        return x == y || (nanEgaux && std::isnan(x) && std::isnan(y));
    };
    for (std::size_t j = 0; j + 1 < a.debutColonne.size(); ++j) {
        const auto x = lire(a, j), y = lire(b, j);
        if (x.size() != y.size()) return false;
        for (auto i = x.begin(), k = y.begin(); i != x.end(); ++i, ++k)
            if (i->first != k->first || !pareils(i->second.first, k->second.first) ||
                !pareils(i->second.second, k->second.second))
                return false;
    }
    return true;
}

// « MATLAB considers function handles that you construct from the same named
// function to be equal » (page « Compare Function Handles »). Deux fonctions
// anonymes ne sont égales que si l'une est la copie de l'autre, deux
// poignées d'une imbriquée que si le même appel les a faites.
static bool memeFonction(const Fonction& a, const Fonction& b) {
    if (&a == &b) return true;
    if (a.genre != b.genre || a.genre == Fonction::Anonyme || a.nom != b.nom) return false;
    if (a.genre == Fonction::Native) return a.native == b.native;
    if (!a.utilisateur || !b.utilisateur) return false;
    if (a.utilisateur->imbriquee || b.utilisateur->imbriquee)
        return a.utilisateur == b.utilisateur && a.porteeEnglobante == b.porteeEnglobante;
    // Par le fichier : la fonction relue après une modification est la même.
    return a.utilisateur->fichier == b.utilisateur->fichier;
}

bool egales(const Valeur& a, const Valeur& b, bool nanEgaux) {
    if (a.classe == Classe::Cellule || b.classe == Classe::Cellule) {
        if (a.classe != b.classe) return false;
        if (!memeDims(a.dims, b.dims)) return false;
        for (std::size_t k = 0; k < a.cellules.size(); ++k)
            if (!egales(a.cellules[k], b.cellules[k], nanEgaux)) return false;
        return true;
    }
    // Deux poignées graphiques : ce qu'elles désignent, élément par élément.
    if (estPoigneeGraphique(a) && estPoigneeGraphique(b)) {
        if (!memeDims(a.dims, b.dims)) return false;
        for (std::size_t k = 0; k < a.nelem(); ++k)
            if (!memePoigneeGraphique(a, k, b, k)) return false;
        return true;
    }
    if (a.estStructure() || b.estStructure()) {
        if (!a.estStructure() || !b.estStructure()) return false;
        if (a.nelem() != b.nelem()) return false;
        if (a.tableauPoignees() || b.tableauPoignees()) {
            for (std::size_t k = 0; k < a.nelem(); ++k)
                if (!egales(extraireElement(a, k), extraireElement(b, k), nanEgaux)) return false;
            return true;
        }
        // Le même objet « handle » ; et deux objets qui se citent l'un
        // l'autre ne se comparent pas sans fin.
        if (a.poigneeObjet && b.poigneeObjet && a.st == b.st) return true;
        static thread_local std::set<std::pair<const void*, const void*>> enCours;
        struct Garde {
            std::pair<const void*, const void*> cle;
            bool pose = false;
            ~Garde() { if (pose) enCours.erase(cle); }
        } garde;
        if (a.poigneeObjet && b.poigneeObjet) {
            garde.cle = {a.st.get(), b.st.get()};
            garde.pose = enCours.insert(garde.cle).second;
            if (!garde.pose) return true;
        }
        auto ca = a.champs(), cb = b.champs();
        std::sort(ca.begin(), ca.end());
        std::sort(cb.begin(), cb.end());
        if (ca != cb) return false;
        for (std::size_t i = 0; i < a.nelem(); ++i)
            for (const auto& nom : ca)
                if (!egales(a.champ(nom, i), b.champ(nom, i), nanEgaux)) return false;
        return true;
    }
    if ((a.estTexte() || a.estChaine()) && (b.estTexte() || b.estChaine())) {
        if (a.classe == b.classe && a.classe == Classe::Chaine) {
            if (!memeDims(a.dims, b.dims)) return false;
            for (std::size_t k = 0; k < a.chaines.size(); ++k) {
                // isequal les tient pour différentes, isequaln pour égales.
                if (!nanEgaux && chaineManquante(a.chaines[k])) return false;
                if (a.chaines[k] != b.chaines[k]) return false;
            }
            return true;
        }
        return a.versTexte() == b.versTexte();
    }
    if (a.classe == Classe::Fonction || b.classe == Classe::Fonction)
        return a.fn && b.fn && memeFonction(*a.fn, *b.fn);
    // Des tailles différentes ne sont jamais égales, scalaire compris :
    // isequal(ones(2), 1) et isequal([], 16) sont faux dans MATLAB. Ils
    // rendaient vrai, le scalaire étant comparé à chaque élément.
    if (!memeDims(a.dims, b.dims)) return false;
    // Des matrices creuses, qui ne rangent rien dans « re » : deux creuses
    // différentes passaient pour égales, une creuse et la pleine qu'elle
    // vaut pour différentes. Deux creuses se comparent sans les remplir.
    if (a.estCreux() && b.estCreux()) return creusesEgales(*a.creux, *b.creux, nanEgaux);
    if (a.estCreux()) return egales(denseDepuisCreux(a), b, nanEgaux);
    if (b.estCreux()) return egales(a, denseDepuisCreux(b), nanEgaux);
    // int64 et uint64 : la valeur exacte, non le double qui l'approche —
    // isequal(intmax('int64'), intmax('int64') - 1) est faux.
    if ((classe64(a.classe) || classe64(b.classe)) && a.im.empty() && b.im.empty()) {
        for (std::size_t k = 0; k < a.nelem(); ++k) {
            const bool ea = classeEntiere(a.classe), eb = classeEntiere(b.classe);
            const double x = a.re.empty() ? 0 : a.re[k], y = b.re.empty() ? 0 : b.re[k];
            if ((!ea && !(std::isfinite(x) && x == std::floor(x) && std::fabs(x) < 8.5e37)) ||
                (!eb && !(std::isfinite(y) && y == std::floor(y) && std::fabs(y) < 8.5e37))) {
                if (x != y) return false;   // un double non entier, NaN, Inf
                continue;
            }
            const Int128 u = ea ? entierExact(a, k) : (Int128)x;
            const Int128 w = eb ? entierExact(b, k) : (Int128)y;
            if (u != w) return false;
        }
        return true;
    }
    for (std::size_t k = 0; k < a.nelem(); ++k) {
        double x = a.re.empty() ? 0 : a.re[k], y = b.re.empty() ? 0 : b.re[k];
        if (nanEgaux && std::isnan(x) && std::isnan(y)) continue;
        if (x != y) return false;
        double xi = a.im.empty() ? 0 : a.im[k], yi = b.im.empty() ? 0 : b.im[k];
        if (nanEgaux && std::isnan(xi) && std::isnan(yi)) continue;
        if (xi != yi) return false;
    }
    return true;
}

FONCTION(fnIsequal) {
    INUTILISE
    exigerArguments(args, 2, 0, "isequal");
    for (std::size_t k = 1; k < args.size(); ++k)
        if (!egales(args[0], args[k], false)) return {Valeur::booleen(false)};
    return {Valeur::booleen(true)};
}

FONCTION(fnIsequaln) {
    INUTILISE
    exigerArguments(args, 2, 0, "isequaln");
    for (std::size_t k = 1; k < args.size(); ++k)
        if (!egales(args[0], args[k], true)) return {Valeur::booleen(false)};
    return {Valeur::booleen(true)};
}

FONCTION(fnValidateattributes) {
    INUTILISE
    return {};
}

}  // namespace

// Les pages de WHOS et de « Strategies for Efficient Use of Memory » donnent
// les octets par classe, 16*nnz + 8*ncol + 8 pour un creux, et des exemples
// de structures et de cellules : un en-tête de 120 octets par cellule ou par
// champ de chaque élément. Le reste — chaînes, poignées de fonction — n'y
// est pas écrit : même en-tête, plus les données.
double octetsValeur(const Valeur& v) {
    const double enTete = 120;
    if (v.creux) {
        const double element =
            (v.classe == Classe::Logique ? 1 : 8) * (v.creux->imaginaire.empty() ? 1 : 2) + 8;
        return element * (double)v.creux->ligne.size() + 8.0 * v.ncolonnes() + 8;
    }
    switch (v.classe) {
        case Classe::Cellule: {
            double n = enTete * (double)v.cellules.size();
            for (const auto& c : v.cellules) n += octetsValeur(c);
            return n;
        }
        case Classe::Chaine: {
            double n = enTete * (double)v.chaines.size();
            for (const auto& c : v.chaines) n += 2.0 * (double)c.size();
            return n;
        }
        case Classe::Structure:
        case Classe::Objet: {
            // La page dit que la mémoire d'un objet handle n'est pas comptée.
            if (v.poigneeObjet) return 8.0 * (double)v.nelem();
            double n = 0;
            if (v.st)
                for (const auto& champ : v.st->champs) {
                    n += enTete * (double)champ.second.size();
                    for (const auto& c : champ.second) n += octetsValeur(c);
                }
            return n;
        }
        case Classe::Fonction: return enTete;
        default:
            return (double)octetsDe(v.classe) * (double)v.nelem() * (v.im.empty() ? 1 : 2);
    }
}

Valeur convertirValeurVers(const Valeur& v, Classe c) { return convertirVers(v, c); }

void enregistrerBase(Interpreteur& it) {
    it.enregistrer("size", fnSize, "base",
                   "size  Taille d'un tableau.\n  d = size(A) rend le vecteur des "
                   "dimensions.\n  [l,c] = size(A) rend lignes et colonnes.\n  "
                   "size(A,k) rend la k-ieme dimension.");
    it.enregistrer("numel", fnNumel, "base", "numel  Nombre d'elements d'un tableau.");
    it.enregistrer("length", fnLength, "base",
                   "length  Plus grande dimension, 0 si le tableau est vide.");
    it.enregistrer("ndims", fnNdims, "base", "ndims  Nombre de dimensions (au moins 2).");
    it.enregistrer("isempty", fnIsempty, "base", "isempty  Vrai si le tableau est vide.");
    it.enregistrer("isscalar", fnIsscalar, "base", "isscalar  Vrai pour un tableau 1x1.");
    it.enregistrer("isvector", fnIsvector, "base", "isvector  Vrai pour un vecteur.");
    it.enregistrer("isrow", fnIsrow, "base", "isrow  Vrai pour un vecteur ligne.");
    it.enregistrer("iscolumn", fnIscolumn, "base", "iscolumn  Vrai pour un vecteur colonne.");
    it.enregistrer("ismatrix", fnIsmatrix, "base", "ismatrix  Vrai pour un tableau 2-D.");

    it.enregistrer("zeros", fnZeros, "base", "zeros  Tableau de zeros.");
    it.enregistrer("ones", fnOnes, "base", "ones  Tableau de uns.");
    it.enregistrer("true", fnTrue, "base", "true  Tableau logique vrai.");
    it.enregistrer("false", fnFalse, "base", "false  Tableau logique faux.");
    it.enregistrer("nan", fnNan, "base", "nan  Tableau de NaN.");
    it.enregistrer("NaN", fnNan, "base", "NaN  Tableau de NaN.");
    it.enregistrer("inf", fnInf, "base", "inf  Tableau d'infinis.");
    it.enregistrer("Inf", fnInf, "base", "Inf  Tableau d'infinis.");
    it.enregistrer("eye", fnEye, "base", "eye  Matrice identite.");
    it.enregistrer("pi", fnPi, "base", "pi  3.14159265358979...");
    it.enregistrer("e", fnE, "base", "e  2.71828182845905...");
    it.enregistrer("eps", fnEps, "base", "eps  Precision relative des flottants.");
    it.enregistrer("realmax", fnRealmax, "base", "realmax  Plus grand flottant.");
    it.enregistrer("realmin", fnRealmin, "base", "realmin  Plus petit flottant normalise.");
    it.enregistrer("flintmax", fnFlintmax, "base", "flintmax  Plus grand entier exact.");
    it.enregistrer("i", fnImaginaire, "base", "i  Unite imaginaire.");
    it.enregistrer("j", fnImaginaire, "base", "j  Unite imaginaire.");
    // I et J ne le sont pas : MATLAB distingue la casse, et seuls i et j
    // donnent l'unite imaginaire ; I reste libre pour une identite, J pour
    // une jacobienne, et un I oublie s'y signale au lieu de valoir 1i.
    it.enregistrer("intmax", fnIntmax, "base", "intmax  Plus grand entier d'une classe.");
    it.enregistrer("intmin", fnIntmin, "base", "intmin  Plus petit entier d'une classe.");

    it.enregistrer("rand", fnRand, "base", "rand  Nombres uniformes sur [0,1].");
    it.enregistrer("randn", fnRandn, "base", "randn  Nombres normaux centres reduits.");
    it.enregistrer("randi", fnRandi, "base", "randi  Entiers uniformes.");
    it.enregistrer("randperm", fnRandperm, "base", "randperm  Permutation aleatoire.");
    it.enregistrer("rng", fnRng, "base", "rng  Regle le generateur aleatoire.");

    it.enregistrer("linspace", fnLinspace, "base", "linspace  Vecteur a pas constant.");
    it.enregistrer("logspace", fnLogspace, "base", "logspace  Vecteur a pas logarithmique.");
    it.enregistrer("colon", fnColon, "base", "colon  Equivalent fonctionnel de a:b:c.");
    it.enregistrer("repmat", fnRepmat, "base", "repmat  Repete un tableau en mosaique.");
    it.enregistrer("cat", fnCat, "base", "cat  Concatene selon une dimension.");
    it.enregistrer("horzcat", fnHorzcat, "base", "horzcat  Concatenation horizontale.");
    it.enregistrer("vertcat", fnVertcat, "base", "vertcat  Concatenation verticale.");
    it.enregistrer("reshape", fnReshape, "base", "reshape  Change la forme sans copier.");
    it.enregistrer("permute", fnPermute, "base", "permute  Permute les dimensions.");
    it.enregistrer("ipermute", fnIpermute, "base", "ipermute  Permutation inverse.");
    it.enregistrer("squeeze", fnSqueeze, "base", "squeeze  Retire les dimensions unitaires.");
    it.enregistrer("circshift", fnCircshift, "base", "circshift  Decalage circulaire.");
    it.enregistrer("flip", fnFlip, "base", "flip  Retourne selon une dimension.");
    it.enregistrer("fliplr", fnFliplr, "base", "fliplr  Retourne de gauche a droite.");
    it.enregistrer("flipud", fnFlipud, "base", "flipud  Retourne de haut en bas.");
    it.enregistrer("rot90", fnRot90, "base", "rot90  Rotation de 90 degres.");
    it.enregistrer("transpose", fnTranspose, "base", "transpose  Transposition simple.");
    it.enregistrer("ctranspose", fnCtranspose, "base",
                   "ctranspose  Transposition conjuguee.");
    it.enregistrer("meshgrid", fnMeshgrid, "base", "meshgrid  Grille cartesienne.");
    it.enregistrer("ndgrid", fnNdgrid, "base", "ndgrid  Grille en ordre tableau.");
    it.enregistrer("sub2ind", fnSub2ind, "base", "sub2ind  Indices vers index lineaire.");
    it.enregistrer("ind2sub", fnInd2sub, "base", "ind2sub  Index lineaire vers indices.");

    it.enregistrer("class", fnClass, "base", "class  Nom de la classe d'une valeur.");
    it.enregistrer("subsref", fnSubsref, "base",
                   "subsref  Indexation ecrite comme une donnee.");
    it.enregistrer("subsasgn", fnSubsasgn, "base",
                   "subsasgn  Affectation indexee ecrite comme une donnee.");
    it.enregistrer("substruct", fnSubstruct, "base",
                   "substruct  Fabrique la structure d'acces de subsref.");
    it.enregistrer("isa", fnIsa, "base", "isa  Teste l'appartenance a une classe.");
    it.enregistrer("superclasses", fnSuperclasses, "base",
                   "superclasses  Les classes dont une classe descend.");
    it.enregistrer("cast", fnCast, "base", "cast  Conversion vers une classe nommee.");
    it.enregistrer("double", fnConversion<Classe::Double>, "base", "double  Conversion double.");
    it.enregistrer("typecast", fnTypecast, "base",
                   "typecast  Relit les octets d'une valeur dans une autre classe.");
    it.enregistrer("single", fnConversion<Classe::Simple>, "base", "single  Conversion single.");
    // « float » n'existe pas sous MATLAB — « single » est le nom de la
    // simple precision. On l'accepte comme synonyme, parce que c'est le
    // mot qu'on ecrit en venant d'un autre langage ; « class » rend bien
    // « single », et un script ecrit avec « float » ne tournera pas sous
    // MATLAB.
    it.enregistrer("float", fnConversion<Classe::Simple>, "base",
                   "float  Conversion en simple precision. Synonyme de single, propre a "
                   "MatLibre : MATLAB ne connait que single.");
    it.enregistrer("logical", fnConversion<Classe::Logique>, "base",
                   "logical  Conversion logique.");
    it.enregistrer("char", fnChar, "base",
                   "char  Conversion en caracteres ; empile plusieurs textes en lignes.");
    it.enregistrer("int8", fnConversion<Classe::Int8>, "base", "int8  Entier signe 8 bits.");
    it.enregistrer("int16", fnConversion<Classe::Int16>, "base", "int16  Entier signe 16 bits.");
    it.enregistrer("int32", fnConversion<Classe::Int32>, "base", "int32  Entier signe 32 bits.");
    it.enregistrer("int64", fnConversion<Classe::Int64>, "base", "int64  Entier signe 64 bits.");
    it.enregistrer("uint8", fnConversion<Classe::UInt8>, "base", "uint8  Entier non signe 8 bits.");
    it.enregistrer("uint16", fnConversion<Classe::UInt16>, "base",
                   "uint16  Entier non signe 16 bits.");
    it.enregistrer("uint32", fnConversion<Classe::UInt32>, "base",
                   "uint32  Entier non signe 32 bits.");
    it.enregistrer("uint64", fnConversion<Classe::UInt64>, "base",
                   "uint64  Entier non signe 64 bits.");
    it.enregistrer("complex", fnComplexe, "base", "complex  Construit un nombre complexe.");

    it.enregistrer("isnumeric", fnIsnumeric, "base", "isnumeric  Vrai pour un tableau numerique.");
    it.enregistrer("ischar", fnIschar, "base", "ischar  Vrai pour un tableau de caracteres.");
    it.enregistrer("isstring", fnIsstring, "base", "isstring  Vrai pour un tableau string.");
    it.enregistrer("islogical", fnIslogical, "base", "islogical  Vrai pour un tableau logique.");
    it.enregistrer("iscell", fnIscell, "base", "iscell  Vrai pour un tableau de cellules.");
    it.enregistrer("isstruct", fnIsstruct, "base", "isstruct  Vrai pour une structure.");
    it.enregistrer("isreal", fnIsreal, "base", "isreal  Vrai si aucune partie imaginaire.");
    it.enregistrer("isfloat", fnIsfloat, "base", "isfloat  Vrai pour double ou single.");
    it.enregistrer("isinteger", fnIsinteger, "base", "isinteger  Vrai pour un entier machine.");
    it.enregistrer("isobject", fnIsobject, "base", "isobject  Vrai pour un objet.");
    it.enregistrer("is_function_handle", fnIsFonction, "base",
                   "is_function_handle  Vrai pour une poignee de fonction.");
    it.enregistrer("isequal", fnIsequal, "base", "isequal  Egalite de contenu.");
    it.enregistrer("isequaln", fnIsequaln, "base", "isequaln  Egalite, NaN compris.");
    it.enregistrer("validateattributes", fnValidateattributes, "base",
                   "validateattributes  Verifie des attributs (tolerant).");
}

}  // namespace matlibre
