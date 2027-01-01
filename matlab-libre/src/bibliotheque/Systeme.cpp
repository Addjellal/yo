// Systeme.cpp — environnement, fichiers, chemin de recherche, aide.
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <random>
#include <mutex>
#include <cstdio>
#ifndef _WIN32
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
// _NSGetExecutablePath, pour le chemin de l'interpréteur (fnExecutable) :
// macOS n'a pas /proc.
#include <mach-o/dyld.h>
#endif
#else
// GetModuleFileNameA, pour le chemin de l'interpréteur (fnExecutable).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/DossierCourant.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Parallele.h"
#include "matlibre/Operations.h"
#include "matlibre/Version.h"

namespace fs = std::filesystem;

namespace matlibre {

std::string aideDepuisSource(const std::string& source);

namespace {

int identifiantProcessus() {
#ifdef _WIN32
    return 0;
#else
    return (int)::getpid();
#endif
}

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

FONCTION(fnPwd) {
    INUTILISE
    std::error_code ec;
    return {Valeur::texte(fs::current_path(ec).string())};
}

FONCTION(fnCd) {
    INUTILISE
    std::error_code ec;
    std::string avant = fs::current_path(ec).string();
    if (args.empty()) return {Valeur::texte(avant)};
    changerDossierCourant(args[0].versTexte(), ec);
    if (ec) erreur("MATLAB:cd:NonExistentDirectory",
                   "Unable to change to directory '" + args[0].versTexte() + "'.");
    // Avec une sortie, cd rend le dossier d'où l'on vient : c'est ce qui
    // permet d'y revenir sans l'avoir noté d'avance.
    if (nargout >= 1) return {Valeur::texte(avant)};
    return {};
}

// Un motif de dir : « * » vaut n'importe quelle suite de caractères, y
// compris vide, autant de fois qu'il apparaît.
bool correspondMotif(const std::string& nom, const std::string& motif) {
    std::size_t n = 0, m = 0, etoile = std::string::npos, reprise = 0;
    while (n < nom.size()) {
        if (m < motif.size() && motif[m] == '*') {
            etoile = m++;
            reprise = n;
        } else if (m < motif.size() && motif[m] == nom[n]) {
            ++m;
            ++n;
        } else if (etoile != std::string::npos) {
            m = etoile + 1;
            n = ++reprise;
        } else {
            return false;
        }
    }
    while (m < motif.size() && motif[m] == '*') ++m;
    return m == motif.size();
}

// Une entrée de dir, avec les champs de MATLAB : name, folder, date,
// bytes, isdir, datenum (l'heure locale de la dernière écriture).
Valeur entreeDir(const std::string& nom, const fs::path& dossier, const fs::path& chemin) {
    std::error_code ec;
    bool repertoire = fs::is_directory(chemin, ec);
    Valeur s = Valeur::structureVide();
    s.poserChamp("name", Valeur::texte(nom));
    // « . » normalisé laisse une barre finale, que le champ n'a pas.
    fs::path complet = fs::absolute(dossier, ec).lexically_normal();
    if (!complet.has_filename() && complet.has_relative_path()) complet = complet.parent_path();
    s.poserChamp("folder", Valeur::texte(complet.string()));
    double jours = 0;
    std::string date;
    auto ecriture = fs::last_write_time(chemin, ec);
    if (!ec) {
        auto systeme = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            ecriture - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
        std::time_t t = std::chrono::system_clock::to_time_t(systeme);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &t);
#else
        localtime_r(&t, &local);
#endif
        static const char* mois[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                     "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        date = formater("%02d-%s-%04d %02d:%02d:%02d", local.tm_mday, mois[local.tm_mon],
                        local.tm_year + 1900, local.tm_hour, local.tm_min, local.tm_sec);
        // datenum : 719529 est le 1er janvier 1970, et l'heure locale compte.
        std::tm utc{};
#ifdef _WIN32
        gmtime_s(&utc, &t);
#else
        gmtime_r(&t, &utc);
#endif
        utc.tm_isdst = local.tm_isdst;
        double decalage = std::difftime(std::mktime(&local), std::mktime(&utc));
        jours = 719529.0 + ((double)t + decalage) / 86400.0;
    }
    s.poserChamp("date", Valeur::texte(date));
    std::error_code e2;
    double octets = (!repertoire && fs::is_regular_file(chemin, e2)) ? (double)fs::file_size(chemin, e2)
                                                                       : 0.0;
    s.poserChamp("bytes", Valeur::scalaire(octets));
    s.poserChamp("isdir", Valeur::booleen(repertoire));
    s.poserChamp("datenum", Valeur::scalaire(jours));
    return s;
}

// Les entrées d'un dossier qui répondent au filtre, « . » et « .. »
// compris quand il les admet — un dossier nu, « * » —, comme MATLAB.
void listerDossier(const fs::path& dossier, const std::string& filtre,
                   std::vector<Valeur>& entrees) {
    std::error_code ec;
    std::vector<Valeur> ici;
    for (const char* point : {".", ".."})
        if (filtre.empty() || correspondMotif(point, filtre))
            ici.push_back(entreeDir(point, dossier, dossier / point));
    for (const auto& e : fs::directory_iterator(dossier, ec)) {
        std::string nom = e.path().filename().string();
        if (!filtre.empty() && !correspondMotif(nom, filtre)) continue;
        ici.push_back(entreeDir(nom, dossier, e.path()));
    }
    std::sort(ici.begin(), ici.end(), [](const Valeur& a, const Valeur& b) {
        return a.champ("name").versTexte() < b.champ("name").versTexte();
    });
    entrees.insert(entrees.end(), ici.begin(), ici.end());
}

// « dossier/ ** /filtre » : le dossier, puis chacun de ses sous-dossiers,
// à toute profondeur, dans l'ordre alphabétique.
void listerRecursif(const fs::path& dossier, const std::string& filtre,
                    std::vector<Valeur>& entrees) {
    listerDossier(dossier, filtre, entrees);
    std::error_code ec;
    std::vector<fs::path> sous;
    for (const auto& e : fs::directory_iterator(dossier, ec))
        if (e.is_directory(ec) && !e.is_symlink(ec)) sous.push_back(e.path());
    std::sort(sous.begin(), sous.end());
    for (const auto& d : sous) listerRecursif(d, filtre, entrees);
}

FONCTION(fnDir) {
    INUTILISE
    std::string motif = args.empty() ? "." : args[0].versTexte();
    std::vector<Valeur> entrees;
    std::error_code ec;
    // « ** » : la recherche récursive de MATLAB, « dossier/ ** /*.m ».
    std::size_t double_etoile = motif.find("**");
    if (double_etoile != std::string::npos) {
        std::string avant = motif.substr(0, double_etoile);
        std::string apres = motif.substr(double_etoile + 2);
        while (!apres.empty() && (apres[0] == '/' || apres[0] == '\\')) apres.erase(0, 1);
        if (apres.find('/') != std::string::npos || apres.find('\\') != std::string::npos ||
            apres.find("**") != std::string::npos)
            erreur("MatLibre:dir:Motif",
                   "MatLibre ne prend « ** » que suivi d'un nom de fichier : dossier/ ** /*.m.");
        fs::path base = avant.empty() ? fs::path(".") : fs::path(avant);
        if (fs::is_directory(base, ec)) listerRecursif(base, apres, entrees);
    } else {
        fs::path base = motif;
        std::string filtre;
        if (!fs::is_directory(base, ec)) {
            filtre = base.filename().string();
            base = base.parent_path();
            if (base.empty()) base = ".";
        }
        if (fs::is_directory(base, ec)) listerDossier(base, filtre, entrees);
    }
    if (nargout == 0 && !entrees.empty()) {
        for (const auto& e : entrees) it.sortie() << e.champ("name").versTexte() << "\n";
        return {};
    }
    if (entrees.empty()) return {Valeur::videClasse(Classe::Structure)};
    return {concatener(entrees, 0)};
}

FONCTION(fnLs) {
    INUTILISE
    std::vector<Valeur> a = args;
    auto r = fnDir(it, a, 1);
    if (r.empty() || !r[0].estStructure()) return {Valeur::texte("")};
    std::string s;
    for (std::size_t k = 0; k < r[0].nelem(); ++k) {
        std::string nom = r[0].champ("name", k).versTexte();
        if (nom == "." || nom == "..") continue;   // le ls d'Unix ne les montre pas
        s += nom + "\n";
    }
    if (nargout == 0) {
        it.sortie() << s;
        return {};
    }
    return {Valeur::texte(s)};
}

// Ce que rendent mkdir et rmdir : l'état, le message et son identifiant ;
// sans sortie demandée, l'échec est une erreur.
std::vector<Valeur> compteRendu(int nargout, bool fait, const std::string& message,
                                const std::string& identifiant) {
    if (nargout == 0) {
        if (!fait) erreur(identifiant, message);
        return {};
    }
    return {Valeur::booleen(fait), Valeur::texte(message), Valeur::texte(identifiant)};
}

// « If folderName exists, MATLAB issues a warning » ; avec des sorties, le
// message y vient à la place, et l'état reste vrai.
FONCTION(fnMkdir) {
    exigerArguments(args, 1, 2, "mkdir");
    fs::path dossier(args[0].versTexte());
    if (args.size() > 1) dossier /= args[1].versTexte();
    std::error_code ec;
    if (fs::is_directory(dossier, ec)) {
        const std::string message = "Directory already exists.";
        const std::string identifiant = "MATLAB:MKDIR:DirectoryExists";
        if (nargout == 0) it.avertir(message, identifiant);
        return compteRendu(nargout, true, message, identifiant);
    }
    fs::create_directories(dossier, ec);
    std::error_code absent;   // sans lui, un nom trop long lèverait une erreur
    if (!fs::is_directory(dossier, absent)) {
        const std::string raison = ec ? ": " + ec.message() : std::string();
        return compteRendu(nargout, false,
                           "Unable to create the folder '" + dossier.string() + "'" + raison + ".",
                           "MATLAB:MKDIR:OSError");
    }
    return compteRendu(nargout, true, "", "");
}

FONCTION(fnRmdir) {
    INUTILISE
    exigerArguments(args, 1, 2, "rmdir");
    const std::string dossier = args[0].versTexte();
    const bool recursif = args.size() > 1 && args[1].versTexte() == "s";
    std::error_code ec;
    if (!fs::is_directory(dossier, ec))
        return compteRendu(nargout, false, "'" + dossier + "' is not a folder.",
                           "MATLAB:RMDIR:NotADirectory");
    if (recursif) fs::remove_all(dossier, ec);
    else fs::remove(dossier, ec);
    Interpreteur::signalerFichiersChanges();
    if (ec) {
        std::string message = "Unable to remove '" + dossier + "'";
        if (!recursif)
            message += ". The folder must be empty, or the \"s\" flag given.";
        else
            message += ": " + ec.message() + ".";
        return compteRendu(nargout, false, message, "MATLAB:RMDIR:DirectoryNotRemoved");
    }
    return compteRendu(nargout, true, "", "");
}

FONCTION(fnDelete) {
    INUTILISE
    for (const auto& a : args) {
        // delete(pool) ferme le pool de travailleurs ; delete('f.txt')
        // supprime un fichier. C'est le type de l'argument qui tranche.
        if (a.estStructure() && a.aChamp("NumWorkers")) {
            definirTaillePool(0);
            continue;
        }
        // Une poignee graphique se supprime du trace. Sans ce cas, le
        // nom de l'objet partait a FS::REMOVE, qui ne trouvait rien et
        // se taisait : « delete(h) » ne faisait rien du tout.
        if (crochetSupprimerGraphique && crochetSupprimerGraphique(it, a)) continue;
        if (supprimerMinuteries(it, a)) continue;
        // Un objet « handle » sans méthode delete.
        if (a.tableauPoignees()) {
            for (const auto& e : a.cellules) it.appeler("delete", {e}, 0);
            continue;
        }
        if (a.classe == Classe::Objet && a.poigneeObjet && a.st) {
            if (a.st->suppression == ChampsStructure::Suppression::Non && crochetDestruction)
                crochetDestruction(it, a);
            a.st->suppression = ChampsStructure::Suppression::Faite;
            continue;
        }
        std::error_code ec;
        fs::remove(a.versTexte(), ec);
        Interpreteur::signalerFichiersChanges();
    }
    return {};
}

// isvalid(H) : un tableau logique, vrai pour chaque objet « handle » que
// rien n'a supprimé.
FONCTION(fnIsvalid) {
    INUTILISE
    exigerArguments(args, 1, 1, "isvalid");
    const Valeur& h = args[0];
    if (h.classe != Classe::Objet)
        erreur("MATLAB:UndefinedFunction", "Undefined function 'isvalid' for input arguments of "
                                           "type '" + std::string(h.classeNom()) + "'.");
    if (it.estCarte(h)) return {Valeur::booleen(true)};
    const auto def = it.classeDefinie(h.nomObjet);
    if (!h.poigneeObjet && !(def && def->poignee)) return it.appeler("isgraphics", {h}, 1);
    Valeur r = Valeur::matriceDims(h.dims, 0.0);
    r.classe = Classe::Logique;
    for (std::size_t k = 0; k < r.nelem(); ++k) {
        const Valeur& e = h.poigneeA(k);
        r.re[k] = e.st && e.st->suppression == ChampsStructure::Suppression::Non ? 1.0 : 0.0;
    }
    return {r};
}

FONCTION(fnCopyfile) {
    INUTILISE
    exigerArguments(args, 2, 3, "copyfile");
    std::error_code ec;
    fs::copy(args[0].versTexte(), args[1].versTexte(),
             fs::copy_options::overwrite_existing | fs::copy_options::recursive, ec);
    Interpreteur::signalerFichiersChanges();
    return {Valeur::booleen(!ec)};
}

FONCTION(fnMovefile) {
    INUTILISE
    exigerArguments(args, 2, 3, "movefile");
    std::error_code ec;
    fs::rename(args[0].versTexte(), args[1].versTexte(), ec);
    Interpreteur::signalerFichiersChanges();
    return {Valeur::booleen(!ec)};
}

// Un chemin de ses morceaux. « fullfile inserts platform-dependent file
// separators where necessary », « collapses inner repeated file separators
// unless they appear at the beginning » et les dossiers « . », « unless they
// appear at the end » ; « .. » reste, et les séparateurs des bouts aussi.
// Sous Windows, « / » devient « \ » (page « fullfile »).
static std::string assemblerChemin(const std::vector<std::string>& morceaux) {
#ifdef _WIN32
    const char barre = '\\';
#else
    const char barre = '/';
#endif
    std::string chemin;
    for (std::string m : morceaux) {
        if (m.empty()) continue;
        if (barre == '\\') std::replace(m.begin(), m.end(), '/', barre);
        if (!chemin.empty() && chemin.back() != barre && m.front() != barre) chemin += barre;
        chemin += m;
    }
    std::size_t tete = 0;
    while (tete < chemin.size() && chemin[tete] == barre) ++tete;
    std::string net = chemin.substr(0, tete);
    for (std::size_t k = tete; k < chemin.size(); ++k) {
        const bool coupe = !net.empty() && net.back() == barre;
        if (coupe && chemin[k] == barre) continue;
        if (coupe && chemin[k] == '.' && k + 1 < chemin.size() && chemin[k + 1] == barre) {
            ++k;
            continue;
        }
        net += chemin[k];
    }
    return net;
}

// « If any input argument is a string array, f is a string array. Otherwise,
// if any input argument is a cell array of character vectors, f is a cell
// array » ; « any nonscalar cell arrays and nonscalar strings must be of the
// same size », et donnent la leur au résultat.
FONCTION(fnFullfile) {
    INUTILISE
    if (args.empty()) erreur("MATLAB:minrhs", "Not enough input arguments.");
    bool chaines = false, cellules = false;
    const Valeur* modele = nullptr;
    for (const Valeur& a : args) {
        const bool cellule = a.classe == Classe::Cellule;
        chaines = chaines || a.estChaine();
        cellules = cellules || cellule;
        if (cellule)
            for (const Valeur& c : a.cellules) chaines = chaines || c.estChaine();
        if (!(cellule || a.estChaine()) || a.estScalaire()) continue;
        if (modele && modele->dims != a.dims)
            erreur("MatLibre:fullfile:taille",
                   "Nonscalar cell arrays and nonscalar strings must be the same size.");
        modele = &a;
    }
    const std::size_t n = modele ? modele->nelem() : 1;
    std::vector<std::string> chemins(n), morceaux(args.size());
    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < args.size(); ++i) {
            const Valeur& a = args[i];
            const std::size_t rang = a.estScalaire() ? 0 : k;
            morceaux[i] = a.classe == Classe::Cellule ? a.cellules[rang].versTexte()
                          : a.estChaine()             ? a.chaines[rang]
                                                      : a.versTexte();
        }
        chemins[k] = assemblerChemin(morceaux);
    }
    const Dims dims = modele ? modele->dims : Dims{1, 1};
    if (chaines) {
        Valeur r = Valeur::chaine("");
        r.dims = dims;
        r.chaines.assign(chemins.begin(), chemins.end());
        return {r};
    }
    if (!cellules) return {Valeur::texte(chemins[0])};
    Valeur r = Valeur::celluleDims(dims);
    for (std::size_t k = 0; k < n; ++k) r.cellules[k] = Valeur::texte(chemins[k]);
    return {r};
}

