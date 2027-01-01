// test_noyau.cpp — tests unitaires du cœur, sans dépendance externe.
//
// Un test est une fonction qui lève une exception si quelque chose cloche.
// Le programme rend un code non nul dès qu'un test échoue, ce qui suffit à
// ctest.
#include <cctype>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifndef _WIN32
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>
#endif

#include "matlibre/Affichage.h"
#include "matlibre/AlgebreLineaire.h"
#include "matlibre/Analyseur.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Console.h"
#include "matlibre/EditionLigne.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Lexeur.h"
#include "matlibre/Operations.h"
#include "matlibre/Pile.h"
#include "matlibre/Toile.h"

using namespace matlibre;

namespace {

int echecs = 0;
int total = 0;

void verifier(bool condition, const std::string& description) {
    ++total;
    if (!condition) {
        ++echecs;
        std::cout << "  ECHEC : " << description << "\n";
    }
}

void verifierProche(double obtenu, double attendu, const std::string& description,
                    double tolerance = 1e-9) {
    ++total;
    if (!(std::fabs(obtenu - attendu) <= tolerance)) {
        ++echecs;
        std::cout << "  ECHEC : " << description << " (obtenu " << obtenu << ", attendu "
                  << attendu << ")\n";
    }
}

// Évalue une expression et rend la variable demandée.
Valeur executer(const std::string& code, const std::string& variable) {
    Interpreteur it;
    it.installerBibliotheque();
    std::ostringstream poubelle;
    it.definirSortie(&poubelle);
    it.executerTexte(code, "<test>");
    return it.lireVariable(variable);
}

std::string sortieDe(const std::string& code) {
    Interpreteur it;
    it.installerBibliotheque();
    std::ostringstream tampon;
    it.definirSortie(&tampon);
    it.executerTexte(code, "<test>");
    return tampon.str();
}

void testLexeur() {
    Lexeur l("x = 1 + 2; % commentaire\ny = 'abc';");
    auto jetons = l.analyser();
    verifier(jetons.size() > 8, "le lexeur produit des jetons");
    verifier(jetons[0].genre == Genre::Ident && jetons[0].texte == "x",
             "premier jeton : identificateur x");
    bool trouveLitteral = false;
    for (const auto& j : jetons)
        if (j.genre == Genre::Litteral && j.texte == "abc") trouveLitteral = true;
    verifier(trouveLitteral, "la chaine 'abc' est reconnue");

    // L'apostrophe transpose apres une valeur.
    Lexeur l2("A'");
    auto j2 = l2.analyser();
    verifier(j2[1].genre == Genre::Operateur && j2[1].texte == "'",
             "l'apostrophe apres un identificateur transpose");
}

void testAnalyseur() {
    NoeudPtr bloc = compilerBloc("if x > 1\n  y = 2;\nelse\n  y = 3;\nend", "<test>");
    verifier(bloc->enfants.size() == 1, "un seul noeud pour un if complet");
    verifier(bloc->enfants[0]->type == TypeN::Si, "le noeud est un « si »");
    verifier(bloc->enfants[0]->drapeau, "la branche « else » est signalee");

    UniteCompilee u = compiler("function y = f(x)\n y = x + 1;\nend", "<test>");
    verifier(u.fonctions.size() == 1, "une fonction est reconnue");
    verifier(u.fonctions[0]->nom == "f", "le nom de la fonction est lu");
    verifier(u.fonctions[0]->entrees.size() == 1, "un argument d'entree");
    verifier(u.fonctions[0]->sorties.size() == 1, "une sortie");

    // Les attributs de classdef sont lus (E3) : toutes les formes d'écriture.
    UniteCompilee c = compiler(
        "classdef (Abstract, ~Sealed) A < handle\n"
        "  properties (SetAccess = private) Lu\n end\n"
        "  properties (Access = {?B, ?pkg.C}) Amis\n end\n"
        "  properties (Hidden = true, GetAccess = protected) Cache\n end\n"
        "  properties (~Hidden, SetAccess = immutable) Fixe\n end\n"
        "  properties (Constant = true, Access = 'private') K = 3\n end\n"
        "  properties Libre\n end\n"
        "  methods (Access = protected, Sealed)\n"
        "    function m(obj)\n    end\n  end\n"
        "  methods (Abstract, Static)\n"
        "    [a, b] = s1(x, y)\n    r = s2(obj)\n    s3\n  end\n"
        "  methods (Test, TestTags = {'Unit'})\n"
        "    function t(tc)\n    end\n  end\n"
        "  events (ListenAccess = protected)\n    Change\n  end\n"
        "end\n",
        "<test>");
    verifier(c.classes.size() == 1, "une classe a attributs se lit");
    if (c.classes.size() == 1) {
        const DefinitionClasse& d = *c.classes[0];
        verifier(d.abstraite && !d.scellee, "attributs de classe (Abstract, ~Sealed)");
        const AttributsPropriete* lu = d.attributsDe("Lu");
        verifier(lu && lu->lecture.publique() && lu->ecriture.genre == Visibilite::Privee,
                 "SetAccess = private");
        const AttributsPropriete* amis = d.attributsDe("Amis");
        verifier(amis && amis->lecture.genre == Visibilite::Liste &&
                     amis->lecture.classes.size() == 2 && amis->lecture.classes[1] == "pkg.C",
                 "Access = {?B, ?pkg.C}");
        const AttributsPropriete* cache = d.attributsDe("Cache");
        verifier(cache && cache->cachee && cache->lecture.genre == Visibilite::Protegee &&
                     cache->ecriture.publique(),
                 "Hidden = true, GetAccess = protected");
        const AttributsPropriete* fixe = d.attributsDe("Fixe");
        verifier(fixe && !fixe->cachee && fixe->ecriture.genre == Visibilite::Immuable,
                 "~Hidden, SetAccess = immutable");
        const AttributsPropriete* k = d.attributsDe("K");
        verifier(k && k->constante && k->lecture.genre == Visibilite::Privee,
                 "Constant = true, Access = 'private'");
        verifier(d.attributsDe("Libre") == nullptr, "sans attribut, pas d'enregistrement");
        auto m = d.methodes.find("m");
        verifier(m != d.methodes.end() && m->second->acces.genre == Visibilite::Protegee &&
                     m->second->scellee,
                 "methods (Access = protected, Sealed)");
        verifier(d.methodesAbstraites.size() == 3 && !d.methodes.count("s1"),
                 "trois signatures abstraites, hors des methodes");
        auto s1 = d.methodesAbstraites.find("s1");
        verifier(s1 != d.methodesAbstraites.end() && s1->second->sorties.size() == 2 &&
                     s1->second->entrees.size() == 2 && !s1->second->corps,
                 "[a, b] = s1(x, y) : sorties et entrees lues, sans corps");
        verifier(d.estStatique("s3"), "methods (Abstract, Static)");
        auto t = d.methodes.find("t");
        verifier(t != d.methodes.end() && t->second->etiquettes.size() == 1 &&
                     t->second->etiquettes[0] == "Test",
                 "methods (Test, TestTags = {...}) : l'etiquette Test");
        verifier(d.evenements.size() == 1 && d.evenements[0] == "Change",
                 "events (ListenAccess = ...) : le seul evenement declare");
    }
    bool refuse = false;
    try {
        compiler("classdef A\n properties (Access = foo) x\n end\nend\n", "<test>");
    } catch (const ErreurMatlab&) {
        refuse = true;
    }
    verifier(refuse, "Access = foo est refuse");
}

void testArithmetique() {
    verifierProche(executer("a = 2 + 3 * 4;", "a").scal(), 14, "priorite du produit");
    verifierProche(executer("a = 2 ^ 3 ^ 2;", "a").scal(), 64, "puissance associative a gauche");
    verifierProche(executer("a = -2 ^ 2;", "a").scal(), -4, "unaire moins de priorite inferieure");
    verifierProche(executer("a = 2 ^ -1;", "a").scal(), 0.5, "exposant negatif");
    verifierProche(executer("a = mod(-1, 3);", "a").scal(), 2, "mod suit le signe du diviseur");
    verifierProche(executer("a = rem(-1, 3);", "a").scal(), -1, "rem suit le signe du dividende");
    verifier(executer("a = int8(200);", "a").scal() == 127, "saturation des entiers");
    verifier(executer("a = 1:5;", "a").nelem() == 5, "plage entiere");
    verifier(executer("a = [1 -2];", "a").nelem() == 2, "espace separateur dans les crochets");
    verifier(executer("a = [1 - 2];", "a").nelem() == 1, "espaces des deux cotes : soustraction");
}

void testIndexation() {
    verifierProche(executer("A = [1 2; 3 4]; a = A(2,1);", "a").scal(), 3, "indexation 2-D");
    verifierProche(executer("A = [1 2 3 4]; a = A(end);", "a").scal(), 4, "mot-cle end");
    verifierProche(executer("A = [1 2 3 4]; A(2) = []; a = numel(A);", "a").scal(), 3,
                   "suppression par indexation");
    verifierProche(executer("A = zeros(2); A(3,3) = 1; a = numel(A);", "a").scal(), 9,
                   "croissance automatique");
    verifierProche(executer("A = [1 2 3]; a = sum(A(A > 1));", "a").scal(), 5,
                   "indexation logique");
    verifierProche(executer("c = {1, 'deux'}; a = numel(c);", "a").scal(), 2, "cellule");
    verifier(executer("s.a.b = 3; a = s.a.b;", "a").scal() == 3, "champs imbriques");
}

void testFonctions() {
    verifierProche(executer("f = @(x) x^2; a = f(3);", "a").scal(), 9, "fonction anonyme");
    verifierProche(executer("k = 5; f = @(x) x + k; k = 0; a = f(1);", "a").scal(), 6,
                   "capture par valeur");
    verifierProche(executer("a = 0; for k = 1:4, a = a + k; end", "a").scal(), 10,
                   "boucle for");
    verifierProche(executer("a = 0; k = 0; while k < 3, k = k + 1; a = a + k; end", "a").scal(),
                   6, "boucle while");
    verifierProche(executer("a = 0; try, error('x:y','boum'); catch e, a = 1; end", "a").scal(),
                   1, "try / catch");
    verifier(executer("try, error('x:y','boum'); catch e, id = e.identifier; end", "id")
                 .versTexte() == "x:y",
             "identifiant d'erreur conserve");
    verifierProche(executer("s = 0; switch 2, case 1, s = 10; case 2, s = 20; end", "s").scal(),
                   20, "switch");
}

void testAlgebre() {
    Valeur A = executer("A = [4 1; 1 3];", "A");
    verifierProche(determinantMatrice(A).scal(), 11, "determinant");
    Valeur inverse = inverseMatrice(A);
    Valeur produit = produitMatrice(A, inverse);
    verifierProche(produit.re[0], 1, "A * inv(A) = I (coin superieur gauche)");
    verifierProche(produit.re[1], 0, "A * inv(A) = I (hors diagonale)", 1e-12);
    Valeur valeurs;
    valeursPropres(A, valeurs, nullptr);
    verifierProche(valeurs.re[0] + valeurs.re[1], 7, "trace = somme des valeurs propres");
    Valeur q, r;
    factorisationQR(A, q, r, false);
    Valeur reconstruit = produitMatrice(q, r);
    verifierProche(reconstruit.re[0], 4, "Q * R restitue A");
    verifierProche(normeMatrice(executer("v = [3 4];", "v"), Valeur::vide()).scal(), 5,
                   "norme euclidienne");
}

void testTexte() {
    verifier(executer("a = upper('abc');", "a").versTexte() == "ABC", "upper");
    verifier(executer("a = sprintf('%5.2f', pi);", "a").versTexte() == " 3.14", "sprintf");
    verifier(executer("a = sprintf('%d-%d ', [1 2 3 4]);", "a").versTexte() == "1-2 3-4 ",
             "sprintf recycle le format");
    verifier(executer("a = strrep('abcabc','b','X');", "a").versTexte() == "aXcaXc", "strrep");
    verifier(executer("a = strjoin({'a','b'}, '-');", "a").versTexte() == "a-b", "strjoin");
    verifier(executer("a = num2str(3.14159, 4);", "a").versTexte() == "3.142", "num2str");
    verifierProche(executer("a = str2double('2.5');", "a").scal(), 2.5, "str2double");
}

void testAffichage() {
    verifier(sortieDe("x = 5") == "x = 5\n\n", "affichage d'un scalaire");
    std::string sortie = sortieDe("disp([1 2])");
    verifier(sortie.find("1") != std::string::npos && sortie.find("2") != std::string::npos,
             "disp d'un vecteur");
    // les en-têtes et les formes de la fenêtre de commande de MATLAB
    const std::string x = "\xC3\x97";
    verifier(sortieDe("C = {1, 'deux'; [1 2 3], {2}}") ==
                 "C =\n\n  2" + x + "2 cell array\n\n    {[    1]}    {'deux'  }\n"
                 "    {[1 2 3]}    {1" + x + "1 cell}\n\n",
             "une cellule : nombres a droite dans leurs crochets, textes a gauche");
    verifier(sortieDe("D = {'Carrot'; 'Egg'}") ==
                 "D =\n\n  2" + x + "1 cell array\n\n    {'Carrot'}\n    {'Egg'   }\n\n",
             "les cases d'une colonne a la meme largeur");
    verifier(sortieDe("disp({1, 'a'})") == "    {[1]}    {'a'}\n", "disp d'une cellule, sans en-tete");
    verifier(sortieDe("E = cell(1, 0)") == "E =\n\n  1" + x + "0 empty cell array\n\n",
             "une cellule vide");
    verifier(sortieDe("s.a = 1; s.beta = 'x'; s") ==
                 "s =\n\n  struct with fields:\n\n       a: 1\n    beta: 'x'\n\n",
             "une structure : l'en-tete, les noms cales a droite");
    verifier(sortieDe("s.c = {'a', 'bb'}; s.t = struct('u', 1); s.w = zeros(3); disp(s)") ==
                 "    c: {'a'  'bb'}\n    t: [1" + x + "1 struct]\n    w: [3" + x +
                 "3 double]\n",
             "les champs resumes, et disp sans en-tete");
    verifier(sortieDe("q = struct()") == "q =\n\n  struct with no fields.\n\n",
             "une structure sans champ");
    verifier(sortieDe("t = struct('a', {1, 2})") ==
                 "t =\n\n  1" + x + "2 struct array with fields:\n\n    a\n\n",
             "un tableau de structures");
    verifier(sortieDe("u = uint8(7)") == "u =\n\n  uint8\n\n   7\n\n",
             "un entier dit sa classe");
    verifier(sortieDe("v = true") == "v =\n\n  logical\n\n   1\n\n",
             "un logique dit sa classe");
    verifier(sortieDe("disp(true)") == "   1\n", "disp d'un logique");
    verifier(sortieDe("a = int8([1 2 3])") ==
                 "a =\n\n  1" + x + "3 int8 row vector\n\n   1   2   3\n\n",
             "un vecteur d'entiers, serre");
    verifier(sortieDe("c = [true; false]") ==
                 "c =\n\n  2" + x + "1 logical array\n\n   1\n   0\n\n",
             "un tableau logique");
    verifier(sortieDe("d = ['abc'; 'def']") ==
                 "d =\n\n  2" + x + "3 char array\n\n    'abc'\n    'def'\n\n",
             "une matrice de caracteres");
    verifier(sortieDe("e = [\"a\" \"bb\"; \"ccc\" \"d\"]") ==
                 "e =\n\n  2" + x + "2 string array\n\n    \"a\"      \"bb\"\n"
                 "    \"ccc\"    \"d\"\n\n",
             "un tableau de chaines, en colonnes");
    verifier(sortieDe("z = zeros(0, 3)") == "z =\n\n  0" + x + "3 empty double matrix\n\n",
             "un tableau vide dit ses dimensions");
    verifier(sortieDe("w = []") == "w = []\n\n", "[] tient sur une ligne");
    verifier(sortieDe("M = containers.Map({'a', 'b'}, {1, 2})") ==
                 "M =\n\n  Map with properties:\n\n        Count: 2\n      KeyType: char\n"
                 "    ValueType: any\n\n",
             "une carte montre ses proprietes, pas son identifiant");
    sortie = sortieDe("x = ones(2, 2, 2)");
    verifier(sortie.rfind("x(:,:,1) =\n\n", 0) == 0 && sortie.find("x(:,:,2) =") != std::string::npos,
             "les pages d'un tableau a trois dimensions portent le nom de la variable");
    sortie = sortieDe("F = cell(1, 1, 2)");
    verifier(sortie.find("  1" + x + "1" + x + "2 cell array") != std::string::npos &&
                 sortie.find("F(:,:,2) =") != std::string::npos,
             "une cellule a trois dimensions, page par page");
    verifier(sortieDe("format compact\nC = {1, 'a'}") ==
                 "C =\n  1" + x + "2 cell array\n    {[1]}    {'a'}\n",
             "format compact : sans lignes blanches");
}

void testSignal() {
    Valeur y = executer("y = fft([1 2 3 4]);", "y");
    verifierProche(y.re[0], 10, "fft : composante continue");
    verifierProche(y.re[1], -2, "fft : partie reelle du premier harmonique");
    verifierProche(y.im[1], 2, "fft : partie imaginaire du premier harmonique");
    Valeur z = executer("z = real(ifft(fft([1 2 3 4 5])));", "z");
    verifierProche(z.re[4], 5, "ifft(fft(x)) = x pour une longueur impaire");
}

void testErreurs() {
    bool leve = false;
    try {
        executer("a = inconnue_xyz();", "a");
    } catch (const ErreurMatlab& e) {
        leve = e.identifiant == "MATLAB:UndefinedFunction";
    }
    verifier(leve, "fonction inconnue : identifiant MATLAB:UndefinedFunction");

    leve = false;
    try {
        executer("A = [1 2]; a = A(5);", "a");
    } catch (const ErreurMatlab& e) {
        leve = e.identifiant == "MATLAB:badsubscript";
    }
    verifier(leve, "indice hors bornes : identifiant MATLAB:badsubscript");

    leve = false;
    try {
        executer("a = [1 2] * [3 4];", "a");
    } catch (const ErreurMatlab& e) {
        leve = e.identifiant == "MATLAB:innerdim";
    }
    verifier(leve, "dimensions incompatibles : identifiant MATLAB:innerdim");
}

// « Did you mean: » : le nom connu le plus proche, et la commande
// corrigée que la console propose.
void testSuggestion() {
    Interpreteur it;
    it.installerBibliotheque();
    std::ostringstream poubelle;
    it.definirSortie(&poubelle);
    it.executerTexte("maVariable = 3;", "<test>");
    verifier(it.nomProche("plott") == "plot", "plott -> plot (une lettre de trop), non plot3");
    verifier(it.nomProche("lenght") == "length", "lenght -> length (transposition)");
    verifier(it.nomProche("dsip") == "disp", "dsip -> disp (transposition, nom court)");
    verifier(it.nomProche("mavariable") == "maVariable", "la casse seule : distance nulle");
    verifier(it.nomProche("maVariabel") == "maVariable", "une variable se propose aussi");
    verifier(it.nomProche("zzqqxxww").empty(), "rien d'assez proche : aucune proposition");
    verifier(it.nomProche("x").empty(), "un nom d'une lettre : aucune proposition");

    // La commande corrigée remplace le nom fautif, et lui seul : ni le
    // texte entre apostrophes, ni le champ qui porte le même nom.
    auto correction = [&](const std::string& commande) {
        try {
            it.executerTexte(commande, "<console>");
        } catch (const ErreurMatlab& e) {
            return it.correctionCommande(e, commande + "\n");
        }
        return std::string("(pas d'erreur)");
    };
    verifier(correction("dispp('dispp')") == "disp('dispp')",
             "le texte entre apostrophes est laissé");
    verifier(correction("s.plott = 1; y = plott(2);") == "s.plott = 1; y = plot(2);",
             "le champ homonyme est laissé");
    verifier(correction("y = maVariabel + 1;") == "y = maVariable + 1;",
             "une variable mal tapée est corrigée");
    verifier(correction("eval('dispp(1)')").empty(),
             "le nom fautif n'est pas dans la commande : rien à proposer");
    verifier(correction("y = [1 2] * [3 4];").empty(),
             "une erreur qui n'est pas un nom inconnu : rien à proposer");
    verifier(correction("qqzzxxw(1)").empty(), "aucun nom proche : rien à proposer");

    // Le message reste celui de MATLAB : la proposition n'y entre pas.
    try {
        it.executerTexte("plott(1)", "<console>");
    } catch (const ErreurMatlab& e) {
        verifier(e.message == "Unrecognized function or variable 'plott'.",
                 "le message d'erreur ne porte pas la proposition");
        verifier(e.nomInconnu == "plott", "l'erreur garde le nom inconnu");
    }
}

// L'édition de la ligne de commande, sans terminal : les octets que
// produisent les touches, puis ce que l'éditeur en fait.
std::vector<Evenement> decoder(const std::string& octets) {
    DecodeurTouches d;
    std::vector<Evenement> v;
    for (unsigned char c : octets) d.pousser(c, v);
    Evenement e;
    if (d.vider(e)) v.push_back(e);
    return v;
}

// Tape OCTETS dans un éditeur neuf et rend la ligne obtenue.
std::string taper(EditeurLigne& ed, const std::string& octets) {
    for (const Evenement& e : decoder(octets)) ed.traiter(e);
    return ed.ligne();
}

void testEditionLigne() {
    auto touches = [](const std::string& octets) {
        std::vector<Touche> t;
        for (const Evenement& e : decoder(octets)) t.push_back(e.touche);
        return t;
    };
    verifier(touches("\x1b[A\x1b[B\x1b[C\x1b[D") ==
                 std::vector<Touche>{Touche::Haut, Touche::Bas, Touche::Droite, Touche::Gauche},
             "les flèches en CSI");
    verifier(touches("\x1bOH\x1bOF\x1b[1~\x1b[4~\x1b[3~") ==
                 std::vector<Touche>{Touche::Debut, Touche::Fin, Touche::Debut, Touche::Fin,
                                     Touche::Supprimer},
             "Début, Fin et Suppr sous leurs diverses formes");
    verifier(touches("\x1b[1;5C\x1b[1;5D") ==
                 std::vector<Touche>{Touche::MotDroite, Touche::MotGauche},
             "Ctrl-flèche va par mot");
    verifier(touches("\x1b") == std::vector<Touche>{Touche::Echap},
             "un ESC sans suite est la touche Échap");
    verifier(touches("\x1by") == std::vector<Touche>{Touche::Echap, Touche::Texte},
             "Échap suivi aussitôt d'une lettre : la lettre n'est pas perdue");
    verifier(touches("a\r\nb\n") == std::vector<Touche>{Touche::Texte, Touche::Entree,
                                                         Touche::Ignoree, Touche::Texte,
                                                         Touche::Entree},
             "« \\r\\n » ne valide qu'une fois, « \\n » seul valide");
    const auto e = decoder("\xc3\xa9");
    verifier(e.size() == 1 && e[0].touche == Touche::Texte && e[0].texte == "\xc3\xa9",
             "un caractère UTF-8 de deux octets est une seule touche");
    verifier(touches("\x7f\x03\x04\t\r") ==
                 std::vector<Touche>{Touche::RetourArriere, Touche::Interrompre,
                                     Touche::FinFichier, Touche::Tabulation, Touche::Entree},
             "les touches de contrôle");

    EditeurLigne ed;
    ed.commencer(">> ");
    verifier(taper(ed, "x = 41\x7f" "2") == "x = 42", "retour arrière puis frappe");
    ed.commencer(">> ");
    // « été » : le curseur recule de deux caractères, non de deux octets.
    verifier(taper(ed, "'\xc3\xa9t\xc3\xa9'\x1b[D\x1b[D" "X") == "'\xc3\xa9tX\xc3\xa9'",
             "le curseur se déplace par caractère, accents compris");
    ed.commencer(">> ");
    verifier(taper(ed, "abc\x7f\x7f\x7f\x7f") == "", "retour arrière en début de ligne : rien");
    ed.commencer(">> ");
    verifier(taper(ed, "a = bb + ccc\x17") == "a = bb + ", "Ctrl-W coupe le mot précédent");
    ed.commencer(">> ");
    verifier(taper(ed, "abcdef\x1b[D\x1b[D\x0b") == "abcd", "Ctrl-K coupe jusqu'au bout");
    ed.commencer(">> ");
    verifier(taper(ed, "abcdef\x1b[D\x1b[D\x15") == "ef", "Ctrl-U coupe jusqu'au début");
    ed.commencer(">> ");
    verifier(taper(ed, "abc\x01X\x05Y") == "XabcY", "Ctrl-A et Ctrl-E");
    ed.commencer(">> ");
    verifier(taper(ed, "abc\x1b") == "", "Échap efface la ligne, comme dans MATLAB");
    ed.commencer(">> ", "plot(1:3)");
    verifier(ed.ligne() == "plot(1:3)" && ed.curseur() == 9,
             "une ligne qui commence pré-remplie, le curseur au bout");
    ed.commencer(">> ");
    verifier(ed.traiter(decoder("\x04")[0]) == EditeurLigne::Issue::Fin,
             "Ctrl-D sur une ligne vide : fin de la session");
    ed.commencer(">> ");
    verifier(ed.traiter(decoder("\x03")[0]) == EditeurLigne::Issue::Abandonner,
             "Ctrl-C abandonne la ligne");

    // L'historique, filtré par ce qu'on a tapé, comme dans MATLAB.
    ed.definirHistorique({"plot(1:3)", "x = 1", "plot(4:6)", "y = 2", "y = 2"});
    verifier(ed.historique().size() == 4, "deux lignes identiques de suite n'en font qu'une");
    ed.commencer(">> ");
    verifier(taper(ed, "\x1b[A") == "y = 2", "↑ sur une ligne vide : la dernière commande");
    verifier(taper(ed, "\x1b[A") == "plot(4:6)", "↑ encore : la précédente");
    ed.commencer(">> ");
    verifier(taper(ed, "pl\x1b[A") == "plot(4:6)", "« pl » puis ↑ : le dernier plot");
    verifier(taper(ed, "\x1b[A") == "plot(1:3)", "↑ encore : le plot d'avant, x = 1 sauté");
    verifier(taper(ed, "\x1b[A") == "plot(1:3)", "rien de plus ancien : la ligne reste");
    verifier(taper(ed, "\x1b[B\x1b[B") == "pl", "↓ jusqu'en bas : ce qu'on avait tapé revient");
    ed.ajouterHistorique("   ");
    verifier(ed.historique().size() == 4, "une ligne blanche n'entre pas dans l'historique");

    // La complétion : aussi loin que les choix s'accordent, puis les choix.
    ed.definirCompleteur([](const std::string& l, std::size_t c, std::size_t& debut) {
        debut = c;
        while (debut > 0 && std::isalpha((unsigned char)l[debut - 1])) --debut;
        const std::string mot = l.substr(debut, c - debut);
        std::vector<std::string> v;
        for (const char* n : {"cumsum", "cumprod", "cummax", "linspace"})
            if (std::string(n).compare(0, mot.size(), mot) == 0) v.push_back(n);
        return v;
    });
    ed.commencer(">> ");
    verifier(taper(ed, "y = lin\t") == "y = linspace", "un seul choix : complété");
    ed.commencer(">> ");
    verifier(taper(ed, "cu\t") == "cum", "plusieurs : leur préfixe commun");
    verifier(ed.prendreChoix().empty(), "le préfixe a avancé : rien à montrer encore");
    taper(ed, "\t");
    verifier(ed.prendreChoix().size() == 3, "Tab sans rien à ajouter : les trois choix");

    // Le rendu : une ligne plus large que le terminal défile autour du
    // curseur au lieu de déborder.
    ed.commencer(">> ");
    taper(ed, std::string(100, 'a') + "\x01" + "\x1b[C\x1b[C");
    const std::string r = ed.rendu(40);
    verifier(r.find(std::string(36, 'a')) != std::string::npos &&
                 r.find(std::string(37, 'a')) == std::string::npos,
             "ligne de 100 caractères sur 40 colonnes : 36 montrés");
    verifier(r.find("\x1b[5C") != std::string::npos, "le curseur au troisième caractère");
}

}  // namespace

