// Texte.cpp — chaînes de caractères, tableaux de caractères et « string ».
#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <cstring>
#include <functional>
#include <memory>
#include <sstream>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/ExpressionReguliere.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Lexeur.h"
#include "matlibre/Operations.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {

namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

bool estTextuel(const Valeur& v) {
    return v.classe == Classe::Caractere || v.classe == Classe::Chaine;
}

// Beaucoup de fonctions acceptent indifféremment un texte, une string ou une
// cellule de textes ; on récupère la liste, et l'on sait la reconstituer.
struct ListeTextes {
    std::vector<std::string> valeurs;
    Classe origine = Classe::Caractere;
    Dims dims{1, 1};
    bool multiple = false;
};

ListeTextes listeDe(const Valeur& v) {
    ListeTextes l;
    l.origine = v.classe;
    l.dims = v.dims;
    if (v.classe == Classe::Cellule) {
        l.multiple = true;
        for (const auto& c : v.cellules) l.valeurs.push_back(c.versTexte());
    } else if (v.classe == Classe::Chaine) {
        l.multiple = v.nelem() != 1;
        for (const auto& s : v.chaines) l.valeurs.push_back(s);
    } else if (v.classe == Classe::Caractere && v.nlignes() > 1) {
        l.multiple = true;
        l.valeurs = lignesDeTexte(v);
        l.dims = {v.nlignes(), 1};
    } else {
        l.valeurs.push_back(v.versTexte());
    }
    return l;
}

Valeur reconstituer(const ListeTextes& l, std::vector<std::string> valeurs) {
    // Une chaîne manquante le reste, quoi qu'on en fasse.
    if (l.origine == Classe::Chaine && l.valeurs.size() == valeurs.size())
        for (std::size_t k = 0; k < valeurs.size(); ++k)
            if (chaineManquante(l.valeurs[k])) valeurs[k] = texteManquant;
    if (!l.multiple && valeurs.size() == 1) {
        if (l.origine == Classe::Chaine) return Valeur::chaine(valeurs[0]);
        return Valeur::texte(valeurs[0]);
    }
    if (l.origine == Classe::Chaine) {
        Valeur r;
        r.classe = Classe::Chaine;
        r.dims = l.dims;
        r.chaines = valeurs;
        return r;
    }
    Valeur r = Valeur::celluleDims(l.dims);
    if (r.cellules.size() != valeurs.size()) r = Valeur::celluleDims({1, (int)valeurs.size()});
    for (std::size_t k = 0; k < valeurs.size(); ++k) r.cellules[k] = Valeur::texte(valeurs[k]);
    return r;
}

// Une liste vide donne un résultat vide : c'est le cas de strcmp({}, 'x').
bool listeVide(const ListeTextes& a, const ListeTextes& b) {
    return a.valeurs.empty() || b.valeurs.empty();
}

// Comparer deux listes de longueurs différentes n'a pas de sens : MATLAB
// l'interdit, sauf si l'un des deux côtés est unique et se répand sur
// l'autre. Sans cette vérification, la boucle de comparaison lisait
// au-delà de la plus courte — ce qui passait inaperçu sur strcmp et
// faisait tomber strcmpi, qui recopie la chaîne pour la mettre en
// minuscules.
void exigerMemeTaille(const ListeTextes& a, const ListeTextes& b, const char* nom) {
    if (a.valeurs.size() == 1 || b.valeurs.size() == 1) return;
    if (a.valeurs.size() == b.valeurs.size()) return;
    throw ErreurMatlab(std::string("MATLAB:") + nom + ":InputsSizeMismatch",
                       std::string(nom) + " : les deux arguments doivent avoir la même "
                       "taille, ou l'un des deux se réduire à un seul texte ; ici " +
                       std::to_string(a.valeurs.size()) + " et " +
                       std::to_string(b.valeurs.size()) + ".");
}

Valeur videLogique(const ListeTextes& modele) {
    Valeur r = Valeur::matriceDims(modele.dims);
    r.classe = Classe::Logique;
    r.re.clear();
    r.dims = {0, 0};
    return r;
}

Valeur logiqueComme(const ListeTextes& l, const std::vector<bool>& valeurs) {
    Valeur r = Valeur::matriceDims(l.multiple ? l.dims : Dims{1, 1});
    r.classe = Classe::Logique;
    r.re.resize(valeurs.size());
    for (std::size_t k = 0; k < valeurs.size(); ++k) r.re[k] = valeurs[k] ? 1 : 0;
    if (!l.multiple) r.dims = {1, 1};
    return r;
}

// Sans égard à la casse : celle d'Unicode.
std::string minuscules(const std::string& s) { return matlibre::minuscules(s, false); }

// N unités d'un texte à partir de la position DEBUT, comptée de zéro.
std::string partie(const std::string& s, std::size_t debut, std::size_t n = std::string::npos) {
    if (estAscii(s)) return debut >= s.size() ? std::string() : s.substr(debut, n);
    const std::u16string u = versUnites(s);
    return debut >= u.size() ? std::string() : versUtf8(u.substr(debut, n));
}

// Le texte sans les caractères que RETIRER désigne à ses bouts.
template <class Retirer>
std::string rogner(const std::string& s, bool aGauche, bool aDroite, Retirer retirer) {
    const std::u16string u = versUnites(s);
    std::size_t a = 0, b = u.size();
    while (aGauche && a < b && retirer(u[a])) ++a;
    while (aDroite && b > a && retirer(u[b - 1])) --b;
    return a == 0 && b == u.size() ? s : versUtf8(u.data() + a, b - a);
}
// « strtrim does not remove significant whitespace characters. »
bool blancRetire(char16_t c) { return estBlanc(c) && !blancSignificatif(c); }

// upper et lower : la forme de ce qu'on leur donne, matrice comprise.
Valeur changerCasse(const Valeur& v, bool haut) {
    if (v.classe == Classe::Caractere) {
        Valeur r = v;
        for (double& x : r.re) {
            if (x < 128) {
                if (haut ? x >= 'a' && x <= 'z' : x >= 'A' && x <= 'Z') x += haut ? -32 : 32;
                continue;
            }
            const std::string t = versUtf8(std::u16string(1, (char16_t)(int)x));
            x = versUnites(haut ? majuscules(t, true) : matlibre::minuscules(t, true))[0];
        }
        return r;
    }
    const bool latin1 = v.classe != Classe::Chaine;
    ListeTextes l = listeDe(v);
    std::vector<std::string> r;
    for (const auto& s : l.valeurs)
        r.push_back(haut ? majuscules(s, latin1) : matlibre::minuscules(s, latin1));
    return reconstituer(l, r);
}

FONCTION(fnUpper) {
    INUTILISE
    exigerArguments(args, 1, 1, "upper");
    return {changerCasse(args[0], true)};
}
FONCTION(fnLower) {
    INUTILISE
    exigerArguments(args, 1, 1, "lower");
    return {changerCasse(args[0], false)};
}

FONCTION(fnStrtrim) {
    INUTILISE
    exigerArguments(args, 1, 1, "strtrim");
    ListeTextes l = listeDe(args[0]);
    std::vector<std::string> r;
    for (const auto& s : l.valeurs) r.push_back(rogner(s, true, true, blancRetire));
    return {reconstituer(l, r)};
}

// STRIP fait plus que STRTRIM : il dit de quel cote retirer, et quoi.
// « strip(t,'left','0') » enleve les zeros de tete sans toucher au reste,
// ce qu'aucune composition de STRTRIM ne donne.
FONCTION(fnStrip) {
    INUTILISE
    exigerArguments(args, 1, 3, "strip");
    bool aGauche = true, aDroite = true;
    bool surBlancs = true;
    char16_t remplissage = ' ';
    std::size_t rang = 1;
    if (args.size() > rang && (args[rang].estTexte() || args[rang].estChaine())) {
        std::string mot = minuscules(args[rang].versTexte());
        if (mot == "left" || mot == "right" || mot == "both") {
            aGauche = (mot != "right");
            aDroite = (mot != "left");
            ++rang;
        }
    }
    if (args.size() > rang) {
        const std::u16string caractere = unitesDe(args[rang]);
        if (caractere.size() != 1)
            throw ErreurMatlab("MATLAB:strip:InvalidPadCharacter",
                               "Pad character must be a single character.");
        remplissage = caractere[0];
        surBlancs = false;
        ++rang;
    }
    if (rang < args.size())
        throw ErreurMatlab("MATLAB:strip:TooManyInputs",
                           "strip : trop d'arguments ; attendus un cote puis un caractere.");
    ListeTextes l = listeDe(args[0]);
    std::vector<std::string> r;
    for (const auto& s : l.valeurs)
        r.push_back(rogner(s, aGauche, aDroite, [&](char16_t c) {
            return surBlancs ? blancRetire(c) : c == remplissage;
        }));
    return {reconstituer(l, r)};
}

FONCTION(fnDeblank) {
    INUTILISE
    ListeTextes l = listeDe(args[0]);
    std::vector<std::string> r;
    for (const auto& s : l.valeurs)
        r.push_back(rogner(s, false, true, [](char16_t c) { return c == 0 || blancRetire(c); }));
    return {reconstituer(l, r)};
}

FONCTION(fnStrcat) {
    INUTILISE
    exigerArguments(args, 1, 0, "strcat");
    // Une cellule ou un tableau de chaînes : élément par élément, et le
    // résultat est un tableau de chaînes dès qu'une entrée en est un.
    bool cellule = false, chaine = false;
    std::size_t n = 1;
    Dims dims{1, 1};
    for (const auto& a : args) {
        cellule = cellule || a.classe == Classe::Cellule;
        chaine = chaine || a.classe == Classe::Chaine;
        if ((a.classe == Classe::Cellule || a.classe == Classe::Chaine) && a.nelem() != 1) {
            if (n != 1 && a.nelem() != n)
                erreur("MATLAB:strcat:InvalidInputSize",
                       "All the inputs must be the same size or scalars.");
            n = a.nelem();
            dims = a.dims;
        }
    }
    if (!cellule && !chaine) {
        std::string s;
        for (const auto& a : args) {
            std::string t = a.versTexte();
            // strcat retire les blancs finaux des tableaux de caractères.
            while (!t.empty() && t.back() == ' ') t.pop_back();
            joindre(s, t);
        }
        return {Valeur::texte(s)};
    }
    std::vector<std::string> sortie(n);
    std::vector<bool> manque(n, false);
    for (const auto& a : args) {
        ListeTextes l = listeDe(a);
        if (a.classe == Classe::Caractere)
            for (auto& t : l.valeurs)
                while (!t.empty() && t.back() == ' ') t.pop_back();
        for (std::size_t k = 0; k < n; ++k) {
            const std::string t = l.valeurs.size() == 1  ? l.valeurs[0]
                                  : k < l.valeurs.size() ? l.valeurs[k]
                                                         : std::string();
            manque[k] = manque[k] || chaineManquante(t);
            joindre(sortie[k], t);
        }
    }
    if (chaine) {
        Valeur r;
        r.classe = Classe::Chaine;
        r.dims = dims;
        r.chaines = sortie;
        for (std::size_t k = 0; k < n; ++k)
            if (manque[k]) r.chaines[k] = texteManquant;
        return {r};
    }
    Valeur r = Valeur::celluleDims(dims);
    for (std::size_t k = 0; k < n; ++k) r.cellules[k] = Valeur::texte(sortie[k]);
    return {r};
}

FONCTION(fnStrcmp) {
    INUTILISE
    exigerArguments(args, 2, 2, "strcmp");
    const Valeur& a = args[0];
    const Valeur& b = args[1];
    if (!estTextuel(a) && a.classe != Classe::Cellule) return {Valeur::booleen(false)};
    ListeTextes la = listeDe(a), lb = listeDe(b);
    if (listeVide(la, lb)) return {videLogique(la.valeurs.empty() ? la : lb)};
    exigerMemeTaille(la, lb, "strcmp");
    std::size_t n = std::max(la.valeurs.size(), lb.valeurs.size());
    std::vector<bool> r(n);
    for (std::size_t k = 0; k < n; ++k) {
        const std::string& x = la.valeurs[la.valeurs.size() == 1 ? 0 : k];
        const std::string& y = lb.valeurs[lb.valeurs.size() == 1 ? 0 : k];
        r[k] = x == y && !chaineManquante(x);
    }
    const ListeTextes& modele = la.multiple ? la : lb;
    return {logiqueComme(modele, r)};
}

