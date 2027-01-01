// Communs.cpp — briques partagées par tous les modules de la bibliothèque.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <sstream>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {

void exigerArguments(const std::vector<Valeur>& args, std::size_t mini, std::size_t maxi,
                     const char* nom) {
    if (args.size() < mini)
        erreur("MATLAB:minrhs", "Not enough input arguments.");
    if (maxi != 0 && args.size() > maxi)
        erreur("MATLAB:TooManyInputs", "Too many input arguments.");
}

// Ce qui ne porte pas de nombres : une cellule, une structure, un objet,
// une poignee. « nelem » y compte des elements que « re » n'a pas, si
// bien qu'un parcours de « re » sort du tableau. A appeler avant de le
// parcourir, dans les fonctions qui le font a la main.
void exigerNumerique(const Valeur& v, const char* nom) {
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Objet || v.classe == Classe::Fonction ||
        v.classe == Classe::Chaine)
        erreur("MATLAB:UndefinedFunction",
               formater("Undefined function '%s' for input arguments of type '%s'.", nom,
                        v.classeNom().c_str()));
}

// Une taille : finie, positive, representable en « int ». Sans ce
// controle, « (int)NaN » vaut INT_MIN et l'on demandait un tableau de
// taille negative.
int argTaille(double x, const char* nom) {
    if (!std::isfinite(x) || x < 0.0 || x > 2147483647.0)
        erreur("MATLAB:invalidSizeInput",
               formater("Size argument of '%s' must be a finite non-negative integer.",
                        nom));
    return (int)x;
}

// L'ordre donne a PERMUTE doit etre une permutation de 1..N, N valant au
// moins le nombre de dimensions : un ordre incomplet ou hors bornes
// indexait le tableau hors de lui.
void exigerPermutation(const Valeur& ordre, const Valeur& v, const char* nom) {
    std::size_t n = ordre.nelem();
    if (n < v.dims.size())
        erreur("MATLAB:permute:invalidPermutation",
               formater("ORDER must have at least N elements for an N-D array in '%s'.",
                        nom));
    std::vector<bool> vus(n, false);
    for (std::size_t k = 0; k < n && k < ordre.re.size(); ++k) {
        double x = ordre.re[k];
        if (!(x >= 1.0 && x <= (double)n) || x != std::floor(x) || vus[(std::size_t)x - 1])
            erreur("MATLAB:permute:invalidPermutation",
                   formater("ORDER must be a permutation of 1:N in '%s'.", nom));
        vus[(std::size_t)x - 1] = true;
    }
}

// Comme au-dessus, mais les cellules restent admises : « sort », « setdiff »
// et « string » travaillent aussi sur des cellules de textes.
void exigerSansObjet(const Valeur& v, const char* nom) {
    if (v.classe == Classe::Structure || v.classe == Classe::Objet ||
        v.classe == Classe::Fonction)
        erreur("MATLAB:UndefinedFunction",
               formater("Undefined function '%s' for input arguments of type '%s'.", nom,
                        v.classeNom().c_str()));
}

void exigerSansFonction(const Valeur& v, const char* nom) {
    if (v.classe != Classe::Fonction) return;
    erreur("MATLAB:UndefinedFunction",
           formater("Undefined function '%s' for input arguments of type '%s'.", nom,
                    v.classeNom().c_str()));
}

double argScalaire(const std::vector<Valeur>& args, std::size_t k, const char* nom) {
    if (k >= args.size())
        erreur("MATLAB:minrhs", "Not enough input arguments.");
    const Valeur& v = args[k];
    if (v.nelem() < 1)
        erreur("MATLAB:expectedScalar",
               formater("Expected input number %zu of '%s' to be a scalar.", k + 1, nom));
    return v.re.empty() ? 0.0 : v.re[0];
}

std::string argTexte(const std::vector<Valeur>& args, std::size_t k, const char* nom) {
    if (k >= args.size())
        erreur("MATLAB:minrhs", "Not enough input arguments.");
    const Valeur& v = args[k];
    if (!v.estTexte() && !v.estChaine())
        erreur("MATLAB:invalidType",
               formater("Expected input number %zu of '%s' to be a character vector or "
                        "string.", k + 1, nom));
    return v.versTexte();
}

void rognerDimsFinales(Dims& d) {
    // MATLAB ne garde jamais de dimension singleton en queue au-dela de la
    // deuxieme : size(zeros(2,2,1,1)) vaut [2 2].
    while (d.size() > 2 && d.back() == 1) d.pop_back();
    while (d.size() < 2) d.push_back(1);
}

// Une cellule, une structure, un objet ou une poignee ne portent aucun
// nombre : « nelem » compte leurs elements, mais « re » est vide. Lire
// « re[k] » sortait du tableau, et « zeros({1,2}) » faisait tomber le
// programme. MATLAB refuse, en le disant.
static void exigerTailleNumerique(const Valeur& v) {
    if (v.classe == Classe::Cellule || v.classe == Classe::Structure ||
        v.classe == Classe::Objet || v.classe == Classe::Fonction ||
        v.classe == Classe::Chaine)
        erreur("MATLAB:invalidSizeInput", "Size inputs must be numeric.");
}

// Une taille demandée à zeros, ones, rand... « (int)1e10 » est un
// comportement indéfini qui vaut INT_MIN sur x86, ramené ensuite à zéro :
// zeros(1e10) rendait un tableau vide sans rien dire, ones(2^31, 1) un
// 0×1, zeros(NaN) aussi. Une taille non représentable est refusée ; une
// taille négative vaut zéro, comme dans MATLAB.
static int tailleDemandee(double x) {
    if (std::isnan(x)) erreur("MATLAB:NonIntegerInput", "Size inputs must be integers.");
    if (x <= 0) return 0;
    if (x > 2147483647.0)
        erreur("MATLAB:array:SizeLimitExceeded",
               "Requested array exceeds the maximum possible variable size.");
    return (int)x;
}

