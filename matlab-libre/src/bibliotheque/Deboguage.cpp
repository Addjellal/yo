// Deboguage.cpp (bibliothèque) — profile, dbstop et le reste du débogueur.
//
// Le profileur mesure vraiment : temps total, temps propre hors appels
// imbriqués, nombre d'appels, et passages ligne à ligne. Le débogueur pose
// de vrais points d'arrêt : l'exécution s'interrompt, on inspecte l'espace
// de travail, on avance pas à pas.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>

#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {
namespace {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

Valeur tableProfil(Interpreteur& it) {
    auto liste = it.profil.classees();
    Valeur s = Valeur::structureVide();
    s.dims = {1, (int)std::max<std::size_t>(liste.size(), 1)};
    s.st = std::make_shared<ChampsStructure>();
    s.st->ordre = {"FunctionName", "NumCalls", "TotalTime", "SelfTime"};
    std::size_t n = std::max<std::size_t>(liste.size(), 1);
    for (const auto& nom : s.st->ordre) s.st->champs[nom] = std::vector<Valeur>(n, Valeur::vide());
    for (std::size_t k = 0; k < liste.size(); ++k) {
        s.st->champs["FunctionName"][k] = Valeur::texte(liste[k].nom);
        s.st->champs["NumCalls"][k] = Valeur::scalaire((double)liste[k].appels);
        s.st->champs["TotalTime"][k] = Valeur::scalaire(liste[k].tempsTotal);
        s.st->champs["SelfTime"][k] = Valeur::scalaire(liste[k].tempsPropre);
    }
    if (liste.empty()) s.dims = {0, 0};
    return s;
}

FONCTION(fnProfile) {
    INUTILISE
    std::string action = args.empty() ? std::string("status") : args[0].versTexte();
    for (auto& c : action) c = (char)std::tolower((unsigned char)c);
    if (action == "on") {
        it.profil.effacer();
        it.profil.demarrer();
        return {};
    }
    if (action == "resume") {
        it.profil.demarrer();
        return {};
    }
    if (action == "off") {
        it.profil.arreter();
        return {};
    }
    if (action == "clear") {
        it.profil.effacer();
        return {};
    }
    if (action == "info") {
        Valeur info = Valeur::structureVide();
        info.poserChamp("FunctionTable", tableProfil(it));
        info.poserChamp("ClockPrecision", Valeur::scalaire(1e-9));
        info.poserChamp("Name", Valeur::texte("MatLibre Profiler"));
        return {info};
    }
    if (action == "status") {
        if (nargout > 0) {
            Valeur s = Valeur::structureVide();
            s.poserChamp("ProfilerStatus", Valeur::texte(it.profil.chronometre ? "on" : "off"));
            s.poserChamp("DetailLevel", Valeur::texte("mmex"));
            return {s};
        }
        it.sortie() << "Profiler status: " << (it.profil.chronometre ? "on" : "off") << "\n";
        return {};
    }
    if (action == "viewer" || action == "report") {
        auto liste = it.profil.classees();
        it.sortie() << formater("%-28s %10s %12s %12s\n", "Function", "Calls", "Total (s)",
                                "Self (s)");
        it.sortie() << std::string(64, '-') << "\n";
        for (const auto& e : liste)
            it.sortie() << formater("%-28s %10lld %12.6f %12.6f\n", e.nom.c_str(), e.appels,
                                    e.tempsTotal, e.tempsPropre);
        return {};
    }
    erreur("MATLAB:profile:UnknownAction", "Unrecognized profile action '" + action + "'.");
}

// Lignes chaudes d'une fonction : ce que montre le profil détaillé.
FONCTION(fnProfileLignes) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_profil_lignes");
    std::string nom = args[0].versTexte();
    auto p = it.profil.entrees.find(nom);
    if (p == it.profil.entrees.end()) return {Valeur::vide()};
    const auto& lignes = p->second.lignes;
    Valeur m = Valeur::matrice((int)lignes.size(), 2, 0.0);
    int k = 0;
    int n = (int)lignes.size();
    for (const auto& kv : lignes) {
        m.re[(std::size_t)k] = kv.first;
        m.re[(std::size_t)(n + k)] = (double)kv.second;
        ++k;
    }
    return {m};
}

// --- points d'arrêt --------------------------------------------------------

