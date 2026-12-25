// ToileSVG.cpp — la toile qui écrit du SVG (voir Toile.h).
//
// Le rendu SVG est vectoriel, lisible, et ne demande aucune bibliothèque :
// « print » et « saveas » l'écrivent, « matlibre_svg » le rend, les tests
// le lisent.
#include <cmath>
#include <sstream>

#include "matlibre/Erreur.h"
#include "matlibre/Toile.h"
#include "Commun.h"

namespace matlibre {

namespace {

std::string echapperXml(const std::string& s) {
    std::string r;
    for (char c : s) {
        switch (c) {
            case '<': r += "&lt;"; break;
            case '>': r += "&gt;"; break;
            case '&': r += "&amp;"; break;
            case '"': r += "&quot;"; break;
            default: r += c; break;
        }
    }
    return r;
}

// Un nombre de pixels : deux décimales au plus, sans zéros inutiles —
// 70 et non 70.00, 12.5 et non 12.50.
std::string px(double v) {
    if (!std::isfinite(v)) return "0";
    std::string s = formater("%.2f", v);
    std::size_t point = s.find('.');
    if (point != std::string::npos) {
        std::size_t fin = s.find_last_not_of('0');
        s.erase(fin == point ? point : fin + 1);
    }
    if (s == "-0") s = "0";
    return s;
}

std::string motif(const std::string& style) {
    if (style == "--") return " stroke-dasharray=\"8,4\"";
    if (style == ":") return " stroke-dasharray=\"2,3\"";
    if (style == "-.") return " stroke-dasharray=\"8,3,2,3\"";
    return std::string();
}

std::string opaciteTrait(const Trait& t) {
    return t.opacite < 1 ? " stroke-opacity=\"" + px(t.opacite) + "\"" : std::string();
}

std::string traitSVG(const Trait& t) {
    std::string r = " stroke=\"" + t.couleur + "\"";
    if (t.epaisseur != 1) r += " stroke-width=\"" + px(t.epaisseur) + "\"";
    return r + motif(t.motif) + opaciteTrait(t);
}

// Celle qui ne peint rien : le dessin y dit seulement où il pose les axes.
class ToileMuette : public Toile {
public:
    double largeur(const std::vector<Morceau>& texte, double taille, bool gras) const override {
        return largeurMorceaux(texte, taille, gras);
    }
    void ligne(double, double, double, double, const Trait&) override {}
    void polyligne(const std::vector<double>&, const std::vector<double>&,
                   const Trait&) override {}
    void polygone(const std::vector<double>&, const std::vector<double>&, const std::string&,
                  double, const Trait*) override {}
    void rectangle(double, double, double, double, const std::string&, double,
                   const Trait*) override {}
    void cercle(double, double, double, const std::string&, const Trait*) override {}
    void texte(double, double, const std::vector<Morceau>&, const StyleTexte&) override {}
    void decouper(double, double, double, double) override {}
    void finDecoupe() override {}
};

class ToileSVG : public Toile {
public:
    ToileSVG(int largeur, int hauteur) {
        out_ << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << largeur
             << "\" height=\"" << hauteur << "\" viewBox=\"0 0 " << largeur << " " << hauteur
             << "\">\n";
        out_ << "<rect width=\"" << largeur << "\" height=\"" << hauteur
             << "\" fill=\"white\"/>\n";
        // Une règle de feuille de style l'emporte sur un attribut : la
        // couleur et la taille par défaut ne s'appliquent donc qu'aux textes
        // qui n'en portent pas, sans quoi « text(...,'Color','w') » ou
        // « FontSize » resteraient sans effet.
        out_ << "<style>text{font-family:Helvetica,Arial,sans-serif}"
                "text:not([font-size]){font-size:12px}text:not([fill]){fill:#222}"
                ".titre:not([font-size]){font-size:15px}"
                ".axe{stroke:#222;stroke-width:1;fill:none}"
                ".grille{stroke:#ccc;stroke-width:0.5}</style>\n";
    }

    std::string fin() {
        out_ << "</svg>\n";
        return out_.str();
    }

    double largeur(const std::vector<Morceau>& texte, double taille, bool gras) const override {
        return largeurMorceaux(texte, taille, gras);
    }

    void ligne(double x1, double y1, double x2, double y2, const Trait& t) override {
        out_ << "<line";
        if (!t.classe.empty()) out_ << " class=\"" << t.classe << "\"";
        out_ << " x1=\"" << px(x1) << "\" y1=\"" << px(y1) << "\" x2=\"" << px(x2) << "\" y2=\""
             << px(y2) << "\"";
        if (t.classe.empty())
            out_ << " stroke=\"" << t.couleur << "\" stroke-width=\"" << px(t.epaisseur) << "\""
                 << motif(t.motif) << opaciteTrait(t);
        out_ << "/>\n";
    }

