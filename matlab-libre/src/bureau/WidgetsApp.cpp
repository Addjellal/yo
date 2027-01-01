// WidgetsApp.cpp — les widgets propres aux fenêtres d'application.
#include "WidgetsApp.h"

#include "ImagesApp.h"
#include "PinceauStyle.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollBar>
#include <QStyle>
#include <QSignalBlocker>
#include <QStyleOptionViewItem>
#include <QTabBar>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>

#include "matlibre/Controles.h"

using namespace matlibre;

namespace {

const double PI = 3.14159265358979323846;
const QColor BLEU(0, 114, 189), GRIS(120, 120, 120), CLAIR(200, 200, 200);

QString texteRang(const std::vector<std::string>& textes, std::size_t k) {
    return k < textes.size() ? QString::fromStdString(textes[k]) : QString();
}

double fraction(const Controle& c, double v) {
    const double etendue = c.maximum - c.minimum;
    if (!(etendue > 0)) return 0;
    return std::min(1.0, std::max(0.0, (v - c.minimum) / etendue));
}

// La valeur accrochée au pas de Step, compté depuis le minimum.
double accrocher(const Controle& c, double v) {
    if (c.app.pas > 0)
        v = c.minimum + std::floor((v - c.minimum) / c.app.pas + 0.5) * c.app.pas;
    return std::min(std::max(v, c.minimum), c.maximum);
}

QColor encre(const QWidget* w, const Controle& c) {
    return w->isEnabled() ? couleurApp(c.couleurTexte, Qt::black) : QColor(150, 150, 150);
}

}  // namespace

QFont policeApp(const Controle& c) {
    QFont f;
    f.setFamilies({QStringLiteral("Helvetica"), QStringLiteral("Arial"),
                   QStringLiteral("Liberation Sans"), QStringLiteral("DejaVu Sans")});
    f.setPixelSize(std::max(1, (int)std::lround(c.taillePolice)));
    f.setBold(c.graisse == "bold");
    return f;
}

QColor couleurApp(const std::string& hex, const QColor& defaut) {
    if (hex.empty() || hex == "none") return defaut;
    const QColor c(QString::fromStdString(hex));
    return c.isValid() ? c : defaut;
}

// --- le curseur ------------------------------------------------------------

void CurseurApp::surChangement() {
    if (tenu()) return;
    pouces_ = c_.valeur.empty() ? std::vector<double>{c_.minimum} : c_.valeur;
    std::sort(pouces_.begin(), pouces_.end());
    dernier_ = std::min(dernier_, (int)pouces_.size() - 1);
}

QPointF CurseurApp::point(double v) const {
    const double t = fraction(c_, v);
    if (vertical()) {
        const double haut = MARGE, bas = height() - MARGE;
        return {(double)MARGE, bas - t * (bas - haut)};
    }
    return {MARGE + t * (width() - 2.0 * MARGE), (double)MARGE};
}

double CurseurApp::valeurSous(const QPointF& p) const {
    const double longueur = (vertical() ? height() : width()) - 2.0 * MARGE;
    if (longueur <= 0) return c_.minimum;
    const double t = vertical() ? (height() - MARGE - p.y()) / longueur
                                : (p.x() - MARGE) / longueur;
    return accrocher(c_, c_.minimum + std::min(1.0, std::max(0.0, t)) *
                                          (c_.maximum - c_.minimum));
}

void CurseurApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(policeApp(c_));
    const QPointF debut = point(c_.minimum), fin = point(c_.maximum);
    p.setPen(QPen(CLAIR, 3, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(debut, fin);
    p.setPen(QPen(isEnabled() ? BLEU : GRIS, 3, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(pouces_.size() > 1 ? point(pouces_[0]) : debut, point(pouces_.back()));
    const QColor noir = encre(this, c_);
    auto trait = [&](double v, double longueur) {
        const QPointF q = point(v);
        p.setPen(QPen(noir, 1));
        if (vertical()) p.drawLine(QPointF(q.x() + 9, q.y()), QPointF(q.x() + 9 + longueur, q.y()));
        else p.drawLine(QPointF(q.x(), q.y() + 9), QPointF(q.x(), q.y() + 9 + longueur));
    };
    for (double v : c_.app.petitesGraduations)
        if (v >= c_.minimum && v <= c_.maximum) trait(v, 3);
    for (std::size_t k = 0; k < c_.app.graduations.size(); ++k) {
        const double v = c_.app.graduations[k];
        if (v < c_.minimum || v > c_.maximum) continue;
        trait(v, 6);
        const QPointF q = point(v);
        const QString t = texteRang(c_.app.etiquettesGraduations, k);
        if (vertical())
            p.drawText(QRectF(q.x() + 18, q.y() - 10, 80, 20), Qt::AlignLeft | Qt::AlignVCenter,
                       t);
        else
            p.drawText(QRectF(q.x() - 40, q.y() + 16, 80, 18), Qt::AlignHCenter | Qt::AlignTop,
                       t);
    }
    p.setPen(QPen(hasFocus() ? BLEU : GRIS, 1));
    p.setBrush(isEnabled() ? Qt::white : CLAIR);
    for (double v : pouces_) p.drawEllipse(point(v), 7, 7);
}

bool CurseurApp::mener(int k, double v) {
    if (k > 0) v = std::max(v, pouces_[(std::size_t)k - 1]);
    if (k + 1 < (int)pouces_.size()) v = std::min(v, pouces_[(std::size_t)k + 1]);
    if (pouces_[(std::size_t)k] == v) return false;
    pouces_[(std::size_t)k] = v;
    update();
    return true;
}

void CurseurApp::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    const double v = valeurSous(e->position());
    // Le pouce le plus proche ; quand ils se touchent, celui qui peut y aller.
    int k = 0;
    for (int j = 1; j < (int)pouces_.size(); ++j) {
        const double a = std::fabs(v - pouces_[(std::size_t)k]),
                     b = std::fabs(v - pouces_[(std::size_t)j]);
        if (b < a || (b == a && v > pouces_[(std::size_t)j])) k = j;
    }
    tenu_ = dernier_ = k;
    if (mener(k, v)) emit change(pouces_, true);
    // Sur deux pouces confondus, c'est le mouvement qui dira lequel part.
    hesite_ = pouces_.size() > 1 && pouces_[0] == pouces_[1] && v == pouces_[0];
}

bool CurseurApp::tirer(double v) {
    if (hesite_ && v != pouces_[0]) {
        tenu_ = dernier_ = v > pouces_[0] ? 1 : 0;
        hesite_ = false;
    }
    return mener(tenu_, v);
}

void CurseurApp::mouseMoveEvent(QMouseEvent* e) {
    if (tenu() && tirer(valeurSous(e->position()))) emit change(pouces_, true);
}

void CurseurApp::mouseReleaseEvent(QMouseEvent* e) {
    if (!tenu() || e->button() != Qt::LeftButton) return;
    tirer(valeurSous(e->position()));
    tenu_ = -1;
    hesite_ = false;
    emit change(pouces_, false);
}

void CurseurApp::keyPressEvent(QKeyEvent* e) {
    int sens = 0;
    if (e->key() == Qt::Key_Right || e->key() == Qt::Key_Up) sens = 1;
    if (e->key() == Qt::Key_Left || e->key() == Qt::Key_Down) sens = -1;
    if (!sens) {
        QWidget::keyPressEvent(e);
        return;
    }
    // Un pas de Step ; un centième de l'étendue quand il est automatique,
    // sinon une flèche ne se verrait pas.
    if (pouces_.size() > 1 && pouces_[0] == pouces_[1]) dernier_ = sens > 0 ? 1 : 0;
    const double pas = c_.app.pasManuel ? c_.app.pas : (c_.maximum - c_.minimum) / 100;
    if (mener(dernier_, accrocher(c_, pouces_[(std::size_t)dernier_] + sens * pas)))
        emit change(pouces_, false);
}

// --- le bouton rotatif -------------------------------------------------------

namespace {

const double DEPART = 225, ARRIVEE = -45;   // le bas à gauche, le bas à droite

}  // namespace

std::size_t MoletteApp::nombre() const {
    return c_.app.presents < 0 ? c_.chaine.size()
                               : std::min(c_.chaine.size(), (std::size_t)c_.app.presents);
}

QMargins MoletteApp::debord(const Controle& c) {
    const QFontMetrics m(policeApp(c));
    int large = 0;
    for (const auto& t : c.genre == GenreControle::AppSelecteur ? c.chaine
                                                                : c.app.etiquettesGraduations)
        large = std::max(large, m.horizontalAdvance(QString::fromStdString(t)));
    return QMargins(large + 14, m.height() + 10, large + 14, m.height() + 10);
}

QRectF MoletteApp::corps() const {
    const QRectF zone = QRectF(rect()).marginsRemoved(QMarginsF(debord(c_)));
    const double d = std::max(10.0, std::min(zone.width(), zone.height()));
    return QRectF(zone.center().x() - d / 2, zone.center().y() - d / 2, d, d);
}

double MoletteApp::angle(double v) const {
    const double t = positions() ? (nombre() < 2 ? 0 : (v - 1) / ((double)nombre() - 1))
                                 : fraction(c_, v);
    return DEPART + t * (ARRIVEE - DEPART);
}

QPointF MoletteApp::point(double v) const {
    const double a = angle(v) * PI / 180, r = corps().width() / 2 - 6;
    return corps().center() + QPointF(r * std::cos(a), -r * std::sin(a));
}

double MoletteApp::angleSous(const QPointF& p) const {
    const QPointF d = p - corps().center();
    const double a = std::atan2(-d.y(), d.x()) * 180 / PI;
    return a < -90 ? a + 360 : a;
}

double MoletteApp::valeurSous(const QPointF& p) const {
    // Le secteur vide, en bas, se partage entre les deux bouts.
    const double a = angleSous(p);
    const double t = std::min(1.0, std::max(0.0, (DEPART - a) / (DEPART - ARRIVEE)));
    if (positions()) return 1 + std::floor(t * ((double)nombre() - 1) + 0.5);
    return accrocher(c_, c_.minimum + t * (c_.maximum - c_.minimum));
}

void MoletteApp::surChangement() {
    if (!tenu_) valeur_ = c_.valeur.empty() ? c_.minimum : c_.valeur[0];
}

void MoletteApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(policeApp(c_));
    const QFontMetricsF m(p.font());
    const QRectF rond = corps();
    const double rayon = rond.width() / 2;
    const QColor noir = encre(this, c_);
    auto sur = [&](double v, double r) {
        const double a = angle(v) * PI / 180;
        return rond.center() + QPointF(r * std::cos(a), -r * std::sin(a));
    };
    auto trait = [&](double v, double longueur) {
        p.setPen(QPen(noir, 1));
        p.drawLine(sur(v, rayon + 3), sur(v, rayon + 3 + longueur));
    };
    // Le texte s'appuie sur le bout de son trait, du côté où il s'éloigne.
    auto ecrire = [&](double v, const QString& t) {
        const double a = angle(v) * PI / 180, l = m.horizontalAdvance(t), h = m.height();
        const QPointF q = sur(v, rayon + 11);
        const QPointF centre(q.x() + std::cos(a) * l / 2, q.y() - std::sin(a) * h / 3);
        p.drawText(QRectF(centre.x() - l / 2 - 1, centre.y() - h / 2, l + 2, h),
                   Qt::AlignCenter, t);
    };
    if (positions()) {
        for (std::size_t k = 0; k < nombre(); ++k) {
            trait((double)k + 1, 6);
            ecrire((double)k + 1, texteRang(c_.chaine, k));
        }
    } else {
        auto dedans = [&](double v) { return v >= c_.minimum && v <= c_.maximum; };
        for (double v : c_.app.petitesGraduations)
            if (dedans(v)) trait(v, 3);
        for (std::size_t k = 0; k < c_.app.graduations.size(); ++k) {
            if (!dedans(c_.app.graduations[k])) continue;
            trait(c_.app.graduations[k], 6);
            ecrire(c_.app.graduations[k], texteRang(c_.app.etiquettesGraduations, k));
        }
    }
    p.setPen(QPen(hasFocus() ? BLEU : GRIS, 1));
    QRadialGradient fond(rond.center() - QPointF(rayon / 3, rayon / 3), 1.6 * rayon);
    fond.setColorAt(0, Qt::white);
    fond.setColorAt(1, CLAIR);
    p.setBrush(isEnabled() ? QBrush(fond) : QBrush(QColor(230, 230, 230)));
    p.drawEllipse(rond.adjusted(0.5, 0.5, -0.5, -0.5));
    p.setPen(QPen(isEnabled() ? BLEU : GRIS, 3, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(sur(valeur_, rayon * 0.45), sur(valeur_, rayon - 5));
}

void MoletteApp::tourner(double v, bool enCours) {
    valeur_ = v;
    update();
    // Les positions n'ont pas de ValueChangingFcn.
    if (!enCours || !positions()) emit change(v, enCours);
}

void MoletteApp::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    tenu_ = true;
    tenuA_ = angleSous(e->position());
    const double v = valeurSous(e->position());
    if (v != valeur_) tourner(v, true);
}

void MoletteApp::mouseMoveEvent(QMouseEvent* e) {
    if (!tenu_) return;
    // Le bouton bute à ses deux bouts : il ne saute pas de l'un à l'autre par
    // le bas. C'est la main qui compte : deux positions sont à 270 degrés.
    const double a = angleSous(e->position());
    if (std::fabs(a - tenuA_) > 180) return;
    tenuA_ = a;
    const double v = valeurSous(e->position());
    if (v != valeur_) tourner(v, true);
}

void MoletteApp::mouseReleaseEvent(QMouseEvent* e) {
    if (!tenu_ || e->button() != Qt::LeftButton) return;
    tenu_ = false;
    tourner(valeur_, false);
}

void MoletteApp::keyPressEvent(QKeyEvent* e) {
    int sens = 0;
    if (e->key() == Qt::Key_Right || e->key() == Qt::Key_Up) sens = 1;
    if (e->key() == Qt::Key_Left || e->key() == Qt::Key_Down) sens = -1;
    if (!sens) {
        QWidget::keyPressEvent(e);
        return;
    }
    const double v = positions()
                         ? std::min(std::max(valeur_ + sens, 1.0), (double)nombre())
                         : accrocher(c_, valeur_ + sens * (c_.maximum - c_.minimum) / 100);
    if (v != valeur_) tourner(v, false);
}

// --- l'interrupteur --------------------------------------------------------

QMargins InterrupteurApp::debord(const Controle& c) {
    const QFontMetrics m(policeApp(c));
    const int a = m.horizontalAdvance(texteRang(c.chaine, 0)),
              b = m.horizontalAdvance(texteRang(c.chaine, 1));
    if (c.app.orientation != "vertical") return QMargins(a + 6, 2, b + 6, 2);
    const int cote = (int)std::max(
        2.0, std::ceil((std::max(a, b) - std::min(c.position[2], 1e4)) / 2) + 2);
    return QMargins(cote, m.height() + 3, cote, m.height() + 3);
}

void InterrupteurApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(policeApp(c_));
    const bool vertical = c_.app.orientation == "vertical";
    const bool allume = !c_.valeur.empty() && c_.valeur[0] == 2;
    // Le corps garde ses proportions dans une grande case.
    const QRect zone = rect().marginsRemoved(debord(c_));
    double l = std::min<double>(zone.width(), vertical ? 20 : 45),
           h = std::min<double>(zone.height(), vertical ? 45 : 20);
    QRectF corps(zone.center().x() + 0.5 - l / 2, zone.center().y() + 0.5 - h / 2, l, h);
    corps.adjust(1, 1, -1, -1);
    const double rayon = c_.app.variante == "rocker" ? 3 : std::min(l, h) / 2;
    p.setPen(QPen(hasFocus() ? BLEU : GRIS, 1));
    p.setBrush(allume && isEnabled() ? BLEU : CLAIR);
    p.drawRoundedRect(corps, rayon, rayon);
    p.setBrush(isEnabled() ? Qt::white : QColor(230, 230, 230));
    // La position allumée est à droite, ou en haut.
    QRectF pouce = corps.adjusted(2, 2, -2, -2);
    if (vertical) {
        pouce.setHeight(corps.height() / 2 - 2);
        if (!allume) pouce.moveBottom(corps.bottom() - 2);
    } else {
        pouce.setWidth(corps.width() / 2 - 2);
        if (allume) pouce.moveRight(corps.right() - 2);
    }
    p.drawRoundedRect(pouce, std::max(1.0, rayon - 2), std::max(1.0, rayon - 2));
    p.setPen(encre(this, c_));
    const QString eteint = texteRang(c_.chaine, 0), marche = texteRang(c_.chaine, 1);
    if (vertical) {
        p.drawText(QRectF(0, corps.bottom() + 2, width(), 40), Qt::AlignHCenter | Qt::AlignTop,
                   eteint);
        p.drawText(QRectF(0, corps.top() - 42, width(), 40), Qt::AlignHCenter | Qt::AlignBottom,
                   marche);
    } else {
        p.drawText(QRectF(corps.left() - 206, 0, 200, height()),
                   Qt::AlignRight | Qt::AlignVCenter, eteint);
        p.drawText(QRectF(corps.right() + 6, 0, 200, height()),
                   Qt::AlignLeft | Qt::AlignVCenter, marche);
    }
}

void InterrupteurApp::basculer() {
    const bool allume = !c_.valeur.empty() && c_.valeur[0] == 2;
    c_.valeur = {allume ? 1.0 : 2.0};
    update();
    emit bascule(allume ? 1 : 2);
}

void InterrupteurApp::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && rect().contains(e->position().toPoint())) basculer();
}

