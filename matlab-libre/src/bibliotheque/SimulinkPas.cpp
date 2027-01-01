// SimulinkPas.cpp — la boucle du solveur d'un schéma-bloc, en C++.
//
// Le simulateur de Simulink est écrit en langage MATLAB
// (toolbox/simulink/matlibre_sl_executer.m), et ses blocs se calculent en
// C++ (SimulinkNatif.cpp). Entre deux passes de blocs, la boucle du solveur
// — les étages d'une formule de Runge et Kutta, l'estimation de l'erreur,
// les passages par zéro — coûtait dix à cent fois les blocs eux-mêmes. Elle
// se fait ici, pas entier après pas entier.
//
// Ce que ce fichier ne sait pas faire, il ne l'essaie pas à moitié : un bloc
// qui n'est pas natif, une valeur qui n'est plus finie, un pas au plancher,
// un arrêt demandé, et le pas revient à son début. Le simulateur le refait
// alors par son chemin à lui, avec ses messages, puis rend la main.
//
// La règle est celle de SimulinkNatif.cpp : une formule se recopie, elle ne
// se simplifie pas ; les deux chemins rendent les mêmes nombres, au bit près
// (tests/scripts/test_simulink_natif.m). Chaque méthode porte le nom de la
// fonction du simulateur qu'elle recopie.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

#include "SimulinkNatif.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Operations.h"

namespace matlibre::simulink {
namespace {

using Vecteur = std::vector<double>;

// Le pas en cours ne se fait pas ici.
struct PasRendu {};

double toleranceTemps(double t) { return 1e-10 * plusGrand(1, std::fabs(t)); }

double epsilonDe(double x) {
    if (x == 0) return 4.940656458412465e-324;
    return puissance(2.0, std::floor(std::log2(std::fabs(x))) - 52.0);
}

Vecteur nombres(const Valeur& v) {
    if (v.estComplexe())
        erreur("Simulink:natif:Tables", "matlibre_sl_natif: the solver settings must be real.");
    return Vecteur(v.re.begin(), v.re.end());
}
Valeur colonne(const Vecteur& v) {
    Valeur r = Valeur::matrice((int)v.size(), 1);
    std::copy(v.begin(), v.end(), r.re.begin());
    return r;
}
bool tousFinis(const double* x, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        if (!std::isfinite(x[i])) return false;
    return true;
}

// Un signal, ou un paramètre : un scalaire vaut pour toute la largeur.
struct Signal {
    const double* p = nullptr;
    std::size_t n = 0;
    double operator[](std::size_t i) const { return n == 1 ? p[0] : p[i]; }
};

// Ce que les deux boucles, à pas fixe et à pas variable, ont en commun.
class Boucle {
protected:
    Boucle(Interpreteur& it, Arguments& args)
        : m(nouvellePasse(it, args[1], args[2])), V(std::move(args[3])), Z(std::move(args[4])),
          x(std::move(args[5])), nx(x.re.size()), majeure(liste(kListeMajeure)),
          mineure(liste(kListeMineure)), dx(Valeur::matrice((int)nx, 1)),
          xs(dx) {
        permis = !V.estComplexe() && !Z.estComplexe() && !x.estComplexe();
    }

    std::unique_ptr<Passe> m;
    Valeur V, Z, x;
    std::size_t nx;
    Valeur majeure, mineure, touche, satures, dx;
    bool permis = true, infini = false;
    Vecteur releve, etats;   // ce qui s'est relevé, colonne après colonne

    // Un tableau de Butcher : la ligne S de A, jusqu'à l'étage d'avant, en
    // colonne, puis les poids.
    std::vector<Valeur> lignesA, pentes;
    Valeur poids;
    Vecteur c;
    std::size_t nEtages = 0;

    Valeur liste(Table quoi) const {
        return colonne(Vecteur(m->table(quoi), m->table(quoi) + m->longueur(quoi)));
    }
    std::size_t rang(Table quoi, std::size_t k) const { return (std::size_t)m->table(quoi)[k]; }
    std::size_t bloc(Table quoi, std::size_t q) const {
        const double k = m->table(quoi)[q];
        if (k < 1 || k > (double)m->longueur(kCode)) throw PasRendu{};
        return (std::size_t)k - 1;
    }
    const double* parametres(std::size_t p, std::size_t n) const {
        const double* r = m->parametres(p, n);
        if (!r) throw PasRendu{};
        return r;
    }
    // L'entrée J (à partir de 1) du bloc K.
    Signal entree(std::size_t k, std::size_t j) const {
        const std::size_t e = rang(kED, k) + j - 1;
        if (e >= m->longueur(kEA)) throw PasRendu{};
        const std::size_t a = rang(kEA, e), b = rang(kEB, e);
        if (a < 1 || b < a || b > V_->re.size()) throw PasRendu{};
        return {V_->re.data() + a - 1, b - a + 1};
    }
    std::size_t largeur(std::size_t k) const { return rang(kOB, k) - rang(kOA, k) + 1; }