// Le tramage des figures (ToileImage.cpp) : la couverture d'un pixel est
// l'aire exacte de la forme qui le recouvre. La somme des noirceurs d'une
// forme noire sur fond blanc vaut donc son aire, quelle que soit sa
// position au sous-pixel près.
double noirceur(const ImageRVB& im) {
    double n = 0;
    for (std::size_t k = 0; k < im.pixels.size(); k += 3) n += 1.0 - im.pixels[k] / 255.0;
    return n;
}

void testTramage() {
    auto image = [](const std::function<void(Toile&)>& dessin, double echelle = 1) {
        return tramer(20, 12, echelle, dessin);
    };
    // Un rectangle aux bords fractionnaires, par le polygone.
    ImageRVB im = image([](Toile& t) {
        t.polygone({1.25, 5.75, 5.75, 1.25}, {1.25, 1.25, 3.5, 3.5}, "#000000", 1.0, nullptr);
    });
    verifier(im.largeur == 20 && im.hauteur == 12, "tramage : taille de l'image");
    verifierProche(noirceur(im), 4.5 * 2.25, "tramage : aire d'un rectangle", 0.08);
    // Et à sa place : sur la ligne 2, entièrement dans le rectangle, les
    // pixels 1 et 5 sont couverts aux trois quarts, 2 à 4 en entier.
    {
        const int attendu[7] = {255, 64, 0, 0, 0, 64, 255};
        bool juste = true;
        for (int x = 0; x < 7; ++x)
            juste = juste && std::abs((int)im.pixels[(2 * 20 + (std::size_t)x) * 3] -
                                      attendu[x]) <= 1;
        verifier(juste, "tramage : position au pixel pres");
    }
    // Un triangle quelconque : l'aire de la formule du lacet.
    im = image([](Toile& t) {
        t.polygone({2.3, 17.1, 9.6}, {1.7, 4.2, 10.9}, "#000000", 1.0, nullptr);
    });
    const double aireTriangle =
        std::fabs((17.1 - 2.3) * (10.9 - 1.7) - (9.6 - 2.3) * (4.2 - 1.7)) / 2;
    verifierProche(noirceur(im), aireTriangle, "tramage : aire d'un triangle", 0.15);
    // A l'échelle 2, l'aire compte quatre fois plus de pixels.
    im = image([](Toile& t) {
        t.polygone({2.3, 17.1, 9.6}, {1.7, 4.2, 10.9}, "#000000", 1.0, nullptr);
    }, 2);
    verifierProche(noirceur(im), 4 * aireTriangle, "tramage : aire a l'echelle 2", 0.4);
    // Un trait de 2 pixels à bouts plats : 8 de long, 2 de large, même
    // posé de biais.
    im = image([](Toile& t) { t.ligne(1, 5.3, 9, 5.3, Trait{"#000000", 2, "-", ""}); });
    verifierProche(noirceur(im), 16, "tramage : trait horizontal", 0.1);
    im = image([](Toile& t) { t.ligne(3, 2, 9, 10, Trait{"#000000", 2, "-", ""}); });
    verifierProche(noirceur(im), 20, "tramage : trait de biais", 0.2);
    // Une ligne brisée : ses deux morceaux de 8 × 2 se recouvrent sur un
    // carré de 1 × 1 sans le noircir deux fois, et l'onglet comble le coin
    // extérieur (un autre carré de 1 × 1) : 16 + 16 − 1 + 1.
    im = image([](Toile& t) {
        t.polyligne({2, 10, 10}, {2, 2, 10}, Trait{"#000000", 2, "-", ""});
    });
    verifierProche(noirceur(im), 32, "tramage : coude en onglet", 0.1);
    // La découpe : seule la moitié gauche du carré reste.
    im = image([](Toile& t) {
        t.decouper(0, 0, 5, 12);
        t.polygone({2, 8, 8, 2}, {2, 2, 8, 8}, "#000000", 1.0, nullptr);
        t.finDecoupe();
    });
    verifierProche(noirceur(im), 3 * 6, "tramage : decoupe", 0.05);
    // Une forme qui déborde à gauche de la découpe couvre toujours ce qui
    // est à sa droite.
    im = image([](Toile& t) {
        t.decouper(4, 0, 12, 12);
        t.polygone({-30, 10.5, 10.5, -30}, {2, 2, 6, 6}, "#000000", 1.0, nullptr);
        t.finDecoupe();
    });
    verifierProche(noirceur(im), 6.5 * 4, "tramage : forme qui deborde a gauche", 0.05);
    // Un côté presque horizontal venu de très loin (−2e305) : sa pente,
    // dans la boîte, est infinie ; l'indice ne doit pas sortir du tableau
    // (écriture hors bornes trouvée par la revue de sécurité). Le
    // triangle ne couvre que des pixels de l'image.
    im = image([](Toile& t) {
        t.decouper(4, 0, 12, 12);
        t.polygone({5, -2e305, 6}, {1, 0.999, 6}, "#000000", 1.0, nullptr);
        t.finDecoupe();
    });
    verifier(std::isfinite(noirceur(im)) && noirceur(im) <= 12 * 12,
             "tramage : pente infinie dans la boite");
    // Un trait en tirets d'un milliard de pixels, dont 20 seulement sont
    // dans l'image : seuls les tirets visibles sont hachés (deux de 8 × 1,
    // le motif « -- » du SVG) ; il fallait la mémoire de tous avant.
    im = image([](Toile& t) { t.ligne(0, 6, 1e9, 6, Trait{"#000000", 1, "--", ""}); });
    verifierProche(noirceur(im), 16, "tramage : tirets hors du champ", 0.1);
    // Un cercle : l'aire du polygone qui l'approche.
    im = image([](Toile& t) { t.cercle(10, 6, 4, "#000000", nullptr); });
    verifierProche(noirceur(im), 3.14159265 * 16, "tramage : disque", 0.6);
    // L'opacité : un rectangle sans bord, posé sur la grille, à moitié.
    im = image([](Toile& t) { t.rectangle(2, 2, 4, 4, "#000000", 0.5, nullptr); });
    verifierProche(noirceur(im), 16 * 0.5, "tramage : opacite", 0.05);
    // Un texte se dessine, un caractère sans glyphe aussi (un rectangle).
    StyleTexte style;
    im = image([&](Toile& t) { t.texte(2, 10, morceauxTexte("A"), style); });
    verifier(noirceur(im) > 2, "tramage : un texte se dessine");
    im = image([&](Toile& t) { t.texte(2, 10, morceauxTexte("\xe4\xb8\xad", false), style); });
    verifier(noirceur(im) > 2, "tramage : un caractere sans glyphe se voit");
}