// La mémoire physique de la machine, en octets ; zéro si on ne sait pas
// la lire.
static double memoirePhysique() {
#ifdef _WIN32
    MEMORYSTATUSEX etat;
    etat.dwLength = sizeof etat;
    if (GlobalMemoryStatusEx(&etat)) return (double)etat.ullTotalPhys;
    return 0;
#else
    long pages = sysconf(_SC_PHYS_PAGES), taille = sysconf(_SC_PAGESIZE);
    return pages > 0 && taille > 0 ? (double)pages * (double)taille : 0;
#endif
}

// Comme MATLAB (« maximum array size preference », la mémoire physique par
// défaut) : un tableau plus grand que la mémoire de la machine est refusé
// avant d'être alloué. Sous Linux, une telle demande pouvait être
// acceptée à crédit, puis la session tuée en le remplissant.
void exigerTailleRaisonnable(const Dims& d) {
    double elements = 1;
    for (int n : d) elements *= (double)n;
    double octets = elements * 8.0;
    static const double limite = memoirePhysique();
    if (limite > 0 && octets > limite) {
        std::string forme;
        for (std::size_t k = 0; k < d.size(); ++k)
            forme += (k ? "x" : "") + std::to_string(d[k]);
        erreur("MATLAB:array:SizeLimitExceeded",
               formater("Requested %s (%.1fGB) array exceeds maximum array size preference "
                        "(%.1fGB). This might cause MatLibre to become unresponsive.",
                        forme.c_str(), octets / 1073741824.0, limite / 1073741824.0));
    }
}

static Dims dimsDepuisArgumentsBruts(const std::vector<Valeur>& args, std::size_t debut,
                                     std::size_t fin);

Dims dimsDepuisArguments(const std::vector<Valeur>& args, std::size_t debut, std::size_t fin) {
    Dims d = dimsDepuisArgumentsBruts(args, debut, fin);
    exigerTailleRaisonnable(d);
    return d;
}

static Dims dimsDepuisArgumentsBruts(const std::vector<Valeur>& args, std::size_t debut,
                                     std::size_t fin) {
    Dims d;
    if (debut >= fin) return Dims{1, 1};
    for (std::size_t k = debut; k < fin; ++k) exigerTailleNumerique(args[k]);
    if (fin - debut == 1) {
        const Valeur& v = args[debut];
        if (v.nelem() == 1) {
            int n = tailleDemandee(v.scal());
            return Dims{n, n};
        }
        for (std::size_t k = 0; k < v.nelem() && k < v.re.size(); ++k)
            d.push_back(tailleDemandee(v.re[k]));
        if (d.size() < 2) d.push_back(d.empty() ? 0 : d[0]);
        rognerDimsFinales(d);
        return d;
    }
    for (std::size_t k = debut; k < fin; ++k) d.push_back(tailleDemandee(args[k].scal()));
    while (d.size() < 2) d.push_back(1);
    rognerDimsFinales(d);
    return d;
}

int dimensionParDefaut(const Valeur& v) {
    // MATLAB opère sur la première dimension non singleton.
    for (std::size_t k = 0; k < v.dims.size(); ++k)
        if (v.dims[k] != 1) return (int)k;
    return 0;
}

bool optionToutesDimensions(const std::vector<Valeur>& args) {
    for (std::size_t k = 1; k < args.size(); ++k) {
        const Valeur& a = args[k];
        if ((a.estTexte() || a.estChaine()) && a.versTexte() == "all") return true;
    }
    return false;
}

// « mean(x,'omitnan') » : MATLAB écarte alors les NaN au lieu de les
// laisser contaminer toute la réduction. L'option est retirée de la
// liste d'arguments, si bien que la suite — le contrôle d'arité, la
// dimension — n'a pas à la connaître.
bool optionOmettreNaN(std::vector<Valeur>& args) {
    bool omettre = false;
    for (std::size_t k = args.size(); k-- > 1;) {
        const Valeur& a = args[k];
        if (!(a.estTexte() || a.estChaine())) continue;
        std::string t = a.versTexte();
        for (char& c : t) c = (char)std::tolower((unsigned char)c);
        if (t == "omitnan" || t == "omitmissing") {
            omettre = true;
            args.erase(args.begin() + (std::ptrdiff_t)k);
        } else if (t == "includenan" || t == "includemissing") {
            args.erase(args.begin() + (std::ptrdiff_t)k);
        }
    }
    return omettre;
}

std::vector<double> sansNaN(const std::vector<double>& t) {
    std::vector<double> r;
    r.reserve(t.size());
    for (double x : t)
        if (!std::isnan(x)) r.push_back(x);
    return r;
}

Valeur arrondirEnSimple(Valeur v) {
    if (v.classe != Classe::Double || v.estCreux()) return v;
    for (auto* partie : {&v.re, &v.im})
        for (double& x : *partie) x = (double)(float)x;
    v.classe = Classe::Simple;
    return v;
}

Valeur aplatirColonne(const Valeur& v) {
    Valeur r = v;
    r.dims = {(int)v.nelem(), 1};
    return r;
}

