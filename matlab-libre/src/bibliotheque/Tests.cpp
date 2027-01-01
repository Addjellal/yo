// Tests.cpp — assertions et exécution des suites de tests.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include <sstream>

#include "matlibre/Affichage.h"
#include "matlibre/Analyseur.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/TexteNombres.h"


namespace matlibre {

bool ressembleIdentifiant(const std::string& s);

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
    // Forme MATLAB : assert(condition, message, ...), et assert(condition,
    // identifiant, message, ...). La page ne dit pas comment l'identifiant se
    // reconnaît : à sa forme, comme pour « error ».
    if (args.size() == 1 || (args.size() >= 2 && (args[1].estTexte() || args[1].estChaine()) &&
                             !(args[0].estTexte() || args[0].estChaine()))) {
        if (args[0].vrai()) return {};
        if (args.size() > 2 && (args[2].estTexte() || args[2].estChaine()) &&
            ressembleIdentifiant(args[1].versTexte()))
            erreur(args[1].versTexte(), formatMessage(args[2].versTexte(), args, 3));
        std::string message = args.size() > 1 ? formatMessage(args[1].versTexte(), args, 2)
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
        const DetournerAffichage detour(it, tampon, nullptr);
        const Format format = it.format;
        const bool compact = it.formatCompact;
        it.format = Format::Long;
        it.formatCompact = false;
        struct Restaurer {
            Interpreteur& moteur;
            Format format;
            bool compact;
            ~Restaurer() {
                moteur.format = format;
                moteur.formatCompact = compact;
            }
        } restaurer{it, format, compact};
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

// matlibre_parametresTest(nom) : ce qui sert aux tests à paramètres d'une
// classe de test — ses propriétés TestParameter, MethodSetupParameter et
// ClassSetupParameter (Noms, Genres, Valeurs, celles des superclasses
// d'abord), et, pour chaque méthode des blocs Test, TestMethodSetup et
// TestClassSetup, ses entrées après l'objet de test (Entrees.methode) et
// son attribut ParameterCombination (Combinaisons.methode).
FONCTION(fnParametresTest) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_parametresTest");
    auto def = it.classeDefinie(args[0].versTexte());
    if (!def) return {Valeur::vide()};
    std::vector<std::pair<std::string, std::string>> proprietes;   // nom, genre
    // Une méthode redéfinie dans un bloc « methods » nu garde le rôle que
    // lui donne l'ancêtre, comme dans matlibre_methodesTest.
    std::map<std::string, std::string> etiquetees;                 // nom, combinaison
    std::set<std::string> vues, classesVues;
    Valeur entrees = Valeur::structureVide(), combinaisons = Valeur::structureVide();
    std::function<void(const std::shared_ptr<DefinitionClasse>&)> parcourir =
        [&](const std::shared_ptr<DefinitionClasse>& c) {
            if (!c || !classesVues.insert(c->nom).second) return;
            for (const auto& p : c->parents) parcourir(it.classeDefinie(p));
            for (const auto& kv : c->methodes)
                if (kv.second && !kv.second->etiquettes.empty())
                    etiquetees[kv.first] = kv.second->combinaison;
            for (const auto& nom : c->ordreDeclaration) {
                auto a = c->attributsProprietes.find(nom);
                if (a == c->attributsProprietes.end() || a->second.parametreTest.empty()) continue;
                if (vues.insert(nom).second) proprietes.emplace_back(nom, a->second.parametreTest);
            }
        };
    parcourir(def);
    for (const auto& kv : etiquetees) {
        auto trouvee = def->methodes.find(kv.first);
        if (trouvee == def->methodes.end() || !trouvee->second) continue;
        const auto& f = trouvee->second;
        Valeur noms = Valeur::celluleDims({1, std::max(0, (int)f->entrees.size() - 1)});
        for (std::size_t k = 1; k < f->entrees.size(); ++k)
            noms.cellules[k - 1] = Valeur::texte(f->entrees[k]);
        entrees.poserChamp(kv.first, noms);
        combinaisons.poserChamp(kv.first, Valeur::texte(kv.second));
    }
    const int n = (int)proprietes.size();
    Valeur noms = Valeur::celluleDims({1, n}), genres = Valeur::celluleDims({1, n}),
           valeurs = Valeur::celluleDims({1, n});
    for (int k = 0; k < n; ++k) {
        const std::string& nom = proprietes[(std::size_t)k].first;
        noms.cellules[(std::size_t)k] = Valeur::texte(nom);
        genres.cellules[(std::size_t)k] = Valeur::texte(proprietes[(std::size_t)k].second);
        auto ecrite = def->defauts.find(nom);
        valeurs.cellules[(std::size_t)k] = it.evaluerDefaut(
            *def, nom, ecrite == def->defauts.end() ? NoeudPtr() : ecrite->second);
    }
    Valeur r = Valeur::structureVide();
    r.poserChamp("Noms", noms);
    r.poserChamp("Genres", genres);
    r.poserChamp("Valeurs", valeurs);
    r.poserChamp("Entrees", entrees);
    r.poserChamp("Combinaisons", combinaisons);
    return {r};
}

// matlibre_fixationsTest(nom) : les fixations partagées d'une classe de
// test, « classdef (SharedTestFixtures = {...}) » — une cellule, celles des
// superclasses d'abord. L'expression s'évalue à chaque appel, dans la
// classe qui l'écrit.
FONCTION(fnFixationsTest) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_fixationsTest");
    std::vector<Valeur> toutes;
    std::set<std::string> vues;
    std::function<void(const std::shared_ptr<DefinitionClasse>&)> parcourir =
        [&](const std::shared_ptr<DefinitionClasse>& c) {
            if (!c || !vues.insert(c->nom).second) return;
            for (const auto& p : c->parents) parcourir(it.classeDefinie(p));
            if (!c->fixationsPartagees) return;
            Valeur v = it.evaluerDansClasse(*c, c->fixationsPartagees);
            if (v.classe != Classe::Cellule)
                erreur("MatLibre:unittest:fixationsPartagees",
                       "The SharedTestFixtures attribute of class '" + c->nom +
                           "' must be a cell array of fixtures.");
            toutes.insert(toutes.end(), v.cellules.begin(), v.cellules.end());
        };
    parcourir(it.classeDefinie(args[0].versTexte()));
    return {Valeur::celluleLigne(toutes)};
}

