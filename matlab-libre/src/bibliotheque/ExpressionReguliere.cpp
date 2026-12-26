// ExpressionReguliere.cpp — analyse d'un motif, et recherche par retours.
//
// Le motif devient un arbre, l'arbre un programme de petites instructions.
// La recherche l'exécute en rangeant dans une pile les choix qu'elle pourra
// reprendre : elle ne s'appelle elle-même que pour une assertion ou un groupe
// atomique, si bien qu'un texte d'un million de caractères ne l'épuise pas.
#include "matlibre/ExpressionReguliere.h"

#include <algorithm>
#include <bitset>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <list>
#include <map>
#include <mutex>
#include <type_traits>

#include "matlibre/Erreur.h"

namespace matlibre {
namespace {

// Un ensemble de caractères, unité par unité. Les 256 premières sont à part ;
// au-delà, la plupart des ensembles les prennent toutes ou aucune, et TABLE ne
// sert qu'aux autres. Des copies la partagent jusqu'à l'écriture.
class Ensemble {
public:
    using Table = std::bitset<65536>;
    bool operator[](char16_t c) const {
        return c < 256 ? bas_[c] : table_ ? (*table_)[c] : reste_;
    }
    void set() {
        bas_.set();
        table_.reset();
        reste_ = true;
    }
    void set(char16_t c) {
        if (c < 256) bas_.set(c);
        else if (table_ || !reste_) table().set(c);
    }
    void set(char16_t a, char16_t b) {
        for (int c = a; c <= b; ++c) set((char16_t)c);
    }
    void reset(char16_t c) { bas_.reset(c); }   // en deçà de 256
    Ensemble& operator|=(const Ensemble& o) {
        bas_ |= o.bas_;
        if (o.table_) {
            if (table_ || !reste_) table() |= *o.table_;
        } else if (o.reste_) {
            table_.reset();
            reste_ = true;
        }
        return *this;
    }
    Ensemble operator~() const {
        Ensemble e;
        e.bas_ = ~bas_;
        e.reste_ = !reste_;
        if (table_) e.table_ = std::make_shared<Table>(~*table_);
        return e;
    }
    bool operator==(const Ensemble& o) const {
        return bas_ == o.bas_ && !table_ == !o.table_ &&
               (table_ ? table_ == o.table_ || *table_ == *o.table_ : reste_ == o.reste_);
    }
    bool tout() const { return bas_.all() && !table_ && reste_; }
    // Une unité qu'il faut regarder une à une est-elle au-delà de 255 ?
    int fin() const { return table_ ? 65536 : 256; }

private:
    Table& table() {
        if (!table_) table_ = std::make_shared<Table>();
        else if (table_.use_count() > 1) table_ = std::make_shared<Table>(*table_);
        return *table_;
    }
    std::bitset<256> bas_;
    bool reste_ = false;
    std::shared_ptr<Table> table_;
};

// « \w : Any alphabetic, numeric, or underscore character. For English character
// sets, \w is equivalent to [a-zA-Z_0-9] » (page regexp) : une lettre accentuée,
// grecque, cyrillique en est une.
bool estMot(char16_t c) {
    if (c < 128)
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               c == '_';
    return estLettre(c) || familleDe(c) == Famille::Chiffre;
}
char16_t autreCasse(char16_t c) {
    const char16_t bas = enMinuscule(c);
    return bas != c ? bas : enMajuscule(c);
}
bool estChiffre(char16_t c) { return c >= '0' && c <= '9'; }
bool parmi(char16_t c, const char* lettres) {
    return c != 0 && c < 128 && std::strchr(lettres, (char)c) != nullptr;
}
bool moitieHaute(char16_t c) { return c >= 0xD800 && c < 0xDC00; }
bool moitieBasse(char16_t c) { return c >= 0xDC00 && c < 0xE000; }

[[noreturn]] void motifFautif(const std::string& quoi) {
    erreur("MATLAB:regexp:badPattern", "Invalid regular expression: " + quoi);
}

enum class Genre {
    Vide, Classe, Suite, Alternance, Capture, Repete, Ancre, Regard, Atomique, Reference,
    Condition, Dynamique
};
enum Ancre { kDebut, kFin, kDebutLigne, kFinLigne, kDebutMot, kFinMot };
enum Mode { kGlouton, kParesseux, kPossessif };
enum Vue { kAvant, kPasAvant, kArriere, kPasArriere };
enum Dynamisme { kExecuter, kInserer, kMotif, kSelonCommande };

struct Noeud {
    Genre genre = Genre::Vide;
    std::vector<int> enfants;
    int a = 0, b = 0, mode = 0;   // selon le genre
    std::vector<int> groupes;     // Reference, Condition : les groupes désignés
    std::string texte;            // un nom à résoudre, ou une commande
    bool casse = false;           // Reference : sans égard à la casse
};

enum class Op {
    Classe, Debut, Fin, DebutLigne, FinLigne, DebutMot, FinMot, Saut, Fourche, Ouvre, Ferme,
    Branche, Attendu, Simple, BoucleDebut, Boucle, BoucleEntre, Regard, Atomique, FinSous, Reference,
    SiGroupe, Dynamique, Succes
};
struct Instruction {
    Op op;
    int a = 0, b = 0, c = 0, d = 0, e = 0;
};

}  // namespace

struct ExpressionReguliere::Programme {
    OptionsMotif options;
    std::vector<Instruction> code;
    std::vector<Ensemble> classes;
    std::vector<std::vector<int>> listes;   // les groupes d'une référence
    std::vector<std::string> textes;
    std::vector<std::pair<std::string, int>> noms;
    // pour chaque groupe, les alternances qui le contiennent : registre, branche
    std::vector<std::vector<std::pair<int, int>>> branches;
    int groupes = 0, jetons = 0, registres = 0;   // les jetons sont les premiers groupes
    bool filtre = false;     // PREMIER dit tous les caractères qui peuvent commencer
    Ensemble premier;
    bool debutSeul = false;  // le motif commence par « ^ »
};

ExpressionReguliere::ExpressionReguliere() : programme(new Programme) {}
ExpressionReguliere::~ExpressionReguliere() = default;
int ExpressionReguliere::nombreJetons() const { return programme->jetons; }
const std::vector<std::pair<std::string, int>>& ExpressionReguliere::noms() const {
    return programme->noms;
}

template <class Motif>
static bool lireEchappe(const Motif& m, std::size_t& k, unsigned long& code) {
    if (k >= m.size()) return false;
    const unsigned long c = (typename std::make_unsigned<typename Motif::value_type>::type)m[k];
    switch (c) {
        case 'a': code = '\a'; break;
        case 'b': code = '\b'; break;
        case 'f': code = '\f'; break;
        case 'n': code = '\n'; break;
        case 'r': code = '\r'; break;
        case 't': code = '\t'; break;
        case 'v': code = '\v'; break;
        case 'o':
        case 'x': {
            const int base = c == 'o' ? 8 : 16;
            std::size_t j = k + 1;
            const bool accolade = j < m.size() && m[j] == '{';
            if (accolade) ++j;
            std::string chiffres;
            const std::size_t maximum = accolade ? 8 : (base == 8 ? 3 : 2);
            while (j < m.size() && chiffres.size() < maximum &&
                   parmi((char16_t)m[j], base == 8 ? "01234567" : "0123456789abcdefABCDEF"))
                chiffres += (char)m[j++];
            if (chiffres.empty() || (accolade && (j >= m.size() || m[j] != '}'))) return false;
            code = std::strtoul(chiffres.c_str(), nullptr, base);
            if (code > 0x10FFFF) return false;
            k = accolade ? j + 1 : j;
            return true;
        }
        default: return false;
    }
    ++k;
    return true;
}
bool lireCaractereEchappe(const std::string& m, std::size_t& k, std::string& rendu) {
    unsigned long code = 0;
    if (!lireEchappe(m, k, code)) return false;
    rendu.clear();
    ajouterCode(rendu, code);
    return true;
}

// --- l'analyse --------------------------------------------------------------

struct AnalyseurMotif {
    const std::u16string m;
    ExpressionReguliere::Programme& p;
    std::size_t k = 0;
    OptionsMotif opt;
    std::vector<Noeud> noeuds;
    int dansCapture = 0;
    int profondeur = 0;

