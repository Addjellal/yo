// Espace.cpp — le dessin d'un axe en trois dimensions.
//
// MATLAB projette orthographiquement, par la matrice de « viewmtx » : une
// rotation de l'azimut autour de z, puis une inclinaison de l'élévation.
// Les trois axes sont d'abord ramenés à un cube (PlotBoxAspectRatio
// [1 1 1], le défaut de MATLAB ; « axis equal » le fait proportionnel aux
// données), puis la boîte projetée est mise à l'échelle, uniformément,
// pour tenir dans le cadre de l'axe.
//
// La boîte est celle de MATLAB sans « box on » : les trois plans du fond
// portent la grille, et trois arêtes portent les axes — x et y sur le
// plan du bas, à l'avant ; z sur l'arête verticale la plus à gauche.
//
// Les faces, les segments et les marqueurs sont triés du plus lointain au
// plus proche — l'algorithme du peintre —, ce qui suffit aux surfaces de
// MATLAB, dont les mailles ne se traversent pas.
#include <algorithm>
#include <cmath>

#include "Commun.h"
#include "matlibre/Erreur.h"
#include "matlibre/Toile.h"

namespace matlibre {

using namespace dessin;

namespace {

struct Projection {
    double bornes[3][2];
    double demi[3] = {0.5, 0.5, 0.5};   // la demi-longueur de la boîte par axe
    bool inverse[3] = {false, false, false};
    double r[3][3];                      // les lignes de viewmtx
    double echelleX = 1, echelleY = 1, cx = 0, cy = 0;

    // Une coordonnée de données, dans la boîte : de -demi à +demi.
    double normale(int axe, double v) const {
        double bas = bornes[axe][0], haut = bornes[axe][1];
        double t = haut > bas ? (v - bas) / (haut - bas) - 0.5 : 0.0;
        if (inverse[axe]) t = -t;
        return 2 * demi[axe] * t;
    }
    // Un point de la boîte vers l'écran, et sa profondeur (plus grande :
    // plus proche de l'observateur).
    void ecranBoite(double ux, double uy, double uz, double& sx, double& sy,
                    double& profondeur) const {
        double px = r[0][0] * ux + r[0][1] * uy + r[0][2] * uz;
        double py = r[1][0] * ux + r[1][1] * uy + r[1][2] * uz;
        profondeur = r[2][0] * ux + r[2][1] * uy + r[2][2] * uz;
        sx = cx + echelleX * px;
        sy = cy - echelleY * py;
    }
    void ecran(double x, double y, double z, double& sx, double& sy, double& profondeur) const {
        ecranBoite(normale(0, x), normale(1, y), normale(2, z), sx, sy, profondeur);
    }
};

// Ce qui se dessine dans la boîte, à trier par profondeur.
struct Primitive {
    enum Genre { Face, Segment, Marqueur } genre = Face;
    double profondeur = 0;
    std::vector<double> x, y;
    std::string fond, bord;
    double opacite = 1, epaisseur = 1;
    std::string motif = "-";
    FormeMarqueur forme;
    // Une maille ou une face : son rang dans les facettes de l'axe.
    int facette = -1;
};

}  // namespace

namespace dessin {

void dessinerEspace(const Figure& figure, const Axes& a, Toile& toile, int gauche, int droite,
                    int haut, int bas) {
    Projection p;
    limitesAxe(a, p.bornes[0][0], p.bornes[0][1], p.bornes[1][0], p.bornes[1][1]);
    limitesAxeZ(a, p.bornes[2][0], p.bornes[2][1]);
    p.inverse[0] = a.xInverse;
    p.inverse[1] = a.yInverse;
    // « axis equal » : une unité a la même longueur sur les trois axes.
    if (a.proportions == Axes::Proportions::Egales) {
        double etendues[3], plusGrande = 0;
        for (int k = 0; k < 3; ++k) {
            etendues[k] = p.bornes[k][1] - p.bornes[k][0];
            plusGrande = std::max(plusGrande, etendues[k]);
        }
        for (int k = 0; k < 3; ++k)
            p.demi[k] = plusGrande > 0 ? 0.5 * etendues[k] / plusGrande : 0.5;
    }
    const double az = a.azimut * PI / 180, el = a.elevation * PI / 180;
    const double ca = std::cos(az), sa = std::sin(az), ce = std::cos(el), se = std::sin(el);
    const double r[3][3] = {{ca, sa, 0}, {-se * sa, se * ca, ce}, {ce * sa, -ce * ca, se}};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) p.r[i][j] = r[i][j];