// La pile : sur une pile d'un mégaoctet, une récursion sans fin s'arrête
// avant la limite de 500 appels, par MATLAB:recursionLimit, avec un message
// qui dit que la pile du programme manque.
void testPile() {
    std::string erreurPile;
    FilPile petit([&]() {
        try {
            executer("f = @(g, n) g(g, n + 1); f(f, 0);", "f");
        } catch (const ErreurMatlab& e) {
            erreurPile = e.identifiant + " | " + e.message;
        }
    }, std::size_t(1) << 20);
    petit.joindre();
    verifier(erreurPile.rfind("MATLAB:recursionLimit | ", 0) == 0,
             "pile : une recursion sans fin leve MATLAB:recursionLimit");
    verifier(erreurPile.find("Out of program stack at recursion depth") != std::string::npos,
             "pile : le message dit que la pile du programme manque");
    // Un fil dont la pile demandée ne peut être réservée (1 To) part quand
    // même, sur une pile plus petite, au lieu de lever une exception qu'un
    // lanceur de travailleurs ne traiterait pas.
    // Ces essais, comme le programme, tournent sur la pile d'un interpréteur,
    // non sur celle que le système donne au fil principal.
    verifier(pileRestante() > taillePileInterpreteur - (std::size_t(4) << 20) &&
                 pileRestante() < taillePileInterpreteur + (std::size_t(1) << 20),
             "pile : le programme tourne sur 64 Mo");
    std::string relancee;
    try {
        executerSurGrandePile([]() { erreur("MatLibre:essai", "depuis l'autre fil"); });
    } catch (const ErreurMatlab& e) {
        relancee = e.identifiant;
    }
    verifier(relancee == "MatLibre:essai", "pile : une exception revient a l'appelant");
    bool parti = false;
    std::size_t restanteFil = 0;
    FilPile grand([&]() {
        parti = true;
        restanteFil = pileRestante();
    }, std::size_t(1) << 40);
    grand.joindre();
    verifier(parti, "pile : un fil a pile demesuree part sur une pile plus petite");
    verifier(restanteFil > (std::size_t(1) << 20) / 2, "pile : le fil a au moins 1 Mo");
    // Un fil de 4 Mo mesure environ 4 Mo : ni les 512 Ko d'un fil créé
    // sans taille sous macOS, ni les 8 Mo du fil principal. La tolérance
    // d'un mégaoctet couvre l'arrondi du système (pages, page de garde
    // comptée ou non : sous macOS la mesure dépasse un peu 4 Mo) et ce que
    // le fil a déjà utilisé.
    std::size_t restanteMoyen = 0;
    FilPile moyen([&]() { restanteMoyen = pileRestante(); }, std::size_t(4) << 20);
    moyen.joindre();
    verifier(restanteMoyen > (std::size_t(3) << 20) && restanteMoyen < (std::size_t(5) << 20),
             "pile : la pile demandee est celle qu'on mesure, a 1 Mo pres");
}

