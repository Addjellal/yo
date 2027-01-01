// EntreeSortie.cpp — affichage, formatage à la printf, fichiers.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <memory>
#include <sstream>

#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {

// ------------------------------------------------- moteur de formatage

namespace {

struct Element {
    bool texte = false;
    double nombre = 0;
    std::string chaine;
    // Un élément d'un int64 ou d'un uint64 : sa valeur exacte, que « %d »
    // écrit en entier — le double n'en tient que 53 bits.
    bool entier64 = false;
    Int128 exact = 0;
};

void aplatir(const std::vector<Valeur>& args, std::size_t debut, std::deque<Element>& sortie) {
    for (std::size_t k = debut; k < args.size(); ++k) {
        const Valeur& v = args[k];
        if (v.classe == Classe::Caractere) {
            Element e;
            e.texte = true;
            e.chaine = v.versTexte();
            sortie.push_back(e);
        } else if (v.classe == Classe::Chaine) {
            for (const auto& s : v.chaines) {
                Element e;
                e.texte = true;
                e.chaine = texteVisible(s);
                sortie.push_back(e);
            }
        } else if (v.classe == Classe::Cellule) {
            std::vector<Valeur> contenu(v.cellules.begin(), v.cellules.end());
            aplatir(contenu, 0, sortie);
        } else {
            const bool exact = classe64(v.classe) && v.im.empty();
            for (std::size_t i = 0; i < v.nelem(); ++i) {
                Element e;
                e.nombre = v.re.empty() ? 0.0 : v.re[i];
                if (exact) {
                    e.entier64 = true;
                    e.exact = entierExact(v, i);
                }
                sortie.push_back(e);
            }
        }
    }
}

// Les 64 bits d'un nombre entier : le complément à deux d'un négatif, le plus
// grand au-delà de 2^64.
unsigned long long bitsDe(double x) {
    if (x < 0) return (unsigned long long)(long long)std::max(x, -9223372036854775808.0);
    return x < 18446744073709551616.0 ? (unsigned long long)x : ~0ULL;
}

// Les séquences « \n », « \x5A », « \132 »… d'un format. « sprintf prints all
// text up to the invalid operator or character and discards the rest » : une
// séquence inconnue coupe le texte, et COUPE le dit ; avec GARDER, elle reste.
std::string echapper(const std::string& s, bool garder, bool& coupe) {
    std::string r;
    for (std::size_t k = 0; k < s.size(); ++k) {
        if (s[k] != '\\' || k + 1 >= s.size()) {
            r += s[k];
            continue;
        }
        const char c = s[++k];
        // « \xN » lit tous les chiffres hexadécimaux, « \N » trois octaux.
        if (c == 'x' || (c >= '0' && c <= '7')) {
            const bool hexa = c == 'x';
            std::size_t fin = hexa ? k + 1 : k;
            const std::size_t debut = fin;
            while (fin < s.size() && (hexa ? std::isxdigit((unsigned char)s[fin]) != 0
                                           : s[fin] >= '0' && s[fin] <= '7' && fin < debut + 3))
                ++fin;
            const unsigned long code =
                fin == debut || fin > debut + 8
                    ? 0x10000
                    : std::stoul(s.substr(debut, fin - debut), nullptr, hexa ? 16 : 8);
            if (code <= 0xFFFF) {
                // Un pourcent donné par son code n'ouvre pas d'opérateur.
                if (code == '%') r += "%%";
                else ajouterCode(r, code);
                k = fin - 1;
                continue;
            }
        }
        switch (c) {
            case 'n': r += '\n'; break;
            case 't': r += '\t'; break;
            case 'r': r += '\r'; break;
            case 'a': r += '\a'; break;
            case 'b': r += '\b'; break;
            case 'f': r += '\f'; break;
            case 'v': r += '\v'; break;
            case '\\': r += '\\'; break;
            case '\'': r += '\''; break;
            case '"': r += '"'; break;
            default:
                if (!garder) {
                    coupe = true;
                    return r;
                }
                r += '\\';
                r += c;
                break;
        }
    }
    return r;
}

// Le nombre N de « N$ » en K, que la lecture saute, ou zéro.
std::size_t numeroIdentifiant(const std::string& format, std::size_t& k) {
    std::size_t fin = k;
    while (fin < format.size() && std::isdigit((unsigned char)format[fin])) ++fin;
    if (fin == k || fin > k + 6 || fin >= format.size() || format[fin] != '$') return 0;
    const std::size_t n = std::stoul(format.substr(k, fin - k));
    k = fin + 1;
    return n;
}

// Le bit à bit d'un nombre, double ou simple : « %bx », « %tu »…
unsigned long long motifBinaire(double x, bool simple) {
    if (simple) {
        const float f = (float)x;
        std::uint32_t m;
        std::memcpy(&m, &f, sizeof m);
        return m;
    }
    std::uint64_t m;
    std::memcpy(&m, &x, sizeof m);
    return m;
}

}  // namespace

// « composant:mnemonique » : la forme d'un identifiant d'erreur.
bool ressembleIdentifiant(const std::string& s) {
    if (s.find(':') == std::string::npos) return false;
    if (s.find(' ') != std::string::npos) return false;
    if (s.find('%') != std::string::npos) return false;
    for (char c : s)
        if (!(std::isalnum((unsigned char)c) || c == ':' || c == '_' || c == '-')) return false;
    return true;
}

namespace {

// La première unité de T, qui la perd.
double premiereUnite(std::string& t) {
    if ((unsigned char)t[0] < 0x80) {
        const double c = (double)t[0];
        t.erase(0, 1);
        return c;
    }
    const std::u16string u = versUnites(t);
    t = versUtf8(u.data() + 1, u.size() - 1);
    return (double)u[0];
}

// « Minimum number of characters to print » : la largeur et la précision
// comptent des caractères, là où la bibliothèque C compterait des octets.
std::string cadrer(const std::string& t, const std::string& drapeaux, const std::string& largeur,
                   const std::string& precision) {
    std::string r = t;
    if (!precision.empty())
        r = versUtf8(versUnites(r).substr(0, (std::size_t)std::max(
                                                 0, std::atoi(precision.c_str() + 1))));
    // Une étoile peut rendre une largeur négative : à gauche.
    const int l = std::atoi(largeur.c_str());
    const std::size_t n = compterUnites(r), voulue = (std::size_t)std::abs(l);
    if (voulue <= n) return r;
    const std::string blancs(voulue - n, ' ');
    return l < 0 || drapeaux.find('-') != std::string::npos ? r + blancs : blancs + r;
}

std::string ecrireFormat(const std::string& formatBrut, const std::vector<Valeur>& args,
                         std::size_t debut, bool garder) {
    bool coupe = false;
    std::string format = echapper(formatBrut, garder, coupe);
    std::deque<Element> elements;
    aplatir(args, debut, elements);
    std::string sortie;
    bool consomme = false;
    // « %2$s » nomme son argument. « All the operators in the format specifier
    // must include identifier fields », sinon « the output is truncated at the
    // first switch », et le format ne se répète pas.
    enum { inconnu, suite, numerote } ordre = inconnu;
    // La valeur d'un opérateur ou d'une étoile : la suivante, ou celle de
    // l'argument N. Rend faux s'il n'y en a pas : un tableau n'a pas de numéro.
    auto prendre = [&](std::size_t n, Element& e) {
        if (n == 0) {
            if (elements.empty()) return false;
            e = elements.front();
            elements.pop_front();
            consomme = true;
            return true;
        }
        if (n > args.size() - debut) return false;
        std::deque<Element> seuls;
        aplatir({args[debut + n - 1]}, 0, seuls);
        if (seuls.size() != 1) return false;
        e = seuls.front();
        return true;
    };
    do {
        consomme = false;
        std::size_t k = 0;
        while (k < format.size()) {
            char c = format[k];
            if (c != '%') {
                sortie += c;
                ++k;
                continue;
            }
            if (k + 1 < format.size() && format[k + 1] == '%') {
                sortie += '%';
                k += 2;
                continue;
            }
            std::size_t debutSpec = k;
            ++k;
            const std::size_t numero = numeroIdentifiant(format, k);
            if (ordre == inconnu) ordre = numero > 0 ? numerote : suite;
            if ((numero > 0) != (ordre == numerote)) return sortie;
            std::string drapeaux;
            while (k < format.size() && std::strchr("-+ #0", format[k])) drapeaux += format[k++];
            std::string largeur;
            while (k < format.size() && (std::isdigit((unsigned char)format[k]) ||
                                         format[k] == '*')) {
                if (format[k] == '*') {
                    ++k;
                    Element e;
                    if (prendre(numeroIdentifiant(format, k), e))
                        largeur = formater("%d", (int)e.nombre);
                } else {
                    largeur += format[k++];
                }
            }
            std::string precision;
            if (k < format.size() && format[k] == '.') {
                precision += format[k++];
                while (k < format.size() && (std::isdigit((unsigned char)format[k]) ||
                                             format[k] == '*')) {
                    if (format[k] == '*') {
                        ++k;
                        Element e;
                        if (prendre(numeroIdentifiant(format, k), e))
                            precision += formater("%d", (int)e.nombre);
                    } else {
                        precision += format[k++];
                    }
                }
            }
            // « %bx », « %tu »… : le motif binaire du nombre.
            char sousType = 0;
            if (k + 1 < format.size() && (format[k] == 'b' || format[k] == 't') &&
                std::strchr("xXou", format[k + 1]))
                sousType = format[k++];
            while (k < format.size() && std::strchr("hlLqjzt", format[k])) ++k;
            if (k >= format.size() && k == debutSpec + 1) {
                sortie += '%';      // un pourcent seul, tout à la fin
                break;
            }
            // Un opérateur inconnu coupe le texte, comme une séquence inconnue.
            if (k >= format.size() || !std::strchr("diuoxXfeEgGcs", format[k])) return sortie;
            char conversion = format[k++];
            std::string spec = "%" + drapeaux + largeur + precision;

            // Plus d'arguments : MATLAB s'arrête au premier opérateur.
            Element e;
            if (!prendre(numero, e)) return sortie;
            if (e.texte && std::strchr("diuxXo", conversion)) {
                // Une chaîne se déroule en codes de caractères.
                if (e.chaine.empty()) continue;
                e.nombre = premiereUnite(e.chaine);
                if (!e.chaine.empty()) elements.push_front(e);
                e.texte = false;
            }
            if (sousType != 0) {
                sortie += formater((spec + "ll" + conversion).c_str(),
                                   motifBinaire(e.nombre, sousType == 't'));
                continue;
            }
            // Un nombre lu en texte : « MATLAB converts values that correspond
            // to valid character codes to characters », et « %s » écrit pi en
            // « 3.141593e+00 ».
            if (!e.texte && (conversion == 's' || conversion == 'c')) {
                if (e.nombre >= 0 && e.nombre <= 0xFFFF && e.nombre == std::floor(e.nombre)) {
                    e.texte = true;
                    e.chaine.clear();
                    ajouterCode(e.chaine, (unsigned long)e.nombre);
                    conversion = 's';
                } else {
                    conversion = 'd';   // un entier négatif reste un entier
                }
            }
            // « If you specify a value that does not fit the conversion […]
            // MATLAB may override the specified conversion » : un nombre
            // fractionnaire n'a pas d'écriture entière, il passe en « %e »,
            // comme pour « %d ».
            if (std::strchr("uxXo", conversion) && !e.entier64 &&
                (!std::isfinite(e.nombre) || e.nombre != std::floor(e.nombre)))
                conversion = 'd';
            switch (conversion) {
                case 'd':
                case 'i': {
                    if (e.entier64) {
                        // Le texte exact, cadré comme « %d » l'aurait cadré.
                        sortie += formater(("%" + drapeaux + largeur + "s").c_str(),
                                           texteEntier(e.exact).c_str());
                    } else if (!std::isfinite(e.nombre)) {
                        std::string t = std::isnan(e.nombre)
                                            ? "NaN"
                                            : (e.nombre > 0 ? "Inf" : "-Inf");
                        sortie += formater(("%" + drapeaux + largeur + "s").c_str(),
                                           t.c_str());
                    } else if (e.nombre != std::floor(e.nombre)) {
                        // Une valeur non entière passe en « %e », comme dans
                        // MATLAB : sprintf('%d', 3.5) vaut '3.500000e+00'.
                        // Le « %g » d'avant rendait '3.5', qu'un programme
                        // relisant la sortie prenait pour un entier mal écrit.
                        sortie += formater((spec + "e").c_str(), e.nombre);
                    } else if (std::fabs(e.nombre) >= 9.2e18) {
                        // Au-delà de 2^63, la conversion en long long déborde
                        // (comportement indéfini) : 1e20 s'écrivait
                        // -9223372036854775808. L'entier s'écrit en entier.
                        sortie += formater(("%" + drapeaux + largeur + ".0f").c_str(),
                                           e.nombre);
                    } else {
                        sortie += formater((spec + "lld").c_str(), (long long)e.nombre);
                    }
                    break;
                }
                case 'u': {
                    if (e.entier64) {
                        sortie += formater(("%" + drapeaux + largeur + "s").c_str(),
                                           texteEntier(e.exact).c_str());
                        break;
                    }
                    sortie += formater((spec + "llu").c_str(), bitsDe(e.nombre));
                    break;
                }
                case 'f':
                case 'e':
                case 'E':
                case 'g':
                case 'G': {
                    const double x = !e.texte           ? e.nombre
                                     : e.chaine.empty() ? 0.0
                                                        : premiereUnite(e.chaine);
                    if (std::isnan(x) || std::isinf(x)) {
                        // « %.1f » ne doit pas tronquer « Inf » a « I » : la
                        // precision ne s'applique pas au texte de secours.
                        std::string t = std::isnan(x) ? "NaN" : (x > 0 ? "Inf" : "-Inf");
                        std::string specTexte = "%" + drapeaux + largeur + "s";
                        sortie += formater(specTexte.c_str(), t.c_str());
                    } else {
                        std::string s2 = spec;
                        s2 += conversion;
                        sortie += formater(s2.c_str(), x);
                    }
                    break;
                }
                case 'x':
                case 'X':
                case 'o': {
                    std::string s2 = spec + "ll";
                    s2 += conversion;
                    sortie += formater(s2.c_str(), e.entier64 ? (unsigned long long)e.exact
                                                              : bitsDe(e.nombre));
                    break;
                }
                case 'c': {
                    if (e.texte && !e.chaine.empty()) {
                        std::string un;
                        ajouterCode(un, (unsigned long)premiereUnite(e.chaine));
                        sortie += cadrer(un, drapeaux, largeur, "");
                        if (!e.chaine.empty()) elements.push_front(e);
                    }
                    break;
                }
                case 's':
                default: {
                    // Écrit d'un trait : « \0 » n'y met pas fin.
                    std::string t = e.chaine;
                    if (spec != "%")
                        t = estAscii(t) ? formater((spec + "s").c_str(), t.c_str())
                                        : cadrer(t, drapeaux, largeur, precision);
                    sortie += t;
                    break;
                }
            }
        }
        if (!consomme || coupe || ordre == numerote) break;
    } while (!elements.empty());
    return sortie;
}

}  // namespace

