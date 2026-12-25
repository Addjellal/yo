// Json.cpp — jsondecode et jsonencode.
//
// Les deux suivent la table de conversion de leur page MathWorks (section
// « Algorithms »). Le texte est lu et écrit octet par octet : une chaîne
// JSON est de l'UTF-8, comme les « char » de MatLibre.
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Pile.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

// ------------------------------------------------------------- la lecture

// Un élément lu : sa valeur, et ce que JSON en disait. Un tableau décide de
// sa forme d'après le genre de ses éléments, que leur valeur ne dit plus
// (un « null » et un tableau vide rendent tous deux []).
struct ElementJson {
    enum Genre { Nombre, Booleen, Nul, Texte, Objet, Tableau } genre = Nul;
    Valeur v;
    // Un tableau qui ne porte que des « null » : à côté de tableaux de
    // nombres, chacun y vaut NaN.
    std::size_t nuls = 0;
};

class LecteurJson {
public:
    LecteurJson(Interpreteur& it, const std::string& texte)
        : it_(it), t_(texte.data()), n_(texte.size()) {}

    Valeur lire() {
        blancs();
        ElementJson e = valeur();
        blancs();
        if (p_ < n_) refuser("MATLAB:json:ExpectedEOF", "unexpected text after the JSON value");
        return std::move(e.v);
    }

private:
    Interpreteur& it_;
    const char* t_;
    std::size_t n_;
    std::size_t p_ = 0;
    // Les noms de champs déjà rendus valides : un tableau d'objets répète
    // les mêmes à chaque élément.
    std::map<std::string, std::string> nomsValides_;

    [[noreturn]] void refuser(const char* identifiant, const std::string& quoi) const {
        std::size_t ligne = 1, colonne = 1;
        for (std::size_t k = 0; k < p_ && k < n_; ++k) {
            if (t_[k] == '\n') {
                ++ligne;
                colonne = 1;
            } else {
                ++colonne;
            }
        }
        erreur(identifiant, "JSON syntax error at line " + std::to_string(ligne) + ", column " +
                                std::to_string(colonne) + " (character " +
                                std::to_string(p_ + 1) + "): " + quoi + ".");
    }

    void blancs() {
        while (p_ < n_ && (t_[p_] == ' ' || t_[p_] == '\t' || t_[p_] == '\n' || t_[p_] == '\r'))
            ++p_;
    }

    bool mot(const char* m) {
        const std::size_t l = std::strlen(m);
        if (n_ - p_ < l || std::memcmp(t_ + p_, m, l) != 0) return false;
        // « nullement » n'est pas « null » suivi d'autre chose.
        if (p_ + l < n_ && (std::isalnum((unsigned char)t_[p_ + l]) || t_[p_ + l] == '_'))
            return false;
        p_ += l;
        return true;
    }

    ElementJson valeur() {
        if (p_ >= n_) refuser("MATLAB:json:UnexpectedEOF", "unexpected end of text");
        ElementJson e;
        double x = 0;
        switch (t_[p_]) {
            case '{':
                e.genre = ElementJson::Objet;
                e.v = objet();
                return e;
            case '[':
                return tableau();
            case '"':
                e.genre = ElementJson::Texte;
                e.v = Valeur::texte(chaine());
                return e;
            case 't':
                if (!mot("true")) break;
                e.genre = ElementJson::Booleen;
                e.v = Valeur::booleen(true);
                return e;
            case 'f':
                if (!mot("false")) break;
                e.genre = ElementJson::Booleen;
                e.v = Valeur::booleen(false);
                return e;
            case 'n':
                if (!mot("null")) break;
                e.v = Valeur::vide();
                return e;
            default:
                break;
        }
        if (nombre(x)) {
            e.genre = ElementJson::Nombre;
            e.v = Valeur::scalaire(x);
            return e;
        }
        refuser("MATLAB:json:ExpectedValue", "expected a value");
    }