    AnalyseurMotif(const std::string& motif, ExpressionReguliere::Programme& prog)
        : m(versUnites(motif)), p(prog), opt(prog.options) {}

    int ajouter(Noeud n) {
        noeuds.push_back(std::move(n));
        return (int)noeuds.size() - 1;
    }
    int classe(const Ensemble& c) {
        for (std::size_t i = 0; i < p.classes.size(); ++i)
            if (p.classes[i] == c) return (int)i;
        p.classes.push_back(c);
        return (int)p.classes.size() - 1;
    }
    int noeudClasse(const Ensemble& c) {
        Noeud n;
        n.genre = Genre::Classe;
        n.a = classe(c);
        return ajouter(std::move(n));
    }
    int litteral(char16_t c) {
        Ensemble s;
        s.set(c);
        if (opt.ignorerCasse) s.set(autreCasse(c));
        return noeudClasse(s);
    }
    int noeudAncre(Ancre a) {
        Noeud n;
        n.genre = Genre::Ancre;
        n.a = a;
        return ajouter(std::move(n));
    }
    bool fini() const { return k >= m.size(); }
    bool voit(const char* s) const {
        std::size_t j = k;
        for (; *s != '\0'; ++s, ++j)
            if (j >= m.size() || m[j] != (char16_t)*s) return false;
        return true;
    }
    std::string extrait(std::size_t a, std::size_t b) const {
        return versUtf8(m.data() + a, b - a);
    }

    // \d vaut [0-9] et \s vaut [ \f\n\r\t\v] ; \w s'étend à toute lettre.
    static Ensemble famille(char16_t c) {
        static const Ensemble mots = [] {
            Ensemble e;
            for (int i = 0; i < 65536; ++i)
                if (estMot((char16_t)i)) e.set((char16_t)i);
            return e;
        }();
        Ensemble s;
        if ((c | 32) == 'w') {
            s = mots;
        } else if ((c | 32) == 'd') {
            s.set('0', '9');
        } else {
            s.set(' ');
            s.set(9, 13);
        }
        return (c & 32) != 0 ? s : ~s;
    }

    int crochets() {
        // k est après « [ »
        Ensemble s;
        bool nie = false, premier = true;
        if (!fini() && m[k] == '^') {
            nie = true;
            ++k;
        }
        auto element = [&](Ensemble& ensemble) -> int {
            // rend le caractère, ou -1 si c'est une famille, versée dans ENSEMBLE
            if (voit("[:")) {
                const std::size_t f = m.find(u":]", k + 2);
                if (f != std::u16string::npos) {
                    static const std::map<std::string, int (*)(int)> table = {
                        {"alpha", std::isalpha}, {"digit", std::isdigit}, {"alnum", std::isalnum},
                        {"upper", std::isupper}, {"lower", std::islower}, {"space", std::isspace},
                        {"punct", std::ispunct}, {"print", std::isprint}, {"graph", std::isgraph},
                        {"cntrl", std::iscntrl}, {"xdigit", std::isxdigit}, {"blank", std::isblank}};
                    const auto it = table.find(extrait(k + 2, f));
                    if (it == table.end()) motifFautif("unknown character class name");
                    for (int i = 0; i < 128; ++i)
                        if (it->second(i)) ensemble.set((char16_t)i);
                    k = f + 2;
                    return -1;
                }
            }
            char16_t c = m[k++];
            if (c != '\\' || fini()) return c;
            c = m[k];
            if (parmi(c, "wWsSdD")) {
                ensemble |= famille(c);
                ++k;
                return -1;
            }
            unsigned long code = 0;
            if (lireEchappe(m, k, code)) {
                if (code <= 0xFFFF) return (int)code;
                // au-delà d'une unité, chacune compte seule
                ensemble.set((char16_t)(0xD800 + ((code - 0x10000) >> 10)));
                return (int)(0xDC00 + ((code - 0x10000) & 0x3FF));
            }
            ++k;
            return c;
        };
        for (;; premier = false) {
            if (fini()) motifFautif("a '[' has no matching ']'");
            if (m[k] == ']' && !premier) {
                ++k;
                break;
            }
            const int bas = element(s);
            if (bas < 0) continue;
            if (k + 1 < m.size() && m[k] == '-' && m[k + 1] != ']') {
                const std::size_t avant = k;
                ++k;
                Ensemble autre;
                const int haut = element(autre);
                if (haut < 0) {   // « [a-\d] » : le tiret compte pour lui-même
                    k = avant + 1;
                    s.set((char16_t)bas);
                    s.set('-');
                    continue;
                }
                if (haut < bas) motifFautif("the range of a character class is out of order");
                s.set((char16_t)bas, (char16_t)haut);
            } else {
                s.set((char16_t)bas);
            }
        }
        if (opt.ignorerCasse) {
            const Ensemble lu = s;
            for (int i = 0; i < lu.fin(); ++i)
                if (lu[(char16_t)i]) s.set(autreCasse((char16_t)i));
        }
        return noeudClasse(nie ? ~s : s);
    }