void InterrupteurApp::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Space) basculer();
    else QWidget::keyPressEvent(e);
}

// --- le cadran ---------------------------------------------------------------

void CadranApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(policeApp(c_));
    if (c_.app.variante == "linear") peindreDroit(p);
    else peindreRond(p);
}

void CadranApp::peindreDroit(QPainter& p) {
    const bool vertical = c_.app.orientation == "vertical";
    const double L = vertical ? height() : width();
    p.setPen(QPen(GRIS, 1));
    p.setBrush(couleurApp(c_.couleurFond, Qt::white));
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
    auto ou = [&](double v) {
        const double t = 16 + fraction(c_, v) * (L - 32);
        return vertical ? L - t : t;
    };
    const double haut = 7;
    auto bande = [&](double a, double b, const QColor& couleur) {
        const double u = ou(a), v = ou(b);
        const QRectF r = vertical ? QRectF(haut, std::min(u, v), 5, std::fabs(v - u))
                                  : QRectF(std::min(u, v), haut, std::fabs(v - u), 5);
        p.fillRect(r, couleur);
    };
    bande(c_.minimum, c_.maximum, CLAIR);
    for (std::size_t k = 0; k < c_.app.couleursEchelle.size(); ++k) {
        double a, b;
        if (2 * k + 1 < c_.app.bornesCouleurs.size()) {
            a = c_.app.bornesCouleurs[2 * k];
            b = c_.app.bornesCouleurs[2 * k + 1];
        } else {
            const double pas = (c_.maximum - c_.minimum) / (double)c_.app.couleursEchelle.size();
            a = c_.minimum + pas * (double)k;
            b = a + pas;
        }
        bande(a, b, couleurApp(c_.app.couleursEchelle[k], CLAIR));
    }
    p.setPen(QPen(encre(this, c_), 1));
    for (std::size_t k = 0; k < c_.app.graduations.size(); ++k) {
        const double t = ou(c_.app.graduations[k]);
        const QString texte = texteRang(c_.app.etiquettesGraduations, k);
        if (vertical) {
            p.drawLine(QPointF(haut + 7, t), QPointF(haut + 12, t));
            p.drawText(QRectF(haut + 15, t - 9, 60, 18), Qt::AlignLeft | Qt::AlignVCenter, texte);
        } else {
            p.drawLine(QPointF(t, haut + 7), QPointF(t, haut + 12));
            p.drawText(QRectF(t - 30, haut + 13, 60, 18), Qt::AlignHCenter | Qt::AlignTop, texte);
        }
    }
    const double a = ou(c_.valeur.empty() ? c_.minimum : c_.valeur[0]);
    QPolygonF aiguille;
    if (vertical) aiguille << QPointF(1, a - 5) << QPointF(1, a + 5) << QPointF(haut + 9, a);
    else aiguille << QPointF(a - 5, 1) << QPointF(a + 5, 1) << QPointF(a, haut + 9);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(200, 40, 40));
    p.drawPolygon(aiguille);
}