    // La boîte projetée, mise à l'échelle pour tenir dans le cadre.
    double sxMin = INFINITY, sxMax = -INFINITY, syMin = INFINITY, syMax = -INFINITY;
    for (int c = 0; c < 8; ++c) {
        double ux = (c & 1 ? 1 : -1) * p.demi[0], uy = (c & 2 ? 1 : -1) * p.demi[1];
        double uz = (c & 4 ? 1 : -1) * p.demi[2];
        double px = r[0][0] * ux + r[0][1] * uy + r[0][2] * uz;
        double py = r[1][0] * ux + r[1][1] * uy + r[1][2] * uz;
        sxMin = std::min(sxMin, px);
        sxMax = std::max(sxMax, px);
        syMin = std::min(syMin, py);
        syMax = std::max(syMax, py);
    }
    // MATLAB étire la boîte pour remplir le cadre (« stretch-to-fill »),
    // sauf quand les proportions sont imposées (« axis equal ») : alors
    // une même échelle dans les deux sens.
    const double largeur = droite - gauche, hauteur = bas - haut;
    p.echelleX = largeur / std::max(sxMax - sxMin, 1e-9);
    p.echelleY = hauteur / std::max(syMax - syMin, 1e-9);
    if (a.proportions != Axes::Proportions::Auto)
        p.echelleX = p.echelleY = std::min(p.echelleX, p.echelleY);
    p.cx = (gauche + droite) / 2.0 - p.echelleX * (sxMin + sxMax) / 2;
    p.cy = (haut + bas) / 2.0 + p.echelleY * (syMin + syMax) / 2;
    // La fenêtre retient le cadre et la projection : un clic s'y ramène
    // aux données (ginput, les bulles).
    CadreAxe cadre;
    cadre.identifiant = a.identifiant;
    cadre.azimut = a.azimut;
    cadre.elevation = a.elevation;
    cadre.espace = true;
    cadre.gauche = gauche;
    cadre.droite = droite;
    cadre.haut = haut;
    cadre.bas = bas;
    for (int i = 0; i < 3; ++i) {
        cadre.bornes[i][0] = p.bornes[i][0];
        cadre.bornes[i][1] = p.bornes[i][1];
        cadre.inverse[i] = p.inverse[i];
        cadre.demi[i] = p.demi[i];
        for (int j = 0; j < 3; ++j) cadre.vue[i][j] = r[i][j];
    }
    cadre.echelleX = p.echelleX;
    cadre.echelleY = p.echelleY;
    cadre.cx = p.cx;
    cadre.cy = p.cy;
    toile.cadreAxe(cadre);

    // Les plans du fond : du côté opposé à l'observateur, dont la direction
    // est la troisième ligne de viewmtx.
    const double fond[3] = {r[2][0] > 0 ? -p.demi[0] : p.demi[0],
                            r[2][1] > 0 ? -p.demi[1] : p.demi[1],
                            r[2][2] >= 0 ? -p.demi[2] : p.demi[2]};
    auto point = [&](double ux, double uy, double uz, double& sx, double& sy) {
        double profondeur;
        p.ecranBoite(ux, uy, uz, sx, sy, profondeur);
    };
    auto segmentBoite = [&](double x0, double y0, double z0, double x1, double y1, double z1,
                            const Trait& t) {
        double ax, ay, bx, by;
        point(x0, y0, z0, ax, ay);
        point(x1, y1, z1, bx, by);
        toile.ligne(ax, ay, bx, by, t);
    };