std::string formatFragment(const std::string& format, const std::vector<Valeur>& args,
                           std::size_t debut) {
    return ecrireFormat(format, args, debut, true);
}

std::string formatMessage(const std::string& format, const std::vector<Valeur>& args,
                          std::size_t debut) {
    std::string s = formatFragment(format, args, debut);
    reunirMoities(s, false);
    return s;
}

std::string formatMatlab(const std::string& format, const std::vector<Valeur>& args,
                         std::size_t debut) {
    std::string s = ecrireFormat(format, args, debut, false);
    reunirMoities(s, false);
    return s;
}

namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

// La table des fichiers ouverts est commune au processus, donc aux fils
// d'un parfor, qui ouvraient, écrivaient et fermaient leurs fichiers dans
// la même std::map sans verrou — une course, qui pouvait corrompre la
// table. Tout accès passe désormais par ce verrou, et un flux se prend
// par un shared_ptr : fermé par un autre fil, il reste valide le temps de
// la lecture en cours.
std::mutex& verrouFichiers() {
    static std::mutex verrou;
    return verrou;
}
std::map<int, std::shared_ptr<std::fstream>>& fichiers() {
    static std::map<int, std::shared_ptr<std::fstream>> table;
    return table;
}
// Ce que fopen(fid) redit d'un fichier ouvert.
struct FicheFichier {
    std::string nom, mode = "rb", machine = "ieee-le";
    Encodage encodage = Encodage::Utf8;
    // La seconde moitié d'un caractère que fread(…, 'char') a dû couper, pour
    // la lecture suivante si elle reprend à cet octet.
    char16_t moitie = 0;
    std::streamoff apres = -1;
};
std::map<int, FicheFichier>& fichesFichiers() {
    static std::map<int, FicheFichier> table;
    return table;
}
FicheFichier ficheDe(int fid) {
    std::lock_guard<std::mutex> garde(verrouFichiers());
    auto f = fichesFichiers().find(fid);
    return f == fichesFichiers().end() ? FicheFichier() : f->second;
}
Encodage encodageDe(int fid) { return ficheDe(fid).encodage; }
std::shared_ptr<std::fstream> chercherFlux(int fid) {
    std::lock_guard<std::mutex> garde(verrouFichiers());
    auto f = fichiers().find(fid);
    return f == fichiers().end() ? nullptr : f->second;
}

static void ecrireDisp(Interpreteur& it, const Valeur& v) {
    std::ostream& os = it.sortie();
    if (v.classe == Classe::Caractere) {
        const int l = v.nlignes();
        for (int i = 0; i < l; ++i) {
            std::string ligne = ligneTexte(v, (std::size_t)i);
            reunirMoities(ligne);
            os << ligne << "\n";
        }
        if (l == 0) os << "\n";
        os << std::flush;
        return;
    }
    if (v.classe == Classe::Chaine && v.estScalaire()) {
        os << (v.chaines.empty() ? std::string() : pourEcran(texteVisible(v.chaines[0]))) << "\n";
        return;
    }
    if (it.estCarte(v)) {
        ecrireCarte(os, it, v, it.formatCompact);
        return;
    }
    if (v.classe == Classe::Objet && crochetVueGraphique) {
        Valeur vue;
        if (crochetVueGraphique(it, v, vue)) {
            ecrireValeur(os, vue, (int)it.format, it.formatCompact, 80);
            return;
        }
    }
    if (v.estScalaire() && (v.estNumerique() || v.classe == Classe::Logique) &&
        !v.estComplexe() && !v.estCreux()) {
        // les entiers et les logiques se serrent : « disp(true) » écrit
        // « 1 » après trois espaces, comme MATLAB
        const bool serre = classeEntiere(v.classe) || v.classe == Classe::Logique;
        os << (serre ? "   " : "     ")
           << (classeEntiere(v.classe)
                   ? texteEntier(entierExact(v, 0))   // exact : disp(intmax('int64'))
                   : rendreScalaire(v.re[0], (int)it.format, v.classe == Classe::Simple))
           << "\n";
        return;
    }
    // « disp prints nothing for built-in types [...] when the value is
    // empty » ; un tableau d'objets vide montre ses propriétés.
    if (v.estVide() && v.classe != Classe::Objet) return;
    ecrireValeur(os, it.vueVisible(v), (int)it.format, it.formatCompact, 80);
}

FONCTION(fnDisp) {
    INUTILISE
    exigerArguments(args, 1, 1, "disp");
    ecrireDisp(it, args[0]);
    it.montrerAffichage();
    return {};
}

// « display(x) » ecrit « x = ... » ; « display('texte') » ecrit le texte
// seul. MATLAB fait la difference par « inputname » : un argument qui est
// une variable a un nom, une expression n'en a pas.
FONCTION(fnDisplay) {
    INUTILISE
    exigerArguments(args, 1, 2, "display");
    std::string nom = args.size() > 1 ? args[1].versTexte() : it.nomArgument(0);
    if (nom.empty()) {
        // Sans nom, « display » vaut « disp » : c'est ce que fait MATLAB
        // pour « display('texte') ».
        std::vector<Valeur> seul{args[0]};
        Arguments passage(seul);
        return fnDisp(it, passage, 0);
    }
    afficherResultat(it, nom, args[0]);
    return {};
}

FONCTION(fnSprintf) {
    INUTILISE
    exigerArguments(args, 1, 0, "sprintf");
    return {Valeur::texte(formatMatlab(args[0].versTexte(), args, 1))};
}

FONCTION(fnFprintf) {
    INUTILISE
    exigerArguments(args, 1, 0, "fprintf");
    std::size_t debut = 0;
    int fid = 1;
    if (args[0].estNumerique() && args.size() > 1 && !args[0].estVide()) {
        fid = (int)args[0].scal();
        debut = 1;
    }
    if (debut >= args.size()) return {};
    std::string texte = formatMatlab(args[debut].versTexte(), args, debut + 1);
    // On vide le tampon : un script long doit montrer sa progression.
    // « When printing to the screen, nbytes is the number of characters » ;
    // dans un fichier, ce que son encodage écrit.
    double ecrits = nargout > 0 ? (double)compterUnites(texte) : 0;
    if (fid == 1 || fid == 2) {
        reunirMoities(texte);
        (fid == 1 ? it.sortie() : it.erreurSortie()) << texte << std::flush;
    } else {
        auto f = chercherFlux(fid);
        if (!f) erreur("MATLAB:badfid", formater("Invalid file identifier %d.", fid));
        texte = encoder(std::move(texte), encodageDe(fid));
        ecrits = (double)texte.size();
        *f << texte;
    }
    if (nargout > 0) return {Valeur::scalaire(ecrits)};
    return {};
}

