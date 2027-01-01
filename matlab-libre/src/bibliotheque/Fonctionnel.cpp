// Fonctionnel.cpp — fonctions qui prennent des fonctions.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>

#include "matlibre/Affichage.h"
#include "matlibre/Analyseur.h"
#include "matlibre/Lexeur.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Entiers64.h"
#include "matlibre/DossierCourant.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

FONCTION(fnFeval) {
    INUTILISE
    exigerArguments(args, 1, 0, "feval");
    std::vector<Valeur> reste(args.begin() + 1, args.end());
    if (args[0].classe == Classe::Fonction)
        return it.appelerValeur(args[0], reste, std::max(nargout, 1));
    const std::string nom = args[0].versTexte(), complet = it.nomImporte(nom);
    return it.appeler(complet.empty() ? nom : complet, reste, std::max(nargout, 1));
}

// « builtin » court-circuite toute surcharge : c'est la fonction native
// elle-meme qui est appelee, meme si une methode de classe ou un fichier
// .m porte le meme nom.
FONCTION(fnBuiltin) {
    exigerArguments(args, 1, 0, "builtin");
    std::string nom = args[0].classe == Classe::Fonction && args[0].fn
                          ? args[0].fn->nom
                          : args[0].versTexte();
    const EntreeNative* n = it.natif(nom);
    if (!n || !n->fonction)
        erreur("MATLAB:builtin:badFunction",
               "Cannot find builtin function '" + nom + "'.");
    std::vector<Valeur> reste(args.begin() + 1, args.end());
    Arguments passees(reste);
    return n->fonction(it, passees, std::max(nargout, 1));
}

// ONCLEANUP rend un objet dont la disparition exécute la tâche : à la fin de
// la fonction où il vit, quelle qu'en soit la raison — retour normal,
// « return », erreur qui remonte —, ou dès que la variable est effacée ou
// reçoit autre chose (« whenever the object is destroyed (e.g., by clearing
// the object variable) », page « Clean Up When Functions Complete »). C'est ce
// qui permet de fermer un fichier ou de rendre un verrou sans avoir a prevoir
// toutes les sorties possibles.
FONCTION(fnOnCleanup) {
    INUTILISE
    exigerArguments(args, 1, 1, "onCleanup");
    if (args[0].classe != Classe::Fonction || !args[0].fn)
        erreur("MATLAB:onCleanup:BadInput",
               "Input must be a function handle.");
    Valeur r = Valeur::structureVide();
    r.poserChamp("Task", args[0]);
    r.classe = Classe::Objet;
    r.nomObjet = "onCleanup";
    r.st->veilleur = it.veillerNettoyage(args[0]);
    return {r};
}

FONCTION(fnFunc2str) {
    INUTILISE
    exigerArguments(args, 1, 1, "func2str");
    if (args[0].classe != Classe::Fonction || !args[0].fn)
        erreur("MATLAB:func2str:BadInput", "Input must be a function handle.");
    // Une poignée anonyme rend son texte, « @(x)x+1 » ; une poignée vers
    // une fonction nommée rend le nom seul, « sin », comme MATLAB.
    const std::string& texte = args[0].fn->texte;
    if (texte.size() > 1 && texte[0] == '@' && texte[1] == '(') return {Valeur::texte(texte)};
    if (!texte.empty() && texte[0] == '@') return {Valeur::texte(texte.substr(1))};
    return {Valeur::texte(texte.empty() ? args[0].fn->nom : texte)};
}

FONCTION(fnStr2func) {
    INUTILISE
    exigerArguments(args, 1, 1, "str2func");
    std::string s = args[0].versTexte();
    while (!s.empty() && s.front() == ' ') s.erase(s.begin());
    if (!s.empty() && s[0] == '@') {
        NoeudPtr bloc = compilerBloc(s, "<str2func>");
        if (!bloc->enfants.empty() && bloc->enfants[0]->type == TypeN::Expression)
            return {it.evaluer(bloc->enfants[0]->enfants[0])};
    }
    auto f = it.resoudrePoignee(s);
    f->texte = "@" + s;
    return {Valeur::poignee(f)};
}

// Les options « UniformOutput » et « ErrorHandler » sont lues en fin
// d'arguments, comme dans MATLAB.
struct Options {
    bool uniforme = true;
    Valeur gestionnaire;
    std::size_t finDonnees = 0;
};