    // Le texte jusqu'à la parenthèse qui ferme, celles d'une chaîne '...'
    // mises à part. K passe après elle.
    std::string jusquaParenthese() {
        const std::size_t debut = k;
        int ouvertes = 0;
        bool chaine = false;
        for (; !fini(); ++k) {
            const char16_t c = m[k];
            if (c == '\'') chaine = !chaine;
            if (!chaine && c == '(') ++ouvertes;
            if (!chaine && c == ')') {
                if (ouvertes == 0) return extrait(debut, k++);
                --ouvertes;
            }
        }
        motifFautif("a '(' has no matching ')'");
    }

    void fermer() {
        if (fini() || m[k] != ')') motifFautif("a '(' has no matching ')'");
        ++k;
    }

    int enveloppe(Genre g, int enfant, int a = 0) {
        Noeud n;
        n.genre = g;
        n.a = a;
        n.enfants.push_back(enfant);
        return ajouter(std::move(n));
    }

    std::string nomJusqua(char16_t fin) {
        const std::size_t f = m.find(fin, k);
        if (f == std::u16string::npos || f == k) motifFautif("a token name is not complete");
        std::string nom = extrait(k, f);
        for (char c : nom)
            if ((unsigned char)c >= 128 || !estMot((char16_t)c))
                motifFautif("'" + nom + "' is not a valid token name");
        k = f + 1;
        return nom;
    }

    // « Only the highest level parentheses are used » (page « Tokens in
    // Regular Expressions », Nested) : un groupe dans un groupe n'est pas un
    // jeton. S'il a un nom, il garde sa valeur sous ce nom.
    int capturer(const std::string& nom) {
        int rang = -1;
        if (dansCapture == 0) {
            rang = p.groupes++;
        } else if (!nom.empty()) {
            rang = -2;
        }
        ++dansCapture;
        int corps = alternance();
        --dansCapture;
        fermer();
        if (rang == -1) return corps;
        if (rang == -2) {
            internes.push_back({nom, enveloppe(Genre::Capture, corps, -1)});
            return internes.back().second;
        }
        if (!nom.empty()) p.noms.push_back({nom, rang});
        return enveloppe(Genre::Capture, corps, rang);
    }
    std::vector<std::pair<std::string, int>> internes;   // groupes nommés dans un groupe

    // Ce qui suit « ( », en K.
    int groupe() {
        const OptionsMotif avant = opt;
        int r;
        if (voit("?:")) {
            k += 2;
            r = alternance();
            fermer();
        } else if (voit("?>")) {
            k += 2;
            r = enveloppe(Genre::Atomique, alternance());
            fermer();
        } else if (voit("?=") || voit("?!")) {
            const Vue v = m[k + 1] == '=' ? kAvant : kPasAvant;
            k += 2;
            r = enveloppe(Genre::Regard, alternance(), v);
            fermer();
        } else if (voit("?<=") || voit("?<!")) {
            const Vue v = m[k + 2] == '=' ? kArriere : kPasArriere;
            k += 3;
            r = enveloppe(Genre::Regard, alternance(), v);
            fermer();
        } else if (voit("?<")) {
            k += 2;
            const std::string nom = nomJusqua('>');
            r = capturer(nom);
        } else if (voit("?#")) {
            const std::size_t f = m.find(u')', k);
            if (f == std::u16string::npos) motifFautif("a comment has no closing ')'");
            k = f + 1;
            return -1;
        } else if (voit("??@") || voit("??") || voit("?@")) {
            Noeud n;
            n.genre = Genre::Dynamique;
            n.a = voit("??@") ? kInserer : voit("??") ? kMotif : kExecuter;
            n.casse = opt.ignorerCasse;
            k += n.a == kInserer ? 3 : 2;
            n.texte = jusquaParenthese();
            r = ajouter(std::move(n));
        } else if (voit("?(")) {
            k += 2;
            r = condition();
        } else if (!fini() && m[k] == '?') {
            // des réglages : (?i) pour la suite, (?i:...) pour ce groupe
            ++k;
            bool met = true;
            OptionsMotif o = opt;
            for (;; ++k) {
                if (fini()) motifFautif("a '(' has no matching ')'");
                const char16_t c = m[k];
                if (c == ')' || c == ':') break;
                if (c == '-') met = false;
                else if (c == 'i') o.ignorerCasse = met;
                else if (c == 's') o.pointToutPrend = met;
                else if (c == 'm') o.ancresDeLigne = met;
                else if (c == 'x') o.espacesLibres = met;
                else motifFautif("'(?" + extrait(k, k + 1) + "' is not a known operator");
            }
            opt = o;
            if (m[k++] == ')') return -1;   // jusqu'à la fin du groupe où il est écrit
            r = alternance();
            fermer();
        } else {
            r = capturer("");
        }
        opt = avant;
        return r;
    }

    int condition() {
        Noeud n;
        n.genre = Genre::Condition;
        int test = -1;
        if (voit("?@")) {
            k += 2;
            Noeud d;
            d.genre = Genre::Dynamique;
            d.a = kSelonCommande;
            d.texte = jusquaParenthese();
            test = ajouter(std::move(d));
        } else if (voit("?=") || voit("?!") || voit("?<=") || voit("?<!")) {
            test = groupe();
        } else {
            std::size_t f = m.find(u')', k);
            if (f == std::u16string::npos) motifFautif("a '(' has no matching ')'");
            n.texte = extrait(k, f);
            k = f + 1;
        }
        std::vector<int> branches = morceaux();
        if (branches.size() > 2) motifFautif("a condition has more than two branches");
        fermer();
        if (branches.size() == 1) branches.push_back(ajouter(Noeud{}));
        n.enfants = branches;
        if (test >= 0) n.enfants.push_back(test);
        return ajouter(std::move(n));
    }

    std::vector<int> morceaux() {
        if (++profondeur > 500) motifFautif("the groups are nested too deeply");
        std::vector<int> l = {suite()};
        while (!fini() && m[k] == '|') {
            ++k;
            l.push_back(suite());
        }
        --profondeur;
        return l;
    }
    int alternance() {
        std::vector<int> l = morceaux();
        if (l.size() == 1) return l[0];
        Noeud n;
        n.genre = Genre::Alternance;
        n.enfants = l;
        return ajouter(std::move(n));
    }