FONCTION(fnPrintf) {
    INUTILISE
    exigerArguments(args, 1, 0, "printf");
    it.sortie() << formatMatlab(args[0].versTexte(), args, 1) << std::flush;
    return {};
}

// NaN et les infinis s'ecrivent comme MATLAB les ecrit : NaN, Inf, -Inf,
// et non comme la bibliotheque C (nan, inf).
static bool nonFini(double x, std::string& s) {
    if (std::isnan(x)) {
        s = "NaN";
        return true;
    }
    if (std::isinf(x)) {
        s = x < 0 ? "-Inf" : "Inf";
        return true;
    }
    return false;
}

FONCTION(fnNum2str) {
    INUTILISE
    exigerArguments(args, 1, 2, "num2str");
    exigerNumerique(args[0], "num2str");
    if (args.size() > 1 && !args[1].estTexte() && !args[1].estChaine())
        exigerNumerique(args[1], "num2str");
    const Valeur& v = args[0];
    if (v.estTexte() || v.estChaine()) return {Valeur::texte(v.versTexte())};
    // Un tableau d'entiers, sans format donné : ses valeurs exactes, en
    // colonnes de la largeur du plus long, deux blancs entre elles, comme
    // MATLAB — num2str(intmax('int64')) a ses dix-neuf chiffres.
    if (classeEntiere(v.classe) && v.im.empty() && args.size() == 1 && !v.estVide()) {
        std::size_t largeur = 0;
        std::vector<std::string> textes(v.nelem());
        for (std::size_t k = 0; k < textes.size(); ++k) {
            textes[k] = texteEntier(entierExact(v, k));
            largeur = std::max(largeur, textes[k].size());
        }
        const int l = v.nlignes(), c = (int)(v.nelem() / (std::size_t)std::max(1, l));
        std::vector<std::string> lignes((std::size_t)l);
        for (int i = 0; i < l; ++i)
            for (int j = 0; j < c; ++j)
                lignes[(std::size_t)i] += formater(
                    "%*s", (int)largeur + 2,
                    textes[(std::size_t)i + (std::size_t)j * (std::size_t)l].c_str());
        std::size_t tete = std::string::npos;
        for (const auto& ligne : lignes) tete = std::min(tete, ligne.find_first_not_of(' '));
        for (auto& ligne : lignes) ligne.erase(0, tete == std::string::npos ? 0 : tete);
        if (lignes.size() == 1) return {Valeur::texte(lignes[0])};
        std::vector<Valeur> parts;
        for (const auto& ligne : lignes) parts.push_back(Valeur::texte(ligne));
        return {concatener(parts, 0)};
    }
    if (args.size() > 1 && (args[1].estTexte() || args[1].estChaine()))
        return {Valeur::texte(formatMatlab(args[1].versTexte(), {v}, 0))};
    int chiffres = args.size() > 1 ? (int)args[1].scal() : 0;
    // Sans précision donnée, MATLAB garde quatre chiffres après celui des
    // unités du plus grand élément, cinq significatifs au moins :
    // num2str(pi) vaut '3.1416', num2str(123.456) '123.456'. Le « %.4g »
    // d'avant rendait '3.142' et '123.5'.
    int significatifs = 5;
    if (chiffres <= 0) {
        double plusGrand = 0;
        for (double x : v.re)
            if (std::isfinite(x)) plusGrand = std::max(plusGrand, std::fabs(x));
        for (double y : v.im)
            if (std::isfinite(y)) plusGrand = std::max(plusGrand, std::fabs(y));
        if (plusGrand > 0)
            significatifs = std::min(17, std::max((int)std::floor(std::log10(plusGrand)) + 5, 5));
    }
    auto un = [&](double x, double y) {
        std::string s;
        if (nonFini(x, s)) {
        } else if (chiffres > 0) s = formater("%.*g", chiffres, x);
        else if (x == std::floor(x) && std::fabs(x) < 1e15) s = formater("%.0f", x);
        else s = formater("%.*g", significatifs, x);
        if (y != 0) {
            std::string si;
            if (!nonFini(std::fabs(y), si))
                si = (chiffres > 0) ? formater("%.*g", chiffres, std::fabs(y))
                                    : formater("%.*g", significatifs, std::fabs(y));
            s += (y < 0 ? "-" : "+") + si + "i";
        }
        return s;
    };
    if (v.estScalaire())
        return {Valeur::texte(un(v.re.empty() ? 0 : v.re[0], v.im.empty() ? 0 : v.im[0]))};
    // Un tableau réel, sans précision donnée : le format de MATLAB, une
    // largeur commune à tous les nombres — « %N.0f » pour des entiers,
    // N = chiffres + 2 ; « %N.Pg » sinon, P = 4 décimales après les unités
    // du plus grand (5 au moins), N = P + 7 —, puis les blancs de tête
    // communs à toutes les lignes ôtés : num2str([1 2.5]) vaut
    // '1         2.5', num2str([1 10 100]) '1   10  100'.
    if (v.im.empty() && chiffres <= 0 && !v.estVide()) {
        bool entiers = true, negatif = false, nonFinis = false;
        double plusGrand = 0;
        for (double x : v.re) {
            if (!std::isfinite(x)) nonFinis = true;
            else if (x != std::floor(x)) entiers = false;
            if (x < 0) negatif = true;
            if (std::isfinite(x)) plusGrand = std::max(plusGrand, std::fabs(x));
        }
        std::string format;
        if (entiers) {
            int dgt = plusGrand == 0 ? 1 : (int)std::floor(std::log10(plusGrand)) + 1;
            if (nonFinis) dgt = std::max(dgt, 3);   // « NaN », « Inf » : trois chiffres
            format = formater("%%%d.0f", dgt + (negatif ? 1 : 0) + 2);
        } else {
            int ndgt = plusGrand == 0 ? 0 : (int)std::floor(std::log10(plusGrand));
            ndgt = std::min(16, std::max(ndgt + 5, 5));
            format = formater("%%%d.%dg", ndgt + 7 + (negatif ? 1 : 0), ndgt);
        }
        const int l = v.nlignes(), c = (int)(v.nelem() / (std::size_t)std::max(1, l));
        std::vector<std::string> lignes((std::size_t)l);
        for (int i = 0; i < l; ++i)
            for (int j = 0; j < c; ++j) {
                const double x = v.re[(std::size_t)i + (std::size_t)j * (std::size_t)l];
                std::string t;
                if (nonFini(x, t)) {
                    // la largeur du format, comme sprintf l'aurait donnée
                    int largeurFormat = std::atoi(format.c_str() + 1);
                    t = formater("%*s", largeurFormat, t.c_str());
                } else {
                    t = formater(format.c_str(), x);
                }
                lignes[(std::size_t)i] += t;
            }
        std::size_t tete = std::string::npos;
        for (const auto& ligne : lignes)
            tete = std::min(tete, ligne.find_first_not_of(' ') == std::string::npos
                                      ? ligne.size()
                                      : ligne.find_first_not_of(' '));
        for (auto& ligne : lignes) ligne.erase(0, tete);
        if (lignes.size() == 1) return {Valeur::texte(lignes[0])};
        std::vector<Valeur> parts;
        for (const auto& ligne : lignes) parts.push_back(Valeur::texte(ligne));
        return {concatener(parts, 0)};
    }
    // Une ligne par ligne de la matrice, colonnes séparées par deux blancs.
    int l = v.nlignes(), c = v.ncolonnes();
    std::vector<std::string> lignes;
    std::size_t largeur = 0;
    std::vector<std::vector<std::string>> cellules((std::size_t)l);
    for (int i = 0; i < l; ++i)
        for (int j = 0; j < c; ++j) {
            std::size_t k = (std::size_t)i + (std::size_t)j * l;
            std::string s = un(v.re[k], v.im.empty() ? 0 : v.im[k]);
            largeur = std::max(largeur, s.size());
            cellules[(std::size_t)i].push_back(s);
        }
    for (int i = 0; i < l; ++i) {
        std::string ligne;
        for (int j = 0; j < c; ++j) {
            if (j) ligne += "  ";
            ligne += formater("%*s", (int)largeur, cellules[(std::size_t)i][(std::size_t)j].c_str());
        }
        lignes.push_back(ligne);
    }
    if (lignes.size() == 1) return {Valeur::texte(lignes[0])};
    std::vector<Valeur> parts;
    for (const auto& s : lignes) parts.push_back(Valeur::texte(s));
    return {concatener(parts, 0)};
}

FONCTION(fnInt2str) {
    INUTILISE
    exigerNumerique(args[0], "int2str");
    // Un entier est déjà rond : ses valeurs exactes, sans repasser par un double.
    if (classeEntiere(args[0].classe)) {
        std::vector<Valeur> a = {args[0]};
        return fnNum2str(it, a, 1);
    }
    Valeur r = appliquerReel(args[0], [](double x) {
        return (x < 0) ? -std::floor(-x + 0.5) : std::floor(x + 0.5);
    });
    std::vector<Valeur> a = {r};
    return fnNum2str(it, a, 1);
}

FONCTION(fnMat2str) {
    INUTILISE
    exigerArguments(args, 1, 2, "mat2str");
    exigerNumerique(args[0], "mat2str");
    if (args.size() > 1) exigerNumerique(args[1], "mat2str");
    const Valeur& v = args[0];
    int chiffres = args.size() > 1 ? (int)args[1].scal() : 15;
    if (v.estTexte()) return {Valeur::texte("\"" + v.versTexte() + "\"")};
    std::string s;
    bool crochets = !v.estScalaire();
    if (v.classe == Classe::Logique) {
        if (crochets) s += "[";
        for (int i = 0; i < v.nlignes(); ++i) {
            if (i) s += ";";
            for (int j = 0; j < v.ncolonnes(); ++j) {
                if (j) s += " ";
                s += v.re[(std::size_t)i + (std::size_t)j * v.nlignes()] != 0 ? "true" : "false";
            }
        }
        if (crochets) s += "]";
        return {Valeur::texte(s)};
    }
    if (crochets) s += "[";
    for (int i = 0; i < v.nlignes(); ++i) {
        if (i) s += ";";
        for (int j = 0; j < v.ncolonnes(); ++j) {
            if (j) s += " ";
            std::size_t k = (std::size_t)i + (std::size_t)j * v.nlignes();
            std::string t;
            if (classeEntiere(v.classe) && v.im.empty()) s += texteEntier(entierExact(v, k));
            else s += nonFini(v.re[k], t) ? t : formater("%.*g", chiffres, v.re[k]);
            if (!v.im.empty() && v.im[k] != 0) {
                if (nonFini(v.im[k], t))
                    s += (t[0] == '-' ? "" : "+") + t + "i";
                else
                    s += formater("%+.*gi", chiffres, v.im[k]);
            }
        }
    }
    if (crochets) s += "]";
    return {Valeur::texte(s)};
}