    std::vector<double> graduations[3];
    std::vector<std::size_t> rangs[3];   // avant d'écarter celles du dehors
    if (a.axesVisibles) {
        graduations[0] = graduationsEffectives(a, 'x', p.bornes[0][0], p.bornes[0][1], false);
        graduations[1] = graduationsEffectives(a, 'y', p.bornes[1][0], p.bornes[1][1], false);
        graduations[2] = graduationsEffectives(a, 'z', p.bornes[2][0], p.bornes[2][1], false);
        for (int k = 0; k < 3; ++k) {
            std::vector<double> dedans;
            for (std::size_t r = 0; r < graduations[k].size(); ++r) {
                const double v = graduations[k][r];
                if (v < p.bornes[k][0] - 1e-9 * (std::fabs(v) + 1) ||
                    v > p.bornes[k][1] + 1e-9 * (std::fabs(v) + 1))
                    continue;
                dedans.push_back(v);
                rangs[k].push_back(r);
            }
            graduations[k] = dedans;
        }
    }

    // Le fond de la boîte (« Color ») : les trois plans derrière les données.
    if (a.axesVisibles && a.fond != "#FFFFFF" && a.fond != "none") {
        const double d[3] = {p.demi[0], p.demi[1], p.demi[2]};
        for (int k = 0; k < 3; ++k) {
            const int u = (k + 1) % 3, v = (k + 2) % 3;
            const double su[4] = {-1, 1, 1, -1}, sv[4] = {-1, -1, 1, 1};
            std::vector<double> x(4), y(4);
            for (std::size_t q = 0; q < 4; ++q) {
                double coin[3];
                coin[k] = fond[k];
                coin[u] = su[q] * d[u];
                coin[v] = sv[q] * d[v];
                point(coin[0], coin[1], coin[2], x[q], y[q]);
            }
            toile.polygone(x, y, a.fond, 1, nullptr);
        }
    }

    // La grille, sur les trois plans du fond.
    if (a.axesVisibles && a.grille) {
        const Trait g = traitGrille();
        for (double v : graduations[0]) {
            double u = p.normale(0, v);
            segmentBoite(u, -p.demi[1], fond[2], u, p.demi[1], fond[2], g);
            segmentBoite(u, fond[1], -p.demi[2], u, fond[1], p.demi[2], g);
        }
        for (double v : graduations[1]) {
            double u = p.normale(1, v);
            segmentBoite(-p.demi[0], u, fond[2], p.demi[0], u, fond[2], g);
            segmentBoite(fond[0], u, -p.demi[2], fond[0], u, p.demi[2], g);
        }
        for (double v : graduations[2]) {
            double u = p.normale(2, v);
            segmentBoite(fond[0], -p.demi[1], u, fond[0], p.demi[1], u, g);
            segmentBoite(-p.demi[0], fond[1], u, p.demi[0], fond[1], u, g);
        }
    }

