// VueFigure.cpp — la figure peinte dans la fenêtre.
//
// Le dessin est celui du SVG (dessinerFigure, voir Toile.h) : ici, une
// toile qui peint avec QPainter. La fenêtre montre ainsi exactement ce que
// « print » écrirait — mêmes marges, même légende, même barre de couleurs.
#include "VueFigure.h"

#include <QCursor>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>

#include "matlibre/Toile.h"

using namespace matlibre;

namespace {

// Une couleur de la toile : « #RRGGBB », « #RGB », un nom (« white »),
// « rgb(r,g,b) » ou « none ».
QColor couleurQt(const std::string& texte) {
    if (texte.empty() || texte == "none") return QColor(Qt::transparent);
    if (texte.compare(0, 4, "rgb(") == 0) {
        int r = 0, v = 0, b = 0;
        if (std::sscanf(texte.c_str(), "rgb(%d,%d,%d)", &r, &v, &b) == 3) return QColor(r, v, b);
    }
    QColor c(QString::fromStdString(texte));
    return c.isValid() ? c : QColor(Qt::black);
}

QFont police(double taille, bool gras, bool italique, const std::string& nom = {}) {
    QFont f;
    // Les métriques d'Helvetica sont celles que le SVG suppose : Arial et
    // Liberation Sans les reprennent.
    QStringList familles{QStringLiteral("Helvetica"), QStringLiteral("Arial"),
                         QStringLiteral("Liberation Sans"), QStringLiteral("DejaVu Sans")};
    if (!nom.empty()) familles.prepend(QString::fromStdString(nom));
    f.setFamilies(familles);
    f.setPixelSize(std::max(1, (int)std::lround(taille)));
    f.setBold(gras);
    f.setItalic(italique);
    return f;
}

class ToileQt : public Toile {
public:
    ToileQt(QPainter& peintre, std::vector<CadreAxe>* cadres = nullptr)
        : p_(peintre), cadres_(cadres) {}

    void cadreAxe(const CadreAxe& cadre) override {
        if (cadres_) cadres_->push_back(cadre);
    }

    double largeur(const std::vector<Morceau>& texte, double taille, bool gras) const override {
        double l = 0;
        for (const auto& m : texte) {
            QFontMetricsF metrique(police(taille * m.echelle, gras || m.gras, m.italique));
            l += metrique.horizontalAdvance(QString::fromStdString(m.texte));
        }
        return l;
    }

    void ligne(double x1, double y1, double x2, double y2, const Trait& t) override {
        p_.setPen(crayon(t));
        p_.drawLine(QPointF(x1, y1), QPointF(x2, y2));
    }

    void polyligne(const std::vector<double>& x, const std::vector<double>& y,
                   const Trait& t) override {
        QPainterPath chemin;
        bool coupe = true;
        for (std::size_t k = 0; k < x.size() && k < y.size(); ++k) {
            if (!std::isfinite(x[k]) || !std::isfinite(y[k])) {
                coupe = true;
                continue;
            }
            if (coupe) chemin.moveTo(x[k], y[k]);
            else chemin.lineTo(x[k], y[k]);
            coupe = false;
        }
        p_.setPen(crayon(t));
        p_.setBrush(Qt::NoBrush);
        p_.drawPath(chemin);
    }

    void polygone(const std::vector<double>& x, const std::vector<double>& y,
                  const std::string& fond, double opacite, const Trait* bord) override {
        QPolygonF polygone;
        for (std::size_t k = 0; k < x.size() && k < y.size(); ++k) polygone << QPointF(x[k], y[k]);
        p_.setPen(bord ? crayon(*bord) : QPen(Qt::NoPen));
        p_.setBrush(remplissage(fond, opacite));
        p_.drawPolygon(polygone);
        p_.setBrush(Qt::NoBrush);
    }

    void rectangle(double x, double y, double l, double h, const std::string& fond,
                   double opacite, const Trait* bord) override {
        if (!bord) {
            // Sans lissage : les cases voisines d'une image se touchent,
            // et le lissage de leurs bords fractionnaires laissait des
            // coutures claires.
            bool lisse = p_.testRenderHint(QPainter::Antialiasing);
            p_.setRenderHint(QPainter::Antialiasing, false);
            p_.fillRect(QRectF(x, y, l, h), remplissage(fond, opacite));
            p_.setRenderHint(QPainter::Antialiasing, lisse);
            return;
        }
        p_.setPen(crayon(*bord));
        p_.setBrush(remplissage(fond, opacite));
        p_.drawRect(QRectF(x, y, l, h));
        p_.setBrush(Qt::NoBrush);
    }