    void polyligne(const std::vector<double>& x, const std::vector<double>& y,
                   const Trait& t) override {
        std::string chemin;
        bool coupe = true;
        for (std::size_t k = 0; k < x.size() && k < y.size(); ++k) {
            if (!std::isfinite(x[k]) || !std::isfinite(y[k])) {
                coupe = true;
                continue;
            }
            chemin += (coupe ? "M " : "L ") + px(x[k]) + " " + px(y[k]) + " ";
            coupe = false;
        }
        if (chemin.empty()) return;
        chemin.pop_back();
        out_ << "<path d=\"" << chemin << "\" fill=\"none\" stroke=\"" << t.couleur
             << "\" stroke-width=\"" << px(t.epaisseur) << "\"" << motif(t.motif)
             << opaciteTrait(t) << "/>\n";
    }

    void polygone(const std::vector<double>& x, const std::vector<double>& y,
                  const std::string& fond, double opacite, const Trait* bord) override {
        std::string chemin;
        for (std::size_t k = 0; k < x.size() && k < y.size(); ++k)
            chemin += (k ? " L " : "M ") + px(x[k]) + " " + px(y[k]);
        if (chemin.empty()) return;
        out_ << "<path d=\"" << chemin << " Z\" fill=\"" << fond << "\"";
        // Un morceau d'un dégradé, bordé de sa propre couleur (Facettes.cpp) :
        // ils se comptent par milliers, on les écrit court.
        if (bord && bord->couleur == fond && opacite >= 1 && bord->motif == "-") {
            out_ << " stroke=\"" << fond << "\" stroke-width=\"" << px(bord->epaisseur)
                 << "\"/>\n";
            return;
        }
        if (fond != "none") out_ << " fill-opacity=\"" << px(opacite) << "\"";
        if (bord)
            out_ << " stroke=\"" << bord->couleur << "\" stroke-width=\"" << px(bord->epaisseur)
                 << "\"" << motif(bord->motif) << opaciteTrait(*bord);
        else out_ << " stroke=\"none\"";
        out_ << "/>\n";
    }

    void rectangle(double x, double y, double l, double h, const std::string& fond,
                   double opacite, const Trait* bord) override {
        out_ << "<rect";
        if (bord && !bord->classe.empty()) out_ << " class=\"" << bord->classe << "\"";
        out_ << " x=\"" << px(x) << "\" y=\"" << px(y) << "\" width=\"" << px(l)
             << "\" height=\"" << px(h) << "\"";
        if (!(bord && !bord->classe.empty())) {
            out_ << " fill=\"" << fond << "\"";
            if (opacite < 1) out_ << " fill-opacity=\"" << px(opacite) << "\"";
            if (bord) out_ << traitSVG(*bord);
        }
        out_ << "/>\n";
    }

    void cercle(double cx, double cy, double r, const std::string& fond,
                const Trait* bord) override {
        out_ << "<circle cx=\"" << px(cx) << "\" cy=\"" << px(cy) << "\" r=\"" << px(r)
             << "\" fill=\"" << fond << "\"";
        if (bord) out_ << traitSVG(*bord);
        out_ << "/>\n";
    }

    void texte(double x, double y, const std::vector<Morceau>& morceaux,
               const StyleTexte& s) override {
        out_ << "<text";
        if (!s.classe.empty()) out_ << " class=\"" << s.classe << "\"";
        out_ << " x=\"" << px(x) << "\" y=\"" << px(y) << "\"";
        if (s.ancre == 'c') out_ << " text-anchor=\"middle\"";
        else if (s.ancre == 'r') out_ << " text-anchor=\"end\"";
        if (s.tailleExplicite) out_ << " font-size=\"" << px(s.taille) << "px\"";
        if (s.gras) out_ << " font-weight=\"bold\"";
        if (s.italique) out_ << " font-style=\"italic\"";
        // En ligne : la feuille de style l'emporterait sur un attribut.
        if (!s.police.empty())
            out_ << " style=\"font-family:'" << echapperXml(s.police) << "',sans-serif\"";
        if (s.angle != 0)
            out_ << " transform=\"rotate(" << px(-s.angle) << " " << px(x) << " " << px(y)
                 << ")\"";
        // La couleur en dernier : « fill="#FFFFFF">blanc » se lit d'un coup.
        if (!s.couleur.empty()) out_ << " fill=\"" << s.couleur << "\"";
        out_ << ">";
        for (const auto& m : morceaux) {
            bool simple = m.niveau == 0 && !m.italique && !m.gras && m.echelle == 1.0 &&
                          m.couleur.empty();
            if (simple) {
                out_ << echapperXml(m.texte);
                continue;
            }
            // Un exposant ou un indice se décale de la ligne de base du
            // texte : « super » ou « sub » au premier niveau, une hauteur
            // en pixels au-delà (« x^{a^b} »).
            out_ << "<tspan";
            if (m.niveau == 1) out_ << " baseline-shift=\"super\"";
            else if (m.niveau == -1) out_ << " baseline-shift=\"sub\"";
            else if (m.niveau != 0)
                out_ << " baseline-shift=\""
                     << px((m.niveau > 0 ? 0.33 : 0.2) * s.taille * m.niveau) << "px\"";
            if (!m.couleur.empty()) out_ << " fill=\"" << m.couleur << "\"";
            if (m.echelle != 1.0) out_ << " font-size=\"" << px(s.taille * m.echelle) << "px\"";
            if (m.italique) out_ << " font-style=\"italic\"";
            if (m.gras) out_ << " font-weight=\"bold\"";
            out_ << ">" << echapperXml(m.texte) << "</tspan>";
        }
        out_ << "</text>\n";
    }