    void lireTableau(const Valeur& A, const Valeur& b, const Valeur& instants) {
        nEtages = b.re.size();
        c = nombres(instants);
        poids = Valeur::matrice((int)nEtages, 1);
        std::copy(b.re.begin(), b.re.end(), poids.re.begin());
        for (std::size_t s = 1; s < nEtages; ++s) {
            Valeur ligne = Valeur::matrice((int)s, 1);
            for (std::size_t j = 0; j < s; ++j) ligne.re[j] = A.re[s + j * nEtages];
            lignesA.push_back(std::move(ligne));
        }
        for (std::size_t s = 1; s <= nEtages; ++s)
            pentes.push_back(Valeur::matrice((int)nx, (int)s));
    }

    void passer(const Valeur& blocs, Valeur& v, Valeur& z, const Valeur& etat, double t,
                bool majeur, const Valeur& groupes) {
        if (m->passe(blocs, 1, v, z, etat, t, majeur, groupes) <= blocs.re.size())
            throw PasRendu{};
    }

    // Les dérivées, dans DX.
    void derivees(const Valeur& v, const Valeur& etat) {
        std::fill(dx.re.begin(), dx.re.end(), 0.0);
        if (m->derivees(1, dx, v, etat, satures) <= m->longueur(kContinus)) throw PasRendu{};
    }

    void majs(double t) {
        if (m->majs(1, V, Z, t, touche) <= m->longueur(kAMettreAJour)) throw PasRendu{};
    }

    // Les COMBIEN premières pentes, pesées : le produit même de
    // l'interpréteur, car BLAS n'additionne pas toujours dans l'ordre.
    void combiner(const double* K, std::size_t combien, const Valeur& coefficients, Vecteur& r) {
        Valeur& k = pentes[combien - 1];
        std::copy(K, K + nx * combien, k.re.begin());
        const Valeur p = operationBinaire("*", k, coefficients);
        r.assign(p.re.begin(), p.re.end());
        if (r.size() != nx) throw PasRendu{};
    }

    // Les étages d'un pas de Runge et Kutta, à partir de K(:, 1). Ils
    // laissent leur dernière passe dans V et dans Z, comme le simulateur.
    void etages(Vecteur& K, double t, double h) {
        Vecteur somme;
        for (std::size_t s = 1; s < nEtages; ++s) {
            combiner(K.data(), s, lignesA[s - 1], somme);
            for (std::size_t i = 0; i < nx; ++i) xs.re[i] = x.re[i] + h * somme[i];
            borner(xs);
            passer(mineure, V, Z, xs, t + c[s] * h, false, touche);
            derivees(V, xs);
            std::copy(dx.re.begin(), dx.re.end(), K.begin() + (std::ptrdiff_t)(nx * s));
        }
    }

    // Les intégrateurs bornés, et ceux dont l'état s'enroule.
    void borner(Valeur& etat) {
        for (std::size_t q = 0; q < m->longueur(kBornes); ++q) {
            const std::size_t k = bloc(kBornes, q), a = rang(kXA, k), w = rang(kXB, k) - a + 1;
            if (rang(kCode, k) != 70) throw PasRendu{};
            double* e = etat.re.data() + a - 1;
            if (m->table(kEnroule)[k] != 0) {
                if (!m->enrouler(k, e, w)) throw PasRendu{};
                continue;
            }
            const double* p = parametres(rang(kPA, k) + 1, 2 * w);
            for (std::size_t i = 0; i < w; ++i) e[i] = plusPetit(plusGrand(e[i], p[w + i]), p[i]);
        }
    }

    void relever(const Valeur& v, const Valeur& etat) {
        const double* journal = m->table(kJournal);
        const double* valeurs = v.re.data();
        for (std::size_t q = 0; q < m->longueur(kJournal); ++q)
            releve.push_back(valeurs[(std::size_t)journal[q] - 1]);
        etats.insert(etats.end(), etat.re.begin(), etat.re.end());
    }
    static Valeur enColonnes(const Vecteur& v, std::size_t lignes, std::size_t colonnes) {
        Valeur r = Valeur::matrice((int)lignes, (int)colonnes);
        std::copy(v.begin(), v.end(), r.re.begin());
        return r;
    }