    void cercle(double cx, double cy, double r, const std::string& fond,
                const Trait* bord) override {
        p_.setPen(bord ? crayon(*bord) : QPen(Qt::NoPen));
        p_.setBrush(remplissage(fond, 1.0));
        p_.drawEllipse(QPointF(cx, cy), r, r);
        p_.setBrush(Qt::NoBrush);
    }

    void texte(double x, double y, const std::vector<Morceau>& morceaux,
               const StyleTexte& s) override {
        double total = largeur(morceaux, s.taille, s.gras);
        double depart = s.ancre == 'c' ? -total / 2 : s.ancre == 'r' ? -total : 0.0;
        p_.save();
        p_.translate(x, y);
        if (s.angle != 0) p_.rotate(-s.angle);
        const QColor couleurTexte =
            s.couleur.empty() ? QColor(0x22, 0x22, 0x22) : couleurQt(s.couleur);
        double curseur = depart;
        for (const auto& m : morceaux) {
            QFont f = police(s.taille * m.echelle, s.gras || m.gras, s.italique || m.italique,
                             s.police);
            p_.setFont(f);
            p_.setPen(m.couleur.empty() ? couleurTexte : couleurQt(m.couleur));
            // Un exposant monte d'un tiers de la taille, un indice descend
            // d'un cinquième : ce que fait « baseline-shift » en SVG.
            double decalage = m.niveau > 0 ? -0.33 * s.taille * m.niveau
                              : m.niveau < 0 ? 0.2 * s.taille * -m.niveau : 0.0;
            QString texte = QString::fromStdString(m.texte);
            p_.drawText(QPointF(curseur, decalage), texte);
            curseur += QFontMetricsF(f).horizontalAdvance(texte);
        }
        p_.restore();
    }

    void decouper(double x, double y, double l, double h) override {
        p_.save();
        p_.setClipRect(QRectF(x, y, l, h), Qt::IntersectClip);
    }
    void finDecoupe() override { p_.restore(); }

private:
    QPen crayon(const Trait& t) const {
        if (t.couleur == "none" || t.motif == "none") return QPen(Qt::NoPen);
        // Un trait plus fin qu'un pixel en prend un à l'écran, comme dans
        // MATLAB : un bord de 0,5 peint en demi-teinte devenait gris pâle.
        double l = std::max(t.epaisseur, 1.0);
        QColor c = couleurQt(t.couleur);
        c.setAlphaF(std::min(std::max(t.opacite, 0.0), 1.0));
        QPen crayon(c, l);
        // Les motifs du SVG, en largeurs de trait comme Qt les compte.
        if (t.motif == "--") crayon.setDashPattern({8 / l, 4 / l});
        else if (t.motif == ":") crayon.setDashPattern({2 / l, 3 / l});
        else if (t.motif == "-.") crayon.setDashPattern({8 / l, 3 / l, 2 / l, 3 / l});
        return crayon;
    }
    static QBrush remplissage(const std::string& fond, double opacite) {
        if (fond == "none" || fond.empty()) return QBrush(Qt::NoBrush);
        QColor c = couleurQt(fond);
        c.setAlphaF(std::min(std::max(opacite, 0.0), 1.0));
        return QBrush(c);
    }

    QPainter& p_;
    std::vector<CadreAxe>* cadres_;
};

// Une dimension d'un axe, dans l'espace où elle est linéaire (le
// logarithme pour un axe logarithmique) : ses bornes et les pixels où elles
// tombent. Le zoom et le déplacement s'y calculent ; on revient aux
// valeurs à la fin.
struct Dimension {
    double bas = 0, haut = 1;      // bornes, dans l'espace linéaire
    double pixelBas = 0, pixelHaut = 1;
    bool log = false;

    Dimension(double vmin, double vmax, double p0, double p1, bool logarithmique)
        : bas(logarithmique ? std::log10(std::max(vmin, 1e-300)) : vmin),
          haut(logarithmique ? std::log10(std::max(vmax, 1e-300)) : vmax),
          pixelBas(p0), pixelHaut(p1), log(logarithmique) {}