void CadranApp::peindreRond(QPainter& p) {
    // L'angle du minimum et celui du maximum, en degrés depuis la droite et
    // vers le haut ; le centre, en fractions du widget.
    double depart = 225, arrivee = -45, cx = 0.5, cy = 0.5;
    const std::string& ou = c_.app.orientation;
    const bool quart = c_.app.variante == "ninetydegree",
               demi = c_.app.variante == "semicircular";
    if (quart) {
        if (ou == "northwest") { depart = 180; arrivee = 90; cx = 1; cy = 1; }
        else if (ou == "northeast") { depart = 90; arrivee = 0; cx = 0; cy = 1; }
        else if (ou == "southeast") { depart = 0; arrivee = -90; cx = 0; cy = 0; }
        else { depart = 270; arrivee = 180; cx = 1; cy = 0; }
    } else if (demi) {
        if (ou == "south") { depart = 360; arrivee = 180; cy = 0; }
        else if (ou == "west") { depart = 270; arrivee = 90; cx = 1; }
        else if (ou == "east") { depart = 90; arrivee = -90; cx = 0; }
        else { depart = 180; arrivee = 0; cy = 1; }
    }
    const double l = width() - 2.0, h = height() - 2.0;
    double rayon = std::min(l, h) / 2;
    if (quart) rayon = std::min(l, h);
    if (demi) rayon = cx == 0.5 ? std::min(l / 2, h) : std::min(l, h / 2);
    rayon -= 2;
    const double jeu = quart || demi ? 8 : 0;   // l'axe de l'aiguille se voit
    const QPointF centre(1 + cx * l + (cx == 0 ? jeu : cx == 1 ? -jeu : 0),
                         1 + cy * h + (cy == 0 ? jeu : cy == 1 ? -jeu : 0));
    rayon -= jeu;
    p.setPen(QPen(GRIS, 1));
    p.setBrush(couleurApp(c_.couleurFond, Qt::white));
    if (quart || demi) p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
    else p.drawEllipse(centre, rayon, rayon);
    if (c_.app.antihoraire) std::swap(depart, arrivee);
    auto angle = [&](double v) { return depart + fraction(c_, v) * (arrivee - depart); };
    auto sur = [&](double a, double r) {
        return centre + QPointF(r * std::cos(a * PI / 180), -r * std::sin(a * PI / 180));
    };
    auto arc = [&](double a, double b, const QColor& couleur) {
        const double r = rayon - 5;
        p.setPen(QPen(couleur, 5, Qt::SolidLine, Qt::FlatCap));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(centre.x() - r, centre.y() - r, 2 * r, 2 * r),
                  (int)std::lround(angle(a) * 16),
                  (int)std::lround((angle(b) - angle(a)) * 16));
    };
    arc(c_.minimum, c_.maximum, CLAIR);
    const std::size_t n = c_.app.couleursEchelle.size();
    for (std::size_t k = 0; k < n; ++k) {
        double a = c_.minimum + (c_.maximum - c_.minimum) * (double)k / (double)n,
               b = c_.minimum + (c_.maximum - c_.minimum) * (double)(k + 1) / (double)n;
        if (2 * k + 1 < c_.app.bornesCouleurs.size()) {
            a = c_.app.bornesCouleurs[2 * k];
            b = c_.app.bornesCouleurs[2 * k + 1];
        }
        arc(a, b, couleurApp(c_.app.couleursEchelle[k], CLAIR));
    }
    const QColor noir = encre(this, c_);
    p.setPen(QPen(noir, 1));
    for (double v : c_.app.petitesGraduations)
        p.drawLine(sur(angle(v), rayon - 9), sur(angle(v), rayon - 12));
    for (std::size_t k = 0; k < c_.app.graduations.size(); ++k) {
        const double a = angle(c_.app.graduations[k]);
        p.drawLine(sur(a, rayon - 9), sur(a, rayon - 15));
        const QPointF q = sur(a, rayon - 25);
        p.drawText(QRectF(q.x() - 30, q.y() - 9, 60, 18), Qt::AlignCenter,
                   texteRang(c_.app.etiquettesGraduations, k));
    }
    const double a = angle(c_.valeur.empty() ? c_.minimum : c_.valeur[0]);
    p.setPen(QPen(QColor(200, 40, 40), 2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(centre, sur(a, rayon - 14));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(80, 80, 80));
    p.drawEllipse(centre, 4, 4);
}

