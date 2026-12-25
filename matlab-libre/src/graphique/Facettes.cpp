// Facettes.cpp — les mailles d'une surface et les faces d'un patch, prêtes
// à peindre : couleurs fondues (« shading interp ») et éclairage (« light »,
// « lighting », « material »).
//
// Une toile ne sait peindre qu'un polygone d'une seule couleur. Le dégradé
// se fait donc ici, une fois pour le SVG, le PNG et la fenêtre : une maille
// dont les coins n'ont pas la même couleur est découpée en petites mailles
// unies (un quadrillage de la maille, ou de petits triangles pour la face
// d'un patch), chacune de la couleur qu'elle a en son centre. Le découpage
// suit l'écart des couleurs aux coins — un pas d'au plus huit niveaux sur
// 255 — et la taille de la maille à l'écran (pas de morceau de moins de
// trois pixels), et ne passe pas cinq morceaux par côté : un SVG en shading interp
// pèse quelques fois plus qu'en shading flat, pas cent fois.
//
// L'éclairage suit les pages Lighting Overview, Reflectance
// Characteristics, Surface Properties et Patch Properties de MathWorks :
// une lumière ambiante (AmbientLightColor de l'axe, qui ne paraît que si
// une lumière visible est dans l'axe), puis, pour chaque lumière, une part
// diffuse et une tache spéculaire. Les pages ne donnent pas la formule ;
// MatLibre prend le modèle de Phong, la tache par le vecteur médian
// (Blinn), chaque terme multiplié composante par composante par la couleur
// de la lumière (la page de la réflectance le dit de l'ambiante : une
// lumière verte n'éclaire pas un objet rouge) :
//
//   C = ka·Ca·Co + Σ [ kd·max(0,N·L)·Cl·Co + ks·max(0,N·H)^n·Cl·(sc + (1-sc)·Co) ]
//
// où Co est la couleur de l'objet, Cl celle de la lumière, sc la
// SpecularColorReflectance (1 : la tache a la couleur de la lumière seule ;
// 0 : celle de la lumière et de l'objet ; « les proportions varient
// linéairement entre les deux »). Le calcul se fait dans la boîte de l'axe
// (les données ramenées au cube qu'on voit), l'observateur à l'infini dans
// la direction de la vue. C se met sous la forme Co·M + S, où M et S ne
// dépendent que de la normale : « lighting gouraud » interpole M et S d'un
// sommet à l'autre, « lighting flat » les prend à la normale de la face.
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <tuple>

#include "Commun.h"
#include "matlibre/Erreur.h"

