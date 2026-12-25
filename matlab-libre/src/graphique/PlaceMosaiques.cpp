// PlaceMosaiques.cpp — les dispositions en tuiles (« tiledlayout ») : la
// grille qu'elles forment, et la boîte qu'elles donnent à chacune de leurs
// tuiles (pages tiledlayout, nexttile et TiledChartLayout Properties).
#include <algorithm>
#include <cmath>
#include <set>
#include <type_traits>

#include "matlibre/Toile.h"
#include "Commun.h"

namespace matlibre {

const char* const CLASSE_MOSAIQUE = "matlab.graphics.layout.TiledChartLayout";
const char* const CLASSE_TITRE_COMMUN = "matlab.graphics.illustration.subplot.Text";

namespace {

// La boîte d'office d'un axe et d'une mosaïque, en fractions du conteneur :
// « [0.1300 0.1100 0.7750 0.8150] ».
const double BOITE_OFFICE[2] = {0.775, 0.815};
// « maintaining an aspect ratio of roughly 4:3 for all the axes ».
const double ASPECT = 4.0 / 3;

using Element = ElementMosaique;

// La rangée et la colonne, comptées de zéro, de la tuile NUMERO.
void caseTuile(const Mosaique& m, int numero, const std::array<int, 2>& grille, int& rangee,
               int& colonne) {
    const int n = std::max(1, numero) - 1;
    rangee = m.parColonnes ? n % grille[0] : n / grille[1];
    colonne = m.parColonnes ? n / grille[0] : n % grille[1];
}

// Ce que couvre un élément : sa première rangée et sa première colonne, puis
// combien il en prend.
struct Pave {
    int debut[2], taille[2], numero;
};

bool seTouchent(const Pave& a, const Pave& b) {
    for (int k = 0; k < 2; ++k)
        if (a.debut[k] >= b.debut[k] + b.taille[k] || b.debut[k] >= a.debut[k] + a.taille[k])
            return false;
    return true;
}

// La dimension que suivent les numéros des tuiles : 1, le long d'une rangée,
// ou 0, le long d'une colonne. Sa longueur dit seule où tombe une tuile.
int dimensionSuivie(const Mosaique& m) { return m.parColonnes ? 0 : 1; }

// Les pavés des éléments pour cette longueur-là ; faux si l'un en déborde, ou
// si deux objets partagent une case sans y être posés l'un sur l'autre exprès
// (deux axes d'une même tuile).
bool paver(const Mosaique& m, const std::vector<Element>& elements, int longueur,
           bool chevauchement, std::vector<Pave>& paves) {
    const int suivie = dimensionSuivie(m), autre = 1 - suivie;
    paves.clear();
    for (const Element& e : elements) {
        if (!e.tuile.bord.empty()) continue;
        const int n = std::max(1, e.tuile.numero) - 1;
        Pave p{{0, 0}, {e.tuile.emprise[0], e.tuile.emprise[1]}, e.tuile.numero};
        p.debut[suivie] = n % longueur;
        p.debut[autre] = n / longueur;
        if (p.debut[suivie] + p.taille[suivie] > longueur) return false;
        paves.push_back(p);
    }
    if (chevauchement) return true;
    // Deux tuiles d'une seule case et de numéros différents ne se touchent pas.
    for (const Pave& a : paves) {
        if (a.taille[0] == 1 && a.taille[1] == 1) continue;
        for (const Pave& b : paves)
            if (a.numero != b.numero && seTouchent(a, b)) return false;
    }
    return true;
}

// La première place vide de cette étendue, dans l'ordre des numéros ; faux
// s'il n'y en a pas avant FIN rangées (ou colonnes, si on les suit).
bool placeVide(const Mosaique& m, const std::vector<Pave>& paves, int longueur, int fin,
               const int emprise[2], int debut[2]) {
    const int suivie = dimensionSuivie(m), autre = 1 - suivie;
    std::vector<const Pave*> genent;
    for (int k = 0; k + emprise[autre] <= fin; ++k) {
        genent.clear();
        for (const Pave& p : paves)
            if (p.debut[autre] < k + emprise[autre] && k < p.debut[autre] + p.taille[autre])
                genent.push_back(&p);
        for (int q = 0; q + emprise[suivie] <= longueur;) {
            int apres = 0;   // la fin de ce qui occupe la place
            for (const Pave* p : genent)
                if (p->debut[suivie] < q + emprise[suivie] &&
                    q < p->debut[suivie] + p->taille[suivie])
                    apres = std::max(apres, p->debut[suivie] + p->taille[suivie]);
            if (!apres) {
                debut[suivie] = q;
                debut[autre] = k;
                return true;
            }
            q = apres;
        }
    }
    return false;
}

// La taille de sa boîte en pixels, à peu près : ses textes n'y comptent pas.
void tailleBoite(const Figure& f, const Mosaique& m, double& largeur, double& hauteur,
                 int profondeur = 0) {
    const auto mere = m.mosaique ? mosaiqueDe(f, m.mosaique) : nullptr;
    if (mere && profondeur < 20) {
        tailleBoite(f, *mere, largeur, hauteur, profondeur + 1);
        const std::array<int, 2> grille =
            mere->arrangement == "flow" ? std::array<int, 2>{1, 1} : grilleMosaique(f, *mere);
        largeur *= std::min(1.0, (double)m.tuile.emprise[1] / grille[1]);
        hauteur *= std::min(1.0, (double)m.tuile.emprise[0] / grille[0]);
        return;
    }
    double zone[4];
    conteneurAxe(f, m, f.largeur, f.hauteur, zone);
    const bool boite = m.positionManuelle && m.boiteImposee;
    largeur = zone[2] * (boite ? m.posLargeur : BOITE_OFFICE[0]);
    hauteur = zone[3] * (boite ? m.posHauteur : BOITE_OFFICE[1]);
}

// La grille d'un arrangement qui n'est pas fixe : la plus petite où tiennent
// ses éléments et, si EMPRISE n'est pas nulle, une place vide de cette
// étendue, dont NUMERO reçoit le rang. En 'flow', celle dont les tuiles sont
// les plus proches du quatre tiers.
std::array<int, 2> grilleLibre(const Figure& f, const Mosaique& m,
                               const std::vector<Element>& elements, const int* emprise,
                               int& numero) {
    const int suivie = dimensionSuivie(m), autre = 1 - suivie;
    std::array<int, 2> moins{emprise ? emprise[0] : 1, emprise ? emprise[1] : 1};
    // À partir de cette longueur, tout est sur une seule file : allonger
    // encore n'ajoute que du vide.
    int fin = 0;
    for (const Element& e : elements) {
        if (!e.tuile.bord.empty()) continue;
        for (std::size_t k = 0; k < 2; ++k) moins[k] = std::max(moins[k], e.tuile.emprise[k]);
        fin = std::max(fin, e.tuile.numero - 1 + e.tuile.emprise[suivie]);
    }
    if (emprise) fin += emprise[suivie];
    fin = std::max(fin, moins[(std::size_t)suivie]);
    // « vertical » garde le moins de colonnes, « horizontal » de rangées.
    const int courte = m.arrangement == "vertical" ? 1 : m.arrangement == "horizontal" ? 0 : -1;
    double largeur = 0, hauteur = 0;
    if (courte < 0) tailleBoite(f, m, largeur, hauteur);
    std::vector<Pave> paves;
    std::array<int, 2> meilleure{1, 1};
    double meilleur = INFINITY;
    numero = 0;
    // Une grille où deux objets se chevauchent ne sert que faute de mieux.
    for (const bool chevauchement : {false, true}) {
        for (int longueur = moins[(std::size_t)suivie]; longueur <= fin; ++longueur) {
            if (!paver(m, elements, longueur, chevauchement, paves)) continue;
            std::array<int, 2> grille;
            int& files = grille[(std::size_t)autre];
            grille[(std::size_t)suivie] = longueur;
            files = moins[(std::size_t)autre];
            for (const Pave& p : paves) files = std::max(files, p.debut[autre] + p.taille[autre]);
            int place = 0;
            if (emprise) {
                int debut[2] = {0, 0};
                placeVide(m, paves, longueur, files + emprise[autre], emprise, debut);
                files = std::max(files, debut[autre] + emprise[autre]);
                place = debut[autre] * longueur + debut[suivie] + 1;
            }
            double ecart, aspect = ASPECT;
            if (courte >= 0) {
                ecart = grille[(std::size_t)courte];
            } else {
                aspect = (largeur / grille[1]) / std::max(1e-9, hauteur / grille[0]);
                ecart = std::fabs(std::log(std::max(1e-9, aspect) / ASPECT));
            }
            if (ecart < meilleur - 1e-9) {
                meilleur = ecart;
                meilleure = grille;
                numero = place;
            } else if (courte < 0 && (suivie == 1 ? aspect < ASPECT : aspect > ASPECT)) {
                break;   // plus long encore, les tuiles s'en écarteraient davantage
            }
            if (courte == suivie || (courte >= 0 && ecart <= moins[(std::size_t)courte])) break;
        }
        if (std::isfinite(meilleur)) break;
    }
    return meilleure;
}

}  // namespace

std::shared_ptr<Mosaique> mosaiqueDe(const Figure& f, int identifiant) {
    for (const auto& m : f.mosaiques)
        if (m && m->identifiant == identifiant) return m;
    return nullptr;
}

std::shared_ptr<Axes> cadreDe(const Figure& f, int identifiant) {
    for (const auto& a : f.axes)
        if (a && a->identifiant == identifiant) return a;
    if (auto m = mosaiqueDe(f, identifiant)) return m;
    for (const auto& t : f.titresCommuns)
        if (t && t->identifiant == identifiant) return t;
    return nullptr;
}

std::vector<std::shared_ptr<Axes>> tousLesCadres(const Figure& f) {
    std::vector<std::shared_ptr<Axes>> cadres;
    for (const auto& a : f.axes)
        if (a) cadres.push_back(a);
    for (const auto& m : f.mosaiques)
        if (m) cadres.push_back(m);
    for (const auto& t : f.titresCommuns)
        if (t) cadres.push_back(t);
    return cadres;
}

std::shared_ptr<Axes> titreCommun(const Figure& f, int conteneur) {
    for (const auto& t : f.titresCommuns)
        if (t && t->conteneur == conteneur) return t;
    return nullptr;
}

void quitterMosaique(Axes& a) {
    a.mosaique = 0;
    a.tuile = a.tuileBarre = a.tuileLegende = Tuile();
    if (a.positionBarre == "layout") a.positionBarre = "eastoutside";
    if (a.positionLegende == "layout") a.positionLegende = "northeast";
}

bool isolerCadre(Figure& f, int identifiant) {
    const auto cadre = cadreDe(f, identifiant);
    if (!cadre) return false;
    const PlaceAxe place = placeAxe(f, *cadre);
    // Il garde sa boîte, hors de la mosaïque qui la lui donnait.
    auto fixer = [&](Axes& a) {
        if (!a.mosaique && !a.cadre) return;
        quitterMosaique(a);
        a.positionManuelle = a.boiteImposee = true;
        a.posGauche = place.boite[0];
        a.posBas = place.boite[1];
        a.posLargeur = place.boite[2];
        a.posHauteur = place.boite[3];
    };
    f.titresCommuns.clear();
    const auto mosaique = mosaiqueDe(f, identifiant);
    std::set<int> gardees;
    std::vector<std::shared_ptr<Mosaique>> mosaiques;
    std::vector<std::shared_ptr<Axes>> axes;
    if (mosaique) {
        const auto seule = std::make_shared<Mosaique>(*mosaique);
        fixer(*seule);
        mosaiques.push_back(seule);
        gardees.insert(identifiant);
        // Une fille est créée après sa mère, ou l'a rejointe plus tard.
        for (bool encore = true; encore;) {
            encore = false;
            for (const auto& m : f.mosaiques)
                if (m && gardees.count(m->mosaique) && gardees.insert(m->identifiant).second) {
                    mosaiques.push_back(m);
                    encore = true;
                }
        }
        for (const auto& a : f.axes)
            if (a && gardees.count(a->mosaique)) axes.push_back(a);
    } else {
        const auto seul = std::make_shared<Axes>(*cadre);
        fixer(*seul);
        axes.push_back(seul);
    }
    f.mosaiques = mosaiques;
    f.axes = axes;
    return true;
}

void garderCadresDe(Figure& f, int conteneur) {
    if (conteneur) {
        // La grille d'une disposition 'flow' suit la taille de son conteneur.
        Axes dedans;
        dedans.conteneur = conteneur;
        double taille[2];
        tailleConteneur(f, dedans, taille);
        f.largeur = std::max(1, (int)std::lround(taille[0]));
        f.hauteur = std::max(1, (int)std::lround(taille[1]));
    }
    auto garder = [&](auto& liste) {
        auto gardes = liste;
        gardes.clear();
        for (const auto& x : liste) {
            if (!x || x->conteneur != conteneur) continue;
            auto copie = std::make_shared<std::decay_t<decltype(*x)>>(*x);
            copie->conteneur = 0;
            gardes.push_back(copie);
        }
        liste = gardes;
    };
    garder(f.mosaiques);
    garder(f.titresCommuns);
}

std::vector<ElementMosaique> elementsMosaique(const Figure& f, int mosaique) {
    std::vector<Element> elements;
    for (const auto& a : f.axes) {
        if (!a || a->mosaique != mosaique) continue;
        elements.push_back({Element::Sorte::Axe, a->identifiant, a->tuile});
        if (a->barreCouleurs && a->positionBarre == "layout")
            elements.push_back({Element::Sorte::Barre, a->identifiant, a->tuileBarre});
        if (a->legendeVisible && a->positionLegende == "layout")
            elements.push_back({Element::Sorte::Legende, a->identifiant, a->tuileLegende});
    }
    for (const auto& m : f.mosaiques)
        if (m && m->mosaique == mosaique)
            elements.push_back({Element::Sorte::Mosaique, m->identifiant, m->tuile});
    return elements;
}

bool tuileDansGrille(const Mosaique& m, const Tuile& t, const std::array<int, 2>& grille) {
    if (t.numero < 1 || t.numero > grille[0] * grille[1]) return false;
    int r, c;
    caseTuile(m, t.numero, grille, r, c);
    return r + t.emprise[0] <= grille[0] && c + t.emprise[1] <= grille[1];
}

bool tuilesSeTouchent(const Mosaique& m, const Tuile& a, const Tuile& b,
                      const std::array<int, 2>& grille) {
    if (!a.bord.empty() || !b.bord.empty()) return a.bord == b.bord;
    int ra, ca, rb, cb;
    caseTuile(m, a.numero, grille, ra, ca);
    caseTuile(m, b.numero, grille, rb, cb);
    return ra < rb + b.emprise[0] && rb < ra + a.emprise[0] && ca < cb + b.emprise[1] &&
           cb < ca + a.emprise[1];
}

std::array<int, 2> grilleMosaique(const Figure& f, const Mosaique& m) {
    if (m.arrangement == "fixed") return {m.lignes, m.colonnes};
    int numero;
    return grilleLibre(f, m, elementsMosaique(f, m.identifiant), nullptr, numero);
}

int tuileLibre(const Figure& f, const Mosaique& m, const int emprise[2]) {
    const std::vector<Element> elements = elementsMosaique(f, m.identifiant);
    int numero = 0;
    if (m.arrangement != "fixed") {
        grilleLibre(f, m, elements, emprise, numero);
        return numero;
    }
    const std::array<int, 2> grille{m.lignes, m.colonnes};
    std::vector<Pave> paves;
    std::vector<Element> dedans;   // un objet hors de la grille ne prend rien
    for (const Element& e : elements)
        if (e.tuile.bord.empty() && tuileDansGrille(m, e.tuile, grille)) dedans.push_back(e);
    const int suivie = dimensionSuivie(m), longueur = grille[(std::size_t)suivie];
    int debut[2];
    paver(m, dedans, longueur, true, paves);
    if (!placeVide(m, paves, longueur, grille[(std::size_t)(1 - suivie)], emprise, debut))
        return 0;
    return debut[1 - suivie] * longueur + debut[suivie] + 1;
}

namespace dessin {
namespace {

// L'espace entre deux tuiles et autour de la grille, en plus des textes, en
// pixels. Les pages n'en donnent aucun nombre ; 'none' colle les boîtes, et
// les textes s'y recouvrent.
double espaceTuiles(const Mosaique& m) {
    return m.espacement == "loose" ? 30 : m.espacement == "compact" ? 12 : 3;
}
double espaceMarge(const Mosaique& m) { return m.marge == "compact" ? 10 : 3; }
// Les textes et les espaces ne prennent pas plus que cette part de l'étendue.
const double PART_ESPACES = 0.6;

// Une rangée ou une colonne : POIDS parts de la place à partager, ou une
// taille FIXE (une barre de couleurs, une légende), et ce qui en déborde
// AVANT et APRES.
struct Bande {
    double poids = 1, fixe = 0, avant = 0, apres = 0;
    double debut = 0, taille = 0;
};

// Partage [DEBUT, FIN] entre les bandes. COLLE : les bandes de la grille,
// de PREMIERE à DERNIERE, se touchent.
void partager(std::vector<Bande>& bandes, double debut, double fin, double ecart, bool colle,
              std::size_t premiere, std::size_t derniere) {
    std::vector<double> espaces(bandes.size(), 0);
    double poids = 0, fixe = 0, vides = 0;
    for (std::size_t k = 0; k < bandes.size(); ++k) {
        poids += bandes[k].poids;
        fixe += bandes[k].fixe;
        if (k + 1 == bandes.size()) break;
        const bool grille = k >= premiere && k + 1 <= derniere;
        espaces[k] = colle && grille ? 0 : bandes[k].apres + ecart + bandes[k + 1].avant;
        vides += espaces[k];
    }
    const double etendue = std::max(0.0, fin - debut);
    const double serre = fixe + vides > PART_ESPACES * etendue && fixe + vides > 0
                             ? PART_ESPACES * etendue / (fixe + vides) : 1;
    const double part = (etendue - serre * (fixe + vides)) / std::max(1e-9, poids);
    double x = debut;
    for (std::size_t k = 0; k < bandes.size(); ++k) {
        bandes[k].debut = x;
        bandes[k].taille = bandes[k].poids * part + serre * bandes[k].fixe;
        x += bandes[k].taille + serre * espaces[k];
    }
}

// Les bandes d'une mosaïque dans les deux sens, celles des bords comprises :
// la grille va de la colonne OUEST à OUEST + colonnes - 1, de la rangée NORD à
// NORD + rangées - 1.
struct Bandes {
    std::vector<Bande> colonnes, rangees;
    int ouest = 0, nord = 0;
    std::array<int, 2> grille{1, 1};
    // Les textes de la mosaïque même : gauche, bas, droite, haut.
    double textes[4] = {0, 0, 0, 0};
    // Ce qui déborde de sa boîte, textes compris.
    std::array<double, 4> debords() const {
        return {colonnes.front().avant + textes[0], rangees.back().apres + textes[1],
                colonnes.back().apres, rangees.front().avant + textes[3]};
    }
};

double hauteurTexte(const Axes& a, const std::string& texte, const char* cible, double office) {
    if (texte.empty() || !texteAxeDe(a, cible).visible) return 0;
    const double impose = texteAxeDe(a, cible).aspect.taille;
    return nombreLignes(texte) * INTERLIGNE * (impose > 0 ? impose : office);
}

class Placeur {
public:
    Placeur(const Figure& f, const Toile& toile, PlacesMosaiques& places)
        : f_(f), toile_(toile), places_(places) {}