FONCTION(fnFileparts) {
    INUTILISE
    exigerArguments(args, 1, 1, "fileparts");
    fs::path p = args[0].versTexte();
    std::string dossier = p.parent_path().string();
    std::string nom = p.stem().string();
    std::string extension = p.extension().string();
    if (nargout <= 1) return {Valeur::texte(dossier)};
    if (nargout == 2) return {Valeur::texte(dossier), Valeur::texte(nom)};
    return {Valeur::texte(dossier), Valeur::texte(nom), Valeur::texte(extension)};
}

FONCTION(fnFilesep) {
    INUTILISE
#ifdef _WIN32
    return {Valeur::texte("\\")};
#else
    return {Valeur::texte("/")};
#endif
}

FONCTION(fnPathsep) {
    INUTILISE
#ifdef _WIN32
    return {Valeur::texte(";")};
#else
    return {Valeur::texte(":")};
#endif
}

// Le dossier temporaire, terminé par un séparateur comme dans MATLAB
// (« /tmp/ ») : « [tempdir 'f.csv'] » est l'usage, et sans le séparateur
// il désignait /tmpf.csv, à la racine du disque — un fichier que seul
// l'administrateur peut y écrire.
FONCTION(fnTempdir) {
    INUTILISE
    std::error_code ec;
    std::string dossier = fs::temp_directory_path(ec).string();
    if (dossier.empty()) dossier = ".";
    const char separateur = (char)fs::path::preferred_separator;
    if (dossier.back() != '/' && dossier.back() != separateur) dossier += separateur;
    return {Valeur::texte(dossier)};
}

// Un nom tiré au hasard, « tp » puis un identifiant à la façon de MATLAB.
// Le nom d'avant, « matlibre_<processus>_<compteur> », se devinait : un
// autre utilisateur de la machine pouvait poser d'avance, sous ce nom, un
// lien symbolique vers l'un de vos fichiers, que websave aurait écrasé.
// Le compteur, un int statique, était de plus incrémenté sans verrou par
// les fils d'un parfor, et deux travailleurs pouvaient recevoir le même
// nom. TEMPNAME(DOSSIER) place le nom dans DOSSIER, qui était ignoré.
std::string nomAuHasard() {
    static std::mutex verrou;
    static std::mt19937_64 alea = [] {
        std::random_device source;
        std::seed_seq graine{source(), source(), source(), source(),
                             (unsigned)std::chrono::steady_clock::now()
                                 .time_since_epoch().count()};
        return std::mt19937_64(graine);
    }();
    unsigned long long a, b;
    {
        std::lock_guard<std::mutex> garde(verrou);
        a = alea();
        b = alea();
    }
    return formater("tp%08llx_%04llx_%04llx_%04llx_%012llx", a >> 32, (a >> 16) & 0xFFFFull,
                    a & 0xFFFFull, b >> 48, b & 0xFFFFFFFFFFFFull);
}

FONCTION(fnTempname) {
    INUTILISE
    exigerArguments(args, 0, 1, "tempname");
    std::error_code ec;
    fs::path dossier = args.empty() ? fs::temp_directory_path(ec)
                                    : fs::path(args[0].versTexte());
    return {Valeur::texte((dossier / nomAuHasard()).string())};
}

// Un dossier temporaire neuf que seul l'utilisateur peut ouvrir (0700) :
// ce qu'on y pose — le corps d'un envoi, la réponse à une requête
// authentifiée — n'est lisible d'aucun autre, quels que soient les droits
// que umask donne au fichier. Les droits viennent à la création et non
// après, et un nom déjà pris est refusé. Sous Windows, le dossier
// temporaire est déjà celui de l'utilisateur.
FONCTION(fnDossierPrive) {
    INUTILISE
    exigerArguments(args, 0, 0, "matlibre_dossier_prive");
    std::error_code ec;
    const fs::path parent = fs::temp_directory_path(ec);
    for (int essai = 0; essai < 8 && !ec; ++essai) {
        const fs::path chemin = parent / nomAuHasard();
#ifdef _WIN32
        if (fs::create_directory(chemin, ec)) return {Valeur::texte(chemin.string())};
#else
        if (::mkdir(chemin.c_str(), 0700) == 0) return {Valeur::texte(chemin.string())};
        if (errno != EEXIST) ec.assign(errno, std::generic_category());
#endif
    }
    erreur("MATLAB:MKDIR:OSError", "Unable to create a temporary folder: " + ec.message());
}

FONCTION(fnGetenv) {
    INUTILISE
    exigerArguments(args, 1, 1, "getenv");
    const char* v = std::getenv(args[0].versTexte().c_str());
    return {Valeur::texte(v ? v : "")};
}

// Donne VALEUR à la variable NOM, ou l'efface si VALEUR est nul.
void poserVariable(const std::string& nom, const char* valeur) {
    // Windows n'a pas setenv : _putenv_s fait la meme chose, et sans lui
    // l'appel etait un silencieux coup d'epee dans l'eau. Une valeur vide y
    // efface la variable (« this syntax is equivalent to removing the
    // variable », page setenv).
#ifdef _WIN32
    _putenv_s(nom.c_str(), valeur ? valeur : "");
#else
    if (valeur)
        ::setenv(nom.c_str(), valeur, 1);
    else
        ::unsetenv(nom.c_str());
#endif
}

// Les noms d'un argument : un texte, un tableau de chaînes, une cellule de
// textes ; FORME en a les dimensions.
std::vector<std::string> nomsVariables(const Valeur& v, const char* fonction, Dims& forme) {
    if (v.classe == Classe::Caractere) {
        forme = {1, 1};
        return {v.versTexte()};
    }
    std::vector<std::string> noms;
    forme = v.dims;
    if (v.classe == Classe::Chaine) {
        noms = v.chaines;
    } else if (v.classe == Classe::Cellule) {
        for (const auto& c : v.cellules) noms.push_back(c.versTexte());
    } else {
        erreur(std::string("MATLAB:") + fonction + ":InvalidInput",
               "The variable name must be text.");
    }
    return noms;
}

FONCTION(fnSetenv) {
    INUTILISE
    exigerArguments(args, 1, 2, "setenv");
    const std::string nom = args[0].versTexte();
    // « Remove an environment variable by setting its value to missing. »
    if (args.size() > 1 && args[1].classe == Classe::Objet && args[1].nomObjet == "missing") {
        poserVariable(nom, nullptr);
        return {};
    }
    // « setenv(varname) ... is equivalent to setenv(varname,"") ».
    const std::string valeur = args.size() > 1 ? args[1].versTexte() : std::string();
    poserVariable(nom, valeur.c_str());
    return {};
}

// « returns a logical array containing 1 (true) where the elements of the
// varname array are operating system environment variables ».
FONCTION(fnIsenv) {
    INUTILISE
    exigerArguments(args, 1, 1, "isenv");
    Dims forme;
    const auto noms = nomsVariables(args[0], "isenv", forme);
    Valeur r = Valeur::matriceDims(forme);
    r.classe = Classe::Logique;
    for (std::size_t k = 0; k < noms.size(); ++k)
        r.re[k] = !noms[k].empty() && std::getenv(noms[k].c_str()) ? 1.0 : 0.0;
    return {r};
}