Classe classeDepuisNom(const std::string& nom, bool* trouve) {
    if (trouve) *trouve = true;
    if (nom == "double") return Classe::Double;
    if (nom == "single") return Classe::Simple;
    if (nom == "logical") return Classe::Logique;
    if (nom == "char") return Classe::Caractere;
    if (nom == "string") return Classe::Chaine;
    if (nom == "cell") return Classe::Cellule;
    if (nom == "struct") return Classe::Structure;
    if (nom == "int8") return Classe::Int8;
    if (nom == "int16") return Classe::Int16;
    if (nom == "int32") return Classe::Int32;
    if (nom == "int64") return Classe::Int64;
    if (nom == "uint8") return Classe::UInt8;
    if (nom == "uint16") return Classe::UInt16;
    if (nom == "uint32") return Classe::UInt32;
    if (nom == "uint64") return Classe::UInt64;
    if (trouve) *trouve = false;
    return Classe::Double;
}

Valeur construirePlage(const Valeur& debut, const Valeur& pas, const Valeur& fin) {
    if (debut.estVide() || fin.estVide() || pas.estVide()) return Valeur::matrice(1, 0);
    // Un opérande entier : la plage est de sa classe, et exacte (int64).
    PlageEntiere entiere;
    if (plageEntiere(debut, pas, fin, entiere)) {
        if (entiere.nombre > 2147483647)
            erreur("MATLAB:array:SizeLimitExceeded",
                   "Requested array exceeds the maximum possible variable size.");
        std::vector<Int128> valeurs((std::size_t)entiere.nombre);
        for (std::size_t k = 0; k < valeurs.size(); ++k)
            valeurs[k] = entiere.debut + (Int128)k * entiere.pas;
        return valeurEntiers64(entiere.classe, Dims{1, (int)valeurs.size()}, valeurs);
    }
    double a = debut.scal(), s = pas.scal(), b = fin.scal();
    if (s == 0 || (s > 0 && a > b) || (s < 0 && a < b)) {
        Valeur v = Valeur::matrice(1, 0);
        return v;
    }
    double brut = (b - a) / s;
    // Une plage dont la longueur n'est pas représentable — « 1:Inf »,
    // « 1:1e18 » — est refusée avant d'allouer : la conversion en long long
    // d'un infini est un comportement indéfini, et les dimensions sont des
    // int. Une borne NaN rend une plage vide, comme avant, sans passer par
    // cette conversion.
    if (std::isnan(brut)) return Valeur::matrice(1, 0);
    if (brut + 1 > 2147483647.0)
        erreur("MATLAB:array:SizeLimitExceeded",
               "Requested array exceeds the maximum possible variable size.");
    long long n = (long long)std::floor(brut + 1e-10) + 1;
    if (n < 0) n = 0;
    std::vector<double> valeurs;
    valeurs.reserve((std::size_t)n);
    for (long long k = 0; k < n; ++k) valeurs.push_back(a + (double)k * s);
    if (!valeurs.empty() && s == std::floor(s) && a == std::floor(a)) {
        // Les plages entières restent exactes.
        for (long long k = 0; k < n; ++k) valeurs[(std::size_t)k] = a + (double)k * s;
    }
    // Une plage single est faite de singles : chaque valeur s'y arrondit.
    const bool simple = debut.classe == Classe::Simple || pas.classe == Classe::Simple ||
                        fin.classe == Classe::Simple;
    if (simple)
        for (auto& x : valeurs) x = (double)(float)x;
    Valeur r = Valeur::ligne(valeurs);
    if (debut.classe == Classe::Caractere && fin.classe == Classe::Caractere)
        r.classe = Classe::Caractere;
    else if (simple)
        r.classe = Classe::Simple;
    return r;
}

bool comparerCas(const Valeur& sujet, const Valeur& cas) {
    // un membre d'énumération : son nom, face à un membre ou à un texte ;
    // sa valeur, face à un nombre
    auto membre = [](const Valeur& v) {
        return v.classe == Classe::Objet && v.st &&
               v.st->champs.count(Interpreteur::champMembre) > 0 && v.nelem() == 1;
    };
    if (membre(sujet) || membre(cas)) {
        const Valeur& e = membre(sujet) ? sujet : cas;
        const Valeur& autre = membre(sujet) ? cas : sujet;
        const std::string nom = e.champ(Interpreteur::champMembre).versTexte();
        if (membre(autre))
            return autre.nomObjet == e.nomObjet &&
                   autre.champ(Interpreteur::champMembre).versTexte() == nom;
        if (autre.estTexte() || autre.estChaine()) return autre.versTexte() == nom;
        if (e.aChamp(Interpreteur::champValeurEnum) && autre.estNumerique() &&
            autre.nelem() == 1)
            return e.champ(Interpreteur::champValeurEnum).scal() == autre.scal();
        return false;
    }
    if ((sujet.estTexte() || sujet.estChaine()) && (cas.estTexte() || cas.estChaine()))
        return sujet.versTexte() == cas.versTexte();
    if (sujet.estTexte() || sujet.estChaine() || cas.estTexte() || cas.estChaine()) return false;
    if (sujet.estVide() || cas.estVide()) return sujet.estVide() && cas.estVide();
    if (aEntiers64(sujet) || aEntiers64(cas)) {
        // un int64 au-delà de 2^53 : la comparaison exacte
        if (!memeDims(sujet.dims, cas.dims) || !sujet.im.empty() || !cas.im.empty() ||
            sujet.re.empty() || cas.re.empty())
            return false;
        for (std::size_t k = 0; k < sujet.re.size(); ++k) {
            const OperandeEntier x = operandeEntier(sujet, k), y = operandeEntier(cas, k);
            if (!x.entier || !y.entier || x.n != y.n) return false;
        }
        return true;
    }
    if (cas.estScalaire() && sujet.estScalaire())
        return sujet.re[0] == cas.re[0] &&
               (sujet.im.empty() ? 0.0 : sujet.im[0]) == (cas.im.empty() ? 0.0 : cas.im[0]);
    if (!memeDims(sujet.dims, cas.dims)) return false;
    for (std::size_t k = 0; k < sujet.re.size(); ++k)
        if (sujet.re[k] != cas.re[k]) return false;
    return true;
}