    // Les séries, réduites à des primitives.
    const std::vector<double>& palette = paletteEnVigueur(figure, a);
    double cmin, cmax;
    limitesCouleur(a, cmin, cmax);
    std::vector<Primitive> primitives;
    std::vector<Facette> lesFacettes;
    bool desFaces = false;
    Repere repere;
    for (int k = 0; k < 3; ++k) {
        repere.bas[k] = p.bornes[k][0];
        repere.haut[k] = p.bornes[k][1];
        repere.demi[k] = p.demi[k];
        repere.inverse[k] = p.inverse[k];
        repere.vue[k] = r[2][k];
    }
    const Projecteur projeter = [&p](double x, double y, double z, double& sx, double& sy,
                                     double& pr) { p.ecran(x, y, z, sx, sy, pr); };
    struct TextePose {
        double x, y;
        const Serie* serie;
    };
    std::vector<TextePose> textes;
    const double boiteTextes[4] = {(double)gauche, (double)haut, (double)droite, (double)bas};
    for (const auto& s : a.series) {
        const std::size_t n = std::min(s.x.size(), s.y.size());
        auto z = [&](std::size_t k) { return k < s.z.size() ? s.z[k] : 0.0; };
        const std::string couleurSerie = couleurDeSerie(figure, a, s);
        if (s.genre == GenreTrace::Lumiere || !s.visible) continue;
        if (s.genre == GenreTrace::Surface || s.genre == GenreTrace::Polygone) {
            // Mailles et faces, fondues et éclairées (Facettes.cpp) : chacune
            // reste une primitive, triée avec les autres.
            std::vector<Facette> lot;
            facettes(figure, a, s, repere, projeter, lot);
            for (auto& f : lot) {
                Primitive q;
                q.genre = Primitive::Face;
                q.profondeur = f.profondeur;
                q.facette = (int)lesFacettes.size();
                lesFacettes.push_back(std::move(f));
                primitives.push_back(std::move(q));
                desFaces = true;
            }
            continue;
        }
        if (s.genre == GenreTrace::Texte) {
            if (s.x.empty() || s.y.empty()) continue;
            TextePose t{0, 0, &s};
            double pr;
            if (s.aspect.unites == "data") p.ecran(s.x[0], s.y[0], z(0), t.x, t.y, pr);
            else placeEnUnites(s.aspect.unites, s.x[0], s.y[0], boiteTextes, t.x, t.y);
            textes.push_back(t);
            continue;
        }
        if (s.genre == GenreTrace::Points) {
            const std::string marqueur = s.marqueur.empty() ? "o" : s.marqueur;
            for (std::size_t k = 0; k < n; ++k) {
                Primitive m;
                m.genre = Primitive::Marqueur;
                double ex, ey;
                p.ecran(s.x[k], s.y[k], z(k), ex, ey, m.profondeur);
                if (!std::isfinite(ex) || !std::isfinite(ey)) continue;
                m.x = {ex};
                m.y = {ey};
                double aire = s.airesPoints.empty()
                                  ? s.tailleMarqueur * s.tailleMarqueur
                                  : s.airesPoints[std::min(k, s.airesPoints.size() - 1)];
                m.forme = formeMarqueur(marqueur, std::sqrt(std::max(aire, 0.0)));
                couleursPoint(s, couleurPoint(palette, cmin, cmax, s, k), m.bord, m.fond);
                if (m.bord == "none" && m.forme.genre == FormeMarqueur::Traits)
                    m.bord = couleurPoint(palette, cmin, cmax, s, k);
                primitives.push_back(std::move(m));
            }
            continue;
        }
        if (s.genre != GenreTrace::Ligne && s.genre != GenreTrace::Tige) continue;
        // Une courbe : ses segments, et ses marqueurs.
        std::vector<double> sx(n), sy(n), sp(n);
        for (std::size_t k = 0; k < n; ++k) p.ecran(s.x[k], s.y[k], z(k), sx[k], sy[k], sp[k]);
        if (s.genre == GenreTrace::Tige && s.style != "none")
            for (std::size_t k = 0; k < n; ++k) {
                // Une tige de STEM3 : du plan de base au point.
                double bx, by, bp;
                p.ecran(s.x[k], s.y[k], s.pied, bx, by, bp);
                if (!std::isfinite(sx[k]) || !std::isfinite(sy[k]) || !std::isfinite(bx)) continue;
                Primitive t;
                t.genre = Primitive::Segment;
                t.x = {bx, sx[k]};
                t.y = {by, sy[k]};
                t.profondeur = (bp + sp[k]) / 2;
                t.bord = couleurSerie;
                t.epaisseur = s.epaisseur;
                t.motif = s.style;
                primitives.push_back(std::move(t));
            }
        if (s.genre == GenreTrace::Ligne && s.style != "none")
            for (std::size_t k = 0; k + 1 < n; ++k) {
                if (!std::isfinite(sx[k]) || !std::isfinite(sx[k + 1]) || !std::isfinite(sy[k]) ||
                    !std::isfinite(sy[k + 1]))
                    continue;
                Primitive t;
                t.genre = Primitive::Segment;
                t.x = {sx[k], sx[k + 1]};
                t.y = {sy[k], sy[k + 1]};
                t.profondeur = (sp[k] + sp[k + 1]) / 2;
                t.bord = couleurSerie;
                t.epaisseur = s.epaisseur;
                t.motif = s.style;
                primitives.push_back(std::move(t));
            }
        if (!s.marqueur.empty() && s.marqueur != "none") {
            const FormeMarqueur forme = formeMarqueur(s.marqueur, s.tailleMarqueur);
            std::string bord, face;
            couleursMarqueur(s, couleurSerie, bord, face);
            for (std::size_t k = 0; k < n; ++k) {
                if (!std::isfinite(sx[k]) || !std::isfinite(sy[k])) continue;
                if (s.sorte == "quiver" && k % 7 != 0) continue;
                Primitive m;
                m.genre = Primitive::Marqueur;
                m.x = {sx[k]};
                m.y = {sy[k]};
                m.profondeur = sp[k];
                m.forme = forme;
                m.bord = bord;
                m.fond = face;
                primitives.push_back(std::move(m));
            }
        }
    }