FONCTION(fnStrcmpi) {
    INUTILISE
    exigerArguments(args, 2, 2, "strcmpi");
    ListeTextes la = listeDe(args[0]), lb = listeDe(args[1]);
    if (listeVide(la, lb)) return {videLogique(la.valeurs.empty() ? la : lb)};
    exigerMemeTaille(la, lb, "strcmpi");
    std::size_t n = std::max(la.valeurs.size(), lb.valeurs.size());
    std::vector<bool> r(n);
    for (std::size_t k = 0; k < n; ++k) {
        const std::string& x = la.valeurs[la.valeurs.size() == 1 ? 0 : k];
        r[k] = !chaineManquante(x) &&
               minuscules(x) == minuscules(lb.valeurs[lb.valeurs.size() == 1 ? 0 : k]);
    }
    return {logiqueComme(la.multiple ? la : lb, r)};
}

// Les N premières unités de X et de Y sont-elles les mêmes ?
bool memeDebut(const std::string& x, const std::string& y, std::size_t n) {
    if (chaineManquante(x) || chaineManquante(y)) return false;
    if (estAscii(x) && estAscii(y))
        return x.size() >= n && y.size() >= n && x.compare(0, n, y, 0, n) == 0;
    const std::u16string a = versUnites(x), b = versUnites(y);
    return a.size() >= n && b.size() >= n && a.compare(0, n, b, 0, n) == 0;
}

FONCTION(fnStrncmp) {
    INUTILISE
    exigerArguments(args, 3, 3, "strncmp");
    std::size_t n = (std::size_t)args[2].scal();
    ListeTextes la = listeDe(args[0]), lb = listeDe(args[1]);
    if (listeVide(la, lb)) return {videLogique(la.valeurs.empty() ? la : lb)};
    exigerMemeTaille(la, lb, "strncmp");
    std::size_t m = std::max(la.valeurs.size(), lb.valeurs.size());
    std::vector<bool> r(m);
    for (std::size_t k = 0; k < m; ++k) {
        const std::string& x = la.valeurs[la.valeurs.size() == 1 ? 0 : k];
        const std::string& y = lb.valeurs[lb.valeurs.size() == 1 ? 0 : k];
        r[k] = memeDebut(x, y, n);
    }
    return {logiqueComme(la.multiple ? la : lb, r)};
}

FONCTION(fnStrncmpi) {
    INUTILISE
    exigerArguments(args, 3, 3, "strncmpi");
    std::size_t n = (std::size_t)args[2].scal();
    ListeTextes la = listeDe(args[0]), lb = listeDe(args[1]);
    if (listeVide(la, lb)) return {videLogique(la.valeurs.empty() ? la : lb)};
    exigerMemeTaille(la, lb, "strncmpi");
    std::size_t m = std::max(la.valeurs.size(), lb.valeurs.size());
    std::vector<bool> r(m);
    for (std::size_t k = 0; k < m; ++k) {
        const std::string& x = la.valeurs[la.valeurs.size() == 1 ? 0 : k];
        const std::string& y = lb.valeurs[lb.valeurs.size() == 1 ? 0 : k];
        r[k] = !chaineManquante(x) && !chaineManquante(y) &&
               memeDebut(minuscules(x), minuscules(y), n);
    }
    return {logiqueComme(la.multiple ? la : lb, r)};
}

FONCTION(fnStrfind) {
    INUTILISE
    exigerArguments(args, 2, 2, "strfind");
    const std::u16string texte = unitesDe(args[0]);
    const std::u16string motif = unitesDe(args[1]);
    std::vector<double> positions;
    if (!motif.empty()) {
        std::size_t p = texte.find(motif);
        while (p != std::u16string::npos) {
            positions.push_back((double)(p + 1));
            p = texte.find(motif, p + 1);
        }
    }
    if (positions.empty()) return {Valeur::matrice(1, 0)};
    return {Valeur::ligne(positions)};
}

FONCTION(fnStrrep) {
    INUTILISE
    exigerArguments(args, 3, 3, "strrep");
    ListeTextes l = listeDe(args[0]);
    std::string ancien = args[1].versTexte();
    std::string nouveau = args[2].versTexte();
    std::vector<std::string> r;
    for (auto s : l.valeurs) {
        if (!ancien.empty()) {
            std::string sortie;
            std::size_t p = 0;
            for (;;) {
                std::size_t q = s.find(ancien, p);
                if (q == std::string::npos) {
                    sortie += s.substr(p);
                    break;
                }
                sortie += s.substr(p, q - p) + nouveau;
                p = q + ancien.size();
            }
            s = sortie;
        }
        r.push_back(s);
    }
    return {reconstituer(l, r)};
}

// ---------------------------------------------------- extraction et insertion
//
// La famille moderne des chaines de MATLAB : erase, replace, insertAfter,
// insertBefore, extractAfter, extractBefore, extractBetween, count et
// matches. Toutes acceptent un texte, une cellule de textes ou un tableau
// string, et rendent la meme forme que ce qu'on leur donne.

// Remplace toutes les occurrences d un motif. Un motif vide ne remplace
// rien : sans cette garde, la boucle ne finirait jamais.
std::string remplacerTout(const std::string& s, const std::string& ancien,
                          const std::string& nouveau_) {
    if (ancien.empty()) return s;
    std::string sortie;
    std::size_t p = 0;
    for (;;) {
        std::size_t q = s.find(ancien, p);
        if (q == std::string::npos) {
            sortie += s.substr(p);
            return sortie;
        }
        sortie += s.substr(p, q - p) + nouveau_;
        p = q + ancien.size();
    }
}

FONCTION(fnErase) {
    INUTILISE
    exigerArguments(args, 2, 2, "erase");
    ListeTextes l = listeDe(args[0]);
    ListeTextes m = listeDe(args[1]);
    std::vector<std::string> r;
    for (auto s : l.valeurs) {
        for (const auto& motif : m.valeurs) s = remplacerTout(s, motif, "");
        r.push_back(s);
    }
    return {reconstituer(l, r)};
}

// replace accepte plusieurs motifs a la fois, appliques dans l ordre : c est
// ce qui la distingue de strrep, qui n en prend qu un.
FONCTION(fnReplace) {
    INUTILISE
    exigerArguments(args, 3, 3, "replace");
    ListeTextes l = listeDe(args[0]);
    ListeTextes anciens = listeDe(args[1]);
    ListeTextes nouveaux = listeDe(args[2]);
    if (nouveaux.valeurs.size() != 1 && nouveaux.valeurs.size() != anciens.valeurs.size())
        throw ErreurMatlab("MATLAB:replace:SizeMismatch",
                           "NEW must be one text, or have as many elements as OLD.");
    std::vector<std::string> r;
    for (auto s : l.valeurs) {
        for (std::size_t k = 0; k < anciens.valeurs.size(); ++k) {
            const std::string& n =
                nouveaux.valeurs.size() == 1 ? nouveaux.valeurs[0] : nouveaux.valeurs[k];
            s = remplacerTout(s, anciens.valeurs[k], n);
        }
        r.push_back(s);
    }
    return {reconstituer(l, r)};
}

// insertAfter et insertBefore posent le texte a chaque occurrence du motif,
// non seulement a la premiere : c est la regle de MATLAB.
Valeur inserer(const Arguments& args, bool apres, const char* nom) {
    ListeTextes l = listeDe(args[0]);
    // « insertAfter(str,pos,newText) » : après le caractère POS.
    const bool parPosition = args[1].estNumerique();
    std::string motif = parPosition ? std::string() : args[1].versTexte();
    std::string ajout = args[2].versTexte();
    std::vector<std::string> r;
    for (const auto& s : l.valeurs) {
        if (parPosition) {
            const double p = args[1].scal();
            if (p < 1 || p > (double)compterUnites(s) || p != std::floor(p))
                throw ErreurMatlab(std::string("MATLAB:") + nom + ":InvalidPositions",
                                   "Positions must lie within the text.");
            const std::size_t n = (std::size_t)p - (apres ? 0 : 1);
            std::string t = partie(s, 0, n);
            joindre(t, ajout);
            joindre(t, partie(s, n));
            r.push_back(t);
            continue;
        }
        if (motif.empty()) {
            r.push_back(s);
            continue;
        }
        std::string sortie;
        std::size_t p = 0;
        for (;;) {
            std::size_t q = s.find(motif, p);
            if (q == std::string::npos) {
                sortie += s.substr(p);
                break;
            }
            if (apres)
                sortie += s.substr(p, q - p + motif.size()) + ajout;
            else
                sortie += s.substr(p, q - p) + ajout + motif;
            p = q + motif.size();
        }
        r.push_back(sortie);
    }
    return reconstituer(l, r);
}

FONCTION(fnInsertAfter) {
    INUTILISE
    exigerArguments(args, 3, 3, "insertAfter");
    return {inserer(args, true, "insertAfter")};
}

FONCTION(fnInsertBefore) {
    INUTILISE
    exigerArguments(args, 3, 3, "insertBefore");
    return {inserer(args, false, "insertBefore")};
}

// extractAfter et extractBefore rendent une chaine vide quand le motif est
// absent : c est ce que fait MATLAB, et cela evite d avoir a tester avant.
Valeur extraire(const Arguments& args, bool apres) {
    ListeTextes l = listeDe(args[0]);
    std::vector<std::string> r;
    bool parPosition = args[1].estNumerique();
    std::string motif = parPosition ? std::string() : args[1].versTexte();
    for (const auto& s : l.valeurs) {
        if (parPosition) {
            std::size_t n = (std::size_t)args[1].scal();
            if (apres) r.push_back(partie(s, n));
            else r.push_back(n == 0 ? std::string() : partie(s, 0, n - 1));
            continue;
        }
        std::size_t q = s.find(motif);
        if (q == std::string::npos || motif.empty()) {
            r.push_back(std::string());
        } else if (apres) {
            r.push_back(s.substr(q + motif.size()));
        } else {
            r.push_back(s.substr(0, q));
        }
    }
    return reconstituer(l, r);
}

FONCTION(fnExtractAfter) {
    INUTILISE
    exigerArguments(args, 2, 2, "extractAfter");
    return {extraire(args, true)};
}

FONCTION(fnExtractBefore) {
    INUTILISE
    exigerArguments(args, 2, 2, "extractBefore");
    return {extraire(args, false)};
}

// extractBetween rend ce qui separe deux motifs. « Boundaries » decide si
// les motifs eux-memes font partie du resultat.
FONCTION(fnExtractBetween) {
    INUTILISE
    exigerArguments(args, 3, 5, "extractBetween");
    ListeTextes l = listeDe(args[0]);
    bool inclusif = false;
    for (std::size_t k = 3; k + 1 < args.size(); k += 2)
        if (minuscules(args[k].versTexte()) == "boundaries")
            inclusif = minuscules(args[k + 1].versTexte()) == "inclusive";
    bool parPosition = args[1].estNumerique() && args[2].estNumerique();
    std::vector<std::string> r;
    for (const auto& s : l.valeurs) {
        if (parPosition) {
            std::size_t a = (std::size_t)args[1].scal();
            std::size_t b = (std::size_t)args[2].scal();
            r.push_back(a < 1 || b < a ? std::string() : partie(s, a - 1, b - a + 1));
            continue;
        }
        std::string debut = args[1].versTexte();
        std::string fin = args[2].versTexte();
        std::size_t p = s.find(debut);
        if (p == std::string::npos || debut.empty() || fin.empty()) {
            r.push_back(std::string());
            continue;
        }
        std::size_t q = s.find(fin, p + debut.size());
        if (q == std::string::npos) {
            r.push_back(std::string());
            continue;
        }
        if (inclusif)
            r.push_back(s.substr(p, q + fin.size() - p));
        else
            r.push_back(s.substr(p + debut.size(), q - p - debut.size()));
    }
    return {reconstituer(l, r)};
}

