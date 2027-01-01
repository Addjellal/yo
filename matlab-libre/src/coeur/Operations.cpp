#include "matlibre/Unites.h"
#include "matlibre/Operations.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <functional>
#include <set>
#include <memory>

#include "matlibre/AlgebreLineaire.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Creux.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {

using cplx = std::complex<double>;

Dims dimsDiffusees(const Dims& a, const Dims& b) {
    std::size_t n = std::max(a.size(), b.size());
    Dims r(n, 1);
    for (std::size_t k = 0; k < n; ++k) {
        int x = k < a.size() ? a[k] : 1;
        int y = k < b.size() ? b[k] : 1;
        if (x == y) r[k] = x;
        else if (x == 1) r[k] = y;
        else if (y == 1) r[k] = x;
        else
            // « MATLAB:dimagree » va avec « Matrix dimensions must agree »,
            // que rendent encore l'algebre lineaire et les creuses.
            // L'expansion implicite, elle, porte l'identifiant moderne :
            // c'est celui qu'attrape un try/catch ecrit pour MATLAB
            // d'aujourd'hui.
            erreur("MATLAB:sizeDimensionsMustMatch",
                   "Arrays have incompatible sizes for this operation.");
    }
    return r;
}

// Index linéaire dans « src » (dimensions d) correspondant à l'index
// linéaire « k » du résultat (dimensions rd), avec expansion implicite.
std::size_t indexDiffuse(std::size_t k, const Dims& rd, const Dims& d) {
    std::size_t reste = k, idx = 0, pas = 1;
    for (std::size_t i = 0; i < rd.size(); ++i) {
        int taille = rd[i] > 0 ? rd[i] : 1;
        std::size_t coord = reste % (std::size_t)taille;
        reste /= (std::size_t)taille;
        int di = i < d.size() ? d[i] : 1;
        std::size_t c = (di == 1) ? 0 : coord;
        idx += c * pas;
        pas *= (std::size_t)std::max(1, di);
    }
    return idx;
}

Classe classeResultat(const Valeur& a, const Valeur& b, const std::string& op) {
    Classe ca = a.classe, cb = b.classe;
    if (classeEntiere(ca) && classeEntiere(cb)) {
        if (ca != cb)
            erreur("MATLAB:integers:numericTypeMismatch",
                   formater("Integers can only be combined with integers of the same "
                            "class, or scalar doubles. (%s)", op.c_str()));
        return ca;
    }
    if (classeEntiere(ca)) {
        if (cb == Classe::Double || cb == Classe::Simple || cb == Classe::Logique ||
            cb == Classe::Caractere)
            return ca;
        return ca;
    }
    if (classeEntiere(cb)) return cb;
    if (ca == Classe::Simple || cb == Classe::Simple) return Classe::Simple;
    return Classe::Double;
}

Valeur diffuser(const Valeur& a, const Valeur& b,
                const std::function<double(double, double)>& f, Classe forcee,
                bool logique) {
    Dims rd = dimsDiffusees(a.dims, b.dims);
    Valeur r;
    r.dims = rd;
    std::size_t n = produitDims(rd);
    r.re.resize(n);
    bool aSimple = a.nelem() == n && memeDims(a.dims, rd);
    bool bSimple = b.nelem() == n && memeDims(b.dims, rd);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t ia = aSimple ? k : indexDiffuse(k, rd, a.dims);
        std::size_t ib = bSimple ? k : indexDiffuse(k, rd, b.dims);
        r.re[k] = f(a.re.empty() ? 0.0 : a.re[ia], b.re.empty() ? 0.0 : b.re[ib]);
    }
    r.classe = logique ? Classe::Logique : forcee;
    if (!logique && (classeEntiere(forcee) || forcee == Classe::Simple))
        for (auto& x : r.re) x = saturer(x, forcee);
    r.normaliserDims();
    return r;
}

Valeur diffuserComplexe(
    const Valeur& a, const Valeur& b,
    const std::function<void(double, double, double, double, double&, double&)>& f,
    Classe classe) {
    Dims rd = dimsDiffusees(a.dims, b.dims);
    Valeur r;
    r.dims = rd;
    std::size_t n = produitDims(rd);
    r.re.resize(n);
    r.im.resize(n);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t ia = indexDiffuse(k, rd, a.dims);
        std::size_t ib = indexDiffuse(k, rd, b.dims);
        double ar = a.re.empty() ? 0 : a.re[ia];
        double ai = a.im.empty() ? 0 : a.im[ia];
        double br = b.re.empty() ? 0 : b.re[ib];
        double bi = b.im.empty() ? 0 : b.im[ib];
        f(ar, ai, br, bi, r.re[k], r.im[k]);
    }
    if (classe == Classe::Simple) {
        r.classe = classe;
        for (auto& x : r.re) x = saturer(x, classe);
        for (auto& x : r.im) x = saturer(x, classe);
    }
    r.compacter();
    r.normaliserDims();
    return r;
}

Valeur appliquerReel(const Valeur& a, const std::function<double(double)>& f) {
    Valeur r = a;
    r.classe = (a.classe == Classe::Simple) ? Classe::Simple : Classe::Double;
    if (classeEntiere(a.classe)) r.classe = a.classe;
    r.chaines.clear();
    for (auto& x : r.re) x = f(x);
    if (classeEntiere(r.classe))
        for (auto& x : r.re) x = saturer(x, r.classe);
    return r;
}

// ------------------------------------------------------------ conversions

static Valeur preparer(const Valeur& v) {
    // char et logical participent aux calculs comme des doubles.
    if (v.classe == Classe::Caractere || v.classe == Classe::Logique) {
        Valeur r = v;
        r.classe = Classe::Double;
        return r;
    }
    if (v.classe == Classe::Chaine) {
        Valeur r = Valeur::texte(v.chaines.empty() ? std::string() : v.chaines[0]);
        r.classe = Classe::Double;
        return r;
    }
    return v;
}

static bool estChaineTexte(const Valeur& v) { return v.classe == Classe::Chaine; }

// « "a" + "b" » concatène, comme dans MATLAB depuis R2017a ; un nombre s'y
// écrit comme string l'écrit, et une chaîne manquante rend la somme
// manquante.
static Valeur concatChaines(const Valeur& ga, const Valeur& gb) {
    const Valeur a = enChaines(ga), b = enChaines(gb);
    Dims rd = dimsDiffusees(a.dims, b.dims);
    Valeur r;
    r.classe = Classe::Chaine;
    r.dims = rd;
    std::size_t n = produitDims(rd);
    r.chaines.resize(n);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t ia = indexDiffuse(k, rd, a.dims);
        std::size_t ib = indexDiffuse(k, rd, b.dims);
        const bool manque = chaineManquante(a.chaines[ia]) || chaineManquante(b.chaines[ib]);
        r.chaines[k] = manque ? std::string(texteManquant) : a.chaines[ia];
        if (!manque) joindre(r.chaines[k], b.chaines[ib]);
    }
    return r;
}

// --------------------------------------------------------------- opérateurs

// z^n : MATLAB élève par carrés successifs quand l'exposant est un entier
// réel — c'est ce qui rend (1+2i)^2 exactement -3+4i, là où exp(n log z)
// laisse une erreur d'arrondi sur le dernier bit.
cplx puissanceComplexe(cplx base, cplx exposant) {
    double n = exposant.real();
    if (exposant.imag() != 0 || n != std::floor(n) || std::fabs(n) > 9007199254740992.0)
        return std::pow(base, exposant);
    cplx r(1.0, 0.0);
    cplx facteur = base;
    double reste = std::fabs(n);
    while (reste > 0) {
        if (std::fmod(reste, 2.0) == 1.0) r *= facteur;
        facteur *= facteur;
        reste = std::floor(reste / 2.0);
    }
    if (n < 0) return cplx(1.0, 0.0) / r;
    return r;
}

