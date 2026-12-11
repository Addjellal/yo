// Tests.cpp — assertions et exécution des suites de tests.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <set>
#include <sstream>

#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"


namespace matlibre {

std::string formatMatlab(const std::string& format, const std::vector<Valeur>& args,
                         std::size_t debut);

namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

// Écart maximal entre deux tableaux, en valeur absolue.
double ecartMaximal(const Valeur& a, const Valeur& b) {
    if (a.nelem() != b.nelem()) return INFINITY;
    double m = 0;
    for (std::size_t k = 0; k < a.nelem(); ++k) {
        double x = a.re.empty() ? 0 : a.re[k];
        double y = b.re.empty() ? 0 : b.re[k];
        if (std::isnan(x) && std::isnan(y)) continue;
        m = std::max(m, std::fabs(x - y));
        double xi = a.im.empty() ? 0 : a.im[k];
        double yi = b.im.empty() ? 0 : b.im[k];
        m = std::max(m, std::fabs(xi - yi));
    }
    return m;
}

bool memesTextes(const Valeur& a, const Valeur& b) {
    return (a.estTexte() || a.estChaine()) && (b.estTexte() || b.estChaine()) &&
           a.versTexte() == b.versTexte();
}

FONCTION(fnAssert) {
    INUTILISE
    exigerArguments(args, 1, 0, "assert");
    // Forme MATLAB : assert(condition, message, ...)
    if (args.size() == 1 || (args.size() >= 2 && (args[1].estTexte() || args[1].estChaine()) &&
                             !(args[0].estTexte() || args[0].estChaine()))) {
        if (args[0].vrai()) return {};
        std::string message = args.size() > 1 ? formatMatlab(args[1].versTexte(), args, 2)
                                              : "Assertion failed.";
        erreur("MATLAB:assertion:failed", message);
    }
    // Forme Octave : assert(observe, attendu [, tolerance])
    const Valeur& observe = args[0];
    const Valeur& attendu = args[1];
    double tolerance = args.size() > 2 ? args[2].scal() : 0.0;
    if (memesTextes(observe, attendu)) return {};
    if (observe.classe == Classe::Cellule || observe.estStructure()) {
        std::vector<Valeur> a = {observe, attendu};
        auto egal = it.appeler("isequal", a, 1);
        if (!egal.empty() && egal[0].vrai()) return {};
        erreur("MATLAB:assertion:failed", "Assertion failed: values differ.");
    }
    if (!memeDims(observe.dims, attendu.dims) && observe.nelem() != attendu.nelem())
        erreur("MATLAB:assertion:failed",
               formater("Assertion failed: sizes differ (%s vs %s).",
                        texteDims(observe.dims).c_str(), texteDims(attendu.dims).c_str()));
    double ecart = ecartMaximal(observe, attendu);
    double limite = std::fabs(tolerance);
    if (tolerance < 0) {
        double echelle = 0;
        for (std::size_t k = 0; k < attendu.nelem(); ++k)
            echelle = std::max(echelle, std::fabs(attendu.re[k]));
        limite = std::fabs(tolerance) * std::max(echelle, 1e-300);
    }
    if (ecart <= limite) return {};
    erreur("MATLAB:assertion:failed",
           formater("Assertion failed: maximum difference %g exceeds tolerance %g.", ecart,
                    limite));
}

FONCTION(fnAssertEqual) {
    INUTILISE
    exigerArguments(args, 2, 3, "assertEqual");
    std::vector<Valeur> a = {args[0], args[1]};
    auto egal = it.appeler("isequal", a, 1);
    if (!egal.empty() && egal[0].vrai()) return {};
    erreur("MATLAB:assertion:failed",
           args.size() > 2 ? args[2].versTexte() : "assertEqual failed: values are not equal.");
}

FONCTION(fnAssertPresque) {
    INUTILISE
    exigerArguments(args, 2, 3, "assertAlmostEqual");
    double tolerance = args.size() > 2 ? args[2].scal() : 1e-10;
    double ecart = ecartMaximal(args[0], args[1]);
    if (ecart <= tolerance) return {};
    erreur("MATLAB:assertion:failed",
           formater("assertAlmostEqual failed: difference %g exceeds %g.", ecart, tolerance));
}

FONCTION(fnAssertErreur) {
    INUTILISE
    exigerArguments(args, 1, 2, "assertError");
    std::string identifiantAttendu = args.size() > 1 ? args[1].versTexte() : "";
    std::vector<Valeur> aucun;
    try {
        it.appelerValeur(args[0], aucun, 0);
    } catch (const ErreurMatlab& e) {
        if (identifiantAttendu.empty() || e.identifiant == identifiantAttendu) return {};
        erreur("MATLAB:assertion:failed",
               "assertError: expected identifier '" + identifiantAttendu + "', got '" +
                   e.identifiant + "'.");
    }
    erreur("MATLAB:assertion:failed", "assertError: no error was raised.");
}

FONCTION(fnFail) {
    INUTILISE
    erreur("MATLAB:assertion:failed",
           args.empty() ? "Test failed." : args[0].versTexte());
}

// matlibre_texteValeur(v) : la valeur telle que la montre un diagnostic
// de matlab.unittest, « Actual Value: » — son affichage en format long,
// sans la ligne « x = » ni les lignes vides qui l'entourent.
FONCTION(fnTexteValeur) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_texteValeur");
    const Valeur& v = args[0];
    // On capture l'affichage complet, qui dit la classe d'un entier, d'un
    // logique, d'une cellule, d'une structure, et laisse un objet
    // s'afficher par sa classe (disp, display) ; puis on ôte « x = ».
    std::ostringstream tampon;
    {
        std::ostream* precedente = &it.sortie();
        const Format format = it.format;
        const bool compact = it.formatCompact;
        it.definirSortie(&tampon);
        it.format = Format::Long;
        it.formatCompact = false;
        struct Restaurer {
            Interpreteur& moteur;
            std::ostream* sortie;
            Format format;
            bool compact;
            ~Restaurer() {
                moteur.definirSortie(sortie);
                moteur.format = format;
                moteur.formatCompact = compact;
            }
        } restaurer{it, precedente, format, compact};
        afficherResultat(it, "x", v);
    }
    std::string texte = tampon.str();
    if (texte.rfind("x = ", 0) == 0) {
        // Une valeur courte tient sur la ligne « x = 5 » : un diagnostic la
        // montre sous la forme d'un tableau, « 5 » aligné à droite.
        texte = rendreValeur(v, (int)Format::Long, false);
        // [] et {} n'y ont pas de corps : MATLAB écrit « [] » et « 0×0
        // empty cell array ».
        if (texte.find_first_not_of(" \n") == std::string::npos)
            texte = v.classe == Classe::Cellule ? "  0×0 empty cell array" : "     []";
    } else if (texte.rfind("x =", 0) == 0) {
        texte = texte.substr(texte.find('\n') + 1);
    }
    // Un tableau à plus de deux dimensions : « (:,:,1) = », comme disp,
    // sans le nom.
    for (std::size_t p = 0; (p = texte.find("x(:,", p)) != std::string::npos;) {
        if (p == 0 || texte[p - 1] == '\n') texte.erase(p, 1);
        else ++p;
    }
    // Les lignes vides du début et de la fin tombent.
    while (!texte.empty() && texte.front() == '\n') texte.erase(0, 1);
    while (!texte.empty() && (texte.back() == '\n' || texte.back() == ' ')) texte.pop_back();
    return {Valeur::texte(texte)};
}

