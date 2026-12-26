#include "matlibre/TexteNombres.h"
#include "matlibre/Valeur.h"

#include "matlibre/Creux.h"
#include "matlibre/Entiers64.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "matlibre/Erreur.h"
#include "matlibre/Unites.h"

namespace matlibre {

const char* nomClasse(Classe c) {
    switch (c) {
        case Classe::Double: return "double";
        case Classe::Simple: return "single";
        case Classe::Logique: return "logical";
        case Classe::Caractere: return "char";
        case Classe::Chaine: return "string";
        case Classe::Cellule: return "cell";
        case Classe::Structure: return "struct";
        case Classe::Fonction: return "function_handle";
        case Classe::Objet: return "object";
        case Classe::Int8: return "int8";
        case Classe::Int16: return "int16";
        case Classe::Int32: return "int32";
        case Classe::Int64: return "int64";
        case Classe::UInt8: return "uint8";
        case Classe::UInt16: return "uint16";
        case Classe::UInt32: return "uint32";
        case Classe::UInt64: return "uint64";
    }
    return "double";
}

bool classeEntiere(Classe c) {
    switch (c) {
        case Classe::Int8: case Classe::Int16: case Classe::Int32: case Classe::Int64:
        case Classe::UInt8: case Classe::UInt16: case Classe::UInt32: case Classe::UInt64:
            return true;
        default: return false;
    }
}

bool classeNumerique(Classe c) {
    return c == Classe::Double || c == Classe::Simple || classeEntiere(c);
}

double borneBasse(Classe c) {
    switch (c) {
        case Classe::Int8: return -128.0;
        case Classe::Int16: return -32768.0;
        case Classe::Int32: return -2147483648.0;
        case Classe::Int64: return -9223372036854775808.0;
        default: return 0.0;
    }
}

double borneHaute(Classe c) {
    switch (c) {
        case Classe::Int8: return 127.0;
        case Classe::Int16: return 32767.0;
        case Classe::Int32: return 2147483647.0;
        case Classe::Int64: return 9223372036854775807.0;
        case Classe::UInt8: return 255.0;
        case Classe::UInt16: return 65535.0;
        case Classe::UInt32: return 4294967295.0;
        case Classe::UInt64: return 18446744073709551615.0;
        default: return 0.0;
    }
}

double saturer(double v, Classe c) {
    if (!classeEntiere(c)) {
        if (c == Classe::Simple) return (double)(float)v;
        return v;
    }
    if (std::isnan(v)) return 0.0;
    double r = (v < 0) ? -std::floor(-v + 0.5) : std::floor(v + 0.5);
    // MATLAB arrondit au plus loin de zéro pour les demi-entiers : c'est ce
    // que fait floor(|v|+0.5) ci-dessus.
    double lo = borneBasse(c), hi = borneHaute(c);
    if (r < lo) return lo;
    if (r > hi) return hi;
    return r;
}

// « Rounds nonintegers toward zero », « Treats values less than 0 as 0 »,
// « Treats values greater than 65535 as 65535 » (page de char).
double codeCaractere(double x) {
    return std::isnan(x) ? 0.0 : std::clamp(std::trunc(x), 0.0, 65535.0);
}

std::size_t produitDims(const Dims& d) {
    std::size_t n = 1;
    for (int x : d) {
        if (x < 0) return 0;
        n *= (std::size_t)x;
    }
    return d.empty() ? 0 : n;
}

Dims dimsDe(int l, int c) { return Dims{l, c}; }

bool memeDims(const Dims& a, const Dims& b) {
    Dims x = a, y = b;
    while (x.size() > 2 && x.back() == 1) x.pop_back();
    while (y.size() > 2 && y.back() == 1) y.pop_back();
    return x == y;
}

std::string texteDims(const Dims& d) {
    std::string s;
    for (std::size_t i = 0; i < d.size(); ++i) {
        if (i) s += "x";
        s += std::to_string(d[i]);
    }
    return s;
}

// ---------------------------------------------------------------- fabriques

Valeur Valeur::scalaire(double v) {
    Valeur x;
    x.dims = {1, 1};
    x.re = {v};
    return x;
}

Valeur Valeur::complexe(double r, double i) {
    Valeur x;
    x.dims = {1, 1};
    x.re = {r};
    x.im = {i};
    return x;
}

Valeur Valeur::booleen(bool b) {
    Valeur x;
    x.classe = Classe::Logique;
    x.dims = {1, 1};
    x.re = {b ? 1.0 : 0.0};
    return x;
}

Valeur Valeur::vide() {
    Valeur x;
    x.dims = {0, 0};
    return x;
}

Valeur Valeur::videClasse(Classe c) {
    Valeur x;
    x.classe = c;
    x.dims = {0, 0};
    if (c == Classe::Structure) x.st = std::make_shared<ChampsStructure>();
    return x;
}

Valeur Valeur::texte(const std::string& s) {
    Valeur x;
    x.classe = Classe::Caractere;
    if (!estAscii(s)) return texteUnites(versUnites(s));
    x.dims = {s.empty() ? 0 : 1, (int)s.size()};
    x.re.reserve(s.size());
    for (unsigned char c : s) x.re.push_back((double)c);
    return x;
}

Valeur Valeur::chaine(const std::string& s) {
    Valeur x;
    x.classe = Classe::Chaine;
    x.dims = {1, 1};
    x.chaines = {s};
    return x;
}

Valeur Valeur::matrice(int l, int c, double remplissage) {
    Valeur x;
    x.dims = {l, c};
    x.re.assign((std::size_t)std::max(0, l) * (std::size_t)std::max(0, c), remplissage);
    return x;
}

Valeur Valeur::matriceDims(const Dims& d, double remplissage) {
    Valeur x;
    x.dims = d.empty() ? Dims{0, 0} : d;
    x.re.assign(produitDims(x.dims), remplissage);
    return x;
}

Valeur Valeur::ligne(const std::vector<double>& v) {
    Valeur x;
    x.dims = {v.empty() ? 0 : 1, (int)v.size()};
    x.re = v;
    return x;
}

Valeur Valeur::colonne(const std::vector<double>& v) {
    Valeur x;
    x.dims = {(int)v.size(), v.empty() ? 0 : 1};
    x.re = v;
    return x;
}

Valeur Valeur::celluleDims(const Dims& d) {
    Valeur x;
    x.classe = Classe::Cellule;
    x.dims = d.empty() ? Dims{0, 0} : d;
    x.cellules.assign(produitDims(x.dims), Valeur::vide());
    return x;
}

Valeur Valeur::celluleLigne(const std::vector<Valeur>& v) {
    Valeur x;
    x.classe = Classe::Cellule;
    x.dims = {v.empty() ? 0 : 1, (int)v.size()};
    x.cellules = v;
    return x;
}

Valeur Valeur::structureVide() {
    Valeur x;
    x.classe = Classe::Structure;
    x.dims = {1, 1};
    x.st = std::make_shared<ChampsStructure>();
    return x;
}

Valeur Valeur::poignee(std::shared_ptr<Fonction> f) {
    Valeur x;
    x.classe = Classe::Fonction;
    x.dims = {1, 1};
    x.fn = std::move(f);
    return x;
}

// ------------------------------------------------------------ interrogation

std::size_t Valeur::nelem() const {
    if (classe == Classe::Structure || classe == Classe::Objet) return produitDims(dims);
    return produitDims(dims);
}

int Valeur::ncolonnes() const {
    if (dims.size() < 2) return 0;
    std::size_t n = 1;
    for (std::size_t i = 1; i < dims.size(); ++i) n *= (std::size_t)dims[i];
    return (int)n;
}

bool Valeur::estVecteur() const {
    return dims.size() == 2 && (dims[0] == 1 || dims[1] == 1) && nelem() >= 1;
}

double Valeur::scal() const {
    if (classe == Classe::Chaine) {
        if (chaines.empty()) erreur("MATLAB:badsubscript", "Index exceeds array bounds.");
        std::complex<double> z;
        return nombreDeTexte(chaines[0], z) ? z.real() : std::nan("");
    }
    // Un creux range ses nombres dans « creux », et rien dans « re ».
    if (creux && nelem() > 0) return elementCreux(*this, 0, 0);
    if (re.empty()) erreur("MATLAB:badsubscript", "Index exceeds the number of array elements.");
    return re[0];
}

double Valeur::scalIm() const {
    if (creux && nelem() > 0) return denseDepuisCreux(*this).scalIm();
    return im.empty() ? 0.0 : im[0];
}

bool Valeur::vrai() const {
    if (classe == Classe::Cellule)
        erreur("MATLAB:invalidConversion",
               "Conversion to logical from cell is not possible.");
    if (classe == Classe::Chaine) {
        if (chaines.empty()) return false;
        for (const auto& s : chaines)
            if (s.empty()) return false;
        return true;
    }
    if (creux) {
        // un seul zéro, qu'un creux ne range pas, suffit à dire faux
        if (creux->valeur.empty() || creux->valeur.size() < nelem()) return false;
        return denseDepuisCreux(*this).vrai();
    }
    if (re.empty()) return false;
    for (std::size_t i = 0; i < re.size(); ++i) {
        double m = re[i];
        double mi = im.empty() ? 0.0 : im[i];
        if (m == 0.0 && mi == 0.0) return false;
        if (std::isnan(m)) return false;
    }
    return true;
}

std::string Valeur::versTexte() const {
    if (classe == Classe::Chaine) return chaines.empty() ? std::string() : chaines[0];
    std::string s;
    s.reserve(re.size());
    for (double d : re) {
        if (d >= 128) return versUtf8(unitesDe(*this));
        s.push_back((char)(int)d);
    }
    return s;
}

void Arguments::manquant() {
    erreur("MATLAB:minrhs", "Not enough input arguments.");
}

std::string Valeur::classeNom() const {
    if (classe == Classe::Objet) return nomObjet;
    return nomClasse(classe);
}

void Valeur::compacter() {
    if (im.empty()) return;
    for (double v : im)
        if (v != 0.0) return;
    im.clear();
}

void Valeur::normaliserDims() {
    while (dims.size() > 2 && dims.back() == 1) dims.pop_back();
    if (dims.size() < 2) dims.resize(2, 1);
}

void Valeur::redimensionner(const Dims& d) {
    dims = d;
    normaliserDims();
}

void Valeur::assurerImaginaire() {
    if (im.size() != re.size()) im.assign(re.size(), 0.0);
}

void Valeur::assurerTaille(std::size_t n) {
    if (re.size() < n) re.resize(n, 0.0);
    if (!im.empty() && im.size() < n) im.resize(n, 0.0);
}

void Valeur::versTableauPoignees() {
    if (classe != Classe::Objet || !poigneeObjet || !cellules.empty() || nelem() != 1) return;
    Valeur element = *this;
    element.dims = {1, 1};
    cellules.assign(1, std::move(element));
    st = std::make_shared<ChampsStructure>();
}

void Valeur::simplifierPoignees() {
    if (!tableauPoignees() || cellules.size() != 1 || cellules[0].classe != Classe::Objet) return;
    Valeur element = cellules[0];
    *this = std::move(element);
}

Valeur Valeur::enColonnes() const {
    Valeur r = *this;
    r.poigneeObjet = false;
    r.cellules.clear();
    if (!tableauPoignees()) {
        if (st) {
            r.st = std::make_shared<ChampsStructure>(*st);
            r.st->suppression = ChampsStructure::Suppression::Non;
        }
        return r;
    }
    r.st = std::make_shared<ChampsStructure>();
    const std::size_t n = cellules.size();
    for (const auto& e : cellules)
        for (const auto& nom : e.champs())
            if (!r.st->champs.count(nom)) {
                r.st->ordre.push_back(nom);
                r.st->champs[nom] = std::vector<Valeur>(n, Valeur::vide());
            }
    for (std::size_t k = 0; k < n; ++k)
        for (const auto& nom : cellules[k].champs())
            r.st->champs[nom][k] = cellules[k].champ(nom, 0);
    return r;
}

const std::vector<std::string>& Valeur::champs() const {
    static const std::vector<std::string> vide;
    if (tableauPoignees()) return cellules[0].champs();
    return st ? st->ordre : vide;
}

bool Valeur::aChamp(const std::string& nom) const {
    if (tableauPoignees()) return cellules[0].aChamp(nom);
    return st && st->champs.count(nom) > 0;
}

Valeur Valeur::champ(const std::string& nom, std::size_t idx) const {
    if (tableauPoignees())
        return idx < cellules.size() ? cellules[idx].champ(nom, 0) : Valeur::vide();
    if (!st) erreur("MATLAB:nonStrucReference", "Field reference on a non-structure.");
    auto it = st->champs.find(nom);
    if (it == st->champs.end())
        erreur("MATLAB:nonExistentField",
               "Unrecognized field name \"" + nom + "\".");
    if (idx >= it->second.size()) return Valeur::vide();
    return it->second[idx];
}

void Valeur::detacherStructure() {
    if (!st) {
        st = std::make_shared<ChampsStructure>();
        return;
    }
    // Une classe « handle » partage son état : ses copies doivent voir la
    // modification, on ne détache donc pas.
    if (poigneeObjet) return;
    if (st.use_count() > 1) st = std::make_shared<ChampsStructure>(*st);
}

void Valeur::poserChamp(const std::string& nom, Valeur v, std::size_t idx) {
    if (tableauPoignees() && idx < cellules.size()) {
        cellules[idx].poserChamp(nom, std::move(v), 0);
        return;
    }
    detacherStructure();
    if (classe != Classe::Objet) classe = Classe::Structure;
    if (produitDims(dims) == 0) dims = {1, 1};
    std::size_t n = produitDims(dims);
    if (idx >= n) {
        n = idx + 1;
        dims = {1, (int)n};
        for (auto& kv : st->champs) kv.second.resize(n, Valeur::vide());
    }
    auto it = st->champs.find(nom);
    if (it == st->champs.end()) {
        st->ordre.push_back(nom);
        st->champs[nom] = std::vector<Valeur>(n, Valeur::vide());
        it = st->champs.find(nom);
    }
    if (it->second.size() < n) it->second.resize(n, Valeur::vide());
    it->second[idx] = std::move(v);
}

void Valeur::retirerChamp(const std::string& nom) {
    if (!st) return;
    detacherStructure();
    st->champs.erase(nom);
    st->ordre.erase(std::remove(st->ordre.begin(), st->ordre.end(), nom), st->ordre.end());
}

Valeur versDouble(const Valeur& v) {
    // Une cellule, une structure, un objet ou une poignee ne portent aucun
    // nombre. Leur poser la classe « double » fabriquait une valeur dont
    // « nelem » annonce des elements que « re » n'a pas : la premiere
    // lecture sortait du tableau, et le programme tombait — parfois plus
    // tard, ailleurs. MATLAB refuse la conversion, en nommant les deux
    // classes.
    // Une figure, seule, se convertit en son numéro, comme dans MATLAB :
    // « double(gcf) » rend 1, ce qu'emploient les programmes d'avant R2014b.
    if (v.classe == Classe::Objet && v.nomObjet == "matlab.ui.Figure" &&
        v.aChamp("NumeroFigure")) {
        Valeur r = Valeur::matrice(v.dims.empty() ? 1 : v.dims[0], 1);
        r.dims = v.dims;
        r.re.assign(v.nelem(), 0.0);
        for (std::size_t k = 0; k < v.nelem(); ++k) r.re[k] = v.champ("NumeroFigure", k).scal();
        return r;
    }
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Objet || v.classe == Classe::Fonction)
        erreur("MATLAB:invalidConversion",
               "Conversion to double from " + v.classeNom() + " is not possible.");
    Valeur r = v;
    if (r.classe == Classe::Chaine) {
        Valeur t = Valeur::texte(r.chaines.empty() ? std::string() : r.chaines[0]);
        r = t;
    }
    r.classe = Classe::Double;
    r.chaines.clear();
    return r;
}