// « If any elements in varname do not exist, then unsetenv has no effect. »
FONCTION(fnUnsetenv) {
    INUTILISE
    exigerArguments(args, 1, 1, "unsetenv");
    Dims forme;
    for (const auto& nom : nomsVariables(args[0], "unsetenv", forme))
        if (!nom.empty()) poserVariable(nom, nullptr);
    return {};
}

#ifdef _WIN32
// Une poignée de Windows, fermée au plus tard à la sortie.
class PoigneeWindows {
public:
    PoigneeWindows() = default;
    ~PoigneeWindows() { fermer(); }
    PoigneeWindows(const PoigneeWindows&) = delete;
    PoigneeWindows& operator=(const PoigneeWindows&) = delete;
    HANDLE valeur() const { return poignee_; }
    HANDLE* adresse() { return &poignee_; }
    void fermer() {
        if (poignee_) CloseHandle(poignee_);
        poignee_ = nullptr;
    }
    // Une copie que la commande peut recevoir ; rien si le programme n'a pas
    // cette entrée ou cette sortie, comme le bureau lancé sans console.
    void copier(DWORD laquelle) {
        const HANDLE source = GetStdHandle(laquelle);
        if (!source || source == INVALID_HANDLE_VALUE ||
            !DuplicateHandle(GetCurrentProcess(), source, GetCurrentProcess(), &poignee_, 0,
                             TRUE, DUPLICATE_SAME_ACCESS))
            poignee_ = nullptr;
    }

private:
    HANDLE poignee_ = nullptr;
};

// Lance COMMANDE par cmd.exe, comme _popen ; faux si elle ne se lance pas.
// _popen ne convient pas, pour deux raisons. _pclose garde, pendant toute
// l'attente, le verrou que _popen prend aussi (popen.cpp du runtime C de
// Microsoft) : « system » attendait ainsi la fin d'une requête web menée par
// un autre fil. Et sa commande reçoit toutes les poignées transmissibles du
// programme, dont le tube qu'un autre fil prépare pour la sienne : il y passe
// des mots de passe, et il ne se ferme plus tant qu'elle vit. Ici, elle ne
// reçoit que ses trois poignées.
bool lancerCommande(const std::string& commande, HANDLE entree, HANDLE sortie, HANDLE erreurs,
                    PoigneeWindows& processus) {
    std::vector<HANDLE> transmises;
    for (HANDLE p : {entree, sortie, erreurs})
        if (p) transmises.push_back(p);
    SIZE_T taille = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &taille);
    std::vector<char> place(taille);
    auto* attributs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(place.data());
    if (!InitializeProcThreadAttributeList(attributs, 1, 0, &taille)) return false;

    STARTUPINFOEXA depart = {};
    depart.StartupInfo.cb = sizeof depart;
    depart.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    depart.StartupInfo.hStdInput = entree;
    depart.StartupInfo.hStdOutput = sortie;
    depart.StartupInfo.hStdError = erreurs;
    depart.lpAttributeList = attributs;

    const char* interprete = std::getenv("COMSPEC");
    std::string ligne = std::string(interprete ? interprete : "cmd.exe") + " /c " + commande;
    PROCESS_INFORMATION lance = {};
    const bool fait =
        UpdateProcThreadAttribute(attributs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                  transmises.data(), transmises.size() * sizeof(HANDLE), nullptr,
                                  nullptr) &&
        CreateProcessA(interprete, ligne.data(), nullptr, nullptr, TRUE,
                       EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &depart.StartupInfo,
                       &lance);
    DeleteProcThreadAttributeList(attributs);
    if (!fait) return false;
    CloseHandle(lance.hThread);
    *processus.adresse() = lance.hProcess;
    return true;
}

int attendreCommande(const PoigneeWindows& processus) {
    DWORD rendu = 0;
    WaitForSingleObject(processus.valeur(), INFINITE);
    GetExitCodeProcess(processus.valeur(), &rendu);
    return (int)rendu;
}