// Une toile qui ne peint rien et retient les axes posés : ce que fait la
// fenêtre de figure pour traduire la souris.
struct ToileCadres : Toile {
    std::vector<CadreAxe> cadres;
    double largeur(const std::vector<Morceau>& t, double taille, bool gras) const override {
        std::string s;
        for (const auto& m : t) s += m.texte;
        return largeurHelvetica(s, taille, gras);
    }
    void ligne(double, double, double, double, const Trait&) override {}
    void polyligne(const std::vector<double>&, const std::vector<double>&,
                   const Trait&) override {}
    void polygone(const std::vector<double>&, const std::vector<double>&, const std::string&,
                  double, const Trait*) override {}
    void rectangle(double, double, double, double, const std::string&, double,
                   const Trait*) override {}
    void cercle(double, double, double, const std::string&, const Trait*) override {}
    void texte(double, double, const std::vector<Morceau>&, const StyleTexte&) override {}
    void decouper(double, double, double, double) override {}
    void finDecoupe() override {}
    void cadreAxe(const CadreAxe& c) override { cadres.push_back(c); }
};

// E18 : un clic se ramène aux données (ginput) et vise le point d'une
// courbe (les bulles), dans un axe plan comme en perspective.
void testPointage() {
    Interpreteur it;
    it.installerBibliotheque();
    std::ostringstream poubelle;
    it.definirSortie(&poubelle);
    it.executerTexte("figure(1); plot(0:10, (0:10).^2); figure(2); surf(reshape(sin(1:81), 9, 9)); "
                     "view(-37.5, 30);",
                     "<test>");
    ToileCadres plan;
    dessinerFigure(*it.figures[1], plan, 640, 480);
    verifier(plan.cadres.size() == 1 && !plan.cadres[0].espace, "pointage : un axe plan");
    if (plan.cadres.size() == 1) {
        const CadreAxe& c = plan.cadres[0];
        double px = 0, py = 0, p[3];
        verifier(pixelDuPoint(c, 3, 9, 0, px, py), "pointage : le point a un pixel");
        pointDuPixel(c, px, py, p);
        verifierProche(p[0], 3, "pointage : aller-retour en x", 1e-9);
        verifierProche(p[1], 9, "pointage : aller-retour en y", 1e-9);
        // Hors de la boîte, le point se prolonge au-delà des bornes.
        pointDuPixel(c, c.gauche - 50, c.bas + 50, p);
        verifier(p[0] < c.xmin && p[1] < c.ymin, "pointage : hors de l'axe, prolonge");
        int serie = 0;
        std::size_t indice = 0;
        const auto& a = *it.figures[1]->axes[0];
        verifier(pointVise(a, c, px + 3, py - 2, serie, indice) && indice == 3,
                 "pointage : un clic pres du point 4 le vise");
        // Entre deux points, sur le trait : le sommet le plus proche.
        double ax = 0, ay = 0, bx = 0, by = 0;
        pixelDuPoint(c, 5, 25, 0, ax, ay);
        pixelDuPoint(c, 6, 36, 0, bx, by);
        verifier(pointVise(a, c, ax + 0.7 * (bx - ax), ay + 0.7 * (by - ay), serie, indice) &&
                     indice == 6,
                 "pointage : sur le trait, le sommet le plus proche");
        verifier(!pointVise(a, c, c.gauche + 5, c.haut + 5, serie, indice),
                 "pointage : loin de la courbe, rien");
    }
    ToileCadres espace;
    dessinerFigure(*it.figures[2], espace, 640, 480);
    verifier(espace.cadres.size() == 1 && espace.cadres[0].espace,
             "pointage : la perspective pose un seul cadre, projection comprise");
    if (espace.cadres.size() == 1) {
        const CadreAxe& c = espace.cadres[0];
        const auto& a = *it.figures[2]->axes[0];
        const Serie& s = a.series[0];
        // Le sommet du milieu de la grille : on le retrouve en le visant.
        const std::size_t k = 4 + 4 * 9;
        double px = 0, py = 0;
        verifier(pixelDuPoint(c, s.x[k], s.y[k], s.z[k], px, py),
                 "pointage : un point de l'espace a un pixel");
        int serie = 0;
        std::size_t indice = 0;
        verifier(pointVise(a, c, px, py, serie, indice) && indice == k,
                 "pointage : viser un sommet de la surface le rend");
        // Le point avant de la boîte est sur la ligne de visée : il se
        // projette au pixel cliqué, et touche une face de la boîte.
        double p[3], rx = 0, ry = 0;
        pointDuPixel(c, px, py, p);
        pixelDuPoint(c, p[0], p[1], p[2], rx, ry);
        verifierProche(rx, px, "pointage : le point avant se projette au clic (x)", 1e-6);
        verifierProche(ry, py, "pointage : le point avant se projette au clic (y)", 1e-6);
        bool surUneFace = false;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 2; ++j)
                if (std::fabs(p[i] - c.bornes[i][j]) < 1e-9 * (1 + std::fabs(p[i])))
                    surUneFace = true;
        verifier(surUneFace, "pointage : le point avant est sur une face de la boite");
    }
}