// Les bornes d'un morceau se disent de deux facons : par position, ou par
// les textes qui l'encadrent. La recherche est la meme pour extraire,
// remplacer ou effacer ; seul ce qu'on met a la place change, et c'est
// REMPLACEMENT qui le porte — vide pour effacer.
static std::vector<std::string> entreBornes(const ListeTextes& l, const Arguments& args,
                                            const std::string& remplacement,
                                            const char* nom) {
    bool inclusif = false;
    for (std::size_t k = 3; k + 1 < args.size(); k += 2)
        if (minuscules(args[k].versTexte()) == "boundaries")
            inclusif = minuscules(args[k + 1].versTexte()) == "inclusive";
    bool parPosition = args[1].estNumerique() && args[2].estNumerique();
    std::vector<std::string> r;
    for (const auto& s : l.valeurs) {
        std::size_t debutMorceau = std::string::npos, finMorceau = 0;
        if (parPosition) {
            long a = (long)args[1].scal();
            long b = (long)args[2].scal();
            if (a < 1 || b < a - 1 || (std::size_t)a > compterUnites(s) + 1)
                throw ErreurMatlab(std::string("MATLAB:") + nom + ":InvalidPositions",
                                   "Positions must lie within the text.");
            std::string t = partie(s, 0, (std::size_t)(a - 1));
            joindre(t, remplacement);
            joindre(t, partie(s, (std::size_t)b));
            r.push_back(t);
            continue;
        } else {
            std::string ouvrant = args[1].versTexte();
            std::string fermant = args[2].versTexte();
            if (ouvrant.empty() || fermant.empty()) { r.push_back(s); continue; }
            std::size_t p = s.find(ouvrant);
            if (p == std::string::npos) { r.push_back(s); continue; }
            std::size_t q = s.find(fermant, p + ouvrant.size());
            if (q == std::string::npos) { r.push_back(s); continue; }
            if (inclusif) {
                debutMorceau = p;
                finMorceau = q + fermant.size();
            } else {
                debutMorceau = p + ouvrant.size();
                finMorceau = q;
            }
        }
        r.push_back(s.substr(0, debutMorceau) + remplacement + s.substr(finMorceau));
    }
    return r;
}

FONCTION(fnReplaceBetween) {
    INUTILISE
    exigerArguments(args, 4, 6, "replaceBetween");
    ListeTextes l = listeDe(args[0]);
    // Le remplacement est le quatrieme argument ; les options suivent.
    std::string remplacement = args[3].versTexte();
    std::vector<Valeur> passees;
    passees.push_back(args[0]);
    passees.push_back(args[1]);
    passees.push_back(args[2]);
    for (std::size_t k = 4; k < args.size(); ++k) passees.push_back(args[k]);
    Arguments options(passees);
    return {reconstituer(l, entreBornes(l, options, remplacement, "replaceBetween"))};
}

FONCTION(fnEraseBetween) {
    INUTILISE
    exigerArguments(args, 3, 5, "eraseBetween");
    ListeTextes l = listeDe(args[0]);
    return {reconstituer(l, entreBornes(l, args, std::string(), "eraseBetween"))};
}

// count compte les occurrences sans se recouvrir : « aaa » contient une
// seule fois « aa », comme dans MATLAB.
FONCTION(fnCount) {
    INUTILISE
    exigerArguments(args, 2, 4, "count");
    ListeTextes l = listeDe(args[0]);
    ListeTextes m = listeDe(args[1]);
    bool ignorerCasse = false;
    for (std::size_t k = 2; k + 1 < args.size(); k += 2)
        if (minuscules(args[k].versTexte()) == "ignorecase") ignorerCasse = args[k + 1].vrai();
    std::vector<double> r;
    for (const auto& s0 : l.valeurs) {
        std::string s = ignorerCasse ? minuscules(s0) : s0;
        double total = 0;
        for (const auto& p0 : m.valeurs) {
            std::string p = ignorerCasse ? minuscules(p0) : p0;
            if (p.empty()) continue;
            std::size_t q = s.find(p);
            while (q != std::string::npos) {
                total += 1;
                q = s.find(p, q + p.size());
            }
        }
        r.push_back(total);
    }
    // La forme suit celle de la liste, non celle du tableau de caracteres :
    // « aaa » est un seul texte, non trois.
    Valeur v = Valeur::matriceDims(l.multiple ? l.dims : Dims{1, 1});
    v.re = r;
    if (!l.multiple) v.dims = {1, 1};
    return {v};
}

// matches demande l egalite entiere, la ou contains se contente d une
// occurrence : c est la difference entre « est-ce ce mot » et « ce mot y
// est-il ».
FONCTION(fnMatches) {
    INUTILISE
    exigerArguments(args, 2, 4, "matches");
    ListeTextes l = listeDe(args[0]);
    ListeTextes m = listeDe(args[1]);
    bool ignorerCasse = false;
    for (std::size_t k = 2; k + 1 < args.size(); k += 2)
        if (minuscules(args[k].versTexte()) == "ignorecase") ignorerCasse = args[k + 1].vrai();
    std::vector<bool> r;
    for (const auto& s : l.valeurs) {
        bool trouve = false;
        for (const auto& p : m.valeurs) {
            if (ignorerCasse ? (minuscules(s) == minuscules(p)) : (s == p)) trouve = true;
        }
        r.push_back(trouve);
    }
    return {logiqueComme(l, r)};
}

// regexptranslate rend un texte utilisable comme motif : « escape » protege
// les caracteres speciaux, « wildcard » traduit les jokers du shell.
FONCTION(fnRegexptranslate) {
    INUTILISE
    exigerArguments(args, 2, 2, "regexptranslate");
    std::string mode = minuscules(args[0].versTexte());
    ListeTextes l = listeDe(args[1]);
    std::vector<std::string> r;
    for (const auto& s : l.valeurs) {
        std::string sortie;
        if (mode == "escape") {
            for (char c : s) {
                if (std::strchr("$.?[]^*+|()\\{}", c)) sortie += '\\';
                sortie += c;
            }
        } else if (mode == "wildcard") {
            for (char c : s) {
                if (c == '*') sortie += ".*";
                else if (c == '?') sortie += '.';
                else if (std::strchr("$.[]^+|()\\{}", c)) { sortie += '\\'; sortie += c; }
                else sortie += c;
            }
        } else if (mode == "flexible") {
            sortie = s;
        } else {
            throw ErreurMatlab("MATLAB:regexptranslate:InvalidOperation",
                               "Operation inconnue : " + mode + ".");
        }
        r.push_back(sortie);
    }
    return {reconstituer(l, r)};
}

FONCTION(fnStrsplit) {
    INUTILISE
    exigerArguments(args, 1, 6, "strsplit");
    std::string texte = args[0].versTexte();
    std::vector<std::string> separateurs;
    // « CollapseDelimiters » vaut vrai par défaut, comme dans MATLAB :
    // deux séparateurs qui se suivent n'engendrent pas de case vide au
    // milieu. Sans cela, découper un texte sur les espaces rendrait une
    // case vide chaque fois que deux espaces se suivent.
    bool regrouper = true;
    std::size_t k = 1;
    if (args.size() > 1 && args[1].classe != Classe::Caractere &&
        args[1].classe != Classe::Chaine && args[1].classe != Classe::Cellule) {
        erreur("MATLAB:strsplit:InvalidDelimiter",
               "The delimiter must be a character vector, a string, or a cell array.");
    }
    bool separateurDonne = false;
    if (args.size() > 1) {
        std::string premier = args[1].classe == Classe::Cellule
                                  ? std::string()
                                  : args[1].versTexte();
        bool estOption = args.size() > 2 &&
                         (premier == "CollapseDelimiters" || premier == "Delimiter");
        if (!estOption) {
            separateurDonne = true;
            if (args[1].classe == Classe::Cellule)
                for (const auto& c : args[1].cellules) separateurs.push_back(c.versTexte());
            else separateurs.push_back(premier);
            k = 2;
        }
    }
    for (; k + 1 < args.size(); k += 2) {
        std::string nom = args[k].versTexte();
        if (nom == "CollapseDelimiters") regrouper = args[k + 1].vrai();
        else if (nom == "Delimiter") {
            separateurs.clear();
            separateurDonne = true;
            if (args[k + 1].classe == Classe::Cellule)
                for (const auto& c : args[k + 1].cellules)
                    separateurs.push_back(c.versTexte());
            else separateurs.push_back(args[k + 1].versTexte());
        }
    }
    if (!separateurDonne) {
        // Le séparateur par défaut est l'espace au sens large : espace,
        // tabulation, saut de ligne, retour chariot, saut de page,
        // tabulation verticale.
        for (char c : std::string(" \t\n\r\f\v")) separateurs.push_back(std::string(1, c));
    }
    std::vector<std::string> morceaux;
    std::string courant;
    std::size_t i = 0;
    while (i < texte.size()) {
        std::size_t taille = 0;
        for (const auto& sep : separateurs)
            if (!sep.empty() && texte.compare(i, sep.size(), sep) == 0) {
                taille = sep.size();
                break;
            }
        if (taille == 0) {
            courant += texte[i++];
            continue;
        }
        morceaux.push_back(courant);
        courant.clear();
        i += taille;
        if (!regrouper) continue;
        // On avale les séparateurs qui suivent immédiatement.
        bool encore = true;
        while (encore && i < texte.size()) {
            encore = false;
            for (const auto& sep : separateurs)
                if (!sep.empty() && texte.compare(i, sep.size(), sep) == 0) {
                    i += sep.size();
                    encore = true;
                    break;
                }
        }
    }
    morceaux.push_back(courant);
    Valeur r = Valeur::celluleDims({1, (int)morceaux.size()});
    for (std::size_t j = 0; j < morceaux.size(); ++j) r.cellules[j] = Valeur::texte(morceaux[j]);
    return {r};
}

FONCTION(fnStrjoin) {
    INUTILISE
    exigerArguments(args, 1, 2, "strjoin");
    ListeTextes l = listeDe(args[0]);
    std::string sep = args.size() > 1 ? args[1].versTexte() : " ";
    std::string r;
    bool manque = false;
    for (std::size_t k = 0; k < l.valeurs.size(); ++k) {
        if (k) r += sep;
        r += l.valeurs[k];
        manque = manque || chaineManquante(l.valeurs[k]);
    }
    if (manque) r = texteManquant;
    return {args[0].classe == Classe::Chaine ? Valeur::chaine(r) : Valeur::texte(r)};
}

FONCTION(fnStrtok) {
    INUTILISE
    exigerArguments(args, 1, 2, "strtok");
    const std::u16string texte = unitesDe(args[0]);
    const std::u16string delim = args.size() > 1 ? unitesDe(args[1]) : u" \t\n\r\f\v";
    const std::size_t debut = texte.find_first_not_of(delim);
    if (debut == std::u16string::npos) return {Valeur::texte(""), Valeur::texte("")};
    const std::size_t fin = std::min(texte.find_first_of(delim, debut), texte.size());
    const Valeur jeton = texteUnites(texte.substr(debut, fin - debut));
    if (nargout >= 2) return {jeton, texteUnites(texte.substr(fin))};
    return {jeton};
}

FONCTION(fnFliplrTexte) {
    INUTILISE
    ListeTextes l = listeDe(args[0]);
    std::vector<std::string> r;
    for (const auto& s : l.valeurs) {
        // Un caractère à deux unités reste entier.
        std::u16string u = versUnites(s);
        std::reverse(u.begin(), u.end());
        for (std::size_t k = 0; k + 1 < u.size(); ++k)
            if (u[k] >= 0xDC00 && u[k] < 0xE000 && u[k + 1] >= 0xD800 && u[k + 1] < 0xDC00) {
                std::swap(u[k], u[k + 1]);
                ++k;
            }
        r.push_back(versUtf8(u));
    }
    return {reconstituer(l, r)};
}

FONCTION(fnBlanks) {
    INUTILISE
    int n = (int)argScalaire(args, 0, "blanks");
    return {Valeur::texte(std::string((std::size_t)std::max(0, n), ' '))};
}

// MATLAB : « newline » rend le caractere de fin de ligne, char(10). Il
// evite d'ecrire sprintf('\n') pour une seule lettre.
FONCTION(fnNewline) {
    INUTILISE
    return {Valeur::texte(std::string(1, '\n'))};
}