FONCTION(fnStr2double) {
    INUTILISE
    exigerArguments(args, 1, 1, "str2double");
    const Valeur& v = args[0];
    if (v.classe == Classe::Cellule) {
        // « str2double returns NaN for cells that are not text » : une case
        // qui porte déjà un nombre n'est pas lue.
        std::vector<std::string> textes;
        for (const auto& c : v.cellules)
            textes.push_back(c.estTexte() || (c.estChaine() && c.estScalaire()) ? c.versTexte()
                                                                              : std::string());
        return {nombresDeTextes(textes, v.dims)};
    }
    if (v.classe == Classe::Chaine) return {nombresDeTextes(v.chaines, v.dims)};
    return {nombresDeTextes({v.estTexte() ? v.versTexte() : std::string()}, {1, 1})};
}

FONCTION(fnStr2num) {
    INUTILISE
    exigerArguments(args, 1, 1, "str2num");
    std::string s = args[0].versTexte();
    try {
        it.executerTexte("matlibre__str2num__ = [" + s + "];", "<str2num>");
        Valeur v = it.lireVariable("matlibre__str2num__");
        it.effacerVariable("matlibre__str2num__");
        return {v};
    } catch (const ErreurMatlab&) {
        return {Valeur::vide()};
    }
}

// ------------------------------------------------------------- sscanf

// Analyse syntaxique du format de sscanf. On avance en parallele dans le
// format et dans le texte ; le format est repete tant qu'il consomme
// quelque chose, comme le fait MATLAB.
namespace {

struct ResultatScan {
    std::vector<double> nombres;
    std::string caracteres;
    bool queDesCaracteres = true;
    std::size_t compte = 0;
    std::size_t position = 0;   // indice, base 1, du premier caractere non lu
    std::string erreur;
};

void sauterBlancs(const std::string& s, std::size_t& i) {
    while (i < s.size() && std::isspace((unsigned char)s[i])) ++i;
}

bool lireNombre(const std::string& s, std::size_t& i, char conversion,
                std::size_t largeur, double& valeur) {
    sauterBlancs(s, i);
    std::size_t debut = i;
    std::size_t fin = (largeur == 0) ? s.size() : std::min(s.size(), i + largeur);
    if (debut >= fin) return false;
    std::string morceau = s.substr(debut, fin - debut);
    const char* texte = morceau.c_str();
    char* apres = nullptr;
    if (conversion == 'd' || conversion == 'i' || conversion == 'u') {
        long long v = std::strtoll(texte, &apres, 10);
        if (apres == texte) return false;
        valeur = (double)v;
    } else if (conversion == 'x') {
        long long v = std::strtoll(texte, &apres, 16);
        if (apres == texte) return false;
        valeur = (double)v;
    } else if (conversion == 'o') {
        long long v = std::strtoll(texte, &apres, 8);
        if (apres == texte) return false;
        valeur = (double)v;
    } else {
        double v = std::strtod(texte, &apres);
        if (apres == texte) return false;
        valeur = v;
    }
    i = debut + (std::size_t)(apres - texte);
    return true;
}

ResultatScan scannerTexte(const std::string& texte, const std::string& format,
                          std::size_t maximum) {
    ResultatScan r;
    std::size_t i = 0;
    bool progresse = true;
    while (progresse && i <= texte.size()) {
        progresse = false;
        std::size_t f = 0;
        bool echec = false;
        while (f < format.size()) {
            char c = format[f];
            if (std::isspace((unsigned char)c)) {
                sauterBlancs(texte, i);
                ++f;
                continue;
            }
            if (c != '%') {
                sauterBlancs(texte, i);
                if (i < texte.size() && texte[i] == c) { ++i; ++f; progresse = true; continue; }
                echec = true;
                break;
            }
            ++f;
            if (f < format.size() && format[f] == '%') {
                sauterBlancs(texte, i);
                if (i < texte.size() && texte[i] == '%') { ++i; ++f; progresse = true; continue; }
                echec = true;
                break;
            }
            bool ignorer = false;
            if (f < format.size() && format[f] == '*') { ignorer = true; ++f; }
            std::size_t largeur = 0;
            while (f < format.size() && std::isdigit((unsigned char)format[f])) {
                largeur = largeur * 10 + (std::size_t)(format[f] - '0');
                ++f;
            }
            // Les modificateurs de longueur du C sont acceptes et ignores.
            while (f < format.size() && std::strchr("hlLqjzt", format[f])) ++f;
            if (f >= format.size()) { echec = true; break; }
            char conversion = format[f++];
            if (conversion == 'c') {
                const std::string pris = debutUnites(texte, i, largeur == 0 ? 1 : largeur);
                const std::size_t n = compterUnites(pris);
                if (n < std::max<std::size_t>(largeur, 1)) { echec = true; break; }
                if (!ignorer) {
                    r.caracteres += pris;
                    r.compte += n;
                }
                i += pris.size();
                progresse = true;
            } else if (conversion == 's') {
                sauterBlancs(texte, i);
                std::size_t debut = i;
                std::size_t unites = 0;
                while (i < texte.size() && !std::isspace((unsigned char)texte[i]) &&
                       (largeur == 0 || unites < largeur)) {
                    const bool ascii = (unsigned char)texte[i] < 0x80;
                    const std::string un = ascii ? std::string() : debutUnites(texte, i, 1);
                    unites += ascii ? 1 : compterUnites(un);
                    i += ascii ? 1 : un.size();
                }
                if (i == debut) { echec = true; break; }
                if (!ignorer) {
                    r.caracteres += texte.substr(debut, i - debut);
                    r.compte += unites;
                }
                progresse = true;
            } else {
                double valeur = 0;
                if (!lireNombre(texte, i, conversion, largeur, valeur)) { echec = true; break; }
                if (!ignorer) {
                    r.nombres.push_back(valeur);
                    r.queDesCaracteres = false;
                    ++r.compte;
                }
                progresse = true;
            }
            if (maximum != 0 && r.compte >= maximum) { echec = true; break; }
        }
        if (echec && !progresse) break;
        if (maximum != 0 && r.compte >= maximum) break;
        if (echec) continue;
    }
    r.position = compterUnites(texte.substr(0, i)) + 1;
    return r;
}

}  // namespace

FONCTION(fnSscanf) {
    INUTILISE
    exigerArguments(args, 2, 3, "sscanf");
    std::string texte = args[0].versTexte();
    std::string format = args[1].versTexte();
    std::size_t maximum = 0;
    int lignes = -1, colonnes = -1;
    if (args.size() > 2 && !args[2].estVide()) {
        const Valeur& taille = args[2];
        if (taille.nelem() == 1) {
            double v = taille.scal();
            if (std::isfinite(v) && v > 0) maximum = (std::size_t)v;
        } else if (taille.nelem() >= 2) {
            lignes = (int)taille.re[0];
            double c = taille.re[1];
            if (std::isfinite(c)) {
                colonnes = (int)c;
                if (lignes > 0 && colonnes > 0) maximum = (std::size_t)(lignes * colonnes);
            }
        }
    }
    ResultatScan r = scannerTexte(texte, format, maximum);
    Valeur sortie;
    if (r.queDesCaracteres && !r.caracteres.empty()) {
        sortie = Valeur::texte(r.caracteres);
    } else {
        std::vector<double> v = r.nombres;
        for (char16_t c : versUnites(r.caracteres)) v.push_back((double)c);
        sortie = Valeur::matrice((int)v.size(), v.empty() ? 0 : 1);
        for (std::size_t k = 0; k < v.size(); ++k) sortie.re[k] = v[k];
        if (lignes > 0 && !v.empty()) {
            int total = (int)v.size();
            int nc = (colonnes > 0) ? colonnes : (total + lignes - 1) / lignes;
            // MATLAB remplit colonne par colonne et complete par des zeros.
            Valeur m = Valeur::matrice(lignes, nc, 0.0);
            for (int k = 0; k < total && k < lignes * nc; ++k) m.re[(std::size_t)k] = v[(std::size_t)k];
            sortie = m;
        }
    }
    std::vector<Valeur> sorties{sortie};
    if (nargout >= 2) sorties.push_back(Valeur::scalaire((double)r.compte));
    if (nargout >= 3) sorties.push_back(Valeur::texte(r.erreur));
    if (nargout >= 4) sorties.push_back(Valeur::scalaire((double)r.position));
    return sorties;
}

// ------------------------------------------------------------- erreurs

static bool texteVide(const Valeur& v) {
    if (v.classe == Classe::Chaine) return v.estVide() || (v.nelem() == 1 && v.versTexte().empty());
    return v.classe != Classe::Structure && v.estVide();
}

// « The structure must contain at least one of » message, identifier, stack
// (pages error et rethrow).
static void exigerChampsErreur(const Valeur& s, const char* fonction) {
    if (s.nelem() != 1 ||
        !(s.aChamp("message") || s.aChamp("identifier") || s.aChamp("stack")))
        erreur(std::string("MATLAB:") + fonction + ":InvalidInput",
               std::string("The structure given to ") + fonction +
                   " must be scalar and have a 'message', 'identifier' or 'stack' field.");
}

FONCTION(fnError) {
    INUTILISE
    if (args.empty()) erreur("MATLAB:error", "Not enough input arguments.");
    // « If all inputs to error are empty, MATLAB does not throw an error. »
    if (std::all_of(args.begin(), args.end(), [](const Valeur& v) { return texteVide(v); }))
        return {};
    if (args[0].estStructure()) {
        // « The error function displays the message as specified and does not
        // convert special characters » ; la pile donnée est celle de l'erreur.
        exigerChampsErreur(args[0], "error");
        ErreurMatlab e = Interpreteur::erreurDe(args[0]);
        e.pileFigee = !e.pile.empty();
        throw e;
    }
    std::string premier = args[0].versTexte();
    if (args.size() > 1 && ressembleIdentifiant(premier))
        erreur(premier, formatMessage(args[1].versTexte(), args, 2));
    if (args.size() == 1 && ressembleIdentifiant(premier) && premier.find(' ') ==
                                                                 std::string::npos)
        erreur(premier, premier);
    // « If you only use one input argument with error, then MATLAB does not
    // convert "\n" to a line break. »
    erreur("", args.size() == 1 ? premier : formatMessage(premier, args, 1));
}