    // Du plus lointain au plus proche. Sans face, l'ordre des séries suffit
    // et les segments d'une courbe se rejoignent en une seule ligne.
    if (desFaces)
        std::stable_sort(primitives.begin(), primitives.end(),
                         [](const Primitive& u, const Primitive& v) {
                             return u.profondeur < v.profondeur;
                         });
    for (std::size_t k = 0; k < primitives.size(); ++k) {
        const Primitive& q = primitives[k];
        if (q.genre == Primitive::Face) {
            dessinerFacette(toile, lesFacettes[(std::size_t)q.facette]);
        } else if (q.genre == Primitive::Marqueur) {
            dessinerMarqueur(toile, q.forme, q.x[0], q.y[0], q.bord, q.fond);
        } else {
            // Les segments qui se suivent, d'un même trait, ne font qu'une
            // ligne : un fichier léger, des pointillés continus.
            std::vector<double> lx = q.x, ly = q.y;
            while (k + 1 < primitives.size() && primitives[k + 1].genre == Primitive::Segment &&
                   primitives[k + 1].bord == q.bord && primitives[k + 1].motif == q.motif &&
                   primitives[k + 1].epaisseur == q.epaisseur &&
                   primitives[k + 1].x[0] == lx.back() && primitives[k + 1].y[0] == ly.back()) {
                ++k;
                lx.push_back(primitives[k].x[1]);
                ly.push_back(primitives[k].y[1]);
            }
            toile.polyligne(lx, ly, trait(q.bord, q.epaisseur, q.motif));
        }
    }
    for (const auto& t : textes) ecrireTextePose(toile, *t.serie, t.x, t.y);

    // Les bulles de données, posées en dernier, par-dessus tout.
    auto bulles = [&] {
        const double boite[4] = {(double)gauche, (double)haut, (double)droite, (double)bas};
        for (const auto& s : a.series)
            if (!s.bulles.empty() && s.visible)
                dessinerBulles(toile, s, boite,
                               [&p](double x, double y, double z, double& px, double& py) {
                                   double profondeur;
                                   p.ecran(x, y, z, px, py, profondeur);
                                   return std::isfinite(px) && std::isfinite(py);
                               });
    };
    if (!a.axesVisibles) {
        bulles();
        return;
    }