static Valeur puissanceElement(const Valeur& a, const Valeur& b) {
    bool complexeNecessaire = a.estComplexe() || b.estComplexe();
    if (!complexeNecessaire) {
        // Une base négative avec un exposant fractionnaire donne un complexe.
        Dims rd = dimsDiffusees(a.dims, b.dims);
        std::size_t n = produitDims(rd);
        for (std::size_t k = 0; k < n && !complexeNecessaire; ++k) {
            double x = a.re.empty() ? 0 : a.re[indexDiffuse(k, rd, a.dims)];
            double y = b.re.empty() ? 0 : b.re[indexDiffuse(k, rd, b.dims)];
            if (x < 0 && y != std::floor(y)) complexeNecessaire = true;
        }
    }
    if (!complexeNecessaire)
        return diffuser(a, b, [](double x, double y) { return std::pow(x, y); },
                        classeResultat(a, b, ".^"));
    return diffuserComplexe(a, b,
                            [](double ar, double ai, double br, double bi, double& rr,
                               double& ri) {
                                cplx z = puissanceComplexe(cplx(ar, ai), cplx(br, bi));
                                rr = z.real();
                                ri = z.imag();
                            },
                            classeResultat(a, b, ".^"));
}

static Valeur transposerBrut(const Valeur& a, bool conjuguee);

// La transposée, et les entiers exacts qu'elle déplace (Entiers64.h).
Valeur transposer(const Valeur& a, bool conjuguee) {
    Valeur r = transposerBrut(a, conjuguee);
    if (aEntiers64(a)) reporterEntiers64(r, transposerBrut(ombre(a, 1), false), {&a}, {1});
    return r;
}

static Valeur transposerBrut(const Valeur& a, bool conjuguee) {
    if (a.estCreux()) return transposeeCreuse(a, conjuguee);
    if (a.dims.size() > 2)
        erreur("MATLAB:transpose:NDArray", "Transpose on ND array is not defined.");
    Valeur r = a;
    int l = a.nlignes(), c = a.ncolonnes();
    r.dims = {c, l};
    if (a.classe == Classe::Cellule) {
        r.cellules.resize(a.cellules.size());
        for (int i = 0; i < l; ++i)
            for (int k = 0; k < c; ++k) r.cellules[(std::size_t)k + (std::size_t)i * c] =
                a.cellules[(std::size_t)i + (std::size_t)k * l];
        return r;
    }
    if (a.classe == Classe::Chaine) {
        r.chaines.resize(a.chaines.size());
        for (int i = 0; i < l; ++i)
            for (int k = 0; k < c; ++k) r.chaines[(std::size_t)k + (std::size_t)i * c] =
                a.chaines[(std::size_t)i + (std::size_t)k * l];
        return r;
    }
    if (a.classe == Classe::Objet && a.poigneeObjet) {
        for (std::size_t p = 0; p < r.cellules.size(); ++p)
            r.cellules[p] = a.cellules[p / (std::size_t)c + (p % (std::size_t)c) * (std::size_t)l];
        return r;
    }
    if (a.estStructure()) {
        r.detacherStructure();
        for (auto& kv : r.st->champs) {
            std::vector<Valeur> v(kv.second.size());
            for (int i = 0; i < l; ++i)
                for (int k = 0; k < c; ++k)
                    v[(std::size_t)k + (std::size_t)i * c] =
                        kv.second[(std::size_t)i + (std::size_t)k * l];
            kv.second = v;
        }
        return r;
    }
    r.re.resize(a.re.size());
    for (int i = 0; i < l; ++i)
        for (int k = 0; k < c; ++k)
            r.re[(std::size_t)k + (std::size_t)i * c] = a.re[(std::size_t)i + (std::size_t)k * l];
    if (!a.im.empty()) {
        r.im.resize(a.im.size());
        double signe = conjuguee ? -1.0 : 1.0;
        for (int i = 0; i < l; ++i)
            for (int k = 0; k < c; ++k)
                r.im[(std::size_t)k + (std::size_t)i * c] =
                    signe * a.im[(std::size_t)i + (std::size_t)k * l];
    }
    return r;
}

Valeur operationUnaire(const std::string& op, const Valeur& v) {
    // Une cellule, une structure, une poignée, un texte « string » ou un
    // objet qui n'a pas sa méthode ne portent pas de nombres : « -{1} »
    // rendait la cellule telle quelle, « -objet » l'objet, « ~struct() »
    // un logique, « -"abc" » des codes de caractères. MATLAB refuse.
    if (v.classe == Classe::Objet) {
        const char* methode = op == "-" ? "uminus" : (op == "+" ? "uplus" : "not");
        erreur("MATLAB:UndefinedFunction",
               formater("Undefined function '%s' for input arguments of type '%s'.", methode,
                        v.classeNom().c_str()));
    }
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Fonction || v.classe == Classe::Chaine)
        erreur("MATLAB:UndefinedFunction",
               formater("Undefined unary operator '%s' for input arguments of type '%s'.",
                        op.c_str(), v.classeNom().c_str()));
    // Un tableau creux porte ses nombres dans « creux », non dans « re » :
    // « -sparse([1 0 2]) » rendait la matrice telle quelle, alors que
    // « 0 - s » et « uminus(s) » la niaient.
    if (v.estCreux()) {
        if (op == "+") return v;
        if (op == "-") {
            Valeur r = v;
            r.classe = Classe::Double;
            r.creux = std::make_shared<DonneesCreuses>(*v.creux);
            for (auto& x : r.creux->valeur) x = -x;
            for (auto& x : r.creux->imaginaire) x = -x;
            return r;
        }
        if (op == "~") return negationCreuse(v);
        return operationUnaire(op, assurerDense(v));
    }
    if (op == "+") return v;
    if (op == "-") {
        Valeur a = preparer(v);
        // -intmin('int64') sature à intmax, exactement.
        if (classe64(a.classe) && a.im.empty()) {
            std::vector<Int128> valeurs(a.re.size());
            for (std::size_t k = 0; k < valeurs.size(); ++k)
                valeurs[k] = saturer128(-entierExact(a, k), a.classe);
            return valeurEntiers64(a.classe, a.dims, valeurs);
        }
        Valeur r = a;
        for (auto& x : r.re) x = -x;
        for (auto& x : r.im) x = -x;
        if (classeEntiere(r.classe))
            for (auto& x : r.re) x = saturer(x, r.classe);
        return r;
    }
    if (op == "~") {
        Valeur a = preparer(v);
        Valeur r;
        r.classe = Classe::Logique;
        r.dims = a.dims;
        r.re.resize(a.re.size());
        for (std::size_t k = 0; k < a.re.size(); ++k) {
            double im = a.im.empty() ? 0.0 : a.im[k];
            r.re[k] = (a.re[k] == 0.0 && im == 0.0) ? 1.0 : 0.0;
        }
        return r;
    }
    erreur("MATLAB:UndefinedFunction", "Unknown unary operator '" + op + "'.");
}

// Une poignée graphique : un objet de la famille de MATLAB (matlab.ui.*,
// matlab.graphics.*) dont les champs désignent une figure ou la racine.
bool estPoigneeGraphique(const Valeur& v) {
    return v.classe == Classe::Objet &&
           (v.nomObjet.compare(0, 10, "matlab.ui.") == 0 ||
            v.nomObjet.compare(0, 16, "matlab.graphics.") == 0) &&
           (v.aChamp("NumeroFigure") || v.aChamp("Racine"));
}

std::string classeElementGraphique(const Valeur& p, std::size_t k) {
    if (p.aChamp("ClasseElement")) {
        const Valeur c = p.champ("ClasseElement", k);
        if (!c.estVide()) return c.versTexte();
    }
    return p.nomObjet;
}

// Deux poignées désignent-elles le même objet ? La même classe, et les
// mêmes champs qui le désignent ; un champ absent vaut un champ vide — un
// élément d'un tableau mêlé porte les champs de tous les autres, vides.
static const char* const kIdentitePoignee[] = {"NumeroFigure", "NumeroAxe", "NumeroSerie",
                                               "NumeroControle", "Cible", "Racine", "Cote",
                                               "NumeroBulle", "Curseur"};