    // Une mosaïque posée dans un conteneur.
    void poser(const Mosaique& m, double largeur, double hauteur) {
        double boite[4], contour[4], zone[4];
        if (!conteneurAxe(f_, m, largeur, hauteur, zone)) places_.cachees.insert(m.identifiant);
        placeDemandee(m, boite, contour);
        // Le titre commun prend sa place au-dessus.
        if (!m.positionManuelle && zone[3] > 0) {
            const double reste =
                1 - std::min(0.5, hauteurTitreCommun(f_, m.conteneur) / zone[3]);
            for (double* r : {boite, contour}) {
                r[1] *= reste;
                r[3] *= reste;
            }
        }
        const double taille[2] = {boite[2] * zone[2], boite[3] * zone[3]};
        Bandes b = mesurer(m, taille);
        const std::array<double, 4> dehors = b.debords();
        const bool tenue = m.positionManuelle && m.boiteImposee;
        const bool large = m.marge == "loose";
        auto bornes = [&](int k, double avant, double apres, double& debut, double& fin) {
            debut = boite[k] * zone[k + 2];
            fin = (boite[k] + boite[k + 2]) * zone[k + 2];
            if (tenue) return;
            const double de = contour[k] * zone[k + 2], a = de + contour[k + 2] * zone[k + 2];
            const double espace = large ? 0 : espaceMarge(m);
            debut = large ? std::max(debut, de + avant) : de + avant + espace;
            fin = large ? std::min(fin, a - apres) : a - apres - espace;
            const double marges = (debut - de) + (a - fin), place = PART_ESPACES * (a - de);
            if (marges > place && marges > 0) {
                debut = de + (debut - de) * place / marges;
                fin = a - (a - fin) * place / marges;
            }
        };
        Rectangle r;
        double bas, haut;
        bornes(0, dehors[0], dehors[2], r.gauche, r.droite);
        bornes(1, dehors[1], dehors[3], bas, haut);
        r.gauche += zone[0];
        r.droite += zone[0];
        r.haut = zone[1] + zone[3] - haut;
        r.bas = zone[1] + zone[3] - bas;
        remplir(m, b, r);
    }

private:
    const Figure& f_;
    const Toile& toile_;
    PlacesMosaiques& places_;
    int profondeur_ = 0;