// Les lignes d'un script.
std::vector<std::string> lignesDe(const std::string& chemin) {
    std::vector<std::string> lignes;
    std::ifstream flux(chemin, std::ios::binary);
    if (!flux) erreur("MATLAB:FileIO:InvalidFid", "Unable to open file '" + chemin + "'.");
    for (std::string l; std::getline(flux, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        lignes.push_back(l);
    }
    return lignes;
}

std::string sansBlancs(const std::string& s) {
    const auto a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t") - a + 1);
}

// matlibre_sectionsScript(fichier) : le découpage d'un script de test.
// Titres et Debuts donnent chaque section « %% » (la ligne du titre), et
// Fonctions la ligne où commencent les fonctions locales (une de plus que
// la dernière ligne s'il n'y en a pas). Un « %% » dans une boucle, un if,
// des crochets ou un bloc de commentaires n'ouvre pas de section : ce qui
// le précède ne s'analyse pas seul.
FONCTION(fnSectionsScript) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_sectionsScript");
    const std::vector<std::string> lignes = lignesDe(args[0].versTexte());
    std::vector<std::string> titres;
    std::vector<double> debuts;
    std::string avant;
    std::size_t fonctions = lignes.size() + 1;
    int blocCommentaire = 0;
    for (std::size_t k = 0; k < lignes.size(); ++k) {
        const std::string l = sansBlancs(lignes[k]);
        if (l == "%{") ++blocCommentaire;
        else if (l == "%}" && blocCommentaire > 0) --blocCommentaire;
        else if (blocCommentaire == 0) {
            if (l.rfind("function", 0) == 0 &&
                (l.size() == 8 || l[8] == ' ' || l[8] == '\t' || l[8] == '[')) {
                fonctions = k + 1;
                break;
            }
            if (l.rfind("%%", 0) == 0 && (l.size() == 2 || l[2] == ' ' || l[2] == '\t')) {
                bool entiere = true;
                try {
                    compiler(avant, "<section>");
                } catch (const ErreurMatlab&) {
                    entiere = false;
                }
                if (entiere) {
                    titres.push_back(sansBlancs(l.substr(2)));
                    debuts.push_back((double)(k + 1));
                }
            }
        }
        avant += lignes[k];
        avant += '\n';
    }
    Valeur t = Valeur::celluleDims({1, (int)titres.size()});
    Valeur d = Valeur::matrice(1, (int)debuts.size());
    for (std::size_t k = 0; k < titres.size(); ++k) {
        t.cellules[k] = Valeur::texte(titres[k]);
        d.re[k] = debuts[k];
    }
    Valeur r = Valeur::structureVide();
    r.poserChamp("Titres", t);
    r.poserChamp("Debuts", d);
    r.poserChamp("Fonctions", Valeur::scalaire((double)fonctions));
    return {r};
}

