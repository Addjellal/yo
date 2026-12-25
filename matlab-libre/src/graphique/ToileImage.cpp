// ToileImage.cpp — la toile qui trame la figure en pixels (voir Toile.h).
//
// « print -dpng », « saveas(f,'a.png') » et « exportgraphics » écrivent une
// image, à la console comme au bureau : le tramage ne doit donc demander
// ni Qt ni police du système. Il est fait ici, sur le dessin commun
// (dessinerFigure), comme le SVG l'écrit : mêmes traits, mêmes motifs,
// mêmes jointures, même découpe. Les textes prennent une police de traits,
// celle d'Hershey (PoliceHershey.cpp), posée dans la chasse d'Helvetica que
// la mise en page suppose : la figure a la même place pour chaque texte
// qu'en SVG.
//
// Anticrénelage : chaque forme est remplie d'un coup, ses contours rangés
// dans un tableau d'aires signées que la somme de chaque ligne change en
// couverture exacte du pixel (la méthode de l'accumulation d'aires, celle
// des rastériseurs de polices). Un trait est l'union de ses morceaux —
// quadrilatères, jointures, bouts — tous orientés dans le même sens : la
// couverture, bornée à 1, ne repeint pas deux fois un recouvrement.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "PoliceHershey.h"
#include "matlibre/Toile.h"