// L'état d'un avertissement, sous la forme que « warning » rend et
// reprend : une structure à deux champs, identifier et state.
static Valeur etatAvertissement(const Interpreteur& it, const std::string& cible) {
    Valeur e = Valeur::structureVide();
    e.poserChamp("identifier", Valeur::texte(cible));
    bool actif = (cible == "all") ? it.avertissementsActifs
                                  : (it.avertissementsActifs &&
                                     !it.avertissementsEteints.count(cible));
    e.poserChamp("state", Valeur::texte(actif ? "on" : "off"));
    return e;
}

FONCTION(fnWarning) {
    INUTILISE
    if (args.empty()) return {};
    // « warning(etat) » reprend l'état rendu par un appel précédent : c'est
    // ainsi qu'on éteint un avertissement le temps d'un calcul, puis qu'on
    // rétablit exactement ce qui était en place — sans supposer que tout
    // était allumé au départ.
    if (args[0].estStructure() && args[0].aChamp("identifier") && args[0].aChamp("state")) {
        std::size_t n = std::max<std::size_t>(1, args[0].nelem());
        for (std::size_t k = 0; k < n; ++k) {
            std::string cible = args[0].champ("identifier", k).versTexte();
            bool allumer = args[0].champ("state", k).versTexte() == "on";
            if (cible == "all") it.avertissementsActifs = allumer;
            else if (allumer) it.avertissementsEteints.erase(cible);
            else it.avertissementsEteints.insert(cible);
        }
        return {};
    }
    std::string premier = args[0].versTexte();
    if (premier == "query") {
        std::string cible = args.size() > 1 ? args[1].versTexte() : "all";
        return {etatAvertissement(it, cible)};
    }
    if (premier == "off" || premier == "on") {
        std::string cible = args.size() > 1 ? args[1].versTexte() : "all";
        // L'état d'avant se lit avant de changer quoi que ce soit : c'est
        // lui que l'appelant recevra s'il demande une sortie.
        Valeur avant = etatAvertissement(it, cible);
        if (cible == "all") it.avertissementsActifs = (premier == "on");
        else if (premier == "off") it.avertissementsEteints.insert(cible);
        else it.avertissementsEteints.erase(cible);
        if (nargout >= 1) return {avant};
        return {};
    }
    std::string id, message;
    if (args.size() > 1 && ressembleIdentifiant(premier)) {
        id = premier;
        message = formatMessage(args[1].versTexte(), args, 2);
    } else {
        // « You must specify more than one input argument with warning if you
        // want MATLAB to convert special characters ».
        message = args.size() == 1 ? premier : formatMessage(premier, args, 1);
    }
    it.avertir(message, id);
    return {};
}

// [MESSAGE,ID] = LASTWARN() rend le dernier avertissement ; LASTWARN(MSG)
// et LASTWARN(MSG,ID) le remplacent — LASTWARN('') l'efface —, en rendant
// celui d'avant quand on le demande.
FONCTION(fnLastwarn) {
    INUTILISE
    exigerArguments(args, 0, 2, "lastwarn");
    std::vector<Valeur> avant = {Valeur::texte(it.dernierAvertissement),
                                 Valeur::texte(it.dernierAvertissementId)};
    if (!args.empty()) {
        it.dernierAvertissement = args[0].versTexte();
        it.dernierAvertissementId = args.size() > 1 ? args[1].versTexte() : std::string();
    }
    if (nargout <= 1) avant.resize(1);
    return avant;
}

FONCTION(fnLasterr) {
    INUTILISE
    return {Valeur::texte(it.dernierMessage)};
}

FONCTION(fnMException) {
    INUTILISE
    exigerArguments(args, 1, 0, "MException");
    // « MATLAB generates the stack only when it throws the exception. »
    return {it.objetErreur([&] {
        ErreurMatlab e(args[0].versTexte(),
                       args.size() > 1 ? formatMessage(args[1].versTexte(), args, 2) : "");
        e.pileFigee = true;
        return e;
    }())};
}

static void exigerException(Interpreteur& it, const Valeur& v, const char* fonction) {
    if (!it.estException(v) || v.nelem() != 1)
        erreur(std::string("MATLAB:") + fonction + ":InvalidInput",
               std::string("Input to ") + fonction + " must be a scalar MException object.");
}

// rethrow(ME) « handles the stack trace differently from error, assert, and
// throw » : la pile est celle de l'erreur d'origine. Une erreur jamais levée
// n'en a pas ; elle prend celle d'ici. rethrow(S), S une structure : « If the
// stack field is specified, the stack of the rethrown error will be set to
// that value. Otherwise, the stack will be set to the line at which the
// rethrow occurs. »
FONCTION(fnRethrow) {
    INUTILISE
    exigerArguments(args, 1, 1, "rethrow");
    if (args[0].classe == Classe::Structure) exigerChampsErreur(args[0], "rethrow");
    else exigerException(it, args[0], "rethrow");
    ErreurMatlab e = Interpreteur::erreurDe(args[0]);
    e.pileFigee = !e.pile.empty();
    throw e;
}

// throw(ME) « creates the stack trace from the location where MATLAB calls
// the function » ; throwAsCaller(ME), de celle d'où la fonction est appelée.
static ErreurMatlab erreurNeuve(Interpreteur& it, const Valeur& v, const char* fonction) {
    exigerException(it, v, fonction);
    ErreurMatlab e = Interpreteur::erreurDe(v);
    e.pile.clear();
    e.fonctionNative.clear();
    return e;
}

FONCTION(fnThrow) {
    INUTILISE
    exigerArguments(args, 1, 1, "throw");
    throw erreurNeuve(it, args[0], "throw");
}

FONCTION(fnThrowAsCaller) {
    INUTILISE
    exigerArguments(args, 1, 1, "throwAsCaller");
    ErreurMatlab e = erreurNeuve(it, args[0], "throwAsCaller");
    e.passerCadre = true;
    throw e;
}

// ME = addCause(ME, CAUSE) range CAUSE au bout de ME.cause, une colonne.
FONCTION(fnAddCause) {
    INUTILISE
    exigerArguments(args, 2, 2, "addCause");
    exigerException(it, args[0], "addCause");
    exigerException(it, args[1], "addCause");
    Valeur base = args[0];
    std::vector<Valeur> causes = base.champ("cause").cellules;
    causes.push_back(args[1]);
    Valeur c = Valeur::celluleDims({(int)causes.size(), 1});
    c.cellules = std::move(causes);
    base.poserChamp("cause", c);
    return {base};
}

// TEXTE = getReport(ME, TYPE, 'hyperlinks', LIENS) : le texte que MATLAB
// écrit pour cette erreur ('extended'), ou son seul message ('basic'). Il n'y
// a pas de liens ici : l'option se vérifie, et ne change rien.
FONCTION(fnGetReport) {
    INUTILISE
    exigerArguments(args, 1, 4, "getReport");
    exigerException(it, args[0], "getReport");
    auto choix = [&](std::size_t k, std::initializer_list<const char*> permis) {
        std::string mot = args[k].versTexte();
        for (char& c : mot) c = (char)std::tolower((unsigned char)c);
        for (const char* p : permis)
            if (mot == p) return mot;
        erreur("MATLAB:MException:getReport:InvalidOption",
               "Invalid option '" + args[k].versTexte() + "' for getReport.");
    };
    const std::string type = args.size() > 1 ? choix(1, {"extended", "basic"}) : "extended";
    if (args.size() > 2) {
        choix(2, {"hyperlinks"});
        if (args.size() < 4)
            erreur("MATLAB:MException:getReport:InvalidOption",
                   "The 'hyperlinks' option of getReport needs a value.");
        choix(3, {"default", "on", "off"});
    }
    ErreurMatlab e = Interpreteur::erreurDe(args[0]);
    return {Valeur::texte(type == "basic" ? e.message : rapportException(e))};
}

// MException.last : la dernière erreur que rien n'a attrapée.
FONCTION(fnDerniereException) {
    INUTILISE
    exigerArguments(args, 0, 1, "MException.last");
    if (!args.empty()) {
        if (args[0].versTexte() != "reset")
            erreur("MATLAB:MException:last:InvalidOption",
                   "The only option of MException.last is 'reset'.");
        it.derniereException = Valeur();
        return {};
    }
    if (it.derniereException.classe != Classe::Objet) {
        ErreurMatlab vide("", "");
        vide.pileFigee = true;
        return {it.objetErreur(vide)};
    }
    return {it.derniereException};
}

// -------------------------------------------------------------- fichiers

// L'ordre des octets : « 'ieee-be' », « 'b' » disent le poids fort en tête.
static bool grosBoutiste(const Valeur& v, const char* fonction) {
    std::string m = v.versTexte();
    for (auto& c : m) c = (char)std::tolower((unsigned char)c);
    if (m == "b" || m == "ieee-be" || m == "s" || m == "ieee-be.l64") return true;
    if (m == "n" || m == "native" || m == "l" || m == "ieee-le" || m == "a" ||
        m == "ieee-le.l64")
        return false;
    throw ErreurMatlab(std::string("MATLAB:") + fonction + ":InvalidMachineFormat",
                       "Invalid machine format.");
}