// strjust(M,COTE) : chaque ligne contre le bord droit (d'office), gauche, ou
// au milieu.
FONCTION(fnStrjust) {
    INUTILISE
    exigerArguments(args, 1, 2, "strjust");
    if (!args[0].estTexte()) return {args[0]};
    const std::string cote = args.size() > 1 ? minuscules(args[1].versTexte()) : "right";
    std::vector<std::string> lignes;
    for (const auto& s : lignesDeTexte(args[0])) {
        const std::string t = rogner(s, true, true, [](char16_t c) { return c == ' ' || c == 0; });
        const std::size_t reste = compterUnites(s) - compterUnites(t);
        const std::size_t avant = cote == "left" ? 0 : cote == "center" ? reste / 2 : reste;
        lignes.push_back(std::string(avant, ' ') + t + std::string(reste - avant, ' '));
    }
    Valeur r = matriceTexte(lignes);
    r.dims = args[0].dims;
    return {r};
}

FONCTION(fnContains) {
    INUTILISE
    exigerArguments(args, 2, 4, "contains");
    ListeTextes l = listeDe(args[0]);
    ListeTextes m = listeDe(args[1]);
    bool ignorerCasse = false;
    for (std::size_t k = 2; k + 1 < args.size(); k += 2)
        if (minuscules(args[k].versTexte()) == "ignorecase") ignorerCasse = args[k + 1].vrai();
    std::vector<bool> r;
    if (l.valeurs.empty()) return {videLogique(l)};
    for (auto s : l.valeurs) {
        bool trouve = false;
        for (auto p : m.valeurs) {
            std::string a = ignorerCasse ? minuscules(s) : s;
            std::string b = ignorerCasse ? minuscules(p) : p;
            if (a.find(b) != std::string::npos) trouve = true;
        }
        r.push_back(trouve);
    }
    return {logiqueComme(l, r)};
}

FONCTION(fnStartsWith) {
    INUTILISE
    exigerArguments(args, 2, 4, "startsWith");
    ListeTextes l = listeDe(args[0]);
    ListeTextes m = listeDe(args[1]);
    std::vector<bool> r;
    for (auto& s : l.valeurs) {
        bool trouve = false;
        for (auto& p : m.valeurs)
            if (s.size() >= p.size() && s.compare(0, p.size(), p) == 0) trouve = true;
        r.push_back(trouve);
    }
    return {logiqueComme(l, r)};
}

FONCTION(fnEndsWith) {
    INUTILISE
    exigerArguments(args, 2, 4, "endsWith");
    ListeTextes l = listeDe(args[0]);
    ListeTextes m = listeDe(args[1]);
    std::vector<bool> r;
    for (auto& s : l.valeurs) {
        bool trouve = false;
        for (auto& p : m.valeurs)
            if (s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0)
                trouve = true;
        r.push_back(trouve);
    }
    return {logiqueComme(l, r)};
}

FONCTION(fnStrlength) {
    INUTILISE
    exigerArguments(args, 1, 1, "strlength");
    ListeTextes l = listeDe(args[0]);
    Valeur r = Valeur::matriceDims(l.multiple ? l.dims : Dims{1, 1});
    r.re.resize(l.valeurs.size());
    for (std::size_t k = 0; k < l.valeurs.size(); ++k)
        r.re[k] = chaineManquante(l.valeurs[k]) ? NAN : (double)compterUnites(l.valeurs[k]);
    return {r};
}

// pad(T), pad(T,N), puis le côté et le caractère, dans cet ordre.
FONCTION(fnPad) {
    INUTILISE
    exigerArguments(args, 1, 4, "pad");
    exigerSansObjet(args[0], "pad");
    ListeTextes l = listeDe(args[0]);
    std::size_t largeur = 0, rang = 1;
    if (rang < args.size() && !args[rang].estTexte() && !args[rang].estChaine()) {
        exigerNumerique(args[rang], "pad");
        largeur = (std::size_t)argTaille(args[rang++].scal(), "pad");
    } else {
        for (auto& s : l.valeurs) largeur = std::max(largeur, compterUnites(s));
    }
    std::string cote = "right", remplissage = " ";
    if (rang < args.size()) {
        const std::string mot = minuscules(args[rang].versTexte());
        if (mot == "left" || mot == "right" || mot == "both") {
            cote = mot;
            ++rang;
        }
    }
    if (rang < args.size()) remplissage = args[rang++].versTexte();
    if (rang < args.size() || compterUnites(remplissage) != 1)
        throw ErreurMatlab("MATLAB:pad:InvalidPadCharacter",
                           "Pad character must be a single character.");
    auto fois = [&](std::size_t n) {
        std::string t;
        while (n-- > 0) t += remplissage;
        return t;
    };
    std::vector<std::string> r;
    for (const auto& s : l.valeurs) {
        const std::size_t n = compterUnites(s), manque = largeur > n ? largeur - n : 0;
        const std::size_t avant = cote == "left" ? manque : cote == "both" ? manque / 2 : 0;
        r.push_back(fois(avant) + s + fois(manque - avant));
    }
    return {reconstituer(l, r)};
}

// --------------------------------------------------------- expressions rég.

// Les correspondances de RE dans TEXTE, dans l'ordre. MATLAB ignore par
// défaut celles de longueur nulle (« 'noemptymatch' ... Ignore zero length
// matches (default), or include them », pages regexp et regexprep). On le
// lit à la lettre : la recherche se fait comme avec 'emptymatch', et une
// correspondance vide est écartée ; dans les deux cas, la recherche
// reprend alors un caractère plus loin, sans chercher au même endroit une
// correspondance non vide comme Perl ou ECMAScript. regexp('aaa', 'a*?',
// 'match') rend donc {} (Perl : trois 'a'), regexprep('abc', 'x*|b', '-')
// rend 'abc' (Perl : 'a-c'). Aucune page ne tranche : à confronter à
// MATLAB (hors-fonctions.md). Après une correspondance non vide, la
// recherche reprend à sa fin (« resumes parsing the character vector,
// starting just after the end of the most recent match », page « Regular
// Expressions »).
std::vector<Correspondance> chercherTout(const std::u16string& texte, const ExpressionReguliere& re,
                                         bool vides, bool uneFois, const RappelsMotif& rappels) {
    std::vector<Correspondance> r;
    std::size_t position = 0;
    Correspondance m;
    while (position <= texte.size() && re.chercher(texte, position, m, &rappels)) {
        verifierInterruption();
        const bool vide = m.fin == m.debut;
        if (vides || !vide) {
            r.push_back(m);
            if (uneFois) break;
        }
        position = (std::size_t)m.fin + (vide ? 1 : 0);
    }
    return r;
}

// Les options de regexp, regexpi et regexprep (tables « Option » de leurs
// pages). De deux options contraires, la dernière dit vrai.
struct ReglagesRecherche {
    OptionsMotif motif;
    bool vides = false, uneFois = false, enCellule = false, preserverCasse = false;
    long numero = 0;                       // regexprep : la N-ième occurrence seule
    std::vector<std::string> sorties;      // regexp : 'match', 'tokens'...
};
ReglagesRecherche lireReglages(const std::vector<Valeur>& args, std::size_t premier,
                               bool ignorerCasse) {
    ReglagesRecherche r;
    r.motif.ignorerCasse = ignorerCasse;
    for (std::size_t k = premier; k < args.size(); ++k) {
        if (!args[k].estTexte() && args[k].estNumerique() && args[k].estScalaire()) {
            r.numero = (long)args[k].scal();
            continue;
        }
        const std::string o = minuscules(args[k].versTexte());
        if (o == "once") r.uneFois = true;
        else if (o == "all") r.uneFois = false;
        else if (o == "ignorecase") r.motif.ignorerCasse = true;
        else if (o == "matchcase") r.motif.ignorerCasse = r.preserverCasse = false;
        else if (o == "preservecase") r.motif.ignorerCasse = r.preserverCasse = true;
        else if (o == "emptymatch") r.vides = true;
        else if (o == "noemptymatch") r.vides = false;
        else if (o == "dotall") r.motif.pointToutPrend = true;
        else if (o == "dotexceptnewline") r.motif.pointToutPrend = false;
        else if (o == "lineanchors") r.motif.ancresDeLigne = true;
        else if (o == "stringanchors") r.motif.ancresDeLigne = false;
        else if (o == "freespacing") r.motif.espacesLibres = true;
        else if (o == "literalspacing") r.motif.espacesLibres = false;
        else if (o == "forcecelloutput") r.enCellule = true;
        else if (o == "start" || o == "end" || o == "tokenextents" || o == "match" ||
                 o == "tokens" || o == "names" || o == "split")
            r.sorties.push_back(o);
    }
    return r;
}

// Un texte, écrit comme une expression MATLAB qui le rend.
std::string enLitteral(const std::string& s) {
    std::string r = "'";
    bool morceaux = false;
    for (char c : s) {
        if ((unsigned char)c < 32) {
            r += "' char(" + std::to_string((int)c) + ") '";
            morceaux = true;
        } else {
            r += c;
            if (c == '\'') r += c;
        }
    }
    r += "'";
    return morceaux ? "[" + r + "]" : r;
}

// Une commande d'une expression dynamique, exécutée dans l'espace de travail
// d'où regexp ou regexprep est appelée (page « Dynamic Regular Expressions »).
// « $1 », « $0 »... y deviennent des textes.
std::string executerCommandeMotif(Interpreteur& it, const std::string& commande,
                                  const std::u16string& texte, const Correspondance& c,
                                  const ExpressionReguliere& re, RappelsMotif::Usage usage) {
    const std::string code = remplacerJetons(commande, texte, c, re, enLitteral);
    if (usage == RappelsMotif::Usage::Executer) {
        it.appeler("eval", {Valeur::texte(code + ";")}, 0);
        return {};
    }
    const std::vector<Valeur> r = it.appeler("eval", {Valeur::texte(code)}, 1);
    if (usage == RappelsMotif::Usage::Condition) return !r.empty() && r[0].vrai() ? "1" : "";
    if (r.empty() || !(r[0].estTexte() || r[0].estChaine()))
        erreur("MatLibre:regexp:commandeTexte",
               "The command '" + commande + "' of a dynamic expression must return text.");
    return r[0].versTexte();
}

RappelsMotif rappelsMotif(Interpreteur& it, const std::u16string& texte,
                          const ExpressionReguliere& re) {
    RappelsMotif r;
    r.interruption = [] { verifierInterruption(); };
    r.commande = [&it, &texte, &re](const std::string& commande, const Correspondance& c,
                                    RappelsMotif::Usage usage) {
        return executerCommandeMotif(it, commande, texte, c, re, usage);
    };
    return r;
}

// Les textes d'une sortie : « If str is a string scalar », un tableau de
// chaînes ; sinon une cellule de textes (page regexp, Output Arguments).
Valeur sortieTextes(const std::vector<std::string>& v, bool chaines) {
    if (chaines) {
        Valeur c = Valeur::videClasse(Classe::Chaine);
        c.dims = {1, (int)v.size()};
        c.chaines = v;
        return c;
    }
    Valeur c = Valeur::celluleDims({1, (int)v.size()});
    for (std::size_t k = 0; k < v.size(); ++k) c.cellules[k] = Valeur::texte(v[k]);
    return c;
}