    // Ce que ses éléments et ses textes demandent.
    Bandes mesurer(const Mosaique& m, const double taille[2]) {
        const std::vector<Element> elements = elementsMosaique(f_, m.identifiant);
        Bandes b;
        b.grille = grilleMosaique(f_, m);
        bool bords[4] = {false, false, false, false};   // ouest, nord, est, sud
        for (const Element& e : elements) {
            const int k = rangBord(e.tuile.bord);
            if (k >= 0) bords[k] = true;
        }
        b.ouest = bords[0];
        b.nord = bords[1];
        b.colonnes.resize((std::size_t)(b.grille[1] + bords[0] + bords[2]));
        b.rangees.resize((std::size_t)(b.grille[0] + bords[1] + bords[3]));
        // Une barre ou une légende ne donne à son bord que ce qu'elle prend ;
        // un axe y a la place d'une tuile.
        if (bords[0]) b.colonnes.front().poids = 0;
        if (bords[2]) b.colonnes.back().poids = 0;
        if (bords[1]) b.rangees.front().poids = 0;
        if (bords[3]) b.rangees.back().poids = 0;
        const double tuile[2] = {taille[0] / b.grille[1], taille[1] / b.grille[0]};
        for (const Element& e : elements) {
            int c0, c1, r0, r1;
            if (!etendue(m, b, e.tuile, c0, c1, r0, r1)) continue;
            Bande &gauche = b.colonnes[(std::size_t)c0], &droite = b.colonnes[(std::size_t)c1];
            Bande &haut = b.rangees[(std::size_t)r0], &bas = b.rangees[(std::size_t)r1];
            const int bord = rangBord(e.tuile.bord);
            Bande* enTravers = bord < 0 ? nullptr : bord % 2 ? &haut : &gauche;
            std::array<double, 4> d{0, 0, 0, 0};
            if (e.sorte == Element::Sorte::Mosaique) {
                const auto fille = mosaiqueDe(f_, e.identifiant);
                if (!fille || profondeur_ > 20) continue;
                ++profondeur_;
                const double sienne[2] = {tuile[0] * (c1 - c0 + 1), tuile[1] * (r1 - r0 + 1)};
                d = mesurer(*fille, sienne).debords();
                --profondeur_;
                if (enTravers) enTravers->poids = 1;
            } else {
                const auto axe = cadreDe(f_, e.identifiant);
                const Debords mesure = debordsAxe(f_, *axe, toile_, tuile);
                if (e.sorte == Element::Sorte::Axe) {
                    std::copy(mesure.cotes, mesure.cotes + 4, d.begin());
                    if (enTravers) enTravers->poids = 1;
                } else if (enTravers) {
                    const bool barre = e.sorte == Element::Sorte::Barre;
                    const double prise = bord % 2 ? (barre ? mesure.barreCouchee
                                                           : mesure.legende[1])
                                                  : (barre ? mesure.barreDebout
                                                           : mesure.legende[0]);
                    enTravers->fixe = std::max(enTravers->fixe, prise);
                }
            }
            gauche.avant = std::max(gauche.avant, d[0]);
            bas.apres = std::max(bas.apres, d[1]);
            droite.apres = std::max(droite.apres, d[2]);
            haut.avant = std::max(haut.avant, d[3]);
        }
        for (auto* bandes : {&b.colonnes, &b.rangees})
            for (Bande& une : *bandes)
                if (une.poids > 0) une.fixe = 0;
        const double titre = hauteurTexte(m, m.titre, "title", 15);
        const double sousTitre = hauteurTexte(m, m.sousTitre, "subtitle", 15);
        if (titre + sousTitre > 0) b.textes[3] = titre + sousTitre + 10;
        const double x = hauteurTexte(m, m.etiquetteX, "xlabel", 12);
        if (x > 0) b.textes[1] = x + 8;
        const double y = hauteurTexte(m, m.etiquetteY, "ylabel", 12);
        if (y > 0) b.textes[0] = y + 8;
        return b;
    }