FONCTION(fnFopen) {
    INUTILISE
    exigerArguments(args, 1, 4, "fopen");
    // « [filename,permission,machinefmt,encodingOut] = fopen(fileID) ».
    if (args.size() == 1 && args[0].estNumerique() && args[0].nelem() == 1) {
        const int fid = (int)args[0].scal();
        const bool ouvert = chercherFlux(fid) != nullptr;
        const FicheFichier d = ficheDe(fid);
        std::vector<Valeur> r;
        for (const std::string& t :
             {d.nom, d.mode, d.machine, std::string(nomEncodage(d.encodage))})
            r.push_back(Valeur::texte(ouvert ? t : std::string()));
        r.resize((std::size_t)std::clamp(nargout, 1, 4));
        return r;
    }
    std::string nom = args[0].versTexte();
    std::string mode = args.size() > 1 ? args[1].versTexte() : "r";
    FicheFichier fiche;
    fiche.nom = nom;
    fiche.mode = mode;
    if (args.size() > 2 && grosBoutiste(args[2], "fopen")) fiche.machine = "ieee-be";
    if (args.size() > 3) fiche.encodage = encodageNomme(args[3].versTexte());
    // « + » ajoute la lecture à l'écriture, ou l'inverse.
    const bool deuxSens = mode.find('+') != std::string::npos;
    std::ios::openmode drapeaux = std::ios::in;
    if (mode.find('w') != std::string::npos) drapeaux = std::ios::out | std::ios::trunc;
    else if (mode.find('a') != std::string::npos) drapeaux = std::ios::out | std::ios::app;
    if (deuxSens) drapeaux |= std::ios::in | std::ios::out;
    // Binaire par défaut, comme MATLAB : le mode texte se demande par « t »
    // ('rt', 'wt'). Ouvert en texte, un fichier écrit sous Windows voyait
    // chaque octet 0x0A devenir 0x0D 0x0A — un Parquet, un fichier écrit
    // par fwrite, n'étaient plus lisibles. Sous Linux et macOS, rien ne
    // change : les deux modes y sont le même.
    if (mode.find('t') == std::string::npos) drapeaux |= std::ios::binary;
    auto f = std::make_shared<std::fstream>(nom, drapeaux);
    if (!f->is_open()) {
        if (nargout >= 2) return {Valeur::scalaire(-1), Valeur::texte("No such file or directory")};
        return {Valeur::scalaire(-1)};
    }
    int fid;
    {
        std::lock_guard<std::mutex> garde(verrouFichiers());
        static int prochain = 3;
        fid = prochain++;
        fichiers()[fid] = f;
        fichesFichiers()[fid] = fiche;
    }
    if (nargout >= 2) return {Valeur::scalaire(fid), Valeur::texte("")};
    return {Valeur::scalaire(fid)};
}

FONCTION(fnFclose) {
    INUTILISE
    exigerArguments(args, 1, 1, "fclose");
    std::lock_guard<std::mutex> garde(verrouFichiers());
    if (args[0].estTexte() && args[0].versTexte() == "all") {
        fichiers().clear();
        Interpreteur::signalerFichiersChanges();
        return {Valeur::scalaire(0)};
    }
    int fid = (int)args[0].scal();
    auto f = fichiers().find(fid);
    if (f == fichiers().end()) return {Valeur::scalaire(-1)};
    f->second->close();
    fichiers().erase(f);
    // Un .m qu'on vient d'écrire doit être trouvé, et non sa version
    // d'avant (le dossier courant est gardé en mémoire). Les autres
    // fichiers n'y changent rien : une boucle qui écrit des CSV ne fait pas
    // relire le dossier.
    auto nomFerme = fichesFichiers().find(fid);
    if (nomFerme != fichesFichiers().end()) {
        const std::string& n = nomFerme->second.nom;
        if (n.size() >= 2 && n[n.size() - 2] == '.' && (n.back() == 'm' || n.back() == 'M'))
            Interpreteur::signalerFichiersChanges();
    }
    return {Valeur::scalaire(0)};
}

std::shared_ptr<std::fstream> fluxDe(int fid) {
    auto f = chercherFlux(fid);
    if (!f) erreur("MATLAB:badfid", formater("Invalid file identifier %d.", fid));
    return f;
}

FONCTION(fnFgetl) {
    INUTILISE
    exigerArguments(args, 1, 1, "fgetl");
    std::string ligne;
    const int fid = (int)args[0].scal();
    if (!std::getline(*fluxDe(fid), ligne)) return {Valeur::scalaire(-1)};
    if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
    return {Valeur::texte(decoder(ligne, encodageDe(fid)))};
}

FONCTION(fnFgets) {
    INUTILISE
    exigerArguments(args, 1, 2, "fgets");
    std::string ligne;
    const int fid = (int)args[0].scal();
    if (!std::getline(*fluxDe(fid), ligne)) return {Valeur::scalaire(-1)};
    return {Valeur::texte(decoder(ligne + "\n", encodageDe(fid)))};
}

FONCTION(fnFeof) {
    INUTILISE
    exigerArguments(args, 1, 1, "feof");
    return {Valeur::booleen(fluxDe((int)args[0].scal())->eof())};
}

FONCTION(fnFrewind) {
    INUTILISE
    exigerArguments(args, 1, 1, "frewind");
    auto flux = fluxDe((int)args[0].scal());
    auto& f = *flux;
    f.clear();
    f.seekg(0);
    // Un fichier ouvert en ecriture a lui aussi un curseur a ramener :
    // ne replacer que celui de lecture laissait le prochain fwrite ou il
    // en etait.
    f.seekp(0);
    return {};
}

// La position courante dans le fichier. Un flux en echec — apres la fin,
// par exemple — refuse de la dire ; on efface l'etat le temps de la lire
// et on le remet, pour que FEOF garde sa reponse.
FONCTION(fnFtell) {
    INUTILISE
    exigerArguments(args, 1, 1, "ftell");
    auto flux = fluxDe((int)args[0].scal());
    auto& f = *flux;
    std::ios::iostate etat = f.rdstate();
    f.clear();
    std::streampos position = f.tellg();
    if (position == std::streampos(-1)) position = f.tellp();
    f.clear(etat);
    if (position == std::streampos(-1)) return {Valeur::scalaire(-1)};
    return {Valeur::scalaire((double)position)};
}

// « bof », « cof » et « eof » — ou -1, 0 et 1 — disent d'ou compter le
// decalage. Le curseur de lecture et celui d'ecriture partagent le meme
// tampon : un seul deplacement suffit, et en deplacer deux ferait deux
// fois le chemin quand on compte depuis la position courante.
FONCTION(fnFseek) {
    INUTILISE
    exigerArguments(args, 2, 3, "fseek");
    auto flux = fluxDe((int)args[0].scal());
    auto& f = *flux;
    std::streamoff decalage = (std::streamoff)args[1].scal();
    std::ios::seekdir depuis = std::ios::beg;
    if (args.size() > 2) {
        std::string origine;
        if (args[2].estTexte() || args[2].estChaine()) {
            origine = args[2].versTexte();
        } else {
            double v = args[2].scal();
            origine = v < 0 ? "bof" : (v > 0 ? "eof" : "cof");
        }
        for (auto& c : origine) c = (char)std::tolower((unsigned char)c);
        if (origine == "bof" || origine == "-1") depuis = std::ios::beg;
        else if (origine == "cof" || origine == "0") depuis = std::ios::cur;
        else if (origine == "eof" || origine == "1") depuis = std::ios::end;
        else
            throw ErreurMatlab("MATLAB:fseek:invalidOrigin",
                               "Invalid origin. Origin must be 'bof', 'cof', or 'eof'.");
    }
    f.clear();
    f.seekg(decalage, depuis);
    if (f.fail()) {
        f.clear();
        f.seekp(decalage, depuis);
        if (f.fail()) {
            f.clear();
            return {Valeur::scalaire(-1)};
        }
    }
    return {Valeur::scalaire(0)};
}

// L'etat du flux, dit en clair. « clear » l'efface, comme dans MATLAB :
// c'est ce qui permet de reprendre la lecture apres une tentative ratee.
FONCTION(fnFerror) {
    INUTILISE
    exigerArguments(args, 1, 2, "ferror");
    auto flux = fluxDe((int)args[0].scal());
    auto& f = *flux;
    bool effacer = args.size() > 1 && args[1].versTexte() == "clear";
    std::string message;
    double numero = 0;
    if (f.bad()) {
        message = "Erreur d'acces au fichier.";
        numero = -1;
    } else if (f.fail() && !f.eof()) {
        message = "La derniere operation sur ce fichier a echoue.";
        numero = -1;
    }
    if (effacer) f.clear();
    if (nargout >= 2) return {Valeur::texte(message), Valeur::scalaire(numero)};
    return {Valeur::texte(message)};
}

// La precision dit combien d'octets fait un element, comment les lire, et
// quelle classe rendre. « uint8 » les rend en double, « *uint8 » et
// « uint8=>uint8 » gardent la classe, « uint8=>double » la laisse tomber :
// c'est la convention de MATLAB, et « *char » en est l'usage le plus
// courant, pour lire un fichier texte d'un coup.
struct PrecisionES {
    int octets = 1;
    bool flottant = false;
    bool signe = false;
    // « The MATLAB char type is not a fixed size, and the number of bytes
    // depends on the encoding scheme associated with the file » (page fread).
    bool caracteres = false;
    Classe classe = Classe::Double;
};

static bool typeDePrecision(const std::string& nom, int& octets, bool& flottant,
                            bool& signe, Classe& classe) {
    struct Entree { const char* nom; int octets; bool flottant; bool signe; Classe classe; };
    static const Entree table[] = {
        {"uint8", 1, false, false, Classe::UInt8},
        {"uchar", 1, false, false, Classe::UInt8},
        {"unsigned char", 1, false, false, Classe::UInt8},
        {"char", 1, false, false, Classe::Caractere},
        {"char*1", 1, false, false, Classe::Caractere},
        {"int8", 1, false, true, Classe::Int8},
        {"schar", 1, false, true, Classe::Int8},
        {"signed char", 1, false, true, Classe::Int8},
        {"uint16", 2, false, false, Classe::UInt16},
        {"ushort", 2, false, false, Classe::UInt16},
        {"int16", 2, false, true, Classe::Int16},
        {"short", 2, false, true, Classe::Int16},
        {"uint32", 4, false, false, Classe::UInt32},
        {"uint", 4, false, false, Classe::UInt32},
        {"ulong", 4, false, false, Classe::UInt32},
        {"int32", 4, false, true, Classe::Int32},
        {"int", 4, false, true, Classe::Int32},
        {"long", 4, false, true, Classe::Int32},
        {"uint64", 8, false, false, Classe::UInt64},
        {"int64", 8, false, true, Classe::Int64},
        {"single", 4, true, true, Classe::Simple},
        {"float", 4, true, true, Classe::Simple},
        {"float32", 4, true, true, Classe::Simple},
        {"real*4", 4, true, true, Classe::Simple},
        {"double", 8, true, true, Classe::Double},
        {"float64", 8, true, true, Classe::Double},
        {"real*8", 8, true, true, Classe::Double},
    };
    for (const auto& e : table)
        if (nom == e.nom) {
            octets = e.octets; flottant = e.flottant; signe = e.signe; classe = e.classe;
            return true;
        }
    return false;
}

static PrecisionES lirePrecision(std::string nom, const char* fonction) {
    for (auto& c : nom) c = (char)std::tolower((unsigned char)c);
    while (!nom.empty() && nom.front() == ' ') nom.erase(nom.begin());
    while (!nom.empty() && nom.back() == ' ') nom.pop_back();
    std::string source = nom, cible;
    bool garder = false;
    if (!source.empty() && source[0] == '*') {
        source = source.substr(1);
        cible = source;
        garder = true;
    }
    std::size_t fleche = source.find("=>");
    if (fleche != std::string::npos) {
        cible = source.substr(fleche + 2);
        source = source.substr(0, fleche);
        garder = true;
    }
    PrecisionES p;
    Classe classeSource = Classe::Double;
    if (!typeDePrecision(source, p.octets, p.flottant, p.signe, classeSource))
        throw ErreurMatlab(std::string("MATLAB:") + fonction + ":unsupportedPrecision",
                           "Unsupported precision '" + nom + "'.");
    p.caracteres = source == "char";
    p.classe = Classe::Double;
    if (garder) {
        int o; bool fl, si; Classe classeCible;
        if (!cible.empty() && typeDePrecision(cible, o, fl, si, classeCible))
            p.classe = classeCible;
        else
            p.classe = classeSource;
    }
    return p;
}