std::string clePoigneeGraphique(const Valeur& p, std::size_t k) {
    std::string cle;
    for (const char* nom : kIdentitePoignee) {
        const Valeur x = p.aChamp(nom) ? p.champ(nom, k) : Valeur::vide();
        if (x.estNumerique() && x.estScalaire()) {
            // complété à gauche : dix vient après neuf
            const std::string n = std::to_string((long long)x.scal());
            cle += std::string(n.size() < 20 ? 20 - n.size() : 0, ' ') + n;
        } else if (!x.estVide()) {
            cle += x.versTexte();
        }
        cle += '|';
    }
    return cle + classeElementGraphique(p, k);
}

bool memePoigneeGraphique(const Valeur& a, std::size_t i, const Valeur& b, std::size_t j) {
    if (classeElementGraphique(a, i) != classeElementGraphique(b, j)) return false;
    // « Cote » : les deux axes d'un plotyy partagent leur identifiant et ne
    // se distinguent que par lui ; deux bulles d'une même courbe, par
    // « NumeroBulle ».
    for (const char* nom : kIdentitePoignee) {
        const Valeur x = a.aChamp(nom) ? a.champ(nom, i) : Valeur::vide();
        const Valeur y = b.aChamp(nom) ? b.champ(nom, j) : Valeur::vide();
        if (x.estVide() || y.estVide()) {
            if (x.estVide() != y.estVide()) return false;
            continue;
        }
        const bool egal = x.estNumerique() && y.estNumerique() && x.estScalaire() &&
                                  y.estScalaire()
                              ? x.re[0] == y.re[0]
                              : x.versTexte() == y.versTexte();
        if (!egal) return false;
    }
    return true;
}

static void verifierOperandes(const Valeur& a, const Valeur& b, const std::string& op) {
    if (a.classe == Classe::Cellule || b.classe == Classe::Cellule)
        erreur("MATLAB:UndefinedFunction",
               formater("Operator '%s' is not supported for operands of type 'cell'.",
                        op.c_str()));
    if (a.estStructure() || b.estStructure())
        erreur("MATLAB:UndefinedFunction",
               formater("Operator '%s' is not supported for operands of type 'struct'.",
                        op.c_str()));
}

// Cas le plus fréquent de tous : deux scalaires réels doubles. Le traiter
// à part évite le calcul des dimensions diffusées et l'indirection des
// std::function.
static bool scalaireSimple(const Valeur& v) {
    return v.classe == Classe::Double && v.im.empty() && v.re.size() == 1 &&
           v.dims.size() == 2 && v.dims[0] == 1 && v.dims[1] == 1;
}


// --- int64 et uint64 exacts (P43) ------------------------------------------
//
// Un calcul dont le résultat est int64 ou uint64 se fait sur 128 bits, à
// partir des valeurs exactes des opérandes, et ne sature qu'à la fin, comme
// MATLAB : int64(2)^62 + 1 vaut 4611686018427387905, non 2^62. Un opérande
// double entier y entre exactement ; un double fractionnaire aussi, pour
// la somme et le produit (un double est m·2^e, m sur 53 bits) ; pour le
// reste — division par un fractionnaire, puissance non entière, NaN, Inf —
// le calcul se fait en double, comme avant, puis sature.

namespace {

// n + d, d fractionnaire fini : n + ⌊d⌋ + f, 0 < f < 1, arrondi exactement.
Int128 sommeFraction(Int128 n, double d) {
    const double plancher = std::floor(d);
    const double f = d - plancher;   // exact : d et ⌊d⌋ ont le même exposant
    Int128 base = n + (Int128)plancher;
    if (f > 0.5 || (f == 0.5 && base >= 0)) base += 1;
    return base;
}

// n · d, d fractionnaire fini : d = m · 2^e avec m entier sur 53 bits, e < 0.
bool produitFraction(Int128 n, double d, Int128& resultat) {
    int e = 0;
    const double mantisse = std::frexp(d, &e);      // d = mantisse · 2^e
    const Int128 m = (Int128)std::ldexp(mantisse, 53);  // exact
    e -= 53;                                          // d = m · 2^e
    if (e >= 0) return false;                         // d serait entier
    Int128 p;
    if (__builtin_mul_overflow(n, m, &p)) return false;
    if (-e >= 120) {
        resultat = 0;
        return true;
    }
    const Int128 diviseur = (Int128)1 << -e;
    resultat = quotientArrondi(p, diviseur);
    return true;
}

// a ^ b, b entier positif ou nul : par carrés successifs, saturés en route.
Int128 puissanceEntiere(Int128 a, Int128 b) {
    Int128 r = 1;
    const Int128 plafond = (Int128)1 << 100;
    while (b > 0) {
        if (b & 1) r = produitSature(r, a);
        b >>= 1;
        if (b) a = produitSature(a, a);
        if (r > plafond) r = plafond;
        if (r < -plafond) r = -plafond;
        if (a > plafond) a = plafond;
        if (a < -plafond) a = -plafond;
    }
    return r;
}

// Un double qu'on peut ramener à 128 bits : fini, et loin des bornes.
bool representable(double d) { return std::isfinite(d) && std::fabs(d) < 8.5e37; }

// Le calcul d'un élément ; rend faux quand il faut passer par le double.
bool calculEntier(const std::string& op, const OperandeEntier& x, const OperandeEntier& y,
                  Int128& r) {
    if (op == "+" || op == "-") {
        if (x.entier && y.entier) {
            r = op == "+" ? x.n + y.n : x.n - y.n;
            return true;
        }
        if (x.entier && representable(y.d)) {
            r = sommeFraction(x.n, op == "+" ? y.d : -y.d);
            return true;
        }
        if (y.entier && representable(x.d)) {
            r = sommeFraction(op == "+" ? y.n : -y.n, x.d);
            return true;
        }
        return false;
    }
    if (op == ".*" || op == "*") {
        if (x.entier && y.entier) {
            r = produitSature(x.n, y.n);
            return true;
        }
        if (x.entier && representable(y.d)) return produitFraction(x.n, y.d, r);
        if (y.entier && representable(x.d)) return produitFraction(y.n, x.d, r);
        return false;
    }
    if (op == "./" || op == "/") {
        if (!x.entier || !y.entier) return false;
        r = diviserEntier(x.n, y.n, Arrondi::Proche);
        return true;
    }
    if (op == ".^" || op == "^") {
        if (!x.entier || !y.entier || y.n < 0) return false;
        r = puissanceEntiere(x.n, y.n);
        return true;
    }
    return false;
}

}  // namespace