// Le numéro de ligne d'un point d'arrêt, donné en nombre — dbstop('f', 3)
// — ou en texte, comme l'écrit la forme commande : « dbstop in f at 3 »
// passe '3', que l'on prenait pour son code de caractère (51).
static int numeroDeLigne(const Valeur& v, const char* fonction) {
    if (v.estNumerique()) return (int)v.scal();
    const std::string t = v.versTexte();
    std::size_t fin = 0;
    int n = 0;
    try {
        n = std::stoi(t, &fin);
    } catch (const std::exception&) {
        fin = 0;
    }
    if (fin == 0 || t.find_first_not_of(" \t", fin) != std::string::npos || n < 1)
        erreur(std::string("MATLAB:") + fonction + ":InvalidInput",
               "'" + t + "' is not a valid line number.");
    return n;
}

// Un texte qui n'est fait que de chiffres : un numéro de ligne.
static bool texteDeChiffres(const Valeur& v) {
    if (v.estNumerique()) return false;
    const std::string t = v.versTexte();
    return !t.empty() && t.find_first_not_of("0123456789") == std::string::npos;
}

// Ce qui suit « at » : une ligne, ou une fonction locale (« Name of a local
// function in file »).
static void lieu(const Valeur& v, int& ligne, std::string& locale, const char* fonction) {
    if (v.estNumerique() || texteDeChiffres(v) ||
        !std::isalpha((unsigned char)(v.versTexte() + ' ')[0]))
        ligne = numeroDeLigne(v, fonction);
    else
        locale = v.versTexte();
}

// Les arguments à partir du rang K, en un seul texte : la forme commande
// coupe « if n >= 4 » en trois mots.
static std::string reste(const Arguments& args, std::size_t k) {
    std::string t;
    for (; k < args.size(); ++k) t += (t.empty() ? "" : " ") + args[k].versTexte();
    return t;
}

// « dbstop if CONDITION [ID] » et « dbclear if CONDITION [ID] » : la
// condition que nomment les arguments à partir du rang K ; IDENTIFIANT reçoit
// l'identifiant de message, s'il y en a un.
static ArretSi& conditionNommee(Interpreteur& it, const Arguments& args, std::size_t k,
                                std::string& identifiant, const char* fonction) {
    std::string nom = k < args.size() ? args[k++].versTexte() : std::string();
    if (nom == "caught" && k < args.size() && args[k].versTexte() == "error") {
        nom += " error";
        ++k;
    }
    if (nom == "unsuppressed" && k < args.size() && args[k].versTexte() == "output") {
        nom += " output";
        ++k;
    }
    if (nom == "naninf" || nom == "infnan" || nom == "unsuppressed output")
        erreur("MatLibre:dbstop:condition",
               "MatLibre does not support the '" + nom + "' condition of " + fonction + ".");
    if (k < args.size()) identifiant = args[k].versTexte();
    Debogueur& d = it.debogueur;
    if (nom == "error") return d.erreurs;
    if (nom == "caught error") return d.erreursAttrapees;
    if (nom == "warning") return d.avertissements;
    erreur(std::string("MATLAB:") + fonction + ":InvalidInput",
           "'" + nom + "' is not a valid condition. Use 'error', 'caught error' or 'warning'.");
    return d.erreurs;
}

// Le fichier que nomme DEMANDE — un nom, ou un chemin — chargé ; nullptr s'il
// est introuvable, ou si c'est une classe.
static std::shared_ptr<FonctionUtilisateur> fichierDuPoint(Interpreteur& it,
                                                           const std::string& demande) {
    const std::filesystem::path p(demande);
    std::error_code ec;
    try {
        if (p.has_parent_path() || p.extension() == ".m") {
            const auto absolu = std::filesystem::absolute(p, ec).lexically_normal();
            if (std::filesystem::is_regular_file(absolu, ec))
                return it.chargerFichier(absolu.stem().string(), absolu.string());
        }
        return it.fonctionFichier(p.stem().string());
    } catch (const ErreurMatlab&) {
        return nullptr;   // un fichier qui ne s'analyse pas encore
    }
}

// Ce que vise « f », « f>locale » ou « f at locale » : le fichier, et les
// lignes de la fonction locale, toutes sinon.
struct Cible {
    std::string fichier;
    std::shared_ptr<FonctionUtilisateur> principale, locale;
    int debut = 0, fin = std::numeric_limits<int>::max();
};

