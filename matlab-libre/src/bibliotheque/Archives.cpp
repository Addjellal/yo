// Archives.cpp — ZIP et UNZIP, sans commande extérieure.
//
// Le format lui-même est dans ArchiveZip.cpp.
//
// C'est ce qui permet de lire un modèle .slx de Simulink — une archive de
// fichiers XML — partout, là où ZIP et UNZIP passaient par les commandes
// « zip » et « unzip » du système, absentes de Windows.
//
// À l'écriture, les entrées sont stockées : l'archive est valide et se
// relit avec n'importe quel outil, au prix de la place.
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "matlibre/ArchiveZip.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

namespace fs = std::filesystem;

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

namespace {

struct Entree {
    std::string nom;
    std::string contenu;
};

void ecrireArchive(const std::string& fichier, const std::vector<Entree>& entrees) {
    std::vector<EntreeZip> rangees;
    for (const Entree& e : entrees) rangees.push_back(entreeZip(e.nom, e.contenu, false));
    const std::string d = archiveZip(rangees);
    std::ofstream f(fichier, std::ios::binary);
    if (!f)
        erreur("MATLAB:zip:cannotOpenFile", "Unable to write the ZIP archive '" + fichier + "'.");
    f.write(d.data(), (std::streamsize)d.size());
}

std::vector<std::string> listeDeNoms(const Valeur& v) {
    std::vector<std::string> noms;
    if (v.classe == Classe::Cellule) {
        for (const Valeur& c : v.cellules) noms.push_back(c.versTexte());
    } else if (v.estChaine()) {
        for (const auto& c : v.chaines) noms.push_back(c);
    } else {
        noms.push_back(v.versTexte());
    }
    return noms;
}

// Un nom d'entrée ne sort pas du dossier de destination : « ../x » ou un
// chemin absolu dans une archive hostile écriraient n'importe où.
bool nomSur(const std::string& nom) {
    if (nom.empty() || nom[0] == '/' || nom[0] == '\\') return false;
    if (nom.size() > 1 && nom[1] == ':') return false;
    fs::path chemin(nom);
    for (const auto& partie : chemin)
        if (partie == "..") return false;
    return true;
}

}  // namespace

// unzip(archive, dossier) : extrait, et rend les chemins des fichiers.
FONCTION(fnUnzip) {
    INUTILISE
    exigerArguments(args, 1, 2, "unzip");
    const std::string archive = args[0].versTexte();
    const fs::path dossier = args.size() > 1 ? fs::path(args[1].versTexte()) : fs::current_path();
    const std::vector<EntreeZip> entrees = lireArchiveZip(archive);
    // Tout décompresser d'abord : une archive abîmée n'écrit rien.
    std::vector<std::string> contenus;
    for (const EntreeZip& e : entrees) contenus.push_back(contenuZip(e));
    std::vector<Valeur> chemins;
    for (std::size_t k = 0; k < entrees.size(); ++k) {
        const EntreeZip& e = entrees[k];
        if (!nomSur(e.nom))
            erreur("MATLAB:unzip:invalidEntry",
                   "The ZIP entry '" + e.nom + "' would be written outside the output folder.");
        const fs::path cible = dossier / fs::path(e.nom);
        std::error_code ec;
        if (!e.nom.empty() && (e.nom.back() == '/' || e.nom.back() == '\\')) {
            fs::create_directories(cible, ec);
            continue;
        }
        fs::create_directories(cible.parent_path(), ec);
        std::ofstream f(cible, std::ios::binary);
        if (!f)
            erreur("MATLAB:unzip:cannotWriteFile", "Unable to write '" + cible.string() + "'.");
        f.write(contenus[k].data(), (std::streamsize)contenus[k].size());
        chemins.push_back(Valeur::texte(cible.string()));
    }
    Interpreteur::signalerFichiersChanges();
    return {Valeur::celluleLigne(chemins)};
}

// zip(archive, fichiers, racine) : les fichiers — ou les dossiers, pris
// avec leur contenu — sont rangés sous leur chemin relatif à la racine.
FONCTION(fnZip) {
    INUTILISE
    exigerArguments(args, 2, 3, "zip");
    std::string archive = args[0].versTexte();
    if (fs::path(archive).extension().empty()) archive += ".zip";
    const fs::path racine = args.size() > 2 ? fs::path(args[2].versTexte()) : fs::current_path();
    std::vector<Entree> entrees;
    std::vector<Valeur> noms;
    auto ajouter = [&](const fs::path& chemin, const std::string& nom) {
        std::ifstream f(chemin, std::ios::binary);
        if (!f) erreur("MATLAB:zip:fileNotFound", "File '" + chemin.string() + "' not found.");
        std::ostringstream ss;
        ss << f.rdbuf();
        entrees.push_back({nom, ss.str()});
        noms.push_back(Valeur::texte(nom));
    };
    for (const std::string& demande : listeDeNoms(args[1])) {
        fs::path chemin = fs::path(demande);
        if (chemin.is_relative()) chemin = racine / chemin;
        std::error_code ec;
        if (fs::is_directory(chemin, ec)) {
            for (const auto& e : fs::recursive_directory_iterator(chemin, ec)) {
                if (!e.is_regular_file()) continue;
                ajouter(e.path(), fs::relative(e.path(), racine, ec).generic_string());
            }
            continue;
        }
        if (!fs::exists(chemin, ec))
            erreur("MATLAB:zip:fileNotFound", "File '" + demande + "' not found.");
        std::string nom = fs::relative(chemin, racine, ec).generic_string();
        if (nom.empty() || !nomSur(nom)) nom = chemin.filename().generic_string();
        ajouter(chemin, nom);
    }
    ecrireArchive(archive, entrees);
    return {Valeur::celluleLigne(noms)};
}

void enregistrerArchives(Interpreteur& it) {
    it.enregistrer("unzip", fnUnzip, "es", "unzip  Extrait une archive ZIP.");
    it.enregistrer("zip", fnZip, "es", "zip  Fabrique une archive ZIP.");
}

}  // namespace matlibre