    void lireDans(const Valeur& v) { V_ = &v; }

private:
    const Valeur* V_ = &V;   // où ENTREE lit les signaux
    Valeur xs;
};

// ------------------------------------------------------------------ pas fixe

// [V,Z,X,FAITS,BUTE,RELEVE,ETATS] = matlibre_sl_natif('pasfixes', TABLES, P,
// V, Z, X, INSTANTS, R, I, A, B, C, [H, INFINI, NMAX]) : les pas des instants
// R, R + 1, ..., NMAX au plus. BUTE dit que le suivant se fait ailleurs.
class PasFixes : Boucle {
public:
    PasFixes(Interpreteur& it, Arguments& args) : Boucle(it, args), instants(nombres(args[6])) {
        debut = (std::size_t)args[7].scal();
        rangDuPremier = args[8].scal();
        lireTableau(args[9], args[10], args[11]);
        const Vecteur r = nombres(args[12]);
        h = r.at(0);
        infini = r.at(1) != 0;
        nMax = (std::size_t)r.at(2);
        touche = Valeur::matrice(1, (int)m->longueur(kPeriodes));
        K.resize(nx * nEtages);
    }

    std::vector<Valeur> faire() {
        std::size_t faits = 0;
        bool bute = !permis;
        m->tenirCarnet(true);
        Vecteur vAvant, xAvant;
        while (!bute && faits < nMax && debut + faits <= instants.size()) {
            verifierInterruption();
            vAvant.assign(V.re.begin(), V.re.end());
            xAvant.assign(x.re.begin(), x.re.end());
            m->tenirCarnet(true);
            try {
                unPas(instants[debut + faits - 1], rangDuPremier + (double)faits);
                ++faits;
            } catch (const PasRendu&) {
                bute = true;
            } catch (const ErreurMatlab&) {
                bute = true;   // le simulateur refait le pas, et la dit
            }
            if (!bute) continue;
            std::copy(vAvant.begin(), vAvant.end(), V.re.begin());
            std::copy(xAvant.begin(), xAvant.end(), x.re.begin());
            m->revenir(Z, 0);
            releve.resize(faits * m->longueur(kJournal));
            etats.resize(faits * nx);
        }
        return {std::move(V), std::move(Z), std::move(x), Valeur::scalaire((double)faits),
                Valeur::booleen(bute), enColonnes(releve, m->longueur(kJournal), faits),
                enColonnes(etats, nx, faits)};
    }

private:
    Vecteur instants, K;
    std::size_t debut = 1, nMax = 0;
    double rangDuPremier = 0, h = 0;