    double valeurSous(double pixel) const {
        if (pixelHaut == pixelBas) return bas;
        return bas + (pixel - pixelBas) / (pixelHaut - pixelBas) * (haut - bas);
    }
    double ecartPour(double pixels) const {
        if (pixelHaut == pixelBas) return 0;
        return pixels / (pixelHaut - pixelBas) * (haut - bas);
    }
    double valeur(double v) const { return log ? std::pow(10.0, v) : v; }
};

Dimension dimensionX(const CadreAxe& c) {
    return Dimension(c.xmin, c.xmax, c.xInverse ? c.droite : c.gauche,
                     c.xInverse ? c.gauche : c.droite, c.logX);
}
Dimension dimensionY(const CadreAxe& c) {
    return Dimension(c.ymin, c.ymax, c.yInverse ? c.haut : c.bas,
                     c.yInverse ? c.bas : c.haut, c.logY);
}
Dimension dimensionYDroite(const CadreAxe& c) {
    return Dimension(c.yminDroite, c.ymaxDroite, c.yInverse ? c.haut : c.bas,
                     c.yInverse ? c.bas : c.haut, c.logYDroite);
}

// De nouvelles bornes (dans l'espace linéaire) rangées dans le réglage,
// si elles sont utilisables.
bool bornes(const Dimension& d, double bas, double haut, double& vmin, double& vmax) {
    if (!(haut > bas) || !std::isfinite(bas) || !std::isfinite(haut)) return false;
    vmin = d.valeur(bas);
    vmax = d.valeur(haut);
    return vmax > vmin && std::isfinite(vmin) && std::isfinite(vmax);
}

}  // namespace

VueFigure::VueFigure(QWidget* parent) : QWidget(parent) {
    setAutoFillBackground(true);
    QPalette p = palette();
    p.setColor(QPalette::Window, Qt::white);
    setPalette(p);
    setMinimumSize(240, 180);
    setMouseTracking(false);
    // Les touches de « ginput » arrivent à la vue qui a le regard.
    setFocusPolicy(Qt::ClickFocus);
}

void VueFigure::definirFigure(const FigureCopiee& figure) {
    const bool avant = saisie();
    figure_ = figure;
    aFigure_ = true;
    if (saisie() != avant) {
        mettreCurseur();
        // ginput attend : la fenêtre prend le regard, pour les touches.
        if (saisie()) {
            activateWindow();
            setFocus(Qt::OtherFocusReason);
        }
    }
    // Un axe qui n'existe plus n'a plus de vue à restaurer.
    for (auto it = origines_.begin(); it != origines_.end();) {
        bool present = false;
        for (const auto& a : figure_.figure.axes)
            if (a && a->identifiant == it.key()) present = true;
        it = present ? ++it : origines_.erase(it);
    }
    update();
}

void VueFigure::paintEvent(QPaintEvent*) {
    QPainter peintre(this);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    peintre.fillRect(rect(), Qt::white);
    cadres_.clear();
    // Une figure sans axe — « figure » seul, après clf, ou qui ne porte que
    // des contrôles — montre son fond, rien d'autre, comme dans MATLAB.
    if (aFigure_ && figure_.figure.axes.empty()) {
        if (!figure_.figure.couleur.empty())
            peintre.fillRect(rect(), couleurQt(figure_.figure.couleur));
        return;
    }
    if (!aFigure_) {
        peintre.setPen(QColor("#909090"));
        peintre.drawText(rect(), Qt::AlignCenter, QStringLiteral("figure vide"));
        return;
    }
    // La figure se dessine à la taille de la fenêtre : elle suit quand on
    // la redimensionne.
    ToileQt toile(peintre, &cadres_);
    dessinerFigure(figure_.figure, toile, width(), height());
    // Le rectangle de la loupe, pendant qu'on le tire.
    if (geste_ == Geste::Rectangle && aBouge_) {
        QPen trait(QColor("#404040"), 1, Qt::DashLine);
        peintre.setPen(trait);
        peintre.setBrush(QColor(0, 114, 189, 30));
        peintre.drawRect(QRectF(pointDepart_, pointCourant_).normalized());
    }
}