    static int rangBord(const std::string& bord) {
        return bord == "west" ? 0 : bord == "north" ? 1 : bord == "east" ? 2
               : bord == "south" ? 3 : -1;
    }

    // Les bandes que couvre une tuile ; faux si elle sort de la grille.
    static bool etendue(const Mosaique& m, const Bandes& b, const Tuile& t, int& c0, int& c1,
                        int& r0, int& r1) {
        const int bord = rangBord(t.bord);
        c0 = b.ouest;
        c1 = b.ouest + b.grille[1] - 1;
        r0 = b.nord;
        r1 = b.nord + b.grille[0] - 1;
        if (bord == 0) c0 = c1 = 0;
        else if (bord == 1) r0 = r1 = 0;
        else if (bord == 2) c0 = c1 = (int)b.colonnes.size() - 1;
        else if (bord == 3) r0 = r1 = (int)b.rangees.size() - 1;
        else {
            if (!tuileDansGrille(m, t, b.grille)) return false;
            int r, c;
            caseTuile(m, t.numero, b.grille, r, c);
            c0 = b.ouest + c;
            c1 = c0 + t.emprise[1] - 1;
            r0 = b.nord + r;
            r1 = r0 + t.emprise[0] - 1;
        }
        return true;
    }

    // Partage la boîte R entre les tuiles, et descend dans les mosaïques
    // qu'elles portent.
    void remplir(const Mosaique& m, Bandes& b, const Rectangle& r) {
        places_.boites[m.identifiant] = r;
        places_.debords[m.identifiant] = b.debords();
        const bool colle = m.espacement == "none";
        partager(b.colonnes, r.gauche, r.droite, espaceTuiles(m), colle, (std::size_t)b.ouest,
                 (std::size_t)(b.ouest + b.grille[1] - 1));
        partager(b.rangees, r.haut, r.bas, espaceTuiles(m), colle, (std::size_t)b.nord,
                 (std::size_t)(b.nord + b.grille[0] - 1));
        for (const Element& e : elementsMosaique(f_, m.identifiant)) {
            int c0, c1, r0, r1;
            if (!etendue(m, b, e.tuile, c0, c1, r0, r1)) {
                // Une tuile que la grille n'a pas ne se dessine pas.
                if (e.sorte != Element::Sorte::Barre && e.sorte != Element::Sorte::Legende)
                    cacher(e.identifiant);
                continue;
            }
            const Bande &g = b.colonnes[(std::size_t)c0], &d = b.colonnes[(std::size_t)c1];
            const Bande &h = b.rangees[(std::size_t)r0], &bas = b.rangees[(std::size_t)r1];
            const Rectangle boite{g.debut, h.debut, d.debut + d.taille, bas.debut + bas.taille};
            if (e.sorte == Element::Sorte::Axe) {
                places_.boites[e.identifiant] = boite;
                if (places_.cachees.count(m.identifiant)) places_.cachees.insert(e.identifiant);
            } else if (e.sorte == Element::Sorte::Barre) {
                places_.barres[e.identifiant] = boite;
            } else if (e.sorte == Element::Sorte::Legende) {
                places_.legendes[e.identifiant] = boite;
            } else if (const auto fille = mosaiqueDe(f_, e.identifiant);
                       fille && profondeur_ <= 20) {
                if (places_.cachees.count(m.identifiant))
                    places_.cachees.insert(e.identifiant);
                const double taille[2] = {boite.droite - boite.gauche, boite.bas - boite.haut};
                Bandes siennes = mesurer(*fille, taille);
                ++profondeur_;
                remplir(*fille, siennes, boite);
                --profondeur_;
            }
        }
    }