// --- le voyant, le panneau -------------------------------------------------

void VoyantApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double r = std::min(width(), height()) / 2.0 - 1;
    const QPointF c(width() / 2.0, height() / 2.0);
    QColor couleur = couleurApp(c_.app.couleur, QColor(0, 255, 0));
    if (!isEnabled()) couleur = CLAIR;
    QRadialGradient g(c - QPointF(r / 3, r / 3), 1.4 * r);
    g.setColorAt(0, couleur.lighter(150));
    g.setColorAt(1, couleur);
    p.setPen(QPen(GRIS, 1));
    p.setBrush(g);
    p.drawEllipse(c, r, r);
}

void PanneauApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), couleurApp(c_.couleurFond, QColor(245, 245, 245)));
    const RectangleApp zone = zoneConteneur(c_, width(), height());
    if (!c_.titre.empty()) {
        const double haut = height() - zone.y - zone.hauteur;
        p.setFont(policeApp(c_));
        p.setPen(encre(this, c_));
        const QString t = p.fontMetrics().elidedText(QString::fromStdString(c_.titre),
                                                     Qt::ElideRight, width() - 12);
        p.drawText(QRectF(7, 0, width() - 12, haut), Qt::AlignLeft | Qt::AlignVCenter, t);
        p.setPen(CLAIR);
        p.drawLine(QPointF(1, haut - 0.5), QPointF(width() - 1, haut - 0.5));
    }
    p.setPen(CLAIR.darker(110));
    p.drawRect(rect().adjusted(0, 0, -1, -1));
}

// --- les onglets -------------------------------------------------------------

OngletsApp::OngletsApp(QWidget* parent) : WidgetPeint(parent), barre_(new QTabBar(this)) {
    barre_->setDrawBase(false);
    barre_->setExpanding(false);
    barre_->setUsesScrollButtons(true);
    // Un clic, la molette ou les flèches ; ce que pose poserOnglets est
    // tenu par son QSignalBlocker.
    connect(barre_, &QTabBar::currentChanged, this, [this](int rang) {
        if (rang >= 0 && rang < (int)identifiants_.size())
            emit choisi(identifiants_[(std::size_t)rang]);
    });
}

void OngletsApp::poserOnglets(const std::vector<std::pair<int, std::string>>& onglets,
                              int choisi) {
    const QSignalBlocker bloque(barre_);
    while (barre_->count() > (int)onglets.size()) barre_->removeTab(barre_->count() - 1);
    identifiants_.clear();
    for (std::size_t k = 0; k < onglets.size(); ++k) {
        // Une esperluette de MATLAB est un caractère, non un raccourci.
        const QString t = QString::fromStdString(onglets[k].second)
                              .replace(QLatin1Char('&'), QStringLiteral("&&"));
        if ((int)k >= barre_->count()) barre_->addTab(t);
        else if (barre_->tabText((int)k) != t) barre_->setTabText((int)k, t);
        identifiants_.push_back(onglets[k].first);
        if (onglets[k].first == choisi) barre_->setCurrentIndex((int)k);
    }
    placerBarre();
}