    void sauterEspaces() {
        while (opt.espacesLibres && !fini()) {
            if (m[k] == ' ' || (m[k] >= 9 && m[k] <= 13)) ++k;
            else if (m[k] == '#')
                while (!fini() && m[k] != '\n') ++k;
            else break;
        }
    }

    int suite() {
        Noeud n;
        n.genre = Genre::Suite;
        for (;;) {
            sauterEspaces();
            if (fini() || m[k] == '|' || m[k] == ')') break;
            int atome = lireAtome(n.enfants);
            if (atome < 0) continue;   // un commentaire, un réglage
            atome = quantifier(atome);
            n.enfants.push_back(atome);
        }
        if (n.enfants.size() == 1) return n.enfants[0];
        return ajouter(std::move(n));
    }

    int lireAtome(std::vector<int>& avant) {
        const char16_t c = m[k++];
        switch (c) {
            case '(': return groupe();
            case '[': return crochets();
            case '.': {
                Ensemble s;
                s.set();
                if (!opt.pointToutPrend) s.reset('\n');
                return noeudClasse(s);
            }
            case '^': return noeudAncre(opt.ancresDeLigne ? kDebutLigne : kDebut);
            case '$': return noeudAncre(opt.ancresDeLigne ? kFinLigne : kFin);
            case '*':
            case '+':
            case '?': motifFautif("'" + extrait(k - 1, k) + "' has nothing to repeat");
            case '\\': break;
            default: {
                if (!moitieHaute(c) || fini() || !moitieBasse(m[k])) return litteral(c);
                // Un caractère à deux unités se répète entier.
                Noeud paire;
                paire.genre = Genre::Suite;
                paire.enfants = {litteral(c), litteral(m[k++])};
                return ajouter(std::move(paire));
            }
        }
        if (fini()) motifFautif("it ends with a single '\\'");
        const char16_t e = m[k];
        if (parmi(e, "wWsSdD")) {
            ++k;
            return noeudClasse(famille(e));
        }
        if (e == '<' || e == '>') {
            ++k;
            return noeudAncre(e == '<' ? kDebutMot : kFinMot);
        }
        if (e >= '1' && e <= '9') {
            Noeud n;
            n.genre = Genre::Reference;
            n.casse = opt.ignorerCasse;
            // le plus long numéro d'un groupe déjà ouvert : \10 est \1 puis « 0 »
            // tant qu'il n'y a pas dix groupes
            int numero = e - '0';
            ++k;
            while (!fini() && estChiffre(m[k]) &&
                   numero * 10 + (m[k] - '0') <= p.groupes)
                numero = numero * 10 + (m[k++] - '0');
            n.a = numero;
            return ajouter(std::move(n));
        }
        if (voit("k<")) {
            k += 2;
            Noeud n;
            n.genre = Genre::Reference;
            n.casse = opt.ignorerCasse;
            n.texte = nomJusqua('>');
            return ajouter(std::move(n));
        }
        unsigned long code = 0;
        if (lireEchappe(m, k, code)) {
            if (code <= 0xFFFF) return litteral((char16_t)code);
            avant.push_back(litteral((char16_t)(0xD800 + ((code - 0x10000) >> 10))));
            return litteral((char16_t)(0xDC00 + ((code - 0x10000) & 0x3FF)));
        }
        ++k;
        return litteral(e);
    }

    // {m}, {m,}, {m,n} ; faux si l'accolade n'est qu'un caractère.
    bool accolades(int& mini, int& maxi) {
        std::size_t j = k + 1;
        auto nombre = [&](int& v) {
            const std::size_t depart = j;
            std::int64_t n = 0;
            while (j < m.size() && estChiffre(m[j]))
                n = std::min<std::int64_t>(1000000000, n * 10 + (m[j++] - '0'));
            v = (int)n;
            return j > depart;
        };
        if (!nombre(mini)) return false;
        maxi = mini;
        if (j < m.size() && m[j] == ',') {
            ++j;
            if (!nombre(maxi)) maxi = -1;
        }
        if (j >= m.size() || m[j] != '}') return false;
        if (maxi >= 0 && maxi < mini) motifFautif("the bounds of {m,n} are out of order");
        k = j + 1;
        return true;
    }

    int quantifier(int atome) {
        for (int etages = 0;; ++etages) {
            if (etages > 500) motifFautif("there are too many quantifiers in a row");
            sauterEspaces();
            if (fini()) return atome;
            int mini = 0, maxi = -1;
            const char16_t c = m[k];
            if (c == '*') ++k;
            else if (c == '+') {
                mini = 1;
                ++k;
            } else if (c == '?') {
                maxi = 1;
                ++k;
            } else if (c != '{' || !accolades(mini, maxi)) {
                return atome;
            }
            Noeud n;
            n.genre = Genre::Repete;
            n.enfants.push_back(atome);
            n.a = mini;
            n.b = maxi;
            n.mode = kGlouton;
            if (!fini() && (m[k] == '?' || m[k] == '+'))
                n.mode = m[k++] == '?' ? kParesseux : kPossessif;
            atome = ajouter(std::move(n));
        }
    }

    // --- largeurs, premiers caractères ------------------------------------

    // « long » n'a que 32 bits sous Windows ; et une largeur bornée à kLarge
    // se multiplie encore par un compte de répétitions.
    static constexpr std::int64_t kLarge = std::int64_t{1} << 31;

    void largeur(int i, std::int64_t& mini, std::int64_t& maxi) const {   // maxi -1 : sans borne
        const Noeud& n = noeuds[(std::size_t)i];
        mini = maxi = 0;
        switch (n.genre) {
            case Genre::Classe: mini = maxi = 1; return;
            case Genre::Suite:
                for (int e : n.enfants) {
                    std::int64_t a, b;
                    largeur(e, a, b);
                    mini = std::min(mini + a, kLarge);
                    maxi = maxi < 0 || b < 0 ? -1 : std::min(maxi + b, kLarge);
                }
                return;
            case Genre::Condition:
            case Genre::Alternance: {
                const std::size_t branches = n.genre == Genre::Condition ? 2 : n.enfants.size();
                for (std::size_t j = 0; j < branches; ++j) {
                    std::int64_t a, b;
                    largeur(n.enfants[j], a, b);
                    mini = j == 0 ? a : std::min(mini, a);
                    maxi = maxi < 0 || b < 0 ? -1 : std::max(maxi, b);
                }
                return;
            }
            case Genre::Capture:
            case Genre::Atomique: largeur(n.enfants[0], mini, maxi); return;
            case Genre::Repete: {
                std::int64_t a, b;
                largeur(n.enfants[0], a, b);
                mini = std::min(a * n.a, kLarge);
                maxi = b == 0 ? 0 : (b < 0 || n.b < 0 ? -1 : std::min(b * n.b, kLarge));
                return;
            }
            case Genre::Reference: maxi = -1; return;
            case Genre::Dynamique:
                if (n.a == kInserer || n.a == kMotif) maxi = -1;
                return;
            default: return;
        }
    }