// Un port série sans matériel : un pseudo-terminal, dont ce test tient
// l'autre bout.
void testPortSerie() {
#ifndef _WIN32
    const int maitre = posix_openpt(O_RDWR | O_NOCTTY);
    if (maitre < 0 || grantpt(maitre) != 0 || unlockpt(maitre) != 0) {
        if (maitre >= 0) close(maitre);
        std::cout << "  pas de pseudo-terminal ici\n";
        return;
    }
    const std::string port = ptsname(maitre);
    Interpreteur it;
    std::ostringstream sortie;
    it.installerBibliotheque();
    it.definirSortie(&sortie);
    auto appeler = [&](const std::string& nom, const std::vector<Valeur>& args, int sorties = 1) {
        return it.appeler(nom, args, sorties);
    };
    {
        auto l = appeler("matlibre_serie_ouvrir",
                         {Valeur::texte(port), Valeur::scalaire(9600), Valeur::texte("none"),
                          Valeur::scalaire(8), Valeur::scalaire(1), Valeur::texte("none")}, 2);
        const Valeur numero = l[0];
        // Vers l'appareil, octets 10 et 13 compris : rien n'est traduit.
        const std::string envoi("a\n\r\0b", 5);
        Valeur octets = Valeur::ligne(std::vector<double>(envoi.size()));
        for (std::size_t k = 0; k < envoi.size(); ++k) octets.re[k] = (unsigned char)envoi[k];
        octets.classe = Classe::UInt8;
        auto n = appeler("matlibre_liaison_ecrire", {numero, octets, Valeur::scalaire(5)});
        verifier(n[0].scal() == 5, "port serie : cinq octets ecrits");
        std::string lus;
        char tampon[64];
        while (lus.size() < envoi.size()) {
            const auto r = read(maitre, tampon, sizeof tampon);
            if (r <= 0) break;
            lus.append(tampon, (std::size_t)r);
        }
        verifier(lus == envoi, "port serie : les octets arrivent tels quels");
        // Depuis l'appareil : une ligne, puis des octets.
        const std::string reponse = "3.300\r\nXYZ";
        verifier(write(maitre, reponse.data(), reponse.size()) == (long)reponse.size(),
                 "port serie : l'appareil repond");
        Valeur fin = Valeur::ligne({13, 10});
        fin.classe = Classe::UInt8;
        auto ligne = appeler("matlibre_liaison_ligne", {numero, fin, Valeur::scalaire(5)}, 2);
        verifier(ligne[1].vrai() && ligne[0].nelem() == 5 && ligne[0].re[0] == '3',
                 "port serie : une ligne sans sa fin");
        auto reste = appeler("matlibre_liaison_lire",
                             {numero, Valeur::scalaire(3), Valeur::scalaire(5),
                              Valeur::scalaire(1)});
        verifier(reste[0].nelem() == 3 && reste[0].re[2] == 'Z', "port serie : le reste");
        // Rien n'arrive : le délai rend la main.
        auto rien = appeler("matlibre_liaison_lire",
                            {numero, Valeur::scalaire(3), Valeur::scalaire(0.05),
                             Valeur::scalaire(1)});
        verifier(rien[0].nelem() == 0, "port serie : le delai");
        // Un second serialport sur le même port échoue, même pour
        // l'administrateur.
        bool refuse = false;
        try {
            appeler("matlibre_serie_ouvrir",
                    {Valeur::texte(port), Valeur::scalaire(9600), Valeur::texte("none"),
                     Valeur::scalaire(8), Valeur::scalaire(1), Valeur::texte("none")}, 2);
        } catch (const ErreurMatlab& e) {
            refuse = e.identifiant == "MATLAB:serialport:serialport:ConnectionFailed";
        }
        verifier(refuse, "port serie : le port n'est qu'a un");
        appeler("matlibre_serie_regler",
                {numero, Valeur::scalaire(115200), Valeur::texte("even"), Valeur::scalaire(7),
                 Valeur::scalaire(2), Valeur::texte("software")}, 0);
        // L'appareil débranché : la liaison le dit.
        close(maitre);
        auto etat = appeler("matlibre_liaison_etat", {numero}, 2);
        verifier(!etat[1].vrai(), "port serie : un appareil debranche");
    }
    bool refuse = false;
    try {
        appeler("matlibre_serie_ouvrir",
                {Valeur::texte("/dev/null"), Valeur::scalaire(9600), Valeur::texte("none"),
                 Valeur::scalaire(8), Valeur::scalaire(1), Valeur::texte("none")}, 2);
    } catch (const ErreurMatlab&) {
        refuse = true;
    }
    verifier(refuse, "port serie : un fichier qui n'est pas un port");
#endif
}