std::string nomMethodeOperateur(const std::string& op) {
    if (op == "+") return "plus";
    if (op == "-") return "minus";
    if (op == "*") return "mtimes";
    if (op == ".*") return "times";
    if (op == "/") return "mrdivide";
    if (op == "./") return "rdivide";
    if (op == "\\") return "mldivide";
    if (op == ".\\") return "ldivide";
    if (op == "^") return "mpower";
    if (op == ".^") return "power";
    if (op == "==") return "eq";
    if (op == "~=") return "ne";
    if (op == "<") return "lt";
    if (op == "<=") return "le";
    if (op == ">") return "gt";
    if (op == ">=") return "ge";
    if (op == "&") return "and";
    if (op == "|") return "or";
    return "";
}

// Le rang d'un operateur : plus il est haut, plus il lie fort. L'ordre
// est celui de MATLAB, et c'est lui qui decide des parentheses.
static int rangOperateur(const std::string& op) {
    if (op == "||") return 1;
    if (op == "&&") return 2;
    if (op == "|") return 3;
    if (op == "&") return 4;
    if (op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "~=")
        return 5;
    if (op == ":") return 6;
    if (op == "+" || op == "-") return 7;
    if (op == "*" || op == "/" || op == "\\" || op == ".*" || op == "./" || op == ".\\")
        return 8;
    if (op == "^" || op == ".^") return 9;
    return 10;
}
static constexpr int RANG_POSTFIXE = 9;   // « ' » et « .' », le rang de « ^ »

// Le rang attendu de ce qu'une transposition porte. « a^b' » et « (a^b)' » sont
// la même expression : des deux, c'est la seconde qui s'écrit d'ordinaire.
static int rangTranspose(const Noeud& n) {
    return n.enfants[0]->type == TypeN::OpPostfixe ? RANG_POSTFIXE : RANG_POSTFIXE + 1;
}

std::string texteExpression(const NoeudPtr& n) { return texteExpression(n, 0); }

// Une longue chaîne (« a + b + c + … ») s'écrit en boucle, du premier opérande
// au dernier, comme elle s'évalue : chaque opérateur ajoute au texte sans le
// recopier. Un opérateur entouré de parenthèses les ouvre en tête : leur
// nombre se compte en descendant.
static std::string texteChaine(const NoeudPtr& n, int priorite) {
    std::vector<const Noeud*> maillons;
    const NoeudPtr& premier = descendreChaine(n, maillons);
    std::vector<bool> parentheses;
    int attendue = priorite;
    for (const Noeud* m : maillons) {
        const int rang =
            m->type == TypeN::OpBinaire ? rangOperateur(m->texte) : RANG_POSTFIXE;
        parentheses.push_back(rang < attendue);
        attendue = m->type == TypeN::OpBinaire ? rang : rangTranspose(*m);
    }
    std::string texte(
        (std::size_t)std::count(parentheses.begin(), parentheses.end(), true), '(');
    texte += texteExpression(premier, attendue);
    for (std::size_t k = maillons.size(); k-- > 0;) {
        const Noeud& m = *maillons[k];
        texte += m.texte;
        if (m.type == TypeN::OpBinaire)
            texte += texteExpression(m.enfants[1], rangOperateur(m.texte) + 1);
        if (parentheses[k]) texte += ')';
    }
    return texte;
}