// matlibre_methodesTest(nom) : ce que matlab.unittest lit d'une classe de
// test — ses méthodes Test, TestMethodSetup... dans l'ordre où les fichiers
// les déclarent, celles des superclasses d'abord, et leurs TestTags. Rend
// [] quand NOM n'est pas une classe.
FONCTION(fnMethodesTest) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_methodesTest");
    const std::string nom = args[0].versTexte();
    auto def = it.classeDefinie(nom);
    if (!def) return {Valeur::vide()};
    static const char* const genres[] = {"Test", "TestMethodSetup", "TestMethodTeardown",
                                         "TestClassSetup", "TestClassTeardown"};
    std::vector<std::string> listes[5];
    std::vector<std::vector<std::string>> marquesTests;
    std::vector<std::string> marquesClasse;
    std::set<std::string> vues, classesVues;
    // Les ancêtres d'abord : leurs mises en place passent avant celles
    // des sous-classes.
    std::function<void(const std::shared_ptr<DefinitionClasse>&)> parcourir =
        [&](const std::shared_ptr<DefinitionClasse>& c) {
            if (!c || !classesVues.insert(c->nom).second) return;
            for (const auto& p : c->parents) parcourir(it.classeDefinie(p));
            for (const auto& m : c->marques)
                if (std::find(marquesClasse.begin(), marquesClasse.end(), m) ==
                    marquesClasse.end())
                    marquesClasse.push_back(m);
            for (const auto& nomMethode : c->ordreMethodes) {
                auto f = c->methodes.find(nomMethode);
                if (f == c->methodes.end() || !f->second) continue;
                const auto& etiquettes = f->second->etiquettes;
                for (int g = 0; g < 5; ++g) {
                    if (std::find(etiquettes.begin(), etiquettes.end(), genres[g]) ==
                        etiquettes.end())
                        continue;
                    if (!vues.insert(std::string(genres[g]) + "/" + nomMethode).second) continue;
                    listes[g].push_back(nomMethode);
                    if (g == 0) marquesTests.push_back(f->second->marques);
                }
            }
        };
    parcourir(def);
    auto enCellule = [](const std::vector<std::string>& v) {
        Valeur c = Valeur::celluleDims({1, (int)v.size()});
        for (std::size_t k = 0; k < v.size(); ++k) c.cellules[k] = Valeur::texte(v[k]);
        return c;
    };
    Valeur r = Valeur::structureVide();
    r.poserChamp("Name", Valeur::texte(def->nom));
    const bool testCase = def->nom == "matlab.unittest.TestCase" ||
                          std::find(def->ancetres.begin(), def->ancetres.end(),
                                    "matlab.unittest.TestCase") != def->ancetres.end();
    r.poserChamp("EstTestCase", Valeur::booleen(testCase));
    r.poserChamp("Abstraite", Valeur::booleen(def->abstraite || def->definitAbstraits ||
                                              !def->aImplementer.empty()));
    r.poserChamp("Fichier", Valeur::texte(def->fichier));
    for (int g = 0; g < 5; ++g) r.poserChamp(genres[g], enCellule(listes[g]));
    // Les étiquettes d'un test : celles de sa classe, puis les siennes.
    Valeur marques = Valeur::celluleDims({1, (int)marquesTests.size()});
    for (std::size_t k = 0; k < marquesTests.size(); ++k) {
        std::vector<std::string> toutes = marquesClasse;
        for (const auto& m : marquesTests[k])
            if (std::find(toutes.begin(), toutes.end(), m) == toutes.end()) toutes.push_back(m);
        marques.cellules[k] = enCellule(toutes);
    }
    r.poserChamp("Tags", marques);
    return {r};
}