    // Verse dans S les caractères par quoi I peut commencer ; rend vrai s'il
    // peut ne rien prendre.
    bool commence(int i, Ensemble& s) const {
        const Noeud& n = noeuds[(std::size_t)i];
        switch (n.genre) {
            case Genre::Classe: s |= p.classes[(std::size_t)n.a]; return false;
            case Genre::Suite:
                for (int e : n.enfants)
                    if (!commence(e, s)) return false;
                return true;
            case Genre::Alternance: {
                bool vide = false;
                for (int e : n.enfants) vide = commence(e, s) || vide;
                return vide;
            }
            case Genre::Capture:
            case Genre::Atomique: return commence(n.enfants[0], s);
            case Genre::Repete: return commence(n.enfants[0], s) || n.a == 0;
            case Genre::Condition:
            case Genre::Reference: s.set(); return true;
            case Genre::Dynamique:
                s.set();
                return true;
            default: return true;
        }
    }

    // --- le programme -------------------------------------------------------

    int emettre(Op op, int a = 0, int b = 0, int c = 0, int d = 0, int e = 0) {
        p.code.push_back({op, a, b, c, d, e});
        if (p.code.size() > 2000000) motifFautif("it is too long");
        return (int)p.code.size() - 1;
    }
    int ici() const { return (int)p.code.size(); }
    bool aDesCaptures(int i) const {
        const Noeud& n = noeuds[(std::size_t)i];
        if (n.genre == Genre::Capture) return true;
        for (int e : n.enfants)
            if (aDesCaptures(e)) return true;
        return false;
    }
    void noterBranche(int i, int registre, int branche) {
        const Noeud& n = noeuds[(std::size_t)i];
        if (n.genre == Genre::Capture)
            p.branches[(std::size_t)n.a].push_back({registre, branche});
        for (int e : n.enfants) noterBranche(e, registre, branche);
    }
    void noterAttendus(int i) {
        const Noeud& n = noeuds[(std::size_t)i];
        if (n.genre == Genre::Capture) emettre(Op::Attendu, 2 * p.groupes + n.a);
        for (int e : n.enfants) noterAttendus(e);
    }
    int listeDe(const Noeud& n) {
        p.listes.push_back(n.groupes);
        return (int)p.listes.size() - 1;
    }

    void produire(int i) {
        const Noeud n = noeuds[(std::size_t)i];
        switch (n.genre) {
            case Genre::Vide: return;
            case Genre::Classe: emettre(Op::Classe, n.a); return;
            case Genre::Suite:
                for (int e : n.enfants) produire(e);
                return;
            case Genre::Alternance: {
                const int registre = aDesCaptures(i) ? p.registres++ : -1;
                std::vector<int> sorties;
                for (std::size_t j = 0; j < n.enfants.size(); ++j) {
                    const bool derniere = j + 1 == n.enfants.size();
                    const int fourche = derniere ? -1 : emettre(Op::Fourche);
                    if (registre >= 0) {
                        noterBranche(n.enfants[j], registre, (int)j);
                        emettre(Op::Branche, registre, (int)j);
                    }
                    produire(n.enfants[j]);
                    if (!derniere) {
                        sorties.push_back(emettre(Op::Saut));
                        p.code[(std::size_t)fourche].a = ici();
                    }
                }
                for (int s : sorties) p.code[(std::size_t)s].a = ici();
                return;
            }
            case Genre::Capture: {
                const int tampon = p.registres++;
                emettre(Op::Ouvre, tampon);
                produire(n.enfants[0]);
                emettre(Op::Ferme, n.a, tampon);
                return;
            }
            case Genre::Repete: repeter(n); return;
            case Genre::Ancre:
                emettre(n.a == kDebut        ? Op::Debut
                        : n.a == kFin        ? Op::Fin
                        : n.a == kDebutLigne ? Op::DebutLigne
                        : n.a == kFinLigne   ? Op::FinLigne
                        : n.a == kDebutMot   ? Op::DebutMot
                                             : Op::FinMot);
                return;
            case Genre::Regard: regard(n, false); return;
            case Genre::Atomique: atomique(n.enfants[0]); return;
            case Genre::Reference: emettre(Op::Reference, listeDe(n), n.casse); return;
            case Genre::Dynamique: dynamique(n); return;
            case Genre::Condition: {
                int test;
                if (n.enfants.size() > 2) {
                    const Noeud t = noeuds[(std::size_t)n.enfants[2]];
                    test = t.genre == Genre::Regard ? regard(t, true) : dynamique(t);
                } else {
                    test = emettre(Op::SiGroupe, listeDe(n));
                }
                produire(n.enfants[0]);
                const int saut = emettre(Op::Saut);
                p.code[(std::size_t)test].e = ici();
                produire(n.enfants[1]);
                p.code[(std::size_t)saut].a = ici();
                return;
            }
        }
    }
    void atomique(int corps) {
        const int a = emettre(Op::Atomique);
        produire(corps);
        emettre(Op::FinSous);
        p.code[(std::size_t)a].a = ici();
    }
    // E : où aller si l'assertion est fausse, -1 pour échouer.
    int regard(const Noeud& n, bool condition) {
        std::int64_t mini, maxi;
        largeur(n.enfants[0], mini, maxi);
        const std::int64_t borne = 1 << 30;
        const int r = emettre(Op::Regard, 0, n.a, (int)std::min(mini, borne),
                              maxi < 0 || maxi > borne ? -1 : (int)maxi, condition ? 0 : -1);
        produire(n.enfants[0]);
        emettre(Op::FinSous);
        p.code[(std::size_t)r].a = ici();
        return r;
    }
    int dynamique(const Noeud& n) {
        p.textes.push_back(n.texte);
        return emettre(Op::Dynamique, (int)p.textes.size() - 1, n.a, n.casse, 0, -1);
    }
    void repeter(const Noeud& n) {
        if (n.b == 0) return;
        const Noeud corps = noeuds[(std::size_t)n.enfants[0]];
        if (corps.genre == Genre::Classe) {
            emettre(Op::Simple, corps.a, n.a, n.b, n.mode);
            return;
        }
        if (n.mode == kPossessif) {
            const int a = emettre(Op::Atomique);
            Noeud glouton = n;
            glouton.mode = kGlouton;
            repeter(glouton);
            emettre(Op::FinSous);
            p.code[(std::size_t)a].a = ici();
            return;
        }
        if (n.a == 0) noterAttendus(n.enfants[0]);
        const int compte = p.registres;   // et la position du dernier tour
        p.registres += 2;
        emettre(Op::BoucleDebut, compte);
        const int tete = emettre(Op::Boucle, compte, n.a, n.b, n.mode);
        emettre(Op::BoucleEntre, compte);
        produire(n.enfants[0]);
        emettre(Op::Saut, tete);
        p.code[(std::size_t)tete].e = ici();
    }