// Le drapeau d'interruption du fil part avec l'interpreteur qui l'a pose.
void testInterruption() {
    {
        Interpreteur it;
        it.armerInterruption();
        verifier(drapeauInterruption() != nullptr, "interruption : le drapeau est pose");
    }
    verifier(drapeauInterruption() == nullptr, "interruption : et part avec l'interpreteur");
    Interpreteur a;
    a.armerInterruption();
    { Interpreteur b; }
    verifier(drapeauInterruption() == &a.interruption,
             "interruption : un autre interpreteur n'y touche pas");
}

// Les dimensions, rangées sur place jusqu'à quatre : l'interface d'un
// std::vector<int>, des deux côtés de cette limite.
void testDimensions() {
    bool justes = true;
    for (std::size_t n = 0; n <= 9; ++n) {
        std::vector<int> temoin;
        Dims d;
        for (std::size_t k = 0; k < n; ++k) {
            temoin.push_back((int)k + 1);
            d.push_back((int)k + 1);
        }
        const Dims copie = d;
        Dims deplacee = std::move(d);
        d = Dims();
        justes = justes && std::vector<int>(copie) == temoin && copie == deplacee &&
                 d.empty() && copie.size() == n;
        d = copie;
        d.insert(d.begin() + (std::ptrdiff_t)(n / 2), 7);
        temoin.insert(temoin.begin() + (std::ptrdiff_t)(n / 2), 7);
        d.insert(d.end(), copie.begin(), copie.end());
        temoin.insert(temoin.end(), copie.begin(), copie.end());
        justes = justes && std::vector<int>(d) == temoin;
        d.erase(d.begin() + (std::ptrdiff_t)(n / 2));
        temoin.erase(temoin.begin() + (std::ptrdiff_t)(n / 2));
        d.resize(n + 3, 1);
        temoin.resize(n + 3, 1);
        justes = justes && std::vector<int>(d) == temoin && d.back() == temoin.back();
        d.assign(d.begin() + 1, d.end());   // une part d'elle-même
        temoin.erase(temoin.begin());
        justes = justes && std::vector<int>(d) == temoin && !(d < d) && d != copie;
        swap(d, deplacee);
        justes = justes && d == copie && std::vector<int>(deplacee) == temoin;
        const Dims& meme = d;
        d = meme;
        justes = justes && d == copie;
    }
    verifier(justes, "Dims se tient comme un std::vector<int>, de 0 à 9 dimensions");
}