void VueFigure::choisirOutil(Outil outil) {
    outil_ = outil;
    mettreCurseur();
}

void VueFigure::mettreCurseur() {
    if (saisie()) {
        setCursor(Qt::CrossCursor);
        return;
    }
    switch (outil_) {
        case Outil::Curseur: setCursor(Qt::CrossCursor); break;
        case Outil::ZoomAvant:
        case Outil::ZoomArriere: setCursor(Qt::CrossCursor); break;
        case Outil::Deplacer: setCursor(Qt::OpenHandCursor); break;
        case Outil::Tourner: setCursor(Qt::SizeAllCursor); break;
        default: unsetCursor(); break;
    }
}

int VueFigure::axeSous(const QPointF& point) const {
    // Le dernier posé l'emporte : c'est celui qu'on voit par-dessus.
    for (int k = (int)cadres_.size() - 1; k >= 0; --k) {
        const CadreAxe& c = cadres_[k];
        if (point.x() >= c.gauche && point.x() <= c.droite && point.y() >= c.haut &&
            point.y() <= c.bas)
            return k;
    }
    return -1;
}

void VueFigure::retenirOrigine(int identifiant) {
    if (origines_.contains(identifiant)) return;
    for (const auto& a : figure_.figure.axes) {
        if (!a || a->identifiant != identifiant) continue;
        ReglageVue o;
        o.axe = identifiant;
        o.poserX = o.poserY = o.poserVue = true;
        o.manuelX = a->limitesManuellesX;
        o.xmin = a->xmin;
        o.xmax = a->xmax;
        o.manuelY = a->limitesManuellesY;
        o.ymin = a->ymin;
        o.ymax = a->ymax;
        o.poserYDroite = a->deuxOrdonnees;
        o.manuelYDroite = a->limitesManuellesYDroite;
        o.yminDroite = a->yminDroite;
        o.ymaxDroite = a->ymaxDroite;
        o.azimut = a->azimut;
        o.elevation = a->elevation;
        origines_.insert(identifiant, o);
    }
}

void VueFigure::appliquer(const ReglageVue& entree, bool envoyer) {
    ReglageVue r = entree;
    r.figure = figure_.numero;
    retenirOrigine(r.axe);
    for (auto& a : figure_.figure.axes) {
        if (!a || a->identifiant != r.axe) continue;
        // La copie peinte partage ses axes avec le signal qui l'a
        // apportée : on écrit dans une copie à soi.
        auto copie = std::make_shared<Axes>(*a);
        if (r.poserX) {
            copie->limitesManuellesX = r.manuelX;
            if (r.manuelX) {
                copie->xmin = r.xmin;
                copie->xmax = r.xmax;
            }
        }
        if (r.poserY) {
            copie->limitesManuellesY = r.manuelY;
            if (r.manuelY) {
                copie->ymin = r.ymin;
                copie->ymax = r.ymax;
            }
        }
        if (r.poserYDroite) {
            copie->limitesManuellesYDroite = r.manuelYDroite;
            if (r.manuelYDroite) {
                copie->yminDroite = r.yminDroite;
                copie->ymaxDroite = r.ymaxDroite;
            }
        }
        if (r.poserVue) {
            copie->azimut = r.azimut;
            copie->elevation = r.elevation;
        }
        a = copie;
    }
    update();
    if (envoyer) emit vueReglee(r);
}

ReglageVue VueFigure::zoomAutour(const CadreAxe& c, const QPointF& point,
                                 double facteur) const {
    ReglageVue r;
    r.axe = c.identifiant;
    const Dimension x = dimensionX(c), y = dimensionY(c);
    const double cx = x.valeurSous(point.x()), cy = y.valeurSous(point.y());
    r.poserX = bornes(x, cx + (x.bas - cx) * facteur, cx + (x.haut - cx) * facteur, r.xmin,
                      r.xmax);
    r.poserY = bornes(y, cy + (y.bas - cy) * facteur, cy + (y.haut - cy) * facteur, r.ymin,
                      r.ymax);
    if (c.deuxOrdonnees) {
        const Dimension d = dimensionYDroite(c);
        const double cd = d.valeurSous(point.y());
        r.poserYDroite = bornes(d, cd + (d.bas - cd) * facteur, cd + (d.haut - cd) * facteur,
                                r.yminDroite, r.ymaxDroite);
    }
    return r;
}