    void compiler() {
        const int racine = alternance();
        if (!fini()) motifFautif("a ')' has no matching '('");
        const int jetons = p.groupes;
        // les groupes nommés dans un groupe : après les jetons
        for (auto& i : internes) {
            noeuds[(std::size_t)i.second].a = p.groupes;
            p.noms.push_back({i.first, p.groupes++});
        }
        for (Noeud& n : noeuds) {
            if (n.genre != Genre::Reference && n.genre != Genre::Condition) continue;
            if (n.genre == Genre::Condition && n.enfants.size() > 2) continue;
            int numero = n.a;
            if (n.genre == Genre::Condition && !n.texte.empty() &&
                n.texte.find_first_not_of("0123456789") == std::string::npos) {
                numero = n.texte.size() > 6 ? 999999 : std::atoi(n.texte.c_str());
                n.texte.clear();
            } else if (!n.texte.empty()) {
                for (const auto& nom : p.noms)
                    if (nom.first == n.texte) n.groupes.push_back(nom.second);
                if (n.groupes.empty())
                    motifFautif("there is no token named '" + n.texte + "'");
                continue;
            }
            if (numero < 1 || numero > jetons)
                motifFautif("there is no token number " + std::to_string(numero));
            n.groupes.push_back(numero - 1);
        }
        p.branches.resize((std::size_t)p.groupes);
        p.registres = 3 * p.groupes;   // début, fin, place attendue
        p.jetons = jetons;
        produire(racine);
        emettre(Op::Succes);
        p.filtre = !commence(racine, p.premier) && !p.premier.tout();
        p.debutSeul = p.code[0].op == Op::Debut;
    }
};

// --- la recherche -------------------------------------------------------------

struct Execution {
    const ExpressionReguliere& re;
    const ExpressionReguliere::Programme& p;
    const std::u16string& t;
    const RappelsMotif* rappels;
    const long n;

    enum class Marque : unsigned char { Registre, Choix, Glouton, Paresseux };
    struct Entree {
        Marque marque;
        int a;       // registre, ou instruction
        long b, c;
    };
    std::vector<Entree> pile;
    std::vector<long> reg;
    int sous = 0;
    int insertions = 0;   // combien d'expressions dynamiques l'entourent
    long origine = 0;
    unsigned pasFaits = 0;

    Execution(const ExpressionReguliere& r, const std::u16string& texte, const RappelsMotif* rap)
        : re(r), p(*r.programme), t(texte), rappels(rap), n((long)texte.size()),
          reg((std::size_t)r.programme->registres, -1) {}

    void poser(int r, long v) {
        if (sous > 0 || !pile.empty())
            pile.push_back({Marque::Registre, r, reg[(std::size_t)r], 0});
        reg[(std::size_t)r] = v;
    }
    bool prend(int classe, long pos) const {
        return p.classes[(std::size_t)classe][t[(std::size_t)pos]];
    }

    // Défait jusqu'à BASE tout ce que la pile a noté.
    void defaire(std::size_t base) {
        while (pile.size() > base) {
            if (pile.back().marque == Marque::Registre)
                reg[(std::size_t)pile.back().a] = pile.back().b;
            pile.pop_back();
        }
    }
    // Oublie les choix au-dessus de BASE, en gardant de quoi défaire.
    void trancher(std::size_t base) {
        std::size_t w = base;
        for (std::size_t r = base; r < pile.size(); ++r)
            if (pile[r].marque == Marque::Registre) pile[w++] = pile[r];
        pile.resize(w);
    }

    Correspondance jusquIci(long pos) const {
        Correspondance c;
        c.debut = origine;
        c.fin = pos;
        lireGroupes(c);
        return c;
    }
    void lireGroupes(Correspondance& c) const {
        c.groupes.clear();
        c.jetons.clear();
        c.attendus.clear();
        for (int g = 0; g < p.groupes; ++g) {
            c.groupes.push_back({reg[(std::size_t)(2 * g)], reg[(std::size_t)(2 * g) + 1]});
            c.attendus.push_back(reg[(std::size_t)(2 * p.groupes + g)]);
        }
        for (int g = 0; g < p.jetons; ++g) {
            bool compte = c.groupes[(std::size_t)g].first >= 0;
            if (!compte) {
                compte = true;
                for (const auto& b : p.branches[(std::size_t)g]) {
                    const long prise = reg[(std::size_t)b.first];
                    if (prise >= 0 && prise != b.second) compte = false;
                }
            }
            if (compte) c.jetons.push_back(g);
        }
    }

    // Le groupe d'une liste qui a pris quelque chose, ou -1.
    int groupePris(int liste) const {
        for (int g : p.listes[(std::size_t)liste])
            if (reg[(std::size_t)(2 * g)] >= 0) return g;
        return -1;
    }

    bool sousRecherche(int pc, long pos, long finExigee, long& fin) {
        ++sous;
        const bool r = executer(pc, pos, finExigee, fin);
        --sous;
        return r;
    }

    bool regarder(const Instruction& i, int pc, long pos) {
        const std::size_t base = pile.size();
        bool trouve = false;
        long fin;
        if (i.b == kAvant || i.b == kPasAvant) {
            trouve = sousRecherche(pc + 1, pos, -1, fin);
        } else {
            const long loin = i.d < 0 ? 0 : std::max(0L, pos - i.d);
            for (long d = pos - i.c; d >= loin && !trouve; --d)
                trouve = sousRecherche(pc + 1, d, pos, fin);
        }
        const bool positif = i.b == kAvant || i.b == kArriere;
        if (trouve && positif) trancher(base);
        else defaire(base);
        return trouve == positif;
    }