namespace matlibre {

namespace {

struct Rvb {
    double r = 0, v = 0, b = 0;
};

Rvb rvbDe(const std::string& hex) {
    Rvb c;
    auto chiffre = [](char x) {
        if (x >= '0' && x <= '9') return x - '0';
        if (x >= 'a' && x <= 'f') return x - 'a' + 10;
        if (x >= 'A' && x <= 'F') return x - 'A' + 10;
        return 0;
    };
    if (hex.size() == 7 && hex[0] == '#') {
        c.r = (chiffre(hex[1]) * 16 + chiffre(hex[2])) / 255.0;
        c.v = (chiffre(hex[3]) * 16 + chiffre(hex[4])) / 255.0;
        c.b = (chiffre(hex[5]) * 16 + chiffre(hex[6])) / 255.0;
    } else if (hex.size() == 4 && hex[0] == '#') {
        c.r = chiffre(hex[1]) * 17 / 255.0;
        c.v = chiffre(hex[2]) * 17 / 255.0;
        c.b = chiffre(hex[3]) * 17 / 255.0;
    }
    return c;
}

int octet(double x) {
    if (!(x > 0)) return 0;
    if (x >= 1) return 255;
    return (int)std::lround(x * 255.0);
}

std::string hexaDe(const Rvb& c) {
    return formater("#%02X%02X%02X", octet(c.r), octet(c.v), octet(c.b));
}

Rvb couleurPalette(const std::vector<double>& palette, double cmin, double cmax, double v) {
    int r, g, b;
    couleurEchelle(palette, v, cmin, cmax, r, g, b);
    return {r / 255.0, g / 255.0, b / 255.0};
}

// M et S en un point (voir l'en-tête) : la couleur éclairée est Co·M + S.
struct Termes {
    double m[3] = {1, 1, 1};
    double s[3] = {0, 0, 0};
};

Termes melange(const Termes& a, const Termes& b, double t) {
    Termes r;
    for (int i = 0; i < 3; ++i) {
        r.m[i] = a.m[i] + (b.m[i] - a.m[i]) * t;
        r.s[i] = a.s[i] + (b.s[i] - a.s[i]) * t;
    }
    return r;
}

Rvb eclaire(const Rvb& c, const Termes& t) {
    return {c.r * t.m[0] + t.s[0], c.v * t.m[1] + t.s[1], c.b * t.m[2] + t.s[2]};
}

Rvb melange(const Rvb& a, const Rvb& b, double t) {
    return {a.r + (b.r - a.r) * t, a.v + (b.v - a.v) * t, a.b + (b.b - a.b) * t};
}

double ecart(const Rvb& a, const Rvb& b) {
    return 255.0 * std::max({std::fabs(a.r - b.r), std::fabs(a.v - b.v), std::fabs(a.b - b.b)});
}

bool normaliser(double n[3]) {
    double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (!(l > 0) || !std::isfinite(l)) return false;
    for (int i = 0; i < 3; ++i) n[i] /= l;
    return true;
}

}  // namespace

void normalesSurface(const Serie& s, const double e[3], std::vector<double>& n) {
    const int m = s.lignesGrille, c = s.colonnesGrille;
    const std::size_t total = (std::size_t)m * (std::size_t)c;
    n.assign(3 * total, 0.0);
    if (m < 2 || c < 2 || s.x.size() < total || s.y.size() < total || s.z.size() < total) return;
    auto point = [&](int i, int j, double p[3]) {
        std::size_t k = (std::size_t)i + (std::size_t)j * (std::size_t)m;
        p[0] = s.x[k] * e[0];
        p[1] = s.y[k] * e[1];
        p[2] = s.z[k] * e[2];
    };
    for (int j = 0; j < c; ++j)
        for (int i = 0; i < m; ++i) {
            // Différences centrées le long des colonnes et des lignes de la
            // grille (décentrées au bord) ; la normale est leur produit
            // vectoriel, tournée vers les z croissants pour une grille
            // ordinaire (x selon les colonnes, y selon les lignes), comme
            // celle de surfnorm.
            double a[3], b[3], dj[3], di[3];
            point(i, std::min(j + 1, c - 1), a);
            point(i, std::max(j - 1, 0), b);
            for (int q = 0; q < 3; ++q) dj[q] = a[q] - b[q];
            point(std::min(i + 1, m - 1), j, a);
            point(std::max(i - 1, 0), j, b);
            for (int q = 0; q < 3; ++q) di[q] = a[q] - b[q];
            double v[3] = {dj[1] * di[2] - dj[2] * di[1], dj[2] * di[0] - dj[0] * di[2],
                           dj[0] * di[1] - dj[1] * di[0]};
            normaliser(v);
            std::size_t k = (std::size_t)i + (std::size_t)j * (std::size_t)m;
            for (int q = 0; q < 3; ++q) n[k + (std::size_t)q * total] = std::isfinite(v[q]) ? v[q]
                                                                                         : 0.0;
        }
}

void normalesPolygone(const Serie& s, const double e[3], std::vector<double>& faces,
                      std::vector<double>& sommets) {
    const std::size_t n = std::min(s.x.size(), s.y.size());
    faces.clear();
    sommets.assign(3 * n, 0.0);
    auto z = [&](std::size_t k) { return k < s.z.size() ? s.z[k] : 0.0; };
    // La normale de chaque face par la méthode de Newell (celle que nomme
    // la page Patch Properties), puis, pour chaque sommet, la somme des
    // normales des faces qui le partagent — les sommets de même position.
    std::map<std::tuple<double, double, double>, std::array<double, 3>> cumul;
    std::size_t debut = 0;
    std::vector<std::pair<std::size_t, std::size_t>> plages;
    while (debut < n) {
        std::size_t fin = debut;
        while (fin < n && std::isfinite(s.x[fin]) && std::isfinite(s.y[fin])) ++fin;
        if (fin > debut) {
            double v[3] = {0, 0, 0};
            for (std::size_t k = debut; k < fin; ++k) {
                std::size_t l = k + 1 < fin ? k + 1 : debut;
                double xa = s.x[k] * e[0], ya = s.y[k] * e[1], za = z(k) * e[2];
                double xb = s.x[l] * e[0], yb = s.y[l] * e[1], zb = z(l) * e[2];
                v[0] += (ya - yb) * (za + zb);
                v[1] += (za - zb) * (xa + xb);
                v[2] += (xa - xb) * (ya + yb);
            }
            for (std::size_t k = debut; k < fin; ++k) {
                auto& somme = cumul[std::make_tuple(s.x[k], s.y[k], z(k))];
                for (int q = 0; q < 3; ++q) somme[(std::size_t)q] += v[q];
            }
            normaliser(v);
            faces.insert(faces.end(), {v[0], v[1], v[2]});
            plages.push_back({debut, fin});
        }
        debut = fin + 1;
    }
    for (const auto& pl : plages)
        for (std::size_t k = pl.first; k < pl.second; ++k) {
            auto somme = cumul[std::make_tuple(s.x[k], s.y[k], z(k))];
            double v[3] = {somme[0], somme[1], somme[2]};
            normaliser(v);
            for (int q = 0; q < 3; ++q) sommets[k * 3 + (std::size_t)q] = v[q];
        }
}

namespace dessin {

double Repere::echelle(int axe) const {
    double e = haut[axe] > bas[axe] ? 2 * demi[axe] / (haut[axe] - bas[axe]) : 0.0;
    return inverse[axe] ? -e : e;
}

double Repere::boite(int axe, double v) const {
    double t = haut[axe] > bas[axe] ? (v - bas[axe]) / (haut[axe] - bas[axe]) - 0.5 : 0.0;
    if (inverse[axe]) t = -t;
    return 2 * demi[axe] * t;
}

namespace {

struct LumiereBoite {
    bool locale = false;
    double p[3] = {0, 0, 0};   // la position (locale) ou la direction (à l'infini)
    double c[3] = {1, 1, 1};
};

struct Eclairage {
    bool actif = false;
    std::vector<LumiereBoite> lumieres;
    double ambiante[3] = {1, 1, 1};
    double vue[3] = {0, 0, 1};
};

Eclairage eclairageDe(const Axes& a, const Repere& rep) {
    Eclairage e;
    for (int i = 0; i < 3; ++i) {
        e.ambiante[i] = a.couleurAmbiante[i];
        e.vue[i] = rep.vue[i];
    }
    normaliser(e.vue);
    for (const auto& s : a.series) {
        if (s.genre != GenreTrace::Lumiere || !s.visible || s.x.empty() || s.y.empty() ||
            s.z.empty())
            continue;
        LumiereBoite l;
        l.locale = s.lumiereLocale;
        const double pos[3] = {s.x[0], s.y[0], s.z[0]};
        for (int i = 0; i < 3; ++i) {
            // Un point se ramène à la boîte comme les données ; une
            // direction (lumière à l'infini) se transforme comme un écart
            // de deux points.
            l.p[i] = l.locale ? rep.boite(i, pos[i]) : pos[i] * rep.echelle(i);
            l.c[i] = s.couleurLumiere[i];
        }
        if (!l.locale && !normaliser(l.p)) continue;
        e.lumieres.push_back(l);
    }
    e.actif = !e.lumieres.empty();
    return e;
}

// Les termes de l'éclairage en un point P de la boîte, de normale N (dans la
// boîte, non nécessairement unitaire).
Termes termes(const Eclairage& e, const Serie& s, const double P[3], const double normale[3]) {
    Termes t;
    double n[3] = {normale[0], normale[1], normale[2]};
    if (!normaliser(n)) return t;
    double nv = n[0] * e.vue[0] + n[1] * e.vue[1] + n[2] * e.vue[2];
    if (nv < 0) {
        // Une face vue de dos : « reverselit » l'éclaire comme si sa normale
        // regardait l'observateur, « unlit » ne l'éclaire pas, « lit » la
        // garde telle.
        if (s.eclairageDos == "unlit") return t;
        if (s.eclairageDos == "reverselit")
            for (double& x : n) x = -x;
    }
    for (int i = 0; i < 3; ++i) {
        t.m[i] = s.forceAmbiante * e.ambiante[i];
        t.s[i] = 0;
    }
    for (const auto& l : e.lumieres) {
        double L[3];
        for (int i = 0; i < 3; ++i) L[i] = l.locale ? l.p[i] - P[i] : l.p[i];
        if (!normaliser(L)) continue;
        double nl = n[0] * L[0] + n[1] * L[1] + n[2] * L[2];
        if (nl <= 0) continue;
        double H[3] = {L[0] + e.vue[0], L[1] + e.vue[1], L[2] + e.vue[2]};
        double tache = 0;
        if (normaliser(H)) {
            double nh = std::max(0.0, n[0] * H[0] + n[1] * H[1] + n[2] * H[2]);
            tache = s.forceSpeculaire * std::pow(nh, std::max(s.exposantSpeculaire, 1e-9));
        }
        const double sc = s.reflexionSpeculaire;
        for (int i = 0; i < 3; ++i) {
            t.m[i] += s.forceDiffuse * nl * l.c[i] + tache * (1 - sc) * l.c[i];
            t.s[i] += tache * sc * l.c[i];
        }
    }
    return t;
}

// Une normale donnée en coordonnées des données, ramenée à la boîte : la
// transformée par l'inverse de l'échelle.
void normaleVersBoite(const Repere& rep, const double n[3], double sortie[3]) {
    for (int i = 0; i < 3; ++i) {
        double e = rep.echelle(i);
        if (std::fabs(e) < 1e-300) e = e < 0 ? -1e-300 : 1e-300;
        sortie[i] = n[i] / e;
    }
}

// Le pas de découpage : assez de morceaux pour que deux voisins ne
// diffèrent que de quelques niveaux, sans morceau de moins de trois pixels
// ni plus de cinq par côté.
int decoupage(double ecartCouleurs, double taillePixels) {
    if (ecartCouleurs <= 1.5) return 1;
    int k = (int)std::ceil(ecartCouleurs / 8.0);
    k = std::min(k, (int)std::ceil(taillePixels / 3.0));
    return std::max(1, std::min(k, 5));
}

Facette::Piece piece(std::vector<double> x, std::vector<double> y, const Rvb& c, bool joint) {
    Facette::Piece p;
    p.x = std::move(x);
    p.y = std::move(y);
    p.couleur = hexaDe(c);
    p.joint = joint;
    return p;
}

// Un segment d'arête, d'une couleur par bout : découpé s'il le faut.
void segmentDegrade(Facette& f, double x0, double y0, double x1, double y1, const Rvb& c0,
                    const Rvb& c1) {
    int k = decoupage(ecart(c0, c1), std::hypot(x1 - x0, y1 - y0));
    for (int i = 0; i < k; ++i) {
        double t0 = (double)i / k, t1 = (double)(i + 1) / k, tm = (i + 0.5) / k;
        Facette::Segment seg;
        seg.x0 = x0 + (x1 - x0) * t0;
        seg.y0 = y0 + (y1 - y0) * t0;
        seg.x1 = x0 + (x1 - x0) * t1;
        seg.y1 = y0 + (y1 - y0) * t1;
        seg.couleur = hexaDe(melange(c0, c1, tm));
        f.segments.push_back(seg);
    }
}

bool estMode(const std::string& m) { return m == "flat" || m == "interp"; }

}  // namespace

void facettes(const Figure& figure, const Axes& a, const Serie& s, const Repere& rep,
              const Projecteur& ecran, std::vector<Facette>& sortie) {
    const std::vector<double>& palette = paletteEnVigueur(figure, a);
    double cmin, cmax;
    limitesCouleur(a, cmin, cmax);
    const Eclairage ecl = eclairageDe(a, rep);
    const bool eclaireFaces = ecl.actif && s.eclairageFaces != "none";
    const bool eclaireAretes = ecl.actif && s.eclairageAretes != "none";
    const std::size_t n = std::min(s.x.size(), s.y.size());
    auto z = [&](std::size_t k) { return k < s.z.size() ? s.z[k] : 0.0; };
    const double e[3] = {rep.echelle(0), rep.echelle(1), rep.echelle(2)};
    auto boite = [&](std::size_t k, double P[3]) {
        P[0] = rep.boite(0, s.x[k]);
        P[1] = rep.boite(1, s.y[k]);
        P[2] = rep.boite(2, z(k));
    };

    if (s.genre == GenreTrace::Surface) {
        const int m = s.lignesGrille, c = s.colonnesGrille;
        if (m < 2 || c < 2 || n < (std::size_t)m * (std::size_t)c) return;
        const std::size_t total = (std::size_t)m * (std::size_t)c;
        std::vector<double> sx(n), sy(n), sp(n);
        for (std::size_t k = 0; k < n; ++k) ecran(s.x[k], s.y[k], z(k), sx[k], sy[k], sp[k]);
        auto valeur = [&](std::size_t k) {
            return k < s.valeursCouleurPoints.size() ? s.valeursCouleurPoints[k] : z(k);
        };
        // Les normales aux sommets, dans la boîte : imposées (en données),
        // ou calculées sur la grille ramenée à la boîte.
        std::vector<double> normales;
        std::vector<Termes> auSommet;
        const bool gouraud = (eclaireFaces && s.eclairageFaces == "gouraud") ||
                             (eclaireAretes && s.eclairageAretes == "gouraud");
        if (ecl.actif) {
            if (s.normalesSommets.size() == 3 * total) {
                normales.resize(3 * total);
                for (std::size_t k = 0; k < total; ++k) {
                    double nd[3] = {s.normalesSommets[k], s.normalesSommets[k + total],
                                    s.normalesSommets[k + 2 * total]};
                    double nb[3];
                    normaleVersBoite(rep, nd, nb);
                    for (int q = 0; q < 3; ++q) normales[k + (std::size_t)q * total] = nb[q];
                }
            } else {
                normalesSurface(s, e, normales);
            }
            if (gouraud) {
                auSommet.resize(total);
                for (std::size_t k = 0; k < total; ++k) {
                    double P[3], N[3] = {normales[k], normales[k + total], normales[k + 2 * total]};
                    boite(k, P);
                    auSommet[k] = termes(ecl, s, P, N);
                }
            }
        }
        const bool sansAretes = s.style == "none" || s.modeAretes == "none";
        for (int j = 0; j + 1 < c; ++j)
            for (int i = 0; i + 1 < m; ++i) {
                const std::size_t k00 = (std::size_t)i + (std::size_t)j * (std::size_t)m;
                const std::size_t k10 = k00 + 1, k01 = k00 + (std::size_t)m, k11 = k01 + 1;
                const std::size_t coin[4] = {k00, k10, k11, k01};
                bool fini = true;
                for (std::size_t k : coin)
                    if (!std::isfinite(sx[k]) || !std::isfinite(sy[k])) fini = false;
                if (!fini) continue;
                Facette f;
                f.profondeur = (sp[k00] + sp[k10] + sp[k11] + sp[k01]) / 4;
                f.opacite = s.opacite;
                f.opaciteBord = opaciteBord(s);
                f.epaisseur = s.epaisseur;
                f.motif = s.style == "none" ? "-" : s.style;
                // Les termes de la face (lighting flat) : à la normale de la
                // maille, le produit vectoriel de ses diagonales, en son
                // centre.
                Termes faceT;
                if (ecl.actif) {
                    double p[4][3];
                    for (int q = 0; q < 4; ++q) boite(coin[q], p[q]);
                    double d1[3], d2[3], P[3];
                    for (int q = 0; q < 3; ++q) {
                        d1[q] = p[2][q] - p[0][q];     // k11 - k00
                        d2[q] = p[3][q] - p[1][q];     // k01 - k10
                        P[q] = (p[0][q] + p[1][q] + p[2][q] + p[3][q]) / 4;
                    }
                    double N[3] = {d2[1] * d1[2] - d2[2] * d1[1], d2[2] * d1[0] - d2[0] * d1[2],
                                   d2[0] * d1[1] - d2[1] * d1[0]};
                    if (s.normalesSommets.size() == 3 * total) {
                        for (int q = 0; q < 3; ++q) {
                            N[q] = 0;
                            for (std::size_t k : coin) N[q] += normales[k + (std::size_t)q * total];
                        }
                    }
                    faceT = termes(ecl, s, P, N);
                }
                // La face.
                if (s.modeFaces != "none") {
                    const bool interp = s.modeFaces == "interp";
                    Rvb uni = estMode(s.modeFaces)
                                  ? couleurPalette(palette, cmin, cmax, valeur(k00))
                                  : rvbDe(s.modeFaces);
                    const bool gF = eclaireFaces && s.eclairageFaces == "gouraud";
                    auto termesEn = [&](double u, double v) {
                        // u le long des lignes (k00 → k10), v des colonnes.
                        if (!gF) return eclaireFaces ? faceT : Termes();
                        Termes bas = melange(auSommet[k00], auSommet[k10], u);
                        Termes haut = melange(auSommet[k01], auSommet[k11], u);
                        return melange(bas, haut, v);
                    };
                    auto couleurEn = [&](double u, double v) {
                        Rvb base = uni;
                        if (interp) {
                            double bas = valeur(k00) + (valeur(k10) - valeur(k00)) * u;
                            double haut = valeur(k01) + (valeur(k11) - valeur(k01)) * u;
                            base = couleurPalette(palette, cmin, cmax, bas + (haut - bas) * v);
                        }
                        return eclaire(base, termesEn(u, v));
                    };
                    double plusGrandEcart = 0;
                    const Rvb coins[4] = {couleurEn(0, 0), couleurEn(1, 0), couleurEn(1, 1),
                                          couleurEn(0, 1)};
                    for (int q = 0; q < 4; ++q)
                        for (int r = q + 1; r < 4; ++r)
                            plusGrandEcart = std::max(plusGrandEcart, ecart(coins[q], coins[r]));
                    double taille = 0;
                    for (int q = 0; q < 4; ++q) {
                        std::size_t ka = coin[q], kb = coin[(q + 1) % 4];
                        taille = std::max(taille, std::hypot(sx[kb] - sx[ka], sy[kb] - sy[ka]));
                    }
                    int kd = decoupage(plusGrandEcart, taille);
                    if (!interp && !gF) kd = 1;
                    if (kd == 1) {
                        // Une maille unie garde la couleur de MATLAB pour
                        // « flat » (le coin de plus petit indice) ; seule
                        // une maille fondue prend celle de son centre.
                        Rvb unie = interp || gF ? couleurEn(0.5, 0.5) : coins[0];
                        f.pieces.push_back(piece({sx[k00], sx[k10], sx[k11], sx[k01]},
                                                 {sy[k00], sy[k10], sy[k11], sy[k01]}, unie,
                                                 interp || gF));
                        if (!estMode(s.modeFaces) && !eclaireFaces)
                            f.pieces.back().couleur = s.modeFaces;
                    } else {
                        auto lieu = [&](double u, double v, double& x, double& y) {
                            double xb = sx[k00] + (sx[k10] - sx[k00]) * u;
                            double yb = sy[k00] + (sy[k10] - sy[k00]) * u;
                            double xh = sx[k01] + (sx[k11] - sx[k01]) * u;
                            double yh = sy[k01] + (sy[k11] - sy[k01]) * u;
                            x = xb + (xh - xb) * v;
                            y = yb + (yh - yb) * v;
                        };
                        for (int b = 0; b < kd; ++b)
                            for (int q = 0; q < kd; ++q) {
                                double u0 = (double)q / kd, u1 = (double)(q + 1) / kd;
                                double v0 = (double)b / kd, v1 = (double)(b + 1) / kd;
                                std::vector<double> px(4), py(4);
                                lieu(u0, v0, px[0], py[0]);
                                lieu(u1, v0, px[1], py[1]);
                                lieu(u1, v1, px[2], py[2]);
                                lieu(u0, v1, px[3], py[3]);
                                f.pieces.push_back(piece(std::move(px), std::move(py),
                                                         couleurEn((u0 + u1) / 2, (v0 + v1) / 2),
                                                         true));
                            }
                    }
                }
                // Les arêtes.
                if (!sansAretes) {
                    const bool interpA = s.modeAretes == "interp";
                    const bool gA = eclaireAretes && s.eclairageAretes == "gouraud";
                    Rvb uniA = s.modeAretes == "flat"
                                   ? couleurPalette(palette, cmin, cmax,
                                                    s.modeFaces == "interp"
                                                        ? (valeur(k00) + valeur(k10) +
                                                           valeur(k11) + valeur(k01)) / 4
                                                        : valeur(k00))
                               : interpA ? Rvb()
                                         : rvbDe(s.modeAretes);
                    auto couleurSommet = [&](std::size_t k) {
                        Rvb base = interpA ? couleurPalette(palette, cmin, cmax, valeur(k))
                                           : uniA;
                        if (!eclaireAretes) return base;
                        return eclaire(base, gA ? auSommet[k] : faceT);
                    };
                    if (!interpA && !gA) {
                        Rvb uni = eclaireAretes ? eclaire(uniA, faceT) : uniA;
                        f.contourX = {sx[k00], sx[k10], sx[k11], sx[k01]};
                        f.contourY = {sy[k00], sy[k10], sy[k11], sy[k01]};
                        f.couleurContour = estMode(s.modeAretes) || eclaireAretes
                                               ? hexaDe(uni)
                                               : s.modeAretes;
                    } else {
                        for (int q = 0; q < 4; ++q) {
                            std::size_t ka = coin[q], kb = coin[(q + 1) % 4];
                            segmentDegrade(f, sx[ka], sy[ka], sx[kb], sy[kb], couleurSommet(ka),
                                           couleurSommet(kb));
                        }
                    }
                }
                sortie.push_back(std::move(f));
            }
        return;
    }

    if (s.genre != GenreTrace::Polygone) return;
    // Un patch : des faces séparées par des NaN, une couleur par face, ou
    // une valeur par sommet.
    const std::string couleurSerie = couleurDeSerie(figure, a, s);
    std::vector<double> normalesFaces, normalesSommets;
    if (ecl.actif) {
        normalesPolygone(s, e, normalesFaces, normalesSommets);
        if (s.normalesSommets.size() == 3 * n) {
            for (std::size_t k = 0; k < n; ++k) {
                double nd[3] = {s.normalesSommets[k], s.normalesSommets[k + n],
                                s.normalesSommets[k + 2 * n]};
                double nb[3];
                normaleVersBoite(rep, nd, nb);
                for (int q = 0; q < 3; ++q) normalesSommets[k * 3 + (std::size_t)q] = nb[q];
            }
        }
    }
    const bool parSommet = s.valeursSommets.size() >= n && n > 0;
    std::size_t debut = 0, rang = 0, rangFace = 0;
    while (debut < n) {
        std::size_t fin = debut;
        while (fin < n && std::isfinite(s.x[fin]) && std::isfinite(s.y[fin])) ++fin;
        if (fin - debut >= 3) {
            Facette f;
            f.opacite = s.opacite;
            f.opaciteBord = opaciteBord(s);
            f.epaisseur = s.epaisseur;
            const std::size_t nb = fin - debut;
            std::vector<double> px(nb), py(nb);
            double somme = 0;
            for (std::size_t k = debut; k < fin; ++k) {
                double pr;
                ecran(s.x[k], s.y[k], z(k), px[k - debut], py[k - debut], pr);
                somme += pr;
            }
            f.profondeur = somme / (double)nb;
            std::string couleurFace = couleurSerie;
            if (!s.couleursPoints.empty())
                couleurFace = s.couleursPoints[std::min(rang, s.couleursPoints.size() - 1)];
            else if (!s.valeursCouleurPoints.empty())
                couleurFace = hexaDe(couleurPalette(
                    palette, cmin, cmax,
                    s.valeursCouleurPoints[std::min(rang, s.valeursCouleurPoints.size() - 1)]));
            Termes faceT;
            std::vector<Termes> auSommet;
            if (ecl.actif) {
                double P[3] = {0, 0, 0}, N[3] = {0, 0, 0};
                for (std::size_t k = debut; k < fin; ++k) {
                    double Q[3];
                    boite(k, Q);
                    for (int q = 0; q < 3; ++q) P[q] += Q[q] / (double)nb;
                }
                for (int q = 0; q < 3; ++q)
                    N[q] = rangFace * 3 + 2 < normalesFaces.size()
                               ? normalesFaces[rangFace * 3 + (std::size_t)q]
                               : 0.0;
                faceT = termes(ecl, s, P, N);
                auSommet.resize(nb);
                for (std::size_t k = debut; k < fin; ++k) {
                    double Q[3], M[3];
                    boite(k, Q);
                    for (int q = 0; q < 3; ++q) M[q] = normalesSommets[k * 3 + (std::size_t)q];
                    auSommet[k - debut] = termes(ecl, s, Q, M);
                }
            }
            if (s.modeFaces != "none") {
                const bool interp = s.modeFaces == "interp" && parSommet;
                const bool gF = eclaireFaces && s.eclairageFaces == "gouraud";
                Rvb uni = rvbDe(estMode(s.modeFaces) ? couleurFace : s.modeFaces);
                if (!interp && !gF) {
                    f.pieces.push_back(piece(px, py, eclaireFaces ? eclaire(uni, faceT) : uni,
                                             false));
                    if (!eclaireFaces)
                        f.pieces.back().couleur = estMode(s.modeFaces) ? couleurFace : s.modeFaces;
                } else {
                    // Un éventail de triangles depuis le premier sommet, chacun
                    // découpé en petits triangles.
                    auto valeurSommet = [&](std::size_t q) { return s.valeursSommets[debut + q]; };
                    for (std::size_t t = 1; t + 1 < nb; ++t) {
                        const std::size_t sommet[3] = {0, t, t + 1};
                        auto couleurEn = [&](double l0, double l1, double l2) {
                            Rvb base = uni;
                            if (interp)
                                base = couleurPalette(palette, cmin, cmax,
                                                      l0 * valeurSommet(sommet[0]) +
                                                          l1 * valeurSommet(sommet[1]) +
                                                          l2 * valeurSommet(sommet[2]));
                            if (!eclaireFaces) return base;
                            if (!gF) return eclaire(base, faceT);
                            Termes tt;
                            for (int q = 0; q < 3; ++q) {
                                tt.m[q] = l0 * auSommet[sommet[0]].m[q] +
                                          l1 * auSommet[sommet[1]].m[q] +
                                          l2 * auSommet[sommet[2]].m[q];
                                tt.s[q] = l0 * auSommet[sommet[0]].s[q] +
                                          l1 * auSommet[sommet[1]].s[q] +
                                          l2 * auSommet[sommet[2]].s[q];
                            }
                            return eclaire(base, tt);
                        };
                        const Rvb c0 = couleurEn(1, 0, 0), c1 = couleurEn(0, 1, 0),
                                  c2 = couleurEn(0, 0, 1);
                        double plusGrandEcart =
                            std::max({ecart(c0, c1), ecart(c1, c2), ecart(c0, c2)});
                        double taille = 0;
                        for (int q = 0; q < 3; ++q) {
                            std::size_t ia = sommet[q], ib = sommet[(q + 1) % 3];
                            taille = std::max(taille, std::hypot(px[ib] - px[ia], py[ib] - py[ia]));
                        }
                        const int kd = decoupage(plusGrandEcart, taille);
                        auto lieu = [&](int i, int j, double& x, double& y) {
                            double l1 = (double)i / kd, l2 = (double)j / kd, l0 = 1 - l1 - l2;
                            x = l0 * px[sommet[0]] + l1 * px[sommet[1]] + l2 * px[sommet[2]];
                            y = l0 * py[sommet[0]] + l1 * py[sommet[1]] + l2 * py[sommet[2]];
                        };
                        for (int i = 0; i < kd; ++i)
                            for (int j = 0; i + j < kd; ++j) {
                                // Le triangle « debout », puis, s'il y a
                                // place, le triangle renversé à côté de lui.
                                for (int renverse = 0; renverse < 2; ++renverse) {
                                    if (renverse && i + j + 2 > kd) break;
                                    int a0 = renverse ? i + 1 : i, b0 = renverse ? j : j;
                                    int a1 = renverse ? i + 1 : i + 1, b1 = renverse ? j + 1 : j;
                                    int a2 = renverse ? i : i, b2 = renverse ? j + 1 : j + 1;
                                    std::vector<double> tx(3), ty(3);
                                    lieu(a0, b0, tx[0], ty[0]);
                                    lieu(a1, b1, tx[1], ty[1]);
                                    lieu(a2, b2, tx[2], ty[2]);
                                    double l1 = (a0 + a1 + a2) / (3.0 * kd);
                                    double l2 = (b0 + b1 + b2) / (3.0 * kd);
                                    f.pieces.push_back(piece(std::move(tx), std::move(ty),
                                                             couleurEn(1 - l1 - l2, l1, l2),
                                                             true));
                                }
                            }
                    }
                }
            }
            if (s.modeAretes != "none") {
                const bool interpA = s.modeAretes == "interp" && parSommet;
                const bool gA = eclaireAretes && s.eclairageAretes == "gouraud";
                Rvb uniA = rvbDe(estMode(s.modeAretes) ? couleurFace : s.modeAretes);
                if (!interpA && !gA) {
                    f.contourX = px;
                    f.contourY = py;
                    f.couleurContour = eclaireAretes ? hexaDe(eclaire(uniA, faceT))
                                       : estMode(s.modeAretes) ? couleurFace
                                                               : s.modeAretes;
                } else {
                    auto couleurSommet = [&](std::size_t q) {
                        Rvb base = interpA ? couleurPalette(palette, cmin, cmax,
                                                            s.valeursSommets[debut + q])
                                           : uniA;
                        if (!eclaireAretes) return base;
                        return eclaire(base, gA ? auSommet[q] : faceT);
                    };
                    for (std::size_t q = 0; q < nb; ++q) {
                        std::size_t r = (q + 1) % nb;
                        segmentDegrade(f, px[q], py[q], px[r], py[r], couleurSommet(q),
                                       couleurSommet(r));
                    }
                }
            }
            sortie.push_back(std::move(f));
            ++rangFace;
        } else if (fin > debut) {
            ++rangFace;
        }
        ++rang;
        debut = fin + 1;
    }
}

}  // namespace dessin

// La caméra de MatLibre regarde le centre de la boîte depuis la direction
// de la vue ; « camlight » la tourne de AZ vers la droite et de EL vers le
// haut, autour de ce centre (« the camera target is the center of
// rotation », page camlight). Une source locale est posée à dix fois la
// taille de la boîte (la page ne donne pas la distance de la caméra) ; une
// source à l'infini garde la direction.
void positionCamlight(const Axes& a, double az, double el, bool locale, double sortie[3]) {
    dessin::Repere rep;
    limitesAxe(a, rep.bas[0], rep.haut[0], rep.bas[1], rep.haut[1]);
    limitesAxeZ(a, rep.bas[2], rep.haut[2]);
    rep.inverse[0] = a.xInverse;
    rep.inverse[1] = a.yInverse;
    if (a.proportions == Axes::Proportions::Egales) {
        double etendues[3], plusGrande = 0;
        for (int k = 0; k < 3; ++k) {
            etendues[k] = rep.haut[k] - rep.bas[k];
            plusGrande = std::max(plusGrande, etendues[k]);
        }
        for (int k = 0; k < 3; ++k)
            rep.demi[k] = plusGrande > 0 ? 0.5 * etendues[k] / plusGrande : 0.5;
    }
    const double pi = 3.14159265358979323846;
    const double va = a.azimut * pi / 180, ve = a.elevation * pi / 180;
    const double ca = std::cos(va), sa = std::sin(va), ce = std::cos(ve), se = std::sin(ve);
    // Les lignes de viewmtx : la droite de l'écran, son haut, l'observateur.
    const double r[3][3] = {{ca, sa, 0}, {-se * sa, se * ca, ce}, {ce * sa, -ce * ca, se}};
    const double alpha = az * pi / 180, beta = el * pi / 180;
    const double camera[3] = {std::cos(beta) * std::sin(alpha), std::sin(beta),
                              std::cos(beta) * std::cos(alpha)};
    double d[3];
    for (int i = 0; i < 3; ++i)
        d[i] = camera[0] * r[0][i] + camera[1] * r[1][i] + camera[2] * r[2][i];
    for (int i = 0; i < 3; ++i) {
        if (locale) {
            double u = 10 * d[i];
            double t = u / (2 * rep.demi[i]);
            if (rep.inverse[i]) t = -t;
            sortie[i] = rep.bas[i] + (t + 0.5) * (rep.haut[i] - rep.bas[i]);
        } else {
            double e = rep.echelle(i);
            sortie[i] = std::fabs(e) > 1e-300 ? d[i] / e : d[i];
        }
    }
}

namespace dessin {

bool axeEclaire(const Axes& a) {
    for (const auto& s : a.series)
        if (s.genre == GenreTrace::Lumiere && s.visible) return true;
    return false;
}

void dessinerFacette(Toile& toile, const Facette& f) {
    const bool contour =
        !f.contourX.empty() && !f.couleurContour.empty() && f.couleurContour != "none";
    Trait bord = trait(f.couleurContour, f.epaisseur, f.motif);
    bord.opacite = f.opaciteBord;
    // Une face unie et son contour, de même tracé, en un seul polygone :
    // c'est le cas ordinaire, et le fichier reste celui d'avant le dégradé.
    if (f.pieces.size() == 1 && !f.pieces[0].joint && contour &&
        f.pieces[0].x == f.contourX && f.pieces[0].y == f.contourY) {
        toile.polygone(f.contourX, f.contourY, f.pieces[0].couleur, f.opacite, &bord);
    } else {
        for (const auto& p : f.pieces) {
            // Un morceau d'une maille découpée porte un liseré de sa
            // couleur : sans lui, l'anticrénelage laisserait voir le fond
            // entre deux morceaux voisins.
            Trait lisere = trait(p.couleur, 0.5);
            toile.polygone(p.x, p.y, p.couleur, f.opacite,
                           p.joint && f.opacite >= 1 ? &lisere : nullptr);
        }
        if (contour) toile.polygone(f.contourX, f.contourY, "none", 1, &bord);
    }
    // Les segments qui se suivent, d'une même couleur, ne font qu'une ligne.
    for (std::size_t k = 0; k < f.segments.size(); ++k) {
        std::vector<double> lx = {f.segments[k].x0, f.segments[k].x1};
        std::vector<double> ly = {f.segments[k].y0, f.segments[k].y1};
        while (k + 1 < f.segments.size() && f.segments[k + 1].couleur == f.segments[k].couleur &&
               f.segments[k + 1].x0 == lx.back() && f.segments[k + 1].y0 == ly.back()) {
            ++k;
            lx.push_back(f.segments[k].x1);
            ly.push_back(f.segments[k].y1);
        }
        Trait t = trait(f.segments[k].couleur, f.epaisseur, f.motif);
        t.opacite = f.opaciteBord;
        toile.polyligne(lx, ly, t);
    }
}

}  // namespace dessin
}  // namespace matlibre