    void decouper(double x, double y, double l, double h) override {
        ++decoupes_;
        out_ << "<clipPath id=\"c" << decoupes_ << "\"><rect x=\"" << px(x) << "\" y=\"" << px(y)
             << "\" width=\"" << px(l) << "\" height=\"" << px(h) << "\"/></clipPath>\n";
        out_ << "<g clip-path=\"url(#c" << decoupes_ << ")\">\n";
    }
    void finDecoupe() override { out_ << "</g>\n"; }

    void groupe(const std::string& classe) override {
        out_ << "<g class=\"" << classe << "\">\n";
    }
    void finGroupe() override { out_ << "</g>\n"; }

private:
    std::ostringstream out_;
    int decoupes_ = 0;
};

}  // namespace

double largeurMorceaux(const std::vector<Morceau>& texte, double taille, bool gras) {
    double l = 0;
    for (const auto& m : texte)
        l += largeurHelvetica(m.texte, taille * m.echelle, gras || m.gras);
    return l;
}

std::vector<CadreAxe> cadresFigure(const Figure& figure) {
    std::vector<CadreAxe> cadres;
    ToileMuette toile;
    toile.cadres = &cadres;
    dessinerFigure(figure, toile, figure.largeur, figure.hauteur);
    return cadres;
}

bool cadreDeLAxe(const Figure& figure, const Axes& a, CadreAxe& cadre) {
    auto chercher = [&](const Figure& f) {
        for (const CadreAxe& c : cadresFigure(f))
            if (c.identifiant == a.identifiant) {
                cadre = c;
                return true;
            }
        return false;
    };
    if (chercher(figure)) return true;
    if (!a.conteneur) return false;
    Figure montree = figure;
    auto controle = [&](int id) {
        return std::find_if(montree.controles.begin(), montree.controles.end(),
                            [&](const Controle& c) { return c.identifiant == id; });
    };
    for (auto c = controle(a.conteneur); c != montree.controles.end(); c = controle(c->parent)) {
        c->visible = true;
        const auto mere = controle(c->parent);
        if (mere != montree.controles.end() && mere->genre == GenreControle::AppOnglets)
            mere->selection = c->identifiant;
    }
    return chercher(montree);
}

PlaceAxe placeAxe(const Figure& figure, const Axes& a) {
    const ToileMuette toile;
    const dessin::PlacesMosaiques mosaiques =
        a.mosaique || a.cadre
            ? dessin::placerMosaiques(figure, toile, figure.largeur, figure.hauteur)
            : dessin::PlacesMosaiques();
    if (!a.cadre)
        return dessin::disposerAxe(figure, a, toile, figure.largeur, figure.hauteur, mosaiques)
            .place;
    // Une mosaïque : sa grille, et ce qui en déborde.
    PlaceAxe p;
    double zone[4];
    conteneurAxe(figure, a, figure.largeur, figure.hauteur, zone);
    p.largeur = zone[2];
    p.hauteur = zone[3];
    const auto boite = mosaiques.boites.find(a.identifiant);
    if (boite == mosaiques.boites.end() || !(zone[2] > 0) || !(zone[3] > 0)) return p;
    const dessin::Rectangle& r = boite->second;
    p.boite[0] = (r.gauche - zone[0]) / zone[2];
    p.boite[1] = (zone[1] + zone[3] - r.bas) / zone[3];
    p.boite[2] = (r.droite - r.gauche) / zone[2];
    p.boite[3] = (r.bas - r.haut) / zone[3];
    const std::array<double, 4>& d = mosaiques.debords.at(a.identifiant);
    for (int k = 0; k < 4; ++k) p.textes[k] = d[(std::size_t)k] / zone[k % 2 ? 3 : 2];
    // Le contour d'office, ou celui qu'on a donné ; sinon la boîte et ses
    // textes.
    double demandee[4];
    placeDemandee(a, demandee, p.contour);
    if (a.mosaique || (a.positionManuelle && a.boiteImposee))
        for (int k = 0; k < 2; ++k) {
            p.contour[k] = p.boite[k] - p.textes[k];
            p.contour[k + 2] = p.boite[k + 2] + p.textes[k] + p.textes[k + 2];
        }
    return p;
}

std::string rendreSVG(const Figure& figure) {
    ToileSVG toile(figure.largeur, figure.hauteur);
    dessinerFigure(figure, toile, figure.largeur, figure.hauteur);
    return toile.fin();
}

}  // namespace matlibre