// NOM peut suivre un « at » ; un fichier ou une fonction locale introuvables
// laissent leur pointeur nul, et un intervalle de lignes vide.
static Cible cibleDe(Interpreteur& it, std::string texte, std::string nom = std::string()) {
    Cible c;
    const std::size_t chevron = texte.find('>');
    if (chevron != std::string::npos) {
        nom = texte.substr(chevron + 1);
        texte.resize(chevron);
    }
    c.fichier = texte;
    c.principale = fichierDuPoint(it, texte);
    if (nom.empty()) return c;
    c.debut = 1;
    c.fin = 0;
    if (!c.principale) return c;
    const auto& voisines = c.principale->voisines;
    const auto v = voisines.find(nom);
    if (nom == c.principale->nom) c.locale = c.principale;
    else if (v != voisines.end()) c.locale = v->second.lock();
    if (!c.locale) return c;
    c.debut = c.locale->ligne;
    c.fin = std::numeric_limits<int>::max();
    const auto borner = [&](const std::shared_ptr<FonctionUtilisateur>& f) {
        if (f && f->ligne > c.debut) c.fin = std::min(c.fin, f->ligne - 1);
    };
    borner(c.principale);
    for (const auto& kv : voisines) borner(kv.second.lock());
    return c;
}

static int premiereLigne(const FonctionUtilisateur& f) {
    if (f.corps)
        for (const auto& n : f.corps->enfants)
            if (n && n->ligne > 0) return n->ligne;
    return 0;
}

// Les points d'une structure rendue par dbstatus.
static void reposer(Interpreteur& it, const Valeur& b) {
    for (std::size_t k = 0; k < b.nelem(); ++k) {
        const std::string cond = b.aChamp("cond") ? b.champ("cond", k).versTexte() : "";
        if (!cond.empty()) {
            std::vector<Valeur> mots;
            std::istringstream coupe(cond);
            for (std::string mot; coupe >> mot;) mots.push_back(Valeur::texte(mot));
            std::string rien;
            ArretSi& si = conditionNommee(it, mots, 0, rien, "dbstop");
            const Valeur ids = b.aChamp("identifier") ? b.champ("identifier", k) : Valeur();
            if (ids.cellules.empty()) si.tous = true;
            for (const Valeur& id : ids.cellules)
                if (!si.vise(id.versTexte())) si.identifiants.push_back(id.versTexte());
            continue;
        }
        const std::string nom = b.champ("name", k).versTexte();
        const std::string chemin = b.aChamp("file") ? b.champ("file", k).versTexte() : "";
        const Valeur lignes = b.champ("line", k);
        const Valeur conditions = b.aChamp("expression") ? b.champ("expression", k) : Valeur();
        for (std::size_t i = 0; i < lignes.nelem(); ++i)
            it.debogueur.poser(nom, (int)lignes.re[i],
                               i < conditions.cellules.size() ? conditions.cellules[i].versTexte()
                                                              : std::string(),
                               chemin);
    }
}

// dbstop in f [at n] [if expression] ; dbstop if condition [id] ; dbstop(b).
FONCTION(fnDbstop) {
    INUTILISE
    exigerArguments(args, 1, 0, "dbstop");
    if (args[0].estStructure()) {
        reposer(it, args[0]);
        return {};
    }
    std::string premier = args[0].versTexte();
    if (premier == "if") {
        std::string identifiant;
        ArretSi& si = conditionNommee(it, args, 1, identifiant, "dbstop");
        if (identifiant.empty()) si.tous = true;
        else if (std::find(si.identifiants.begin(), si.identifiants.end(), identifiant) ==
                 si.identifiants.end())
            si.identifiants.push_back(identifiant);
        return {};
    }
    // dbstop('in','f','at',12) ou dbstop('f', 12)
    std::string fichier;
    int ligne = 0;
    std::string condition, locale;
    for (std::size_t k = 0; k < args.size(); ++k) {
        std::string a = args[k].estNumerique() ? std::string() : args[k].versTexte();
        if (a == "in" && k + 1 < args.size()) {
            fichier = args[++k].versTexte();
        } else if (a == "at" && k + 1 < args.size()) {
            lieu(args[++k], ligne, locale, "dbstop");
        } else if (a == "if" && k + 1 < args.size()) {
            condition = reste(args, k + 1);
            break;
        } else if (args[k].estNumerique() || (!fichier.empty() && texteDeChiffres(args[k]))) {
            ligne = numeroDeLigne(args[k], "dbstop");
        } else if (fichier.empty()) {
            fichier = a;
        }
    }
    if (fichier.empty())
        erreur("MATLAB:dbstop:InvalidInput", "Specify the file where the breakpoint goes.");
    if (fichier.find('>') != std::string::npos && (ligne > 0 || !locale.empty()))
        erreur("MATLAB:dbstop:InvalidInput",
               "You cannot specify a location with a local function name.");
    const Cible c = cibleDe(it, fichier, locale);
    if (ligne == 0) {
        // « sets a breakpoint at the first executable line in file »
        const auto& visee = c.debut == 0 ? c.principale : c.locale;
        ligne = visee ? premiereLigne(*visee) : 0;
        if (ligne == 0)
            erreur("MATLAB:dbstop:InvalidInput",
                   "No executable line found in '" + fichier +
                       (locale.empty() ? "" : ">" + locale) + "'.");
    }
    it.debogueur.poser(c.fichier, ligne, condition,
                       c.principale ? c.principale->fichier : std::string());
    return {};
}