    // Les trois axes : x et y sur le plan du fond en z, à l'avant ; z sur
    // l'arête verticale la plus à gauche.
    const double avantX = -fond[0], avantY = -fond[1];
    double coinX = -p.demi[0], coinY = -p.demi[1], plusAGauche = INFINITY;
    for (int c = 0; c < 4; ++c) {
        double ux = (c & 1 ? 1 : -1) * p.demi[0], uy = (c & 2 ? 1 : -1) * p.demi[1];
        double sx, sy;
        point(ux, uy, fond[2], sx, sy);
        if (sx < plusAGauche - 1e-9) {
            plusAGauche = sx;
            coinX = ux;
            coinY = uy;
        }
    }
    double centreX, centreY;
    point(0, 0, 0, centreX, centreY);
    struct Axe {
        int indice;
        const std::string* etiquette;
        const char* cible;
    };
    const Axe axes[3] = {{0, &a.etiquetteX, "xlabel"},
                         {1, &a.etiquetteY, "ylabel"},
                         {2, &a.etiquetteZ, "zlabel"}};
    for (const Axe& axe : axes) {
        // L'arête de l'axe, d'un bout à l'autre.
        auto lieu = [&](double u, double& sx, double& sy) {
            if (axe.indice == 0) point(u, avantY, fond[2], sx, sy);
            else if (axe.indice == 1) point(avantX, u, fond[2], sx, sy);
            else point(coinX, coinY, u, sx, sy);
        };
        const double demi = p.demi[axe.indice];
        double x0, y0, x1, y1;
        lieu(-demi, x0, y0);
        lieu(demi, x1, y1);
        if (std::hypot(x1 - x0, y1 - y0) < 2) continue;  // vue dans l'axe : rien à graduer
        toile.ligne(x0, y0, x1, y1, traitAxe());
        // La normale à l'arête, vers l'extérieur de la boîte.
        double nx = -(y1 - y0), ny = x1 - x0, norme = std::hypot(nx, ny);
        nx /= norme;
        ny /= norme;
        if (nx * ((x0 + x1) / 2 - centreX) + ny * ((y0 + y1) / 2 - centreY) < 0) {
            nx = -nx;
            ny = -ny;
        }
        // Chaque étiquette est centrée sur la normale, à douze pixels de
        // l'arête : celles de x et de y, qui partent du même coin, s'en
        // écartent chacune de son côté au lieu de se toucher.
        StyleTexte st;
        st.ancre = 'c';
        double plusLarge = 0;
        const std::vector<double>& t = graduations[axe.indice];
        for (std::size_t k = 0; k < t.size(); ++k) {
            double sx, sy;
            lieu(p.normale(axe.indice, t[k]), sx, sy);
            toile.ligne(sx, sy, sx - 5 * nx, sy - 5 * ny, traitAxe());
            std::vector<Morceau> texte = texteGraduation(
                a, "xyz"[axe.indice], rangs[axe.indice][k], t[k], false);
            double l = toile.largeur(texte, 12);
            plusLarge = std::max(plusLarge, l);
            toile.texte(sx + nx * (12 + l / 2), sy + ny * (10 + 7) + 4, texte, st);
        }
        if (!axe.etiquette->empty()) {
            // Au-delà des graduations, le long de l'arête, comme dans MATLAB.
            double recul = 22 + std::fabs(nx) * plusLarge + std::fabs(ny) * 16;
            double angle = -std::atan2(y1 - y0, x1 - x0) * 180 / PI;
            if (angle > 90) angle -= 180;
            if (angle < -90) angle += 180;
            StyleTexte se;
            se.ancre = 'c';
            se.angle = angle;
            dessinerTexteAxe(toile, a, axe.cible, (x0 + x1) / 2 + recul * nx,
                           (y0 + y1) / 2 + recul * ny + 4, se, 'p');
        }
    }
    bulles();
}

}  // namespace dessin
}  // namespace matlibre