// matlibre_lancerScript(fichier) : exécute un script de test dans son
// propre espace de travail, sous son nom : mfilename le nomme, et une
// erreur se rapporte à lui (« Error using testX (line 3) »).
// matlibre_lancerScript(fichier, [partage debut fin fonctions]) n'en
// exécute que les lignes 1 à PARTAGE (les variables partagées), DEBUT à FIN
// (la section) et les fonctions locales ; les autres sont vidées, si bien
// que les numéros de ligne restent ceux du fichier.
FONCTION(fnLancerScript) {
    INUTILISE
    exigerArguments(args, 1, 2, "matlibre_lancerScript");
    const std::string chemin = args[0].versTexte();
    std::string section;
    const bool enSection = args.size() > 1 && args[1].nelem() == 4;
    if (enSection) {
        const double partage = args[1].re[0], debut = args[1].re[1], fin = args[1].re[2],
                     fonctions = args[1].re[3];
        double numero = 0;
        for (const std::string& l : lignesDe(chemin)) {
            ++numero;
            if (numero <= partage || (numero >= debut && numero <= fin) || numero >= fonctions)
                section += l;
            section += '\n';
        }
    }
    auto enveloppe = std::make_shared<FonctionUtilisateur>();
    enveloppe->nom = std::filesystem::path(chemin).stem().string();
    enveloppe->fichier = chemin;
    enveloppe->script = true;
    auto portee = std::make_shared<Portee>();
    portee->nomFonction = enveloppe->nom;
    portee->fonction = enveloppe;
    GardePortee garde(it, portee);
    it.executerFichier(chemin, {}, enSection ? &section : nullptr);
    return {};
}

// matlibre_lieuPoignee(f) : {fichier, nom} de la fonction que désigne une
// poignée ; le fichier est vide pour une native ou une fonction anonyme.
FONCTION(fnLieuPoignee) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_lieuPoignee");
    std::string fichier, nom;
    if (args[0].fn) {
        nom = args[0].fn->nom;
        if (args[0].fn->genre == Fonction::Utilisateur && args[0].fn->utilisateur)
            fichier = args[0].fn->utilisateur->fichier;
    }
    return {Valeur::celluleLigne({Valeur::texte(fichier), Valeur::texte(nom)})};
}

// matlibre_copieAffichage('debut') garde une copie de ce qui s'affiche dans
// la fenêtre de commande ; TEXTE = matlibre_copieAffichage('fin') la rend.
FONCTION(fnCopieAffichage) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_copieAffichage");
    if (args[0].versTexte() == "debut") {
        it.commencerCopie();
        return {};
    }
    return {Valeur::texte(it.finirCopie())};
}