std::vector<Valeur> regexpUn(Interpreteur& it, std::vector<Valeur>& args, int nargout,
                             bool ignorerCasse) {
    const std::u16string texte = unitesDe(args[0]);
    const bool chaines = args[0].classe == Classe::Chaine;
    const ReglagesRecherche reglages = lireReglages(args, 2, ignorerCasse);
    const bool uneFois = reglages.uneFois;
    const auto re = ExpressionReguliere::compiler(args[1].versTexte(), reglages.motif);
    const std::vector<Correspondance> trouves =
        chercherTout(texte, *re, reglages.vides, uneFois, rappelsMotif(it, texte, *re));

    auto part = [&](const std::pair<long, long>& g) {
        return g.first < 0
                   ? std::string()
                   : versUtf8(texte.data() + g.first, (std::size_t)(g.second - g.first));
    };
    auto unTexte = [&](const std::string& s) {
        return chaines ? Valeur::chaine(s) : Valeur::texte(s);
    };
    // Une valeur par correspondance, réunies dans une cellule ; avec 'once',
    // celle de la première, ou RIEN.
    auto parCorrespondance = [&](const Valeur& rien,
                                 const std::function<Valeur(const Correspondance&)>& valeur) {
        if (uneFois) return trouves.empty() ? rien : valeur(trouves[0]);
        Valeur c = Valeur::celluleDims({1, (int)trouves.size()});
        for (std::size_t k = 0; k < trouves.size(); ++k) c.cellules[k] = valeur(trouves[k]);
        return c;
    };
    auto positions = [&](bool fin) {
        std::vector<double> v;
        for (const auto& m : trouves) v.push_back((double)(fin ? m.fin : m.debut + 1));
        if (!uneFois) return Valeur::ligne(v);
        return v.empty() ? Valeur::vide() : Valeur::scalaire(v[0]);
    };
    auto jetons = [&](const Correspondance& m) {
        std::vector<std::string> l;
        for (int g : m.jetons) l.push_back(part(m.groupes[(std::size_t)g]));
        return sortieTextes(l, chaines);
    };
    // « [N,N-1] » pour un jeton attendu en N qui n'a rien pris.
    auto etendues = [&](const Correspondance& m) {
        const std::size_t n = m.jetons.size();
        Valeur v = Valeur::matriceDims({(int)n, 2});
        for (std::size_t k = 0; k < n; ++k) {
            const std::size_t rang = (std::size_t)m.jetons[k];
            const auto& g = m.groupes[rang];
            const long absent = m.attendus[rang] < 0 ? m.debut : m.attendus[rang];
            v.re[k] = (double)(g.first < 0 ? absent : g.first) + 1;
            v.re[k + n] = (double)(g.first < 0 ? absent : g.second);
        }
        return v;
    };
    // Un groupe nommé donne un champ ; un nom porté par deux branches prend
    // la valeur de celle qui a trouvé.
    auto nomme = [&](const Correspondance& m) {
        Valeur s = Valeur::structureVide();
        for (const auto& [nom, rang] : re->noms()) {
            const auto& g = m.groupes[(std::size_t)rang];
            if (g.first >= 0 || !s.aChamp(nom)) s.poserChamp(nom, unTexte(part(g)));
        }
        return s;
    };

    // Les sorties demandées, puis les autres dans l'ordre de la page.
    std::vector<std::string> demandes = reglages.sorties;
    for (const char* o : {"start", "end", "tokenextents", "match", "tokens", "names", "split"})
        if (std::find(demandes.begin(), demandes.end(), o) == demandes.end()) demandes.push_back(o);

    std::vector<Valeur> sorties;
    for (const auto& d : demandes) {
        if ((int)sorties.size() >= std::max(1, nargout)) break;
        Valeur v;
        if (d == "start" || d == "end") {
            v = positions(d == "end");
        } else if (d == "match") {
            std::vector<std::string> l;
            for (const auto& m : trouves) l.push_back(part({m.debut, m.fin}));
            v = uneFois ? unTexte(l.empty() ? "" : l[0]) : sortieTextes(l, chaines);
        } else if (d == "tokens") {
            v = parCorrespondance(Valeur::celluleDims({1, 0}), jetons);
        } else if (d == "tokenextents") {
            v = parCorrespondance(Valeur::vide(), etendues);
        } else if (d == "split") {
            std::vector<std::string> l;
            long precedent = 0;
            for (const auto& m : trouves) {
                l.push_back(part({precedent, m.debut}));
                precedent = m.fin;
            }
            l.push_back(part({precedent, (long)texte.size()}));
            v = sortieTextes(l, chaines);
        } else {
            // MATLAB rend une structure par correspondance, réunies en un
            // tableau de structures.
            std::vector<Valeur> l;
            for (const auto& m : trouves) l.push_back(nomme(m));
            v = l.empty() ? Valeur::structureVide() : l.size() == 1 ? l[0] : concatener(l, 2);
        }
        if (reglages.enCellule) {
            Valeur c = Valeur::celluleDims({1, 1});
            c.cellules[0] = v;
            v = c;
        }
        sorties.push_back(v);
    }
    return sorties;
}

// Un tableau de textes — une cellule, un tableau de chaînes — se cherche
// texte par texte : chaque sortie devient une cellule de même taille, dont
// chaque élément est ce que rend le texte qu'elle remplace. Un texte et
// une cellule de motifs se cherchent motif par motif ; deux cellules,
// élément par élément.
std::vector<Valeur> regexpInterne(Interpreteur& it, std::vector<Valeur>& args, int nargout,
                                  bool ignorerCasse) {
    const char* nom = ignorerCasse ? "regexpi" : "regexp";
    exigerArguments(args, 2, 0, nom);
    auto estTableau = [](const Valeur& v) {
        return v.classe == Classe::Cellule || (v.classe == Classe::Chaine && v.nelem() != 1);
    };
    bool tableauTextes = estTableau(args[0]);
    bool tableauMotifs = estTableau(args[1]);
    if (!tableauTextes && !tableauMotifs) return regexpUn(it, args, nargout, ignorerCasse);
    auto elements = [&](const Valeur& v, const char* role) {
        std::vector<std::string> l;
        if (v.classe == Classe::Cellule) {
            for (const auto& c : v.cellules) {
                if (!(c.classe == Classe::Caractere && c.nlignes() <= 1) &&
                    !(c.classe == Classe::Chaine && c.nelem() == 1))
                    erreur("MATLAB:regexp:InvalidInput",
                           std::string("Each element of the ") + role + " cell array of " + nom +
                               " must be a character vector or a string.");
                l.push_back(c.versTexte());
            }
        } else {
            for (const auto& s : v.chaines) l.push_back(s);
        }
        return l;
    };
    std::vector<std::string> textes, motifs;
    if (tableauTextes) textes = elements(args[0], "text");
    else textes.push_back(args[0].versTexte());
    if (tableauMotifs) motifs = elements(args[1], "pattern");
    else motifs.push_back(args[1].versTexte());
    if (tableauTextes && tableauMotifs && textes.size() != motifs.size())
        erreur("MATLAB:regexp:CellArraySizeMismatch",
               std::string(nom) + ": the text and pattern cell arrays must have the same "
               "number of elements (" + std::to_string(textes.size()) + " and " +
               std::to_string(motifs.size()) + ").");
    Dims dims = tableauTextes ? args[0].dims : args[1].dims;
    std::size_t n = tableauTextes ? textes.size() : motifs.size();
    // les sorties sont déjà des cellules
    std::vector<Valeur> sousArgs;
    for (const Valeur& a : args)
        if (sousArgs.size() < 2 || !(a.estTexte() || a.estChaine()) ||
            minuscules(a.versTexte()) != "forcecelloutput")
            sousArgs.push_back(a);
    auto appeler = [&](const std::string& t, const std::string& m) {
        sousArgs[0] = args[0].classe == Classe::Chaine ? Valeur::chaine(t) : Valeur::texte(t);
        sousArgs[1] = Valeur::texte(m);
        return regexpUn(it, sousArgs, nargout, ignorerCasse);
    };
    std::vector<Valeur> sorties;
    for (std::size_t k = 0; k < n; ++k) {
        std::vector<Valeur> r = appeler(textes[tableauTextes ? k : 0],
                                        motifs[tableauMotifs ? k : 0]);
        if (sorties.empty()) {
            for (std::size_t q = 0; q < r.size(); ++q) sorties.push_back(Valeur::celluleDims(dims));
        }
        for (std::size_t q = 0; q < r.size() && q < sorties.size(); ++q)
            sorties[q].cellules[k] = r[q];
    }
    if (sorties.empty()) {
        // une cellule vide : autant de cellules vides que de sorties
        std::size_t combien = appeler("", "").size();
        for (std::size_t q = 0; q < combien; ++q) sorties.push_back(Valeur::celluleDims(dims));
    }
    return sorties;
}

FONCTION(fnRegexp) {
    INUTILISE
    return regexpInterne(it, args, nargout, false);
}
FONCTION(fnRegexpi) {
    INUTILISE
    return regexpInterne(it, args, nargout, true);
}

// Le remplacement MODELE écrit pour une correspondance : les opérateurs
// « $0 », « $1 », « $` », « $' », « $<nom> », les commandes « ${cmd} », et les
// caractères « \n », « \t », « \\ », « \$ » (page regexprep, Replacement Text).
static std::string ecrireRemplacement(Interpreteur& it, const std::string& modele,
                                      const std::u16string& texte, const Correspondance& m,
                                      const ExpressionReguliere& re) {
    std::string sortie, morceau;
    auto vider = [&] {
        sortie += remplacerJetons(morceau, texte, m, re, [](const std::string& s) { return s; });
        morceau.clear();
    };
    for (std::size_t k = 0; k < modele.size();) {
        if (modele[k] == '\\' && k + 1 < modele.size()) {
            vider();
            ++k;
            std::string rendu;
            if (lireCaractereEchappe(modele, k, rendu)) sortie += rendu;
            else sortie += modele[k++];
        } else if (modele[k] == '$' && k + 1 < modele.size() && modele[k + 1] == '{') {
            // jusqu'à l'accolade qui ferme, celles d'un texte '...' à part
            std::size_t f = k + 2;
            int ouvertes = 1;
            bool chaine = false;
            for (; f < modele.size(); ++f) {
                if (modele[f] == '\'') chaine = !chaine;
                if (!chaine && modele[f] == '{') ++ouvertes;
                if (!chaine && modele[f] == '}' && --ouvertes == 0) break;
            }
            if (f >= modele.size()) {
                morceau += modele[k++];
                continue;
            }
            vider();
            sortie += executerCommandeMotif(it, modele.substr(k + 2, f - k - 2), texte, m, re,
                                            RappelsMotif::Usage::Texte);
            k = f + 1;
        } else {
            morceau += modele[k++];
        }
    }
    vider();
    return sortie;
}

// 'preservecase' : REMPLACEMENT avec la casse d'ORIGINAL, s'il est tout en
// minuscules, tout en majuscules, fait de mots qui commencent tous par une
// majuscule, ou dont le premier seul en porte une ; en minuscules sinon
// (page regexprep, option 'preservecase').
static std::u16string commeLaCasse(const std::u16string& original,
                                   const std::u16string& remplacement) {
    auto haut = [](char16_t c) { return familleDe(c) == Famille::Majuscule; };
    bool minuscule = true, majuscule = true, chaqueMot = true, premierMot = true;
    bool vue = false;
    char16_t avant = ' ';
    for (char16_t c : original) {
        if (estLettre(c)) {
            const bool debutMot = !estLettre(avant);
            (haut(c) ? minuscule : majuscule) = false;
            if (haut(c) != debutMot) chaqueMot = false;
            if (haut(c) != !vue) premierMot = false;
            vue = true;
        }
        avant = c;
    }
    std::u16string r = remplacement;
    for (char16_t& c : r) c = enMinuscule(c);
    if (!vue || minuscule) return r;
    avant = ' ';
    vue = false;
    for (char16_t& c : r) {
        const char16_t lue = c;
        if (estLettre(c) && (majuscule || (chaqueMot && !estLettre(avant)) || (premierMot && !vue)))
            c = enMajuscule(c);
        vue = vue || estLettre(lue);
        avant = lue;
    }
    return r;
}

