// PlaceAxes.cpp — la place d'un axe : la boîte du tracé, le contour qui
// contient aussi ses textes, et le conteneur — figure, panneau ou onglet —
// où ils se comptent (page Axes Properties, section Position).
#include <algorithm>
#include <cmath>

#include "matlibre/Controles.h"
#include "matlibre/Toile.h"
#include "Commun.h"

namespace matlibre {
namespace {

// La boîte d'office, « [0.1300 0.1100 0.7750 0.8150] », dans un contour qui
// prend tout le conteneur, « [0 0 1 1] ».
const double GAUCHE = 0.13, BAS = 0.11, LARGEUR = 0.775, HAUTEUR = 0.815;
// Les marges d'une case de SUBPLOT, en fractions de la case. Les boîtes des
// cases du bord tombent sur les bords de la boîte d'office. La page ne donne
// pas ces nombres ; ceux de la hauteur redonnent la seule place publiée, la
// moitié basse d'une figure : [0.1300 0.1100 0.7750 0.3412] (MATLAB Answers
// 1898650).
const double CASE_GAUCHE = 0.2, CASE_BAS = 0.18, CASE_DROITE = 0.04, CASE_HAUT = 0.1;
// Celles d'un « uiaxes », en pixels : sa boîte d'office est
// [31.75 29.73 369.24 272.27] dans [10 10 400 300] (page UIAxes Properties).
const double APP_GAUCHE = 21.75, APP_BAS = 19.73, APP_DROITE = 9.01, APP_HAUT = 8.0;
// Les textes ne prennent pas plus que cette part du contour.
const double PART_TEXTES = 0.6;

void placeCase(const Axes& a, double boite[4], double contour[4]) {
    const int lignes = std::max(1, a.rangee), colonnes = std::max(1, a.colonne);
    const int premiere = std::max(1, a.position);
    const int derniere = a.positionFin > 0 ? std::max(premiere, a.positionFin) : premiere;
    int li0 = (premiere - 1) / colonnes, co0 = (premiere - 1) % colonnes;
    int li1 = (derniere - 1) / colonnes, co1 = (derniere - 1) % colonnes;
    if (co1 < co0 && li1 > li0) { co0 = 0; co1 = colonnes - 1; }
    if (co1 < co0) std::swap(co0, co1);
    // Une direction : N cases, de la case C0 à la case C1, entre AVANT et
    // APRES, les marges d'une case.
    auto placer = [](int n, int c0, int c1, double debut, double etendue, double avant,
                     double apres, double& d, double& l, double& contourD, double& contourL) {
        const double pas = etendue / (n - avant - apres);
        d = c0 == 0 ? debut : debut + c0 * pas;
        l = c0 == 0 && c1 == n - 1 ? etendue : (c1 - c0 + 1 - avant - apres) * pas;
        contourD = c0 == 0 ? 0 : d - avant * pas;
        contourL = (c1 == n - 1 ? 1 : d + l + apres * pas) - contourD;
    };
    placer(colonnes, co0, co1, GAUCHE, LARGEUR, CASE_GAUCHE, CASE_DROITE, boite[0], boite[2],
           contour[0], contour[2]);
    // Les rangées se comptent d'en haut.
    placer(lignes, lignes - 1 - li1, lignes - 1 - li0, BAS, HAUTEUR, CASE_BAS, CASE_HAUT,
           boite[1], boite[3], contour[1], contour[3]);
}

}  // namespace

void placeDemandee(const Axes& a, double boite[4], double contour[4]) {
    if (!a.positionManuelle) {
        placeCase(a, boite, contour);
        return;
    }
    const double p[4] = {a.posGauche, a.posBas, a.posLargeur, a.posHauteur};
    const double* m = a.marges;
    const bool tenue = a.boiteImposee && !a.application;
    double* donnee = tenue ? boite : contour;
    double* deduite = tenue ? contour : boite;
    for (int k = 0; k < 4; ++k) donnee[k] = p[k];
    for (int k = 0; k < 2; ++k) {
        const double part = 1 - m[k] - m[k + 2];   // celle de la boîte
        if (tenue) {
            deduite[k + 2] = part > 0 ? p[k + 2] / part : p[k + 2];
            deduite[k] = p[k] - m[k] * deduite[k + 2];
        } else {
            deduite[k + 2] = p[k + 2] * part;
            deduite[k] = p[k] + m[k] * p[k + 2];
        }
    }
}

bool axesSeRecouvrent(const Axes& a, const Axes& b) {
    if (a.conteneur != b.conteneur || a.mosaique || b.mosaique) return false;
    double pa[4], pb[4], c[4];
    placeDemandee(a, pa, c);
    placeDemandee(b, pb, c);
    const double marge = 1e-6;
    for (int k = 0; k < 2; ++k)
        if (!(pa[k] < pb[k] + pb[k + 2] - marge && pb[k] < pa[k] + pa[k + 2] - marge)) return false;
    return true;
}

bool memePlace(const Axes& a, const Axes& b) {
    if (a.conteneur != b.conteneur || a.mosaique || b.mosaique) return false;
    double pa[4], pb[4], c[4];
    placeDemandee(a, pa, c);
    placeDemandee(b, pb, c);
    for (int k = 0; k < 4; ++k)
        if (!(std::fabs(pa[k] - pb[k]) < 1e-9)) return false;
    return true;
}

bool conteneurAxe(const Figure& f, const Axes& a, double largeur, double hauteur,
                  double zone[4]) {
    zone[0] = zone[1] = 0;
    zone[2] = largeur;
    zone[3] = hauteur;
    if (a.conteneur == 0) return true;
    RectangleApp z;
    const bool visible = zoneInterieure(f, a.conteneur, largeur, hauteur, z);
    zone[0] = z.x;
    zone[1] = hauteur - z.y - z.hauteur;
    zone[2] = z.largeur;
    zone[3] = z.hauteur;
    return visible;
}

void tailleConteneur(const Figure& f, const Axes& a, double taille[2]) {
    double zone[4];
    conteneurAxe(f, a, f.largeur, f.hauteur, zone);
    for (int k = 0; k < 2; ++k)
        taille[k] = zone[k + 2] > 0         ? zone[k + 2]
                    : a.tailleRetenue[k] > 0 ? a.tailleRetenue[k]
                                             : 1;
}

TaillesConteneurs taillesConteneurs(const Figure& f) {
    TaillesConteneurs tailles;
    auto garder = [&](const std::shared_ptr<Axes>& a) {
        if (!a || a->application || !a->positionManuelle || a->unites == "normalized") return;
        std::array<double, 2> taille;
        tailleConteneur(f, *a, taille.data());
        tailles.push_back({a, taille});
    };
    for (const auto& a : f.axes) garder(a);
    for (const auto& m : f.mosaiques) garder(m);
    return tailles;
}

void garderPlacesFixes(const Figure& f, const TaillesConteneurs& avant) {
    for (const auto& [a, taille] : avant) {
        double zone[4];
        conteneurAxe(f, *a, f.largeur, f.hauteur, zone);
        double* place[2][2] = {{&a->posGauche, &a->posLargeur}, {&a->posBas, &a->posHauteur}};
        for (int k = 0; k < 2; ++k) {
            // Un conteneur réduit à rien se rouvrira : la place attend.
            const bool ouvert = zone[k + 2] > 0;
            a->tailleRetenue[k] = ouvert ? 0 : taille[k];
            if (!ouvert) continue;
            for (double* p : place[k]) *p *= taille[k] / zone[k + 2];
        }
    }
}

namespace dessin {
namespace {

bool finitPar(const std::string& texte, const std::string& fin) {
    return texte.size() >= fin.size() &&
           texte.compare(texte.size() - fin.size(), fin.size(), fin) == 0;
}

// Ce que les textes prennent autour de la boîte, en pixels : gauche, bas,
// droite et haut (TightInset). Les distances sont celles de dessinerAxe.
void mesurerTextes(const Axes& a, const Toile& toile, const double contour[4], Disposition& d) {
    // Ce qu'un titre de plusieurs lignes, ou plus grand que d'office, ajoute.
    auto enPlus = [&](const std::string& texte, const char* cible, double office) {
        const double impose = texteAxeDe(a, cible).aspect.taille;
        return (nombreLignes(texte) - 1) * INTERLIGNE * (impose > 0 ? impose : office) +
               std::max(0.0, impose - office);
    };
    // La plus large des étiquettes d'un axe, et la dernière.
    double derniere = 0;
    auto plusLarge = [&](char axe, const std::vector<double>& t, bool log) {
        double large = 0;
        for (std::size_t k = 0; k < t.size(); ++k) {
            derniere = toile.largeur(texteGraduation(a, axe, k, t[k], log), 12);
            large = std::max(large, derniere);
        }
        return large;
    };
    double* t = d.textes;
    const bool espace = vueEspace(a);
    if (!a.axesVisibles) {
        // Seul le titre reste.
    } else if (espace) {
        // Les étiquettes suivent les arêtes du cube, qui tournent : une place
        // de chaque côté, bornée par la taille de l'axe.
        const double l = std::fabs(contour[2]), h = std::fabs(contour[3]);
        t[0] = std::min(70.0, 0.22 * l);
        t[1] = std::min(50.0, 0.22 * h);
        t[2] = std::min(30.0, 0.10 * l);
        t[3] = std::min(15.0, 0.10 * h);
        d.dehorsDroite = t[2];
    } else {
        const double largeurY = plusLarge('y', graduationsMontrees(a, 'y'), a.logY);
        d.largeurEtiquettesY = largeurY;
        const double angleY = std::fabs(a.angleTicksY) * PI / 180;
        if (largeurY > 0) t[0] = 8 + largeurY * std::cos(angleY) + 12 * std::sin(angleY);
        if (largeurY > 0) t[3] = 5;
        if (!a.etiquetteY.empty())
            t[0] = std::max(46.0, largeurY + 20) + 10 + enPlus(a.etiquetteY, "ylabel", 12);
        const double largeurX = plusLarge('x', graduationsMontrees(a, 'x'), a.logX);
        // Des étiquettes d'abscisses inclinées (« xtickangle ») descendent
        // plus bas qu'une ligne de texte, et l'étiquette de l'axe avec elles.
        if (a.angleTicksX != 0) {
            const double angle = std::fabs(a.angleTicksX) * PI / 180;
            d.descenteX =
                std::max(0.0, largeurX * std::sin(angle) + 12 * std::cos(angle) - 12);
        }
        if (largeurX > 0) t[1] = 19 + d.descenteX;
        if (largeurX > 0 && a.angleTicksX == 0) t[2] = derniere / 2;
        if (!a.etiquetteX.empty())
            t[1] = 43 + d.descenteX + enPlus(a.etiquetteX, "xlabel", 12);
        if (a.deuxOrdonnees) {
            limitesAxeDroite(a, d.yminDroite, d.ymaxDroite);
            d.graduationsDroite =
                graduationsEffectives(a, 'd', d.yminDroite, d.ymaxDroite, a.logYDroite);
            d.largeurDroite = plusLarge('d', d.graduationsDroite, a.logYDroite);
            d.dehorsDroite = 8 + d.largeurDroite;
            if (!a.etiquetteYDroite.empty())
                d.dehorsDroite += 24 + enPlus(a.etiquetteYDroite, "ylabeldroite", 12);
            t[2] = std::max(t[2], d.dehorsDroite);
        }
    }
    if (!a.titre.empty()) t[3] = 28 + enPlus(a.titre, "title", 15);
    if (!a.sousTitre.empty())
        t[3] = std::max(a.titre.empty() ? 10.0 : 28.0, t[3]) + hauteurSousTitre(a);
}

// La légende et la barre de couleurs posées dehors prennent leur place à la
// boîte, du dehors vers le dedans ; elles s'y placent.
void placerDehors(const Figure& figure, const Axes& a, const Toile& toile, Disposition& d) {
    const std::string& ou = a.positionLegende;
    const double* t = d.textes;
    d.hautTitre = d.haut;
    if (d.legendeDehors) {
        const double milieu = (d.gauche + d.droite) / 2;
        if (ou == "northoutside") {
            d.yLegende = d.haut;
            d.haut += d.hauteurLegende + 8;
            d.xLegende = milieu - d.largeurLegende / 2;
        } else if (ou == "southoutside") {
            d.bas -= d.hauteurLegende + 10;
            d.yLegende = d.bas + t[1] + 7;
            d.xLegende = milieu - d.largeurLegende / 2;
        } else {
            const bool ouest = ou.find("west") != std::string::npos;
            if (ouest) {
                d.gauche += d.largeurLegende + 12;
                d.xLegende = d.gauche - t[0] - 6 - d.largeurLegende;
            } else {
                d.droite -= d.largeurLegende + 12;
                d.xLegende = d.droite + d.dehorsDroite + 12;
            }
        }
    }
    if (a.barreCouleurs) {
        const std::string& ouBarre = a.positionBarre;
        const bool verticale = ouBarre.compare(0, 5, "north") != 0 &&
                               ouBarre.compare(0, 5, "south") != 0;
        const double etiquette = a.etiquetteBarre.empty() ? 0.0 : 22.0;
        d.barre = barreCouleurs(figure, a);
        d.largeurTextesBarre = 0;
        for (const auto& texte : d.barre.textes)
            d.largeurTextesBarre =
                std::max(d.largeurTextesBarre, toile.largeur(simple(texte), 12));
        if (finitPar(ouBarre, "outside") && verticale) {
            const double place = std::max((double)LARGEUR_BARRE_COULEURS,
                                          35 + d.largeurTextesBarre + 8 + etiquette);
            if (ouBarre.compare(0, 4, "west") == 0) d.gauche += place;
            else d.droite -= place;
        } else if (finitPar(ouBarre, "outside")) {
            if (ouBarre.compare(0, 5, "north") == 0) d.haut += 40 + etiquette;
            else d.bas -= 40 + etiquette;
        }
    }
    if (d.legendeDehors && ou != "northoutside" && ou != "southoutside")
        d.yLegende = ou.compare(0, 5, "north") == 0 || ou == "bestoutside" ? d.haut
                     : ou.compare(0, 5, "south") == 0 ? d.bas - d.hauteurLegende
                                                      : (d.haut + d.bas - d.hauteurLegende) / 2;
}

// Les entrées de la légende et sa taille.
void mesurerLegende(const Axes& a, const Toile& toile, Disposition& d) {
    if (a.legendeVisible) d.entrees = entreesLegende(a);
    const double police = 12, ligne = 18;
    for (const auto& e : d.entrees) {
        const double l =
            46 + toile.largeur(morceauxInterpretes(e.texte, interpreteDe(a, "legend")), police);
        d.largeursEntrees.push_back(l);
        if (a.legendeHorizontale) d.largeurLegende += l;
        else d.largeurLegende = std::max(d.largeurLegende, l);
    }
    if (!d.entrees.empty())
        d.hauteurLegende =
            a.legendeHorizontale ? ligne + 8 : ligne * (double)d.entrees.size() + 8;
    d.legendeDehors = !d.entrees.empty() && finitPar(a.positionLegende, "outside");
}

}  // namespace

Debords debordsAxe(const Figure& figure, const Axes& a, const Toile& toile,
                   const double tuile[2]) {
    Disposition d;
    const double contour[4] = {0, 0, tuile[0], tuile[1]};
    mesurerTextes(a, toile, contour, d);
    mesurerLegende(a, toile, d);
    // Autour d'une boîte nulle : ce dont elle s'écarte est ce qui déborde.
    placerDehors(figure, a, toile, d);
    Debords r;
    r.cotes[0] = d.gauche + d.textes[0];
    r.cotes[1] = d.textes[1] - d.bas;
    r.cotes[2] = d.textes[2] - d.droite;
    r.cotes[3] = d.haut + d.textes[3];
    const double etiquette = a.etiquetteBarre.empty() ? 0 : 22;
    r.barreDebout = 21 + d.largeurTextesBarre + etiquette;
    r.barreCouchee = 32 + etiquette;
    r.legende[0] = d.largeurLegende;
    r.legende[1] = d.hauteurLegende;
    return r;
}

Disposition disposerAxe(const Figure& figure, const Axes& a, const Toile& toile, double largeur,
                        double hauteur, const PlacesMosaiques& mosaiques) {
    Disposition d;
    double demandee[4], autour[4], zone[4];
    d.visible = conteneurAxe(figure, a, largeur, hauteur, zone);
    placeDemandee(a, demandee, autour);
    // Dans une mosaïque, la tuile donne la boîte.
    const auto rangee = a.mosaique ? mosaiques.boites.find(a.identifiant) : mosaiques.boites.end();
    const bool enMosaique = rangee != mosaiques.boites.end();
    if (enMosaique) {
        d.visible = d.visible && !mosaiques.cachees.count(a.identifiant);
        if (const auto t = mosaiques.barres.find(a.identifiant); t != mosaiques.barres.end())
            d.tuileBarre = &t->second;
        if (const auto t = mosaiques.legendes.find(a.identifiant); t != mosaiques.legendes.end())
            d.tuileLegende = &t->second;
    } else if (!a.positionManuelle && !a.application && zone[3] > 0) {
        // Le titre commun (« sgtitle ») prend sa place au-dessus des cases.
        const double reste =
            1 - std::min(0.5, hauteurTitreCommun(figure, a.conteneur) / zone[3]);
        for (double* r : {demandee, autour}) {
            r[1] *= reste;
            r[3] *= reste;
        }
    }
    // Un rectangle [gauche, bas, largeur, hauteur] du conteneur, en pixels de
    // la figure, l'origine en haut.
    auto enPixels = [&](const double r[4], double& g, double& h, double& dr, double& b) {
        g = zone[0] + r[0] * zone[2];
        dr = zone[0] + (r[0] + r[2]) * zone[2];
        h = zone[1] + (1 - r[1] - r[3]) * zone[3];
        b = zone[1] + (1 - r[1]) * zone[3];
    };
    double g, h, dr, b, og, oh, od, ob;
    enPixels(demandee, g, h, dr, b);
    enPixels(autour, og, oh, od, ob);
    // Un « uiaxes » garde toujours son contour : c'est sa Position.
    const bool tenue = enMosaique || (a.boiteImposee && !a.application);
    if (enMosaique) {
        const Rectangle& r = rangee->second;
        og = g = r.gauche;
        oh = h = r.haut;
        od = dr = r.droite;
        ob = b = r.bas;
        const double boite[4] = {g - zone[0], zone[1] + zone[3] - b, dr - g, b - h};
        for (int k = 0; k < 4; ++k) {
            const double etendue = zone[k % 2 ? 3 : 2];
            demandee[k] = autour[k] = etendue > 0 ? boite[k] / etendue : 0;
        }
    }
    if (a.application) {
        g = og + APP_GAUCHE;
        h = oh + APP_HAUT;
        dr = od - APP_DROITE;
        b = ob - APP_BAS;
    }
    const double contour[4] = {og, oh, od - og, ob - oh};
    mesurerTextes(a, toile, contour, d);

    mesurerLegende(a, toile, d);

    d.gauche = g;
    d.haut = h;
    d.droite = dr;
    d.bas = b;
    if (tenue) {
        // « Preserve the InnerPosition value » (page Control Axes Layout) :
        // la boîte reste, ce qui se pose dehors s'écarte d'elle.
        placerDehors(figure, a, toile, d);
        d.gauche = g - (d.gauche - g);
        d.haut = h - (d.haut - h);
        d.droite = dr - (d.droite - dr);
        d.bas = b - (d.bas - b);
        og = std::min(og, d.gauche - d.textes[0]);
        oh = std::min(oh, d.haut - d.textes[3]);
        od = std::max(od, d.droite + d.textes[2]);
        ob = std::max(ob, d.bas + d.textes[1]);
        placerDehors(figure, a, toile, d);
        d.gauche = g;
        d.haut = h;
        d.droite = dr;
        d.bas = b;
    } else {
        // « Preserve the OuterPosition value » : la boîte se resserre pour que
        // ses textes tiennent dans le contour.
        auto serrer = [](double& debut, double& fin, double de, double a, double t0, double t1) {
            debut = std::max(debut, de + t0);
            fin = std::min(fin, a - t1);
            const double marges = (debut - de) + (a - fin), place = PART_TEXTES * (a - de);
            if (marges > place && marges > 0) {
                debut = de + (debut - de) * place / marges;
                fin = a - (a - fin) * place / marges;
            }
        };
        serrer(d.gauche, d.droite, og, od, d.textes[0], d.textes[2]);
        serrer(d.haut, d.bas, oh, ob, d.textes[3], d.textes[1]);
        placerDehors(figure, a, toile, d);
    }

    // Les mêmes en fractions du conteneur, les nombres demandés tels quels
    // quand rien ne les a changés.
    auto fraction = [](double pixels, double etendue) {
        return etendue > 0 ? pixels / etendue : 0;
    };
    PlaceAxe& p = d.place;
    const bool memeX = d.gauche == g && d.droite == dr && !a.application;
    const bool memeY = d.haut == h && d.bas == b && !a.application;
    p.boite[0] = memeX ? demandee[0] : fraction(d.gauche - zone[0], zone[2]);
    p.boite[2] = memeX ? demandee[2] : fraction(d.droite - d.gauche, zone[2]);
    p.boite[1] = memeY ? demandee[1] : fraction(zone[1] + zone[3] - d.bas, zone[3]);
    p.boite[3] = memeY ? demandee[3] : fraction(d.bas - d.haut, zone[3]);
    for (int k = 0; k < 4; ++k) p.contour[k] = autour[k];
    if (tenue) {
        double g0, h0, d0, b0;
        enPixels(autour, g0, h0, d0, b0);
        if (og != g0 || od != d0) {
            p.contour[0] = fraction(og - zone[0], zone[2]);
            p.contour[2] = fraction(od - og, zone[2]);
        }
        if (oh != h0 || ob != b0) {
            p.contour[1] = fraction(zone[1] + zone[3] - ob, zone[3]);
            p.contour[3] = fraction(ob - oh, zone[3]);
        }
    }
    for (int k = 0; k < 4; ++k) p.textes[k] = fraction(d.textes[k], zone[k % 2 ? 3 : 2]);
    p.largeur = zone[2];
    p.hauteur = zone[3];
    d.visible = d.visible && d.droite > d.gauche + 10 && d.bas > d.haut + 10;
    return d;
}

}  // namespace dessin
}  // namespace matlibre