Options lireOptions(std::vector<Valeur>& args, std::size_t debut) {
    Options o;
    o.finDonnees = args.size();
    // Des couples, lus depuis la fin : « arrayfun(f, 'uni', 'abc') » a deux
    // textes pour données. « 'uni', 0 » : l'abréviation, que la page ne cite
    // pas, est courante.
    bool uniformeLu = false, gestionnaireLu = false;
    while (o.finDonnees >= debut + 2) {
        const Valeur& quoi = args[o.finDonnees - 2];
        const Valeur& valeur = args[o.finDonnees - 1];
        if (!(quoi.estTexte() || quoi.estChaine())) break;
        std::string nom = quoi.versTexte();
        for (auto& c : nom) c = (char)std::tolower((unsigned char)c);
        auto designe = [&nom](const char* complet, bool bonneValeur) {
            return nom == complet || (nom.size() >= 3 && bonneValeur &&
                                      std::string(complet).compare(0, nom.size(), nom) == 0);
        };
        if (designe("uniformoutput", (valeur.estNumerique() || valeur.classe == Classe::Logique) &&
                                         valeur.estScalaire())) {
            if (!uniformeLu) o.uniforme = valeur.vrai();   // la dernière l'emporte
            uniformeLu = true;
        } else if (designe("errorhandler", valeur.classe == Classe::Fonction)) {
            if (!gestionnaireLu) o.gestionnaire = valeur;
            gestionnaireLu = true;
        } else {
            break;
        }
        o.finDonnees -= 2;
    }
    return o;
}

// Une date, une durée, une catégorie… porte tous ses éléments dans un seul
// objet : c'est sa classe qui les compte, les joint et les met en forme.
bool classeAMethode(Interpreteur& it, const Valeur& v, const char* methode) {
    if (v.classe != Classe::Objet || v.nomObjet.empty()) return false;
    auto def = it.classeDefinie(v.nomObjet);
    return def && def->aMethode(methode);
}

std::size_t nombreElements(Interpreteur& it, const Valeur& v) {
    if (!classeAMethode(it, v, "numel") && !classeAMethode(it, v, "size")) return v.nelem();
    const auto r = it.appeler("size", {v}, 1);
    if (r.empty()) return v.nelem();
    double n = 1;
    for (double d : r[0].re) n *= d;
    return (std::size_t)n;
}

Valeur assembler(Interpreteur& it, const std::vector<Valeur>& rendus, const Dims& forme) {
    if (rendus.empty() || !classeAMethode(it, rendus[0], "horzcat"))
        return reshaperVers(concatener(rendus, 1), forme);
    if (rendus.size() == 1) return rendus[0];
    const bool colonne = forme.size() == 2 && forme[1] == 1;
    auto r = it.appeler(colonne ? "vertcat" : "horzcat", rendus, 1);
    if (r.empty()) return Valeur::vide();
    if (colonne || (forme.size() == 2 && forme[0] == 1)) return r[0];
    if (!classeAMethode(it, r[0], "reshape"))
        erreur("MATLAB:cellfun:NotAScalarOutput",
               "Values of class '" + rendus[0].classeNom() +
                   "' cannot form this array. Set 'UniformOutput' to false.");
    Valeur dims = Valeur::matrice(1, (int)forme.size());
    for (std::size_t k = 0; k < forme.size(); ++k) dims.re[k] = forme[k];
    r = it.appeler("reshape", {r[0], dims}, 1);
    return r.empty() ? Valeur::vide() : r[0];
}