// dbclear all ; dbclear in f [at n] ; dbclear if condition [id].
FONCTION(fnDbclear) {
    INUTILISE
    if (args.empty() || args[0].versTexte() == "all") {
        it.debogueur.toutRetirer();
        return {};
    }
    if (args[0].versTexte() == "if") {
        std::string identifiant;
        ArretSi& si = conditionNommee(it, args, 1, identifiant, "dbclear");
        auto& ids = si.identifiants;
        if (identifiant.empty()) si = ArretSi();
        else ids.erase(std::remove(ids.begin(), ids.end(), identifiant), ids.end());
        return {};
    }
    std::string fichier, locale;
    int ligne = 0;
    for (std::size_t k = 0; k < args.size(); ++k) {
        if (args[k].estNumerique() || (!fichier.empty() && texteDeChiffres(args[k])))
            ligne = numeroDeLigne(args[k], "dbclear");
        else if (args[k].versTexte() == "in" && k + 1 < args.size())
            fichier = args[++k].versTexte();
        else if (args[k].versTexte() == "at" && k + 1 < args.size())
            lieu(args[++k], ligne, locale, "dbclear");
        else if (fichier.empty())
            fichier = args[k].versTexte();
    }
    if (ligne > 0) {
        it.debogueur.retirer(fichier.substr(0, fichier.find('>')), ligne);
    } else if (locale.empty() && fichier.find('>') == std::string::npos) {
        it.debogueur.retirer(fichier, 0);
    } else {
        const Cible c = cibleDe(it, fichier, locale);
        it.debogueur.retirerEntre(c.fichier, c.debut, c.fin);
    }
    return {};
}