// Rend vrai et pose R quand l'opération porte sur un int64 ou un uint64
// réel et se fait exactement.
static bool operationEntiere64(const std::string& op, const Valeur& a, const Valeur& b,
                               Classe cr, Valeur& resultat) {
    // Le cas courant — aucun int64 ni uint64 — ne paie qu'un test de classe.
    if (!classe64(a.classe) && !classe64(b.classe)) return false;
    if (a.estComplexe() || b.estComplexe()) return false;
    const bool comparaison = op == "==" || op == "~=" || op == "<" || op == "<=" ||
                             op == ">" || op == ">=";
    const bool element = op == "+" || op == "-" || op == ".*" || op == "./" || op == ".^" ||
                         (op == "*" && (a.estScalaire() || b.estScalaire())) ||
                         (op == "/" && b.estScalaire()) ||
                         (op == "^" && a.estScalaire() && b.estScalaire());
    if (!comparaison && !element) return false;
    if (comparaison ? !(classe64(a.classe) || classe64(b.classe)) : !classe64(cr)) return false;
    Dims rd = dimsDiffusees(a.dims, b.dims);
    const std::size_t n = produitDims(rd);
    if (comparaison) {
        Valeur r;
        r.classe = Classe::Logique;
        r.dims = rd;
        r.re.resize(n);
        for (std::size_t k = 0; k < n; ++k) {
            const int c = comparerEntier(operandeEntier(a, indexDiffuse(k, rd, a.dims)),
                                         operandeEntier(b, indexDiffuse(k, rd, b.dims)));
            bool v;
            if (c == 2) v = op == "~=";
            else if (op == "==") v = c == 0;
            else if (op == "~=") v = c != 0;
            else if (op == "<") v = c < 0;
            else if (op == "<=") v = c <= 0;
            else if (op == ">") v = c > 0;
            else v = c >= 0;
            r.re[k] = v ? 1.0 : 0.0;
        }
        resultat = r;
        return true;
    }
    std::vector<Int128> valeurs(n);
    for (std::size_t k = 0; k < n; ++k) {
        const std::size_t ia = indexDiffuse(k, rd, a.dims), ib = indexDiffuse(k, rd, b.dims);
        const OperandeEntier x = operandeEntier(a, ia), y = operandeEntier(b, ib);
        Int128 r;
        if (!calculEntier(op, x, y, r)) {
            // Le calcul en double, comme avant, saturé dans la classe.
            const double u = a.re.empty() ? 0.0 : a.re[ia], w = b.re.empty() ? 0.0 : b.re[ib];
            double z;
            if (op == "+") z = u + w;
            else if (op == "-") z = u - w;
            else if (op == ".*" || op == "*") z = u * w;
            else if (op == "./" || op == "/")
                z = w == 0 ? (u > 0 ? INFINITY : (u < 0 ? -INFINITY : 0.0)) : u / w;
            else z = std::pow(u, w);
            r = depuisDouble(z, cr);
        }
        valeurs[k] = saturer128(r, cr);
    }
    resultat = valeurEntiers64(cr, rd, valeurs);
    return true;
}

// Une opération dont un opérande au moins est creux (page Sparse Matrix
// Operations) ; ce qui n'a pas de forme creuse passe par le plein.
static Valeur operationCreuse(const std::string& op, const Valeur& ga, const Valeur& gb) {
    const auto pleine = [&op](const Valeur& x, const Valeur& y) {
        return operationBinaire(op, x, y);
    };
    const auto matrice = [](const Valeur& v) {
        return v.dims.size() == 2 && (v.classe == Classe::Double || v.classe == Classe::Logique);
    };
    const bool scalaire = ga.estScalaire() || gb.estScalaire();
    if (!matrice(ga) || !matrice(gb)) return pleine(assurerDense(ga), assurerDense(gb));
    if (!scalaire && op == "*") {
        if (ga.estCreux()) return produitCreux(ga, gb);
        return transposer(produitCreux(transposer(gb, false), transposer(ga, false)), false);
    }
    if (op == "\\" && ga.estCreux()) return resoudreCreux(ga, assurerDense(gb));
    // S^p, p entier positif : des produits creux
    if (op == "^" && ga.estCreux() && ga.estCarree() && !ga.estScalaire() && gb.estScalaire() &&
        gb.scalIm() == 0 && gb.scal() >= 1 && gb.scal() <= 1024 &&
        gb.scal() == std::floor(gb.scal())) {
        Valeur base = ga, r;
        for (int p = (int)gb.scal();;) {
            if (p % 2) r = r.estCreux() ? produitCreux(r, base) : base;
            if ((p /= 2) == 0) break;
            base = produitCreux(base, base);
        }
        r.classe = Classe::Double;
        return r;
    }
    static const std::set<std::string> termeATerme = {"+", "-",  ".*", "./", ".\\", ".^", "==",
                                                      "~=", "<", "<=", ">",  ">=",   "&",  "|"};
    if (!termeATerme.count(op) && !(scalaire && (op == "*" || op == "/" || op == "^")))
        return pleine(assurerDense(ga), assurerDense(gb));
    // « S*c » et « S/c » d'un scalaire gardent S creuse, même quand 0*Inf ou
    // 0/0 y met des NaN ; « S*F » d'un scalaire creux et de F pleine est plein.
    const bool echelle =
        scalaire && ((op == "*" && (ga.estScalaire() ? gb : ga).estCreux()) ||
                     ((op == "/" || op == "./") && ga.estCreux() && gb.estScalaire()));
    return termeATermeCreux(ga, gb, pleine, op == ".*" || op == "&" || echelle);
}