std::vector<Valeur> appliquerSur(Interpreteur& it, const Valeur& fonction,
                                 const std::vector<Valeur>& entrees, bool cellule,
                                 const Options& options, int nargout, const Dims& forme,
                                 std::size_t n) {
    // Sans sortie demandée, FONCTION peut n'en rendre aucune : « arrayfun(
    // @(x) disp(x), 1:3) » affiche, et ne range rien.
    int sorties = std::max(1, nargout);
    bool rendu = nargout > 0 || n == 0;
    std::vector<std::vector<Valeur>> resultats((std::size_t)sorties);
    for (std::size_t i = 0; i < n; ++i) {
        std::vector<Valeur> appel;
        for (const auto& e : entrees) {
            if (cellule && e.classe == Classe::Cellule)
                appel.push_back(e.cellules[i]);
            else
                appel.push_back(extraireElement(e, i));
        }
        std::vector<Valeur> r;
        try {
            r = it.appelerValeur(fonction, appel, nargout);
        } catch (const ErreurMatlab& e) {
            if (options.gestionnaire.classe != Classe::Fonction) throw;
            Valeur info = Valeur::structureVide();
            info.poserChamp("identifier", Valeur::texte(e.identifiant));
            info.poserChamp("message", Valeur::texte(e.message));
            info.poserChamp("index", Valeur::scalaire((double)(i + 1)));
            std::vector<Valeur> appelGestion = {info};
            for (auto& a : appel) appelGestion.push_back(a);
            r = it.appelerValeur(options.gestionnaire, appelGestion, nargout);
        }
        rendu = rendu || !r.empty();
        for (int s = 0; s < sorties; ++s)
            resultats[(std::size_t)s].push_back((std::size_t)s < r.size() ? r[(std::size_t)s]
                                                                          : Valeur::vide());
    }
    if (!rendu) return {};
    std::vector<Valeur> sortiesFinales;
    for (int s = 0; s < sorties; ++s) {
        if (options.uniforme) {
            const std::vector<Valeur>& rendus = resultats[(std::size_t)s];
            // « func must return scalars of the same data type, or arrayfun
            // errors with this option » : la classe du premier est celle du
            // tableau, un texte pour des caractères, un tableau d'objets
            // pour des objets.
            for (std::size_t i = 0; i < n; ++i) {
                if (nombreElements(it, rendus[i]) != 1)
                    erreur("MATLAB:cellfun:NotAScalarOutput",
                           "Non-scalar in Uniform output. Set 'UniformOutput' to false.");
                if (rendus[i].classeNom() != rendus[0].classeNom())
                    erreur("MatLibre:cellfun:classesDifferentes",
                           "The function returned a value of class '" + rendus[i].classeNom() +
                               "' at index " + std::to_string(i + 1) + ", after values of class '" +
                               rendus[0].classeNom() + "'. Set 'UniformOutput' to false.");
            }
            const Classe classe = n > 0 ? rendus[0].classe : Classe::Double;
            const bool nombres = (classeNumerique(classe) && !classe64(classe)) ||
                                 classe == Classe::Logique || classe == Classe::Caractere;
            Valeur v;
            if (nombres) {
                v = Valeur::matriceDims(forme);
                v.classe = classe;
                for (std::size_t i = 0; i < n; ++i) {
                    const Valeur& e = rendus[i];
                    v.re[i] = e.re.empty() ? 0.0 : e.re[0];
                    if (!e.im.empty()) {
                        v.assurerImaginaire();
                        v.im[i] = e.im[0];
                    }
                }
            } else {
                v = assembler(it, rendus, forme);
            }
            sortiesFinales.push_back(v);
        } else {
            Valeur v = Valeur::celluleDims(forme);
            for (std::size_t i = 0; i < n; ++i) v.cellules[i] = resultats[(std::size_t)s][i];
            sortiesFinales.push_back(v);
        }
    }
    return sortiesFinales;
}

FONCTION(fnCellfun) {
    INUTILISE
    exigerArguments(args, 2, 0, "cellfun");
    Options o = lireOptions(args, 2);
    Valeur fonction = args[0];
    if (fonction.estTexte() || fonction.estChaine()) {
        auto f = it.resoudrePoignee(fonction.versTexte());
        f->texte = "@" + fonction.versTexte();
        fonction = Valeur::poignee(f);
    }
    std::vector<Valeur> entrees(args.begin() + 1, args.begin() + (long)o.finDonnees);
    if (entrees.empty()) erreur("MATLAB:minrhs", "Not enough input arguments.");
    std::size_t n = entrees[0].nelem();
    return appliquerSur(it, fonction, entrees, true, o, nargout, entrees[0].dims, n);
}

FONCTION(fnArrayfun) {
    INUTILISE
    exigerArguments(args, 2, 0, "arrayfun");
    Options o = lireOptions(args, 2);
    Valeur fonction = args[0];
    if (fonction.estTexte() || fonction.estChaine()) {
        auto f = it.resoudrePoignee(fonction.versTexte());
        f->texte = "@" + fonction.versTexte();
        fonction = Valeur::poignee(f);
    }
    std::vector<Valeur> entrees(args.begin() + 1, args.begin() + (long)o.finDonnees);
    if (entrees.empty()) erreur("MATLAB:minrhs", "Not enough input arguments.");
    std::size_t n = entrees[0].nelem();
    return appliquerSur(it, fonction, entrees, false, o, nargout, entrees[0].dims, n);
}

FONCTION(fnStructfun) {
    INUTILISE
    exigerArguments(args, 2, 0, "structfun");
    Options o = lireOptions(args, 2);
    const Valeur& s = args[1];
    const auto& noms = s.champs();
    std::vector<Valeur> valeurs;
    for (const auto& nom : noms) valeurs.push_back(s.champ(nom, 0));
    Valeur c = Valeur::celluleDims({(int)valeurs.size(), 1});
    for (std::size_t k = 0; k < valeurs.size(); ++k) c.cellules[k] = valeurs[k];
    std::vector<Valeur> entrees = {c};
    auto r = appliquerSur(it, args[0], entrees, true, o, nargout, c.dims, valeurs.size());
    if (!o.uniforme && !r.empty()) {
        Valeur sortie = Valeur::structureVide();
        for (std::size_t k = 0; k < noms.size(); ++k)
            sortie.poserChamp(noms[k], r[0].cellules[k]);
        return {sortie};
    }
    return r;
}

// ------------------------------------------------------------ évaluation