Valeur appliquerClasse(Valeur v, Classe c) {
    // int64 et uint64 : les valeurs exactes, tirées de celles de la source
    // si elle en porte, de ses doubles sinon — sans repasser par un double
    // pour les bornes, que 2^63 - 1 déborde.
    if (classe64(c) && v.im.empty() && classeNumerique(v.classe) &&
        v.classe != Classe::Logique) {
        std::vector<Int128> exacts(v.re.size());
        for (std::size_t k = 0; k < exacts.size(); ++k)
            exacts[k] = classeEntiere(v.classe) ? saturer128(entierExact(v, k), c)
                                                : depuisDouble(v.re[k], c);
        Valeur r = valeurEntiers64(c, v.dims, exacts);
        return r;
    }
    if (c == Classe::Logique) {
        for (auto& x : v.re) x = (x != 0.0) ? 1.0 : 0.0;
        v.im.clear();
    } else if (classeEntiere(c) || c == Classe::Simple) {
        for (auto& x : v.re) x = saturer(x, c);
        if (classeEntiere(c)) v.im.clear();
        else for (auto& x : v.im) x = saturer(x, c);
    } else if (c == Classe::Caractere && v.classe != Classe::Caractere) {
        for (auto& x : v.re) x = codeCaractere(x);
        v.im.clear();
    }
    v.classe = c;
    return v;
}

}  // namespace matlibre