    void unPas(double t, double i) {
        const double* periodes = m->table(kPeriodes);
        const double* decalages = m->table(kDecalages);
        for (std::size_t g = 0; g < touche.re.size(); ++g)
            touche.re[g] = i >= decalages[g] && modulo(i - decalages[g], periodes[g]) == 0;
        passer(majeure, V, Z, x, t, true, touche);
        if (infini && !tousFinis(V.re.data(), V.re.size())) throw PasRendu{};
        relever(V, x);
        if (Z.re.empty() || Z.re[0] != 0) throw PasRendu{};   // un arrêt demandé
        if (nx > 0) {
            derivees(V, x);
            if (!tousFinis(dx.re.data(), nx)) throw PasRendu{};
            std::copy(dx.re.begin(), dx.re.end(), K.begin());
        }
        majs(t);
        if (nx == 0) return;
        if (nEtages == 1) {
            for (std::size_t j = 0; j < nx; ++j) x.re[j] = x.re[j] + h * K[j];
        } else {
            etages(K, t, h);
            Vecteur somme;
            combiner(K.data(), nEtages, poids, somme);
            for (std::size_t j = 0; j < nx; ++j) x.re[j] = x.re[j] + h * somme[j];
        }
        borner(x);
    }
};

// -------------------------------------------------------------- pas variable

// Ce que la boucle à pas variable porte d'un pas à l'autre, hors de V, Z et X.
struct Etat {
    double t = 0, hPropose = 0, hForce = 0;
    bool propose = false, force = false;   // vides, ou non, dans le simulateur
    double consecutifs = 0;
    bool sansZC = false, desactive = false;
    std::size_t iImpose = 1;
    Vecteur rangs, prochain, avant, maxAbs, atol;
};

// matlibre_sl_natif('pasvariables', TABLES, P, V, Z, X, REGLAGES, ETAT, TOUCHE,
// RANGS, PROCHAIN, AVANT, MAXABS, ATOL, SATURES, IMPOSES, A, B, BE, C) ; les
// sorties sont celles de PASVARIABLES, dans le simulateur.
class PasVariables : Boucle {
public:
    PasVariables(Interpreteur& it, Arguments& args) : Boucle(it, args) {
        const Vecteur r = nombres(args[6]), d = nombres(args[7]);
        std::size_t q = 0;
        tFinal = r.at(q++);
        pasMax = r.at(q++);
        pasMin = r.at(q++);
        rtol = r.at(q++);
        echelleAuto = r.at(q++) != 0;
        ordre = r.at(q++);
        discret = r.at(q++) != 0;
        affiner = r.at(q++);
        tous = r.at(q++) != 0;
        infini = r.at(q++) != 0;
        adaptatif = r.at(q++) != 0;
        seuilZC = r.at(q++);
        toleranceZC = r.at(q++);
        maxZC = r.at(q++);
        maxColonnes = (std::size_t)r.at(q++);
        pasPermis = r.at(q++);
        cibleSuspension = r.at(q++);
        dejaFaits = r.at(q++);
        e.t = d.at(0);
        e.hPropose = d.at(1);
        e.propose = !std::isnan(d[1]);
        e.hForce = d.at(2);
        e.force = !std::isnan(d[2]);
        e.consecutifs = d.at(3);
        e.sansZC = d.at(4) != 0;
        e.desactive = d.at(5) != 0;
        e.iImpose = (std::size_t)d.at(6);
        touche = args[8];
        e.rangs = nombres(args[9]);
        e.prochain = nombres(args[10]);
        e.avant = nombres(args[11]);
        e.maxAbs = nombres(args[12]);
        e.atol = nombres(args[13]);
        satures = args[14];
        imposes = nombres(args[15]);
        lireTableau(args[16], args[17], args[19]);
        const Vecteur b = nombres(args[17]), bE = nombres(args[18]);
        ecartPoids = Valeur::matrice((int)nEtages, 1);
        for (std::size_t s = 0; s < nEtages; ++s) ecartPoids.re[s] = b[s] - bE.at(s);
        k1.resize(nx);
        xNouveau = Valeur::matrice((int)nx, 1);
        const std::size_t G = m->longueur(kPeriodes);
        permis = permis && satures.re.size() == nx && touche.re.size() == G &&
                 e.rangs.size() == G && e.prochain.size() == G && e.maxAbs.size() == nx &&
                 e.atol.size() == nx;
    }

    std::vector<Valeur> faire() {
        double faits = 0;
        bool bute = !permis;
        m->tenirCarnet(true);
        Etat avantLePas;
        Vecteur vAvant, xAvant, toucheAvant, saturesAvant;
        while (!bute && temps.size() < maxColonnes &&
               (std::isinf(tFinal) || e.t < tFinal - toleranceTemps(tFinal))) {
            if (faits >= pasPermis ||
                ((faits > 0 || dejaFaits > 0) && e.t >= cibleSuspension - toleranceTemps(e.t)))
                break;
            verifierInterruption();
            avantLePas = e;
            vAvant.assign(V.re.begin(), V.re.end());
            xAvant.assign(x.re.begin(), x.re.end());
            toucheAvant.assign(touche.re.begin(), touche.re.end());
            saturesAvant.assign(satures.re.begin(), satures.re.end());
            const std::size_t colonnes = temps.size();
            m->tenirCarnet(true);
            try {
                unPas();
                ++faits;
            } catch (const PasRendu&) {
                bute = true;
            } catch (const ErreurMatlab&) {
                bute = true;   // le simulateur refait le pas, et la dit
            }
            if (!bute) continue;
            e = avantLePas;
            std::copy(vAvant.begin(), vAvant.end(), V.re.begin());
            std::copy(xAvant.begin(), xAvant.end(), x.re.begin());
            std::copy(toucheAvant.begin(), toucheAvant.end(), touche.re.begin());
            std::copy(saturesAvant.begin(), saturesAvant.end(), satures.re.begin());
            m->revenir(Z, 0);
            temps.resize(colonnes);
            releve.resize(colonnes * m->longueur(kJournal));
            etats.resize(colonnes * nx);
        }
        const double vide = std::nan("");
        const Vecteur d{e.t,
                        e.propose ? e.hPropose : vide,
                        e.force ? e.hForce : vide,
                        e.consecutifs,
                        (double)e.sansZC,
                        (double)e.desactive,
                        (double)e.iImpose,
                        faits,
                        (double)bute};
        Valeur instants = Valeur::matrice(1, (int)temps.size());
        std::copy(temps.begin(), temps.end(), instants.re.begin());
        return {std::move(V), std::move(Z), std::move(x), colonne(d), std::move(touche),
                colonne(e.rangs), colonne(e.prochain), colonne(e.avant), colonne(e.maxAbs),
                colonne(e.atol), std::move(satures), std::move(instants),
                enColonnes(releve, m->longueur(kJournal), temps.size()),
                enColonnes(etats, nx, temps.size())};
    }

private:
    Etat e;
    double tFinal = 0, pasMax = 0, pasMin = 0, rtol = 0, ordre = 1, affiner = 1;
    double seuilZC = 0, toleranceZC = 0, maxZC = 0, pasPermis = 0, cibleSuspension = 0;
    bool echelleAuto = false, discret = false, tous = true, adaptatif = false;
    double dejaFaits = 0;   // les pas déjà faits dans cette suspension
    std::size_t maxColonnes = 0;
    Vecteur imposes, temps, k1;
    Valeur ecartPoids, xNouveau;