// run('script.m') : execute le fichier dans l'espace de travail courant.
// C'est la facon de lancer un script qui n'est pas sur le chemin de
// recherche — celui qu'on vient d'ecrire ailleurs, par exemple.
FONCTION(fnRun) {
    INUTILISE
    exigerArguments(args, 1, 1, "run");
    std::string chemin = args[0].versTexte();
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_regular_file(chemin, ec)) {
        // MATLAB accepte le nom sans extension.
        if (fs::is_regular_file(chemin + ".m", ec)) {
            chemin += ".m";
        } else {
            // ... et le cherche sur le chemin de recherche, comme il le
            // ferait pour un appel par son nom.
            std::string trouve;
            fs::path demande(chemin);
            std::string nom = demande.filename().string();
            if (demande.extension().empty()) nom += ".m";
            for (const std::string& dossierChemin : it.chemin()) {
                fs::path essai = fs::path(dossierChemin) / nom;
                if (fs::is_regular_file(essai, ec)) {
                    trouve = essai.string();
                    break;
                }
            }
            if (trouve.empty())
                erreur("MATLAB:run:FileNotFound",
                       "Unable to find file '" + chemin + "'.");
            chemin = trouve;
        }
    }
    // Le dossier du script devient le dossier courant le temps qu'il
    // s'exécute : « run changes to the folder that contains the script,
    // executes it, and resets back to the original folder. If the script
    // itself changes folders, then run does not revert to the original
    // folder, unless scriptname changes to the folder in which this script
    // resides. » Le chemin se rend absolu avant d'y entrer : relatif, il
    // désignerait ensuite un autre fichier (« d/s.m » lu depuis d donnait
    // d/d/s.m).
    const fs::path absolu = fs::absolute(fs::path(chemin), ec).lexically_normal();
    const fs::path avant = fs::current_path(ec);
    changerDossierCourant(absolu.parent_path(), ec);
    struct Restaurer {
        fs::path cible, dossier;   // d'où l'on vient, où le script est entré
        ~Restaurer() {
            std::error_code e;
            const fs::path ici = fs::current_path(e);
            if (!e && ici != dossier) return;
            changerDossierCourant(cible, e);
        }
    } restaurer{avant, fs::current_path(ec)};
    it.lancerChemin(absolu.string());
    return {};
}

// import paquet.f ; import paquet.* ; L = import. L'instruction elle-même est
// notée à l'analyse, pour toute la fonction ; ici, on vérifie que le nom
// existe, et l'on complète la liste de l'espace de travail de base.
FONCTION(fnImport) {
    auto& liste = it.portee().importations;
    if (args.empty()) {
        std::vector<Valeur> noms;
        if (liste)
            for (const auto& n : *liste) noms.push_back(Valeur::texte(n));
        Valeur c = Valeur::celluleLigne(noms);
        c.dims = {(int)noms.size(), noms.empty() ? 0 : 1};
        if (nargout > 0) return {c};
        for (const auto& n : noms) it.sortie() << n.versTexte() << "\n";
        return {};
    }
    for (const auto& a : args) {
        const std::string nom = a.versTexte();
        if (!importationValide(nom)) {
            it.appeler("warning",
                       {Valeur::texte("MATLAB:import:InvalidName"), Valeur::texte("%s"),
                        Valeur::texte("The import statement 'import " + nom +
                                      "' has no effect. Import arguments must be qualified "
                                      "names, such as 'ns.name' or 'ns.*'.")},
                       0);
            continue;
        }
        if (nom.compare(0, 5, "java.") == 0)
            erreur("MATLAB:import:NoJava",
                   "Import argument '" + nom + "' cannot be found: MatLibre has no Java.");
        if (nom.back() != '*' && !it.nomCompletExiste(nom))
            erreur("MATLAB:import:NotFound",
                   "Import argument '" + nom + "' cannot be found or cannot be imported.");
        if (liste && std::find(liste->begin(), liste->end(), nom) != liste->end()) continue;
        auto neuve = std::make_shared<std::vector<std::string>>();
        if (liste) *neuve = *liste;
        neuve->push_back(nom);
        liste = neuve;
    }
    return {};
}