// PRIORITE est celle du contexte : on n'entoure de parentheses que ce qui
// lierait moins fort que lui. Sans cela « @(y)y+1 » revenait de
// « func2str » sous la forme « @(y)(y+1) » — juste, mais illisible des
// que l'expression grandit, et different de ce que l'utilisateur a ecrit.
//
// Rien n'est espace, pas meme apres une virgule : c'est ce que rend
// MATLAB, dont la documentation donne « @(x)x.^2+1 ». Du code qui
// compare le texte d'une poignee a une chaine attendue en depend, et
// c'est le seul usage ou l'espacement se voie.
std::string texteExpression(const NoeudPtr& n, int priorite) {
    if (!n) return "";
    if (n->chaine > CHAINE_LONGUE) return texteChaine(n, priorite);
    switch (n->type) {
        case TypeN::Nombre: {
            if (n->constante) return n->texte;
            std::string s = nombreVersTexte(n->nombre, 15);
            return n->imaginaire ? s + "i" : s;
        }
        case TypeN::Litteral: return "'" + n->texte + "'";
        case TypeN::LitteralChaine: return "\"" + n->texte + "\"";
        case TypeN::Ident: return n->texte;
        case TypeN::FinIndice: return "end";
        case TypeN::DeuxPointsSeul: return ":";
        case TypeN::OpBinaire: {
            int rang = rangOperateur(n->texte);
            // Les operateurs sont associatifs a gauche : le membre droit
            // de meme rang a bien ete parenthese dans la source, et doit
            // le rester — « a - (b - c) » n'est pas « a - b - c ».
            std::string texte = texteExpression(n->enfants[0], rang) + n->texte +
                                texteExpression(n->enfants[1], rang + 1);
            return rang < priorite ? "(" + texte + ")" : texte;
        }
        case TypeN::OpUnaire: {
            // Un unaire lie plus fort qu'un produit, moins fort qu'une
            // puissance : « -a*b » vaut « (-a)*b », « -a^2 » vaut « -(a^2) ».
            std::string texte = n->texte + texteExpression(n->enfants[0], 9);
            return 8 < priorite ? "(" + texte + ")" : texte;
        }
        // « (a+b)' » n'est pas « a+b' », et « a^(b') » n'est pas « a^b' ».
        case TypeN::OpPostfixe: {
            const std::string texte =
                texteExpression(n->enfants[0], rangTranspose(*n)) + n->texte;
            return RANG_POSTFIXE < priorite ? "(" + texte + ")" : texte;
        }
        case TypeN::Plage: {
            // « (1:3)+1 » n'est pas « 1:3+1 »
            const int rang = rangOperateur(":");
            std::string s = texteExpression(n->enfants[0], rang + 1) + ":";
            if (n->enfants[1]) s += texteExpression(n->enfants[1], rang + 1) + ":";
            s += texteExpression(n->enfants[2], rang + 1);
            return rang < priorite ? "(" + s + ")" : s;
        }
        case TypeN::Matrice:
        case TypeN::Cellule: {
            std::string s = n->type == TypeN::Matrice ? "[" : "{";
            for (std::size_t i = 0; i < n->rangees.size(); ++i) {
                if (i) s += ";";
                for (std::size_t j = 0; j < n->rangees[i].size(); ++j) {
                    if (j) s += ",";
                    s += texteExpression(n->rangees[i][j]);
                }
            }
            return s + (n->type == TypeN::Matrice ? "]" : "}");
        }
        case TypeN::Acces: {
            std::string s = texteExpression(n->enfants[0]);
            for (const auto& a : n->acces) {
                if (a.genre == '.') {
                    s += "." + a.nom;
                } else if (a.genre == '?') {
                    s += ".(" + (a.args.empty() ? "" : texteExpression(a.args[0])) + ")";
                } else {
                    s += (a.genre == '(') ? "(" : "{";
                    for (std::size_t k = 0; k < a.args.size(); ++k) {
                        if (k) s += ",";
                        s += texteExpression(a.args[k]);
                    }
                    s += (a.genre == '(') ? ")" : "}";
                }
            }
            return s;
        }
        case TypeN::Anonyme: {
            std::string s = "@(";
            for (std::size_t k = 0; k < n->noms.size(); ++k) {
                if (k) s += ",";
                s += n->noms[k];
            }
            return s + ")" + texteExpression(n->enfants[0]);
        }
        case TypeN::PoigneeNom: return "@" + n->texte;
        default: return "";
    }
}

// Exécute le constructeur F sur l'objet OBJ déjà bâti : il le reçoit dans
// sa variable de sortie, comme le fait MATLAB — on y écrit « obj.champ =
// ... » sans avoir à le créer —, et le rend.
static Valeur executerConstructeur(Interpreteur& it, const std::shared_ptr<FonctionUtilisateur>& f,
                                   Valeur obj, std::vector<Valeur>& args,
                                   std::vector<std::string> nomsEntrees,
                                   const std::string& nomClasse) {
    const bool declarees = f->validation && f->validation->entreesDeclarees;
    if (!declarees && !f->variadiqueEntree() && args.size() > f->entrees.size())
        erreur("MATLAB:TooManyInputs",
               "Too many input arguments.");
    auto portee = std::make_shared<Portee>();
    portee->nomFonction = f->nom;
    portee->fonction = f;
    portee->importations = f->importations;
    // Le constructeur voit les noms des variables qu'on lui passe, comme
    // toute fonction : « table(y,x) » nomme ainsi ses colonnes.
    portee->nomsEntrees = std::move(nomsEntrees);
    std::size_t fixes = f->entrees.size();
    if (f->variadiqueEntree()) fixes -= 1;
    if (declarees) fixes = 0;
    for (std::size_t k = 0; k < fixes && k < args.size(); ++k)
        portee->variables[f->entrees[k]] = args[k];
    if (f->variadiqueEntree() && !declarees) {
        std::vector<Valeur> extra;
        for (std::size_t k = fixes; k < args.size(); ++k) extra.push_back(args[k]);
        portee->variables["varargin"] = Valeur::celluleLigne(extra);
    }
    std::string nomSortie = f->sorties.empty() ? std::string("obj") : f->sorties[0];
    portee->variables[nomSortie] = obj;
    portee->nargin = (int)args.size();
    portee->nargout = 1;
    GardePortee garde(it, std::move(portee));   // seule à la tenir
    // Le constructeur est un cadre d'execution comme un autre : sans cela,
    // ses instructions ecrasaient la ligne courante de l'appelant, et le
    // message d'erreur nommait la mauvaise.
    GardeCadre cadre(it, nomDansLaPile(*f), f->fichier);
    if (it.profil.actif) it.profil.compterFonction(f->fichier, f->unite);
    try {
        if (declarees) it.lierArguments(*f, args);
        it.executerBloc(f->corps);
    } catch (RetourFonction&) {
    } catch (ErreurMatlab& e) {
        e.traverser(it.cadres.back());
        throw;
    }
    const Valeur* resultat = it.trouverVariable(nomSortie);
    return resultat ? *resultat : obj;
}

