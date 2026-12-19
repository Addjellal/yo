// Bulles.cpp — les bulles de données (« datatip ») et la souris dans un axe.
//
// Une bulle désigne un point d'une série (page DataTip de MathWorks :
// DataIndex, Location 'northeast' par défaut, FontSize 10) ; elle montre
// ses coordonnées, deux lignes dans le plan, trois dans l'espace. Elle se
// dessine sur la toile commune : la fenêtre, le SVG et le PNG la montrent
// pareil.
//
// Le reste ramène un pixel aux données et réciproquement : « ginput », et
// le clic qui pose une bulle.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "Commun.h"
#include "matlibre/Toile.h"

namespace matlibre {

namespace {

bool bulleSurGenre(GenreTrace g) {
    switch (g) {
        case GenreTrace::Ligne:
        case GenreTrace::Points:
        case GenreTrace::Escalier:
        case GenreTrace::Tige:
        case GenreTrace::Barres:
        case GenreTrace::Surface: return true;
        default: return false;
    }
}

// Un nombre comme une bulle le montre : six chiffres significatifs au
// plus, sans zéros inutiles.
std::string nombreBulle(double v) {
    char tampon[32];
    std::snprintf(tampon, sizeof tampon, "%.6g", v);
    return tampon;
}

double distanceSegment(double px, double py, double ax, double ay, double bx, double by) {
    const double dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    double t = l2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / l2 : 0;
    t = std::min(1.0, std::max(0.0, t));
    return std::hypot(px - (ax + t * dx), py - (ay + t * dy));
}

}  // namespace

bool pointBulle(const Serie& s, std::size_t indice, double& x, double& y, double& z) {
    if (indice >= s.x.size() || indice >= s.y.size()) return false;
    x = s.x[indice];
    y = s.y[indice];
    z = indice < s.z.size() ? s.z[indice] : 0.0;
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
}

bool pointBulle(const Serie& s, const BulleDonnees& b, double& x, double& y, double& z) {
    if (b.accrochee) return pointBulle(s, b.indice, x, y, z);
    x = b.point[0];
    y = b.point[1];
    z = b.point[2];
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
}

std::vector<std::string> lignesBulle(const Serie& s, const BulleDonnees& b) {
    if (!b.lignes.empty()) return b.lignes;
    double x, y, z;
    if (!pointBulle(s, b, x, y, z)) return {};
    std::vector<std::string> lignes = {"X " + nombreBulle(x), "Y " + nombreBulle(y)};
    if (serieEspace(s)) lignes.push_back("Z " + nombreBulle(z));
    return lignes;
}

bool pixelDuPoint(const CadreAxe& c, double x, double y, double z, double& px, double& py,
                  bool droite) {
    if (!std::isfinite(x) || !std::isfinite(y)) return false;
    if (c.espace) {
        if (!std::isfinite(z)) return false;
        const double v[3] = {x, y, z};
        double u[3];
        for (int k = 0; k < 3; ++k) {
            const double bas = c.bornes[k][0], haut = c.bornes[k][1];
            double t = haut > bas ? (v[k] - bas) / (haut - bas) - 0.5 : 0.0;
            if (c.inverse[k]) t = -t;
            u[k] = 2 * c.demi[k] * t;
        }
        px = c.cx + c.echelleX * (c.vue[0][0] * u[0] + c.vue[0][1] * u[1] + c.vue[0][2] * u[2]);
        py = c.cy - c.echelleY * (c.vue[1][0] * u[0] + c.vue[1][1] * u[1] + c.vue[1][2] * u[2]);
        return true;
    }
    auto place = [](double v, double bas, double haut, bool log, double p0, double p1,
                    double& p) {
        if (log) {
            if (!(v > 0 && bas > 0 && haut > 0)) return false;
            v = std::log10(v);
            bas = std::log10(bas);
            haut = std::log10(haut);
        }
        p = haut > bas ? p0 + (v - bas) / (haut - bas) * (p1 - p0) : (p0 + p1) / 2;
        return std::isfinite(p);
    };
    const bool d = droite && c.deuxOrdonnees;
    return place(x, c.xmin, c.xmax, c.logX, c.xInverse ? c.droite : c.gauche,
                 c.xInverse ? c.gauche : c.droite, px) &&
           place(y, d ? c.yminDroite : c.ymin, d ? c.ymaxDroite : c.ymax,
                 d ? c.logYDroite : c.logY, c.yInverse ? c.haut : c.bas,
                 c.yInverse ? c.bas : c.haut, py);
}

void pointDuPixel(const CadreAxe& c, double px, double py, double sortie[3]) {
    if (!c.espace) {
        auto valeur = [](double p, double p0, double p1, double bas, double haut, bool log) {
            if (log) {
                bas = std::log10(std::max(bas, 1e-300));
                haut = std::log10(std::max(haut, 1e-300));
            }
            const double v = p1 != p0 ? bas + (p - p0) / (p1 - p0) * (haut - bas) : bas;
            return log ? std::pow(10.0, v) : v;
        };
        sortie[0] = valeur(px, c.xInverse ? c.droite : c.gauche, c.xInverse ? c.gauche : c.droite,
                           c.xmin, c.xmax, c.logX);
        sortie[1] = valeur(py, c.yInverse ? c.haut : c.bas, c.yInverse ? c.bas : c.haut, c.ymin,
                           c.ymax, c.logY);
        sortie[2] = 0;
        return;
    }
    // Le pixel, dans le plan de l'écran de la boîte ; la ligne de visée
    // le traverse selon la troisième ligne de viewmtx, vers l'observateur.
    const double sx = c.echelleX != 0 ? (px - c.cx) / c.echelleX : 0;
    const double sy = c.echelleY != 0 ? (c.cy - py) / c.echelleY : 0;
    double base[3], dir[3];
    for (int k = 0; k < 3; ++k) {
        base[k] = sx * c.vue[0][k] + sy * c.vue[1][k];
        dir[k] = c.vue[2][k];
    }
    // La traversée de la boîte (méthode des tranches) ; le point avant est
    // le plus proche de l'observateur, le plus grand t.
    double tmin = -INFINITY, tmax = INFINITY;
    for (int k = 0; k < 3; ++k) {
        if (std::fabs(dir[k]) < 1e-12) {
            if (std::fabs(base[k]) > c.demi[k] + 1e-12) tmin = INFINITY;
            continue;
        }
        double t0 = (-c.demi[k] - base[k]) / dir[k], t1 = (c.demi[k] - base[k]) / dir[k];
        if (t0 > t1) std::swap(t0, t1);
        tmin = std::max(tmin, t0);
        tmax = std::min(tmax, t1);
    }
    const double t = tmin <= tmax ? tmax : 0.0;
    for (int k = 0; k < 3; ++k) {
        double u = base[k] + t * dir[k];
        double f = c.demi[k] > 0 ? u / (2 * c.demi[k]) : 0;
        if (c.inverse[k]) f = -f;
        sortie[k] = c.bornes[k][0] + (f + 0.5) * (c.bornes[k][1] - c.bornes[k][0]);
    }
}

bool pointVise(const Axes& a, const CadreAxe& c, double px, double py, int& serie,
               std::size_t& indice) {
    // Une courbe se prend à quelques pixels de son trait ; une surface, à
    // quelques pixels d'un sommet ou dans sa maille.
    const double tolerance = 8;
    double meilleur = INFINITY;
    bool trouve = false;
    for (auto s = a.series.rbegin(); s != a.series.rend(); ++s) {
        if (!bulleSurGenre(s->genre) || !s->visible) continue;
        const std::size_t n = std::min(s->x.size(), s->y.size());
        const bool droite = s->cote == 1;
        double ecartSommet = INFINITY, ecartTrait = INFINITY;
        std::size_t proche = 0;
        double ax = 0, ay = 0;
        bool precedent = false;
        const bool trait = (s->genre == GenreTrace::Ligne || s->genre == GenreTrace::Escalier) &&
                           s->style != "none";
        for (std::size_t k = 0; k < n; ++k) {
            double x, y, z;
            double sx, sy;
            if (!pointBulle(*s, k, x, y, z) || !pixelDuPoint(c, x, y, z, sx, sy, droite)) {
                precedent = false;
                continue;
            }
            const double d = std::hypot(sx - px, sy - py);
            if (d < ecartSommet) {
                ecartSommet = d;
                proche = k;
            }
            if (trait && precedent)
                ecartTrait = std::min(ecartTrait, distanceSegment(px, py, ax, ay, sx, sy));
            ax = sx;
            ay = sy;
            precedent = true;
        }
        double ecart = std::min(ecartSommet, ecartTrait);
        double limite = tolerance;
        if (s->genre == GenreTrace::Surface) {
            // La maille sous le pointeur : le sommet le plus proche à moins
            // d'une maille projetée.
            const int m = std::max(s->lignesGrille, 1), l = std::max(s->colonnesGrille, 1);
            limite = std::max(tolerance, std::hypot(c.droite - c.gauche, c.bas - c.haut) /
                                             std::max(m, l));
        }
        if (ecart <= limite && ecart < meilleur) {
            meilleur = ecart;
            serie = s->identifiant;
            indice = proche;
            trouve = true;
        }
    }
    return trouve;
}

namespace dessin {

void dessinerBulles(Toile& toile, const Serie& s, const double cadre[4],
                    const std::function<bool(double, double, double, double&, double&)>& pixel) {
    for (const BulleDonnees& b : s.bulles) {
        if (!b.visible) continue;
        double x, y, z, px, py;
        if (!pointBulle(s, b, x, y, z) || !pixel(x, y, z, px, py)) continue;
        const std::vector<std::string> lignes = lignesBulle(s, b);
        // Les lignes : l'étiquette, puis la valeur en gras, comme les
        // lignes X et Y d'une bulle de MATLAB ; un texte rendu par
        // UpdateFcn s'écrit tel quel.
        const double taille = b.taillePolice * 1.2;
        std::vector<std::vector<Morceau>> textes;
        double largeur = 0;
        for (const std::string& l : lignes) {
            std::vector<Morceau> m;
            const std::size_t blanc = l.find(' ');
            if (b.lignes.empty() && blanc != std::string::npos) {
                m = morceauxInterpretes(l.substr(0, blanc + 1), "none");
                for (Morceau valeur : morceauxInterpretes(l.substr(blanc + 1), "none")) {
                    valeur.gras = true;
                    m.push_back(valeur);
                }
            } else {
                m = morceauxInterpretes(l, b.interprete);
            }
            largeur = std::max(largeur, toile.largeur(m, taille));
            textes.push_back(m);
        }
        const double interligne = taille * 1.25, marge = 5;
        const double l = largeur + 2 * marge, h = interligne * (double)textes.size() + 2 * marge;
        // La boîte se met du côté que dit Location, à quelques pixels du
        // point.
        bool est = b.position.find("east") != std::string::npos;
        bool nord = b.position.find("north") != std::string::npos;
        // LocationMode 'auto' : la bulle passe de l'autre côté du point
        // plutôt que de sortir de l'axe.
        if (!b.positionImposee) {
            if (est && px + 6 + l > cadre[2] && px - 6 - l >= cadre[0]) est = false;
            if (nord && py - 6 - h < cadre[1] && py + 6 + h <= cadre[3]) nord = false;
        }
        const double bx = est ? px + 6 : px - 6 - l;
        const double by = nord ? py - 6 - h : py + 6;
        Trait bord = trait("#404040", 1);
        toile.ligne(px, py, est ? bx : bx + l, nord ? by + h : by, bord);
        toile.rectangle(bx, by, l, h, "#FFFFFF", 0.92, &bord);
        StyleTexte st;
        st.taille = taille;
        st.tailleExplicite = true;
        st.couleur = "#262626";
        if (b.anglePolice == "italic")
            for (auto& m : textes)
                for (auto& morceau : m) morceau.italique = true;
        for (std::size_t k = 0; k < textes.size(); ++k)
            toile.texte(bx + marge, by + marge + interligne * (double)(k + 1) - taille * 0.3,
                        textes[k], st);
        // Le point désigné, cerclé.
        Trait cercle = trait("#000000", 1);
        toile.cercle(px, py, 3.5, "#FFFFFF", &cercle);
    }
}

}  // namespace dessin
}  // namespace matlibre
