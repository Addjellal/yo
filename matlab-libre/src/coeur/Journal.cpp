// Les copies de l'affichage : « diary » et les rapports de tests.
#include "matlibre/Journal.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <streambuf>
#include <vector>

#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

namespace {

// Écrit dans BASE et dans chaque copie.
class TamponDedouble : public std::streambuf {
public:
    explicit TamponDedouble(std::ostream& base) : base_(base) {}
    std::vector<std::shared_ptr<std::ostream>> copies;

protected:
    int overflow(int c) override {
        if (c == traits_type::eof()) return traits_type::not_eof(c);
        const char lettre = (char)c;
        xsputn(&lettre, 1);
        return c;
    }
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        base_.write(s, n);
        for (const auto& copie : copies) copie->write(s, n);
        return n;
    }
    int sync() override {
        base_.flush();
        for (const auto& copie : copies) copie->flush();
        return 0;
    }

private:
    std::ostream& base_;
};

}  // namespace

class FluxDedouble : public std::ostream {
public:
    explicit FluxDedouble(std::ostream& base) : std::ostream(nullptr), tampon(base) {
        rdbuf(&tampon);
    }
    TamponDedouble tampon;
};

Affichage::Affichage() = default;
Affichage::~Affichage() = default;

std::ostream& Affichage::avecCopies(std::ostream& base) {
    if (doubles_.empty()) return base;
    const auto d = doubles_.find(&base);
    return d == doubles_.end() || d->second->tampon.copies.empty() ? base : *d->second;
}

void Affichage::copier(std::ostream& base, const std::shared_ptr<std::ostream>& vers) {
    auto& double_ = doubles_[&base];
    if (!double_) double_ = std::make_unique<FluxDedouble>(base);
    auto& copies = double_->tampon.copies;
    // La sortie et les erreurs peuvent être un même flux : une seule copie.
    if (std::find(copies.begin(), copies.end(), vers) == copies.end()) copies.push_back(vers);
}

// Le flux dédoublé reste : celui qui écrit en ce moment peut le tenir.
void Affichage::retirerCopie(const std::shared_ptr<std::ostream>& vers) {
    for (auto& d : doubles_) {
        auto& copies = d.second->tampon.copies;
        copies.erase(std::remove(copies.begin(), copies.end(), vers), copies.end());
    }
}

void Affichage::ouvrirJournal(std::ostream& sortie, std::ostream& erreurs) {
    const auto fichier = std::make_shared<std::ofstream>(
        std::filesystem::u8path(nomJournal), std::ios::app | std::ios::binary);
    if (!*fichier)
        erreur("MatLibre:diary:cannotOpen", "Unable to open the diary file '" + nomJournal + "'.");
    fermerJournal();
    journal_ = fichier;
    copier(sortie, journal_);
    copier(erreurs, journal_);
}

void Affichage::fermerJournal() {
    if (!journal_) return;
    journal_->flush();
    retirerCopie(journal_);
    journal_.reset();
}

void Affichage::noterSaisie(const std::string& texte) {
    if (journal_) *journal_ << texte << std::flush;
}

DetournerAffichage::DetournerAffichage(Interpreteur& it, std::ostream& sortie,
                                       std::ostream* erreurs)
    : it_(it), sortie_(it.sortie_), erreurs_(it.erreur_) {
    it.sortie_ = &sortie;
    if (erreurs) it.erreur_ = erreurs;
}

DetournerAffichage::~DetournerAffichage() {
    it_.sortie_ = sortie_;
    it_.erreur_ = erreurs_;
}

}  // namespace matlibre