// dbstatus [f] [-completenames] : un élément par fichier — « line : vector of
// breakpoint line numbers » —, puis un par condition.
FONCTION(fnDbstatus) {
    std::string seul;
    int debut = 0, fin = std::numeric_limits<int>::max();
    bool complets = false;
    for (const auto& a : args) {
        const std::string t = a.versTexte();
        if (t == "-completenames") {
            complets = true;
        } else if (t.find('>') == std::string::npos) {
            seul = std::filesystem::path(t).stem().string();
        } else {
            const Cible c = cibleDe(it, t);
            seul = std::filesystem::path(c.fichier).stem().string();
            debut = c.debut;
            fin = c.fin;
        }
    }
    std::vector<std::vector<PointArret>> fichiers;
    for (const auto& p : it.debogueur.points) {
        if (!seul.empty() && (p.fichier != seul || p.ligne < debut || p.ligne > fin)) continue;
        auto groupe = std::find_if(fichiers.begin(), fichiers.end(),
                                   [&](const auto& g) { return g[0].fichier == p.fichier; });
        if (groupe == fichiers.end()) fichiers.push_back({p});
        else groupe->push_back(p);
    }
    for (auto& g : fichiers)
        std::stable_sort(g.begin(), g.end(),
                         [](const PointArret& a, const PointArret& b) { return a.ligne < b.ligne; });
    // Une condition sans identifiant et la même avec des identifiants sont
    // deux arrêts : l'un ne contient pas l'autre dans la structure.
    struct Condition {
        const char* nom;
        std::vector<std::string> identifiants;
    };
    std::vector<Condition> conditions;
    if (seul.empty()) {
        const Debogueur& d = it.debogueur;
        const std::pair<const char*, const ArretSi*> toutes[] = {
            {"error", &d.erreurs}, {"caught error", &d.erreursAttrapees},
            {"warning", &d.avertissements}};
        for (const auto& c : toutes) {
            if (c.second->tous) conditions.push_back({c.first, {}});
            if (!c.second->identifiants.empty())
                conditions.push_back({c.first, c.second->identifiants});
        }
    }
    const auto nomDe = [&](const PointArret& p) {
        return complets && !p.chemin.empty() ? p.chemin + ">" + p.fichier : p.fichier;
    };
    if (nargout == 0) {
        std::ostream& s = it.sortie();
        for (const auto& g : fichiers) {
            s << (g.size() > 1 ? "Breakpoints for " : "Breakpoint for ") << nomDe(g[0])
              << (g.size() > 1 ? " are on lines  " : " is on line ");
            for (std::size_t k = 0; k < g.size(); ++k) s << (k ? ", " : "") << g[k].ligne;
            s << ".\n";
        }
        for (const auto& c : conditions) {
            if (c.identifiants.empty()) s << "Stop if " << c.nom << ".\n";
            for (const auto& id : c.identifiants) s << "Stop if " << c.nom << " " << id << ".\n";
        }
        return {};
    }
    const std::size_t total = fichiers.size() + conditions.size();
    Valeur s = Valeur::structureVide();
    s.dims = {(int)total, 1};   // « returned as a m-by-1 structure »
    s.st = std::make_shared<ChampsStructure>();
    s.st->ordre = {"name", "file", "line", "anonymous", "expression", "cond", "identifier"};
    for (const auto& nom : s.st->ordre)
        s.st->champs[nom] = std::vector<Valeur>(total, Valeur::vide());
    auto& champs = s.st->champs;
    for (std::size_t k = 0; k < total; ++k) {
        champs["name"][k] = champs["file"][k] = champs["cond"][k] = Valeur::texte("");
        champs["expression"][k] = champs["identifier"][k] = Valeur::celluleDims({0, 0});
        if (k < fichiers.size()) {
            const auto& g = fichiers[k];
            Valeur lignes = Valeur::matrice(1, (int)g.size()), anonymes = lignes;
            std::vector<Valeur> textes;
            for (std::size_t i = 0; i < g.size(); ++i) {
                lignes.re[i] = g[i].ligne;
                textes.push_back(Valeur::texte(g[i].condition));
            }
            champs["name"][k] = Valeur::texte(nomDe(g[0]));
            champs["file"][k] = Valeur::texte(g[0].chemin);
            champs["line"][k] = lignes;
            champs["anonymous"][k] = anonymes;
            champs["expression"][k] = Valeur::celluleLigne(textes);
        } else {
            const Condition& c = conditions[k - fichiers.size()];
            std::vector<Valeur> ids;
            for (const auto& id : c.identifiants) ids.push_back(Valeur::texte(id));
            champs["cond"][k] = Valeur::texte(c.nom);
            if (!ids.empty()) champs["identifier"][k] = Valeur::celluleLigne(ids);
        }
    }
    return {s};
}

// dbstep, dbstep n, dbstep in, dbstep out.
FONCTION(fnDbstep) {
    INUTILISE
    Debogueur& d = it.debogueur;
    std::string mode = args.empty() ? std::string() : args[0].versTexte();
    d.pasRestants = 0;
    if (mode == "in") {
        d.action = ActionDebogueur::EntrerDedans;
    } else if (mode == "out") {
        d.action = ActionDebogueur::SortirDe;
    } else {
        if (!args.empty()) d.pasRestants = numeroDeLigne(args[0], "dbstep");
        d.action = ActionDebogueur::PasAPas;
    }
    d.hauteurPause = (int)it.cadres.size();
    d.reprise = true;
    return {};
}

FONCTION(fnDbcont) {
    INUTILISE
    it.debogueur.action = ActionDebogueur::Continuer;
    it.debogueur.reprise = true;
    return {};
}

FONCTION(fnDbquit) {
    INUTILISE
    it.debogueur.action = ActionDebogueur::Quitter;
    it.debogueur.reprise = true;
    return {};
}