// Sans constructeur propre, une classe passe ses arguments au constructeur
// de son premier parent, comme sous MATLAB : on n'a pas à écrire un
// constructeur qui ne ferait que les transmettre. Un parent sans
// constructeur les transmet à son tour, jusqu'au grand-parent ; les autres
// parents sont construits sans argument.
static Valeur constructeurImplicite(Interpreteur& it, const DefinitionClasse& def, Valeur obj,
                                    std::vector<Valeur>& args,
                                    const std::vector<std::string>& nomsEntrees) {
    // « If the class has no superclasses, the default constructor takes no
    // arguments » ; sinon, il passe ses arguments à son premier parent
    // déclaré. Sans parent, ou quand ce parent est handle, dynamicprops,
    // un mixin..., des arguments n'ont où aller : MATLAB les refuse.
    // « SansCtor(1, 2) » les perdait sans rien dire.
    if (!args.empty()) {
        bool natif = false;
        if (!def.parents.empty()) classeDepuisNom(def.parents[0], &natif);
        if (def.parents.empty() || (!natif && !it.classeDefinie(def.parents[0])))
            erreur("MATLAB:TooManyInputs", "Too many input arguments.");
    }
    for (std::size_t k = 0; k < def.parents.size(); ++k) {
        const std::string& nomParent = def.parents[k];
        if (!it.classeDefinie(nomParent)) continue;   // handle, value...
        std::vector<Valeur> aucun;
        obj = k == 0 ? heriterDeParent(it, obj, nomParent, args, nomsEntrees, &def)
                     : heriterDeParent(it, obj, nomParent, aucun, {}, &def);
    }
    return obj;
}

// Vrai si le corps d'un constructeur appelle « obj@Parent(...) » pour ce
// parent, que l'analyseur écrit matlibre_heriter(obj, 'Parent', ...).
static bool appelleParent(const NoeudPtr& racine, const std::string& parent) {
    // le premier enfant en boucle : une longue somme penche toute de ce côté
    for (const Noeud* n = racine.get(); n;
         n = n->enfants.empty() ? nullptr : n->enfants[0].get()) {
        if (n->type == TypeN::Acces && !n->enfants.empty() && n->enfants[0] &&
            n->enfants[0]->type == TypeN::Ident && n->enfants[0]->texte == "matlibre_heriter" &&
            !n->acces.empty() && n->acces[0].args.size() >= 2 && n->acces[0].args[1] &&
            n->acces[0].args[1]->texte == parent)
            return true;
        for (std::size_t k = 1; k < n->enfants.size(); ++k)
            if (appelleParent(n->enfants[k], parent)) return true;
        for (const auto& c : n->cibles)
            if (appelleParent(c, parent)) return true;
        for (const auto& rangee : n->rangees)
            for (const auto& e : rangee)
                if (appelleParent(e, parent)) return true;
        for (const auto& a : n->acces)
            for (const auto& e : a.args)
                if (appelleParent(e, parent)) return true;
    }
    return false;
}

// « If you do not explicitly call the superclass constructors from the
// subclass constructor, MATLAB implicitly calls these constructors with
// no arguments » (page Subclass Constructors) : avant le corps du
// constructeur F de DEF, chaque parent qu'il n'appelle pas est construit
// sans argument.
static bool appelleParentMemo(const FonctionUtilisateur& f, const std::string& parent) {
    // Le corps se parcourt une fois par parent, non à chaque objet.
    static std::mutex verrou;
    std::lock_guard<std::mutex> g(verrou);
    auto trouve = f.appelleParent.find(parent);
    if (trouve != f.appelleParent.end()) return trouve->second;
    const bool oui = appelleParent(f.corps, parent);
    f.appelleParent[parent] = oui;
    return oui;
}

static Valeur parentsImplicites(Interpreteur& it, const DefinitionClasse& def,
                                const FonctionUtilisateur& f, Valeur obj) {
    for (const auto& nomParent : def.parents) {
        if ((nomParent != "MException" && !it.classeDefinie(nomParent)) ||
            appelleParentMemo(f, nomParent))
            continue;
        std::vector<Valeur> aucun;
        obj = heriterDeParent(it, obj, nomParent, aucun, {}, &def);
    }
    return obj;
}

Valeur heriterDeParent(Interpreteur& it, Valeur obj, const std::string& nomParent,
                       std::vector<Valeur>& args, const std::vector<std::string>& nomsEntrees,
                       const DefinitionClasse* appelant) {
    auto parent = it.classeDefinie(nomParent);
    if (!parent && nomParent == "MException") {
        // La classe des exceptions n'a pas de fichier : son constructeur
        // formate le message, et l'objet en reçoit les propriétés.
        if (args.empty()) args = {Valeur::texte(""), Valeur::texte("")};
        const auto e = it.appeler("MException", args, 1);
        for (const auto& champ : e[0].st->ordre) obj.poserChamp(champ, e[0].champ(champ, 0));
        return obj;
    }
    if (!parent) return obj;   // handle, struct... : rien à construire
    const Classe classe = obj.classe;
    const std::string nomObjet = obj.nomObjet;
    const bool poignee = obj.poigneeObjet;
    auto ctor = parent->methodes.find(parent->nom);
    // Le constructeur du parent s'appelle depuis la classe dont le
    // constructeur fait « obj@Parent(...) » — ou, sans constructeur, depuis
    // celle qui le transmet : protégé, il lui est permis ; privé, non.
    if (ctor != parent->methodes.end() && !ctor->second->acces.publique())
        it.verifierAppel(*ctor->second,
                         appelant ? it.classeDefinie(appelant->nom) : it.classeDuCode());
    Valeur r = ctor == parent->methodes.end()
                   ? constructeurImplicite(it, *parent, obj, args, nomsEntrees)
                   : executerConstructeur(it, ctor->second,
                                          parentsImplicites(it, *parent, *ctor->second, obj),
                                          args, nomsEntrees, parent->nom);
    // Un constructeur de parent qui a remplacé l'objet (« obj = donnees »)
    // en verse les champs dans l'objet en cours, comme autrefois.
    if (r.st != obj.st && r.st && (r.classe == Classe::Structure || r.nomObjet != nomObjet)) {
        for (const auto& kv : r.st->champs)
            if (!kv.second.empty()) obj.poserChamp(kv.first, kv.second[0]);
        r = obj;
    }
    r.classe = classe;
    r.nomObjet = nomObjet;
    r.poigneeObjet = poignee;
    return r;
}