// MATLAB : « eval(texte) » execute ; « x = eval(texte) » evalue une
// expression et rend sa valeur. La seconde forme passe par des variables
// temporaires, effacees juste apres : c'est la seule facon de recuperer
// la valeur d'un texte qu'on ne connait qu'a l'execution.
static std::vector<Valeur> evaluerAvecSorties(Interpreteur& it, const std::string& code,
                                              int nargout) {
    std::string expression = code;
    while (!expression.empty() &&
           (std::isspace((unsigned char)expression.back()) || expression.back() == ';' ||
            expression.back() == ','))
        expression.pop_back();
    std::vector<std::string> temporaires;
    for (int k = 1; k <= nargout; ++k)
        temporaires.push_back("matlibre__eval" + std::to_string(k) + "__");
    std::string cible;
    if (nargout == 1) {
        cible = temporaires[0];
    } else {
        cible = "[";
        for (std::size_t k = 0; k < temporaires.size(); ++k) {
            if (k) cible += ", ";
            cible += temporaires[k];
        }
        cible += "]";
    }
    struct Nettoyer {
        Interpreteur& moteur;
        const std::vector<std::string>& noms;
        ~Nettoyer() {
            for (const auto& n : noms) moteur.effacerVariable(n);
        }
    } nettoyer{it, temporaires};
    it.executerTexte(cible + " = " + expression + ";", "<eval>");
    std::vector<Valeur> sorties;
    for (const auto& n : temporaires) {
        const Valeur* v = it.trouverVariable(n);
        if (!v)
            erreur("MATLAB:eval:noValue",
                   "Error: The expression to the left of the equals sign is not a valid "
                   "target for an assignment.");
        sorties.push_back(*v);
    }
    return sorties;
}

FONCTION(fnEval) {
    INUTILISE
    exigerArguments(args, 1, 2, "eval");
    std::string code = args[0].versTexte();
    const auto executer = [&](const std::string& texte) -> std::vector<Valeur> {
        if (nargout > 0) return evaluerAvecSorties(it, texte, nargout);
        it.executerTexte(texte, "<eval>");
        return {};
    };
    if (args.size() == 1) return executer(code);
    try {
        GardeEssai essai(it.essaisEnCours);
        return executer(code);
    } catch (const ErreurMatlab& e) {
        it.dernierMessage = e.message;
    }
    return executer(args[1].versTexte());
}

FONCTION(fnEvalc) {
    INUTILISE
    exigerArguments(args, 1, 1, "evalc");
    std::ostringstream tampon;
    // Les avertissements aussi : MATLAB capture tout ce qui s'écrirait dans
    // la fenêtre de commande, hors les erreurs, qui remontent. Un evalc dans
    // un evalc rend à la fin la main au premier.
    const DetournerAffichage detour(it, tampon, &tampon);
    it.executerTexte(args[0].versTexte(), "<evalc>");
    return {Valeur::texte(tampon.str())};
}

FONCTION(fnEvalin) {
    INUTILISE
    exigerArguments(args, 2, 2, "evalin");
    // evalin rend une valeur quand on la demande : on évalue alors
    // l'expression dans l'espace de travail visé, comme le fait MATLAB.
    std::string ou = args[0].versTexte();
    std::string texte = args[1].versTexte();
    // Dans les deux cas — avec ou sans sortie — le texte s'evalue DANS
    // l'espace de travail vise : c'est tout ce que evalin veut dire. Sans
    // cela, « evalin('base','x') » lisait la portee courante, et ne
    // trouvait pas ce qu'assignin venait d'ecrire dans la base.
    //
    // L'espace vise se rempile lui-meme, sans copie : « evalin('caller',
    // 'clear x') » efface x chez l'appelant, et ce qu'un autre rappel ecrit
    // dans la base pendant que ce texte attend (« pause ») y reste.
    GardePortee garde(it, it.porteePartagee(ou == "base"));
    if (nargout > 0) {
        Analyseur analyseur(Lexeur(texte).analyser(), "<evalin>");
        NoeudPtr bloc = analyseur.analyserBloc();
        if (!bloc || bloc->enfants.empty()) return {Valeur::vide()};
        const NoeudPtr& derniere = bloc->enfants.back();
        for (std::size_t k = 0; k + 1 < bloc->enfants.size(); ++k)
            it.executerInstruction(bloc->enfants[k]);
        const NoeudPtr& expr = derniere->type == TypeN::Expression ? derniere->enfants[0]
                                                                   : derniere;
        return it.evaluerMulti(expr, std::max(nargout, 1));
    }
    it.executerTexte(texte, "<evalin>");
    return {};
}

FONCTION(fnAssignin) {
    INUTILISE
    exigerArguments(args, 3, 3, "assignin");
    std::string ou = args[0].versTexte();
    if (ou == "base") it.porteeBase().variables[args[1].versTexte()] = args[2];
    else it.porteeAppelante().variables[args[1].versTexte()] = args[2];
    return {};
}