    void cacher(int identifiant) {
        places_.boites[identifiant] = Rectangle();
        places_.cachees.insert(identifiant);
        for (const Element& e : elementsMosaique(f_, identifiant))
            if (e.sorte == Element::Sorte::Axe || e.sorte == Element::Sorte::Mosaique)
                cacher(e.identifiant);
    }
};

}  // namespace

PlacesMosaiques placerMosaiques(const Figure& figure, const Toile& toile, double largeur,
                                double hauteur) {
    PlacesMosaiques places;
    Placeur placeur(figure, toile, places);
    for (const auto& m : figure.mosaiques)
        if (m && !(m->mosaique && mosaiqueDe(figure, m->mosaique)))
            placeur.poser(*m, largeur, hauteur);
    return places;
}

double hauteurTitreCommun(const Figure& figure, int conteneur) {
    const auto t = titreCommun(figure, conteneur);
    const double h = t ? hauteurTexte(*t, t->titre, "title", TITRE_COMMUN) : 0;
    return h > 0 ? h + 12 : 0;
}

double hauteurSousTitre(const Axes& a) {
    return hauteurTexte(a, a.sousTitre, "subtitle", 15);
}

void dessinerTextesMosaiques(const Figure& figure, Toile& toile, const PlacesMosaiques& places,
                             double largeur, double hauteur) {
    for (const auto& m : figure.mosaiques) {
        if (!m || !m->axesVisibles || places.cachees.count(m->identifiant)) continue;
        const auto boite = places.boites.find(m->identifiant);
        const auto dehors = places.debords.find(m->identifiant);
        if (boite == places.boites.end() || dehors == places.debords.end()) continue;
        const Rectangle& r = boite->second;
        const std::array<double, 4>& d = dehors->second;
        const double x = (r.gauche + r.droite) / 2, y = (r.haut + r.bas) / 2;
        // Du bord de ce qui déborde vers la grille, dans la place mesurée.
        StyleTexte st;
        st.ancre = 'c';
        st.taille = 15;
        st.tailleExplicite = true;
        const double titre = hauteurTexte(*m, m->titre, "title", 15);
        dessinerTexteAxe(toile, *m, "title", x, r.haut - d[3] + 2, st, 't');
        dessinerTexteAxe(toile, *m, "subtitle", x, r.haut - d[3] + 2 + titre, st, 't');
        st.taille = 12;
        dessinerTexteAxe(toile, *m, "xlabel", x, r.bas + d[1] - 2, st, 'b');
        st.angle = 90;
        dessinerTexteAxe(toile, *m, "ylabel", r.gauche - d[0] + 2, y, st, 't');
    }
    for (const auto& t : figure.titresCommuns) {
        if (!t || t->titre.empty()) continue;
        double zone[4];
        if (!conteneurAxe(figure, *t, largeur, hauteur, zone)) continue;
        StyleTexte st;
        st.taille = TITRE_COMMUN;
        st.tailleExplicite = true;
        st.ancre = 'c';
        const char ou = texteAxeDe(*t, "title").aspect.horizontal;
        const double x = ou == 'l'   ? zone[0] + 10
                         : ou == 'r' ? zone[0] + zone[2] - 10
                                     : zone[0] + zone[2] / 2;
        dessinerTexteAxe(toile, *t, "title", x, zone[1] + 6, st, 't');
    }
}

}  // namespace dessin
}  // namespace matlibre