ReglageVue VueFigure::deplacement(const CadreAxe& c, const QPointF& ecart) const {
    ReglageVue r;
    r.axe = c.identifiant;
    const Dimension x = dimensionX(c), y = dimensionY(c);
    const double dx = x.ecartPour(ecart.x()), dy = y.ecartPour(ecart.y());
    r.poserX = bornes(x, x.bas - dx, x.haut - dx, r.xmin, r.xmax);
    r.poserY = bornes(y, y.bas - dy, y.haut - dy, r.ymin, r.ymax);
    if (c.deuxOrdonnees) {
        const Dimension d = dimensionYDroite(c);
        const double dd = d.ecartPour(ecart.y());
        r.poserYDroite = bornes(d, d.bas - dd, d.haut - dd, r.yminDroite, r.ymaxDroite);
    }
    return r;
}

ReglageVue VueFigure::rectangle(const CadreAxe& c, const QPointF& a, const QPointF& b) const {
    ReglageVue r;
    r.axe = c.identifiant;
    // Le rectangle est ramené dans la boîte de l'axe ; un rectangle aplati
    // ne zoome que dans le sens où il s'étend, comme dans MATLAB.
    auto dans = [&](const QPointF& p) {
        return QPointF(std::min(std::max(p.x(), c.gauche), c.droite),
                       std::min(std::max(p.y(), c.haut), c.bas));
    };
    const QPointF p = dans(a), q = dans(b);
    const Dimension x = dimensionX(c), y = dimensionY(c);
    if (std::fabs(q.x() - p.x()) >= 3) {
        const double u = x.valeurSous(p.x()), v = x.valeurSous(q.x());
        r.poserX = bornes(x, std::min(u, v), std::max(u, v), r.xmin, r.xmax);
    }
    if (std::fabs(q.y() - p.y()) >= 3) {
        const double u = y.valeurSous(p.y()), v = y.valeurSous(q.y());
        r.poserY = bornes(y, std::min(u, v), std::max(u, v), r.ymin, r.ymax);
        if (c.deuxOrdonnees) {
            const Dimension d = dimensionYDroite(c);
            const double s = d.valeurSous(p.y()), t = d.valeurSous(q.y());
            r.poserYDroite =
                bornes(d, std::min(s, t), std::max(s, t), r.yminDroite, r.ymaxDroite);
        }
    }
    return r;
}

void VueFigure::saisir(const QPointF& point, int bouton) {
    if (cadres_.empty()) return;
    // L'axe cliqué ; hors des axes, l'axe courant, et le point prolongé
    // hors de ses bornes (« relative to the origin », page ginput).
    int k = axeSous(point);
    const bool dedans = k >= 0;
    if (!dedans) {
        k = 0;
        const auto& axes = figure_.figure.axes;
        const int courant = figure_.figure.axeCourant;
        if (courant >= 0 && courant < (int)axes.size() && axes[(std::size_t)courant])
            for (std::size_t j = 0; j < cadres_.size(); ++j)
                if (cadres_[j].identifiant == axes[(std::size_t)courant]->identifiant)
                    k = (int)j;
    }
    double p[3];
    matlibre::pointDuPixel(cadres_[(std::size_t)k], point.x(), point.y(), p);
    PointSaisi s;
    s.figure = figure_.numero;
    s.axe = dedans ? cadres_[(std::size_t)k].identifiant : 0;
    s.x = p[0];
    s.y = p[1];
    s.bouton = bouton;
    emit pointSaisi(s);
}

void VueFigure::tenterBulle(const QPointF& point, bool ajouter) {
    const int k = axeSous(point);
    if (k < 0) return;
    const matlibre::CadreAxe& c = cadres_[(std::size_t)k];
    for (const auto& a : figure_.figure.axes) {
        if (!a || a->identifiant != c.identifiant) continue;
        DemandeBulle d;
        if (!matlibre::pointVise(*a, c, point.x(), point.y(), d.serie, d.indice)) return;
        d.figure = figure_.numero;
        d.axe = c.identifiant;
        matlibre::pointDuPixel(c, point.x(), point.y(), d.point);
        d.ajouter = ajouter;
        emit bulleDemandee(d);
        return;
    }
}