// N = matlibre_avertissements('debut') commence à noter les avertissements
// émis ; [IDS, MESSAGES] = matlibre_avertissements('fin', N) rend ceux
// notés depuis, dans l'ordre : ils sont jugés. Les écoutes s'emboîtent :
// une vérification peut en contenir une autre. [IDS, MESSAGES, PILES] =
// matlibre_avertissements('restants', N) finit de même, mais ne rend que
// ceux qu'aucune vérification n'a jugés et qui n'étaient pas éteints, avec
// la pile (file, name, line) de chacun.
FONCTION(fnAvertissements) {
    INUTILISE
    exigerArguments(args, 1, 2, "matlibre_avertissements");
    if (args.size() < 2) {
        ++it.ecoutesAvertissements;
        return {Valeur::scalaire((double)it.avertissementsNotes.size())};
    }
    const bool restants = args[0].versTexte() == "restants";
    auto& notes = it.avertissementsNotes;
    const std::size_t debut = std::min(notes.size(), (std::size_t)std::max(0.0, args[1].scal()));
    std::vector<Valeur> ids, messages, piles;
    for (std::size_t k = debut; k < notes.size(); ++k) {
        if (restants && (notes[k].juge || notes[k].eteint)) continue;
        notes[k].juge = true;
        ids.push_back(Valeur::texte(notes[k].identifiant));
        messages.push_back(Valeur::texte(notes[k].message));
        std::vector<CadreErreur> pile;
        for (auto c = notes[k].pile.rbegin(); c != notes[k].pile.rend(); ++c)
            if (!c->nom.empty()) pile.push_back(*c);
        Valeur s = Valeur::structureVide();
        s.st = std::make_shared<ChampsStructure>();
        s.st->ordre = {"file", "name", "line"};
        s.dims = {(int)pile.size(), 1};
        for (const auto& c : pile) {
            s.st->champs["file"].push_back(Valeur::texte(c.fichier));
            s.st->champs["name"].push_back(Valeur::texte(c.nom));
            s.st->champs["line"].push_back(Valeur::scalaire(c.ligne));
        }
        piles.push_back(s);
    }
    if (it.ecoutesAvertissements > 0 && --it.ecoutesAvertissements == 0)
        it.avertissementsNotes.clear();
    return {Valeur::celluleLigne(ids), Valeur::celluleLigne(messages),
            Valeur::celluleLigne(piles)};
}

// matlibre_arretTest('chez', NOM) rend la main à l'invite « K>> » dans
// l'espace de travail de l'appelant de NOM ; matlibre_arretTest('erreurs',
// true) fait arrêter, à sa source, une erreur que rien n'attrape sous
// l'appel en cours, et rend l'état d'avant, à rendre par
// matlibre_arretTest('erreurs', AVANT). Interne à StopOnFailuresPlugin.
FONCTION(fnArretTest) {
    INUTILISE
    exigerArguments(args, 2, 2, "matlibre_arretTest");
    if (args[0].versTexte() == "chez") {
        if (!it.crochetArret)
            it.sortie() << "K>> (keyboard : pas de console attachee, on continue)\n";
        it.arreterChezAppelantDe(args[1].versTexte());
        return {};
    }
    const int avant = it.debogueur.essaisTest;
    it.debogueur.essaisTest =
        args[1].classe == Classe::Logique ? (args[1].vrai() ? it.essaisEnCours : -1)
                                          : (int)args[1].scal();
    return {Valeur::scalaire(avant)};
}