FONCTION(fnRegexprep) {
    INUTILISE
    exigerArguments(args, 3, 0, "regexprep");
    ListeTextes l = listeDe(args[0]);
    // Les motifs et les remplacements : un texte, ou une cellule (un
    // tableau de chaînes) qui en porte plusieurs. Une cellule de motifs
    // n'était lue que comme un texte vide.
    auto textes = [](const Valeur& v, const char* role, bool& plusieurs) {
        std::vector<std::string> t;
        plusieurs = v.classe == Classe::Cellule ||
                    (v.classe == Classe::Chaine && v.nelem() != 1);
        if (v.classe == Classe::Cellule) {
            for (const auto& c : v.cellules) {
                if (!(c.classe == Classe::Caractere && c.nlignes() <= 1) &&
                    !(c.classe == Classe::Chaine && c.nelem() == 1))
                    erreur("MATLAB:regexprep:InvalidInput",
                           std::string("Each element of the ") + role +
                               " cell array of regexprep must be a character vector or a "
                               "string.");
                t.push_back(c.versTexte());
            }
        } else if (plusieurs) {
            t = v.chaines;
        } else {
            t.push_back(v.versTexte());
        }
        return t;
    };
    bool motifsMultiples = false, remplacementsMultiples = false;
    const std::vector<std::string> motifs = textes(args[1], "expression", motifsMultiples);
    const std::vector<std::string> remplacements =
        textes(args[2], "replace", remplacementsMultiples);
    const ReglagesRecherche reglages = lireReglages(args, 3, false);
    // Les couples (motif, remplacement), appliqués dans l'ordre, chacun au
    // résultat du précédent (« applies the first expression to str, and
    // then applies each subsequent expression to the preceding result »).
    // Un seul remplacement sert à tous les motifs ; une cellule de
    // remplacements face à un seul motif fait autant de passes (« attempts
    // N matches and replacements ») ; deux cellules vont par paires et
    // doivent avoir autant d'éléments (page regexprep, argument replace).
    if (motifsMultiples && remplacementsMultiples && motifs.size() != remplacements.size())
        erreur("MatLibre:regexprep:nombreRemplacements",
               "regexprep: the expression and replace cell arrays must have the same number "
               "of elements (" + std::to_string(motifs.size()) + " and " +
               std::to_string(remplacements.size()) + ").");
    const std::size_t passes = motifsMultiples ? motifs.size() : remplacements.size();
    std::vector<std::shared_ptr<const ExpressionReguliere>> re;
    for (const auto& m : motifs) re.push_back(ExpressionReguliere::compiler(m, reglages.motif));
    // Une correspondance vide n'est remplacée qu'avec 'emptymatch' :
    // regexprep('abc', 'x*', '-') rend 'abc'.
    auto remplacer = [&](const std::u16string& s, const ExpressionReguliere& motif,
                         const std::string& remplacement) {
        std::u16string sortie;
        std::size_t dernier = 0;
        long rang = 0;
        const bool une = reglages.uneFois && reglages.numero <= 0;
        for (const Correspondance& m :
             chercherTout(s, motif, reglages.vides, une, rappelsMotif(it, s, motif))) {
            if (reglages.numero > 0 && ++rang != reglages.numero) continue;
            sortie.append(s, dernier, (std::size_t)m.debut - dernier);
            const std::u16string mis =
                versUnites(ecrireRemplacement(it, remplacement, s, m, motif));
            sortie += reglages.preserverCasse
                          ? commeLaCasse(s.substr((std::size_t)m.debut,
                                                  (std::size_t)(m.fin - m.debut)), mis)
                          : mis;
            dernier = (std::size_t)m.fin;
        }
        sortie.append(s, dernier, std::u16string::npos);
        return sortie;
    };
    std::vector<std::string> r;
    for (const std::string& brut : l.valeurs) {
        std::u16string s = versUnites(brut);
        for (std::size_t k = 0; k < passes; ++k)
            s = remplacer(s, *re[motifsMultiples ? k : 0],
                          remplacements[remplacementsMultiples ? k : 0]);
        r.push_back(versUtf8(s));
    }
    return {reconstituer(l, r)};
}

// ------------------------------------------------------------- conversions

FONCTION(fnCellstr) {
    INUTILISE
    exigerArguments(args, 1, 1, "cellstr");
    if (args[0].classe == Classe::Cellule) {
        for (const auto& c : args[0].cellules)
            if (!c.estTexte())
                erreur("MATLAB:cellstr:MustContainText",
                       "Cell elements must be character vectors.");
        return {args[0]};
    }
    ListeTextes l = listeDe(args[0]);
    const bool chaines = args[0].classe == Classe::Chaine;
    Valeur r = Valeur::celluleDims(chaines ? args[0].dims : Dims{(int)l.valeurs.size(), 1});
    for (std::size_t k = 0; k < l.valeurs.size(); ++k) {
        // '' est la valeur manquante d'une cellule de textes.
        std::string s = chaineManquante(l.valeurs[k]) ? std::string() : l.valeurs[k];
        // Seuls les blancs qui complètent les lignes d'un tableau de
        // caractères s'en vont.
        while (!chaines && !s.empty() && s.back() == ' ') s.pop_back();
        r.cellules[k] = Valeur::texte(s);
    }
    return {r};
}

FONCTION(fnIscellstr) {
    INUTILISE
    if (args[0].classe != Classe::Cellule) return {Valeur::booleen(false)};
    for (const auto& c : args[0].cellules)
        if (c.classe != Classe::Caractere) return {Valeur::booleen(false)};
    return {Valeur::booleen(true)};
}

FONCTION(fnString) {
    INUTILISE
    if (args.empty()) return {Valeur::videClasse(Classe::Chaine)};
    exigerSansObjet(args[0], "string");
    if (args[0].classe != Classe::Cellule) return {enChaines(args[0])};
    // Une date, une catégorie, une valeur manquante se convertissent par
    // leur propre méthode string.
    Valeur v = args[0];
    for (auto& c : v.cellules)
        if (c.classe == Classe::Objet) {
            auto r = it.appelerMethode(c, "string", {}, 1);
            if (!r.empty()) c = r[0];
        }
    return {enChaines(v)};
}

// Un code hors de l'intervalle d'un caractère n'est d'aucune famille.
static Valeur parFamille(const Valeur& v, const char* nom, bool (*dedans)(char16_t)) {
    exigerNumerique(v, nom);
    Valeur r = Valeur::matriceDims(v.dims);
    r.classe = Classe::Logique;
    for (std::size_t k = 0; k < v.nelem(); ++k) {
        const double x = v.re[k];
        r.re[k] = x >= 0.0 && x <= 65535.0 && dedans((char16_t)(int)x) ? 1 : 0;
    }
    return r;
}

FONCTION(fnIsspace) {
    INUTILISE
    return {parFamille(args[0], "isspace", estBlanc)};
}
FONCTION(fnIsletter) {
    INUTILISE
    return {parFamille(args[0], "isletter", estLettre)};
}
FONCTION(fnIsdigitTexte) {
    INUTILISE
    return {parFamille(args[0], "isdigit", [](char16_t c) { return c >= '0' && c <= '9'; })};
}

// Les catégories d'isstrprop : « categories defined by the Unicode standard ».
// Les signes ASCII ($ + < = > ^ ` | ~) restent de la ponctuation, comme
// l'entend la bibliothèque C, là où Unicode les range parmi les symboles.
static bool ponctuation(char16_t c) {
    const Famille f = familleDe(c);
    return f == Famille::Ponctuation || (c < 128 && f == Famille::Signe);
}
// « All Unicode characters as graphic, except unassigned, whitespace, line
// separator, paragraph separator, control, private user-defined, surrogate. »
static bool graphique(char16_t c) {
    const Famille f = familleDe(c);
    return f != Famille::Autre && f != Famille::Commande && f != Famille::Blanc;
}
static bool chiffreAscii(char16_t c) { return c >= '0' && c <= '9'; }

