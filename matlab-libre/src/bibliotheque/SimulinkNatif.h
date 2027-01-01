// SimulinkNatif.h — ce que la boucle du solveur (SimulinkPas.cpp) demande à
// la passe de calcul (SimulinkNatif.cpp). En-tête interne aux deux fichiers.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

#include "matlibre/Interpreteur.h"
#include "matlibre/Valeur.h"

namespace matlibre::simulink {

// Les tables du simulateur, dans l'ordre où TABLESNATIVES les met bout à bout
// dans un seul vecteur (matlibre_sl_executer.m) : l'interpréteur recopie ses
// arguments, et un vecteur se recopie d'une traite. Les rangs y comptent à partir de 1.
enum Table {
    kCode, kSub, kMode, kGrp, kGarde, kOk, kGele, kZmA, kCast,
    kOA, kOB, kED, kEA, kEB, kPA, kZA, kXA, kXB, kNIn, kNOut, kPd, kPoA, kPoB,
    kDirect, kRetardAvance, kEnroule, kType, kArrondi, kSaturer, kFixes, kDivers,
    kTenue, kRevient, kInitiales, kContinus, kAMettreAJour,
    kEnroulement, kBoucles,
    // ce que lit la seule boucle du solveur
    kListeMajeure, kListeMineure, kJournal, kPeriodes, kDecalages, kBornes,
    kPassages, kCassures, kImpulsions, kNombre
};

// Les fonctions de l'interpréteur, sur un nombre : max(NaN, x) vaut x.
inline double plusPetit(double x, double y) {
    if (std::isnan(x)) return y;
    if (std::isnan(y)) return x;
    return std::min(x, y);
}
inline double plusGrand(double x, double y) {
    if (std::isnan(x)) return y;
    if (std::isnan(y)) return x;
    return std::max(x, y);
}
inline double signe(double x) { return (double)((x > 0) - (x < 0)); }
// Un exposant que le compilateur ne voit pas : d'un « pow(x, 2.0) » écrit en
// clair il fait x*x, et de « pow(2.0, x) » un exp2, qui n'ont pas toujours le
// dernier bit de pow.
inline double puissance(double x, double y) {
    volatile double base = x, exposant = y;
    return std::pow(base, exposant);
}
inline double modulo(double x, double y) {
    if (y == 0) return x;
    double r = std::fmod(x, y);
    if (r != 0 && ((r < 0) != (y < 0))) r += y;
    return r == 0 ? 0.0 : r;
}

// La passe de calcul. Chaque méthode part du rang ICI de sa liste et rend
// celui du premier bloc qu'elle ne sait pas calculer, ou un de plus que la
// liste.
class Passe {
public:
    virtual ~Passe() = default;
    virtual std::size_t passe(const Valeur& liste, std::size_t ici, Valeur& V, Valeur& Z,
                              const Valeur& x, double t, bool majeur, const Valeur& touche) = 0;
    virtual std::size_t derivees(std::size_t ici, Valeur& dx, const Valeur& V, const Valeur& x,
                                 const Valeur& satures) = 0;
    virtual std::size_t majs(std::size_t ici, const Valeur& V, Valeur& Z, double t,
                             const Valeur& touche) = 0;

    const double* table(Table quoi) const { return t_[quoi]; }
    std::size_t longueur(Table quoi) const { return n_[quoi]; }
    // N paramètres à partir du rang P ; nul s'ils débordent.
    const double* parametres(std::size_t p, std::size_t n) const {
        return p >= 1 && p + n - 1 <= nP_ ? P_ + p - 1 : nullptr;
    }

    // W états du bloc K, ramenés entre les bornes de leur enroulement.
    bool enrouler(std::size_t k, double* x, std::size_t w) const {
        const std::size_t debut = (std::size_t)t_[kEnroule][k];
        if (debut < 1 || debut - 1 + 2 * w > n_[kEnroulement]) return false;
        const double* bas = t_[kEnroulement] + debut - 1;
        const double* haut = bas + w;
        for (std::size_t i = 0; i < w; ++i) {
            const double L = haut[i] - bas[i];
            if (std::isfinite(L) && (x[i] >= haut[i] || x[i] < bas[i]))
                x[i] = bas[i] + modulo(x[i] - bas[i], L);
        }
        return true;
    }

    // Le carnet de ce qui s'écrit dans Z, pour y revenir : un grand retard y
    // range des milliers de nombres, et un pas n'en change que quelques-uns.
    void tenirCarnet(bool oui) {
        carnetOuvert_ = oui;
        pages_.clear();
        anciens_.clear();
    }
    // Une passe sur une copie de Z n'a rien à y noter.
    void suspendreCarnet(bool oui) { carnetOuvert_ = !oui; }
    std::size_t marque() const { return pages_.size(); }
    void revenir(Valeur& Z, std::size_t marque) {
        while (pages_.size() > marque) {
            const Page page = pages_.back();
            pages_.pop_back();
            const double* avant = anciens_.data() + (anciens_.size() - page.n);
            std::copy(avant, avant + page.n, Z.re.data() + page.debut);
            anciens_.resize(anciens_.size() - page.n);
        }
    }

protected:
    const double* t_[kNombre] = {};
    std::size_t n_[kNombre] = {};
    const double* P_ = nullptr;
    std::size_t nP_ = 0;

    // Le carnet ouvert le temps d'un essai, que l'on défait ou que l'on
    // oublie : celui d'un pas, s'il y en a un, continue au-dessous.
    bool ouvrirCarnet(bool oui) {
        const bool avant = carnetOuvert_;
        carnetOuvert_ = oui;
        return avant;
    }
    void oublier(std::size_t marque) {
        while (pages_.size() > marque) {
            anciens_.resize(anciens_.size() - pages_.back().n);
            pages_.pop_back();
        }
    }
    void noterAncien(const double* z, std::size_t debut, std::size_t n) {
        if (!carnetOuvert_) return;
        pages_.push_back({debut, n});
        anciens_.insert(anciens_.end(), z + debut, z + debut + n);
    }

private:
    struct Page {
        std::size_t debut, n;
    };
    bool carnetOuvert_ = false;
    std::vector<Page> pages_;
    std::vector<double> anciens_;
};

std::unique_ptr<Passe> nouvellePasse(Interpreteur& it, const Valeur& tables,
                                     const Valeur& parametres);

// Les actions « pasfixes » et « pasvariables » de matlibre_sl_natif.
std::vector<Valeur> pasFixes(Interpreteur& it, Arguments& args);
std::vector<Valeur> pasVariables(Interpreteur& it, Arguments& args);

}  // namespace matlibre::simulink