Valeur operationBinaire(const std::string& op, const Valeur& ga, const Valeur& gb) {
    if (ga.estCreux() || gb.estCreux()) return operationCreuse(op, ga, gb);
    if (scalaireSimple(ga) && scalaireSimple(gb) && op.size() <= 2) {
        double x = ga.re[0], y = gb.re[0];
        switch (op[0]) {
            case '+': if (op.size() == 1) return Valeur::scalaire(x + y); break;
            case '-': if (op.size() == 1) return Valeur::scalaire(x - y); break;
            case '*': if (op.size() == 1) return Valeur::scalaire(x * y); break;
            case '/': if (op.size() == 1) return Valeur::scalaire(x / y); break;
            case '<':
                if (op.size() == 1) return Valeur::booleen(x < y);
                if (op[1] == '=') return Valeur::booleen(x <= y);
                break;
            case '>':
                if (op.size() == 1) return Valeur::booleen(x > y);
                if (op[1] == '=') return Valeur::booleen(x >= y);
                break;
            case '=': if (op.size() == 2 && op[1] == '=') return Valeur::booleen(x == y); break;
            case '~': if (op.size() == 2 && op[1] == '=') return Valeur::booleen(x != y); break;
            case '.':
                if (op.size() == 2) {
                    if (op[1] == '*') return Valeur::scalaire(x * y);
                    if (op[1] == '/') return Valeur::scalaire(x / y);
                }
                break;
            default: break;
        }
    }
    // Chaînes : « + » concatène ; les comparaisons se font sur le texte.
    if ((estChaineTexte(ga) || estChaineTexte(gb)) &&
        (op == "+" )) {
        return concatChaines(ga, gb);
    }
    const bool relation = op == "==" || op == "~=" || op == "<" || op == ">" || op == "<=" ||
                          op == ">=";
    if ((estChaineTexte(ga) || estChaineTexte(gb)) && relation && ga.classe != Classe::Objet &&
        gb.classe != Classe::Objet) {
        const Valeur a = enChaines(ga), b = enChaines(gb);
        Dims rd = dimsDiffusees(a.dims, b.dims);
        Valeur r;
        r.classe = Classe::Logique;
        r.dims = rd;
        std::size_t n = produitDims(rd);
        r.re.resize(n);
        for (std::size_t k = 0; k < n; ++k) {
            const std::string& x = a.chaines[indexDiffuse(k, rd, a.dims)];
            const std::string& y = b.chaines[indexDiffuse(k, rd, b.dims)];
            // Une chaîne manquante n'est égale à rien, pas même à une autre,
            // et ne se range ni avant ni après.
            if (chaineManquante(x) || chaineManquante(y)) {
                r.re[k] = op == "~=" ? 1 : 0;
                continue;
            }
            const int c = x.compare(y);
            const bool vrai = op == "==" ? c == 0 : op == "~=" ? c != 0 : op == "<" ? c < 0
                              : op == ">" ? c > 0 : op == "<=" ? c <= 0 : c >= 0;
            r.re[k] = vrai ? 1 : 0;
        }
        return r;
    }
    // Deux poignées graphiques (« f == gcf ») : la même figure, le même
    // axe, la même courbe. Ce sont des références, comme les objets handle
    // de MATLAB : on compare ce qu'elles désignent.
    // « < » et les autres suivent l'ordre où SORT les range.
    if ((op == "<" || op == ">" || op == "<=" || op == ">=") && estPoigneeGraphique(ga) &&
        estPoigneeGraphique(gb)) {
        auto cles = [](const Valeur& v) {
            Valeur r = Valeur::videClasse(Classe::Chaine);
            r.dims = v.dims;
            for (std::size_t k = 0; k < v.nelem(); ++k)
                r.chaines.push_back(clePoigneeGraphique(v, k));
            return r;
        };
        return operationBinaire(op, cles(ga), cles(gb));
    }
    if ((op == "==" || op == "~=") && estPoigneeGraphique(ga) && estPoigneeGraphique(gb)) {
        Dims rd = dimsDiffusees(ga.dims, gb.dims);
        Valeur r;
        r.classe = Classe::Logique;
        r.dims = rd;
        std::size_t n = produitDims(rd);
        r.re.resize(n);
        for (std::size_t k = 0; k < n; ++k) {
            const std::size_t i = indexDiffuse(k, rd, ga.dims), j = indexDiffuse(k, rd, gb.dims);
            const bool egal = memePoigneeGraphique(ga, i, gb, j);
            r.re[k] = (op == "==") == egal ? 1 : 0;
        }
        return r;
    }
    // Des objets « handle » : « Copies of a handle variable always compare as
    // equal », « Different handles are always not equal », et « the
    // comparison is always false » avec autre chose. L'ordre est arbitraire,
    // le même pendant toute la session.
    const bool compare = op == "==" || op == "~=" || op == "<" || op == ">" || op == "<=" ||
                         op == ">=";
    auto handle = [](const Valeur& v) { return v.classe == Classe::Objet && v.poigneeObjet; };
    if (compare && (handle(ga) || handle(gb))) {
        Valeur r;
        r.classe = Classe::Logique;
        r.dims = dimsDiffusees(ga.dims, gb.dims);
        const std::size_t n = produitDims(r.dims);
        r.re.resize(n);
        const bool deux = handle(ga) && handle(gb);
        const std::less<const ChampsStructure*> avant{};
        for (std::size_t k = 0; k < n; ++k) {
            bool egal = false, inferieur = false, superieur = false;
            if (deux) {
                const Valeur& x = ga.poigneeA(indexDiffuse(k, r.dims, ga.dims));
                const Valeur& y = gb.poigneeA(indexDiffuse(k, r.dims, gb.dims));
                egal = x.st == y.st;
                inferieur = avant(x.st.get(), y.st.get());
                superieur = !egal && !inferieur;
            }
            const bool vrai = op == "==" ? egal : op == "~=" ? !egal : op == "<" ? inferieur
                              : op == ">" ? superieur : op == "<=" ? egal || inferieur
                                          : egal || superieur;
            r.re[k] = vrai ? 1 : 0;
        }
        return r;
    }
    verifierOperandes(ga, gb, op);
    Valeur a = preparer(ga), b = preparer(gb);
    Classe cr = classeResultat(a, b, op);
    {
        Valeur exact;
        if (operationEntiere64(op, a, b, cr, exact)) return exact;
    }

    if (op == "+" || op == "-") {
        if (a.estComplexe() || b.estComplexe()) {
            double s = (op == "+") ? 1.0 : -1.0;
            return diffuserComplexe(a, b,
                                    [s](double ar, double ai, double br, double bi,
                                        double& rr, double& ri) {
                                        rr = ar + s * br;
                                        ri = ai + s * bi;
                                    },
                                    cr);
        }
        if (op == "+")
            return diffuser(a, b, [](double x, double y) { return x + y; }, cr);
        return diffuser(a, b, [](double x, double y) { return x - y; }, cr);
    }
    if (op == ".*" || (op == "*" && (a.estScalaire() || b.estScalaire()))) {
        if (a.estComplexe() || b.estComplexe())
            return diffuserComplexe(a, b,
                                    [](double ar, double ai, double br, double bi,
                                       double& rr, double& ri) {
                                        rr = ar * br - ai * bi;
                                        ri = ar * bi + ai * br;
                                    },
                                    cr);
        return diffuser(a, b, [](double x, double y) { return x * y; }, cr);
    }
    if (op == "./" || (op == "/" && b.estScalaire())) {
        if (a.estComplexe() || b.estComplexe())
            return diffuserComplexe(a, b,
                                    [](double ar, double ai, double br, double bi,
                                       double& rr, double& ri) {
                                        cplx z = cplx(ar, ai) / cplx(br, bi);
                                        rr = z.real();
                                        ri = z.imag();
                                    },
                                    cr);
        if (classeEntiere(cr))
            return diffuser(a, b,
                            [](double x, double y) {
                                if (y == 0) return x > 0 ? INFINITY : (x < 0 ? -INFINITY : 0.0);
                                return x / y;
                            },
                            cr);
        return diffuser(a, b, [](double x, double y) { return x / y; }, cr);
    }
    if (op == ".\\" || (op == "\\" && a.estScalaire())) {
        return operationBinaire(op == ".\\" ? "./" : "/", gb, ga);
    }
    if (op == ".^") return puissanceElement(a, b);
    if (op == "^") {
        if (a.estScalaire() && b.estScalaire()) return puissanceElement(a, b);
        return puissanceMatrice(a, b);
    }
    if (op == "*") return produitMatrice(a, b);
    if (op == "/" || op == "\\") {
        // « Basic arithmetic operations with single and any of the following
        // data types. The result is of type single » (page Floating-Point
        // Numbers) : le calcul se fait en double, puis s'arrondit.
        Valeur r = op == "/" ? divisionDroite(a, b) : divisionGauche(a, b);
        return ga.classe == Classe::Simple || gb.classe == Classe::Simple
                   ? arrondirEnSimple(std::move(r)) : r;
    }

    if (op == "==" || op == "~=" || op == "<" || op == "<=" || op == ">" || op == ">=") {
        if ((a.estComplexe() || b.estComplexe()) && (op == "==" || op == "~=")) {
            Dims rd = dimsDiffusees(a.dims, b.dims);
            Valeur r;
            r.classe = Classe::Logique;
            r.dims = rd;
            std::size_t n = produitDims(rd);
            r.re.resize(n);
            for (std::size_t k = 0; k < n; ++k) {
                std::size_t ia = indexDiffuse(k, rd, a.dims);
                std::size_t ib = indexDiffuse(k, rd, b.dims);
                double ar = a.re.empty() ? 0 : a.re[ia], ai = a.im.empty() ? 0 : a.im[ia];
                double br = b.re.empty() ? 0 : b.re[ib], bi = b.im.empty() ? 0 : b.im[ib];
                bool egal = (ar == br && ai == bi);
                r.re[k] = (op == "==") ? egal : !egal;
            }
            return r;
        }
        std::function<double(double, double)> f;
        if (op == "==") f = [](double x, double y) { return (double)(x == y); };
        else if (op == "~=") f = [](double x, double y) { return (double)(x != y); };
        else if (op == "<") f = [](double x, double y) { return (double)(x < y); };
        else if (op == "<=") f = [](double x, double y) { return (double)(x <= y); };
        else if (op == ">") f = [](double x, double y) { return (double)(x > y); };
        else f = [](double x, double y) { return (double)(x >= y); };
        return diffuser(a, b, f, Classe::Logique, true);
    }
    if (op == "&")
        return diffuser(a, b, [](double x, double y) { return (double)(x != 0 && y != 0); },
                        Classe::Logique, true);
    if (op == "|")
        return diffuser(a, b, [](double x, double y) { return (double)(x != 0 || y != 0); },
                        Classe::Logique, true);
    erreur("MATLAB:UndefinedFunction", "Unknown operator '" + op + "'.");
}

// ------------------------------------------------------------ concaténation

Valeur valeurNulleDe(const Valeur& modele) {
    switch (modele.classe) {
        case Classe::Cellule: return Valeur::vide();
        case Classe::Caractere: return Valeur::texte(" ");
        case Classe::Chaine: return Valeur::chaine("");
        default: {
            Valeur z = Valeur::scalaire(0);
            z.classe = classeNumerique(modele.classe) || modele.classe == Classe::Logique
                           ? modele.classe
                           : Classe::Double;
            return z;
        }
    }
}