FONCTION(fnIsstrprop) {
    exigerArguments(args, 2, 2, "isstrprop");
    const Valeur& v = args[0];
    // Une cellule, ou plusieurs chaînes : un masque par élément.
    if (v.classe == Classe::Cellule || (v.estChaine() && v.nelem() != 1)) {
        Valeur r = Valeur::celluleDims(v.dims);
        for (std::size_t k = 0; k < v.nelem(); ++k) {
            std::vector<Valeur> un = {v.estChaine() ? Valeur::texte(v.chaines[k]) : v.cellules[k],
                                      args[1]};
            r.cellules[k] = fnIsstrprop(it, un, 1)[0];
        }
        return {r};
    }
    static const std::map<std::string, bool (*)(char16_t)> categories = {
        {"alpha", estLettre},
        {"alphanum", [](char16_t c) { return estLettre(c) || familleDe(c) == Famille::Chiffre; }},
        {"cntrl", [](char16_t c) {
             return familleDe(c) == Famille::Commande || (c >= 9 && c <= 13) || c == 0x85;
         }},
        {"digit", [](char16_t c) { return familleDe(c) == Famille::Chiffre; }},
        {"graphic", graphique},
        {"lower", [](char16_t c) { return familleDe(c) == Famille::Minuscule; }},
        {"print", [](char16_t c) { return c == ' ' || graphique(c); }},
        {"punct", ponctuation},
        {"upper", [](char16_t c) { return familleDe(c) == Famille::Majuscule; }},
        {"wspace", estBlanc},
        {"xdigit", [](char16_t c) {
             return chiffreAscii(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
         }}};
    const std::string nom = args[1].versTexte();
    const auto f = categories.find(minuscules(nom));
    if (f == categories.end())
        erreur("MATLAB:isstrprop:Propriete", "Unknown property: " + nom + ".");
    return {parFamille(v.estChaine() ? Valeur::texte(v.chaines[0]) : v, "isstrprop", f->second)};
}

// unicode2native et native2unicode : le même code que les fichiers. Une
// colonne rend une colonne : « the same general array shape as bytes ».
static bool enColonne(const Valeur& v) {
    return v.dims.size() == 2 && v.dims[1] == 1 && v.dims[0] > 1;
}
FONCTION(fnUnicode2native) {
    INUTILISE
    exigerArguments(args, 1, 2, "unicode2native");
    const Encodage e = encodageNomme(args.size() > 1 ? args[1].versTexte() : std::string());
    if (!args[0].estTexte() && !args[0].estChaine())
        erreur("MATLAB:unicode2native:InvalidInput", "The first argument must be text.");
    Valeur t = args[0].estChaine() ? Valeur::texte(args[0].versTexte()) : args[0];
    t.dims = {1, (int)t.nelem()};
    const std::string octets = encoder(t.versTexte(), e);
    Valeur r = Valeur::matrice(1, (int)octets.size());
    r.classe = Classe::UInt8;
    for (std::size_t k = 0; k < octets.size(); ++k) r.re[k] = (unsigned char)octets[k];
    if (enColonne(args[0])) r.dims = {(int)octets.size(), 1};
    return {r};
}
FONCTION(fnNative2unicode) {
    INUTILISE
    exigerArguments(args, 1, 2, "native2unicode");
    const Encodage e = encodageNomme(args.size() > 1 ? args[1].versTexte() : std::string());
    if (args[0].estTexte() || args[0].estChaine()) return {args[0]};
    exigerNumerique(args[0], "native2unicode");
    std::string octets;
    for (std::size_t k = 0; k < args[0].nelem(); ++k) {
        const double x = args[0].re[k];
        if (!(x >= 0 && x <= 255) || x != std::floor(x))
            erreur("MATLAB:native2unicode:InvalidInput",
                   "The bytes must be integers from 0 to 255.");
        if (e == Encodage::Ascii && x > 127)
            erreur("MATLAB:unicode:HorsAscii", "A byte above 127 is not US-ASCII.");
        octets += (char)(unsigned char)(int)x;
    }
    const std::u16string u = versUnites(decoder(octets, e));
    Valeur r = texteUnites(u);
    if (enColonne(args[0])) r.dims = {(int)u.size(), 1};
    return {r};
}

FONCTION(fnStrvcat) {
    INUTILISE
    std::vector<std::string> lignes;
    for (const auto& a : args)
        for (auto& s : listeDe(a).valeurs) lignes.push_back(std::move(s));
    if (lignes.empty()) return {Valeur::texte("")};
    return {matriceTexte(lignes)};
}

// Un morceau d'un format : du texte, ou un opérateur et ce qu'il prend.
struct MorceauFormat {
    std::string texte;
    std::size_t valeurs = 0;   // la sienne, et une par « * »
    std::size_t numero = 0;    // le plus grand N de ses « N$ », zéro sans numéro
};

// L'opérateur qui commence au « % » de FORMAT[K], comme sprintf le lit. Son
// texte est vide si ce « % » n'en ouvre aucun.
MorceauFormat operateurFormat(const std::string& format, std::size_t k) {
    std::size_t fin = k + 1;
    MorceauFormat m;
    auto chiffres = [&] {
        while (fin < format.size() && std::isdigit((unsigned char)format[fin])) ++fin;
    };
    auto un = [&](const char* parmi) {
        return fin < format.size() && std::strchr(parmi, format[fin]) != nullptr;
    };
    auto numero = [&] {
        const std::size_t debut = fin;
        chiffres();
        if (fin == debut || fin > debut + 6 || !un("$")) {
            fin = debut;
            return;
        }
        m.numero = std::max<std::size_t>(m.numero, std::stoul(format.substr(debut, fin - debut)));
        ++fin;
    };
    auto taille = [&] {
        while (un("*0123456789")) {
            if (format[fin++] != '*') continue;
            ++m.valeurs;
            numero();
        }
    };
    numero();
    while (un("-+ #0")) ++fin;
    taille();
    if (un(".")) {
        ++fin;
        taille();
    }
    if (un("bt") && fin + 1 < format.size() && std::strchr("xXou", format[fin + 1])) ++fin;
    while (un("hlLqjzt")) ++fin;
    if (!un("diuoxXfeEgGcs")) return {};
    ++m.valeurs;
    m.texte = format.substr(k, fin + 1 - k);
    return m;
}

std::vector<MorceauFormat> decouperFormat(const std::string& format) {
    std::vector<MorceauFormat> morceaux;
    std::string litteral;
    for (std::size_t k = 0; k < format.size();) {
        const bool double_ = format[k] == '%' && k + 1 < format.size() && format[k + 1] == '%';
        const MorceauFormat m =
            format[k] == '%' && !double_ ? operateurFormat(format, k) : MorceauFormat();
        if (m.texte.empty()) {
            litteral += format.substr(k, double_ ? 2 : 1);
            k += double_ ? 2 : 1;
            continue;
        }
        if (!litteral.empty()) morceaux.push_back({litteral, 0, 0});
        litteral.clear();
        morceaux.push_back(m);
        k += m.texte.size();
    }
    if (!litteral.empty()) morceaux.push_back({litteral, 0, 0});
    return morceaux;
}

// Le texte d'un morceau sans opérateur, séquences traduites ; une séquence
// inconnue reste écrite, là où sprintf coupe le texte. Avec TEL_QUEL,
// « \\ » et « %% » restent doubles.
std::string ecrireLitteral(const std::string& texte, bool& moities, bool telQuel = false) {
    std::string s;
    for (std::size_t k = 0; k < texte.size(); ++k) {
        const char c = texte[k];
        const bool dernier = k + 1 >= texte.size();
        if ((c == '\\' || c == '%') && !dernier && texte[k + 1] == c) {
            s.append(telQuel ? 4 : 2, c);
            ++k;
        } else if (c == '%') {
            s += "%%";
        } else {
            s += c;
            if (c == '\\' && !dernier && texte[k + 1] != '%') s += texte[++k];
        }
    }
    return formatFragment(s, {}, 0, moities);
}

// Les données d'un argument de compose : une valeur par case, et un texte par
// ligne pour un tableau de caractères.
struct DonneesCompose {
    Valeur v;
    std::size_t lignes = 0, colonnes = 0;
};

DonneesCompose donneesCompose(Interpreteur& it, const Valeur& v, bool seul) {
    DonneesCompose d;
    d.v = v;
    if (v.classe == Classe::Objet) d.v = it.appeler("string", {v}, 1).at(0);
    // Un texte vide parmi d'autres données vaut "" : une ligne, un texte vide.
    if (d.v.classe == Classe::Caractere && d.v.nelem() == 0 && !seul) d.v = Valeur::chaine("");
    d.lignes = (std::size_t)d.v.nlignes();
    d.colonnes = d.lignes == 0 ? (std::size_t)d.v.ncolonnes() : d.v.nelem() / d.lignes;
    if (d.v.classe == Classe::Caractere && d.v.nelem() > 0) d.colonnes = 1;
    return d;
}

Valeur caseCompose(const DonneesCompose& d, std::size_t ligne, std::size_t colonne) {
    if (d.v.classe != Classe::Caractere) return extraireElement(d.v, colonne * d.lignes + ligne);
    std::string s;
    for (std::size_t c = 0; c < d.v.nelem() / d.lignes; ++c)
        s += (char)(unsigned char)d.v.re[c * d.lignes + ligne];
    return Valeur::texte(s);
}

// compose(txt) : « translates all escape-character sequences except for \\ and
// %% » quand le texte porte un opérateur, et toutes sinon.
std::string traduireSequences(const std::string& texte) {
    const std::vector<MorceauFormat> morceaux = decouperFormat(texte);
    const bool operateurs = std::any_of(morceaux.begin(), morceaux.end(),
                                        [](const MorceauFormat& m) { return m.valeurs > 0; });
    std::string sortie;
    bool moities = false;
    for (const auto& m : morceaux)
        sortie += m.valeurs > 0 ? m.texte : ecrireLitteral(m.texte, moities, operateurs);
    if (moities) reunirMoities(sortie);
    return sortie;
}

// compose(formatSpec,A1,...,AN) : « applies formatSpec to each row of A,
// formatting values from A in column order ». Une ligne de données donne une
// ligne de textes, et une colonne de plus chaque fois que le format se répète.
FONCTION(fnCompose) {
    INUTILISE
    exigerArguments(args, 1, 0, "compose");
    const Valeur& format = args[0];
    const bool enChaines = format.classe == Classe::Chaine;
    if (!enChaines && format.classe != Classe::Caractere &&
        !(format.classe == Classe::Cellule && args.size() == 1))
        erreur("MATLAB:string:MustBeStringScalarOrCharacterVector",
               "First argument must be text.");
    auto rendre = [&](const Dims& dims, const std::vector<std::string>& textes) {
        Valeur r;
        if (enChaines) {
            r.classe = Classe::Chaine;
            r.dims = dims;
            r.chaines.assign(textes.begin(), textes.end());
            return r;
        }
        r = Valeur::celluleDims(dims);
        for (std::size_t k = 0; k < textes.size(); ++k) r.cellules[k] = Valeur::texte(textes[k]);
        return r;
    };
    if (args.size() == 1) {
        std::vector<std::string> textes;
        if (enChaines) {
            for (const auto& s : format.chaines) textes.push_back(traduireSequences(s));
            return {rendre(format.dims, textes)};
        }
        if (format.classe == Classe::Caractere)
            return {rendre({1, 1}, {traduireSequences(format.versTexte())})};
        for (const auto& c : format.cellules) textes.push_back(traduireSequences(c.versTexte()));
        return {rendre(format.dims, textes)};
    }
    if (enChaines && format.nelem() != 1)
        erreur("MATLAB:string:MustBeStringScalarOrCharacterVector",
               "Format must be a string scalar or character vector.");
    const std::vector<MorceauFormat> morceaux = decouperFormat(format.versTexte());
    std::size_t parTour = 0;
    bool numerote = false;
    for (const auto& m : morceaux) {
        parTour += m.valeurs;
        numerote = numerote || m.numero > 0;
    }
    if (parTour == 0)
        erreur("MATLAB:compose:NoFormatOperators",
               "Format must contain at least one formatting operator.");
    std::vector<DonneesCompose> donnees;
    std::size_t colonnes = 0;
    for (std::size_t k = 1; k < args.size(); ++k) {
        donnees.push_back(donneesCompose(it, args[k], args.size() == 2));
        colonnes += donnees.back().colonnes;
        if (donnees.back().lignes != donnees.front().lignes)
            erreur("MATLAB:compose:RowMismatch",
                   "Input data arrays must have the same number of rows.");
    }
    // « If A is an empty array with zero columns, then compose returns str
    // with the same size as A ».
    if (colonnes == 0) return {rendre(donnees.front().v.dims, {})};
    const std::size_t lignes = donnees.front().lignes,
                      tours = numerote ? 1 : (colonnes + parTour - 1) / parTour;
    std::vector<std::string> textes(lignes * tours);
    for (std::size_t l = 0; l < lignes; ++l) {
        std::vector<Valeur> valeurs;
        for (const auto& d : donnees)
            for (std::size_t c = 0; c < d.colonnes; ++c) valeurs.push_back(caseCompose(d, l, c));
        std::size_t prises = 0;
        for (std::size_t t = 0; t < tours; ++t) {
            std::string& s = textes[t * lignes + l];
            bool moities = false;
            for (const auto& m : morceaux) {
                if (m.valeurs == 0) {
                    s += ecrireLitteral(m.texte, moities);
                } else if (numerote ? m.numero > 0 && m.numero <= valeurs.size()
                                    : prises + m.valeurs <= valeurs.size()) {
                    // « %2$s » choisit dans toute la ligne de données.
                    const auto debut = valeurs.begin() + (long)prises;
                    s += formatFragment(
                        m.texte, numerote ? valeurs
                                          : std::vector<Valeur>(debut, debut + (long)m.valeurs),
                        0, moities);
                    if (!numerote) prises += m.valeurs;
                } else {
                    s += m.texte;   // « appear unchanged in str »
                    prises = valeurs.size();
                }
            }
            if (moities) reunirMoities(s);
        }
    }
    return {rendre({(int)lignes, (int)tours}, textes)};
}

// Tri « naturel » : les suites de chiffres se comparent comme des
// nombres, le reste caractere par caractere. « fichier2 » passe ainsi
// avant « fichier10 », que l'ordre alphabetique met a l'envers.
int comparerNaturel(const std::string& a, const std::string& b) {
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        bool chiffreA = std::isdigit((unsigned char)a[i]) != 0;
        bool chiffreB = std::isdigit((unsigned char)b[j]) != 0;
        if (chiffreA && chiffreB) {
            // Les zeros de tete ne comptent pas dans la valeur.
            std::size_t da = i, db = j;
            while (da < a.size() && a[da] == '0') ++da;
            while (db < b.size() && b[db] == '0') ++db;
            std::size_t fa = da, fb = db;
            while (fa < a.size() && std::isdigit((unsigned char)a[fa])) ++fa;
            while (fb < b.size() && std::isdigit((unsigned char)b[fb])) ++fb;
            if (fa - da != fb - db) return (fa - da) < (fb - db) ? -1 : 1;
            for (std::size_t k = 0; k < fa - da; ++k)
                if (a[da + k] != b[db + k]) return a[da + k] < b[db + k] ? -1 : 1;
            i = fa;
            j = fb;
            continue;
        }
        if (a[i] != b[j]) return (unsigned char)a[i] < (unsigned char)b[j] ? -1 : 1;
        ++i;
        ++j;
    }
    if (i < a.size()) return 1;
    if (j < b.size()) return -1;
    return 0;
}

FONCTION(fnNatsort) {
    INUTILISE
    exigerArguments(args, 1, 1, "natsort");
    ListeTextes l = listeDe(args[0]);
    std::vector<std::size_t> ordre(l.valeurs.size());
    for (std::size_t k = 0; k < ordre.size(); ++k) ordre[k] = k;
    std::stable_sort(ordre.begin(), ordre.end(), [&](std::size_t x, std::size_t y) {
        return comparerNaturel(l.valeurs[x], l.valeurs[y]) < 0;
    });
    std::vector<Valeur> tries;
    for (std::size_t k : ordre) tries.push_back(Valeur::texte(l.valeurs[k]));
    if (nargout >= 2) {
        std::vector<double> indices;
        for (std::size_t k : ordre) indices.push_back((double)(k + 1));
        return {Valeur::celluleLigne(tries), Valeur::ligne(indices)};
    }
    return {Valeur::celluleLigne(tries)};
}


// --- espace de noms matlab.lang ------------------------------------------

bool nomDeVariable(const std::string& s) {
    bool ok = !s.empty() && std::isalpha((unsigned char)s[0]) != 0;
    for (char c : s)
        if (!std::isalnum((unsigned char)c) && c != '_') ok = false;
    return ok && !estMotCle(s);
}

std::string enMinuscules(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// Combien d'octets tient le caractère UTF-8 qui commence en I ; un octet
// qui n'en commence pas de valide compte seul.
std::size_t longueurUtf8(const std::string& s, std::size_t i) {
    const unsigned char c = (unsigned char)s[i];
    const std::size_t l = c >= 0xF0 && c < 0xF8 ? 4 : c >= 0xE0 && c < 0xF0 ? 3
                        : c >= 0xC0 && c < 0xE0 ? 2 : 1;
    if (i + l > s.size()) return 1;
    for (std::size_t k = 1; k < l; ++k)
        if (((unsigned char)s[i + k] & 0xC0) != 0x80) return 1;
    return l;
}

}  // namespace