void VueFigure::objetSous(const QPointF& point, int& axe, int& serie) const {
    axe = serie = 0;
    const int k = axeSous(point);
    if (k < 0) return;
    const matlibre::CadreAxe& c = cadres_[(std::size_t)k];
    axe = c.identifiant;
    std::size_t indice = 0;
    for (const auto& a : figure_.figure.axes)
        if (a && a->identifiant == axe &&
            !matlibre::pointVise(*a, c, point.x(), point.y(), serie, indice))
            serie = 0;
}

void VueFigure::keyPressEvent(QKeyEvent* evenement) {
    if (!saisie()) {
        QWidget::keyPressEvent(evenement);
        return;
    }
    // Entrée termine ; une autre touche donne un point, là où est le
    // pointeur, avec son numéro Unicode pour bouton.
    if (evenement->key() == Qt::Key_Return || evenement->key() == Qt::Key_Enter) {
        PointSaisi fin;
        fin.figure = figure_.numero;
        fin.fin = true;
        emit pointSaisi(fin);
        return;
    }
    // Retour arrière et Suppr retirent le dernier point au lieu d'en
    // donner un : la page ginput n'en dit rien, et un code 8 ou 127 compté
    // comme un point ne servirait à personne.
    if (evenement->key() == Qt::Key_Backspace || evenement->key() == Qt::Key_Delete) {
        PointSaisi retrait;
        retrait.figure = figure_.numero;
        retrait.retrait = true;
        emit pointSaisi(retrait);
        return;
    }
    const QList<uint> code = evenement->text().toUcs4();
    if (code.isEmpty() || code[0] < 32 || code[0] == 127) {
        QWidget::keyPressEvent(evenement);
        return;
    }
    saisir(mapFromGlobal(QCursor::pos()), (int)code[0]);
}

void VueFigure::mousePressEvent(QMouseEvent* evenement) {
    geste_ = Geste::Aucun;
    if (saisie()) {
        const Qt::MouseButton b = evenement->button();
        saisir(evenement->position(), b == Qt::MiddleButton ? 2 : b == Qt::RightButton ? 3 : 1);
        return;
    }
    if (evenement->button() != Qt::LeftButton) return;
    const int k = axeSous(evenement->position());
    if (k < 0) return;
    depart_ = cadres_[k];
    pointDepart_ = pointCourant_ = evenement->position();
    aBouge_ = false;
    const bool espace = depart_.espace;
    switch (outil_) {
        case Outil::Aucun: geste_ = espace ? Geste::Tourner : Geste::Deplacer; break;
        case Outil::ZoomAvant: geste_ = espace ? Geste::Aucun : Geste::Rectangle; break;
        case Outil::ZoomArriere: geste_ = espace ? Geste::Aucun : Geste::Clic; break;
        case Outil::Deplacer: geste_ = espace ? Geste::Aucun : Geste::Deplacer; break;
        case Outil::Tourner: geste_ = Geste::Tourner; break;
        case Outil::Curseur: geste_ = Geste::Bulle; break;
    }
    if (geste_ == Geste::Deplacer) setCursor(Qt::ClosedHandCursor);
}

void VueFigure::mouseMoveEvent(QMouseEvent* evenement) {
    if (geste_ == Geste::Aucun) return;
    pointCourant_ = evenement->position();
    const QPointF ecart = pointCourant_ - pointDepart_;
    if (std::fabs(ecart.x()) + std::fabs(ecart.y()) >= 3) aBouge_ = true;
    if (!aBouge_) return;
    if (geste_ == Geste::Deplacer) {
        enCours_ = deplacement(depart_, ecart);
        appliquer(enCours_, false);
    } else if (geste_ == Geste::Tourner) {
        // L'objet suit la main : tirer à droite fait venir la face de
        // devant vers la droite, tirer vers le bas montre le dessus.
        ReglageVue r;
        r.axe = depart_.identifiant;
        r.poserVue = true;
        double azimut = std::fmod(depart_.azimut - 0.5 * ecart.x(), 360.0);
        if (azimut > 180) azimut -= 360;
        if (azimut < -180) azimut += 360;
        r.azimut = std::round(azimut * 10) / 10;
        r.elevation = std::round(std::min(90.0, std::max(-90.0, depart_.elevation +
                                                                     0.5 * ecart.y())) * 10) /
                      10;
        enCours_ = r;
        appliquer(r, false);
        emit message(QStringLiteral("Az : %1   El : %2")
                         .arg(r.azimut, 0, 'f', 1)
                         .arg(r.elevation, 0, 'f', 1));
    } else {
        update();
    }
}