Valeur extraireElement(const Valeur& v, std::size_t k) {
    switch (v.classe) {
        case Classe::Cellule: {
            Valeur r = Valeur::celluleDims({1, 1});
            r.cellules[0] = k < v.cellules.size() ? v.cellules[k] : Valeur::vide();
            return r;
        }
        case Classe::Chaine: {
            Valeur r = Valeur::chaine(k < v.chaines.size() ? v.chaines[k] : std::string());
            return r;
        }
        case Classe::Structure:
        case Classe::Objet: {
            if (v.classe == Classe::Objet && v.poigneeObjet && k < v.nelem()) return v.poigneeA(k);
            Valeur r;
            r.classe = v.classe;
            r.nomObjet = v.nomObjet;
            r.dims = {1, 1};
            r.st = std::make_shared<ChampsStructure>();
            // Une poignée tirée d'un tableau qui en mêle de sortes
            // différentes redevient ce qu'elle était : sa classe, et les
            // seuls champs qui la désignent. Sans quoi « plot(ax(1), ...) »
            // prenait l'axe pour une donnée.
            const bool melee = v.classe == Classe::Objet && v.aChamp("ClasseElement");
            if (melee) r.nomObjet = classeElementGraphique(v, k);
            if (v.st) {
                for (const auto& nom : v.st->ordre) {
                    const auto& col = v.st->champs.at(nom);
                    const Valeur e = k < col.size() ? col[k] : Valeur::vide();
                    if (melee && (nom == "ClasseElement" || e.estVide())) continue;
                    r.st->ordre.push_back(nom);
                    r.st->champs[nom] = {e};
                }
            }
            return r;
        }
        case Classe::Fonction: {
            Valeur r = v;
            r.dims = {1, 1};
            return r;
        }
        default: {
            Valeur r;
            r.classe = v.classe;
            r.dims = {1, 1};
            r.re = {k < v.re.size() ? v.re[k] : 0.0};
            if (!v.im.empty()) r.im = {k < v.im.size() ? v.im[k] : 0.0};
            // int64, uint64 : l'élément garde sa valeur exacte (boucle
            // « for e = x », arrayfun, num2cell, parfor...).
            if (k < v.re.size() && aEntiers64(v)) poserEntiers64(r, {entierExact(v, k)});
            return r;
        }
    }
}

void poserElement(Valeur& v, std::size_t k, const Valeur& e) {
    switch (v.classe) {
        case Classe::Cellule:
            if (v.cellules.size() <= k) v.cellules.resize(k + 1, Valeur::vide());
            v.cellules[k] = (e.classe == Classe::Cellule && e.nelem() == 1) ? e.cellules[0] : e;
            break;
        case Classe::Chaine:
            if (v.chaines.size() <= k) v.chaines.resize(k + 1, texteManquant);
            {
                const Valeur t = enChaines(e);
                v.chaines[k] = t.chaines.empty() ? std::string() : t.chaines[0];
            }
            break;
        case Classe::Structure:
        case Classe::Objet: {
            if (v.classe == Classe::Objet && v.poigneeObjet) {
                v.versTableauPoignees();
                if (v.cellules.size() <= k) v.cellules.resize(k + 1, Valeur::vide());
                v.cellules[k] = e.poigneeA(0);
                break;
            }
            v.detacherStructure();
            std::size_t n = std::max(k + 1, produitDims(v.dims));
            for (const auto& nom : e.champs()) {
                if (!v.st->champs.count(nom)) {
                    v.st->ordre.push_back(nom);
                    v.st->champs[nom] = std::vector<Valeur>(n, Valeur::vide());
                }
            }
            for (auto& kv : v.st->champs) {
                if (kv.second.size() < n) kv.second.resize(n, Valeur::vide());
                kv.second[k] = e.aChamp(kv.first) ? e.champ(kv.first, 0) : Valeur::vide();
            }
            break;
        }
        default:
            if (v.re.size() <= k) v.re.resize(k + 1, 0.0);
            v.re[k] = e.re.empty() ? 0.0 : e.re[0];
            if (!e.im.empty()) {
                v.assurerImaginaire();
                v.im.resize(std::max(v.im.size(), k + 1), 0.0);
                v.im[k] = e.im[0];
            } else if (!v.im.empty()) {
                v.im.resize(std::max(v.im.size(), k + 1), 0.0);
                v.im[k] = 0.0;
            }
            break;
    }
}

static Classe classeConcat(const std::vector<Valeur>& v) {
    bool cellule = false, chaine = false, caractere = false, structure = false;
    bool simple = false, logique = true, fonction = false;
    Classe entier = Classe::Double;
    bool aEntier = false;
    // Un tableau d'objets reste un tableau de sa classe : « [h; h] » sur
    // deux poignees graphiques donnait une simple structure, et « class »
    // ne rendait plus le nom de la classe.
    bool tousObjets = true;
    std::string nomCommun;
    for (const auto& x : v) {
        if (x.classe == Classe::Cellule) cellule = true;
        else if (x.classe == Classe::Chaine) chaine = true;
        else if (x.classe == Classe::Caractere) caractere = true;
        else if (x.estStructure()) structure = true;
        else if (x.classe == Classe::Fonction) fonction = true;
        else if (x.classe == Classe::Simple) simple = true;
        else if (classeEntiere(x.classe)) { entier = x.classe; aEntier = true; }
        if (x.classe != Classe::Logique) logique = false;
        if (x.classe == Classe::Objet) {
            if (nomCommun.empty()) nomCommun = x.nomObjet;
            // Deux poignees graphiques de sortes differentes restent des
            // poignees graphiques : MATLAB les reunit sous
            // « matlab.graphics.Graphics ». Les rendre en structure nue —
            // ce qui se faisait — perdait leur nature en chemin.
            else if (nomCommun != x.nomObjet) {
                // Une figure, un contrôle (matlab.ui.*) et un axe ou une
                // courbe (matlab.graphics.*) sont de la même famille.
                auto famille = [](const std::string& nom) {
                    return nom.rfind("matlab.graphics.", 0) == 0 ||
                           nom.rfind("matlab.ui.", 0) == 0;
                };
                bool graphiques = famille(nomCommun) && famille(x.nomObjet) &&
                                  estPoigneeGraphique(x);
                if (graphiques) nomCommun = "matlab.graphics.Graphics";
                else tousObjets = false;
            }
        } else {
            tousObjets = false;
        }
    }
    if (cellule) return Classe::Cellule;
    if (structure) return tousObjets ? Classe::Objet : Classe::Structure;
    if (chaine) return Classe::Chaine;
    if (caractere) return Classe::Caractere;
    if (fonction) return Classe::Fonction;
    if (aEntier) return entier;
    if (simple) return Classe::Simple;
    if (logique && !v.empty()) return Classe::Logique;
    return Classe::Double;
}

static Valeur convertirPour(const Valeur& v, Classe c) {
    if (v.classe == c) return v;
    if (c == Classe::Cellule) {
        if (v.classe == Classe::Cellule) return v;
        Valeur r = Valeur::celluleDims({1, 1});
        r.cellules[0] = v;
        return r;
    }
    if (c == Classe::Chaine) {
        return enChaines(v);
    }
    if (c == Classe::Caractere) {
        if (v.classe == Classe::Chaine)
            return Valeur::texte(v.chaines.empty() ? "" : v.chaines[0]);
        // ['a' 66.6] : le nombre devient un caractère comme char le fait.
        return appliquerClasse(v, Classe::Caractere);
    }
    Valeur r = v;
    if (v.classe == Classe::Chaine) r = Valeur::texte(v.chaines.empty() ? "" : v.chaines[0]);
    // Un objet, seul ou en tableau, devient une structure à part : ses
    // champs se copient, l'objet poignée garde les siens.
    if (v.classe == Classe::Objet) r = v.enColonnes();
    r.classe = c;
    if (classeEntiere(c))
        for (auto& x : r.re) x = saturer(x, c);
    return r;
}