static double decoderElement(const char* tampon, const PrecisionES& p) {
    if (p.flottant) {
        if (p.octets == 4) { float x; std::memcpy(&x, tampon, 4); return (double)x; }
        double x; std::memcpy(&x, tampon, 8); return x;
    }
    unsigned long long brut = 0;
    for (int i = 0; i < p.octets; ++i)
        brut |= (unsigned long long)(unsigned char)tampon[i] << (8 * i);
    if (!p.signe) return (double)brut;
    if (p.octets == 8) return (double)(long long)brut;
    unsigned long long borne = 1ULL << (8 * p.octets);
    if (brut >= borne / 2) return (double)brut - (double)borne;
    return (double)brut;
}

static void encoderElement(std::ostream& f, double x, const PrecisionES& p) {
    char tampon[8];
    if (p.flottant) {
        if (p.octets == 4) { float y = (float)x; std::memcpy(tampon, &y, 4); }
        else { std::memcpy(tampon, &x, 8); }
    } else {
        long long entier = (long long)x;
        unsigned long long brut = (unsigned long long)entier;
        for (int i = 0; i < p.octets; ++i)
            tampon[i] = (char)(unsigned char)((brut >> (8 * i)) & 0xFF);
    }
    f.write(tampon, p.octets);
}

FONCTION(fnFread) {
    INUTILISE
    exigerArguments(args, 1, 5, "fread");
    const int fid = (int)args[0].scal();
    auto flux = fluxDe(fid);
    auto& f = *flux;
    const FicheFichier fiche = ficheDe(fid);
    // Combien d'éléments, et sur combien de lignes : « Inf », « n »,
    // « [m n] », « [m Inf] ».
    std::size_t combien = (std::size_t)-1, lignes = 0, rang = 1;
    if (args.size() > 1 && !args[1].estTexte() && !args[1].estChaine()) {
        rang = 2;
        const Valeur& t = args[1];
        for (double x : t.re)
            if (std::isnan(x) || x < 0 || t.nelem() > 2)
                erreur("MATLAB:badsize_mx", "Size argument must be a nonnegative scalar, [m n], or [m Inf].");
        if (t.nelem() == 2) {
            if (!std::isfinite(t.re[0]))
                erreur("MATLAB:badsize_mx", "The number of rows must be finite.");
            lignes = (std::size_t)t.re[0];
            if (std::isfinite(t.re[1])) combien = lignes * (std::size_t)t.re[1];
            else if (lignes == 0) combien = 0;
        } else if (t.nelem() == 1 && std::isfinite(t.re[0])) {
            combien = (std::size_t)t.re[0];
        }
    }
    PrecisionES p;
    std::size_t parSaut = 1;      // « 'N*uint8' » : N éléments entre deux sauts
    if (rang < args.size()) {
        std::string nom = args[rang++].versTexte();
        const std::size_t etoile = nom.find('*');
        if (etoile != std::string::npos && etoile > 0 &&
            std::all_of(nom.begin(), nom.begin() + (std::ptrdiff_t)etoile,
                        [](unsigned char c) { return std::isdigit(c) || c == ' '; })) {
            parSaut = (std::size_t)std::max(1, std::atoi(nom.c_str()));
            nom = nom.substr(etoile + 1);
        }
        p = lirePrecision(nom, "fread");
    }
    std::streamoff saut = 0;
    if (rang < args.size() && !args[rang].estTexte() && !args[rang].estChaine())
        saut = (std::streamoff)args[rang++].scal();
    const bool renverse = rang < args.size() ? grosBoutiste(args[rang], "fread")
                                             : fiche.machine == "ieee-be";
    const bool exact = classe64(p.classe) && !p.flottant;
    std::vector<double> valeurs;
    std::vector<Int128> exacts;
    std::vector<char> tampon((std::size_t)p.octets);
    std::size_t lus = 0;
    const bool enUtf8 = p.caracteres && saut == 0 && fiche.encodage == Encodage::Utf8;
    if (enUtf8 && fiche.moitie != 0 && lus < combien &&
        fiche.apres == (std::streamoff)f.tellg()) {
        valeurs.push_back((double)fiche.moitie);
        ++lus;
    }
    char16_t moitie = 0;
    while (enUtf8 && lus < combien) {
        const int tete = f.get();
        if (tete == std::char_traits<char>::eof()) break;
        std::string s(1, (char)tete);
        // Les octets de suite, tant qu'ils en sont.
        for (int reste = tete >= 0xF0 ? 3 : tete >= 0xE0 ? 2 : tete >= 0xC2 ? 1 : 0;
             reste > 0 && f.peek() != std::char_traits<char>::eof() && (f.peek() & 0xC0) == 0x80;
             --reste)
            s += (char)f.get();
        for (char16_t c : versUnites(s)) {
            if (lus >= combien) {
                moitie = c;
                break;
            }
            valeurs.push_back((double)c);
            ++lus;
        }
    }
    if (moitie != 0 || fiche.moitie != 0) {
        const std::streamoff apres = moitie != 0 ? (std::streamoff)f.tellg() : -1;
        std::lock_guard<std::mutex> garde(verrouFichiers());
        auto ouverte = fichesFichiers().find(fid);
        if (ouverte != fichesFichiers().end()) {
            ouverte->second.moitie = moitie;
            ouverte->second.apres = apres;
        }
    }
    while (!enUtf8 && lus < combien && f.read(tampon.data(), p.octets)) {
        if (renverse) std::reverse(tampon.begin(), tampon.end());
        if (exact) {
            unsigned long long brut = 0;
            for (int i = 0; i < p.octets; ++i)
                brut |= (unsigned long long)(unsigned char)tampon[(std::size_t)i] << (8 * i);
            exacts.push_back(saturer128(p.octets == 8
                                            ? (p.signe ? (Int128)(long long)brut : (Int128)brut)
                                            : (Int128)decoderElement(tampon.data(), p),
                                        p.classe));
        } else {
            valeurs.push_back(decoderElement(tampon.data(), p));
        }
        ++lus;
        if (saut > 0 && lus % parSaut == 0) f.ignore(saut);
    }
    // Une matrice se remplit colonne par colonne, complétée par des zéros.
    Dims d{(int)lus, 1};
    if (lignes > 0 || (args.size() > 1 && args[1].estNumerique() && args[1].nelem() == 2))
        d = {(int)lignes, lignes ? (int)((lus + lignes - 1) / lignes) : 0};
    const double lues = (double)lus;
    Valeur r;
    if (exact) {
        exacts.resize(produitDims(d), 0);
        r = valeurEntiers64(p.classe, d, exacts);
    } else {
        valeurs.resize(produitDims(d), 0.0);
        r = Valeur::matriceDims(d);
        r.re = valeurs;
        if (p.classe != Classe::Double) r.classe = p.classe;
        if (classeEntiere(p.classe))
            for (auto& x : r.re) x = saturer(x, p.classe);
    }
    if (nargout < 2) return {r};
    return {r, Valeur::scalaire(lues)};
}