void VueFigure::mouseReleaseEvent(QMouseEvent* evenement) {
    const Geste geste = geste_;
    geste_ = Geste::Aucun;
    mettreCurseur();
    if (evenement->button() != Qt::LeftButton) return;
    const QPointF point = evenement->position();
    switch (geste) {
        case Geste::Deplacer:
        case Geste::Tourner:
            // Sans outil choisi, un clic sans glisser sur une courbe y pose
            // une bulle persistante, qui s'ajoute aux autres : « clicking to
            // display data tips » est une interaction par défaut des axes,
            // et la page « Interactively Explore Plotted Data » montre trois
            // bulles posées ainsi. La main et la rotation ne posent rien.
            if (aBouge_) appliquer(enCours_, true);
            else if (outil_ == Outil::Aucun) tenterBulle(pointDepart_, true);
            break;
        case Geste::Bulle:
            // Avec Maj, la bulle s'ajoute ; sinon elle remplace les autres
            // (page datacursormode).
            if (!aBouge_)
                tenterBulle(pointDepart_, evenement->modifiers() & Qt::ShiftModifier);
            break;
        case Geste::Rectangle: {
            const QPointF ecart = point - pointDepart_;
            if (aBouge_ && (std::fabs(ecart.x()) >= 3 || std::fabs(ecart.y()) >= 3)) {
                const ReglageVue r = rectangle(depart_, pointDepart_, point);
                if (r.poserX || r.poserY) appliquer(r, true);
            } else {
                appliquer(zoomAutour(depart_, pointDepart_, 0.5), true);
            }
            update();
            break;
        }
        case Geste::Clic:
            appliquer(zoomAutour(depart_, pointDepart_, 2.0), true);
            break;
        default: break;
    }
}

void VueFigure::mouseDoubleClickEvent(QMouseEvent* evenement) {
    // Pendant ginput, un double-clic donne deux valeurs : le bouton, puis
    // 1 (page ginput).
    if (saisie()) {
        saisir(evenement->position(), 1);
        return;
    }
    // Le double-clic rend à l'axe la vue de départ, comme dans MATLAB ;
    // avec la loupe, il compte comme deux clics, ce qu'il est.
    if (outil_ != Outil::Aucun) {
        mousePressEvent(evenement);
        return;
    }
    const int k = axeSous(evenement->position());
    if (k < 0) return;
    const int identifiant = cadres_[k].identifiant;
    if (!origines_.contains(identifiant)) return;
    appliquer(origines_.take(identifiant), true);
    origines_.remove(identifiant);   // appliquer l'aurait retenue de nouveau
}

void VueFigure::wheelEvent(QWheelEvent* evenement) {
    const int k = axeSous(evenement->position());
    if (k < 0 || cadres_[k].espace) {
        evenement->ignore();
        return;
    }
    // Un cran de molette, vers soi, rapproche de 15 % autour du pointeur.
    const double crans = evenement->angleDelta().y() / 120.0;
    if (crans == 0) return;
    const ReglageVue r = zoomAutour(cadres_[k], evenement->position(), std::pow(0.85, crans));
    appliquer(r, true);
    // Le cran suivant peut arriver avant que la fenêtre ait repeint : il
    // part des bornes qu'on vient de poser, non de celles du dernier dessin.
    CadreAxe& c = cadres_[k];
    if (r.poserX) {
        c.xmin = r.xmin;
        c.xmax = r.xmax;
    }
    if (r.poserY) {
        c.ymin = r.ymin;
        c.ymax = r.ymax;
    }
    if (r.poserYDroite) {
        c.yminDroite = r.yminDroite;
        c.ymaxDroite = r.ymaxDroite;
    }
    evenement->accept();
}

void VueFigure::restaurerVue() {
    const QList<ReglageVue> origines = origines_.values();
    origines_.clear();
    for (const ReglageVue& o : origines) appliquer(o, true);
    // appliquer a retenu chaque état comme origine : il n'y en a plus.
    origines_.clear();
}