    // Une tentative de H à partir de X : XNOUVEAU, et l'erreur estimée.
    double unPasDe(double h) {
        Vecteur K(nx * nEtages), somme, ecart;
        std::copy(k1.begin(), k1.end(), K.begin());
        etages(K, e.t, h);
        combiner(K.data(), nEtages, poids, somme);
        for (std::size_t i = 0; i < nx; ++i) xNouveau.re[i] = x.re[i] + h * somme[i];
        combiner(K.data(), nEtages, ecartPoids, ecart);
        double err = std::nan("");
        for (std::size_t i = 0; i < nx; ++i) {
            const double echelle =
                e.atol[i] + rtol * plusGrand(std::fabs(x.re[i]), std::fabs(xNouveau.re[i]));
            err = plusGrand(err, std::fabs(h * ecart[i]) / echelle);
        }
        if (nx == 0) err = 0;
        if (!tousFinis(xNouveau.re.data(), nx)) err = HUGE_VAL;
        return err;
    }

    void unPas() {
        const double t = e.t;
        if (nx > 0) {
            derivees(V, x);
            if (!tousFinis(dx.re.data(), nx)) throw PasRendu{};
            std::copy(dx.re.begin(), dx.re.end(), k1.begin());
        }
        majs(t);
        const double* periodes = m->table(kPeriodes);
        const double* decalages = m->table(kDecalages);
        for (std::size_t g = 0; g < e.rangs.size(); ++g) {
            if (touche.re[g] != 0) e.rangs[g] = e.rangs[g] + 1;
            e.prochain[g] = decalages[g] + e.rangs[g] * periodes[g];
        }

        double cible = tFinal;
        for (const double p : e.prochain) cible = plusPetit(cible, p);
        cible = plusPetit(cible, prochaineCassure(t));
        if (e.iImpose <= imposes.size()) cible = plusPetit(cible, imposes[e.iImpose - 1]);
        double borne = plusPetit(cible - t, pasMax);
        if (e.force) {
            borne = plusPetit(borne, e.hForce);
            e.force = false;
        }
        double err = 0, h = borne;
        bool parErreur = false;
        if (discret) {
            std::copy(x.re.begin(), x.re.end(), xNouveau.re.begin());
        } else {
            if (!e.propose) throw PasRendu{};
            e.hPropose = plusGrand(plusPetit(e.hPropose, pasMax), pasMin);
            h = plusPetit(e.hPropose, borne);
            const double plancher =
                plusGrand(pasMin, 16 * epsilonDe(plusGrand(std::fabs(t), 1e-10)));
            while (true) {
                err = unPasDe(h);
                if (err <= 1) break;
                if (h <= plancher) throw PasRendu{};
                h = plusGrand(h * plusGrand(0.1, 0.9 * puissance(err, -1 / ordre)), plancher);
                parErreur = true;
            }
        }
        if (std::isfinite(cible) && std::fabs(t + h - cible) <= toleranceTemps(cible))
            h = cible - t;
        double tNouveau = t + h;

        const bool ignorer = e.sansZC;
        e.sansZC = false;
        if (!e.avant.empty() && !ignorer && bascule(tNouveau)) {
            double gauche = 0, droite = h;
            const Valeur propose = xNouveau;   // le pas entier sert encore s'il est gardé
            localiser(gauche, droite, t, h);
            xNouveau = propose;
            double hEvenement = droite;
            if (gauche > 0) {
                hEvenement = gauche;
                e.hForce = droite - gauche;
                e.force = true;
            }
            if (hEvenement < h) {
                h = hEvenement;
                tNouveau = t + h;
                if (!discret) unPasDe(h);
            }
            if (h <= plusGrand(1e3 * toleranceTemps(t), toleranceZC * std::fabs(t))) {
                e.consecutifs = e.consecutifs + 1;
                if (adaptatif && e.consecutifs >= 3) {
                    e.desactive = true;
                    e.consecutifs = 0;
                }
                if (e.consecutifs > maxZC) throw PasRendu{};
            } else {
                e.consecutifs = 0;
            }
        }

        // le pas majeur
        for (std::size_t i = 0; i < nx; ++i)
            if (satures.re[i] != 0) xNouveau.re[i] = x.re[i];
        Valeur vDebut, zDebut;
        Vecteur xDebut;
        const bool affine = affiner > 1;
        if (affine) {
            vDebut = V;
            zDebut = Z;
            xDebut.assign(x.re.begin(), x.re.end());
        }
        const Valeur toucheDebut = touche;
        e.t = tNouveau;
        std::copy(xNouveau.re.begin(), xNouveau.re.end(), x.re.begin());
        borner(x);
        for (std::size_t g = 0; g < e.prochain.size(); ++g)
            touche.re[g] = std::fabs(e.prochain[g] - e.t) <= toleranceTemps(e.t);
        passer(majeure, V, Z, x, e.t, true, touche);
        if (infini && !tousFinis(V.re.data(), V.re.size())) throw PasRendu{};
        if (affine) affinerPas(t, xDebut, vDebut, zDebut, toucheDebut);
        noter();
        if (Z.re.empty() || Z.re[0] != 0) throw PasRendu{};   // un arrêt demandé
        figerBornes();
        e.avant = passagesZero(V, Z, x);
        for (std::size_t i = 0; i < nx; ++i) {
            e.maxAbs[i] = plusGrand(e.maxAbs[i], std::fabs(x.re[i]));
            if (echelleAuto) e.atol[i] = rtol * plusGrand(e.maxAbs[i], 1e-3);
        }
        if (!discret) {
            const double facteur = plusPetit(
                5, plusGrand(0.2, 0.9 * puissance(plusGrand(err, 1e-10), -1 / ordre)));
            e.hPropose = parErreur || h >= e.hPropose ? h * facteur
                                                      : plusGrand(e.hPropose, h * facteur);
        }
    }