    // Un nombre, ou l'un des trois littéraux que jsonencode écrit avec
    // 'ConvertInfAndNaN' à faux. Rend faux, sans avancer, si le texte n'en
    // commence pas un.
    bool nombre(double& x) {
        const char c = t_[p_];
        if (c == 'N' && mot("NaN")) {
            x = std::numeric_limits<double>::quiet_NaN();
            return true;
        }
        if (c == 'I' && mot("Infinity")) {
            x = std::numeric_limits<double>::infinity();
            return true;
        }
        if (c != '-' && !(c >= '0' && c <= '9')) return false;
        const std::size_t debut = p_;
        const bool moins = c == '-';
        if (moins) ++p_;
        if (moins && p_ < n_ && t_[p_] == 'I' && mot("Infinity")) {
            x = -std::numeric_limits<double>::infinity();
            return true;
        }
        auto chiffre = [this] { return p_ < n_ && t_[p_] >= '0' && t_[p_] <= '9'; };
        if (!chiffre()) refuser("MATLAB:json:BadNumber", "expected a digit");
        std::uint64_t mantisse = 0;
        int chiffres = 0;      // significatifs
        int exposant = 0;
        auto prendre = [&] {
            if (mantisse != 0 || t_[p_] != '0') ++chiffres;
            if (chiffres <= 19) mantisse = mantisse * 10 + (std::uint64_t)(t_[p_] - '0');
            ++p_;
        };
        if (t_[p_] == '0') {
            ++p_;
            if (chiffre()) refuser("MATLAB:json:BadNumber", "a number cannot start with 0");
        } else {
            while (chiffre()) prendre();
        }
        if (p_ < n_ && t_[p_] == '.') {
            ++p_;
            if (!chiffre()) refuser("MATLAB:json:BadNumber", "expected a digit after '.'");
            while (chiffre()) {
                prendre();
                --exposant;
            }
        }
        if (p_ < n_ && (t_[p_] == 'e' || t_[p_] == 'E')) {
            ++p_;
            bool negatif = false;
            if (p_ < n_ && (t_[p_] == '+' || t_[p_] == '-')) negatif = t_[p_++] == '-';
            if (!chiffre()) refuser("MATLAB:json:BadNumber", "expected a digit in the exponent");
            int e = 0;
            while (chiffre()) {
                if (e < 100000) e = e * 10 + (t_[p_] - '0');
                ++p_;
            }
            exposant += negatif ? -e : e;
        }
        // Une mantisse que le double tient et une puissance de dix exacte :
        // une seule opération, donc un seul arrondi, le bon. Sinon, strtod.
        static const double puissances[] = {1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,
                                            1e8,  1e9,  1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
                                            1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
        if (chiffres <= 19 && mantisse <= (std::uint64_t(1) << 53) && exposant >= -22 &&
            exposant <= 22) {
            x = (double)mantisse;
            if (exposant < 0) x /= puissances[-exposant];
            else x *= puissances[exposant];
            if (moins) x = -x;
        } else {
            x = std::strtod(std::string(t_ + debut, p_ - debut).c_str(), nullptr);
        }
        return true;
    }

    unsigned quatreHexa() {
        unsigned code = 0;
        for (int k = 0; k < 4; ++k, ++p_) {
            const char c = p_ < n_ ? t_[p_] : '\0';
            if (!std::isxdigit((unsigned char)c))
                refuser("MATLAB:json:BadEscape", "'\\u' must be followed by four hexadecimal digits");
            code = code * 16 + (unsigned)(c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
        }
        return code;
    }

    static void utf8(std::string& s, unsigned code) {
        if (code < 0x80) {
            s += (char)code;
        } else if (code < 0x800) {
            s += (char)(0xC0 | (code >> 6));
            s += (char)(0x80 | (code & 0x3F));
        } else if (code < 0x10000) {
            s += (char)(0xE0 | (code >> 12));
            s += (char)(0x80 | ((code >> 6) & 0x3F));
            s += (char)(0x80 | (code & 0x3F));
        } else {
            s += (char)(0xF0 | (code >> 18));
            s += (char)(0x80 | ((code >> 12) & 0x3F));
            s += (char)(0x80 | ((code >> 6) & 0x3F));
            s += (char)(0x80 | (code & 0x3F));
        }
    }

    // Une chaîne, guillemets compris dans le texte lu.
    std::string chaine() {
        ++p_;
        std::string s;
        while (true) {
            const std::size_t debut = p_;
            while (p_ < n_ && t_[p_] != '"' && t_[p_] != '\\') ++p_;
            s.append(t_ + debut, p_ - debut);
            if (p_ >= n_) refuser("MATLAB:json:UnterminatedString", "unterminated string");
            if (t_[p_++] == '"') return s;
            const char c = p_ < n_ ? t_[p_++] : '\0';
            switch (c) {
                case '"': case '\\': case '/': s += c; break;
                case 'b': s += '\b'; break;
                case 'f': s += '\f'; break;
                case 'n': s += '\n'; break;
                case 'r': s += '\r'; break;
                case 't': s += '\t'; break;
                case 'u': {
                    unsigned code = quatreHexa();
                    // Au-delà de U+FFFF, JSON écrit deux moitiés. Une
                    // moitié seule ne désigne aucun caractère : U+FFFD.
                    if (code >= 0xD800 && code < 0xDC00 && n_ - p_ >= 6 && t_[p_] == '\\' &&
                        t_[p_ + 1] == 'u') {
                        const std::size_t retour = p_;
                        p_ += 2;
                        const unsigned bas = quatreHexa();
                        if (bas >= 0xDC00 && bas < 0xE000)
                            code = 0x10000 + ((code - 0xD800) << 10) + (bas - 0xDC00);
                        else
                            p_ = retour;
                    }
                    if (code >= 0xD800 && code < 0xE000) code = 0xFFFD;
                    utf8(s, code);
                    break;
                }
                default:
                    --p_;
                    refuser("MATLAB:json:BadEscape", "invalid escape sequence");
            }
        }
    }

    const std::string& nomValide(const std::string& nom) {
        auto deja = nomsValides_.find(nom);
        if (deja != nomsValides_.end()) return deja->second;
        return nomsValides_[nom] = rendreNomValide(nom);
    }

    Valeur objet() {
        exigerPile(it_.profondeur());
        Valeur s = Valeur::structureVide();
        std::map<std::string, std::string> champs;   // le champ de chaque nom lu
        ++p_;
        blancs();
        if (p_ < n_ && t_[p_] == '}') {
            ++p_;
            return s;
        }
        while (true) {
            blancs();
            if (p_ >= n_ || t_[p_] != '"')
                refuser("MATLAB:json:ExpectedName", "expected a name between quotes");
            const std::string cle = chaine();
            blancs();
            if (p_ >= n_ || t_[p_] != ':') refuser("MATLAB:json:ExpectedColon", "expected ':'");
            ++p_;
            blancs();
            ElementJson e = valeur();
            // Le même nom deux fois : la dernière valeur. Deux noms que
            // makeValidName confond (« a b » et « aB ») gardent chacun la
            // leur, le second numéroté comme par makeUniqueStrings.
            const auto place = champs.emplace(cle, std::string());
            std::string& champ = place.first->second;
            if (place.second) {
                champ = nomValide(cle);
                if (s.aChamp(champ)) {
                    int k = 1;
                    while (s.aChamp(champ + "_" + std::to_string(k))) ++k;
                    champ += "_" + std::to_string(k);
                }
            }
            s.poserChamp(champ, std::move(e.v));
            blancs();
            if (p_ < n_ && t_[p_] == ',') {
                ++p_;
                continue;
            }
            if (p_ < n_ && t_[p_] == '}') {
                ++p_;
                return s;
            }
            refuser("MATLAB:json:ExpectedBrace", "expected ',' or '}'");
        }
    }

    ElementJson tableau() {
        exigerPile(it_.profondeur());
        ElementJson r;
        r.genre = ElementJson::Tableau;
        ++p_;
        blancs();
        if (p_ < n_ && t_[p_] == ']') {
            ++p_;
            r.v = Valeur::vide();
            return r;
        }
        // Le cas courant, des nombres : une colonne, sans une Valeur par
        // élément. Au premier autre élément, ceux déjà lus en deviennent.
        std::vector<double> nombres;
        std::vector<ElementJson> elements;
        bool simples = true;
        while (true) {
            blancs();
            double x = 0;
            if (simples && p_ < n_ && nombre(x)) {
                nombres.push_back(x);
            } else {
                if (simples) {
                    simples = false;
                    elements.resize(nombres.size());
                    for (std::size_t k = 0; k < nombres.size(); ++k) {
                        elements[k].genre = ElementJson::Nombre;
                        elements[k].v = Valeur::scalaire(nombres[k]);
                    }
                }
                elements.push_back(valeur());
            }
            blancs();
            if (p_ < n_ && t_[p_] == ',') {
                ++p_;
                continue;
            }
            if (p_ < n_ && t_[p_] == ']') {
                ++p_;
                break;
            }
            refuser("MATLAB:json:ExpectedBracket", "expected ',' or ']'");
        }
        if (simples) {
            r.v = Valeur::colonne(nombres);
            return r;
        }
        rassembler(elements, r);
        return r;
    }

    void rassembler(std::vector<ElementJson>& elements, ElementJson& r) {
        const std::size_t n = elements.size();
        std::size_t compte[6] = {0, 0, 0, 0, 0, 0};
        for (const ElementJson& e : elements) ++compte[e.genre];
        // Des nombres et des « null » : NaN pour ces derniers.
        if (compte[ElementJson::Nombre] > 0 &&
            compte[ElementJson::Nombre] + compte[ElementJson::Nul] == n) {
            std::vector<double> x(n, std::numeric_limits<double>::quiet_NaN());
            for (std::size_t k = 0; k < n; ++k)
                if (elements[k].genre == ElementJson::Nombre) x[k] = elements[k].v.re[0];
            r.v = Valeur::colonne(x);
            return;
        }
        if (compte[ElementJson::Booleen] == n) {
            r.v = Valeur::matrice((int)n, 1);
            for (std::size_t k = 0; k < n; ++k) r.v.re[k] = elements[k].v.re[0];
            r.v.classe = Classe::Logique;
            return;
        }
        if (compte[ElementJson::Objet] == n && memesChamps(elements)) {
            r.v = Valeur::structureVide();
            const std::vector<std::string> champs = elements[0].v.champs();
            r.v.dims = {(int)n, 1};
            for (const std::string& c : champs) {
                r.v.st->ordre.push_back(c);
                std::vector<Valeur>& cible = r.v.st->champs[c];
                cible.reserve(n);
                for (ElementJson& e : elements) cible.push_back(std::move(e.v.st->champs[c][0]));
            }
            return;
        }
        if (compte[ElementJson::Tableau] == n && empiler(elements, r.v)) return;
        if (compte[ElementJson::Nul] == n) r.nuls = n;
        r.v = Valeur::celluleDims({(int)n, 1});
        for (std::size_t k = 0; k < n; ++k) r.v.cellules[k] = std::move(elements[k].v);
    }

    static bool memesChamps(const std::vector<ElementJson>& elements) {
        const std::vector<std::string>& premiers = elements[0].v.champs();
        for (const ElementJson& e : elements) {
            if (e.v.champs().size() != premiers.size()) return false;
            for (const std::string& c : premiers)
                if (!e.v.aChamp(c)) return false;
        }
        return true;
    }

    // Des tableaux de nombres (ou de booléens) de mêmes dimensions
    // s'empilent, la dimension extérieure la première : [[1,2],[3,4]] est
    // la matrice [1 2; 3 4]. La page ne le dit pas ; c'est ce que fait
    // MatLibre depuis le début.
    static bool empiler(const std::vector<ElementJson>& elements, Valeur& r) {
        const Valeur* modele = nullptr;
        for (const ElementJson& e : elements)
            if (e.nuls == 0) {
                modele = &e.v;
                break;
            }
        if (!modele || modele->estVide() ||
            (modele->classe != Classe::Double && modele->classe != Classe::Logique))
            return false;
        // La colonne d'un tableau simple n'a qu'une dimension dans JSON.
        Dims interieur = modele->dims;
        if (interieur.size() == 2 && interieur[1] == 1) interieur.pop_back();
        for (const ElementJson& e : elements) {
            if (e.nuls > 0) {
                if (modele->classe != Classe::Double || interieur.size() != 1 ||
                    (int)e.nuls != interieur[0])
                    return false;
            } else if (e.v.classe != modele->classe || !memeDims(e.v.dims, modele->dims)) {
                return false;
            }
        }
        const std::size_t n = elements.size(), m = modele->nelem();
        Dims d{(int)n};
        d.insert(d.end(), interieur.begin(), interieur.end());
        const Classe classe = modele->classe;
        Valeur v = Valeur::matriceDims(d, std::numeric_limits<double>::quiet_NaN());
        for (std::size_t k = 0; k < n; ++k)
            if (elements[k].nuls == 0)
                for (std::size_t j = 0; j < m; ++j) v.re[k + n * j] = elements[k].v.re[j];
        v.classe = classe;
        r = std::move(v);
        return true;
    }
};

// ------------------------------------------------------------ l'écriture

class RedacteurJson {
public:
    RedacteurJson(Interpreteur& it, std::vector<Valeur> options, bool convertir, bool joli)
        : it_(it), options_(std::move(options)), convertir_(convertir), joli_(joli) {}

    std::string rediger(const Valeur& v) {
        ecrire(v, 0);
        return std::move(s_);
    }

private:
    Interpreteur& it_;
    std::vector<Valeur> options_;   // telles que reçues, pour les méthodes
    bool convertir_, joli_;
    std::string s_;

    void aLaLigne(int niveau) {
        if (!joli_) return;
        s_ += '\n';
        s_.append((std::size_t)niveau * 2, ' ');
    }

    // Une suite de N éléments entre OUVRE et FERME, chacun écrit par
    // ELEMENT(k) au niveau suivant.
    template <class F>
    void suite(char ouvre, char ferme, std::size_t n, int niveau, F element) {
        s_ += ouvre;
        for (std::size_t k = 0; k < n; ++k) {
            if (k) s_ += ',';
            aLaLigne(niveau + 1);
            element(k);
        }
        if (n) aLaLigne(niveau);
        s_ += ferme;
    }

    // « jsonencode encodes missing string values as null ».
    void chaineOuNul(const std::string& t) {
        if (chaineManquante(t)) s_ += "null";
        else chaine(t);
    }
    void chaine(const std::string& t) {
        s_ += '"';
        for (const char c : t) {
            switch (c) {
                case '"': s_ += "\\\""; break;
                case '\\': s_ += "\\\\"; break;
                case '\n': s_ += "\\n"; break;
                case '\t': s_ += "\\t"; break;
                case '\r': s_ += "\\r"; break;
                case '\b': s_ += "\\b"; break;
                case '\f': s_ += "\\f"; break;
                default:
                    if ((unsigned char)c < 0x20) {
                        char tampon[8];
                        std::snprintf(tampon, sizeof tampon, "\\u%04X", (unsigned)(unsigned char)c);
                        s_ += tampon;
                    } else {
                        s_ += c;
                    }
            }
        }
        s_ += '"';
    }

    // Le plus court texte décimal qui se relit exactement, à partir des
    // quinze chiffres (six pour un single) que MATLAB montre d'un nombre.
    void nombre(double x, bool simple) {
        if (std::isnan(x) || std::isinf(x)) {
            s_ += convertir_ ? "null" : std::isnan(x) ? "NaN" : x > 0 ? "Infinity" : "-Infinity";
            return;
        }
        char tampon[40];
        for (int chiffres = simple ? 6 : 15;; ++chiffres) {
            std::snprintf(tampon, sizeof tampon, "%.*g", chiffres, x);
            if (chiffres >= (simple ? 9 : 17)) break;
            const double relu = std::strtod(tampon, nullptr);
            if (simple ? (float)relu == (float)x : relu == x) break;
        }
        s_ += tampon;
    }

    // Un tableau dont l'élément K (rang en colonnes) s'écrit par ELEMENT :
    // un vecteur donne un tableau, une matrice un tableau de lignes, un
    // tableau à N dimensions des tableaux imbriqués, la première dimension
    // dehors (la page s'arrête aux matrices).
    template <class F>
    void tableau(const Dims& dims, int niveau, F element) {
        const std::size_t n = produitDims(dims);
        if (n == 0) {
            s_ += "[]";
        } else if (dims.size() == 2 && (dims[0] == 1 || dims[1] == 1)) {
            suite('[', ']', n, niveau, [&](std::size_t k) { element(k, niveau + 1); });
        } else {
            imbriquer(dims, 0, 0, 1, niveau, element);
        }
    }

    template <class F>
    void imbriquer(const Dims& dims, std::size_t d, std::size_t base, std::size_t pas, int niveau,
                   F& element) {
        suite('[', ']', (std::size_t)dims[d], niveau, [&](std::size_t k) {
            const std::size_t rang = base + k * pas;
            if (d + 1 == dims.size()) element(rang, niveau + 1);
            else imbriquer(dims, d + 1, rang, pas * (std::size_t)dims[d], niveau + 1, element);
        });
    }

    [[noreturn]] static void refuser(const char* identifiant, const std::string& message) {
        erreur(identifiant, message);
    }

    void ecrire(const Valeur& v, int niveau) {
        exigerPile(it_.profondeur());
        if (v.estCreux())
            refuser("MatLibre:json:creux", "jsonencode does not support sparse arrays.");
        switch (v.classe) {
            case Classe::Cellule:
                // Aplati en une dimension : {1 2;3 4} donne [1,3,2,4].
                suite('[', ']', v.cellules.size(), niveau,
                      [&](std::size_t k) { ecrire(v.cellules[k], niveau + 1); });
                return;
            case Classe::Caractere:
                caracteres(v, niveau);
                return;
            case Classe::Chaine:
                if (v.estScalaire()) chaineOuNul(v.chaines[0]);
                else
                    tableau(v.dims, niveau,
                            [&](std::size_t k, int) { chaineOuNul(v.chaines[k]); });
                return;
            case Classe::Fonction:
                refuser("MatLibre:json:classe",
                        "jsonencode does not support values of class 'function_handle'.");
            case Classe::Structure:
                structure(v, niveau);
                return;
            case Classe::Objet:
                objet(v, niveau);
                return;
            default:
                break;
        }
        if (v.estComplexe())
            refuser("MatLibre:json:complexe", "jsonencode does not support complex numbers.");
        const bool exact = classe64(v.classe);
        auto element = [&](std::size_t k, int) {
            if (v.classe == Classe::Logique) s_ += v.re[k] != 0 ? "true" : "false";
            else if (exact) s_ += texteEntier(entierExact(v, k));
            else nombre(v.re[k], v.classe == Classe::Simple);
        };
        if (v.estScalaire()) element(0, niveau);
        else tableau(v.dims, niveau, element);
    }

    // Une ligne de caractères est une chaîne, une matrice un tableau de ses
    // lignes ; '' est la chaîne vide.
    void caracteres(const Valeur& v, int niveau) {
        if (v.estVide() || v.estLigne()) {
            chaine(v.estVide() ? std::string() : v.versTexte());
            return;
        }
        const std::size_t lignes = (std::size_t)v.dims[0], colonnes = (std::size_t)v.dims[1];
        const std::size_t page = lignes * colonnes;
        auto ligne = [&](std::size_t base) {
            std::u16string t;
            for (std::size_t j = 0; j < colonnes; ++j) t += (char16_t)(int)v.re[base + j * lignes];
            chaine(versUtf8(t));
        };
        if (v.dims.size() == 2) {
            suite('[', ']', lignes, niveau, ligne);
            return;
        }
        // Au-delà de deux dimensions : les lignes de la première page, de
        // la deuxième... imbriquées comme les autres tableaux.
        Dims d{(int)lignes};
        d.insert(d.end(), v.dims.begin() + 2, v.dims.end());
        auto element = [&](std::size_t k, int) { ligne(k % lignes + (k / lignes) * page); };
        imbriquer(d, 0, 0, 1, niveau, element);
    }

    std::string texteDe(const Valeur& cle) {
        if (cle.estTexte() || cle.estChaine()) return cle.versTexte();
        return it_.appeler("string", {cle}, 1).at(0).versTexte();
    }

    void nomme(const std::string& nom) {
        chaine(nom);
        s_ += joli_ ? ": " : ":";
    }

    void structure(const Valeur& v, int niveau) {
        const std::vector<std::string> champs = v.champs();
        auto une = [&](std::size_t rang, int n) {
            suite('{', '}', champs.size(), n, [&](std::size_t c) {
                nomme(champs[c]);
                ecrire(v.st->champs.at(champs[c])[rang], n + 1);
            });
        };
        if (v.estScalaire()) une(0, niveau);
        else tableau(v.dims, niveau, une);
    }

    void objet(const Valeur& v, int niveau) {
        if (it_.estCarte(v)) {
            const auto carte = it_.carteDe(v);
            suite('{', '}', carte->ordre.size(), niveau, [&](std::size_t k) {
                nomme(texteDe(carte->clesOriginales.at(carte->ordre[k])));
                ecrire(carte->valeurs.at(carte->ordre[k]), niveau + 1);
            });
            return;
        }
        const auto def = it_.classeDe(v);
        // La méthode jsonencode de la classe décide, options comprises
        // (« function json = jsonencode(obj,varargin) »).
        if (def && def->aMethode("jsonencode") && !it_.dansMethodeDe(v.nomObjet)) {
            const std::vector<Valeur> r = it_.appelerMethode(v, "jsonencode", options_, 1);
            if (r.empty() || !(r[0].estTexte() || r[0].estChaine()))
                refuser("MatLibre:json:methode", "The jsonencode method of class '" + v.nomObjet +
                                                     "' must return JSON text.");
            // Un saut de ligne n'est jamais dans une chaîne de JSON : le
            // texte de la méthode se décale sans risque.
            for (const char c : r[0].versTexte()) {
                s_ += c;
                if (joli_ && c == '\n') s_.append((std::size_t)niveau * 2, ' ');
            }
            return;
        }
        if (it_.estEnumeration(v)) {
            const std::vector<std::string> noms = it_.nomsMembres(v);
            if (noms.size() == 1) chaine(noms[0]);
            else tableau(v.dims, niveau, [&](std::size_t k, int) { chaine(noms[k]); });
            return;
        }
        if (v.nomObjet == "table" || v.nomObjet == "timetable") {
            lignesDeTable(v, niveau);
            return;
        }
        // Un dictionnaire, dont la page ne dit rien, s'écrit comme une
        // containers.Map, ses clés dans leur ordre.
        if (v.nomObjet == "dictionary") {
            Valeur cles, valeurs;
            if (it_.appelerMethode(v, "isConfigured", {}, 1).at(0).vrai()) {
                const Valeur forme = Valeur::texte("cell");
                cles = it_.appelerMethode(v, "keys", {forme}, 1).at(0);
                valeurs = it_.appelerMethode(v, "values", {forme}, 1).at(0);
            }
            suite('{', '}', cles.cellules.size(), niveau, [&](std::size_t k) {
                nomme(texteDe(cles.cellules[k]));
                ecrire(valeurs.cellules.at(k), niveau + 1);
            });
            return;
        }
        // Dates, durées, catégories : le texte que rend leur méthode string.
        static const std::set<std::string> parTexte = {"datetime", "duration", "calendarDuration",
                                                       "categorical"};
        if (parTexte.count(v.nomObjet)) {
            const std::vector<Valeur> r = it_.appelerMethode(v, "string", {}, 1);
            if (r.empty() || !r[0].estChaine())
                refuser("MatLibre:json:methode",
                        "The string method of class '" + v.nomObjet + "' must return strings.");
            ecrire(r[0], niveau);
            return;
        }
        if (!def)
            refuser("MatLibre:json:classe",
                    "jsonencode does not support values of class '" + v.nomObjet + "'.");
        // Un objet : ses propriétés publiques, celles que liste properties.
        std::vector<std::string> noms;
        const Valeur publiques = it_.appeler("properties", {v}, 1).at(0);
        for (const Valeur& p : publiques.cellules) noms.push_back(p.versTexte());
        auto une = [&](const Valeur& o, int n) {
            suite('{', '}', noms.size(), n, [&](std::size_t c) {
                nomme(noms[c]);
                ecrire(it_.lireProprieteObjet(o, noms[c]), n + 1);
            });
        };
        if (v.estScalaire()) {
            une(v, niveau);
            return;
        }
        tableau(v.dims, niveau, [&](std::size_t k, int n) {
            std::vector<Valeur> rang{Valeur::scalaire((double)(k + 1))};
            une(it_.indexerParDefaut(v, rang, '('), n);
        });
    }

    // Une table : un objet par ligne, et toujours un tableau, même d'une
    // seule ligne. Une « timetable » (la page n'en dit rien) y met ses
    // instants en première colonne.
    void lignesDeTable(const Valeur& v, int niveau) {
        Valeur t = v;
        if (v.nomObjet == "timetable") t = it_.appeler("timetable2table", {v}, 1).at(0);
        const Valeur s = it_.appelerMethode(t, "table2struct", {}, 1).at(0);
        const std::vector<std::string> champs = s.champs();
        suite('[', ']', s.nelem(), niveau, [&](std::size_t k) {
            suite('{', '}', champs.size(), niveau + 1, [&](std::size_t c) {
                nomme(champs[c]);
                ecrire(s.st->champs.at(champs[c])[k], niveau + 2);
            });
        });
    }
};

FONCTION(fnJsondecode) {
    INUTILISE
    exigerArguments(args, 1, 1, "jsondecode");
    const Valeur& t = args[0];
    const bool texte = (t.estTexte() && (t.estVide() || t.estLigne())) ||
                       (t.estChaine() && t.estScalaire());
    if (!texte)
        erreur("MATLAB:json:ExpectedText",
               "JSON text must be a character vector or a string scalar.");
    return {LecteurJson(it, t.versTexte()).lire()};
}

FONCTION(fnJsonencode) {
    INUTILISE
    if (args.empty()) erreur("MATLAB:minrhs", "Not enough input arguments.");
    bool convertir = true, joli = false;
    if (args.size() % 2 == 0)
        erreur("MATLAB:json:OptionPairs", "Options must be given as name-value pairs.");
    for (std::size_t k = 1; k + 1 < args.size(); k += 2) {
        std::string nom = args[k].estTexte() || args[k].estChaine() ? args[k].versTexte() : "";
        for (char& c : nom) c = (char)std::tolower((unsigned char)c);
        const Valeur& valeur = args[k + 1];
        const bool logique = valeur.estScalaire() && (valeur.classe == Classe::Logique ||
                                                      valeur.estNumerique());
        bool* cible = nom == "convertinfandnan" ? &convertir : nom == "prettyprint" ? &joli : nullptr;
        if (!cible)
            erreur("MATLAB:json:UnknownOption",
                   "Unknown option '" + args[k].versTexte() +
                       "'. The options are 'ConvertInfAndNaN' and 'PrettyPrint'.");
        if (!logique)
            erreur("MATLAB:json:OptionValue", "The value of an option must be true or false.");
        *cible = valeur.vrai();
    }
    std::vector<Valeur> options(args.begin() + 1, args.end());
    return {Valeur::texte(RedacteurJson(it, options, convertir, joli).rediger(args[0]))};
}

}  // namespace

void enregistrerJson(Interpreteur& it) {
    it.enregistrer("jsondecode", fnJsondecode, "texte", "jsondecode  Lit un texte JSON.");
    it.enregistrer("jsonencode", fnJsonencode, "texte", "jsonencode  Ecrit une valeur en JSON.");
}

}  // namespace matlibre