    // Une expression dynamique ; faux si elle échoue.
    bool calculer(const Instruction& i, long& pos) {
        const std::string& texte = p.textes[(std::size_t)i.a];
        const Correspondance c = jusquIci(pos);
        if (i.b != kMotif && (!rappels || !rappels->commande))
            erreur("MATLAB:regexp:unsupported",
                   "A dynamic expression that runs a command cannot be used here.");
        if (i.b == kExecuter) {
            rappels->commande(texte, c, RappelsMotif::Usage::Executer);
            return true;
        }
        if (i.b == kSelonCommande)
            return !rappels->commande(texte, c, RappelsMotif::Usage::Condition).empty();
        std::string motif;
        if (i.b == kInserer) {
            motif = rappels->commande(texte, c, RappelsMotif::Usage::Texte);
        } else {
            // « \\w{$1} » : une barre de moins, les jetons à leur place
            motif = remplacerJetons(texte, t, c, re, [](const std::string& s) { return s; });
            std::string nu;
            for (std::size_t k = 0; k < motif.size(); ++k) {
                if (motif[k] == '\\' && k + 1 < motif.size() && motif[k + 1] == '\\') ++k;
                nu += motif[k];
            }
            motif = nu;
        }
        OptionsMotif o = p.options;
        o.ignorerCasse = i.c != 0;
        const auto dedans = ExpressionReguliere::compiler(motif, o);
        // « p = '(??@p)a' » s'insère sans fin
        if (insertions >= 200)
            erreur("MATLAB:regexp:badPattern",
                   "Invalid regular expression: its dynamic expressions insert one another "
                   "too deeply.");
        Execution autre(*dedans, t, rappels);
        autre.insertions = insertions + 1;
        long fin;
        autre.origine = pos;
        if (!autre.executer(0, pos, -1, fin)) return false;
        pos = fin;
        return true;
    }