    // Un seuil est-il franchi entre le début du pas et XNOUVEAU ? La passe
    // qui le dit ne laisse rien dans V ni dans Z.
    bool bascule(double t) {
        Valeur v = V;
        const std::size_t marque = m->marque();
        passer(mineure, v, Z, xNouveau, t, false, touche);
        const Vecteur apres = [&] {
            // le simulateur lit ici le Z d'avant cette passe
            m->revenir(Z, marque);
            return passagesZero(v, Z, xNouveau);
        }();
        if (apres.size() != e.avant.size()) throw PasRendu{};
        bool un = false;
        for (std::size_t i = 0; i < apres.size(); ++i) {
            if (!(signe(e.avant[i]) * signe(apres[i]) < 0)) continue;
            if (adaptatif && std::fabs(e.avant[i]) <= seuilZC && std::fabs(apres[i]) <= seuilZC)
                continue;
            un = true;
        }
        if (!adaptatif) return un;
        if (!un) e.desactive = false;
        return un && !e.desactive;
    }

    void localiser(double& bas, double& haut, double t, double h) {
        bas = 0;
        haut = h;
        const double tolerance =
            plusGrand(10 * toleranceTemps(t), 64 * epsilonDe(std::fabs(t) + h));
        // en discret, l'état ne bouge pas dans le pas
        while (haut - bas > tolerance) {
            const double milieu = (bas + haut) / 2;
            if (!discret) unPasDe(milieu);
            passer(mineure, V, Z, xNouveau, t + milieu, false, touche);
            const Vecteur g = passagesZero(V, Z, xNouveau);
            bool change = false;
            for (std::size_t i = 0; i < g.size(); ++i)
                change = change || signe(e.avant[i]) * signe(g[i]) < 0;
            (change ? haut : bas) = milieu;
        }
    }