FONCTION(fnExist) {
    INUTILISE
    exigerArguments(args, 1, 2, "exist");
    std::string nom = args[0].versTexte();
    std::string genre = args.size() > 1 ? args[1].versTexte() : "";
    if ((genre.empty() || genre == "var") && it.existeVariable(nom))
        return {Valeur::scalaire(1)};
    if (genre == "var") return {Valeur::scalaire(0)};
    // Un dossier vaut 7, un fichier 2 : MATLAB les distingue, et
    // « exist(d,'dir') » est la façon habituelle de vérifier un dossier.
    if ((genre.empty() || genre == "dir") && !nom.empty()) {
        std::error_code ec;
        if (std::filesystem::is_directory(nom, ec)) return {Valeur::scalaire(7)};
    }
    if (genre == "dir") return {Valeur::scalaire(0)};
    if ((genre.empty() || genre == "file") && !nom.empty()) {
        std::error_code ec;
        if (std::filesystem::exists(nom, ec) && !std::filesystem::is_directory(nom, ec))
            return {Valeur::scalaire(2)};
    }
    if (genre.empty() || genre == "file") {
        if (it.indexFichiers().count(nom)) return {Valeur::scalaire(2)};
        if (!it.fichierDossierCourant(nom, true).empty()) return {Valeur::scalaire(2)};
    }
    if (genre.empty() || genre == "class") {
        // Un fichier que l'on ne sait pas lire n'est pas une classe :
        // « exist » répond, il n'échoue pas.
        try {
            if (it.classeDefinie(nom)) return {Valeur::scalaire(8)};
        } catch (const ErreurMatlab&) {
        }
    }
    // Une classe fondamentale sans fonction de construction — c'est le
    // cas de « function_handle » : MATLAB la donne pour une classe.
    if (genre.empty() || genre == "class") {
        bool connue = false;
        classeDepuisNom(nom, &connue);
        if ((connue || nom == "function_handle") && !it.natif(nom))
            return {Valeur::scalaire(8)};
    }
    if (genre.empty() || genre == "builtin") {
        if (it.natif(nom)) return {Valeur::scalaire(5)};
        // Les mots du langage — « if », « while », « switch », « break »
        // — sont, comme dans MATLAB, des constructions natives : sans
        // cela « exist('while') » disait qu'il n'y a rien.
        if (estMotCle(nom)) return {Valeur::scalaire(5)};
    }
    // Une methode de classe : « head », « height », « table2array » sont
    // des fonctions du point de vue de l'utilisateur, meme si leur code
    // vit dans un classdef. Le controle vient apres celui des natives :
    // « double » est une fonction native, meme si des classes en font
    // aussi une methode.
    if (genre.empty() || genre == "file") {
        if (it.classeDeMethode(nom)) return {Valeur::scalaire(2)};
    }
    return {Valeur::scalaire(0)};
}

FONCTION(fnIsvarname) {
    INUTILISE
    std::string s = args[0].versTexte();
    bool ok = !s.empty() && (std::isalpha((unsigned char)s[0]) || s[0] == '_');
    for (char c : s)
        if (!(std::isalnum((unsigned char)c) || c == '_')) ok = false;
    if (estMotCle(s)) ok = false;
    return {Valeur::booleen(ok)};
}

// Ce que déclare une fonction : négatif quand elle prend varargin, à moins
// qu'un bloc « arguments » ne le déclare (« the number of declared
// positional arguments in the function definition as a non-negative value »,
// page nargin).
static double entreesDeclarees(const FonctionUtilisateur& f) {
    if (f.validation && f.validation->entreesDeclarees) return f.validation->positionnels();
    return (double)f.entrees.size() * (f.variadiqueEntree() ? -1 : 1);
}

// La méthode que désigne « @obj.methode », une anonyme de texte
// « @(varargin)obj.methode(varargin{:}) » ; nul pour une autre poignée.
static std::shared_ptr<FonctionUtilisateur> methodeLiee(Interpreteur& it, const Valeur& v,
                                                        bool& statique) {
    if (v.classe != Classe::Fonction || !v.fn) return nullptr;
    const Fonction& f = *v.fn;
    if (f.genre != Fonction::Anonyme || f.parametres != std::vector<std::string>{"varargin"} ||
        !f.corps || f.corps->type != TypeN::Acces || !f.capture)
        return nullptr;
    const Noeud& appel = *f.corps;
    if (appel.enfants.empty() || appel.enfants[0]->type != TypeN::Ident ||
        appel.acces.size() != 2 || appel.acces[0].genre != '.' || appel.acces[1].genre != '(' ||
        appel.acces[1].args.size() != 1)
        return nullptr;
    const Noeud& tous = *appel.acces[1].args[0];
    if (tous.type != TypeN::Acces || tous.enfants.empty() ||
        tous.enfants[0]->texte != "varargin" || tous.acces.size() != 1 ||
        tous.acces[0].genre != '{' || tous.acces[0].args.size() != 1 ||
        tous.acces[0].args[0]->type != TypeN::DeuxPointsSeul)
        return nullptr;
    const auto objet = f.capture->find(appel.enfants[0]->texte);
    if (objet == f.capture->end() || objet->second.classe != Classe::Objet) return nullptr;
    const auto def = it.classeDe(objet->second);
    if (!def) return nullptr;
    const auto methode = def->methodes.find(appel.acces[0].nom);
    if (methode == def->methodes.end()) return nullptr;
    statique = def->estStatique(appel.acces[0].nom);
    return methode->second;
}

