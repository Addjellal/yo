// Couverture.cpp — les unités d'un fichier, et leurs compteurs.
#include "matlibre/Couverture.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "matlibre/Analyseur.h"
#include "matlibre/Erreur.h"
#include "matlibre/Unites.h"

namespace matlibre {
namespace fs = std::filesystem;

std::string Couverture::cheminEntier(const std::string& chemin) {
    std::error_code ec;
    const fs::path p = fs::weakly_canonical(fs::absolute(fs::path(chemin), ec), ec);
    return ec ? chemin : p.string();
}

std::shared_ptr<Couverture::Fichier> Couverture::relever(const std::string& chemin) {
    std::ifstream flux(chemin, std::ios::binary);
    if (!flux) erreur("MATLAB:fileNotFound", "Unable to open file '" + chemin + "'.");
    std::ostringstream texte;
    texte << flux.rdbuf();
    const std::string source = texte.str();
    auto f = std::make_shared<Fichier>();
    f->chemin = chemin;
    compiler(source, chemin, &f->unites);
    // Le relevé d'un corps précède celui de ce qui l'entoure.
    std::stable_sort(f->unites.begin(), f->unites.end(),
                     [](const UniteCouverte& a, const UniteCouverte& b) {
                         return a.ligne != b.ligne ? a.ligne < b.ligne : a.colonne < b.colonne;
                     });
    std::vector<std::string> lignes;
    std::istringstream lecture(source);
    for (std::string l; std::getline(lecture, l);) lignes.push_back(l);
    auto enUnites = [&lignes](int ligne, int octets) {
        if (ligne < 1 || (std::size_t)ligne > lignes.size() || octets <= 0) return 0;
        return (int)compterUnites(lignes[(std::size_t)ligne - 1].substr(0, (std::size_t)octets));
    };
    f->comptes = std::make_unique<std::atomic<long long>[]>(f->unites.size());
    for (std::size_t k = 0; k < f->unites.size(); ++k) {
        UniteCouverte& u = f->unites[k];
        u.colonne = enUnites(u.ligne, u.colonne - 1) + 1;
        u.colonneFin = enUnites(u.ligneFin, u.colonneFin - 1);
        f->comptes[k] = 0;
        (u.fonction.empty() ? f->instructions_ : f->fonctions_).emplace(u.cle, k);
    }
    return f;
}

Couverture::Couverture(std::vector<std::shared_ptr<Fichier>> fichiers)
    : fichiers_(std::move(fichiers)) {
    for (const auto& f : fichiers_) parChemin_[cheminEntier(f->chemin)] = f.get();
}

Couverture::Fichier* Couverture::fichier(const std::string& chemin) const {
    const auto p = parChemin_.find(chemin);
    return p == parChemin_.end() ? nullptr : p->second;
}

}  // namespace matlibre