    void affinerPas(double t, const Vecteur& xDebut, const Valeur& vDebut, const Valeur& zDebut,
                    const Valeur& toucheDebut) {
        const double h = e.t - t;
        bool hermite = nx > 0 && tousFinis(x.re.data(), nx);
        Vecteur fin;
        if (hermite) {
            derivees(V, x);
            fin.assign(dx.re.begin(), dx.re.end());
            hermite = tousFinis(fin.data(), nx) && tousFinis(k1.data(), nx);
        }
        m->suspendreCarnet(true);
        Valeur v, z;
        for (double j = 1; j <= affiner - 1; ++j) {
            const double s = j / affiner, tau = t + s * h;
            const double s2 = puissance(s, 2), s3 = puissance(s, 3);
            Valeur xs = Valeur::matrice((int)nx, 1);
            for (std::size_t i = 0; i < nx; ++i)
                xs.re[i] = hermite ? (2 * s3 - 3 * s2 + 1) * xDebut[i] +
                                         (s3 - 2 * s2 + s) * h * k1[i] +
                                         (3 * s2 - 2 * s3) * x.re[i] + (s3 - s2) * h * fin[i]
                                   : (1 - s) * xDebut[i] + s * x.re[i];
            borner(xs);
            v = vDebut;
            z = zDebut;
            passer(mineure, v, z, xs, tau, false, toucheDebut);
            temps.push_back(tau);
            relever(v, xs);
        }
        m->suspendreCarnet(false);
    }

    void noter() {
        if (!imposes.empty()) {
            if (e.iImpose <= imposes.size() &&
                std::fabs(imposes[e.iImpose - 1] - e.t) <= toleranceTemps(e.t))
                e.iImpose = e.iImpose + 1;
            else if (!tous)
                return;
        }
        temps.push_back(e.t);
        relever(V, x);
    }

    void figerBornes() {
        lireDans(V);
        std::fill(satures.re.begin(), satures.re.end(), 0.0);
        for (std::size_t q = 0; q < m->longueur(kBornes); ++q) {
            const std::size_t k = bloc(kBornes, q), a = rang(kXA, k), w = rang(kXB, k) - a + 1;
            if (rang(kCode, k) != 70) throw PasRendu{};
            const Signal u = entree(k, 1);
            const double* p = parametres(rang(kPA, k) + 1, 2 * w);
            if (u.n != 1 && u.n != w) throw PasRendu{};
            for (std::size_t i = 0; i < w; ++i) {
                const double xk = x.re[a - 1 + i];
                satures.re[a - 1 + i] =
                    (xk >= p[i] && u[i] > 0) || (xk <= p[w + i] && u[i] < 0);
            }
        }
    }

    // U - SEUIL, élément par élément, au bout de G.
    static void ecarts(Vecteur& g, Signal u, Signal seuil) {
        if (u.n != seuil.n && u.n != 1 && seuil.n != 1) throw PasRendu{};
        for (std::size_t i = 0; i < std::max(u.n, seuil.n); ++i) g.push_back(u[i] - seuil[i]);
    }
    static void tel(Vecteur& g, Signal u) { g.insert(g.end(), u.p, u.p + u.n); }