FONCTION(fnNarginFn) {
    INUTILISE
    if (args.empty()) return {Valeur::scalaire(it.portee().nargin)};
    // « nargin(f) » sur une poignee : ce que la fonction designee
    // declare. Une anonyme compte ses parametres, en negatif si le dernier
    // est varargin. « @obj.methode » en est une : -1, comme sous MATLAB
    // (« regardless of the number of inputs/outputs specified in the method
    // signature », MATLAB Answers 96617).
    if (args[0].classe == Classe::Fonction && args[0].fn) {
        const Fonction& f = *args[0].fn;
        if (f.genre == Fonction::Anonyme) {
            const bool suite = !f.parametres.empty() && f.parametres.back() == "varargin";
            return {Valeur::scalaire((double)f.parametres.size() * (suite ? -1 : 1))};
        }
        if (f.genre == Fonction::Utilisateur && f.utilisateur)
            return {Valeur::scalaire(entreesDeclarees(*f.utilisateur))};
        auto declaree = it.fonctionFichier(f.nom);
        if (declaree)
            return {Valeur::scalaire(entreesDeclarees(*declaree))};
        return {Valeur::scalaire(-1)};
    }
    // nargin('nom') : nombre d'entrées déclarées.
    auto f = it.fonctionFichier(args[0].versTexte());
    if (!f) return {Valeur::scalaire(-1)};
    return {Valeur::scalaire(entreesDeclarees(*f))};
}

// « matlibre_entrees(f) » : nargin(f), mais « @obj.methode » y compte ce que
// la méthode déclare, l'objet à part. Celles de la boîte à outils qui
// choisissent leur appel d'après le nombre d'entrées en ont besoin.
FONCTION(fnEntrees) {
    exigerArguments(args, 1, 1, "matlibre_entrees");
    bool statique = false;
    const auto methode = methodeLiee(it, args[0], statique);
    if (!methode) return fnNarginFn(it, args, nargout);
    double n = entreesDeclarees(*methode);
    if (!statique && n > 0) n -= 1;
    else if (!statique && n < -1) n += 1;   // m(varargin) reçoit l'objet dedans
    return {Valeur::scalaire(n)};
}

FONCTION(fnNargoutFn) {
    INUTILISE
    if (args.empty()) return {Valeur::scalaire(it.portee().nargout)};
    if (args[0].classe == Classe::Fonction && args[0].fn) {
        const Fonction& f = *args[0].fn;
        // Une anonyme rend toujours une valeur ; une méthode, on ne sait pas.
        bool statique = false;
        if (f.genre == Fonction::Anonyme)
            return {Valeur::scalaire(methodeLiee(it, args[0], statique) ? -1 : 1)};
        if (f.genre == Fonction::Utilisateur && f.utilisateur)
            return {Valeur::scalaire((double)f.utilisateur->sorties.size() *
                                     (f.utilisateur->variadiqueSortie() ? -1 : 1))};
        auto declaree = it.fonctionFichier(f.nom);
        if (declaree)
            return {Valeur::scalaire((double)declaree->sorties.size() *
                                     (declaree->variadiqueSortie() ? -1 : 1))};
        return {Valeur::scalaire(-1)};
    }
    auto f = it.fonctionFichier(args[0].versTexte());
    if (!f) return {Valeur::scalaire(-1)};
    return {Valeur::scalaire((double)f->sorties.size() * (f->variadiqueSortie() ? -1 : 1))};
}

FONCTION(fnNarginchk) {
    INUTILISE
    exigerArguments(args, 2, 2, "narginchk");
    int n = it.portee().nargin;
    // En réels : « narginchk(3,Inf) » ne fixe pas de maximum, et l'entier
    // tiré de Inf n'en est pas un.
    if (n < args[0].scal())
        erreur("MATLAB:narginchk:notEnoughInputs", "Not enough input arguments.");
    if (n > args[1].scal())
        erreur("MATLAB:narginchk:tooManyInputs", "Too many input arguments.");
    return {};
}

FONCTION(fnNargoutchk) {
    INUTILISE
    return {};
}

// « inputname(k) » : le nom de la variable passee en k-ieme argument,
// vide quand l'appelant a passe une expression.
FONCTION(fnInputname) {
    INUTILISE
    exigerArguments(args, 1, 1, "inputname");
    int k = (int)args[0].scal();
    const auto& noms = it.portee().nomsEntrees;
    if (k < 1 || k > (int)noms.size()) return {Valeur::texte("")};
    return {Valeur::texte(noms[(std::size_t)k - 1])};
}