void OngletsApp::surChangement() {
    const std::string& ou = c_.app.placeOnglets;
    barre_->setShape(ou == "bottom"  ? QTabBar::RoundedSouth
                     : ou == "left"  ? QTabBar::RoundedWest
                     : ou == "right" ? QTabBar::RoundedEast
                                     : QTabBar::RoundedNorth);
    placerBarre();
}

void OngletsApp::placerBarre() {
    const RectangleApp z = zoneConteneur(c_, width(), height());
    const int haut = (int)std::lround(height() - z.y - z.hauteur), bas = (int)std::lround(z.y),
              gauche = (int)std::lround(z.x),
              droite = (int)std::lround(width() - z.x - z.largeur);
    const std::string& ou = c_.app.placeOnglets;
    if (ou == "bottom") barre_->setGeometry(0, height() - bas, width(), bas);
    else if (ou == "left") barre_->setGeometry(0, 0, gauche, height());
    else if (ou == "right") barre_->setGeometry(width() - droite, 0, droite, height());
    else barre_->setGeometry(0, 0, width(), haut);
}

void OngletsApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const RectangleApp z = zoneConteneur(c_, width(), height());
    p.setPen(CLAIR.darker(110));
    p.setBrush(QColor(245, 245, 245));
    p.drawRect(QRectF(z.x - 1, height() - z.y - z.hauteur - 1, z.largeur + 1, z.hauteur + 1));
}

void OngletsApp::resizeEvent(QResizeEvent*) { placerBarre(); }

// --- le champ à flèches ------------------------------------------------------

ToupieApp::ToupieApp(QWidget* parent) : QAbstractSpinBox(parent) {
    setButtonSymbols(QAbstractSpinBox::UpDownArrows);
}

double ToupieApp::courante() const {
    // Ce que montre le champ, si c'est un nombre ; sinon la valeur connue.
    bool bon = false;
    const double v = text().trimmed().toDouble(&bon);
    if (bon) return v;
    return c_.valeur.empty() ? 0 : c_.valeur[0];
}

void ToupieApp::stepBy(int n) {
    double v = courante() + n * c_.app.pas;
    v = std::strtod(QByteArray::number(v, 'g', 12).constData(), nullptr);
    v = std::min(std::max(v, c_.minimum), c_.maximum);
    if (v == courante() || (v <= c_.minimum && !c_.app.basInclus) ||
        (v >= c_.maximum && !c_.app.hautInclus))
        return;
    lineEdit()->setText(QString::number(v, 'g', QLocale::FloatingPointShortest));
    emit pas(v);
}

QAbstractSpinBox::StepEnabled ToupieApp::stepEnabled() const {
    const double v = courante();
    StepEnabled e = StepNone;
    if (v < c_.maximum) e |= StepUpEnabled;
    if (v > c_.minimum) e |= StepDownEnabled;
    return e;
}

// --- uitree -------------------------------------------------------------------

namespace {

const int NOEUD = Qt::UserRole;

// Les styles de chaque nœud. ORDRE donne un parent avant ses enfants.
std::map<int, StyleApp> stylesNoeuds(const Controle& arbre,
                                     const std::vector<const Controle*>& ordre) {
    std::map<int, StyleApp> sortie;
    std::map<int, int> niveaux = {{arbre.identifiant, 0}};
    for (const Controle* n : ordre) niveaux[n->identifiant] = niveaux[n->parent] + 1;
    for (const StylePose& p : arbre.app.styles) {
        std::set<int> vises(p.indices.begin(), p.indices.end());
        StyleApp s = p.style;
        if (p.cible != "tree") s.coupe.clear();   // sans effet sur une partie
        for (const Controle* n : ordre) {
            if (p.cible == "subtree" && vises.count(n->parent)) vises.insert(n->identifiant);
            if (p.cible == "tree" ||
                vises.count(p.cible == "level" ? niveaux[n->identifiant] : n->identifiant))
                poserDessus(sortie[n->identifiant], s);
        }
    }
    return sortie;
}


}  // namespace

ArbreApp::ArbreApp(QWidget* parent) : QTreeWidget(parent) {
    setColumnCount(1);
    setHeaderHidden(true);
    setUniformRowHeights(false);
    pinceau_ = new PinceauStyle(this, true);
    setItemDelegate(pinceau_);
    connect(this, &QTreeWidget::itemSelectionChanged, this, [this] {
        // Dans l'ordre où l'arbre les montre.
        std::vector<double> ids;
        for (QTreeWidgetItemIterator l(this, QTreeWidgetItemIterator::Selected); *l; ++l)
            ids.push_back(noeudDe(*l));
        emit choisis(ids);
    });
    connect(this, &QTreeWidget::itemExpanded, this,
            [this](QTreeWidgetItem* l) { emit geste("expand", noeudDe(l)); });
    connect(this, &QTreeWidget::itemCollapsed, this,
            [this](QTreeWidgetItem* l) { emit geste("collapse", noeudDe(l)); });
    connect(this, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* l) {
        if (enEdition()) emit texteTape(noeudDe(l), l->text(0));
    });
}