// Les scalaires rendus servent aux suivants, fil par fil : une valeur née
// dans un fil et finie dans un autre, ou après la fin du sien, se libère.
void testReserve() {
    Valeur a = Valeur::scalaire(3.0);
    Valeur b = a;
    b.re[0] = 4.0;
    verifier(a.re[0] == 3.0 && b.re[0] == 4.0, "écrire dans la copie ne change pas l'original");
    Valeur::scalaire(9.0);
    Valeur c = Valeur::scalaire(5.0);
    Valeur d = Valeur::scalaire(6.0);
    verifier(c.re[0] == 5.0 && d.re[0] == 6.0 && !c.re.partage(),
             "deux scalaires pris à la réserve sont distincts");
    std::vector<Valeur> venues;
    std::thread naissance([&venues] {
        for (int k = 0; k < 200; ++k) venues.push_back(Valeur::scalaire(k));
        for (int k = 0; k < 200; ++k) Valeur::scalaire(-k);
    });
    naissance.join();
    double somme = 0;
    for (const auto& v : venues) somme += v.scal();
    std::thread fin([&venues] { venues.clear(); });
    fin.join();
    verifier(somme == 19900.0 && venues.empty(), "des scalaires passent d'un fil à l'autre");
    Valeur longue = Valeur::scalaire(1.0);
    longue.re.resize(1000, 2.0);
    longue.re.resize(1);
    longue = Valeur();
    verifier(Valeur::scalaire(8.0).re.capacity() == 1,
             "la réserve ne garde pas un tampon devenu grand");
}