// matlibre_lancerScript(fichier) : exécute un script de test dans son
// propre espace de travail, sous son nom : mfilename le nomme, et une
// erreur se rapporte à lui (« Error using testX (line 3) »).
FONCTION(fnLancerScript) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_lancerScript");
    const std::string chemin = args[0].versTexte();
    auto enveloppe = std::make_shared<FonctionUtilisateur>();
    enveloppe->nom = std::filesystem::path(chemin).stem().string();
    enveloppe->fichier = chemin;
    enveloppe->script = true;
    auto portee = std::make_shared<Portee>();
    portee->nomFonction = enveloppe->nom;
    portee->fonction = enveloppe;
    GardePortee garde(it, portee);
    it.executerFichier(chemin);
    return {};
}

// matlibre_lieuMethode(classe, nom) : où vit la fonction NOM vue depuis la
// classe de test CLASSE — {fichier, nom affiché}. Une méthode de la classe
// ou d'une superclasse se nomme « Classe.methode » et vit dans le fichier
// de la classe qui la définit ; une fonction locale du fichier de la
// classe, « Fichier>fonction ». Sinon, {'', NOM}.
FONCTION(fnLieuMethode) {
    INUTILISE
    exigerArguments(args, 2, 2, "matlibre_lieuMethode");
    const std::string nom = args[1].versTexte();
    auto rendre = [](const std::string& fichier, const std::string& affiche) {
        return std::vector<Valeur>{Valeur::celluleLigne({Valeur::texte(fichier),
                                                         Valeur::texte(affiche)})};
    };
    auto def = it.classeDefinie(args[0].versTexte());
    std::set<std::string> vues;
    std::function<std::shared_ptr<DefinitionClasse>(const std::shared_ptr<DefinitionClasse>&)>
        chercher = [&](const std::shared_ptr<DefinitionClasse>& c)
        -> std::shared_ptr<DefinitionClasse> {
        if (!c || !vues.insert(c->nom).second) return nullptr;
        auto m = c->methodes.find(nom);
        if (m != c->methodes.end() && m->second && m->second->classeProprietaire == c->nom)
            return c;
        for (const auto& p : c->parents)
            if (auto trouve = chercher(it.classeDefinie(p))) return trouve;
        return nullptr;
    };
    if (auto c = chercher(def)) return rendre(c->fichier, c->nom + "." + nom);
    if (def)
        for (const auto& kv : def->methodes)
            if (kv.second && kv.second->voisines.count(nom))
                return rendre(def->fichier,
                              std::filesystem::path(def->fichier).stem().string() + ">" + nom);
    return rendre("", nom);
}