static Valeur concatenerBrut(const std::vector<Valeur>& elementsBruts, int dimension);
static Valeur concatenerPleins(const std::vector<Valeur>& elementsBruts, int dimension);

// [A B] et [A; B] de matrices dont une est creuse, sans passer par le plein.
// Les vides s'omettent comme dans « concatenerBrut » ; faux quand il ne reste
// qu'eux, ou pour une autre dimension.
static bool collerMatrices(const std::vector<Valeur>& bruts, int dimension, Valeur& r) {
    std::vector<Valeur> classes, elements;
    for (const auto& e : bruts) {
        if (e.dims.size() > 2) return false;
        if (e.nelem() > 0) elements.push_back(e);
        if (e.nlignes() > 0 || e.ncolonnes() > 0) classes.push_back(e);
    }
    if (dimension > 1 || elements.empty()) return false;
    const int autre = 1 - dimension;
    for (const auto& e : elements)
        if (e.dims[(std::size_t)autre] != elements[0].dims[(std::size_t)autre])
            erreur("MATLAB:catenate:dimensionMismatch",
                   "Dimensions of arrays being concatenated are not consistent.");
    r = collerCreux(elements, dimension, classeConcat(elements.size() == 1 ? classes : elements));
    return true;
}

// La concaténation, et les entiers exacts qu'elle déplace : [intmax('int64')
// x] garde ses dix-neuf chiffres (Entiers64.h).
Valeur concatener(const std::vector<Valeur>& elementsBruts, int dimension) {
    // « Matrix concatenation using either the cat function or square brackets
    // produces sparse results for mixed operands » (sparse-matrix-operations).
    bool unCreux = false, nombres = true;
    for (const auto& e : elementsBruts) {
        unCreux = unCreux || e.estCreux();
        nombres = nombres && (e.classe == Classe::Double || e.classe == Classe::Logique);
    }
    Valeur colle;
    if (unCreux && nombres && collerMatrices(elementsBruts, dimension, colle)) return colle;
    if (unCreux) {
        std::vector<Valeur> pleins;
        for (const auto& e : elementsBruts)
            pleins.push_back(nombres || classeNumerique(e.classe) ? assurerDense(e) : e);
        // rangé dans une cellule, un creux le reste ; dans un texte ou une
        // autre classe de nombres, il devient plein
        if (!nombres) {
            const bool cellule = std::any_of(elementsBruts.begin(), elementsBruts.end(),
                                             [](const Valeur& e) { return e.estCellule(); });
            return cellule ? concatenerPleins(elementsBruts, dimension)
                           : concatenerPleins(pleins, dimension);
        }
        Valeur r = concatenerPleins(pleins, dimension);
        return r.dims.size() == 2 ? creuxDepuisDense(r) : r;
    }
    return concatenerPleins(elementsBruts, dimension);
}

static Valeur concatenerPleins(const std::vector<Valeur>& elementsBruts, int dimension) {
    Valeur r = concatenerBrut(elementsBruts, dimension);
    std::vector<const Valeur*> sources;
    for (const auto& e : elementsBruts) sources.push_back(&e);
    if (!classe64(r.classe) || !sourceEntiers64(sources)) return r;
    std::vector<Valeur> ombres;
    std::vector<double> premiers;
    double premier = 1;
    for (const auto& e : elementsBruts) {
        premiers.push_back(premier);
        ombres.push_back(ombre(e, premier));
        premier += (double)e.nelem();
    }
    reporterEntiers64(r, concatenerBrut(ombres, dimension), sources, premiers);
    return r;
}