Valeur construireObjet(Interpreteur& it, const std::shared_ptr<DefinitionClasse>& def,
                       std::vector<Valeur>& args) {
    // « Jour(2) », « Couleur('Rouge') » : une énumération ne se construit
    // pas, elle convertit des valeurs ou des noms en ses membres
    // Le drapeau ne vaut que pour ce membre-ci : le corps du constructeur,
    // qui peut construire d'autres objets, ne doit pas en hériter.
    const bool membreEnumeration = it.enConstructionEnumeration;
    it.enConstructionEnumeration = false;
    struct Retablir {
        Interpreteur& moteur;
        bool valeur;
        ~Retablir() { moteur.enConstructionEnumeration = valeur; }
    } retablir{it, membreEnumeration};
    if (def->estEnumeration() && !membreEnumeration) {
        if (args.size() != 1)
            erreur("MATLAB:class:EnumerationConstructor",
                   "Enumeration '" + def->nom + "' converts a value or a name: " +
                       def->nom + "(2), " + def->nom + "('" + def->enumerations[0] + "').");
        return it.convertirEnEnumeration(def, args[0]);
    }
    it.verifierInstanciation(*def);
    // L'objet est d'abord bâti avec ses valeurs par défaut, puis le
    // constructeur — s'il y en a un — le reçoit déjà prêt.
    Valeur obj = Valeur::structureVide();
    obj.classe = Classe::Objet;
    obj.nomObjet = def->nom;
    // « classdef X < handle » : l'objet partage son etat avec ses copies.
    // Sans cela, « p.addParameter(...) » n'avait aucun effet visible,
    // puisque la methode travaillait sur une copie.
    obj.poigneeObjet = def->poignee;
    for (const auto& nom : def->ordreProprietes) {
        obj.poserChamp(nom, it.valeurInitiale(*def, nom));
    }
    std::vector<std::string> noms = it.prendreNomsArguments();
    auto ctor = def->methodes.find(def->nom);
    // Un constructeur restreint (un singleton, une fabrique) : seul le code
    // permis l'appelle.
    if (ctor != def->methodes.end() && !ctor->second->acces.publique() && !membreEnumeration)
        it.verifierAppel(*ctor->second, it.classeDuCode());
    // L'appel est permis : dès maintenant, l'objet a un destructeur.
    it.veillerDestruction(obj);
    try {
        obj = ctor == def->methodes.end()
                  ? constructeurImplicite(it, *def, obj, args, noms)
                  : executerConstructeur(it, ctor->second,
                                         parentsImplicites(it, *def, *ctor->second, obj), args,
                                         noms, def->nom);
    } catch (const ErreurMatlab&) {
        // « Errors that occur while constructing an object can result in a
        // call to delete before the object is fully created. »
        obj = Valeur();
        it.executerNettoyages();
        it.leverArretReporte();
        throw;
    }
    obj.classe = Classe::Objet;
    obj.nomObjet = def->nom;
    obj.poigneeObjet = def->poignee;
    return obj;
}

// ------------------------------------------------------------- réductions

// Une dimension negative indexait « d[(std::size_t)dimension] », donc un
// mot situe bien avant le tableau : le tas etait ecrase, et le programme
// tombait plus tard, ailleurs. Les deux parcours qui suivent sont le
// passage oblige de toutes les reductions : le controle y tient une fois
// pour toutes.
void exigerDimension(int dimension) {
    if (dimension < 0)
        erreur("MATLAB:getdimarg:dimensionMustBePositiveInteger",
               "Dimension argument must be a positive integer scalar within indexing "
               "range.");
}

void parcourirTranches(const Valeur& v, int dimension,
                       const std::function<void(std::vector<double>&, std::size_t)>& f) {
    exigerDimension(dimension);
    Dims d = v.dims;
    while ((int)d.size() <= dimension) d.push_back(1);
    std::size_t interne = 1;
    for (int k = 0; k < dimension; ++k) interne *= (std::size_t)d[(std::size_t)k];
    std::size_t taille = (std::size_t)d[(std::size_t)dimension];
    std::size_t total = v.nelem();
    std::size_t externe = (taille && interne) ? total / (interne * taille) : 0;
    std::vector<double> tranche(taille);
    for (std::size_t a = 0; a < externe; ++a) {
        for (std::size_t b = 0; b < interne; ++b) {
            std::size_t base = a * interne * taille + b;
            for (std::size_t i = 0; i < taille; ++i) tranche[i] = v.re[base + i * interne];
            f(tranche, a * interne + b);
        }
    }
}

Valeur reduire(const Valeur& v, int dimension, bool garderDim,
               const std::function<double(const std::vector<double>&)>& f) {
    exigerDimension(dimension);
    Dims d = v.dims;
    while ((int)d.size() <= dimension) d.push_back(1);
    Dims rd = d;
    rd[(std::size_t)dimension] = 1;
    Valeur r = Valeur::matriceDims(rd);
    if (!garderDim) r.normaliserDims();
    parcourirTranches(v, dimension, [&](std::vector<double>& tranche, std::size_t k) {
        if (k < r.re.size()) r.re[k] = f(tranche);
    });
    return r;
}