// localfunctions : les poignées des fonctions locales du fichier en cours,
// en colonne, dans l'ordre où il les écrit — ni sa fonction principale, ni
// les fonctions imbriquées. Vide depuis la ligne de commande et depuis une
// fonction anonyme (page « localfunctions »).
FONCTION(fnLocalfunctions) {
    INUTILISE
    exigerArguments(args, 0, 0, "localfunctions");
    std::vector<std::shared_ptr<FonctionUtilisateur>> locales;
    const Portee& p = it.portee();
    if (p.fonction && !p.anonyme)
        for (const auto& kv : p.fonction->voisines)
            if (auto f = kv.second.lock())
                if (!f->principale) locales.push_back(f);
    std::sort(locales.begin(), locales.end(),
              [](const auto& a, const auto& b) { return a->ligne < b->ligne; });
    Valeur c = Valeur::celluleDims({(int)locales.size(), locales.empty() ? 0 : 1});
    for (std::size_t k = 0; k < locales.size(); ++k) {
        auto f = std::make_shared<Fonction>();
        f->genre = Fonction::Utilisateur;
        f->nom = locales[k]->nom;
        f->texte = "@" + f->nom;
        f->utilisateur = locales[k];
        c.cellules[k] = Valeur::poignee(f);
    }
    return {c};
}

FONCTION(fnFunctions) {
    INUTILISE
    exigerArguments(args, 1, 1, "functions");
    Valeur r = Valeur::structureVide();
    if (args[0].fn) {
        r.poserChamp("function", Valeur::texte(args[0].fn->nom.empty() ? args[0].fn->texte
                                                                       : args[0].fn->nom));
        const char* genre = args[0].fn->genre == Fonction::Anonyme
                                ? "anonymous"
                                : (args[0].fn->genre == Fonction::Native ? "simple"
                                                                         : "simple");
        r.poserChamp("type", Valeur::texte(genre));
        r.poserChamp("file", Valeur::texte(""));
    }
    return {r};
}

}  // namespace

void enregistrerFonctionnel(Interpreteur& it) {
    it.enregistrer("feval", fnFeval, "fonctionnel", "feval  Appelle une fonction nommee.");
    it.enregistrer("builtin", fnBuiltin, "fonctionnel",
                   "builtin  Appelle la fonction native, sans surcharge.");
    it.enregistrer("func2str", fnFunc2str, "fonctionnel", "func2str  Poignee -> texte.");
    it.enregistrer("onCleanup", fnOnCleanup, "fonctionnel",
                   "onCleanup  Tache a executer en quittant la portee.");
    it.enregistrer("str2func", fnStr2func, "fonctionnel", "str2func  Texte -> poignee.");
    it.enregistrer("cellfun", fnCellfun, "fonctionnel", "cellfun  Applique a chaque case.");
    it.enregistrer("arrayfun", fnArrayfun, "fonctionnel", "arrayfun  Applique a chaque element.");
    it.enregistrer("structfun", fnStructfun, "fonctionnel", "structfun  Applique a chaque champ.");
    it.enregistrer("eval", fnEval, "fonctionnel", "eval  Evalue du code.");
    it.enregistrer("import", fnImport, "fonctionnel",
                   "import  Donne accès par leur nom court aux membres d'un paquet.");
    it.enregistrer("run", fnRun, "fonctionnel",
                   "run  Execute un script, meme hors du chemin de recherche.");
    it.enregistrer("evalc", fnEvalc, "fonctionnel", "evalc  Evalue et capture l'affichage.");
    it.enregistrer("evalin", fnEvalin, "fonctionnel", "evalin  Evalue dans un autre espace.");
    it.enregistrer("assignin", fnAssignin, "fonctionnel", "assignin  Affecte dans un autre espace.");
    it.enregistrer("exist", fnExist, "fonctionnel", "exist  Le nom existe-t-il, et comme quoi.");
    it.enregistrer("isvarname", fnIsvarname, "fonctionnel", "isvarname  Nom de variable valide.");
    it.enregistrer("nargin", fnNarginFn, "fonctionnel", "nargin  Nombre d'arguments recus.");
    it.enregistrer("matlibre_entrees", fnEntrees, "fonctionnel",
                   "matlibre_entrees  Entrees que declare une poignee ou sa methode.");
    it.enregistrer("nargout", fnNargoutFn, "fonctionnel", "nargout  Nombre de sorties demandees.");
    it.enregistrer("narginchk", fnNarginchk, "fonctionnel", "narginchk  Verifie le nombre d'entrees.");
    it.enregistrer("nargoutchk", fnNargoutchk, "fonctionnel",
                   "nargoutchk  Verifie le nombre de sorties.");
    it.enregistrer("inputname", fnInputname, "fonctionnel", "inputname  Nom de l'argument appelant.");
    it.enregistrer("localfunctions", fnLocalfunctions, "fonctionnel",
                   "localfunctions  Poignées des fonctions locales du fichier.");
    it.enregistrer("functions", fnFunctions, "fonctionnel", "functions  Information sur une poignee.");
}

}  // namespace matlibre
