// Deboguage.cpp — profileur et points d'arrêt.
#include "matlibre/Deboguage.h"

#include <algorithm>
#include <filesystem>
#include <limits>

namespace matlibre {
namespace {

std::string nomCourt(const std::string& chemin) {
    if (chemin.empty()) return chemin;
    std::filesystem::path p(chemin);
    return p.stem().string();
}

}  // namespace

void Profil::demarrer() {
    actif = true;
    pile.clear();
    tempsEnfants.clear();
    debut = 0.0;
}

void Profil::arreter() { actif = false; }

void Profil::effacer() {
    entrees.clear();
    pile.clear();
    tempsEnfants.clear();
}

void Profil::entrerAppel(const std::string& nom) {
    if (!actif) return;
    pile.emplace_back(nom, std::chrono::steady_clock::now());
    tempsEnfants.push_back(0.0);
}

void Profil::sortirAppel(const std::string& nom) {
    if (!actif || pile.empty()) return;
    auto fin = std::chrono::steady_clock::now();
    double total = std::chrono::duration<double>(fin - pile.back().second).count();
    double enfants = tempsEnfants.back();
    pile.pop_back();
    tempsEnfants.pop_back();
    if (!tempsEnfants.empty()) tempsEnfants.back() += total;
    EntreeProfil& e = entrees[nom];
    e.nom = nom;
    e.appels += 1;
    e.tempsTotal += total;
    e.tempsPropre += total - enfants;
}

void Profil::compterLigne(const std::string& fichier, int ligne) {
    if (!actif || !detailLignes || ligne <= 0) return;
    std::string nom = nomCourt(fichier);
    if (nom.empty()) return;
    EntreeProfil& e = entrees[nom];
    if (e.nom.empty()) e.nom = nom;
    e.lignes[ligne] += 1;
}

std::vector<EntreeProfil> Profil::classees() const {
    std::vector<EntreeProfil> v;
    v.reserve(entrees.size());
    for (const auto& kv : entrees) v.push_back(kv.second);
    std::sort(v.begin(), v.end(), [](const EntreeProfil& a, const EntreeProfil& b) {
        if (a.tempsPropre != b.tempsPropre) return a.tempsPropre > b.tempsPropre;
        return a.nom < b.nom;
    });
    return v;
}

bool ArretSi::vise(const std::string& identifiant) const {
    return tous || std::find(identifiants.begin(), identifiants.end(), identifiant) !=
                       identifiants.end();
}

bool Debogueur::finitPas(int hauteur) {
    switch (action) {
        case ActionDebogueur::PasAPas:
            return hauteur <= hauteurPause && --pasRestants <= 0;
        case ActionDebogueur::EntrerDedans: return true;
        case ActionDebogueur::SortirDe: return hauteur < hauteurPause;
        default: return false;
    }
}

bool Debogueur::passePoints(int hauteur) const {
    return action == ActionDebogueur::PasAPas && pasRestants == 0 && hauteur > hauteurPause;
}

void Debogueur::poser(const std::string& fichier, int ligne, const std::string& condition,
                      const std::string& chemin) {
    std::string nom = nomCourt(fichier);
    for (auto& p : points)
        if (p.fichier == nom && p.ligne == ligne) {
            p.condition = condition;
            if (!chemin.empty()) p.chemin = chemin;
            return;
        }
    PointArret p;
    p.fichier = nom;
    p.ligne = ligne;
    p.condition = condition;
    p.chemin = chemin;
    points.push_back(p);
    actif = true;
}

void Debogueur::retirer(const std::string& fichier, int ligne) {
    retirerEntre(fichier, ligne, ligne > 0 ? ligne : std::numeric_limits<int>::max());
}

void Debogueur::retirerEntre(const std::string& fichier, int debut, int fin) {
    std::string nom = nomCourt(fichier);
    points.erase(std::remove_if(points.begin(), points.end(),
                                [&](const PointArret& p) {
                                    return p.fichier == nom &&
                                           p.ligne >= debut && p.ligne <= fin;
                                }),
                 points.end());
    actif = !points.empty();
}

void Debogueur::toutRetirer() {
    points.clear();
    erreurs = erreursAttrapees = avertissements = ArretSi();
    actif = false;
}

}  // namespace matlibre