void ArbreApp::montrer(const Controle& arbre, const std::vector<Controle>& noeuds) {
    cases_ = arbre.app.variante == "checkbox";
    std::map<int, std::vector<const Controle*>> enfants;
    for (const auto& n : noeuds) enfants[n.parent].push_back(&n);
    for (auto& e : enfants)
        std::stable_sort(e.second.begin(), e.second.end(),
                         [](const Controle* a, const Controle* b) {
                             return a->app.rang < b->app.rang;
                         });
    // Les nœuds de cet arbre, chacun après son parent.
    std::vector<const Controle*> ordre;
    std::vector<int> pile = {arbre.identifiant};
    while (!pile.empty()) {
        const int id = pile.back();
        pile.pop_back();
        const auto siens = enfants.find(id);
        if (siens == enfants.end()) continue;
        for (const Controle* n : siens->second) ordre.push_back(n);
        for (const Controle* n : siens->second) pile.push_back(n->identifiant);
    }
    std::vector<std::pair<int, int>> structure;
    for (const Controle* n : ordre) structure.push_back({n->identifiant, n->parent});
    const int hauteur = verticalScrollBar()->value(), cote = horizontalScrollBar()->value();
    const int courant = noeudDe(currentItem());
    std::map<int, QTreeWidgetItem*> lignes;
    const bool refaire = structure != structure_;
    if (refaire) {
        clear();
        for (const Controle* n : ordre) {
            const auto parent = lignes.find(n->parent);
            auto* l = parent == lignes.end() ? new QTreeWidgetItem(this)
                                             : new QTreeWidgetItem(parent->second);
            l->setData(0, NOEUD, n->identifiant);
            lignes[n->identifiant] = l;
        }
        structure_ = structure;
    } else {
        for (QTreeWidgetItemIterator l(this); *l; ++l) lignes[noeudDe(*l)] = *l;
    }
    setSelectionMode(arbre.app.multiple ? QAbstractItemView::ExtendedSelection
                                        : QAbstractItemView::SingleSelection);
    setEditTriggers(arbre.app.editable ? QAbstractItemView::DoubleClicked |
                                             QAbstractItemView::EditKeyPressed
                                       : QAbstractItemView::NoEditTriggers);
    // Un double-clic corrige le texte, ou déplie : pas les deux.
    setExpandsOnDoubleClick(!arbre.app.editable);
    const std::set<int> choix(arbre.valeur.begin(), arbre.valeur.end());
    if (pinceau_->poser(stylesNoeuds(arbre, ordre))) {
        scheduleDelayedItemsLayout();
        viewport()->update();
    }
    for (const Controle* n : ordre) {
        QTreeWidgetItem* l = lignes[n->identifiant];
        const QString texte =
            n->chaine.empty() ? QString() : QString::fromStdString(n->chaine[0]);
        if (l->text(0) != texte) l->setText(0, texte);
        const QPixmap image =
            n->icone.empty() ? QPixmap() : QPixmap(QString::fromStdString(n->icone));
        l->setIcon(0, image.isNull() ? QIcon() : QIcon(image));
        l->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable |
                    (arbre.app.editable ? Qt::ItemIsEditable : Qt::NoItemFlags));
        if (cases_)
            l->setCheckState(0, n->app.coche == 2   ? Qt::Checked
                                : n->app.coche == 1 ? Qt::PartiallyChecked
                                                    : Qt::Unchecked);
        l->setExpanded(n->app.deplie);
        l->setSelected(choix.count(n->identifiant) > 0);
    }
    if (!refaire) return;
    const auto encore = lignes.find(courant);
    if (encore != lignes.end()) setCurrentItem(encore->second, 0, QItemSelectionModel::NoUpdate);
    verticalScrollBar()->setValue(hauteur);
    horizontalScrollBar()->setValue(cote);
}

int ArbreApp::noeudDe(const QTreeWidgetItem* l) { return l ? l->data(0, NOEUD).toInt() : 0; }

QTreeWidgetItem* ArbreApp::ligne(int noeud) const {
    for (QTreeWidgetItemIterator l(const_cast<ArbreApp*>(this)); *l; ++l)
        if (noeudDe(*l) == noeud) return *l;
    return nullptr;
}

QRect ArbreApp::caseDe(const QTreeWidgetItem* l) const {
    if (!cases_ || !l) return QRect();
    QStyleOptionViewItem option;
    initViewItemOption(&option);
    option.rect = visualItemRect(l);
    option.features |= QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::HasDisplay;
    return style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, this);
}

void ArbreApp::basculer(QTreeWidgetItem* l) {
    emit geste(l->checkState(0) == Qt::Checked ? "uncheck" : "check", noeudDe(l));
}

// La case se coche sans choisir la ligne ; cliquer la ligne la choisit sans
// la cocher (page uitree, 'checkbox').
void ArbreApp::mousePressEvent(QMouseEvent* e) {
    double_ = false;
    QTreeWidgetItem* l = itemAt(e->position().toPoint());
    surCase_ = l && caseDe(l).contains(e->position().toPoint());
    if (surCase_ && e->button() == Qt::LeftButton) basculer(l);
    else QTreeWidget::mousePressEvent(e);
}

void ArbreApp::mouseReleaseEvent(QMouseEvent* e) {
    if (!surCase_) QTreeWidget::mouseReleaseEvent(e);
    surCase_ = false;
    if (e->button() != Qt::LeftButton || double_) return;
    const QPoint ou = e->position().toPoint();
    emit clique(noeudDe(itemAt(ou)), false, viewport()->mapTo(this, ou));
}

void ArbreApp::mouseDoubleClickEvent(QMouseEvent* e) {
    QTreeWidgetItem* l = itemAt(e->position().toPoint());
    surCase_ = l && caseDe(l).contains(e->position().toPoint());
    if (surCase_ && e->button() == Qt::LeftButton) basculer(l);
    else QTreeWidget::mouseDoubleClickEvent(e);
    if (e->button() != Qt::LeftButton) return;
    double_ = true;
    emit clique(noeudDe(l), true, viewport()->mapTo(this, e->position().toPoint()));
}

void ArbreApp::keyPressEvent(QKeyEvent* e) {
    if (cases_ && e->key() == Qt::Key_Space && currentItem()) basculer(currentItem());
    else QTreeWidget::keyPressEvent(e);
}