static Valeur concatenerBrut(const std::vector<Valeur>& elementsBruts, int dimension) {
    std::vector<Valeur> elements;
    bool texteEcarte = false;
    for (const auto& e : elementsBruts) {
        // MATLAB n'ignore dans une concatenation que le vide « [] », celui
        // dont toutes les dimensions sont nulles. Un 1x0 garde sa ligne :
        // c'est ce qui fait de [zeros(1,0), zeros(1,0)] un 1x0 et non un
        // 0x0 — et c'est ce dont vit l'algebre des modeles sans etat, ou
        // les matrices B et C ont zero colonne mais bien des lignes.
        // MATLAB ecarte le vide « [] » — celui dont toutes les dimensions
        // sont nulles —, quelle qu'en soit la classe : [{} ; {'a'}] vaut
        // {'a'}. Un 1x0, lui, garde sa ligne.
        if (e.nelem() == 0) {
            bool toutesNulles = true;
            for (int d : e.dims)
                if (d != 0) toutesNulles = false;
            if (toutesNulles) {
                texteEcarte = texteEcarte || e.classe == Classe::Caractere;
                continue;
            }
        }
        elements.push_back(e);
    }
    // Un vide écarté ne donne pas d'élément, mais un texte vide donne sa
    // classe : « character » avec un texte ou un nombre rend « character »,
    // un logique ne se convertit pas (page « Valid Combinations of Text and
    // Numeric Datatypes »). ['' ''] et ['' 65] sont des textes.
    auto nombre = [](Classe c) {
        return c == Classe::Double || c == Classe::Simple || classeEntiere(c);
    };
    if (elements.empty()) {
        for (const auto& e : elementsBruts)
            if (e.classe == Classe::Cellule) return Valeur::celluleDims({0, 0});
        Valeur r = Valeur::vide();
        const Classe commune = classeConcat(elementsBruts);
        if (commune == Classe::Caractere || nombre(commune)) r.classe = commune;
        return r;
    }
    if (texteEcarte && nombre(classeConcat(elements)))
        for (auto& e : elements) e = convertirPour(e, Classe::Caractere);
    // Dès qu'un opérande a des éléments, MATLAB omet les vides, quelles
    // que soient leurs dimensions : [ones(2,1); zeros(1,0)] est la
    // colonne. Les 1x0 ne comptent que quand tout est vide.
    bool unNonVide = false;
    for (const auto& e : elements)
        if (e.nelem() > 0) unNonVide = true;
    bool tousVides = !unNonVide;
    if (unNonVide && elements.size() > 1) {
        std::vector<Valeur> pleins;
        for (const auto& e : elements)
            if (e.nelem() > 0) pleins.push_back(e);
        if (pleins.size() != elements.size()) {
            Classe cibleTous = classeConcat(elements);
            elements.swap(pleins);
            if (elements.size() == 1 && elements[0].classe != Classe::Chaine)
                return convertirPour(elements[0], cibleTous);
        }
    }
    if (elements.size() == 1 && elements[0].classe != Classe::Chaine) {
        Classe cible = classeConcat(elements);
        return convertirPour(elements[0], cible);
    }
    Classe cible = classeConcat(elements);
    std::vector<Valeur> conv;
    conv.reserve(elements.size());
    for (const auto& e : elements) conv.push_back(convertirPour(e, cible));

    // Dimensions du résultat.
    std::size_t nd = 2;
    for (const auto& e : conv) nd = std::max(nd, e.dims.size());
    nd = std::max(nd, (std::size_t)dimension + 1);
    Dims rd(nd, 1);
    for (std::size_t i = 0; i < nd; ++i) {
        if ((int)i == dimension) continue;
        int taille = -1;
        for (const auto& e : conv) {
            int t = i < e.dims.size() ? e.dims[i] : 1;
            if (taille < 0) taille = t;
            else if (taille != t) {
                if (cible == Classe::Caractere && dimension == 0 && i == 1) {
                    taille = std::max(taille, t);  // char : complété par des blancs
                } else if (tousVides) {
                    // Que des vides, de tailles incompatibles : MATLAB rend
                    // un 0x0 (documentation de vertcat).
                    Valeur r = Valeur::vide();
                    r.classe = cible;
                    if (cible == Classe::Cellule) return Valeur::celluleDims({0, 0});
                    return r;
                } else {
                    erreur("MATLAB:catenate:dimensionMismatch",
                           dimension == 0
                               ? "Dimensions of arrays being concatenated are not consistent."
                               : "Dimensions of arrays being concatenated are not consistent.");
                }
            }
        }
        rd[i] = taille < 0 ? 0 : taille;
    }
    int total = 0;
    for (const auto& e : conv) total += (dimension < (int)e.dims.size()) ? e.dims[dimension] : 1;
    rd[dimension] = total;

    Valeur r;
    r.classe = cible;
    // Le nom de classe vient du premier element qui en porte un : « [] »
    // en tete d'une concatenation ne doit pas l'effacer. Deux poignees
    // graphiques de sortes differentes se reunissent sous le nom commun,
    // comme MATLAB les reunit.
    for (const auto& e : conv)
        if (!e.nomObjet.empty()) { r.nomObjet = e.nomObjet; break; }
    // Chaque élément d'un tableau mêlé garde sa classe dans un champ caché :
    // « x = [f; b] » puis « delete(x(2)) » doit supprimer le bouton, non la
    // figure dont le tableau porterait sinon le nom.
    bool graphiqueMele = false;
    if (cible == Classe::Objet && !r.nomObjet.empty()) {
        auto famille = [](const std::string& nom) {
            return nom.rfind("matlab.graphics.", 0) == 0 || nom.rfind("matlab.ui.", 0) == 0;
        };
        for (const auto& e : conv) {
            if (e.nomObjet.empty() || e.nomObjet == r.nomObjet) continue;
            if (famille(r.nomObjet) && famille(e.nomObjet) && estPoigneeGraphique(e)) {
                r.nomObjet = "matlab.graphics.Graphics";
                graphiqueMele = true;
                break;
            }
        }
    }
    if (graphiqueMele) {
        for (auto& e : conv) {
            if (e.nomObjet.empty() || e.aChamp("ClasseElement")) continue;
            const std::string propre = e.nomObjet;
            for (std::size_t k = 0; k < e.nelem(); ++k)
                e.poserChamp("ClasseElement", Valeur::texte(propre), k);
        }
    }
    r.dims = rd;
    std::size_t n = produitDims(rd);
    switch (cible) {
        case Classe::Cellule: r.cellules.assign(n, Valeur::vide()); break;
        case Classe::Chaine: r.chaines.assign(n, std::string()); break;
        case Classe::Structure:
        case Classe::Objet: {
            r.st = std::make_shared<ChampsStructure>();
            for (const auto& e : conv)
                if (cible == Classe::Objet && e.poigneeObjet) r.poigneeObjet = true;
            if (r.poigneeObjet) r.cellules.assign(n, Valeur::vide());
            for (const auto& e : conv)
                for (const auto& nom : e.champs())
                    if (!r.st->champs.count(nom)) {
                        r.st->ordre.push_back(nom);
                        r.st->champs[nom] = std::vector<Valeur>(n, Valeur::vide());
                    }
            break;
        }
        case Classe::Fonction: r.fn = conv[0].fn; r.dims = {1, 1}; return r;
        default:
            r.re.assign(n, cible == Classe::Caractere ? 32.0 : 0.0);
            for (const auto& e : conv)
                if (e.estComplexe()) { r.im.assign(n, 0.0); break; }
            break;
    }

    // Recopie bloc par bloc.
    std::vector<std::size_t> pas(nd, 1);
    for (std::size_t i = 1; i < nd; ++i) pas[i] = pas[i - 1] * (std::size_t)rd[i - 1];
    int decalage = 0;
    for (const auto& e : conv) {
        Dims ed = e.dims;
        ed.resize(std::max(ed.size(), nd), 1);
        std::size_t ne = e.nelem();
        for (std::size_t k = 0; k < ne; ++k) {
            std::size_t reste = k, cible_i = 0;
            for (std::size_t i = 0; i < nd; ++i) {
                std::size_t coord = reste % (std::size_t)std::max(1, ed[i]);
                reste /= (std::size_t)std::max(1, ed[i]);
                if ((int)i == dimension) coord += (std::size_t)decalage;
                cible_i += coord * pas[i];
            }
            switch (cible) {
                case Classe::Cellule: r.cellules[cible_i] = e.cellules[k]; break;
                case Classe::Chaine: r.chaines[cible_i] = e.chaines[k]; break;
                case Classe::Structure:
                case Classe::Objet:
                    if (r.poigneeObjet) {
                        r.cellules[cible_i] = e.poigneeA(k);
                        break;
                    }
                    for (auto& kv : r.st->champs)
                        kv.second[cible_i] = e.aChamp(kv.first) ? e.champ(kv.first, k)
                                                                : Valeur::vide();
                    break;
                default:
                    r.re[cible_i] = e.re[k];
                    if (!r.im.empty()) r.im[cible_i] = e.im.empty() ? 0.0 : e.im[k];
                    break;
            }
        }
        decalage += (dimension < (int)ed.size()) ? ed[dimension] : 1;
    }
    r.simplifierPoignees();
    r.normaliserDims();
    return r;
}

Valeur concatenerRangees(const std::vector<std::vector<Valeur>>& rangees) {
    std::vector<Valeur> lignes;
    for (const auto& r : rangees) {
        if (r.empty()) continue;
        lignes.push_back(concatener(r, 1));  // horzcat
    }
    if (lignes.empty()) return Valeur::vide();
    return concatener(lignes, 0);  // vertcat
}

Valeur celluleDepuisRangees(const std::vector<std::vector<Valeur>>& rangees) {
    // Dans « { } », chaque élément occupe une case, y compris s'il est
    // lui-même une cellule : « {c, 1} » fabrique une cellule de deux cases
    // dont la première contient c. C'est « [c, {1}] » qui concatène.
    std::vector<Valeur> lignes;
    for (const auto& r : rangees) {
        std::vector<Valeur> cases;
        for (const auto& e : r) {
            Valeur c = Valeur::celluleDims({1, 1});
            c.cellules[0] = e;
            cases.push_back(c);
        }
        if (!cases.empty()) lignes.push_back(concatener(cases, 1));
    }
    if (lignes.empty()) return Valeur::celluleDims({0, 0});
    return concatener(lignes, 0);
}

Valeur reshaperVers(const Valeur& v, const Dims& d) {
    Valeur r = v;
    if (produitDims(d) != v.nelem())
        erreur("MATLAB:getReshapeDims:notSameNumel",
               formater("To RESHAPE the number of elements must not change."));
    r.dims = d;
    r.normaliserDims();
    return r;
}

Valeur permuterDims(const Valeur& v, const std::vector<int>& ordre) {
    std::size_t nd = std::max(v.dims.size(), ordre.size());
    Dims src = v.dims;
    src.resize(nd, 1);
    Dims rd(nd, 1);
    for (std::size_t i = 0; i < ordre.size(); ++i) rd[i] = src[(std::size_t)ordre[i]];
    Valeur r = v;
    r.dims = rd;
    std::size_t n = v.nelem();
    std::vector<std::size_t> pasSrc(nd, 1);
    for (std::size_t i = 1; i < nd; ++i) pasSrc[i] = pasSrc[i - 1] * (std::size_t)src[i - 1];
    if (v.classe == Classe::Cellule) r.cellules.assign(n, Valeur::vide());
    else if (v.classe == Classe::Chaine) r.chaines.assign(n, std::string());
    else {
        r.re.assign(n, 0.0);
        if (!v.im.empty()) r.im.assign(n, 0.0);
    }
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t reste = k, isrc = 0;
        for (std::size_t i = 0; i < nd; ++i) {
            std::size_t coord = reste % (std::size_t)std::max(1, rd[i]);
            reste /= (std::size_t)std::max(1, rd[i]);
            isrc += coord * pasSrc[(std::size_t)ordre[i]];
        }
        if (v.classe == Classe::Cellule) r.cellules[k] = v.cellules[isrc];
        else if (v.classe == Classe::Chaine) r.chaines[k] = v.chaines[isrc];
        else {
            r.re[k] = v.re[isrc];
            if (!r.im.empty()) r.im[k] = v.im[isrc];
        }
    }
    r.normaliserDims();
    return r;
}

}  // namespace matlibre