// « fscanf(fid, format) » : le meme decodage que sscanf, mais sur ce qui
// reste du fichier. La position avance de ce qui a ete lu, si bien qu'un
// second appel poursuit la lecture.
FONCTION(fnFscanf) {
    exigerArguments(args, 2, 3, "fscanf");
    const int fid = (int)args[0].scal();
    auto flux = fluxDe(fid);
    auto& f = *flux;
    std::string reste((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    f.clear();
    const Encodage encodage = encodageDe(fid);
    std::vector<Valeur> passees;
    passees.push_back(Valeur::texte(decoder(reste, encodage)));
    passees.push_back(args[1]);
    if (args.size() > 2) passees.push_back(args[2]);
    Arguments sousArgs(passees);
    // Quatre sorties demandees : la quatrieme est la position atteinte,
    // dont on a besoin pour replacer le curseur.
    auto sorties = fnSscanf(it, sousArgs, 4);
    // Ce que le format n'a pas consomme doit rester lisible : on replace
    // le curseur juste apres la derniere position atteinte.
    std::size_t consomme = reste.size();
    if (sorties.size() >= 4) {
        double position = sorties[3].scal();
        if (position >= 1 && position <= (double)reste.size() + 1) {
            const std::size_t n = (std::size_t)position - 1;
            consomme = encodage == Encodage::Utf8 ? octetsPourUnites(reste, n) : n;
        }
    }
    f.clear();
    f.seekg(-(std::streamoff)(reste.size() - consomme), std::ios::cur);
    sorties.resize((std::size_t)std::max(nargout, 1));
    return sorties;
}

FONCTION(fnFwrite) {
    INUTILISE
    exigerArguments(args, 2, 5, "fwrite");
    const int fid = (int)args[0].scal();
    auto flux = fluxDe(fid);
    auto& f = *flux;
    const FicheFichier fiche = ficheDe(fid);
    const Valeur v = args[1].estChaine() ? Valeur::texte(args[1].versTexte()) : args[1];
    PrecisionES p;
    std::size_t rang = 2;
    if (args.size() > 2) p = lirePrecision(args[rang++].versTexte(), "fwrite");
    std::streamoff saut = 0;
    if (rang < args.size() && !args[rang].estTexte() && !args[rang].estChaine())
        saut = (std::streamoff)args[rang++].scal();
    const bool renverse = rang < args.size() ? grosBoutiste(args[rang], "fwrite")
                                             : fiche.machine == "ieee-be";
    // 'char' écrit des caractères, dans l'encodage du fichier ; 'uint8', le
    // défaut, le code de chacun.
    if (v.estTexte() && p.caracteres && saut == 0) {
        const std::string s = encoder(v.versTexte(), fiche.encodage);
        f.write(s.data(), (std::streamsize)s.size());
        return {Valeur::scalaire((double)v.nelem())};
    }
    const bool exact = aEntiers64(v) && !p.flottant;
    for (std::size_t k = 0; k < v.re.size(); ++k) {
        // « skip » : des octets à sauter avant chaque valeur.
        if (saut > 0) f.seekp(saut, std::ios::cur);
        std::ostringstream un;
        if (exact) {
            const unsigned long long brut = (unsigned long long)entierExact(v, k);
            for (int i = 0; i < p.octets; ++i) un.put((char)(unsigned char)(brut >> (8 * i)));
        } else {
            encoderElement(un, v.re[k], p);
        }
        std::string octets = un.str();
        if (renverse) std::reverse(octets.begin(), octets.end());
        f.write(octets.data(), (std::streamsize)octets.size());
    }
    return {Valeur::scalaire((double)v.nelem())};
}

FONCTION(fnFileread) {
    INUTILISE
    // « text = fileread(filename,Encoding=encoding) »
    exigerArguments(args, 1, 3, "fileread");
    Encodage encodage = Encodage::Utf8;
    if (args.size() > 1) {
        std::string option = args[1].versTexte();
        for (char& c : option) c = (char)std::tolower((unsigned char)c);
        if (args.size() < 3 || option != "encoding")
            erreur("MATLAB:fileread:InvalidOption", "The only option of fileread is Encoding.");
        encodage = encodageNomme(args[2].versTexte());
    }
    std::ifstream f(args[0].versTexte(), std::ios::binary);
    if (!f) erreur("MATLAB:fileread:cannotOpenFile",
                   "Could not open file " + args[0].versTexte() + ".");
    std::ostringstream ss;
    ss << f.rdbuf();
    return {Valeur::texte(decoder(ss.str(), encodage))};
}

FONCTION(fnFilewrite) {
    INUTILISE
    exigerArguments(args, 2, 2, "filewrite");
    {
        std::ofstream f(args[0].versTexte(), std::ios::binary);
        f << encoder(args[1].versTexte(), Encodage::Utf8);
    }
    Interpreteur::signalerFichiersChanges();
    return {};
}

FONCTION(fnInput) {
    INUTILISE
    exigerArguments(args, 1, 2, "input");
    it.sortie() << args[0].versTexte() << std::flush;
    std::string ligne;
    if (!std::getline(std::cin, ligne)) return {Valeur::vide()};
    it.affichage.noterSaisie(ligne + "\n");
    bool brut = args.size() > 1 && args[1].versTexte() == "s";
    if (brut) return {Valeur::texte(ligne)};
    if (ligne.empty()) return {Valeur::vide()};
    std::vector<Valeur> a = {Valeur::texte(ligne)};
    return fnStr2num(it, a, 1);
}

}  // namespace

bool formatNomme(const std::string& nom, Format& format) {
    static const std::map<std::string, Format> formats = {
        {"short", Format::Court},
        {"long", Format::Long},
        {"shorte", Format::CourtE},
        {"longe", Format::LongE},
        {"shortg", Format::CourtG},
        {"longg", Format::LongG},
        {"hex", Format::Hex},
        {"rat", Format::Rationnel},
        {"bank", Format::Banque},
        {"+", Format::Plus}};
    std::string mode;
    for (char c : nom)
        if (c != ' ') mode += (char)std::tolower((unsigned char)c);
    const auto f = formats.find(mode);
    if (f == formats.end()) return false;
    format = f->second;
    return true;
}

namespace {

FONCTION(fnFormat) {
    INUTILISE
    if (args.empty()) {
        // « format » tout seul revient au réglage de départ, « short »
        // et « loose », comme dans MATLAB.
        it.format = Format::Court;
        it.formatCompact = false;
        return {};
    }
    // MATLAB ignore la casse et les blancs : « format longG », « format
    // longg », « format long g » (deux arguments) et format('long g') se
    // valent.
    std::string mode;
    for (const Valeur& a : args)
        for (char c : a.versTexte())
            if (c != ' ') mode += (char)std::tolower((unsigned char)c);
    if (formatNomme(mode, it.format)) {}
    else if (mode == "compact") it.formatCompact = true;
    else if (mode == "loose") it.formatCompact = false;
    return {};
}

// --------------------------------------------------------- fichiers texte

FONCTION(fnDlmwrite) {
    INUTILISE
    exigerArguments(args, 2, 3, "dlmwrite");
    exigerNumerique(args[1], "dlmwrite");
    std::string sep = args.size() > 2 ? args[2].versTexte() : ",";
    std::ofstream f(args[0].versTexte());
    const Valeur& v = args[1];
    for (int i = 0; i < v.nlignes(); ++i) {
        for (int j = 0; j < v.ncolonnes(); ++j) {
            if (j) f << sep;
            f << formater("%g", v.re[(std::size_t)i + (std::size_t)j * v.nlignes()]);
        }
        f << "\n";
    }
    return {};
}

FONCTION(fnDlmread) {
    INUTILISE
    exigerArguments(args, 1, 2, "dlmread");
    std::ifstream f(args[0].versTexte());
    if (!f) erreur("MATLAB:dlmread:FileNotFound", "File not found.");
    std::string sep = args.size() > 1 ? args[1].versTexte() : ",";
    char separateur = sep.empty() ? ',' : sep[0];
    std::vector<std::vector<double>> lignes;
    std::string ligne;
    while (std::getline(f, ligne)) {
        if (ligne.empty()) continue;
        std::vector<double> valeurs;
        std::string courant;
        for (char c : ligne) {
            if (c == separateur || (separateur == ' ' && std::isspace((unsigned char)c))) {
                if (!courant.empty()) valeurs.push_back(std::atof(courant.c_str()));
                courant.clear();
            } else {
                courant += c;
            }
        }
        if (!courant.empty()) valeurs.push_back(std::atof(courant.c_str()));
        lignes.push_back(valeurs);
    }
    std::size_t colonnes = 0;
    for (auto& l : lignes) colonnes = std::max(colonnes, l.size());
    Valeur r = Valeur::matrice((int)lignes.size(), (int)colonnes);
    for (std::size_t i = 0; i < lignes.size(); ++i)
        for (std::size_t j = 0; j < lignes[i].size(); ++j)
            r.re[i + j * lignes.size()] = lignes[i][j];
    return {r};
}

FONCTION(fnCsvread) {
    INUTILISE
    return fnDlmread(it, args, nargout);
}
FONCTION(fnCsvwrite) {
    INUTILISE
    exigerNumerique(args[1], "csvwrite");
    std::vector<Valeur> a = {args[0], args[1], Valeur::texte(",")};
    return fnDlmwrite(it, a, nargout);
}

}  // namespace

void enregistrerEntreeSortie(Interpreteur& it) {
    it.enregistrer("disp", fnDisp, "es", "disp  Affiche une valeur sans son nom.");
    it.enregistrer("display", fnDisplay, "es", "display  Affiche une valeur avec son nom.");
    it.enregistrer("sprintf", fnSprintf, "es", "sprintf  Formate dans une chaine.");
    it.enregistrer("sscanf", fnSscanf, "es", "sscanf  Lit des donnees depuis une chaine.");
    it.enregistrer("fscanf", fnFscanf, "es",
                   "fscanf  Lit des donnees formatees dans un fichier.");
    it.enregistrer("fprintf", fnFprintf, "es", "fprintf  Ecrit du texte formate.");
    it.enregistrer("printf", fnPrintf, "es", "printf  Ecrit du texte formate (sortie standard).");
    it.enregistrer("num2str", fnNum2str, "es", "num2str  Nombre vers texte.");
    it.enregistrer("int2str", fnInt2str, "es", "int2str  Entier arrondi vers texte.");
    it.enregistrer("mat2str", fnMat2str, "es", "mat2str  Matrice vers texte relisible.");
    it.enregistrer("str2double", fnStr2double, "es", "str2double  Texte vers nombre.");
    it.enregistrer("str2num", fnStr2num, "es", "str2num  Evalue un texte comme expression.");
    it.enregistrer("error", fnError, "es", "error  Leve une erreur.");
    it.enregistrer("warning", fnWarning, "es", "warning  Emet un avertissement.");
    it.enregistrer("lasterr", fnLasterr, "es", "lasterr  Dernier message d'erreur.");
    it.enregistrer("lastwarn", fnLastwarn, "es",
                   "lastwarn  Dernier avertissement : message et identifiant.");
    it.enregistrer("MException", fnMException, "es", "MException  Construit une exception.");
    it.enregistrer("rethrow", fnRethrow, "es", "rethrow  Relance une exception.");
    it.enregistrer("throw", fnThrow, "es", "throw  Lance une exception.");
    it.enregistrer("throwAsCaller", fnThrowAsCaller, "es",
                   "throwAsCaller  Lance une exception au nom de l'appelant.");
    it.enregistrer("addCause", fnAddCause, "es", "addCause  Ajoute une cause a une exception.");
    it.enregistrer("getReport", fnGetReport, "es", "getReport  Texte complet d'une erreur.");
    it.enregistrer("MException.last", fnDerniereException, "es",
                   "MException.last  Derniere erreur que rien n'a attrapee.");
    it.enregistrer("fopen", fnFopen, "es", "fopen  Ouvre un fichier.");
    it.enregistrer("fclose", fnFclose, "es", "fclose  Ferme un fichier.");
    it.enregistrer("fgetl", fnFgetl, "es", "fgetl  Lit une ligne sans le saut de ligne.");
    it.enregistrer("fgets", fnFgets, "es", "fgets  Lit une ligne avec le saut de ligne.");
    it.enregistrer("feof", fnFeof, "es", "feof  Fin de fichier atteinte.");
    it.enregistrer("frewind", fnFrewind, "es", "frewind  Revient au debut du fichier.");
    it.enregistrer("ftell", fnFtell, "es", "ftell  Position courante dans le fichier.");
    it.enregistrer("fseek", fnFseek, "es", "fseek  Deplace le curseur dans le fichier.");
    it.enregistrer("ferror", fnFerror, "es", "ferror  Etat du dernier acces au fichier.");
    it.enregistrer("fread", fnFread, "es", "fread  Lit des octets.");
    it.enregistrer("fwrite", fnFwrite, "es", "fwrite  Ecrit des octets.");
    it.enregistrer("fileread", fnFileread, "es", "fileread  Lit un fichier entier.");
    it.enregistrer("filewrite", fnFilewrite, "es", "filewrite  Ecrit un fichier entier.");
    it.enregistrer("input", fnInput, "es", "input  Demande une saisie a l'utilisateur.");
    it.enregistrer("format", fnFormat, "es", "format  Choisit le format d'affichage.");
    it.enregistrer("dlmread", fnDlmread, "es", "dlmread  Lit un fichier delimite.");
    it.enregistrer("dlmwrite", fnDlmwrite, "es", "dlmwrite  Ecrit un fichier delimite.");
    it.enregistrer("csvread", fnCsvread, "es", "csvread  Lit un fichier CSV.");
    it.enregistrer("csvwrite", fnCsvwrite, "es", "csvwrite  Ecrit un fichier CSV.");
}

}  // namespace matlibre
