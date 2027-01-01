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
    actif = chronometre = true;
    pile.clear();
    tempsEnfants.clear();
    debut = 0.0;
}

void Profil::arreter() {
    chronometre = false;
    actif = couverture != nullptr;
}

void Profil::couvrir(std::shared_ptr<Couverture> c, const std::string& corps) {
    heritee_ = std::move(c);
    fichierDuCorps = corps;
    couvrirMesures();
}

void Profil::activer(std::shared_ptr<Couverture> c) {
    couverture = std::move(c);
    connus_.clear();
    dernier_.clear();
    dernierFichier_ = nullptr;
    actif = chronometre || couverture != nullptr;
}

void Profil::couvrirMesures() {
    if (mesures_.empty()) {
        activer(heritee_);
        return;
    }
    // D'un fichier que l'on mesure aussi, le compte d'ici passe devant celui
    // que l'on partage avec d'autres fils : il s'y ajoutera en se fermant.
    std::vector<std::shared_ptr<Couverture::Fichier>> tous;
    if (heritee_) tous = heritee_->fichiers();
    for (const auto& kv : mesures_)
        tous.insert(tous.end(), kv.second.fichiers.begin(), kv.second.fichiers.end());
    activer(std::make_shared<Couverture>(std::move(tous)));
}

int Profil::ouvrirMesure(const std::vector<std::string>& chemins) {
    Mesure m;
    for (const std::string& chemin : chemins) {
        // Un même fichier sous deux noms, par un lien, ne compte qu'une fois.
        const std::string entier = Couverture::cheminEntier(chemin);
        if (std::any_of(m.fichiers.begin(), m.fichiers.end(), [&](const auto& g) {
                return Couverture::cheminEntier(g->chemin) == entier;
            }))
            continue;
        std::shared_ptr<Couverture::Fichier> f;
        for (const auto& kv : mesures_)
            for (const auto& g : kv.second.fichiers)
                if (Couverture::cheminEntier(g->chemin) == entier) f = g;
        if (!f) f = Couverture::relever(chemin);
        std::vector<long long> avant(f->unites.size());
        for (std::size_t k = 0; k < avant.size(); ++k) avant[k] = f->comptes[k];
        m.fichiers.push_back(f);
        m.avant.push_back(std::move(avant));
    }
    const int numero = prochaineMesure_++;
    mesures_[numero] = std::move(m);
    couvrirMesures();
    return numero;
}

// Ce que F a compté va à la mesure héritée, quand plus rien d'ici ne le lit.
void Profil::rendreAHeritee(const Couverture::Fichier& f) {
    if (!heritee_) return;
    for (const auto& kv : mesures_)
        for (const auto& g : kv.second.fichiers)
            if (g.get() == &f) return;
    Couverture::Fichier* h = heritee_->fichier(Couverture::cheminEntier(f.chemin));
    if (!h || h->unites.size() != f.unites.size()) return;
    for (std::size_t k = 0; k < f.unites.size(); ++k)
        h->comptes[k].fetch_add(f.comptes[k], std::memory_order_relaxed);
}

Profil::Mesure Profil::fermerMesure(int numero) {
    auto p = mesures_.find(numero);
    if (p == mesures_.end()) return {};
    Mesure m = std::move(p->second);
    mesures_.erase(p);
    for (const auto& f : m.fichiers) rendreAHeritee(*f);
    couvrirMesures();
    for (std::size_t f = 0; f < m.fichiers.size(); ++f)
        for (std::size_t k = 0; k < m.avant[f].size(); ++k)
            m.avant[f][k] = m.fichiers[f]->comptes[k] - m.avant[f][k];
    return m;
}

Couverture::Fichier* Profil::fichierCouvert(const std::string& fichier) {
    if (!couverture || fichier.empty()) return nullptr;
    if (fichier == dernier_) return dernierFichier_;
    auto p = connus_.find(fichier);
    if (p == connus_.end())
        p = connus_.emplace(fichier, couverture->fichier(Couverture::cheminEntier(fichier)))
                .first;
    dernier_ = fichier;
    return dernierFichier_ = p->second;
}

void Profil::compterInstruction(const std::string& fichier, unsigned unite) {
    if (Couverture::Fichier* f = fichierCouvert(fichier)) f->compter(unite, false);
}

void Profil::compterFonction(const std::string& fichier, unsigned unite) {
    if (Couverture::Fichier* f = fichierCouvert(fichier)) f->compter(unite, true);
}

void Profil::effacer() {
    entrees.clear();
    pile.clear();
    tempsEnfants.clear();
}

void Profil::entrerAppel(const std::string& nom) {
    if (!chronometre) return;
    pile.emplace_back(nom, std::chrono::steady_clock::now());
    tempsEnfants.push_back(0.0);
}

void Profil::sortirAppel(const std::string& nom) {
    if (!chronometre || pile.empty()) return;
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
    if (!chronometre || !detailLignes || ligne <= 0) return;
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