// matlab.lang.makeValidName : les blancs s'effacent et la minuscule qui les
// suit devient capitale, puis chaque caractère qu'un nom ne porte pas laisse
// la place à REMPLACEMENT — "underscore", "delete" ou "hex" — et PREFIXE
// précède ce qui ne commence pas par une lettre. La page ne parle pas des
// mots réservés ; GNU Octave rend « xEnd » pour « end », et nous aussi.
std::string rendreNomValide(const std::string& entree, const std::string& remplacement,
                            const std::string& prefixe) {
    auto blanc = [](char c) { return c == ' ' || (c >= '\t' && c <= '\r'); };
    auto lettre = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    std::string s;
    bool apresBlanc = false;
    for (const char c : entree) {
        if (blanc(c)) {
            apresBlanc = !s.empty();
            continue;
        }
        s += apresBlanc && c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
        apresBlanc = false;
    }
    if (estMotCle(s)) {
        if (s[0] >= 'a' && s[0] <= 'z') s[0] = (char)(s[0] - 'a' + 'A');
        s = prefixe + s;
    }
    if (s.empty() || !lettre(s[0])) s = prefixe + s;
    std::string r;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i];
        if (lettre(s[i]) || (c >= '0' && c <= '9') || c == '_') {
            r += s[i++];
            continue;
        }
        // Un caractère hors ASCII tient sur plusieurs octets et n'est
        // remplacé qu'une fois.
        const std::size_t l = longueurUtf8(s, i);
        unsigned code = l == 1 ? c : c & (0xFFu >> (l + 1));
        for (std::size_t k = 1; k < l; ++k) code = (code << 6) | ((unsigned char)s[i + k] & 0x3Fu);
        i += l;
        if (remplacement == "underscore") {
            r += '_';
        } else if (remplacement == "hex") {
            char tampon[16];
            std::snprintf(tampon, sizeof tampon, "0x%02X", code);
            r += tampon;
        }
    }
    if (r.size() > 63) r.resize(63);   // namelengthmax
    return r;
}

namespace {

FONCTION(fnMakeValidName) {
    INUTILISE
    const char* nom = "matlab.lang.makeValidName";
    exigerArguments(args, 1, 5, nom);
    std::string remplacement = "underscore", prefixe = "x";
    if (args.size() % 2 == 0)
        erreur("MATLAB:makeValidName:options", "Options must be given as name-value pairs.");
    for (std::size_t k = 1; k + 1 < args.size(); k += 2) {
        const std::string option = enMinuscules(args[k].versTexte());
        const std::string valeur = args[k + 1].versTexte();
        if (option == "replacementstyle") {
            remplacement = enMinuscules(valeur);
            if (remplacement != "underscore" && remplacement != "delete" && remplacement != "hex")
                erreur("MATLAB:makeValidName:InvalidReplacementStyle",
                       "ReplacementStyle must be 'underscore', 'delete' or 'hex'.");
        } else if (option == "prefix") {
            prefixe = valeur;
            if (!nomDeVariable(prefixe))
                erreur("MATLAB:makeValidName:InvalidPrefix",
                       "Prefix must be a valid variable name.");
        } else {
            erreur("MATLAB:makeValidName:UnknownOption",
                   "Unknown option '" + args[k].versTexte() +
                       "'. The options are 'ReplacementStyle' and 'Prefix'.");
        }
    }
    Valeur r = args[0];
    Valeur modifies = Valeur::matriceDims(
        r.classe == Classe::Cellule || r.classe == Classe::Chaine ? r.dims : Dims{1, 1});
    modifies.classe = Classe::Logique;
    auto rendre = [&](const std::string& avant, std::size_t k) {
        std::string apres = rendreNomValide(avant, remplacement, prefixe);
        modifies.re[k] = apres != avant;
        return apres;
    };
    if (r.classe == Classe::Cellule) {
        for (std::size_t k = 0; k < r.cellules.size(); ++k) {
            if (!r.cellules[k].estTexte() && !r.cellules[k].estChaine())
                erreur("MATLAB:makeValidName:InvalidCandidateNames",
                       "The input must be a string array, a character vector, or a cell "
                       "array of character vectors.");
            r.cellules[k] = Valeur::texte(rendre(r.cellules[k].versTexte(), k));
        }
    } else if (r.classe == Classe::Chaine) {
        for (std::size_t k = 0; k < r.chaines.size(); ++k) r.chaines[k] = rendre(r.chaines[k], k);
    } else if (r.classe == Classe::Caractere && (r.estLigne() || r.estVide())) {
        r = Valeur::texte(rendre(r.versTexte(), 0));
    } else {
        erreur("MATLAB:makeValidName:InvalidCandidateNames",
               "The input must be a string array, a character vector, or a cell array of "
               "character vectors.");
    }
    if (nargout < 2) return {r};
    return {r, modifies};
}

FONCTION(fnMakeUniqueStrings) {
    INUTILISE
    exigerArguments(args, 1, 3, "matlab.lang.makeUniqueStrings");
    std::vector<std::string> noms;
    bool cellule = args[0].classe == Classe::Cellule;
    if (cellule)
        for (const auto& c : args[0].cellules) noms.push_back(c.versTexte());
    else
        noms.push_back(args[0].versTexte());
    std::set<std::string> vus;
    for (auto& n : noms) {
        if (!vus.count(n)) { vus.insert(n); continue; }
        int k = 1;
        std::string candidat;
        do {
            candidat = n + "_" + std::to_string(k++);
        } while (vus.count(candidat));
        n = candidat;
        vus.insert(n);
    }
    if (!cellule) return {Valeur::texte(noms[0])};
    std::vector<Valeur> cases;
    for (const auto& n : noms) cases.push_back(Valeur::texte(n));
    Valeur r = Valeur::celluleLigne(cases);
    r.dims = args[0].dims;
    return {r};
}

FONCTION(fnIsValidName) {
    INUTILISE
    exigerArguments(args, 1, 1, "isvarname");
    return {Valeur::booleen(nomDeVariable(args[0].versTexte()))};
}

}  // namespace

void enregistrerTexte(Interpreteur& it) {
    it.enregistrer("upper", fnUpper, "texte", "upper  Passe en majuscules.");
    it.enregistrer("toupper", fnUpper, "texte", "toupper  Passe en majuscules.");
    it.enregistrer("lower", fnLower, "texte", "lower  Passe en minuscules.");
    it.enregistrer("tolower", fnLower, "texte", "tolower  Passe en minuscules.");
    it.enregistrer("strtrim", fnStrtrim, "texte", "strtrim  Retire les blancs aux deux bouts.");
    it.enregistrer("deblank", fnDeblank, "texte", "deblank  Retire les blancs finaux.");
    it.enregistrer("strcat", fnStrcat, "texte", "strcat  Concatene des textes.");
    it.enregistrer("strcmp", fnStrcmp, "texte", "strcmp  Comparaison exacte.");
    it.enregistrer("strcmpi", fnStrcmpi, "texte", "strcmpi  Comparaison sans la casse.");
    it.enregistrer("strncmp", fnStrncmp, "texte", "strncmp  Comparaison des n premiers.");
    it.enregistrer("strncmpi", fnStrncmpi, "texte",
                   "strncmpi  Comparaison des n premiers, sans la casse.");
    it.enregistrer("strfind", fnStrfind, "texte", "strfind  Positions d'un motif.");
    it.enregistrer("strrep", fnStrrep, "texte", "strrep  Remplace un motif.");
    it.enregistrer("strsplit", fnStrsplit, "texte", "strsplit  Decoupe selon un separateur.");
    it.enregistrer("strjoin", fnStrjoin, "texte", "strjoin  Assemble avec un separateur.");
    it.enregistrer("strtok", fnStrtok, "texte", "strtok  Premier jeton et reste.");
    it.enregistrer("reverse", fnFliplrTexte, "texte", "reverse  Inverse un texte.");
    it.enregistrer("blanks", fnBlanks, "texte", "blanks  Chaine de n espaces.");
    it.enregistrer("newline", fnNewline, "texte", "newline  Caractere de fin de ligne.");
    it.enregistrer("strjust", fnStrjust, "texte", "strjust  Justifie un tableau de caracteres.");
    it.enregistrer("contains", fnContains, "texte", "contains  Le texte contient-il le motif.");
    it.enregistrer("startsWith", fnStartsWith, "texte", "startsWith  Commence par le motif.");
    it.enregistrer("endsWith", fnEndsWith, "texte", "endsWith  Finit par le motif.");
    it.enregistrer("strlength", fnStrlength, "texte", "strlength  Longueur de chaque texte.");
    it.enregistrer("pad", fnPad, "texte", "pad  Complete par des espaces.");
    it.enregistrer("regexp", fnRegexp, "texte", "regexp  Expression reguliere.");
    it.enregistrer("regexpi", fnRegexpi, "texte", "regexpi  Expression reguliere, sans la casse.");
    it.enregistrer("regexprep", fnRegexprep, "texte", "regexprep  Remplacement par motif.");
    it.enregistrer("cellstr", fnCellstr, "texte", "cellstr  Vers cellule de textes.");
    it.enregistrer("iscellstr", fnIscellstr, "texte", "iscellstr  Cellule de textes ?");
    it.enregistrer("string", fnString, "texte", "string  Vers tableau string.");
    it.enregistrer("isspace", fnIsspace, "texte", "isspace  Caracteres blancs.");
    it.enregistrer("isletter", fnIsletter, "texte", "isletter  Caracteres alphabetiques.");
    it.enregistrer("isstrprop", fnIsstrprop, "texte", "isstrprop  Nature de chaque caractere.");
    it.enregistrer("unicode2native", fnUnicode2native, "texte",
                   "unicode2native  Texte converti en octets.");
    it.enregistrer("native2unicode", fnNative2unicode, "texte",
                   "native2unicode  Octets convertis en texte.");
    it.enregistrer("isdigit", fnIsdigitTexte, "texte", "isdigit  Caracteres numeriques.");
    it.enregistrer("strvcat", fnStrvcat, "texte", "strvcat  Empile des textes en lignes.");
    it.enregistrer("compose", fnCompose, "texte", "compose  Un texte par ligne de donnees.");
    it.enregistrer("natsort", fnNatsort, "texte", "natsort  Tri naturel (identite ici).");
    it.enregistrer("strip", fnStrip, "texte", "strip  Retire les blancs ou un caractere, d'un cote ou des deux.");
    it.enregistrer("matlab.lang.makeValidName", fnMakeValidName, "texte",
                   "matlab.lang.makeValidName  Rend un identifiant valide.");
    it.enregistrer("matlab.lang.makeUniqueStrings", fnMakeUniqueStrings, "texte",
                   "matlab.lang.makeUniqueStrings  Rend les noms uniques.");
    it.enregistrer("isvarname", fnIsValidName, "texte",
                   "isvarname  Vrai si le texte est un nom de variable valide.");
    it.enregistrer("erase", fnErase, "texte", "erase  Retire toutes les occurrences d'un motif.");
    it.enregistrer("replace", fnReplace, "texte", "replace  Remplace un ou plusieurs motifs.");
    it.enregistrer("insertAfter", fnInsertAfter, "texte", "insertAfter  Insere apres chaque motif.");
    it.enregistrer("insertBefore", fnInsertBefore, "texte", "insertBefore  Insere avant chaque motif.");
    it.enregistrer("extractAfter", fnExtractAfter, "texte", "extractAfter  Ce qui suit le motif.");
    it.enregistrer("extractBefore", fnExtractBefore, "texte", "extractBefore  Ce qui precede le motif.");
    it.enregistrer("extractBetween", fnExtractBetween, "texte", "extractBetween  Ce qui separe deux motifs.");
    it.enregistrer("replaceBetween", fnReplaceBetween, "texte", "replaceBetween  Remplace ce qui est entre deux bornes.");
    it.enregistrer("eraseBetween", fnEraseBetween, "texte", "eraseBetween  Efface ce qui est entre deux bornes.");
    it.enregistrer("count", fnCount, "texte", "count  Nombre d'occurrences d'un motif.");
    it.enregistrer("matches", fnMatches, "texte", "matches  Le texte est-il exactement le motif.");
    it.enregistrer("regexptranslate", fnRegexptranslate, "texte",
                   "regexptranslate  Rend un texte utilisable comme motif.");
}

}  // namespace matlibre