FONCTION(fnDbstack) {
    // « dbstack(n) omits the first n stack frames » ; '-completenames' ne
    // change rien ici, où les chemins sont toujours entiers.
    std::size_t omis = 0;
    for (const Valeur& a : args) {
        if (a.estTexte() || (a.estChaine() && a.nelem() == 1)) {
            if (a.versTexte() != "-completenames")
                throw ErreurMatlab("MatLibre:dbstack:option", "Unknown option '" + a.versTexte() +
                                                                  "'. Use '-completenames'.");
            continue;
        }
        const double n = a.estNumerique() && a.nelem() == 1 ? a.scal() : -1;
        if (!(n >= 0) || n != std::floor(n))
            throw ErreurMatlab("MatLibre:dbstack:nombre",
                               "Number of frames to omit must be a nonnegative integer.");
        omis = n > 1e9 ? it.cadres.size() : static_cast<std::size_t>(n);
    }
    // La pile d'exécution que tient l'interpréteur pour ses messages
    // d'erreur : le cadre le plus récent d'abord, chacun avec la ligne où
    // il en est — celle de l'appel, pour les appelants. La ligne venait du
    // débogueur, et valait 0 hors de lui.
    std::vector<CadreErreur> cadres;
    for (std::size_t k = it.cadres.size(); k-- > 0;)
        if (!it.cadres[k].nom.empty()) cadres.push_back(it.cadres[k]);
    // En pause (K>>), les commandes tapées passent par le cadre arrêté : sa
    // ligne est celle de l'arrêt, que le débogueur a retenue.
    if (!cadres.empty() && it.debogueur.enPause) cadres[0].ligne = it.debogueur.ligneCourante;
    cadres.erase(cadres.begin(), cadres.begin() + std::min(omis, cadres.size()));
    if (nargout == 0) {
        for (const CadreErreur& c : cadres)
            it.sortie() << "In " << c.nom << " (line " << c.ligne << ")\n";
        return {};
    }
    Valeur s = Valeur::structureVide();
    s.st = std::make_shared<ChampsStructure>();
    s.st->ordre = {"file", "name", "line"};
    const std::size_t n = cadres.size();
    s.dims = {(int)n, 1};   // « an m-by-1 structure »
    for (const auto& nom : s.st->ordre)
        s.st->champs[nom] = std::vector<Valeur>(n, Valeur::vide());
    for (std::size_t k = 0; k < n; ++k) {
        s.st->champs["file"][k] = Valeur::texte(cadres[k].fichier);
        s.st->champs["name"][k] = Valeur::texte(cadres[k].nom);
        s.st->champs["line"][k] = Valeur::scalaire(cadres[k].ligne);
    }
    // L'espace de travail courant est toujours celui où l'exécution se
    // trouve : il n'y a pas de dbup.
    return {s, Valeur::scalaire(1)};
}

// keyboard : rend la main à l'utilisateur au milieu d'un programme.
FONCTION(fnKeyboard) {
    INUTILISE
    if (!it.crochetArret) {
        it.sortie() << "K>> (keyboard : pas de console attachee, on continue)\n";
        return {};
    }
    it.arreterIci();
    return {};
}

}  // namespace

void enregistrerDeboguage(Interpreteur& it) {
    it.enregistrer("profile", fnProfile, "deboguage",
                   "profile  Profileur : on, off, clear, info, viewer.");
    it.enregistrer("matlibre_profil_lignes", fnProfileLignes, "deboguage",
                   "matlibre_profil_lignes  Passages ligne a ligne d'une fonction.");
    it.enregistrer("dbstop", fnDbstop, "deboguage", "dbstop  Pose un point d'arret.");
    it.enregistrer("dbclear", fnDbclear, "deboguage", "dbclear  Retire un point d'arret.");
    it.enregistrer("dbstatus", fnDbstatus, "deboguage", "dbstatus  Liste les points d'arret.");
    it.enregistrer("dbstep", fnDbstep, "deboguage", "dbstep  Avance d'une instruction.");
    it.enregistrer("dbcont", fnDbcont, "deboguage", "dbcont  Reprend l'execution.");
    it.enregistrer("dbquit", fnDbquit, "deboguage", "dbquit  Abandonne l'execution.");
    it.enregistrer("dbstack", fnDbstack, "deboguage", "dbstack  Pile des appels.");
    it.enregistrer("keyboard", fnKeyboard, "deboguage",
                   "keyboard  Rend la main a l'utilisateur.");
}

}  // namespace matlibre