// Une containers.Map qui se contient, ou un objet qui y revient, s'en va avec
// son interpréteur ; une carte ordinaire, avec sa dernière référence.
void testCartes() {
    std::vector<std::weak_ptr<CarteAssociative>> tables;
    {
        Interpreteur it;
        it.installerBibliotheque();
        std::ostringstream flux;
        it.definirSortie(&flux);
        it.executerTexte("soi = containers.Map; soi('soi') = soi;"
                         "a = containers.Map; b = containers.Map;"
                         "a('b') = {b}; b('a') = struct('a', a); seule = containers.Map;",
                         "<test>");
        for (const char* nom : {"soi", "a", "b", "seule"})
            tables.push_back(it.carteDe(it.lireVariable(nom)));
        it.executerTexte("clear seule", "<test>");
        verifier(tables[3].expired(), "une carte sans reference s'en va");
        // Assez de cartes mortes pour que la liste fasse son menage.
        it.executerTexte("for k = 1:500, m = containers.Map; end; assert(isvalid(soi))",
                         "<test>");
    }
    for (std::size_t k = 0; k < 3; ++k)
        verifier(tables[k].expired(), "une carte qui se contient s'en va avec l'interpreteur");
}

void lancerTests() {
    struct Cas {
        const char* nom;
        void (*fonction)();
    };
    const Cas cas[] = {
        {"lexeur", testLexeur},         {"analyseur", testAnalyseur},
        {"arithmetique", testArithmetique}, {"indexation", testIndexation},
        {"fonctions", testFonctions},   {"algebre", testAlgebre},
        {"texte", testTexte},           {"affichage", testAffichage},
        {"signal", testSignal},         {"erreurs", testErreurs},
        {"suggestion", testSuggestion}, {"edition de ligne", testEditionLigne},
        {"tramage", testTramage},       {"pile", testPile},
        {"pointage", testPointage},     {"port serie", testPortSerie},
        {"interruption", testInterruption}, {"dimensions", testDimensions},
        {"reserve", testReserve},       {"cartes", testCartes},
    };
    for (const auto& c : cas) {
        std::cout << "[" << c.nom << "]\n";
        try {
            c.fonction();
        } catch (const ErreurMatlab& e) {
            ++echecs;
            std::cout << "  EXCEPTION : " << e.message << "\n";
        } catch (const std::exception& e) {
            ++echecs;
            std::cout << "  EXCEPTION : " << e.what() << "\n";
        }
    }
    std::cout << "\n" << (total - echecs) << " / " << total << " verifications passees\n";
}

// Les interpréteurs de ces essais tournent, comme celui du programme, sur un
// fil à grande pile.
int main() {
    matlibre::ConsoleUtf8 console;
    matlibre::executerSurGrandePile(lancerTests);
    return echecs == 0 ? 0 : 1;
}