    // Exécute depuis PC. Vrai au succès, FIN disant où.
    bool executer(int pc, long pos, long finExigee, long& fin) {
        const std::size_t base = pile.size();
        for (;;) {
            if ((++pasFaits & 0xFFFFF) == 0 && rappels && rappels->interruption)
                rappels->interruption();
            const Instruction& i = p.code[(std::size_t)pc];
            bool va = true;
            switch (i.op) {
                case Op::Classe:
                    va = pos < n && prend(i.a, pos);
                    ++pos;
                    ++pc;
                    break;
                case Op::Debut: va = pos == 0; ++pc; break;
                case Op::Fin: va = pos == n; ++pc; break;
                case Op::DebutLigne:
                    va = pos == 0 || t[(std::size_t)pos - 1] == '\n';
                    ++pc;
                    break;
                case Op::FinLigne: va = pos == n || t[(std::size_t)pos] == '\n'; ++pc; break;
                case Op::DebutMot:
                case Op::FinMot: {
                    const bool avant = pos > 0 && estMot(t[(std::size_t)pos - 1]);
                    const bool apres = pos < n && estMot(t[(std::size_t)pos]);
                    va = i.op == Op::DebutMot ? !avant && apres : avant && !apres;
                    ++pc;
                    break;
                }
                case Op::Saut: pc = i.a; break;
                case Op::Fourche:
                    pile.push_back({Marque::Choix, i.a, pos, 0});
                    ++pc;
                    break;
                case Op::Ouvre: poser(i.a, pos); ++pc; break;
                case Op::Ferme:
                    poser(2 * i.a, reg[(std::size_t)i.b]);
                    poser(2 * i.a + 1, pos);
                    ++pc;
                    break;
                case Op::Branche: poser(i.a, i.b); ++pc; break;
                case Op::Attendu: poser(i.a, pos); ++pc; break;
                case Op::Simple: {
                    const long loin = i.c < 0 ? n : std::min(n, pos + (long)i.c);
                    const long voulu = i.d == kParesseux ? std::min(loin, pos + (long)i.b) : loin;
                    long q = pos;
                    while (q < voulu && prend(i.a, q)) ++q;
                    const long moins = pos + i.b;
                    va = q >= moins;
                    if (!va) break;
                    if (i.d == kGlouton && q > moins)
                        pile.push_back({Marque::Glouton, pc + 1, moins, q});
                    else if (i.d == kParesseux && q < loin)
                        pile.push_back({Marque::Paresseux, pc, q, loin});
                    pos = q;
                    ++pc;
                    break;
                }
                case Op::BoucleDebut:
                    poser(i.a, 0);
                    poser(i.a + 1, -1);
                    ++pc;
                    break;
                case Op::Boucle: {
                    const long faits = reg[(std::size_t)i.a];
                    if ((i.c >= 0 && faits >= i.c) || reg[(std::size_t)i.a + 1] == pos) {
                        pc = i.e;   // assez, ou un tour qui n'a rien pris
                    } else if (faits < i.b) {
                        ++pc;
                    } else if (i.d == kGlouton) {
                        pile.push_back({Marque::Choix, i.e, pos, 0});
                        ++pc;
                    } else {
                        pile.push_back({Marque::Choix, pc + 1, pos, 0});
                        pc = i.e;
                    }
                    break;
                }
                case Op::BoucleEntre:
                    poser(i.a, reg[(std::size_t)i.a] + 1);
                    poser(i.a + 1, pos);
                    ++pc;
                    break;
                case Op::Regard:
                    if (regarder(i, pc, pos)) pc = i.a;
                    else if (i.e >= 0) pc = i.e;
                    else va = false;
                    break;
                case Op::Atomique: {
                    const std::size_t ici = pile.size();
                    long ou = pos;
                    va = sousRecherche(pc + 1, pos, -1, ou);
                    if (va) trancher(ici);
                    pos = ou;
                    pc = i.a;
                    break;
                }
                case Op::Reference: {
                    const int g = groupePris(i.a);
                    va = g >= 0;
                    if (!va) break;
                    const long d = reg[(std::size_t)(2 * g)], l = reg[(std::size_t)(2 * g) + 1] - d;
                    va = l <= n - pos;
                    for (long j = 0; va && j < l; ++j) {
                        const char16_t x = t[(std::size_t)(d + j)];
                        const char16_t y = t[(std::size_t)(pos + j)];
                        va = x == y || (i.b && autreCasse(x) == y);
                    }
                    pos += l;
                    ++pc;
                    break;
                }
                case Op::SiGroupe: {
                    // Dans l'exemple « Mr(s?)\..*?(?(1)her|his) », le groupe est
                    // toujours pris, parfois vide : un jeton vide ne compte pas.
                    const int g = groupePris(i.a);
                    const bool oui = g >= 0 && reg[(std::size_t)(2 * g)] <
                                                   reg[(std::size_t)(2 * g) + 1];
                    pc = oui ? pc + 1 : i.e;
                    break;
                }
                case Op::Dynamique:
                    if (calculer(i, pos)) ++pc;
                    else if (i.b == kSelonCommande) pc = i.e;
                    else va = false;
                    break;
                case Op::FinSous:
                case Op::Succes:
                    if (finExigee < 0 || pos == finExigee) {
                        fin = pos;
                        return true;
                    }
                    va = false;
                    break;
            }
            if (va) continue;
            // reprendre le dernier choix
            for (;;) {
                if (pile.size() <= base) return false;
                Entree& e = pile.back();
                if (e.marque == Marque::Registre) {
                    reg[(std::size_t)e.a] = e.b;
                    pile.pop_back();
                    continue;
                }
                if (e.marque == Marque::Choix) {
                    pc = e.a;
                    pos = e.b;
                    pile.pop_back();
                    break;
                }
                if (e.marque == Marque::Glouton) {
                    pc = e.a;
                    pos = e.c - 1;
                    // le caractère qui doit suivre dit où s'arrêter
                    const Instruction& apres = p.code[(std::size_t)pc];
                    if (apres.op == Op::Classe)
                        while (pos > e.b && !(pos < n && prend(apres.a, pos))) --pos;
                    if (pos > e.b) e.c = pos;
                    else pile.pop_back();
                    break;
                }
                // paresseux : un caractère de plus
                const Instruction& simple = p.code[(std::size_t)e.a];
                if (e.b < e.c && prend(simple.a, e.b)) {
                    pos = ++e.b;
                    pc = e.a + 1;
                    if (e.b >= e.c) pile.pop_back();
                    break;
                }
                pile.pop_back();
            }
        }
    }
};

bool ExpressionReguliere::chercher(const std::u16string& texte, std::size_t depart,
                                   Correspondance& trouvee, const RappelsMotif* rappels) const {
    Execution x(*this, texte, rappels);
    const long n = (long)texte.size();
    for (long d = (long)depart; d <= n; ++d) {
        if (programme->debutSeul && d > 0) return false;
        if (programme->filtre) {
            while (d < n && !programme->premier[texte[(std::size_t)d]]) ++d;
            if (d >= n) return false;
        }
        std::fill(x.reg.begin(), x.reg.end(), -1);
        x.pile.clear();
        x.origine = d;
        long fin;
        if (x.executer(0, d, -1, fin)) {
            trouvee.debut = d;
            trouvee.fin = fin;
            x.lireGroupes(trouvee);
            return true;
        }
    }
    return false;
}

std::shared_ptr<const ExpressionReguliere> ExpressionReguliere::compiler(
    const std::string& motif, const OptionsMotif& o) {
    // Les derniers motifs compilés : une boucle cherche souvent le même.
    struct Garde {
        std::string cle;
        std::shared_ptr<const ExpressionReguliere> re;
    };
    static std::mutex verrou;
    static std::list<Garde> gardes;
    std::string cle = {(char)('0' + o.ignorerCasse), (char)('0' + o.pointToutPrend),
                       (char)('0' + o.ancresDeLigne), (char)('0' + o.espacesLibres)};
    cle += motif;
    {
        std::lock_guard<std::mutex> g(verrou);
        for (auto it = gardes.begin(); it != gardes.end(); ++it)
            if (it->cle == cle) {
                gardes.splice(gardes.begin(), gardes, it);
                return gardes.front().re;
            }
    }
    std::shared_ptr<ExpressionReguliere> re(new ExpressionReguliere);
    re->programme->options = o;
    AnalyseurMotif(motif, *re->programme).compiler();
    std::lock_guard<std::mutex> g(verrou);
    gardes.push_front({cle, re});
    if (gardes.size() > 64) gardes.pop_back();
    return re;
}

std::string remplacerJetons(const std::string& modele, const std::u16string& texte,
                            const Correspondance& c, const ExpressionReguliere& re,
                            const std::function<std::string(const std::string&)>& rendre) {
    std::string r;
    auto part = [&](long d, long f) {
        return d < 0 ? std::string() : versUtf8(texte.data() + d, (std::size_t)(f - d));
    };
    for (std::size_t k = 0; k < modele.size(); ++k) {
        const char suivant = k + 1 < modele.size() ? modele[k + 1] : '\0';
        if (modele[k] != '$' || suivant == '\0') {
            r += modele[k];
            continue;
        }
        if (suivant == '&' || suivant == '0') {
            r += rendre(part(c.debut, c.fin));
            ++k;
        } else if (suivant == '`') {
            r += rendre(part(0, c.debut));
            ++k;
        } else if (suivant == '\'') {
            r += rendre(part(c.fin, (long)texte.size()));
            ++k;
        } else if (suivant >= '1' && suivant <= '9') {
            // « $118$3 » avec trois jetons : « $1 » puis « 18 » (page
            // « Dynamic Regular Expressions »)
            int numero = suivant - '0';
            ++k;
            while (k + 1 < modele.size() && std::isdigit((unsigned char)modele[k + 1]) &&
                   numero * 10 + (modele[k + 1] - '0') <= re.nombreJetons())
                numero = numero * 10 + (modele[++k] - '0');
            std::string valeur;
            if (numero <= (int)c.jetons.size()) {
                const auto& g = c.groupes[(std::size_t)c.jetons[(std::size_t)numero - 1]];
                valeur = part(g.first, g.second);
            }
            r += rendre(valeur);
        } else if (suivant == '<') {
            const std::size_t f = modele.find('>', k);
            if (f == std::string::npos) {
                r += modele[k];
                continue;
            }
            const std::string nom = modele.substr(k + 2, f - k - 2);
            std::string valeur;
            for (const auto& g : re.noms())
                if (g.first == nom && c.groupes[(std::size_t)g.second].first >= 0)
                    valeur = part(c.groupes[(std::size_t)g.second].first,
                                  c.groupes[(std::size_t)g.second].second);
            r += rendre(valeur);
            k = f;
        } else {
            r += modele[k];
        }
    }
    return r;
}

}  // namespace matlibre