std::string fichierSurChemin(Interpreteur& it, const std::string& nom) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path p(nom);
    if (nom.empty() || p.has_parent_path()) return std::string();
    if (fs::is_regular_file(p, ec)) return fs::absolute(p, ec).string();
    for (const std::string& dossier : it.chemin()) {
        fs::path candidat = fs::path(dossier) / p;
        if (fs::is_regular_file(candidat, ec)) return candidat.string();
    }
    return std::string();
}

Valeur appliquerParElements(const std::vector<Valeur>& arguments, const char* nom,
                            const std::function<double(const double*)>& f) {
    std::vector<Valeur> valeurs;
    valeurs.reserve(arguments.size());
    for (const Valeur& a : arguments) {
        if (!(a.estNumerique() || a.classe == Classe::Logique))
            erreur(formater("MATLAB:%s:InputType", nom),
                   formater("Arguments of %s must be numeric.", nom));
        if (a.estComplexe())
            erreur(formater("MATLAB:%s:ComplexInput", nom),
                   formater("Arguments of %s must be real.", nom));
        valeurs.push_back(versDouble(a));
    }
    Dims dims{1, 1};
    bool tailleFixee = false;
    for (const Valeur& v : valeurs) {
        if (v.nelem() == 1) continue;
        if (!tailleFixee) {
            dims = v.dims;
            tailleFixee = true;
        } else if (v.dims != dims) {
            erreur(formater("stats:%s:InputSizeMismatch", nom),
                   "Non-scalar arguments must match in size.");
        }
    }
    Valeur r = Valeur::matriceDims(dims);
    std::vector<double> courants(valeurs.size());
    for (std::size_t k = 0; k < r.re.size(); ++k) {
        for (std::size_t i = 0; i < valeurs.size(); ++i)
            courants[i] = valeurs[i].nelem() == 1 ? valeurs[i].re[0] : valeurs[i].re[k];
        r.re[k] = f(courants.data());
    }
    return r;
}

// Quantile de la loi normale centrée réduite : l'algorithme AS 241 de
// Wichura (1988), juste à 1e-16 près sur tout ]0,1[, puis un pas de Newton
// sur la queue inférieure, calculée par erfc sans soustraction. Les
// queues sont traitées en p ou 1-p, jamais en 2p-1 : norminv(1e-20) vaut
// -9.2623, non -Inf.
double quantileNormal(double p) {
    if (std::isnan(p) || p < 0 || p > 1) return std::nan("");
    if (p == 0) return -INFINITY;
    if (p == 1) return INFINITY;
    if (p > 0.5) return -quantileNormal(1.0 - p);  // 1-p exact ici
    const double q = p - 0.5;
    double x;
    if (std::fabs(q) <= 0.425) {
        const double r = 0.180625 - q * q;
        x = q * (((((((2.5090809287301226727e3 * r + 3.3430575583588128105e4) * r +
                      6.7265770927008700853e4) * r + 4.5921953931549871457e4) * r +
                    1.3731693765509461125e4) * r + 1.9715909503065514427e3) * r +
                  1.3314166789178437745e2) * r + 3.3871328727963666080e0) /
            (((((((5.2264952788528545610e3 * r + 2.8729085735721942674e4) * r +
                  3.9307895800092710610e4) * r + 2.1213794301586595867e4) * r +
                5.3941960214247511077e3) * r + 6.8718700749205790830e2) * r +
              4.2313330701600911252e1) * r + 1.0);
    } else {
        double r = std::sqrt(-std::log(p));
        if (r <= 5.0) {
            r -= 1.6;
            x = (((((((7.74545014278341407640e-4 * r + 2.27238449892691845833e-2) * r +
                      2.41780725177450611770e-1) * r + 1.27045825245236838258e0) * r +
                    3.64784832476320460504e0) * r + 5.76949722146069140550e0) * r +
                  4.63033784615654529590e0) * r + 1.42343711074968357734e0) /
                (((((((1.05075007164441684324e-9 * r + 5.47593808499534494600e-4) * r +
                      1.51986665636164571966e-2) * r + 1.48103976427480074590e-1) * r +
                    6.89767334985100004550e-1) * r + 1.67638483018380384940e0) * r +
                  2.05319162663775882187e0) * r + 1.0);
        } else {
            r -= 5.0;
            x = (((((((2.01033439929228813265e-7 * r + 2.71155556874348757815e-5) * r +
                      1.24266094738807843860e-3) * r + 2.65321895265761230930e-2) * r +
                    2.96560571828504891230e-1) * r + 1.78482653991729133580e0) * r +
                  5.46378491116411436990e0) * r + 6.65790464350110377720e0) /
                (((((((2.04426310338993978564e-15 * r + 1.42151175831644588870e-7) * r +
                      1.84631831751005468180e-5) * r + 7.86869131145613259100e-4) * r +
                    1.48753612908506148525e-2) * r + 1.36929880922735805310e-1) * r +
                  5.99832206555887937690e-1) * r + 1.0);
        }
        x = -x;  // queue inférieure
    }
    // Un pas de Newton : Phi(x) = erfc(-x/sqrt2)/2 garde ses chiffres pour x < 0.
    const double densite = std::exp(-0.5 * x * x) / std::sqrt(2.0 * 3.14159265358979323846);
    if (densite > 0 && p > 1e-300) {
        const double phi = 0.5 * std::erfc(-x / std::sqrt(2.0));
        x -= (phi - p) / densite;
    }
    return x;
}

}  // namespace matlibre