// matlibre_copierObjet(h) : une copie superficielle d'un objet poignée —
// un nouvel objet dont les propriétés valent celles de H. Le lanceur de
// matlab.unittest en donne une à chaque test, faite de l'instance de la
// classe après TestClassSetup.
FONCTION(fnCopierObjet) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_copierObjet");
    const Valeur& v = args[0];
    if (v.classe != Classe::Objet || !v.st || v.nelem() != 1)
        erreur("MatLibre:matlibre_copierObjet:objet", "Expected a scalar object.");
    Valeur copie = v;
    copie.st = std::make_shared<ChampsStructure>(*v.st);
    return {copie};
}

}  // namespace

void enregistrerTests(Interpreteur& it) {
    it.enregistrer("assert", fnAssert, "tests",
                   "assert  Verifie une condition, ou compare deux valeurs a une "
                   "tolerance pres.");
    it.enregistrer("assertEqual", fnAssertEqual, "tests", "assertEqual  Egalite exacte.");
    it.enregistrer("assertAlmostEqual", fnAssertPresque, "tests",
                   "assertAlmostEqual  Egalite a une tolerance pres.");
    it.enregistrer("assertElementsAlmostEqual", fnAssertPresque, "tests",
                   "assertElementsAlmostEqual  Egalite element par element.");
    it.enregistrer("assertError", fnAssertErreur, "tests",
                   "assertError  Verifie qu'une fonction leve une erreur.");
    it.enregistrer("fail", fnFail, "tests", "fail  Fait echouer un test.");
    it.enregistrer("matlibre_texteValeur", fnTexteValeur, "tests",
                   "matlibre_texteValeur  Texte d'une valeur dans un diagnostic de test.");
    it.enregistrer("matlibre_methodesTest", fnMethodesTest, "tests",
                   "matlibre_methodesTest  Methodes de test d'une classe.");
    it.enregistrer("matlibre_lancerScript", fnLancerScript, "tests",
                   "matlibre_lancerScript  Execute un script de test sous son nom.");
    it.enregistrer("matlibre_lieuMethode", fnLieuMethode, "tests",
                   "matlibre_lieuMethode  Fichier et nom d'une methode, vue d'une classe.");
    it.enregistrer("matlibre_copierObjet", fnCopierObjet, "tests",
                   "matlibre_copierObjet  Copie superficielle d'un objet poignee.");
}

}  // namespace matlibre