// N = matlibre_couverture('debut', FICHIERS) compte les passages dans une
// cellule de fichiers .m ; MESURES = matlibre_couverture('fin', N) rend, pour
// chacun, une structure : Fichier, son chemin, Statements et Functions, une
// ligne par unité (première ligne, première colonne, dernière ligne, dernière
// colonne, passages), les colonnes en unités UTF-16, Names, les noms des
// fonctions, et Ends, la dernière ligne de leurs corps. Interne à CodeCoveragePlugin.
FONCTION(fnCouverture) {
    INUTILISE
    exigerArguments(args, 2, 2, "matlibre_couverture");
    if (args[0].versTexte() == "debut") {
        if (args[1].classe != Classe::Cellule)
            erreur("MatLibre:matlibre_couverture:fichiers", "Expected a cell array of files.");
        std::vector<std::string> chemins;
        for (const Valeur& c : args[1].cellules) chemins.push_back(c.versTexte());
        return {Valeur::scalaire((double)it.profil.ouvrirMesure(chemins))};
    }
    const Profil::Mesure m = it.profil.fermerMesure((int)args[1].scal());
    std::vector<Valeur> mesures;
    for (std::size_t f = 0; f < m.fichiers.size(); ++f) {
        const auto& unites = m.fichiers[f]->unites;
        std::vector<std::size_t> rangs[2];   // les instructions, les fonctions
        for (std::size_t k = 0; k < unites.size(); ++k)
            rangs[unites[k].fonction.empty() ? 0 : 1].push_back(k);
        Valeur tables[2];
        std::vector<Valeur> noms;
        std::vector<double> fins;
        for (int t = 0; t < 2; ++t) {
            const std::size_t n = rangs[t].size();
            tables[t] = Valeur::matrice((int)n, 5);
            for (std::size_t j = 0; j < n; ++j) {
                const std::size_t k = rangs[t][j];
                const UniteCouverte& u = unites[k];
                const double ligne[] = {(double)u.ligne, (double)u.colonne, (double)u.ligneFin,
                                        (double)u.colonneFin, (double)m.avant[f][k]};
                for (std::size_t c = 0; c < 5; ++c) tables[t].re[c * n + j] = ligne[c];
                if (t == 0) continue;
                noms.push_back(Valeur::texte(u.fonction));
                fins.push_back((double)u.ligneCorps);
            }
        }
        Valeur s = Valeur::structureVide();
        s.poserChamp("Fichier", Valeur::texte(m.fichiers[f]->chemin));
        s.poserChamp("Statements", tables[0]);
        s.poserChamp("Functions", tables[1]);
        s.poserChamp("Names", Valeur::celluleLigne(noms));
        s.poserChamp("Ends", Valeur::colonne(fins));
        mesures.push_back(std::move(s));
    }
    return {Valeur::celluleLigne(mesures)};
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
    it.veillerDestruction(copie);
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
    it.enregistrer("matlibre_parametresTest", fnParametresTest, "tests",
                   "matlibre_parametresTest  Parametres des tests d'une classe.");
    it.enregistrer("matlibre_fixationsTest", fnFixationsTest, "tests",
                   "matlibre_fixationsTest  Fixations partagees d'une classe de test.");
    it.enregistrer("matlibre_sectionsScript", fnSectionsScript, "tests",
                   "matlibre_sectionsScript  Sections d'un script de test.");
    it.enregistrer("matlibre_lieuPoignee", fnLieuPoignee, "tests",
                   "matlibre_lieuPoignee  Fichier et nom de la fonction d'une poignee.");
    it.enregistrer("matlibre_arretTest", fnArretTest, "tests",
                   "matlibre_arretTest  Arret au premier echec d'un test (interne).");
    it.enregistrer("matlibre_copieAffichage", fnCopieAffichage, "tests",
                   "matlibre_copieAffichage  Copie de ce qui s'affiche.");
    it.enregistrer("matlibre_avertissements", fnAvertissements, "tests",
                   "matlibre_avertissements  Avertissements emis pendant une verification.");
    it.enregistrer("matlibre_couverture", fnCouverture, "tests",
                   "matlibre_couverture  Passages dans les lignes de fichiers .m (interne).");
    it.enregistrer("matlibre_lieuMethode", fnLieuMethode, "tests",
                   "matlibre_lieuMethode  Fichier et nom d'une methode, vue d'une classe.");
    it.enregistrer("matlibre_copierObjet", fnCopierObjet, "tests",
                   "matlibre_copierObjet  Copie superficielle d'un objet poignee.");
}

}  // namespace matlibre