// Cliquer à côté de tout nœud n'en choisit pas un autre : le choix reste.
QItemSelectionModel::SelectionFlags ArbreApp::selectionCommand(const QModelIndex& ou,
                                                               const QEvent* e) const {
    return ou.isValid() ? QTreeWidget::selectionCommand(ou, e) : QItemSelectionModel::NoUpdate;
}

void ArbreApp::closeEditor(QWidget* editeur, QAbstractItemDelegate::EndEditHint suite) {
    QTreeWidget::closeEditor(editeur, suite);
    emit editionFinie();
}

// --- la boîte ------------------------------------------------------------------

BoiteApp::BoiteApp(const Controle& c, QWidget* parent)
    : QWidget(parent),
      c_(c),
      cadre_(new QFrame(this)),
      entete_(new QHBoxLayout),
      boutons_(new QHBoxLayout),
      titre_(new QLabel(cadre_)),
      icone_(new QLabel(cadre_)),
      message_(new QLabel(cadre_)) {
    cadre_->setObjectName(QStringLiteral("boiteApp"));
    cadre_->setStyleSheet(QStringLiteral(
        "#boiteApp { background: white; border: 1px solid #909090; border-radius: 4px; }"
        "QLabel { color: black; }"));
    auto* colonne = new QVBoxLayout(cadre_);
    titre_->setTextFormat(Qt::PlainText);
    entete_->addWidget(titre_, 1);
    colonne->addLayout(entete_);
    auto* ligne = new QHBoxLayout;
    ligne->addWidget(icone_, 0, Qt::AlignTop);
    message_->setWordWrap(true);
    message_->setMinimumWidth(180);
    ligne->addWidget(message_, 1);
    colonne->addLayout(ligne);
    boutons_->addStretch(1);
    // Le bouton d'uiprogressdlg change avec elle : ProgresApp le tient.
    if (!estProgres(c))
        for (std::size_t k = 0; k < c.chaine.size(); ++k) {
            auto* b = new QPushButton(QString::fromStdString(c.chaine[k]), cadre_);
            b->setFont(policeApp(c));
            b->setAutoDefault(true);
            connect(b, &QPushButton::clicked, this, [this, k] { emit repondu((int)k + 1); });
            boutons_->addWidget(b);
            if ((int)k + 1 == c.app.boutonDefaut) setFocusProxy(b);
        }
    colonne->addLayout(boutons_);
    if (!focusProxy()) setFocusPolicy(Qt::StrongFocus);
    BoiteApp::montrer(c);
}

void BoiteApp::montrer(const Controle& c) {
    c_ = c;
    QFont gras = policeApp(c);
    gras.setBold(true);
    titre_->setFont(gras);
    titre_->setText(QString::fromStdString(c.titre));
    const QStyle::StandardPixmap genre =
        c.icone == "error"      ? QStyle::SP_MessageBoxCritical
        : c.icone == "warning"  ? QStyle::SP_MessageBoxWarning
        : c.icone == "question" ? QStyle::SP_MessageBoxQuestion
        : c.icone == "success"  ? QStyle::SP_DialogApplyButton
                                : QStyle::SP_MessageBoxInformation;
    QPixmap image = imageDe(c);
    if (image.isNull() && !c.icone.empty())
        image = style()->standardIcon(genre).pixmap(32, 32);
    icone_->setHidden(image.isNull());
    if (!image.isNull())
        icone_->setPixmap(image.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    QStringList lignes;
    for (const auto& l : c.app.message) lignes << QString::fromStdString(l);
    const bool simple = c.app.interprete.empty() || c.app.interprete == "none";
    message_->setTextFormat(simple ? Qt::PlainText : Qt::RichText);
    message_->setText(simple ? lignes.join(QLatin1Char('\n'))
                             : enHtml(lignes, c.app.interprete));
    message_->setFont(policeApp(c));
    message_->setHidden(lignes.join(QString()).isEmpty());
}

// La boîte prend le clavier : Entrée et Échap lui répondent aussitôt.
void BoiteApp::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    setFocus(Qt::OtherFocusReason);
}

bool BoiteApp::focusNextPrevChild(bool suivant) {
    const auto boutons = cadre_->findChildren<QPushButton*>();
    if (!c_.app.modale || boutons.isEmpty()) return QWidget::focusNextPrevChild(suivant);
    qsizetype rang = suivant ? -1 : boutons.size();
    for (qsizetype k = 0; k < boutons.size(); ++k)
        if (boutons[k]->hasFocus()) rang = k;
    rang = (rang + (suivant ? 1 : -1) + boutons.size()) % boutons.size();
    boutons[rang]->setFocus(suivant ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    return true;
}

void BoiteApp::placer() {
    const QRect hote = parentWidget()->rect();
    const int largeur = std::min(std::max(240, hote.width() - 40), 380);
    cadre_->setFixedWidth(std::min(largeur, std::max(60, hote.width())));
    cadre_->adjustSize();
    const QPoint coin((hote.width() - cadre_->width()) / 2,
                      std::max(0, (hote.height() - cadre_->height()) / 2));
    if (c_.app.modale) {
        setGeometry(hote);
        cadre_->move(coin);
    } else {
        // Sans voile, ce qu'il y a autour de la boîte reste à la main.
        setGeometry(QRect(coin, cadre_->size()));
        cadre_->move(0, 0);
    }
}

void BoiteApp::paintEvent(QPaintEvent*) {
    if (c_.app.modale) QPainter(this).fillRect(rect(), QColor(0, 0, 0, 60));
}

void BoiteApp::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) emit repondu(c_.app.boutonAnnuler);
    else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
        emit repondu(c_.app.boutonDefaut);
    else QWidget::keyPressEvent(e);
}

// Le voile garde les clics : la fenêtre est inaccessible derrière.
void BoiteApp::mousePressEvent(QMouseEvent* e) { e->accept(); }