    Vecteur passagesZero(const Valeur& v, const Valeur& z, const Valeur& etat) {
        Vecteur g;
        lireDans(v);
        for (std::size_t q = 0; q < m->longueur(kPassages); ++q) {
            const std::size_t k = bloc(kPassages, q), p = rang(kPA, k), w = largeur(k);
            const Signal u = entree(k, 1);
            switch (rang(kCode, k)) {
                case 23:
                case 24:
                case 47:
                case 53: tel(g, u); break;
                case 52:
                case 45: ecarts(g, u, {parametres(p, w), w}); break;
                case 51: ecarts(g, u, entree(k, 2)); break;
                case 27: {
                    const std::size_t n = (std::size_t)*parametres(p, 1);
                    for (std::size_t a = 1; a + 1 <= n; ++a)
                        for (std::size_t b = a + 1; b <= n; ++b)
                            ecarts(g, entree(k, a), entree(k, b));
                    break;
                }
                case 40:
                case 41:
                case 42:
                    ecarts(g, u, {parametres(p, w), w});
                    ecarts(g, u, {parametres(p + w, w), w});
                    break;
                case 46: {
                    const std::size_t a = rang(kZA, k);
                    const double* jeu = parametres(p, w);
                    if (a < 1 || a + w - 1 > z.re.size() || (u.n != 1 && u.n != w))
                        throw PasRendu{};
                    const double* y = z.re.data() + a - 1;
                    for (std::size_t i = 0; i < w; ++i) g.push_back(u[i] - y[i] - jeu[i] / 2);
                    for (std::size_t i = 0; i < w; ++i) g.push_back(u[i] - y[i] + jeu[i] / 2);
                    break;
                }
                case 60: {
                    const Signal commande = entree(k, 2);
                    if (rang(kSub, k) == 3) {
                        tel(g, commande);
                        break;
                    }
                    const std::size_t n = (std::size_t)*parametres(p, 1);
                    ecarts(g, commande, {parametres(p + 1, n), n});
                    break;
                }
                case 113: {
                    const double* c = parametres(p, 2);
                    std::size_t avant = 0;
                    if (c[0] != 0) {
                        avant = 1;
                        tel(g, u);
                    }
                    if (c[1] > 0) tel(g, entree(k, avant + 1));
                    break;
                }
                case 70: {
                    const double* c = parametres(p, 2 * w + 2);
                    const std::size_t a = rang(kXA, k);
                    if (c[0] != 0) {
                        const Signal xk{etat.re.data() + a - 1, rang(kXB, k) - a + 1};
                        ecarts(g, xk, {c + 1, w});
                        ecarts(g, xk, {c + 1 + w, w});
                        if (u.n != 1 && u.n != w) throw PasRendu{};
                        for (std::size_t i = 0; i < w; ++i)
                            g.push_back((u[i] + 0.0) * satures.re[a - 1 + i]);
                    }
                    const double remise = c[2 * w + 1];
                    if (remise >= 1 && remise <= 3) tel(g, entree(k, 2));
                    break;
                }
                default: throw PasRendu{};
            }
        }
        return g;
    }

    double prochaineCassure(double t) const {
        double tc = HUGE_VAL;
        const double tol = toleranceTemps(t), pi = 3.14159265358979323846;
        const double* debut = m->table(kCassures);
        const double* fin = debut + m->longueur(kCassures);
        const double* suivante = std::upper_bound(debut, fin, t + tol);
        if (suivante != fin) tc = *suivante;
        for (std::size_t q = 0; q < m->longueur(kImpulsions); ++q) {
            const std::size_t k = bloc(kImpulsions, q), p = rang(kPA, k), w = largeur(k);
            if (rang(kCode, k) == 18) {
                const double* c = parametres(p + w, w);
                for (std::size_t i = 0; i < w; ++i) {
                    const double pulsation = std::fabs(c[i]);
                    if (pulsation == 0 || !std::isfinite(pulsation)) continue;
                    const double periode = 2 * pi / pulsation;
                    if (rang(kSub, k) == 2) {
                        const double pas = periode / 2;
                        tc = plusPetit(tc, (std::floor(t / pas + 1e-9) + 1) * pas);
                    } else {
                        tc = plusPetit(tc, (std::floor((t - periode / 2) / periode + 1e-9) + 1) *
                                                   periode +
                                               periode / 2);
                    }
                }
                continue;
            }
            const double* c = parametres(p, 4 * w);
            for (std::size_t i = 0; i < w; ++i) {
                const double periode = c[w + i], actif = c[2 * w + i] / 100 * periode;
                const double retard = c[3 * w + i];
                if (t + tol < retard) {
                    tc = plusPetit(tc, retard);
                    continue;
                }
                const double base = retard + std::floor((t - retard) / periode + 1e-9) * periode;
                for (const double candidat :
                     {base + actif, base + periode, base + periode + actif})
                    if (candidat > t + tol) {
                        tc = plusPetit(tc, candidat);
                        break;
                    }
            }
        }
        return tc <= t + tol ? HUGE_VAL : tc;
    }
};

}  // namespace

std::vector<Valeur> pasFixes(Interpreteur& it, Arguments& args) {
    exigerArguments(args, 13, 13, "matlibre_sl_natif");
    return PasFixes(it, args).faire();
}

std::vector<Valeur> pasVariables(Interpreteur& it, Arguments& args) {
    exigerArguments(args, 20, 20, "matlibre_sl_natif");
    return PasVariables(it, args).faire();
}

}  // namespace matlibre::simulink