// Lance COMMANDE, lui donne TEXTE et attend son code.
bool executerAvecEntree(const std::string& commande, const std::string& texte, int& code) {
    PoigneeWindows lecture, ecriture, sortie, erreurs, processus;
    if (!CreatePipe(lecture.adresse(), ecriture.adresse(), nullptr, 0)) return false;
    SetHandleInformation(lecture.valeur(), HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    sortie.copier(STD_OUTPUT_HANDLE);
    erreurs.copier(STD_ERROR_HANDLE);
    if (!lancerCommande(commande, lecture.valeur(), sortie.valeur(), erreurs.valeur(), processus))
        return false;
    // Notre côté de la lecture se ferme d'abord : si la commande s'en va
    // sans tout lire, l'écriture échoue au lieu d'attendre.
    lecture.fermer();
    for (std::size_t fait = 0; fait < texte.size();) {
        const DWORD part = (DWORD)std::min<std::size_t>(texte.size() - fait, 65536);
        DWORD ecrits = 0;
        if (!WriteFile(ecriture.valeur(), texte.data() + fait, part, &ecrits, nullptr)) break;
        fait += ecrits;
    }
    ecriture.fermer();
    code = attendreCommande(processus);
    return true;
}

// Lance COMMANDE, lit ce qu'elle écrit, et attend son code.
bool executerEtLire(const std::string& commande, std::string& texte, int& code) {
    PoigneeWindows entree, lecture, ecriture, erreurs, processus;
    if (!CreatePipe(lecture.adresse(), ecriture.adresse(), nullptr, 0)) return false;
    SetHandleInformation(ecriture.valeur(), HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    entree.copier(STD_INPUT_HANDLE);
    erreurs.copier(STD_ERROR_HANDLE);
    if (!lancerCommande(commande, entree.valeur(), ecriture.valeur(), erreurs.valeur(), processus))
        return false;
    // Notre côté de l'écriture, ouvert, cacherait la fin du tube.
    ecriture.fermer();
    char morceau[4096];
    DWORD lus = 0;
    while (ReadFile(lecture.valeur(), morceau, sizeof morceau, &lus, nullptr))
        texte.append(morceau, lus);
    // Les fins de ligne de Windows deviennent celles de MatLibre, comme dans
    // un tube de _popen ouvert par "r".
    std::size_t garde = 0;
    for (std::size_t k = 0; k < texte.size(); ++k)
        if (texte[k] != '\r' || k + 1 == texte.size() || texte[k + 1] != '\n')
            texte[garde++] = texte[k];
    texte.resize(garde);
    code = attendreCommande(processus);
    return true;
}
#else
// Lance COMMANDE avec un tube, comme popen, sans qu'une autre commande lancée
// au même instant reçoive ce tube. La norme ne demande à popen que de fermer,
// dans la commande, les tubes des popen précédents : sous macOS, celui qu'un
// autre fil est en train d'ouvrir, ou de fermer, passe. Il y va des mots de
// passe, et il ne se ferme plus tant que cette autre commande vit. Un seul
// lancement à la fois, donc, et un tube qui ne se transmet pas ensuite.
FILE* ouvrirTube(const std::string& commande, const char* sens) {
    static std::mutex unALaFois;
    const std::lock_guard<std::mutex> garde(unALaFois);
    FILE* tube = ::popen(commande.c_str(), sens);
    if (tube) fcntl(fileno(tube), F_SETFD, FD_CLOEXEC);
    return tube;
}

// Ferme le tube d'une commande et rend le code de celle-ci, comme dans
// MATLAB — non le statut brut de wait, qui vaut 256 fois le code.
int fermerTube(FILE* tube) {
    const int statut = ::pclose(tube);
    if (statut == -1) return -1;
    if (WIFEXITED(statut)) return WEXITSTATUS(statut);
    if (WIFSIGNALED(statut)) return 128 + WTERMSIG(statut);
    return statut;
}

bool executerEtLire(const std::string& commande, std::string& texte, int& code) {
    FILE* tube = ouvrirTube(commande, "r");
    if (!tube) return false;
    char morceau[4096];
    std::size_t lus;
    while ((lus = std::fread(morceau, 1, sizeof morceau, tube)) > 0) texte.append(morceau, lus);
    code = fermerTube(tube);
    return true;
}
#endif

// Ce que le programme a écrit sort avant ce qu'écrira la commande. Les deux
// sorties seulement : fflush(nullptr) attendrait le verrou du tube qu'un autre
// fil est en train de lire, donc la fin de sa commande.
void viderSorties() {
    std::cout.flush();
    std::fflush(stdout);
    std::fflush(stderr);
}

// La sortie de la commande se lit par un tube, sans fichier intermédiaire :
// un nom fixe dans le dossier temporaire mêlait les sorties de deux appels
// simultanés (deux sessions, deux travailleurs d'un parfor), et un lien
// symbolique posé à ce nom par un autre utilisateur faisait écraser le
// fichier qu'il désigne. La commande est mise entre parenthèses : sans
// elles, la redirection ne valait que pour sa dernière partie, et
// « system('echo a; exit 1') » laissait « a » partir sur le terminal.
FONCTION(fnSystem) {
    INUTILISE
    exigerArguments(args, 1, 2, "system");
    std::string commande = "(" + args[0].versTexte() + ") 2>&1";
    viderSorties();
    std::string sortie;
    int code = 0;
    if (!executerEtLire(commande, sortie, code))
        erreur("MATLAB:system:CannotRun",
               "Unable to run the command: " + args[0].versTexte());
    // La commande a pu écrire, déplacer ou effacer des .m du dossier courant.
    Interpreteur::signalerFichiersChanges();
    if (nargout >= 2) return {Valeur::scalaire(code), Valeur::texte(sortie)};
    it.sortie() << sortie;
    return {Valeur::scalaire(code)};
}

#ifndef _WIN32
// Tant qu'il vit, écrire dans un tube que plus personne ne lit échoue au
// lieu de tuer le programme : le signal SIGPIPE, adressé au fil qui écrit,
// est retenu puis retiré s'il est venu. Sa disposition, commune à tout le
// programme, ne change pas.
class SansSigpipe {
public:
    SansSigpipe() {
        sigemptyset(&tube_);
        sigaddset(&tube_, SIGPIPE);
        dejaLa_ = enAttente();
        pthread_sigmask(SIG_BLOCK, &tube_, &avant_);
    }
    ~SansSigpipe() {
        int recu = 0;
        if (!dejaLa_ && enAttente()) sigwait(&tube_, &recu);
        pthread_sigmask(SIG_SETMASK, &avant_, nullptr);
    }
    SansSigpipe(const SansSigpipe&) = delete;
    SansSigpipe& operator=(const SansSigpipe&) = delete;

private:
    static bool enAttente() {
        sigset_t attente;
        sigemptyset(&attente);
        sigpending(&attente);
        return sigismember(&attente, SIGPIPE) == 1;
    }
    sigset_t tube_, avant_;
    bool dejaLa_ = false;
};
#endif

// CODE = MATLIBRE_EXECUTER_ENTREE(COMMANDE,TEXTE) lance COMMANDE et lui
// donne TEXTE sur son entrée standard. Une ligne de commande se lit par ps,
// de tout utilisateur de la machine — celle du shell comprise — ; un tube,
// non : c'est par là que passe un mot de passe.
FONCTION(fnExecuterEntree) {
    INUTILISE
    exigerArguments(args, 2, 2, "matlibre_executer_entree");
    const std::string commande = args[0].versTexte();
    const std::string texte = args[1].versTexte();
    viderSorties();
    int code = 0;
#ifdef _WIN32
    const bool lancee = executerAvecEntree(commande, texte, code);
#else
    FILE* tube = ouvrirTube(commande, "w");
    const bool lancee = tube != nullptr;
    if (lancee) {
        // Après popen : la commande hériterait sinon du masque.
        SansSigpipe garde;
#ifdef __APPLE__
        // macOS adresse SIGPIPE au programme et non au fil : on le refuse
        // à la source, sur ce tube.
        fcntl(fileno(tube), F_SETNOSIGPIPE, 1);
#endif
        // Une commande introuvable ou qui ne lit rien ferme le tube : son
        // code le dit, l'écriture manquée n'a rien à ajouter.
        std::fwrite(texte.data(), 1, texte.size(), tube);
        code = fermerTube(tube);
    }
#endif
    // Le texte de la commande ne va pas dans le message : il serait copié
    // dans un journal.
    if (!lancee) erreur("MATLAB:system:CannotRun", "Unable to run the command.");
    Interpreteur::signalerFichiersChanges();
    return {Valeur::scalaire(code)};
}

FONCTION(fnComputer) {
    INUTILISE
    exigerArguments(args, 0, 1, "computer");
#if defined(_WIN32)
    const std::string nom = "PCWIN64", architecture = "win64";
#elif defined(__APPLE__) && defined(__aarch64__)
    const std::string nom = "MACA64", architecture = "maca64";
#elif defined(__APPLE__)
    const std::string nom = "MACI64", architecture = "maci64";
#else
    const std::string nom = "GLNXA64", architecture = "glnxa64";
#endif
    if (!args.empty()) {
        if (args[0].versTexte() != "arch")
            erreur("MATLAB:computer:invalidArgument", "The only valid argument is 'arch'.");
        return {Valeur::texte(architecture)};
    }
    // Le plus grand nombre d'éléments d'un tableau (2^48 - 1), et l'ordre
    // des octets : « L », le petit d'abord.
    const unsigned short un = 1;
    const bool petit = *reinterpret_cast<const unsigned char*>(&un) == 1;
    std::vector<Valeur> r = {Valeur::texte(nom), Valeur::scalaire(281474976710655.0),
                             Valeur::texte(petit ? "L" : "B")};
    r.resize((std::size_t)std::min(3, std::max(1, nargout)));
    return r;
}

FONCTION(fnVersion) {
    INUTILISE
    if (!args.empty() && args[0].versTexte() == "-release")
        return {Valeur::texte("2024b")};
    return {Valeur::texte(MATLIBRE_VERSION " (MatLibre)")};
}

FONCTION(fnVer) {
    INUTILISE
    Valeur v = Valeur::structureVide();
    v.poserChamp("Name", Valeur::texte("MatLibre"));
    v.poserChamp("Version", Valeur::texte(MATLIBRE_VERSION));
    v.poserChamp("Release", Valeur::texte("(" MATLIBRE_COMPATIBILITE ")"));
    v.poserChamp("Date", Valeur::texte(__DATE__));
    if (nargout == 0) {
        it.sortie() << "MatLibre " << MATLIBRE_VERSION << " — compatible "
                    << MATLIBRE_COMPATIBILITE << "\n";
        return {};
    }
    return {v};
}

FONCTION(fnIsunix) {
    INUTILISE
#ifdef _WIN32
    return {Valeur::booleen(false)};
#else
    return {Valeur::booleen(true)};
#endif
}
FONCTION(fnIspc) {
    INUTILISE
#ifdef _WIN32
    return {Valeur::booleen(true)};
#else
    return {Valeur::booleen(false)};
#endif
}
FONCTION(fnIsmac) {
    INUTILISE
#ifdef __APPLE__
    return {Valeur::booleen(true)};
#else
    return {Valeur::booleen(false)};
#endif
}

// ------------------------------------------------------ chemin de recherche

// Les dossiers d'arguments de addpath et rmpath : chacun peut en porter
// plusieurs, séparés par pathsep — c'est ce que rend genpath.
static std::vector<std::string> dossiersDuChemin(Arguments args, bool* enFin) {
#ifdef _WIN32
    const char separateur = ';';
#else
    const char separateur = ':';
#endif
    std::vector<std::string> dossiers;
    for (const auto& a : args) {
        if (a.estNumerique() && !a.estVide()) {   // l'ancienne forme : 0 tête, 1 fin
            if (enFin) *enFin = a.scal() != 0;
            continue;
        }
        std::string s = a.versTexte();
        if (s == "-end" || s == "-END") { if (enFin) *enFin = true; continue; }
        if (s == "-begin" || s == "-BEGIN") { if (enFin) *enFin = false; continue; }
        if (s == "-frozen") continue;
        std::size_t debut = 0;
        while (debut <= s.size()) {
            std::size_t fin = s.find(separateur, debut);
            if (fin == std::string::npos) fin = s.size();
            if (fin > debut) dossiers.push_back(s.substr(debut, fin - debut));
            debut = fin + 1;
        }
    }
    return dossiers;
}

// addpath(D1, ..., DN, POSITION), comme MATLAB : D1 passe en tête, puis
// D2... ; chaque argument peut porter plusieurs dossiers séparés par
// pathsep (genpath) ; '-end' les met en fin. Chaque argument était pris
// pour un seul dossier — « addpath(genpath(d)) » n'ajoutait rien d'utile —,
// le dernier passait en tête, à l'inverse de MATLAB, si bien qu'une
// fonction homonyme se résolvait dans le mauvais dossier, et '-end' était
// ignoré.
FONCTION(fnAddpath) {
    INUTILISE
    bool enFin = false;
    std::vector<std::string> dossiers = dossiersDuChemin(args, &enFin);
    if (!dossiers.empty()) it.ajouterChemins(dossiers, !enFin);
    return {};
}

FONCTION(fnRmpath) {
    INUTILISE
    for (const auto& d : dossiersDuChemin(args, nullptr)) it.retirerChemin(d);
    return {};
}

// path(NEWPATH), path(OLDPATH, NEWFOLDER), path(NEWFOLDER, OLDPATH), page
// path : « path([newpath]) changes the search path to newpath » ;
// path(oldpath,newfolder) « adds the folder newfolder to the end of the
// search path. If newfolder is already on the search path, then
// path(oldpath,newfolder) moves newfolder to the end » ; path(newfolder,
// oldpath), de même, au début. Chaque argument était ajouté en fin de
// chemin comme un seul dossier : path(p) doublait le chemin, d'un dossier
// fait de tous les autres.
FONCTION(fnPath) {
    INUTILISE
    exigerArguments(args, 0, 2, "path");
    if (!args.empty()) {
        auto dossiers = [](const Valeur& v) {
            if (!(v.estTexte() && v.nlignes() <= 1) && !(v.estChaine() && v.nelem() == 1))
                erreur("MatLibre:path:Argument",
                       "Path arguments must be character vectors or string scalars.");
#ifdef _WIN32
            const char separateur = ';';
#else
            const char separateur = ':';
#endif
            const std::string s = v.versTexte();
            std::vector<std::string> d;
            for (std::size_t debut = 0; debut <= s.size();) {
                std::size_t fin = s.find(separateur, debut);
                if (fin == std::string::npos) fin = s.size();
                if (fin > debut)
                    d.push_back(Interpreteur::cheminAbsolu(s.substr(debut, fin - debut)));
                debut = fin + 1;
            }
            return d;
        };
        std::vector<std::string> nouveau = dossiers(args[0]);
        if (args.size() == 2) {
            std::vector<std::string> second = dossiers(args[1]);
            auto sans = [](std::vector<std::string> l, const std::vector<std::string>& retires) {
                l.erase(std::remove_if(l.begin(), l.end(),
                                       [&](const std::string& d) {
                                           return std::find(retires.begin(), retires.end(),
                                                            d) != retires.end();
                                       }),
                        l.end());
                return l;
            };
            // La page ne dit pas comment MATLAB distingue path(oldpath,
            // newfolder) de path(newfolder,oldpath) ; elle dit seulement
            // que newfolder est « New folder to add », un dossier, et
            // oldpath un chemin. L'argument qui a le moins de dossiers est
            // donc celui qu'on ajoute, le second à égalité (deux dossiers
            // seuls donnent le même résultat dans les deux lectures). Il se
            // retire de l'autre, puis va en fin s'il est second, en tête
            // s'il est premier. Le chemin vivant n'y entre pas : oldpath
            // peut dater d'avant un addpath.
            if (nouveau.size() < second.size()) second = sans(second, nouveau);
            else nouveau = sans(nouveau, second);
            nouveau.insert(nouveau.end(), second.begin(), second.end());
        }
        it.remplacerChemin(nouveau);
        if (nargout == 0) return {};
    }
    // Les dossiers sont séparés par pathsep, comme dans MATLAB : « : » ici,
    // « ; » sous Windows, où le deux-points d'un lecteur (C:\...) aurait
    // coupé chaque dossier en deux, et où strsplit(path, pathsep) ne
    // trouvait qu'un seul morceau.
#ifdef _WIN32
    const char* separateur = ";";
#else
    const char* separateur = ":";
#endif
    std::string s;
    for (const auto& d : it.chemin()) {
        if (!s.empty()) s += separateur;
        s += d;
    }
    if (nargout == 0) {
        for (const auto& d : it.chemin()) it.sortie() << "        " << d << "\n";
        return {};
    }
    return {Valeur::texte(s)};
}

FONCTION(fnRehash) {
    INUTILISE
    it.reindexerChemin();
    return {};
}

FONCTION(fnWhich) {
    INUTILISE
    exigerArguments(args, 1, 2, "which");
    std::string nom = args[0].versTexte();
    std::string reponse;
    bool trouve = true;
    if (it.existeVariable(nom)) reponse = nom + " is a variable.";
    else {
        auto index = it.indexFichiers();
        auto f = index.find(nom);
        std::string courant = it.fichierDossierCourant(nom, true);
        // « which fisheriris.mat » : un fichier nommé avec son extension se
        // cherche dans le dossier courant puis sur le chemin.
        std::string fichier =
            nom.find('.') != std::string::npos ? fichierSurChemin(it, nom) : std::string();
        if (f != index.end()) reponse = f->second;
        else if (!courant.empty()) reponse = courant;
        else if (it.natif(nom)) reponse = "built-in (" + nom + ")";
        else if (!fichier.empty()) reponse = fichier;
        else { reponse = "'" + nom + "' not found."; trouve = false; }
    }
    if (nargout == 0) {
        it.sortie() << reponse << "\n";
        return {};
    }
    // Avec une sortie, un nom introuvable rend une chaîne vide : c'est ce
    // qu'attend « if isempty(which(nom)) », la façon habituelle de poser
    // la question. Le message n'est bon qu'à l'affichage.
    if (!trouve) return {Valeur::texte("")};
    return {Valeur::texte(reponse)};
}

FONCTION(fnWho) {
    INUTILISE
    auto noms = it.nomsVariables();
    if (nargout == 0) {
        if (noms.empty()) return {};
        it.sortie() << "Variables:\n\n";
        for (const auto& n : noms) it.sortie() << "  " << n << "\n";
        it.sortie() << "\n";
        return {};
    }
    Valeur c = Valeur::celluleDims({(int)noms.size(), 1});
    for (std::size_t k = 0; k < noms.size(); ++k) c.cellules[k] = Valeur::texte(noms[k]);
    return {c};
}

std::string enMinuscules(std::string t) {
    for (char& c : t) c = (char)std::tolower((unsigned char)c);
    return t;
}

// Une ligne du tableau de « whos ».
struct LigneWhos {
    std::string nom, classe, attributs;
    std::vector<double> taille;
    double octets = 0;
};

// La disposition de la page de WHOS : les tailles alignées sur leur
// premier « x », les octets à droite, douze espaces entre les deux.
void ecrireWhos(std::ostream& o, const std::vector<LigneWhos>& lignes) {
    if (lignes.empty()) return;
    std::vector<std::string> tailles, octets;
    std::size_t nom = 4, gauche = 1, droite = 0, largeurOctets = 5, classe = 5;
    for (const auto& l : lignes) {
        std::string t;
        for (std::size_t k = 0; k < l.taille.size(); ++k)
            t += (k ? "x" : "") + formater("%.0f", l.taille[k]);
        const std::size_t x = std::min(t.find('x'), t.size());
        nom = std::max(nom, l.nom.size());
        gauche = std::max(gauche, x);
        droite = std::max(droite, t.size() - x);
        tailles.push_back(t);
        octets.push_back(formater("%.0f", l.octets));
        largeurOctets = std::max(largeurOctets, octets.back().size());
        classe = std::max(classe, l.classe.size());
    }
    auto completer = [](std::string t, std::size_t n) {
        if (t.size() < n) t.append(n - t.size(), ' ');
        return t;
    };
    auto aDroite = [](const std::string& t, std::size_t n) {
        return std::string(n > t.size() ? n - t.size() : 0, ' ') + t;
    };
    const std::size_t largeurTaille = std::max<std::size_t>(4, gauche + droite);
    o << "  " << completer("Name", nom + 6) << completer("Size", largeurTaille + 12)
      << aDroite("Bytes", largeurOctets) << "  " << completer("Class", classe + 4)
      << "Attributes\n\n";
    for (std::size_t k = 0; k < lignes.size(); ++k) {
        const std::size_t x = std::min(tailles[k].find('x'), tailles[k].size());
        o << "  " << completer(lignes[k].nom, nom + 6)
          << completer(std::string(gauche - x, ' ') + tailles[k], largeurTaille + 12)
          << aDroite(octets[k], largeurOctets) << "  "
          << completer(lignes[k].classe, classe + 4) << completer(lignes[k].attributs, 10)
          << "\n";
    }
    o << "\n";
}

// « * » vaut n'importe quels caractères, le reste se lit tel quel.
bool suitJokers(const std::string& nom, const std::string& motif) {
    std::size_t i = 0, j = 0, etoile = std::string::npos, reprise = 0;
    while (i < nom.size()) {
        if (j < motif.size() && motif[j] == '*') {
            etoile = j++;
            reprise = i;
        } else if (j < motif.size() && motif[j] == nom[i]) {
            ++i;
            ++j;
        } else if (etoile != std::string::npos) {
            j = etoile + 1;
            i = ++reprise;
        } else {
            return false;
        }
    }
    while (j < motif.size() && motif[j] == '*') ++j;
    return j == motif.size();
}

FONCTION(fnWhos) {
    INUTILISE
    // « whos -file f.mat » regarde dans un fichier au lieu de l'espace de
    // travail : c'est ce qu'on fait avant de charger, pour savoir ce qu'on
    // va charger. « global », puis des noms avec des jokers, ou
    // « -regexp » et des expressions.
    std::string fichier;
    bool dansFichier = false, global = false, expressions = false;
    std::vector<std::pair<std::string, bool>> motifs;   // et s'il suit -regexp
    for (std::size_t k = 0; k < args.size(); ++k) {
        std::vector<std::string> mots;
        if (args[k].estChaine()) mots = args[k].chaines;
        else mots.push_back(argTexte(args, k, "whos"));
        for (const std::string& mot : mots) {
            if (k == 0 && mot == "global") {
                global = true;
            } else if (enMinuscules(mot) == "-file" && k + 1 < args.size()) {
                dansFichier = true;
                fichier = args[++k].versTexte();
            } else if (enMinuscules(mot) == "-regexp") {
                expressions = true;
            } else {
                motifs.emplace_back(mot, expressions);
            }
        }
    }
    auto retenu = [&](const std::string& nom) {
        if (motifs.empty()) return true;
        for (const auto& [m, expression] : motifs) {
            if (!expression) {
                if (suitJokers(nom, m)) return true;
                continue;
            }
            std::vector<Valeur> a = {Valeur::texte(nom), Valeur::texte(m), Valeur::texte("once")};
            const std::vector<Valeur> debut = it.appeler("regexp", a, 1);
            if (!debut.empty() && !debut[0].estVide()) return true;
        }
        return false;
    };
    auto attribut = [](std::string& liste, bool vrai, const char* nom) {
        if (vrai) liste += (liste.empty() ? "" : ", ") + std::string(nom);
    };

    std::vector<LigneWhos> lignes;
    std::vector<Valeur> resultat;
    auto ajouter = [&](const std::string& nom, const Valeur& taille, double octets,
                       const std::string& classe, bool globale, bool creux, bool complexe,
                       const std::string& fonction, double niveau, bool persistante) {
        LigneWhos l;
        l.nom = nom;
        l.classe = classe;
        l.taille.assign(taille.re.begin(), taille.re.end());
        l.octets = octets;
        attribut(l.attributs, globale, "global");
        attribut(l.attributs, persistante, "persistent");
        attribut(l.attributs, creux, "sparse");
        attribut(l.attributs, complexe, "complex");
        lignes.push_back(l);
        if (nargout == 0) return;
        Valeur s = Valeur::structureVide();
        s.poserChamp("name", Valeur::texte(nom));
        s.poserChamp("size", taille);
        s.poserChamp("bytes", Valeur::scalaire(octets));
        s.poserChamp("class", Valeur::texte(classe));
        s.poserChamp("global", Valeur::booleen(globale));
        s.poserChamp("sparse", Valeur::booleen(creux));
        s.poserChamp("complex", Valeur::booleen(complexe));
        Valeur niveaux = Valeur::structureVide();
        niveaux.poserChamp("function", Valeur::texte(fonction));
        niveaux.poserChamp("level", Valeur::scalaire(niveau));
        s.poserChamp("nesting", niveaux);
        s.poserChamp("persistent", Valeur::booleen(persistante));
        resultat.push_back(s);
    };

    if (dansFichier) {
        std::vector<Valeur> a = {Valeur::texte(fichier)};
        std::vector<Valeur> r = it.appeler("matlibre_contenu_mat", a, 1);
        if (r.empty()) return {};
        const Valeur& inventaire = r[0];
        for (std::size_t j = 0; j < inventaire.nelem(); ++j) {
            const std::string nom = inventaire.champ("name", j).versTexte();
            if (!retenu(nom)) continue;
            ajouter(nom, inventaire.champ("size", j), inventaire.champ("bytes", j).scal(),
                    inventaire.champ("class", j).versTexte(),
                    inventaire.champ("global", j).vrai(), inventaire.champ("sparse", j).vrai(),
                    inventaire.champ("complex", j).vrai(), std::string(), 1, false);
        }
    } else {
        const Portee& portee = it.portee();
        std::vector<std::string> noms;
        if (global) {
            for (const auto& g : it.globales) noms.push_back(g.first);
            std::sort(noms.begin(), noms.end());
        } else {
            noms = it.nomsVariables();
        }
        for (const auto& n : noms) {
            if (!retenu(n)) continue;
            const Valeur v = global ? it.globales.at(n) : it.lireVariable(n);
            // La taille d'un objet est celle que dit sa classe : une table
            // a des lignes et des variables.
            Valeur taille;
            if (v.classe == Classe::Objet) {
                std::vector<Valeur> a = {v};
                auto r = it.appeler("size", a, 1);
                if (!r.empty()) taille = versDouble(r[0]);
            }
            if (taille.re.empty())
                taille = Valeur::ligne(std::vector<double>(v.dims.begin(), v.dims.end()));
            ajouter(n, taille, octetsValeur(v), v.classeNom(),
                    global || portee.globales.count(n) != 0, v.estCreux(), v.estComplexe(),
                    portee.nomFonction == "base" ? std::string() : portee.nomFonction, 1,
                    portee.liensPersistants.count(n) != 0);
        }
    }
    if (nargout == 0) {
        ecrireWhos(it.sortie(), lignes);
        return {};
    }
    if (resultat.empty()) {
        Valeur s = Valeur::structureVide();
        for (const char* c : {"name", "size", "bytes", "class", "global", "sparse", "complex",
                              "nesting", "persistent"})
            s.poserChamp(c, Valeur::vide());
        Valeur aucune = Valeur::videClasse(Classe::Structure);
        aucune.dims = {0, 1};
        aucune.st = std::make_shared<ChampsStructure>();
        aucune.st->ordre = s.st->ordre;
        for (const auto& c : aucune.st->ordre) aucune.st->champs[c] = {};
        return {aucune};
    }
    return {concatener(resultat, 0)};
}

// « openvar nom » : l'éditeur de variables du bureau. Une variable qui
// n'existe pas est une erreur, depuis R2025a.
FONCTION(fnOpenvar) {
    INUTILISE
    exigerArguments(args, 1, 1, "openvar");
    const std::string nom = argTexte(args, 0, "openvar");
    std::size_t fin = 0;
    while (fin < nom.size() && (std::isalnum((unsigned char)nom[fin]) || nom[fin] == '_')) ++fin;
    const std::string racine = nom.substr(0, fin);
    if (racine.empty() || !it.existeVariable(racine))
        throw ErreurMatlab("MATLAB:openvar:invalidVariable",
                           "Unrecognized variable '" + nom + "'.");
    if (!it.crochetOuvrirVariable)
        throw ErreurMatlab("MatLibre:sansBureau",
                           "openvar opens the Variables editor of the MatLibre desktop "
                           "(matlibre-bureau).");
    it.crochetOuvrirVariable(nom);
    return {};
}

// OUI = matlibre_inspecteur('ouvrir', VOLET), matlibre_inspecteur('fermer') :
// la fenêtre du Simulation Data Inspector. Faux sans bureau.
FONCTION(fnInspecteur) {
    INUTILISE
    exigerArguments(args, 1, 2, "matlibre_inspecteur");
    const bool ouvrir = argTexte(args, 0, "matlibre_inspecteur") == "ouvrir";
    if (!it.crochetInspecteur) return {Valeur::booleen(false)};
    it.crochetInspecteur(!ouvrir ? 0 : args.size() > 1 ? (int)args[1].scal() : 1);
    return {Valeur::booleen(true)};
}

// « edit » ouvre un script neuf, « edit f » le fichier F : un chemin, ou un
// nom cherché dans le dossier courant puis sur le chemin.
FONCTION(fnEdit) {
    INUTILISE
    if (!it.crochetEditer)
        throw ErreurMatlab("MatLibre:sansBureau",
                           "edit opens the Editor of the MatLibre desktop (matlibre-bureau).");
    if (args.empty()) {
        it.crochetEditer(std::string());
        return {};
    }
    for (std::size_t k = 0; k < args.size(); ++k) {
        const std::string nom = argTexte(args, k, "edit");
        namespace fs = std::filesystem;
        std::error_code e;
        std::string chemin;
        for (const std::string& essai : {nom, nom + ".m"})
            if (chemin.empty() && fs::is_regular_file(essai, e)) chemin = essai;
        if (chemin.empty()) {
            const auto index = it.indexFichiers();
            auto f = index.find(nom);
            if (f != index.end()) chemin = f->second;
        }
        if (chemin.empty() && nom.find('.') != std::string::npos)
            chemin = fichierSurChemin(it, nom);
        if (chemin.empty()) {
            if (it.natif(nom))
                throw ErreurMatlab("MATLAB:Editor:BuiltIn",
                                   "'" + nom + "' is a built-in function: it has no file to edit.");
            // Il n'existe pas : le bureau demande s'il faut le créer.
            chemin = fs::path(nom).has_extension() ? nom : nom + ".m";
        }
        it.crochetEditer(fs::absolute(chemin, e).string());
    }
    return {};
}

FONCTION(fnClear) {
    INUTILISE
    if (args.empty()) {
        for (const auto& n : it.nomsVariables()) it.effacerVariable(n);
        return {};
    }
    for (const auto& a : args) {
        std::string n = a.versTexte();
        if (n == "all" || n == "variables") {
            for (const auto& v : it.nomsVariables()) it.effacerVariable(v);
            // « clear all » décharge aussi les fonctions, et avec elles
            // leurs variables persistantes, comme dans MATLAB.
            if (n == "all") it.viderPersistantes();
        } else if (n == "import") {
            it.portee().importations.reset();
        } else if (n == "functions") {
            it.reindexerChemin();
            it.viderPersistantes();
        } else if (n == "classes") {
            // « clear classes » efface les variables, les fonctions et les
            // définitions de classes : les valeurs par défaut et les
            // constantes se réévaluent au prochain usage (« If you clear a
            // class, then MATLAB reinitializes the class by reevaluating
            // the expressions »).
            for (const auto& v : it.nomsVariables()) it.effacerVariable(v);
            it.viderPersistantes();
            it.reindexerChemin();
            it.oublierClasses();
            recompterMinuteries(it);
        } else {
            it.effacerVariable(n);
            // « clear C » oublie la classe C (« To clear a particular class,
            // use clear myClass ») et celles qui en dérivent. Une classe
            // sans fichier (classdef exécuté par eval) reste : rien ne la
            // relirait, et ses objets deviendraient inutilisables, pour un
            // « clear C » qui n'efface souvent que la variable du même nom.
            if (it.classeRelisible(n)) it.oublierClasse(n);
            // « clear f » décharge la fonction f : ses variables persistantes
            // repartent de zéro au prochain appel, sauf si MLOCK la garde.
            if (it.verrouillees.count(n)) continue;
            const std::string prefixe = n + "::";
            const std::string sousFonctions = n + ">";
            for (auto p = it.persistantes.begin(); p != it.persistantes.end();) {
                if (p->first.compare(0, prefixe.size(), prefixe) == 0 ||
                    p->first.compare(0, sousFonctions.size(), sousFonctions) == 0)
                    p = it.persistantes.erase(p);
                else
                    ++p;
            }
        }
    }
    return {};
}

// Le fichier qu'exécute l'appelant, sans dossier ni extension : c'est lui
// que MLOCK garde en mémoire, pour toutes ses sous-fonctions.
static std::string fichierAppelant(Interpreteur& it, const std::string& commande) {
    const Portee& p = it.portee();
    std::string chemin = it.fichierCourant;
    if (p.script)
        chemin = p.script->fichier;
    else if (p.fonction && !p.fonction->fichier.empty())
        chemin = p.fonction->fichier;
    const std::string nom = std::filesystem::path(chemin).stem().string();
    if (nom.empty())
        erreur("MatLibre:mlock:HorsFichier",
               "'" + commande + "' without an argument can only be used within a MATLAB code file.");
    return nom;
}

// « plot », mais aussi « paquet.fonction » : le nom du fichier en est la fin.
static std::string fichierNomme(const std::vector<Valeur>& args, const char* commande) {
    std::string nom = argTexte(args, 0, commande);
    const std::size_t point = nom.rfind('.');
    return point == std::string::npos ? nom : nom.substr(point + 1);
}

FONCTION(fnMlock) {
    INUTILISE
    exigerArguments(args, 0, 0, "mlock");
    it.verrouillees.insert(fichierAppelant(it, "mlock"));
    return {};
}

FONCTION(fnMunlock) {
    INUTILISE
    exigerArguments(args, 0, 1, "munlock");
    it.verrouillees.erase(args.empty() ? fichierAppelant(it, "munlock")
                                       : fichierNomme(args, "munlock"));
    return {};
}

FONCTION(fnMislocked) {
    INUTILISE
    exigerArguments(args, 0, 1, "mislocked");
    const std::string nom =
        args.empty() ? fichierAppelant(it, "mislocked") : fichierNomme(args, "mislocked");
    return {Valeur::booleen(it.verrouillees.count(nom) > 0)};
}

// Les variables persistantes d'une fonction et de ses sous-fonctions, pour
// l'état de fonctionnement d'une simulation : MATLIBRE_PERSISTANTES(F) rend
// une cellule 2 x n, leurs clés et leurs valeurs ; MATLIBRE_PERSISTANTES(F,
// L) efface celles que F porte et remet celles de L.
FONCTION(fnPersistantes) {
    INUTILISE
    exigerArguments(args, 1, 2, "matlibre_persistantes");
    const std::string nom = args[0].versTexte();
    const std::string prefixe = nom + "::";
    const std::string sousFonctions = nom + ">";
    auto siens = [&](const std::string& cle) {
        return cle.compare(0, prefixe.size(), prefixe) == 0 ||
               cle.compare(0, sousFonctions.size(), sousFonctions) == 0;
    };
    if (args.size() == 1) {
        std::vector<std::string> cles;
        for (const auto& p : it.persistantes)
            if (siens(p.first)) cles.push_back(p.first);
        Valeur r = Valeur::celluleDims({2, (int)cles.size()});
        for (std::size_t k = 0; k < cles.size(); ++k) {
            r.cellules[2 * k] = Valeur::texte(cles[k]);
            r.cellules[2 * k + 1] = it.persistantes[cles[k]];
        }
        return {r};
    }
    const Valeur& liste = args[1];
    if (liste.classe != Classe::Cellule || (!liste.estVide() && liste.nlignes() != 2))
        erreur("MATLAB:matlibre_persistantes:InvalidInput",
               "Second input must be a 2-by-n cell array: the names, then the values.");
    for (int k = 0; k < (liste.estVide() ? 0 : liste.ncolonnes()); ++k)
        if (!siens(liste.cellules[2 * (std::size_t)k].versTexte()))
            erreur("MATLAB:matlibre_persistantes:InvalidInput",
                   "'" + liste.cellules[2 * (std::size_t)k].versTexte() +
                       "' is not a persistent variable of '" + nom + "'.");
    for (auto p = it.persistantes.begin(); p != it.persistantes.end();) {
        if (siens(p->first))
            p = it.persistantes.erase(p);
        else
            ++p;
    }
    for (int k = 0; k < (liste.estVide() ? 0 : liste.ncolonnes()); ++k)
        it.persistantes[liste.cellules[2 * (std::size_t)k].versTexte()] =
            liste.cellules[2 * (std::size_t)k + 1];
    return {};
}

FONCTION(fnClc) {
    INUTILISE
    // Une interface graphique n'interprete pas les sequences ANSI : elle
    // les affichait telles quelles, « [2J[H ». Quand elle a pose son
    // crochet, c'est lui qui efface ; sinon on garde la sequence, que tout
    // terminal comprend.
    if (it.effacerEcran) {
        it.effacerEcran();
        return {};
    }
    it.sortie() << "\033[2J\033[H";
    return {};
}

FONCTION(fnMore) {
    INUTILISE
    return {};
}

FONCTION(fnDiary) {
    INUTILISE
    exigerArguments(args, 0, 1, "diary");
    Affichage& a = it.affichage;
    // Sans argument, « diary » bascule.
    std::string s = a.journalOuvert() ? "off" : "on";
    if (!args.empty()) {
        if (!args[0].estTexte() && !(args[0].estChaine() && args[0].nelem() == 1))
            erreur("MATLAB:diary:InvalidInput",
                   "The file name must be a character vector or a string scalar.");
        s = args[0].versTexte();
    }
    if (s == "off") {
        a.fermerJournal();
    } else if (s != "on" || !a.journalOuvert()) {
        // Un fichier qui ne s'ouvre pas laisse le journal en cours ouvert.
        std::string avant = a.nomJournal;
        if (s != "on") a.nomJournal = s;
        try {
            it.ouvrirJournal();
        } catch (...) {
            a.nomJournal = std::move(avant);
            throw;
        }
    }
    return {};
}

FONCTION(fnExit) {
    INUTILISE
    DemandeSortie s;
    s.code = args.empty() ? 0 : (int)args[0].scal();
    throw s;
}

FONCTION(fnType) {
    INUTILISE
    exigerArguments(args, 1, 1, "type");
    std::string nom = args[0].versTexte();
    auto index = it.indexFichiers();
    auto f = index.find(nom);
    std::string fichier = f != index.end() ? f->second : nom;
    std::ifstream in(fichier);
    if (!in) {
        it.sortie() << "'" << nom << "' not found.\n";
        return {};
    }
    std::string ligne;
    while (std::getline(in, ligne)) it.sortie() << ligne << "\n";
    return {};
}

// mexext : l'extension d'un fichier MEX sur cette plateforme. MatLibre ne
// compile pas de MEX, mais la fonction existe et rend la bonne extension —
// beaucoup de toolboxes s'en servent pour composer un chemin, et sans elle
// leur script d'installation s'arrete des la premiere ligne.
FONCTION(fnMexext) {
    INUTILISE
    (void)args;
#if defined(_WIN32)
    return {Valeur::texte("mexw64")};
#elif defined(__APPLE__)
    return {Valeur::texte("mexmaci64")};
#else
    return {Valeur::texte("mexa64")};
#endif
}

// --- fiches d'aide des fonctions natives ---------------------------------
//
// L'aide d'une fonction native tenait en une ligne, la ou MATLAB donne la
// syntaxe, la description, un exemple et les fonctions voisines. Les
// fiches vivent dans toolbox/aide/*.txt, une par groupe, decoupees par une
// ligne « ### nom ». Elles sont chargees a la premiere demande et gardees.
//
// Les mettre dans des fichiers plutot que dans le code garde les lignes
// d'enregistrement lisibles, et permet d'en ajouter sans recompiler.
std::map<std::string, std::string>& fichesAide(Interpreteur& it) {
    static std::map<std::string, std::string> fiches;
    static bool chargees = false;
    // Chargées une fois, sous verrou : deux fils d'un parfor qui
    // demandaient de l'aide ensemble remplissaient la même table.
    static std::mutex verrou;
    std::lock_guard<std::mutex> garde(verrou);
    if (chargees) return fiches;
    chargees = true;
    std::string racine = it.racineToolbox();
    if (racine.empty()) {
        const char* env = std::getenv("MATLIBRE_TOOLBOX");
        if (env) racine = env;
    }
    if (racine.empty()) return fiches;
    std::error_code ec;
    fs::path dossier = fs::path(racine) / "aide";
    if (!fs::is_directory(dossier, ec)) return fiches;
    for (const auto& entree : fs::directory_iterator(dossier, ec)) {
        if (!entree.is_regular_file()) continue;
        if (entree.path().extension() != ".txt") continue;
        std::ifstream f(entree.path());
        if (!f) continue;
        std::string ligne, nom, corps;
        auto poser = [&]() {
            if (nom.empty()) return;
            while (!corps.empty() && corps.back() == '\n') corps.pop_back();
            fiches[nom] = corps;
            nom.clear();
            corps.clear();
        };
        while (std::getline(f, ligne)) {
            if (ligne.rfind("### ", 0) == 0) {
                poser();
                nom = ligne.substr(4);
                while (!nom.empty() && (nom.back() == ' ' || nom.back() == '\r')) nom.pop_back();
                continue;
            }
            if (!nom.empty()) {
                if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
                corps += ligne;
                corps += '\n';
            }
        }
        poser();
    }
    return fiches;
}

// La fiche d'une fonction, ou la ligne d'enregistrement a defaut.
std::string aideNative(Interpreteur& it, const std::string& nom, const EntreeNative* n) {
    const auto& fiches = fichesAide(it);
    auto trouve = fiches.find(nom);
    if (trouve != fiches.end()) return trouve->second;
    return n ? n->aide : std::string();
}

// --- l'aide, decoupee en sections ----------------------------------------
//
// « help » rend le texte tel quel, comme MATLAB. Mais pour le presenter —
// dans le navigateur d'aide du bureau, par exemple —, il faut savoir ou
// commencent la syntaxe, les exemples et les fonctions voisines. Le
// decoupage vaut pour les fiches natives comme pour le bloc de
// commentaires d'une fonction ecrite par l'utilisateur : les deux suivent
// la meme forme, celle de MATLAB.
struct AideDecoupee {
    std::string nom;
    std::string resume;        // la premiere ligne, sans le nom en tete
    std::string description;   // le corps, avant la premiere section
    std::vector<std::string> syntaxe;
    std::vector<std::string> exemples;
    std::vector<std::string> voirAussi;
    std::string texte;         // le tout, tel quel
};

// Retire l'indentation commune d'un bloc : les fiches indentent de quatre
// espaces, les commentaires .m de deux ou trois.
std::vector<std::string> desindenter(const std::vector<std::string>& lignes) {
    std::size_t creux = std::string::npos;
    for (const std::string& l : lignes) {
        std::size_t k = l.find_first_not_of(" \t");
        if (k == std::string::npos) continue;
        creux = std::min(creux, k);
    }
    if (creux == std::string::npos || creux == 0) return lignes;
    std::vector<std::string> sortie;
    for (const std::string& l : lignes)
        sortie.push_back(l.size() >= creux ? l.substr(creux) : std::string());
    return sortie;
}

std::string sansBlancs(const std::string& s) {
    std::size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return std::string();
    std::size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Le nom d'une section, ou vide. On accepte le francais et l'anglais :
// une fonction ecrite par l'utilisateur suit souvent MATLAB a la lettre.
std::string sectionDe(const std::string& ligne) {
    std::string t = enMinuscules(sansBlancs(ligne));
    // « Exemple : » s'ecrit avec une espace avant le deux-points en
    // francais : sans ce nettoyage, l'en-tete n'etait pas reconnu et la
    // section entiere restait dans la description.
    while (!t.empty() && (t.back() == ':' || t.back() == '.' || t.back() == ' ' ||
                          t.back() == '\t'))
        t.pop_back();
    if (t == "syntaxe" || t == "syntax" || t == "syntaxes") return "syntaxe";
    if (t == "exemple" || t == "exemples" || t == "example" || t == "examples")
        return "exemples";
    if (t == "description") return "description";
    if (t == "entrees" || t == "entrées" || t == "arguments" || t == "input arguments")
        return "description";
    return std::string();
}

AideDecoupee decouperAide(const std::string& nom, const std::string& texte) {
    AideDecoupee a;
    a.nom = nom;
    a.texte = texte;
    std::vector<std::string> lignes;
    std::istringstream flux(texte);
    std::string ligne;
    while (std::getline(flux, ligne)) {
        if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
        lignes.push_back(ligne);
    }
    if (lignes.empty()) return a;

    // La premiere ligne est le resume, precede du nom en majuscules.
    std::string tete = sansBlancs(lignes[0]);
    std::string majuscule = enMinuscules(nom);
    std::size_t espace = tete.find_first_of(" \t");
    if (espace != std::string::npos && enMinuscules(tete.substr(0, espace)) == majuscule)
        a.resume = sansBlancs(tete.substr(espace));
    else
        a.resume = tete;

    std::string courante = "description";
    std::vector<std::string> description, syntaxe, exemples;
    for (std::size_t k = 1; k < lignes.size(); ++k) {
        const std::string& l = lignes[k];
        std::string nette = sansBlancs(l);
        std::string voirAussi = enMinuscules(nette);
        if (voirAussi.rfind("voir aussi", 0) == 0 || voirAussi.rfind("see also", 0) == 0) {
            std::size_t debut = nette.find_first_of(" ");
            debut = nette.find_first_of(" ", debut + 1);
            std::string liste = debut == std::string::npos ? std::string()
                                                           : nette.substr(debut + 1);
            // Le point sert dans « containers.Map », mais il finit aussi
            // la phrase : on le garde au milieu, jamais au bout.
            std::string mot;
            auto poser = [&]() {
                while (!mot.empty() && mot.back() == '.') mot.pop_back();
                if (!mot.empty()) a.voirAussi.push_back(enMinuscules(mot));
                mot.clear();
            };
            for (char c : liste) {
                if (std::isalnum((unsigned char)c) || c == '_' || c == '.') mot += c;
                else poser();
            }
            poser();
            courante = "fin";
            continue;
        }
        std::string section = sectionDe(l);
        if (!section.empty()) {
            courante = section;
            continue;
        }
        if (courante == "description") description.push_back(l);
        else if (courante == "syntaxe") syntaxe.push_back(l);
        else if (courante == "exemples") exemples.push_back(l);
    }
    // Les lignes vides de fin ne servent a rien.
    auto tailler = [](std::vector<std::string>& v) {
        while (!v.empty() && sansBlancs(v.back()).empty()) v.pop_back();
        while (!v.empty() && sansBlancs(v.front()).empty()) v.erase(v.begin());
    };
    tailler(description);
    tailler(syntaxe);
    tailler(exemples);
    description = desindenter(description);
    a.syntaxe = desindenter(syntaxe);
    a.exemples = desindenter(exemples);
    std::ostringstream corps;
    for (std::size_t k = 0; k < description.size(); ++k) {
        if (k) corps << "\n";
        corps << description[k];
    }
    a.description = corps.str();
    return a;
}

// Le texte d'aide d'un nom, quelle qu'en soit la source : fiche native,
// commentaires d'un fichier .m, methode d'une classe. Rend aussi d'ou il
// vient, pour que le navigateur d'aide le dise.
std::string texteAide(Interpreteur& it, const std::string& nom, std::string* source,
                      std::string* fichier) {
    if (source) *source = std::string();
    if (fichier) *fichier = std::string();
    const EntreeNative* n = it.natif(nom);
    if (n) {
        if (source) *source = "native";
        std::string t = aideNative(it, nom, n);
        if (!t.empty()) return t;
    }
    auto f = it.fonctionFichier(nom);
    if (f && !f->aide.empty()) {
        if (source) *source = f->script ? "script" : "fichier";
        if (fichier) *fichier = f->fichier;
        return f->aide;
    }
    // Une classe a son bloc d'aide comme une fonction : « help tf » et
    // « doc duration » doivent le trouver.
    if (auto c = it.classeDefinie(nom)) {
        if (!c->aide.empty()) {
            if (source) *source = "classe";
            if (fichier) *fichier = c->fichier;
            return c->aide;
        }
    }
    // Une methode de classe : son bloc de commentaires est son aide,
    // comme pour une fonction ordinaire.
    if (auto c = it.classeDeMethode(nom)) {
        auto methode = c->methodes.find(nom);
        if (methode != c->methodes.end() && methode->second &&
            !methode->second->aide.empty()) {
            if (source) *source = "methode";
            if (fichier) *fichier = c->fichier;
            return methode->second->aide;
        }
    }
    if (n) return n->aide;
    return std::string();
}

// L'aide decoupee, rendue au langage : c'est ce que lit le navigateur
// d'aide du bureau, et ce qui permet a un script de fabriquer sa propre
// presentation.
FONCTION(fnAideStructuree) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_aide_structuree");
    std::string nom = args[0].versTexte();
    std::string source, fichier;
    std::string texte = texteAide(it, nom, &source, &fichier);
    AideDecoupee a = decouperAide(nom, texte);
    Valeur s = Valeur::structureVide();
    s.poserChamp("Nom", Valeur::texte(nom));
    s.poserChamp("Resume", Valeur::texte(a.resume));
    s.poserChamp("Description", Valeur::texte(a.description));
    auto enCellule = [](const std::vector<std::string>& v) {
        std::vector<Valeur> c;
        for (const std::string& l : v) c.push_back(Valeur::texte(l));
        return Valeur::celluleLigne(c);
    };
    s.poserChamp("Syntaxe", enCellule(a.syntaxe));
    s.poserChamp("Exemples", enCellule(a.exemples));
    s.poserChamp("VoirAussi", enCellule(a.voirAussi));
    s.poserChamp("Texte", Valeur::texte(a.texte));
    s.poserChamp("Source", Valeur::texte(source));
    s.poserChamp("Fichier", Valeur::texte(fichier));
    return {s};
}

FONCTION(fnHelp) {
    INUTILISE
    if (args.empty()) {
        // Comme MATLAB : « help » affiche, « t = help » rend le texte.
        std::ostringstream general;
        general << "MatLibre " << MATLIBRE_VERSION
                << " — tapez « help nom » pour l'aide d'une fonction,\n"
                   "« lookfor motif » pour chercher, « ver » pour la version.\n"
                   "« doc nom » ouvre la documentation complete : syntaxe, "
                   "description,\nexemples et fonctions voisines.\n";
        if (nargout > 0) return {Valeur::texte(general.str())};
        it.sortie() << general.str();
        return {};
    }
    std::string nom = args[0].versTexte();
    std::string source, fichier;
    std::string texte = texteAide(it, nom, &source, &fichier);
    if (!texte.empty()) {
        if (!texte.empty() && texte.back() != '\n') texte += "\n";
        if (nargout > 0) return {Valeur::texte(texte)};
        it.sortie() << texte;
        // Comme MATLAB, qui renvoie vers sa documentation en fin d'aide.
        it.sortie() << "\n    Documentation : doc " << nom << "\n";
        if (!fichier.empty()) it.sortie() << "    Defini dans : " << fichier << "\n";
        return {};
    }
    if (nargout > 0) return {Valeur::texte("")};
    it.sortie() << "'" << nom << "' not found.\n";
    return {};
}

// « doc nom » : sous MATLAB, la documentation s'ouvre dans une fenetre. Le
// bureau en pose une ; a la console, on affiche le meme texte, mais mis en
// page — titre, syntaxe, exemples, voisines — au lieu du bloc brut.
FONCTION(fnDoc) {
    INUTILISE
    if (args.empty()) {
        if (it.crochetDocumentation) {
            it.crochetDocumentation(std::string());
            return {};
        }
        it.sortie() << "doc  Tapez « doc nom » pour la documentation d'une fonction.\n";
        return {};
    }
    std::string nom = args[0].versTexte();
    // Le bureau ouvre son navigateur d'aide ; sans lui, on imprime.
    if (it.crochetDocumentation) {
        it.crochetDocumentation(nom);
        return {};
    }
    std::string source, fichier;
    std::string texte = texteAide(it, nom, &source, &fichier);
    if (texte.empty()) {
        it.sortie() << "'" << nom << "' not found.\n";
        return {};
    }
    AideDecoupee a = decouperAide(nom, texte);
    std::string titre = nom;
    for (auto& c : titre) c = (char)std::toupper((unsigned char)c);
    it.sortie() << "\n" << titre << "\n" << std::string(titre.size(), '=') << "\n";
    if (!a.resume.empty()) it.sortie() << a.resume << "\n";
    if (!a.description.empty()) it.sortie() << "\n" << a.description << "\n";
    if (!a.syntaxe.empty()) {
        it.sortie() << "\nSyntaxe\n";
        for (const std::string& l : a.syntaxe) it.sortie() << "   " << l << "\n";
    }
    if (!a.exemples.empty()) {
        it.sortie() << "\nExemples\n";
        for (const std::string& l : a.exemples) it.sortie() << "   " << l << "\n";
    }
    if (!a.voirAussi.empty()) {
        it.sortie() << "\nVoir aussi";
        for (std::size_t k = 0; k < a.voirAussi.size(); ++k)
            it.sortie() << (k ? ", " : " ") << a.voirAussi[k];
        it.sortie() << "\n";
    }
    if (source == "fichier" || source == "script")
        it.sortie() << "\nDefini dans : " << fichier << "\n";
    else
        it.sortie() << "\nFonction native de MatLibre.\n";
    return {};
}

FONCTION(fnLookfor) {
    INUTILISE
    exigerArguments(args, 1, 1, "lookfor");
    std::string motif = args[0].versTexte();
    for (const auto& nom : it.nomsNatifs()) {
        const EntreeNative* n = it.natif(nom);
        if (!n) continue;
        std::string aide = n->aide;
        std::string minuscule;
        for (char c : aide) minuscule += (char)std::tolower((unsigned char)c);
        std::string cible;
        for (char c : motif) cible += (char)std::tolower((unsigned char)c);
        if (minuscule.find(cible) != std::string::npos || nom.find(motif) != std::string::npos)
            it.sortie() << formater("%-16s %s\n", nom.c_str(),
                                    aide.substr(0, aide.find('\n')).c_str());
    }
    return {};
}

FONCTION(fnDocFonctions) {
    INUTILISE
    // Liste toutes les fonctions natives, par groupe : sert à la
    // documentation générée et au test de couverture.
    auto noms = it.nomsNatifs();
    Valeur c = Valeur::celluleDims({(int)noms.size(), 2});
    for (std::size_t k = 0; k < noms.size(); ++k) {
        const EntreeNative* n = it.natif(noms[k]);
        c.cellules[k] = Valeur::texte(noms[k]);
        c.cellules[k + noms.size()] = Valeur::texte(n ? n->groupe : "");
    }
    return {c};
}

FONCTION(fnMemory) {
    INUTILISE
    Valeur v = Valeur::structureVide();
    v.poserChamp("MaxPossibleArrayBytes", Valeur::scalaire(1e10));
    v.poserChamp("MemAvailableAllArrays", Valeur::scalaire(1e10));
    return {v};
}

FONCTION(fnBeep) {
    INUTILISE
    it.sortie() << "\a";
    return {};
}

FONCTION(fnGraphicsToolkit) {
    INUTILISE
    return {Valeur::texte("svg")};
}

FONCTION(fnMaxNumCompThreads) {
    INUTILISE
    return {Valeur::scalaire(1)};
}

FONCTION(fnGetpid) {
    INUTILISE
    return {Valeur::scalaire((double)identifiantProcessus())};
}


FONCTION(fnMfilename) {
    INUTILISE
    // Nom du fichier en cours : celui de la fonction si l'on est dedans,
    // sinon celui du script exécuté.
    // Un script s'exécute dans la portée de l'appelant, qui porte encore la
    // fonction d'où l'on vient : c'est le script qui dit où l'on est, « the
    // name of the file in which the function call occurs ».
    std::string chemin, classe;
    for (int k = it.profondeur() - 1; k >= 0; --k) {
        const Portee& p = it.porteeNumero(k);
        if (p.script) {
            chemin = p.script->fichier;
            break;
        }
        if (p.fonction && !p.fonction->fichier.empty()) {
            classe = p.fonction->classeProprietaire;
            const bool script = p.fonction->script || p.fonction->nom == "<script>";
            chemin = script && !it.fichierCourant.empty() ? it.fichierCourant
                                                           : p.fonction->fichier;
            break;
        }
    }
    if (chemin.empty()) chemin = it.fichierCourant;
    std::string mode = args.empty() ? std::string() : args[0].versTexte();
    if (chemin.empty()) return {Valeur::texte("")};
    fs::path p(chemin);
    if (mode == "fullpath") {
        std::error_code ec;
        fs::path absolu = fs::absolute(p, ec);
        if (ec) absolu = p;
        absolu.replace_extension();
        return {Valeur::texte(absolu.string())};
    }
    // « When called from a method, mfilename("class") returns the class name »
    if (mode == "class") return {Valeur::texte(classe)};
    return {Valeur::texte(p.stem().string())};
}


FONCTION(fnIsfolder) {
    INUTILISE
    exigerArguments(args, 1, 1, "isfolder");
    if (args[0].classe == Classe::Cellule) {
        Valeur r = Valeur::matriceDims(args[0].dims, 0.0);
        r.classe = Classe::Logique;
        for (std::size_t k = 0; k < args[0].cellules.size(); ++k) {
            std::error_code ec;
            r.re[k] = fs::is_directory(args[0].cellules[k].versTexte(), ec) ? 1.0 : 0.0;
        }
        return {r};
    }
    std::error_code ec;
    return {Valeur::booleen(fs::is_directory(args[0].versTexte(), ec))};
}

FONCTION(fnIsfile) {
    INUTILISE
    exigerArguments(args, 1, 1, "isfile");
    if (args[0].classe == Classe::Cellule) {
        Valeur r = Valeur::matriceDims(args[0].dims, 0.0);
        r.classe = Classe::Logique;
        for (std::size_t k = 0; k < args[0].cellules.size(); ++k) {
            std::error_code ec;
            r.re[k] = fs::is_regular_file(args[0].cellules[k].versTexte(), ec) ? 1.0 : 0.0;
        }
        return {r};
    }
    std::error_code ec;
    return {Valeur::booleen(fs::is_regular_file(args[0].versTexte(), ec))};
}


FONCTION(fnRacineToolbox) {
    INUTILISE
    // La racine réelle, telle que le démarrage l'a trouvée : la variable
    // d'environnement n'est pas toujours posée.
    return {Valeur::texte(it.racineToolbox())};
}

FONCTION(fnExecutable) {
    INUTILISE
    // Le chemin de l'interpréteur lui-même. MCC en a besoin : un lanceur
    // qui écrit « exec matlibre » ne marche que si l'interpréteur est dans
    // le PATH, ce qu'on ne peut pas supposer.
    std::error_code ec;
#if defined(_WIN32)
    char tampon[32768];
    DWORD n = GetModuleFileNameA(nullptr, tampon, (DWORD)sizeof(tampon));
    if (n > 0 && n < sizeof(tampon)) return {Valeur::texte(std::string(tampon, n))};
#elif defined(__APPLE__)
    // Sans /proc, macOS rendait « matlibre », que le lanceur de mcc ne
    // trouvait pas hors du PATH (test_litterature, sous macOS).
    char tampon[4096];
    uint32_t taille = sizeof(tampon);
    if (_NSGetExecutablePath(tampon, &taille) == 0) {
        fs::path chemin = fs::weakly_canonical(fs::path(tampon), ec);
        return {Valeur::texte(ec ? std::string(tampon) : chemin.string())};
    }
#else
    fs::path lien = fs::read_symlink("/proc/self/exe", ec);
    if (!ec && !lien.empty()) return {Valeur::texte(lien.string())};
    lien = fs::read_symlink("/proc/curproc/file", ec);
    if (!ec && !lien.empty()) return {Valeur::texte(lien.string())};
#endif
    return {Valeur::texte("matlibre")};
}

}  // namespace

void enregistrerSysteme(Interpreteur& it) {
    it.enregistrer("pwd", fnPwd, "systeme", "pwd  Dossier courant.");
    it.enregistrer("cd", fnCd, "systeme", "cd  Change de dossier.");
    it.enregistrer("dir", fnDir, "systeme", "dir  Liste un dossier.");
    it.enregistrer("ls", fnLs, "systeme", "ls  Liste un dossier.");
    it.enregistrer("mkdir", fnMkdir, "systeme", "mkdir  Cree un dossier.");
    it.enregistrer("rmdir", fnRmdir, "systeme", "rmdir  Supprime un dossier.");
    it.enregistrer("delete", fnDelete, "systeme", "delete  Supprime des fichiers.");
    it.enregistrer("isvalid", fnIsvalid, "systeme", "isvalid  Objet que rien n'a supprime.");
    it.enregistrer("isfolder", fnIsfolder, "systeme", "isfolder  Vrai pour un dossier.");
    it.enregistrer("matlibre_racine", fnRacineToolbox, "systeme",
                   "matlibre_racine  Dossier racine des toolboxes.");
    it.enregistrer("matlibre_executable", fnExecutable, "systeme",
                   "matlibre_executable  Chemin de l'interpreteur en cours.");
    it.enregistrer("isfile", fnIsfile, "systeme", "isfile  Vrai pour un fichier ordinaire.");
    it.enregistrer("mfilename", fnMfilename, "systeme",
                   "mfilename  Nom du fichier en cours d'execution.");
    it.enregistrer("copyfile", fnCopyfile, "systeme", "copyfile  Copie un fichier.");
    it.enregistrer("movefile", fnMovefile, "systeme", "movefile  Deplace un fichier.");
    it.enregistrer("fullfile", fnFullfile, "systeme", "fullfile  Assemble un chemin.");
    it.enregistrer("fileparts", fnFileparts, "systeme", "fileparts  Decompose un chemin.");
    it.enregistrer("filesep", fnFilesep, "systeme", "filesep  Separateur de chemin.");
    it.enregistrer("pathsep", fnPathsep, "systeme", "pathsep  Separateur de liste de chemins.");
    it.enregistrer("tempdir", fnTempdir, "systeme", "tempdir  Dossier temporaire.");
    it.enregistrer("tempname", fnTempname, "systeme", "tempname  Nom de fichier temporaire.");
    it.enregistrer("matlibre_dossier_prive", fnDossierPrive, "systeme",
                   "matlibre_dossier_prive  Dossier temporaire reserve a l'utilisateur.");
    it.enregistrer("getenv", fnGetenv, "systeme", "getenv  Variable d'environnement.");
    it.enregistrer("setenv", fnSetenv, "systeme", "setenv  Pose une variable d'environnement.");
    it.enregistrer("isenv", fnIsenv, "systeme",
                   "isenv  Dit si une variable d'environnement existe.");
    it.enregistrer("unsetenv", fnUnsetenv, "systeme",
                   "unsetenv  Efface une variable d'environnement.");
    it.enregistrer("matlibre_executer_entree", fnExecuterEntree, "systeme",
                   "matlibre_executer_entree  Commande qui lit un texte sur son entree.");
    it.enregistrer("system", fnSystem, "systeme", "system  Execute une commande du systeme.");
    it.enregistrer("unix", fnSystem, "systeme", "unix  Execute une commande du systeme.");
    it.enregistrer("dos", fnSystem, "systeme", "dos  Execute une commande du systeme.");
    it.enregistrer("computer", fnComputer, "systeme", "computer  Plateforme d'execution.");
    it.enregistrer("mexext", fnMexext, "systeme",
                   "mexext  Extension des fichiers MEX de cette plateforme.");
    it.enregistrer("version", fnVersion, "systeme", "version  Version de l'interpreteur.");
    it.enregistrer("ver", fnVer, "systeme", "ver  Version detaillee.");
    it.enregistrer("isunix", fnIsunix, "systeme", "isunix  Systeme de type UNIX ?");
    it.enregistrer("ispc", fnIspc, "systeme", "ispc  Systeme Windows ?");
    it.enregistrer("ismac", fnIsmac, "systeme", "ismac  Systeme macOS ?");
    it.enregistrer("addpath", fnAddpath, "systeme", "addpath  Ajoute au chemin de recherche.");
    it.enregistrer("rmpath", fnRmpath, "systeme", "rmpath  Retire du chemin de recherche.");
    it.enregistrer("path", fnPath, "systeme", "path  Chemin de recherche.");
    it.enregistrer("rehash", fnRehash, "systeme", "rehash  Reconstruit l'index du chemin.");
    it.enregistrer("which", fnWhich, "systeme", "which  Ou se trouve une fonction.");
    it.enregistrer("who", fnWho, "systeme", "who  Liste les variables.");
    it.enregistrer("openvar", fnOpenvar, "systeme",
                   "openvar  Ouvre une variable dans l'editeur de variables du bureau.");
    it.enregistrer("matlibre_inspecteur", fnInspecteur, "systeme",
                   "matlibre_inspecteur  Ouvre ou ferme l'inspecteur de donnees du bureau.");
    it.enregistrer("edit", fnEdit, "systeme",
                   "edit  Ouvre un fichier dans l'editeur du bureau, ou un script neuf.");
    it.enregistrer("whos", fnWhos, "systeme", "whos  Liste detaillee des variables.");
    it.enregistrer("clear", fnClear, "systeme", "clear  Efface des variables.");
    it.enregistrer("mlock", fnMlock, "systeme",
                   "mlock  Garde en memoire la fonction en cours, malgre clear.");
    it.enregistrer("munlock", fnMunlock, "systeme",
                   "munlock  Rend a clear une fonction que mlock gardait.");
    it.enregistrer("mislocked", fnMislocked, "systeme",
                   "mislocked  Dit si mlock garde une fonction en memoire.");
    it.enregistrer("matlibre_persistantes", fnPersistantes, "systeme",
                   "matlibre_persistantes  Lit ou remet les variables persistantes d'une "
                   "fonction.");
    it.enregistrer("clc", fnClc, "systeme", "clc  Efface l'ecran.");
    it.enregistrer("more", fnMore, "systeme", "more  Pagination (sans effet).");
    it.enregistrer("diary", fnDiary, "systeme", "diary  Journalise la session.");
    it.enregistrer("exit", fnExit, "systeme", "exit  Quitte l'interpreteur.");
    it.enregistrer("quit", fnExit, "systeme", "quit  Quitte l'interpreteur.");
    it.enregistrer("type", fnType, "systeme", "type  Affiche le source d'un fichier.");
    it.enregistrer("help", fnHelp, "systeme", "help  Aide d'une fonction.");
    it.enregistrer("doc", fnDoc, "systeme",
                   "doc  Documentation d'une fonction, mise en page.");
    it.enregistrer("matlibre_aide_structuree", fnAideStructuree, "systeme",
                   "matlibre_aide_structuree  Aide decoupee en sections.");
    it.enregistrer("lookfor", fnLookfor, "systeme", "lookfor  Cherche dans les aides.");
    it.enregistrer("matlibre_fonctions", fnDocFonctions, "systeme",
                   "matlibre_fonctions  Liste des fonctions natives et de leur groupe.");
    it.enregistrer("memory", fnMemory, "systeme", "memory  Memoire disponible.");
    it.enregistrer("beep", fnBeep, "systeme", "beep  Emet un bip.");
    it.enregistrer("graphics_toolkit", fnGraphicsToolkit, "systeme",
                   "graphics_toolkit  Moteur graphique utilise.");
    it.enregistrer("maxNumCompThreads", fnMaxNumCompThreads, "systeme",
                   "maxNumCompThreads  Nombre de fils de calcul.");
    it.enregistrer("getpid", fnGetpid, "systeme", "getpid  Identifiant du processus.");
}

}  // namespace matlibre