namespace matlibre {

namespace {

constexpr double kPi = 3.14159265358979323846;

struct Couleur {
    float r = 0, v = 0, b = 0;
    bool aucune = false;
};

int chiffreHexa(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

// Les couleurs qu'écrit le dessin : « #RRGGBB », « #RGB », « rgb(r,v,b) »,
// un nom, ou « none ». Un nom inconnu donne le noir, comme la toile Qt.
Couleur lireCouleur(const std::string& t) {
    Couleur c;
    if (t.empty() || t == "none") {
        c.aucune = true;
        return c;
    }
    int r = 0, v = 0, b = 0;
    if (t[0] == '#' && t.size() == 4) {
        r = chiffreHexa(t[1]) * 17;
        v = chiffreHexa(t[2]) * 17;
        b = chiffreHexa(t[3]) * 17;
    } else if (t[0] == '#' && t.size() == 7) {
        r = chiffreHexa(t[1]) * 16 + chiffreHexa(t[2]);
        v = chiffreHexa(t[3]) * 16 + chiffreHexa(t[4]);
        b = chiffreHexa(t[5]) * 16 + chiffreHexa(t[6]);
    } else if (t.compare(0, 4, "rgb(") == 0) {
        if (std::sscanf(t.c_str(), "rgb(%d,%d,%d)", &r, &v, &b) != 3) r = v = b = 0;
    } else {
        static const struct {
            const char* nom;
            int r, v, b;
        } noms[] = {{"white", 255, 255, 255}, {"black", 0, 0, 0},     {"red", 255, 0, 0},
                    {"green", 0, 128, 0},     {"lime", 0, 255, 0},    {"blue", 0, 0, 255},
                    {"yellow", 255, 255, 0},  {"cyan", 0, 255, 255},  {"magenta", 255, 0, 255},
                    {"gray", 128, 128, 128},  {"grey", 128, 128, 128}, {"orange", 255, 165, 0}};
        for (const auto& n : noms)
            if (t == n.nom) {
                r = n.r;
                v = n.v;
                b = n.b;
            }
    }
    auto borne = [](int x) { return (float)std::min(255, std::max(0, x)) / 255.0f; };
    c.r = borne(r);
    c.v = borne(v);
    c.b = borne(b);
    return c;
}

struct Pt {
    double x, y;
};

// Un nombre de pixels arrondi en entier, borné avant la conversion : un
// fort zoom donne des coordonnées de 1e10 ou plus, que la conversion en
// int ferait boucler (ou dont elle ferait un comportement indéfini).
int pixelBorne(double v) {
    if (!(v == v)) return 0;
    return (int)std::lround(std::min(1e9, std::max(-1e9, v)));
}
using Contour = std::vector<Pt>;

double aire(const Contour& c) {
    double a = 0;
    for (std::size_t k = 0; k < c.size(); ++k) {
        const Pt& p = c[k];
        const Pt& q = c[(k + 1) % c.size()];
        a += p.x * q.y - q.x * p.y;
    }
    return a / 2;
}

// Tous les morceaux d'un trait tournent dans le même sens : leur union se
// remplit sans trou là où deux d'entre eux se recouvrent.
void orienter(Contour& c) {
    if (aire(c) < 0) std::reverse(c.begin(), c.end());
}

void disque(std::vector<Contour>& sortie, Pt centre, double rayon) {
    if (!(rayon > 0)) return;
    const int n = (int)std::min(256.0, std::max(8.0, std::ceil(2 * kPi * rayon / 0.75)));
    Contour c;
    c.reserve((std::size_t)n);
    for (int k = 0; k < n; ++k) {
        double t = 2 * kPi * k / n;
        c.push_back({centre.x + rayon * std::cos(t), centre.y + rayon * std::sin(t)});
    }
    orienter(c);
    sortie.push_back(std::move(c));
}

// Les contours qui couvrent un trait d'épaisseur L le long de BRUT : un
// quadrilatère par segment, une jointure à chaque sommet intérieur — en
// onglet, en biseau au-delà de la limite de 4 du SVG, ou ronde —, des bouts
// plats (ceux du SVG) ou ronds (ceux des lettres).
void contoursTrait(const std::vector<Pt>& brut, bool ferme, double l, bool rond,
                   std::vector<Contour>& sortie) {
    std::vector<Pt> p;
    p.reserve(brut.size());
    for (const Pt& q : brut)
        if (p.empty() || std::hypot(q.x - p.back().x, q.y - p.back().y) > 1e-9) p.push_back(q);
    if (ferme && p.size() > 1 &&
        std::hypot(p.front().x - p.back().x, p.front().y - p.back().y) <= 1e-9)
        p.pop_back();
    const double h = l / 2;
    if (!(h > 0) || p.empty()) return;
    if (p.size() == 1) {
        if (rond) disque(sortie, p[0], h);
        return;
    }
    if (p.size() == 2) ferme = false;
    const std::size_t n = p.size();
    const std::size_t segments = ferme ? n : n - 1;
    for (std::size_t i = 0; i < segments; ++i) {
        const Pt a = p[i], b = p[(i + 1) % n];
        double dx = b.x - a.x, dy = b.y - a.y, lg = std::hypot(dx, dy);
        double nx = -dy / lg * h, ny = dx / lg * h;
        Contour c = {{a.x + nx, a.y + ny}, {b.x + nx, b.y + ny}, {b.x - nx, b.y - ny},
                     {a.x - nx, a.y - ny}};
        orienter(c);
        sortie.push_back(std::move(c));
    }
    for (std::size_t i = ferme ? 0 : 1; i < (ferme ? n : n - 1); ++i) {
        const Pt avant = p[(i + n - 1) % n], ici = p[i], apres = p[(i + 1) % n];
        if (rond) {
            disque(sortie, ici, h);
            continue;
        }
        double l1 = std::hypot(ici.x - avant.x, ici.y - avant.y);
        double l2 = std::hypot(apres.x - ici.x, apres.y - ici.y);
        Pt d1{(ici.x - avant.x) / l1, (ici.y - avant.y) / l1};
        Pt d2{(apres.x - ici.x) / l2, (apres.y - ici.y) / l2};
        double croix = d1.x * d2.y - d1.y * d2.x;
        if (std::fabs(croix) < 1e-12 && d1.x * d2.x + d1.y * d2.y > 0) continue;
        // Le côté extérieur du coude est opposé au sens où il tourne.
        double s = croix > 0 ? -1.0 : 1.0;
        Pt n1{-d1.y, d1.x}, n2{-d2.y, d2.x};
        Pt a{ici.x + s * h * n1.x, ici.y + s * h * n1.y};
        Pt b{ici.x + s * h * n2.x, ici.y + s * h * n2.y};
        Pt m{n1.x + n2.x, n1.y + n2.y};
        double lm = std::hypot(m.x, m.y);
        Contour c;
        if (lm > 1e-9) {
            m = {m.x / lm, m.y / lm};
            double cosDemi = m.x * n1.x + m.y * n1.y;
            if (cosDemi > 0.25) {
                Pt pointe{ici.x + s * h * m.x / cosDemi, ici.y + s * h * m.y / cosDemi};
                c = {ici, a, pointe, b};
            }
        }
        if (c.empty()) c = {ici, a, b};
        orienter(c);
        sortie.push_back(std::move(c));
    }
    if (!ferme && rond) {
        disque(sortie, p.front(), h);
        disque(sortie, p.back(), h);
    }
}

// Où l'on en est du motif d'un trait en tirets : l'élément en cours (pair :
// tracé, impair : sauté) et ce qu'il en reste.
struct Phase {
    std::size_t indice = 0;
    double reste = 0;
    bool trace() const { return indice % 2 == 0; }
};

// Avance la phase de L sans rien tracer : les périodes entières ne
// changent rien, d'où le reste de la division — un trait long de 1e9
// pixels hors du champ ne coûte rien.
void avancer(Phase& phase, const std::vector<double>& motif, double periode, double l) {
    if (!(l > 0)) return;
    l = std::fmod(l, periode);
    while (l > 0) {
        if (l < phase.reste) {
            phase.reste -= l;
            return;
        }
        l -= phase.reste;
        phase.indice = (phase.indice + 1) % motif.size();
        phase.reste = motif[phase.indice];
    }
}

// La part [T0,T1] du segment A–B qui tombe dans le rectangle R (Liang et
// Barsky) ; faux s'il n'y en a pas.
bool dansRectangle(Pt a, Pt b, const double r[4], double& t0, double& t1) {
    t0 = 0;
    t1 = 1;
    const double d[2] = {b.x - a.x, b.y - a.y};
    const double o[2] = {a.x, a.y};
    for (int axe = 0; axe < 2; ++axe) {
        const double bas = r[axe], haut = r[axe + 2];
        if (d[axe] == 0) {
            if (o[axe] < bas || o[axe] > haut) return false;
            continue;
        }
        double ta = (bas - o[axe]) / d[axe], tb = (haut - o[axe]) / d[axe];
        if (ta > tb) std::swap(ta, tb);
        t0 = std::max(t0, ta);
        t1 = std::min(t1, tb);
        if (t0 > t1) return false;
    }
    return true;
}

// Une ligne brisée coupée en tirets : le motif alterne longueurs tracées et
// longueurs sautées, et reprend d'un segment à l'autre, comme en SVG. Seul
// ce qui tombe dans le rectangle CHAMP (la découpe, élargie de l'épaisseur
// du trait) est haché ; le reste ne fait qu'avancer le motif.
std::vector<std::vector<Pt>> tirets(const std::vector<Pt>& p, const std::vector<double>& motif,
                                    const double champ[4]) {
    std::vector<std::vector<Pt>> morceaux;
    if (p.size() < 2) return morceaux;
    double periode = 0;
    for (double m : motif) periode += m;
    if (!(periode > 0)) return morceaux;
    Phase phase;
    phase.reste = motif[0];
    std::vector<Pt> courant;
    auto finir = [&]() {
        if (courant.size() > 1) morceaux.push_back(courant);
        courant.clear();
    };
    for (std::size_t k = 0; k + 1 < p.size(); ++k) {
        const Pt a0 = p[k], b0 = p[k + 1];
        const double total = std::hypot(b0.x - a0.x, b0.y - a0.y);
        if (!(total > 0)) continue;
        double t0, t1;
        if (!dansRectangle(a0, b0, champ, t0, t1)) {
            finir();
            avancer(phase, motif, periode, total);
            continue;
        }
        if (t0 > 0) {
            finir();
            avancer(phase, motif, periode, t0 * total);
        }
        Pt a{a0.x + (b0.x - a0.x) * t0, a0.y + (b0.y - a0.y) * t0};
        const Pt b{a0.x + (b0.x - a0.x) * t1, a0.y + (b0.y - a0.y) * t1};
        if (phase.trace() && courant.empty()) courant.push_back(a);
        double lg = (t1 - t0) * total;
        while (lg > 0) {
            const double pas = std::min(phase.reste, lg);
            const Pt m{a.x + (b.x - a.x) * pas / lg, a.y + (b.y - a.y) * pas / lg};
            if (phase.trace()) courant.push_back(m);
            a = m;
            lg -= pas;
            phase.reste -= pas;
            if (phase.reste <= 1e-12) {
                finir();
                phase.indice = (phase.indice + 1) % motif.size();
                phase.reste = motif[phase.indice];
                if (phase.trace()) courant.push_back(a);
            }
        }
        if (t1 < 1) {
            finir();
            avancer(phase, motif, periode, (1 - t1) * total);
        }
    }
    finir();
    return morceaux;
}

// Les motifs du SVG, en pixels de la figure.
std::vector<double> motifTrait(const std::string& m) {
    if (m == "--") return {8, 4};
    if (m == ":") return {2, 3};
    if (m == "-.") return {8, 3, 2, 3};
    return {};
}

// Le caractère suivant d'un texte UTF-8, et sa longueur en octets.
char32_t lireUtf8(const std::string& s, std::size_t i, std::size_t& longueur) {
    unsigned char c = (unsigned char)s[i];
    int suite = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
    if (suite < 0 || i + (std::size_t)suite >= s.size()) {
        longueur = 1;
        return 0xFFFD;
    }
    char32_t code = suite == 0 ? c : suite == 1 ? (c & 0x1F) : suite == 2 ? (c & 0x0F) : (c & 0x07);
    for (int k = 1; k <= suite; ++k) {
        unsigned char o = (unsigned char)s[i + (std::size_t)k];
        if ((o & 0xC0) != 0x80) {
            longueur = 1;
            return 0xFFFD;
        }
        code = (code << 6) | (o & 0x3F);
    }
    longueur = (std::size_t)suite + 1;
    return code;
}

// Les lettres accentuées du latin-1 : la lettre de base et son accent, que
// la police Hershey n'a pas d'un seul tenant.
enum class Accent { Aucun, Aigu, Grave, Circonflexe, Trema, Tilde, Rond, Cedille };

bool decomposer(char32_t c, char& base, Accent& accent) {
    static const char* const bases = "AAAAAAACEEEEIIII" "DNOOOOO*OUUUUY**"
                                     "aaaaaaaceeeeiiii" "dnooooo/ouuuuy*y";
    static const char accents[] = "GACTRO.CGACRGACR" ".TGACTR..GACRA.."
                                  "GACTRO.CGACRGACR" ".TGACTR..GACRA.R";
    if (c < 0xC0 || c > 0xFF) return false;
    base = bases[c - 0xC0];
    char a = accents[c - 0xC0];
    if (base == '*' || base == '/' || base == 'D' || base == 'd' || a == '.') return false;
    switch (a) {
        case 'A': accent = Accent::Aigu; break;
        case 'G': accent = Accent::Grave; break;
        case 'C': accent = base == 'C' || base == 'c' ? Accent::Cedille : Accent::Circonflexe;
            break;
        case 'T': accent = Accent::Tilde; break;
        case 'R': accent = Accent::Trema; break;
        case 'O': accent = Accent::Rond; break;
        default: return false;
    }
    return true;
}

// Les traits d'un accent, en unités Hershey, autour de l'axe du glyphe ;
// HAUT est le haut de la lettre (−5 en bas de casse, −12 en capitale).
std::vector<std::vector<Pt>> traitsAccent(Accent a, double haut) {
    switch (a) {
        case Accent::Aigu: return {{{-1, haut - 3}, {2, haut - 6}}};
        case Accent::Grave: return {{{-2, haut - 6}, {1, haut - 3}}};
        case Accent::Circonflexe: return {{{-3, haut - 3}, {0, haut - 6}, {3, haut - 3}}};
        case Accent::Trema: return {{{-2.5, haut - 4}}, {{2.5, haut - 4}}};
        case Accent::Tilde:
            return {{{-4, haut - 3}, {-2, haut - 5}, {2, haut - 3}, {4, haut - 5}}};
        case Accent::Rond:
            return {{{0, haut - 7}, {1.5, haut - 5.5}, {0, haut - 4}, {-1.5, haut - 5.5},
                     {0, haut - 7}}};
        case Accent::Cedille: return {{{0, 9}, {1.5, 11}, {-1, 13}}};
        default: return {};
    }
}

// Les traits d'un glyphe Hershey, en unités de la police : X depuis l'axe
// du glyphe, Y vers le bas, la ligne de base à 9. SAUF_POINT retire le
// premier trait (le point du i, sous un accent).
std::vector<std::vector<Pt>> traitsHershey(const char* donnees, bool saufPoint) {
    std::vector<std::vector<Pt>> traits;
    const double milieu = ((donnees[0] - 'R') + (donnees[1] - 'R')) / 2.0;
    std::vector<Pt> courant;
    for (const char* q = donnees + 2; q[0] && q[1]; q += 2) {
        if (q[0] == ' ' && q[1] == 'R') {
            if (!courant.empty()) traits.push_back(std::move(courant));
            courant.clear();
            continue;
        }
        courant.push_back({(q[0] - 'R') - milieu, (double)(q[1] - 'R')});
    }
    if (!courant.empty()) traits.push_back(std::move(courant));
    if (saufPoint && traits.size() > 1) traits.erase(traits.begin());
    return traits;
}

// Le glyphe d'un caractère : celui de la police, une lettre accentuée
// composée, ou, à défaut, un rectangle vide — on voit qu'il manque.
std::vector<std::vector<Pt>> traitsCaractere(char32_t c) {
    if (const char* g = glypheHershey(c)) return traitsHershey(g, false);
    char base = 0;
    Accent accent = Accent::Aucun;
    if (decomposer(c, base, accent)) {
        const char* g = glypheHershey((char32_t)(unsigned char)base);
        auto traits = traitsHershey(g, base == 'i' && accent != Accent::Cedille);
        bool capitale = base >= 'A' && base <= 'Z';
        for (auto& t : traitsAccent(accent, capitale ? -12 : -5)) traits.push_back(t);
        return traits;
    }
    if (c == ' ' || c == 0xA0) return {};
    return {{{-5, -12}, {5, -12}, {5, 9}, {-5, 9}, {-5, -12}}};
}

struct Rect {
    int x0, y0, x1, y1;
};

class ToileImage : public Toile {
public:
    ToileImage(int largeur, int hauteur, double echelle)
        : l_(largeur), h_(hauteur), e_(echelle),
          pixels_((std::size_t)largeur * (std::size_t)hauteur * 3, 1.0f) {
        decoupes_.push_back({0, 0, largeur, hauteur});
    }

    ImageRVB image() const {
        ImageRVB im;
        im.largeur = l_;
        im.hauteur = h_;
        im.pixels.resize(pixels_.size());
        for (std::size_t k = 0; k < pixels_.size(); ++k)
            im.pixels[k] = (unsigned char)std::lround(std::min(1.0f, std::max(0.0f, pixels_[k])) *
                                                      255.0f);
        return im;
    }

    // La chasse d'Helvetica, comme le SVG : la mise en page est la même.
    double largeur(const std::vector<Morceau>& texte, double taille, bool gras) const override {
        double l = 0;
        for (const auto& m : texte)
            l += largeurHelvetica(m.texte, taille * m.echelle, gras || m.gras);
        return l;
    }

    void ligne(double x1, double y1, double x2, double y2, const Trait& t) override {
        tracer({{x1, y1}, {x2, y2}}, false, t, true);
    }

    void polyligne(const std::vector<double>& x, const std::vector<double>& y,
                   const Trait& t) override {
        std::vector<Pt> morceau;
        for (std::size_t k = 0; k < x.size() && k < y.size(); ++k) {
            if (!std::isfinite(x[k]) || !std::isfinite(y[k])) {
                tracer(morceau, false, t, true);
                morceau.clear();
                continue;
            }
            morceau.push_back({x[k], y[k]});
        }
        tracer(morceau, false, t, true);
    }

    void polygone(const std::vector<double>& x, const std::vector<double>& y,
                  const std::string& fond, double opacite, const Trait* bord) override {
        std::vector<Pt> p;
        for (std::size_t k = 0; k < x.size() && k < y.size(); ++k) {
            if (!std::isfinite(x[k]) || !std::isfinite(y[k])) return;
            p.push_back({x[k], y[k]});
        }
        if (p.empty()) return;
        std::vector<Contour> c{versPixels(p)};
        remplir(c, lireCouleur(fond), opacite);
        // Le SVG borde un polygone d'un trait plein, sans motif.
        if (bord) tracer(p, true, *bord, false);
    }

    void rectangle(double x, double y, double l, double h, const std::string& fond,
                   double opacite, const Trait* bord) override {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(l) || !std::isfinite(h))
            return;
        // Une classe de la feuille de style (le cadre de la barre de
        // couleurs) remplace le fond par « fill:none ».
        const bool classe = bord && !bord->classe.empty();
        if (!bord) {
            // Sans bord : posé sur la grille des pixels, sans lissage. Les
            // cases voisines d'une image se touchent alors sans couture.
            remplirRect(x, y, l, h, lireCouleur(fond), opacite);
            return;
        }
        std::vector<Pt> p{{x, y}, {x + l, y}, {x + l, y + h}, {x, y + h}};
        if (!classe) {
            std::vector<Contour> c{versPixels(p)};
            remplir(c, lireCouleur(fond), opacite);
        }
        tracer(p, true, *bord, true);
    }

    void cercle(double cx, double cy, double r, const std::string& fond,
                const Trait* bord) override {
        if (!std::isfinite(cx) || !std::isfinite(cy) || !(r > 0)) return;
        std::vector<Contour> c;
        disque(c, {cx * e_, cy * e_}, r * e_);
        remplir(c, lireCouleur(fond), 1.0);
        if (!bord) return;
        if (c.empty()) return;
        std::vector<Pt> p = c[0];
        for (Pt& q : p) q = {q.x / e_, q.y / e_};
        tracer(p, true, *bord, true);
    }

    void texte(double x, double y, const std::vector<Morceau>& morceaux,
               const StyleTexte& s) override {
        if (!std::isfinite(x) || !std::isfinite(y)) return;
        // La taille que le SVG donne : celle du programme, sinon celle de
        // la feuille de style (15 pour un titre, 12 ailleurs).
        const double taille = s.tailleExplicite ? s.taille : s.classe == "titre" ? 15 : 12;
        const double total = largeur(morceaux, taille, s.gras);
        double curseur = s.ancre == 'c' ? -total / 2 : s.ancre == 'r' ? -total : 0.0;
        const Couleur couleurTexte = lireCouleur(s.couleur.empty() ? "#222" : s.couleur);
        const double angle = s.angle * kPi / 180;
        const double ca = std::cos(angle), sa = std::sin(angle);
        for (const auto& m : morceaux) {
            const double t = taille * m.echelle;
            const bool gras = s.gras || m.gras;
            // Un exposant monte d'un tiers de la taille, un indice descend
            // d'un cinquième, comme dans la toile du bureau.
            const double decalage = m.niveau > 0   ? -0.33 * taille * m.niveau
                                    : m.niveau < 0 ? 0.2 * taille * -m.niveau
                                                   : 0.0;
            // La capitale d'Helvetica fait 0,718 de la taille ; celle
            // d'Hershey, 21 unités.
            const double unite = 0.718 * t / 21.0;
            std::vector<Contour> contours;
            for (std::size_t i = 0; i < m.texte.size();) {
                std::size_t n = 1;
                char32_t c = lireUtf8(m.texte, i, n);
                const double chasse = largeurHelvetica(m.texte.substr(i, n), t, gras);
                const double milieu = curseur + chasse / 2;
                for (const auto& trait : traitsCaractere(c)) {
                    std::vector<Pt> p;
                    for (const Pt& g : trait) {
                        double u = milieu + g.x * unite;
                        double v = decalage + (g.y - 9) * unite;
                        if (s.italique || m.italique) u -= (g.y - 9) * unite * 0.2;
                        p.push_back({(x + u * ca + v * sa) * e_, (y - u * sa + v * ca) * e_});
                    }
                    contoursTrait(p, false, std::max(0.7, t * e_ * (gras ? 0.12 : 0.075)), true,
                                  contours);
                }
                curseur += chasse;
                i += n;
            }
            remplir(contours, m.couleur.empty() ? couleurTexte : lireCouleur(m.couleur), 1.0);
        }
    }

    void decouper(double x, double y, double l, double h) override {
        Rect r{pixelBorne(x * e_), pixelBorne(y * e_), pixelBorne((x + l) * e_),
               pixelBorne((y + h) * e_)};
        const Rect& d = decoupes_.back();
        decoupes_.push_back({std::max(r.x0, d.x0), std::max(r.y0, d.y0), std::min(r.x1, d.x1),
                             std::min(r.y1, d.y1)});
    }
    void finDecoupe() override {
        if (decoupes_.size() > 1) decoupes_.pop_back();
    }

private:
    Contour versPixels(const std::vector<Pt>& p) const {
        Contour c;
        c.reserve(p.size());
        for (const Pt& q : p) c.push_back({q.x * e_, q.y * e_});
        return c;
    }

    // Un trait le long de P (en pixels de la figure), coupé en tirets
    // selon son motif ; MOTIF dit si le motif s'applique.
    void tracer(const std::vector<Pt>& p, bool ferme, const Trait& t, bool motif) {
        if (p.empty() || t.motif == "none") return;
        const Couleur c = lireCouleur(t.couleur);
        if (c.aucune) return;
        Contour q = versPixels(p);
        std::vector<Contour> contours;
        const double l = t.epaisseur * e_;
        std::vector<double> m = motif ? motifTrait(t.motif) : std::vector<double>();
        if (m.empty()) {
            contoursTrait(q, ferme, l, false, contours);
        } else {
            for (double& d : m) d *= e_;
            if (ferme) q.push_back(q.front());
            const Rect& d = decoupes_.back();
            const double champ[4] = {d.x0 - l - 1.0, d.y0 - l - 1.0, d.x1 + l + 1.0,
                                     d.y1 + l + 1.0};
            for (const auto& morceau : tirets(q, m, champ))
                contoursTrait(morceau, false, l, false, contours);
        }
        remplir(contours, c, t.opacite);
    }

    void melanger(std::size_t k, const Couleur& c, float a) {
        float* p = &pixels_[k * 3];
        p[0] += (c.r - p[0]) * a;
        p[1] += (c.v - p[1]) * a;
        p[2] += (c.b - p[2]) * a;
    }

    void remplirRect(double x, double y, double l, double h, const Couleur& c, double opacite) {
        if (c.aucune || !(opacite > 0)) return;
        const Rect& d = decoupes_.back();
        const int x0 = std::max(d.x0, pixelBorne(std::min(x, x + l) * e_));
        const int x1 = std::min(d.x1, pixelBorne(std::max(x, x + l) * e_));
        const int y0 = std::max(d.y0, pixelBorne(std::min(y, y + h) * e_));
        const int y1 = std::min(d.y1, pixelBorne(std::max(y, y + h) * e_));
        const float a = (float)std::min(1.0, opacite);
        for (int j = y0; j < y1; ++j)
            for (int i = x0; i < x1; ++i)
                melanger((std::size_t)j * (std::size_t)l_ + (std::size_t)i, c, a);
    }

    // Les contours, en pixels de l'image, remplis selon la règle non nulle
    // du SVG, dans la découpe en vigueur.
    void remplir(const std::vector<Contour>& contours, const Couleur& c, double opacite) {
        if (c.aucune || !(opacite > 0) || contours.empty()) return;
        double xmin = HUGE_VAL, xmax = -HUGE_VAL, ymin = HUGE_VAL, ymax = -HUGE_VAL;
        for (const auto& contour : contours)
            for (const Pt& p : contour) {
                if (!std::isfinite(p.x) || !std::isfinite(p.y)) return;
                xmin = std::min(xmin, p.x);
                xmax = std::max(xmax, p.x);
                ymin = std::min(ymin, p.y);
                ymax = std::max(ymax, p.y);
            }
        const Rect& d = decoupes_.back();
        const int x0 = std::max(d.x0, pixelBorne(std::floor(xmin)));
        const int x1 = std::min(d.x1, pixelBorne(std::ceil(xmax)));
        const int y0 = std::max(d.y0, pixelBorne(std::floor(ymin)));
        const int y1 = std::min(d.y1, pixelBorne(std::ceil(ymax)));
        if (x0 >= x1 || y0 >= y1) return;
        const int w = x1 - x0, h = y1 - y0;
        const std::size_t pas = (std::size_t)w + 2;
        aires_.assign(pas * (std::size_t)h, 0.0f);
        for (const auto& contour : contours)
            for (std::size_t k = 0; k < contour.size(); ++k) {
                const Pt& p = contour[k];
                const Pt& q = contour[(k + 1) % contour.size()];
                segment(p.x - x0, p.y - y0, q.x - x0, q.y - y0, w, h);
            }
        const float a = (float)std::min(1.0, opacite);
        for (int j = 0; j < h; ++j) {
            float somme = 0;
            const float* ligne = &aires_[(std::size_t)j * pas];
            const std::size_t debut = (std::size_t)(y0 + j) * (std::size_t)l_ + (std::size_t)x0;
            for (int i = 0; i < w; ++i) {
                somme += ligne[i];
                float couverture = std::min(1.0f, std::fabs(somme)) * a;
                if (couverture > 1.0f / 1024) melanger(debut + (std::size_t)i, c, couverture);
            }
        }
    }

    // Un côté d'un contour, dans la boîte de remplissage [0,W]×[0,H] :
    // coupé en haut et en bas ; à gauche, la partie hors de la boîte est
    // rabattue sur le bord — elle couvre toujours ce qui est à sa droite —,
    // et à droite, de même, elle ne touche plus que la colonne de garde.
    void segment(double xa, double ya, double xb, double yb, int w, int h) {
        if (ya == yb) return;
        double sens = 1;
        if (ya > yb) {
            std::swap(xa, xb);
            std::swap(ya, yb);
            sens = -1;
        }
        if (yb <= 0 || ya >= h) return;
        if (ya < 0) {
            xa += (xb - xa) * (0 - ya) / (yb - ya);
            ya = 0;
        }
        if (yb > h) {
            xb = xa + (xb - xa) * (h - ya) / (yb - ya);
            yb = h;
        }
        double coupes[4] = {0, 1, 1, 1};
        int nc = 1;
        for (double bord : {0.0, (double)w})
            if ((xa - bord) * (xb - bord) < 0) coupes[nc++] = (bord - xa) / (xb - xa);
        coupes[nc++] = 1;
        if (nc == 4 && coupes[1] > coupes[2]) std::swap(coupes[1], coupes[2]);
        for (int k = 0; k + 1 < nc; ++k) {
            double t0 = coupes[k], t1 = coupes[k + 1];
            if (t1 <= t0) continue;
            double x0 = std::min((double)w, std::max(0.0, xa + (xb - xa) * t0));
            double x1 = std::min((double)w, std::max(0.0, xa + (xb - xa) * t1));
            accumuler(x0, ya + (yb - ya) * t0, x1, ya + (yb - ya) * t1, sens, (std::size_t)w + 2);
        }
    }

    // L'aire signée que le côté (X0,Y0)–(X1,Y1), Y0 < Y1, laisse à sa
    // droite dans chaque pixel qu'il traverse : la somme d'une ligne de
    // ces aires, de gauche à droite, est la couverture de chaque pixel.
    void accumuler(double x0, double y0, double x1, double y1, double sens, std::size_t pas) {
        if (!(y1 > y0)) return;
        const double w = (double)pas - 2;
        x0 = std::min(w, std::max(0.0, x0));
        const double dxdy = (x1 - x0) / (y1 - y0);
        double x = x0;
        const int debut = (int)std::floor(y0), fin = (int)std::ceil(y1);
        for (int y = debut; y < fin; ++y) {
            const double dy = std::min((double)y + 1, y1) - std::max((double)y, y0);
            if (dy <= 0) continue;
            // Le côté reste dans [0,W] : l'arrondi (−1e-14 au bord gauche)
            // ou une pente infinie (un côté presque horizontal, de hauteur
            // sous-normale) ne doivent pas faire sortir un indice du
            // tableau.
            const double suivant = std::min((double)w, std::max(0.0, x + dxdy * dy));
            const double d = dy * sens;
            float* ligne = &aires_[(std::size_t)y * pas];
            const double xg = std::min(x, suivant), xd = std::max(x, suivant);
            const double sol = std::floor(xg), plafond = std::ceil(xd);
            const int ig = (int)sol, id = (int)plafond;
            if (id <= ig + 1) {
                const double xm = 0.5 * (x + suivant) - sol;
                ligne[ig] += (float)(d - d * xm);
                ligne[ig + 1] += (float)(d * xm);
            } else {
                const double s = 1 / (xd - xg);
                const double fg = xg - sol;
                const double a0 = 0.5 * s * (1 - fg) * (1 - fg);
                const double fd = xd - plafond + 1;
                const double am = 0.5 * s * fd * fd;
                ligne[ig] += (float)(d * a0);
                if (id == ig + 2) {
                    ligne[ig + 1] += (float)(d * (1 - a0 - am));
                } else {
                    const double a1 = s * (1.5 - fg);
                    ligne[ig + 1] += (float)(d * (a1 - a0));
                    for (int k = ig + 2; k < id - 1; ++k) ligne[k] += (float)(d * s);
                    const double a2 = a1 + (id - ig - 3) * s;
                    ligne[id - 1] += (float)(d * (1 - a2 - am));
                }
                ligne[id] += (float)(d * am);
            }
            x = suivant;
        }
    }

    int l_, h_;
    double e_;
    std::vector<float> pixels_;
    std::vector<float> aires_;
    std::vector<Rect> decoupes_;
};

}  // namespace

ImageRVB tramer(int largeur, int hauteur, double echelle,
                const std::function<void(Toile&)>& dessin) {
    if (!(echelle > 0) || !std::isfinite(echelle)) echelle = 1;
    ToileImage toile(std::max(1, (int)std::lround(largeur * echelle)),
                     std::max(1, (int)std::lround(hauteur * echelle)), echelle);
    dessin(toile);
    return toile.image();
}

ImageRVB tramerFigure(const Figure& figure, double echelle, std::vector<CadreAxe>* cadres) {
    return tramer(figure.largeur, figure.hauteur, echelle, [&](Toile& toile) {
        toile.cadres = cadres;
        dessinerFigure(figure, toile, figure.largeur, figure.hauteur);
    });
}

}  // namespace matlibre
