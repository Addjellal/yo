// CouleurApp.cpp — voir CouleurApp.h. Pages lues : uicolorpicker, ColorPicker.
#include "CouleurApp.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <algorithm>

#include "ImagesApp.h"

using namespace matlibre;

namespace {

const int COLONNES = 8, CASE = 20, PAS = 24, MARGE = 8;
const int HAUTEUR_DEGRADE = 120, HAUTEUR_TEINTES = 14;
const QColor BORD(150, 150, 150), CHOIX(0, 102, 203);

// Les huit noms de couleurs de MATLAB, puis sa palette « gem » et un gris, leurs
// tons clairs et leurs tons sombres.
const std::vector<QColor>& standards() {
    static const std::vector<QColor> couleurs = [] {
        std::vector<QColor> c = {
            QColor(255, 0, 0),   QColor(0, 255, 0),   QColor(0, 0, 255), QColor(0, 255, 255),
            QColor(255, 0, 255), QColor(255, 255, 0), QColor(0, 0, 0),   QColor(255, 255, 255)};
        const std::vector<QColor> gem = {
            QColor(0, 114, 189),  QColor(217, 83, 25),   QColor(237, 177, 32), QColor(126, 47, 142),
            QColor(119, 172, 48), QColor(77, 190, 238),  QColor(162, 20, 47),  QColor(128, 128, 128)};
        auto melange = [](const QColor& a, int b, double part) {
            auto un = [&](int x) { return (int)(x + (b - x) * part + 0.5); };
            return QColor(un(a.red()), un(a.green()), un(a.blue()));
        };
        c.insert(c.end(), gem.begin(), gem.end());
        for (const QColor& g : gem) c.push_back(melange(g, 255, 0.6));
        for (const QColor& g : gem) c.push_back(melange(g, 0, 0.45));
        return c;
    }();
    return couleurs;
}

int rangees() { return ((int)standards().size() + COLONNES - 1) / COLONNES; }

double part(int x, int debut, int longueur) {
    return std::clamp((double)(x - debut) / (longueur - 1), 0.0, 1.0);
}

}  // namespace

// --- le nuancier ---------------------------------------------------------------

NuancierApp::NuancierApp(QWidget* parent) : QFrame(parent, Qt::Popup) {
    setFocusPolicy(Qt::StrongFocus);
    setFixedSize(2 * MARGE + COLONNES * PAS - (PAS - CASE), teintes().bottom() + 1 + MARGE);
    hide();
}

int NuancierApp::nombre() { return (int)standards().size(); }
QColor NuancierApp::couleurDe(int rang) { return standards()[(std::size_t)rang]; }

QRect NuancierApp::caseDe(int rang) {
    return QRect(MARGE + (rang % COLONNES) * PAS, MARGE + (rang / COLONNES) * PAS, CASE, CASE);
}

QRect NuancierApp::degrade() {
    return QRect(MARGE, MARGE + rangees() * PAS + 4, COLONNES * PAS - (PAS - CASE),
                 HAUTEUR_DEGRADE);
}

QRect NuancierApp::teintes() {
    const QRect d = degrade();
    return QRect(d.left(), d.bottom() + 1 + MARGE, d.width(), HAUTEUR_TEINTES);
}

QColor NuancierApp::couleur() const {
    return QColor::fromRgb(QColor::fromHsvF((float)t_, (float)s_, (float)v_).rgb());
}

void NuancierApp::poser(const QColor& couleur) {
    if (tenue_ != Aucune || couleur.rgb() == this->couleur().rgb()) return;
    if (couleur.hsvHueF() >= 0) t_ = std::min(1.0, (double)couleur.hsvHueF());
    s_ = couleur.hsvSaturationF();
    v_ = couleur.valueF();
    update();
}

void NuancierApp::deplie() {
    zone_ = Cases;
    for (int k = nombre() - 1; k >= 0; --k)
        if (couleurDe(k).rgb() == couleur().rgb()) rang_ = k;
}

void NuancierApp::suivre(const QPoint& ou) {
    const QRect d = degrade(), h = teintes();
    if (tenue_ == Degrade) {
        s_ = part(ou.x(), d.left(), d.width());
        v_ = 1 - part(ou.y(), d.top(), d.height());
    } else if (tenue_ == Teintes) {
        t_ = part(ou.x(), h.left(), h.width());
    }
    update();
}

void NuancierApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), Qt::white);
    p.setPen(BORD);
    p.drawRect(rect().adjusted(0, 0, -1, -1));
    const QColor ici = couleur();
    for (int k = 0; k < nombre(); ++k) {
        const QRect r = caseDe(k);
        p.fillRect(r, couleurDe(k));
        p.setPen(QColor(200, 200, 200));
        p.drawRect(r.adjusted(0, 0, -1, -1));
        const bool clavier = hasFocus() && zone_ == Cases && k == rang_;
        if (couleurDe(k).rgb() == ici.rgb() || clavier) {
            p.setPen(QPen(CHOIX, 2));
            p.drawRect(r.adjusted(-1, -1, 1, 1));
        }
    }
    // La teinte pure, blanchie vers la gauche, noircie vers le bas.
    const QRect d = degrade(), h = teintes();
    p.fillRect(d, QColor::fromHsvF((float)t_, 1, 1));
    QLinearGradient blanc(d.topLeft(), d.topRight());
    blanc.setColorAt(0, Qt::white);
    blanc.setColorAt(1, QColor(255, 255, 255, 0));
    p.fillRect(d, blanc);
    QLinearGradient noir(d.topLeft(), d.bottomLeft());
    noir.setColorAt(0, QColor(0, 0, 0, 0));
    noir.setColorAt(1, Qt::black);
    p.fillRect(d, noir);
    QLinearGradient arc(h.topLeft(), h.topRight());
    for (int k = 0; k <= 6; ++k) arc.setColorAt(k / 6.0, QColor::fromHsvF((float)(k / 6.0), 1, 1));
    p.fillRect(h, arc);
    p.setPen(hasFocus() && zone_ == Degrade ? QPen(CHOIX, 2) : QPen(BORD));
    p.drawRect(d.adjusted(0, 0, -1, -1));
    p.setPen(hasFocus() && zone_ == Teintes ? QPen(CHOIX, 2) : QPen(BORD));
    p.drawRect(h.adjusted(0, 0, -1, -1));
    // Où l'on en est.
    p.setRenderHint(QPainter::Antialiasing);
    const QPointF ou(d.left() + s_ * (d.width() - 1), d.top() + (1 - v_) * (d.height() - 1));
    p.setClipRect(d);
    p.setBrush(ici);
    p.setPen(QPen(Qt::black, 3));
    p.drawEllipse(ou, 5, 5);
    p.setPen(QPen(Qt::white, 1.5));
    p.drawEllipse(ou, 5, 5);
    p.setClipping(false);
    const double x = h.left() + t_ * (h.width() - 1);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Qt::black, 3));
    p.drawRect(QRectF(x - 2, h.top() - 1, 4, h.height() + 1));
    p.setPen(QPen(Qt::white, 1));
    p.drawRect(QRectF(x - 2, h.top() - 1, 4, h.height() + 1));
}

void NuancierApp::mousePressEvent(QMouseEvent* e) {
    const QPoint ou = e->position().toPoint();
    if (!rect().contains(ou)) {
        // À côté : il se replie. Sur le bouton, ce clic ne le rouvre pas.
        const QWidget* b = parentWidget();
        setAttribute(Qt::WA_NoMouseReplay,
                     b->rect().contains(b->mapFromGlobal(mapToGlobal(ou))));
        hide();
        return;
    }
    if (e->button() != Qt::LeftButton) return;
    tenue_ = Aucune;
    if (degrade().contains(ou)) tenue_ = zone_ = Degrade;
    else if (teintes().contains(ou)) tenue_ = zone_ = Teintes;
    suivre(ou);
}

void NuancierApp::mouseMoveEvent(QMouseEvent* e) {
    if (tenue_ != Aucune) suivre(e->position().toPoint());
}

void NuancierApp::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    const QPoint ou = e->position().toPoint();
    if (tenue_ != Aucune) {
        suivre(ou);
        tenue_ = Aucune;
        emit choisie(couleur(), false);
        return;
    }
    for (int k = 0; k < nombre(); ++k)
        if (caseDe(k).contains(ou)) {
            rang_ = k;
            emit choisie(couleurDe(k), true);
            return;
        }
}

bool NuancierApp::focusNextPrevChild(bool suivant) {
    zone_ = (Zone)((zone_ + (suivant ? 1 : 2)) % 3);
    update();
    return true;
}

void NuancierApp::keyPressEvent(QKeyEvent* e) {
    const int cle = e->key();
    if (cle == Qt::Key_Escape) {
        hide();
        return;
    }
    if (cle == Qt::Key_Return || cle == Qt::Key_Enter || cle == Qt::Key_Space) {
        emit choisie(zone_ == Cases ? couleurDe(rang_) : couleur(), true);
        return;
    }
    const int dx = (cle == Qt::Key_Right) - (cle == Qt::Key_Left);
    const int dy = (cle == Qt::Key_Down) - (cle == Qt::Key_Up);
    if (!dx && !dy) {
        QFrame::keyPressEvent(e);
        return;
    }
    if (zone_ == Cases) {
        const int voulu = rang_ + dx + COLONNES * dy;
        if (voulu >= 0 && voulu < nombre()) rang_ = voulu;
    } else {
        if (zone_ == Teintes) {
            t_ = std::clamp(t_ + dx / 72.0, 0.0, 1.0);
        } else {
            s_ = std::clamp(s_ + dx / 50.0, 0.0, 1.0);
            v_ = std::clamp(v_ - dy / 50.0, 0.0, 1.0);
        }
    }
    update();
}

// --- replié ----------------------------------------------------------------------

CouleurApp::CouleurApp(QWidget* parent) : WidgetPeint(parent), nuancier_(new NuancierApp(this)) {
    setFocusPolicy(Qt::StrongFocus);
    connect(nuancier_, &NuancierApp::choisie, this, [this](const QColor& c, bool fini) {
        if (fini) nuancier_->hide();
        // Le programme répondra ; d'ici là le bouton montre déjà le choix.
        const std::vector<double> t = {c.red() / 255.0, c.green() / 255.0, c.blue() / 255.0};
        c_.valeur = recue_ = t;
        update();
        emit choisie(t);
    });
}

QColor CouleurApp::couleur() const {
    if (c_.valeur.size() != 3) return Qt::red;
    auto un = [this](std::size_t k) { return qRound(255 * std::clamp(c_.valeur[k], 0.0, 1.0)); };
    return QColor(un(0), un(1), un(2));
}

void CouleurApp::surChangement() {
    const bool dessin = c_.icone == "fill" || c_.icone == "line" || c_.icone == "text";
    icone_ = dessin ? QPixmap() : imageDe(c_);
    if (c_.valeur != recue_) nuancier_->poser(couleur());
    recue_ = c_.valeur;
    if (c_.actif != "on") nuancier_->hide();
}

void CouleurApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    if (!isEnabled()) p.setOpacity(0.4);
    p.setPen(QPen(hasFocus() ? CHOIX : BORD, hasFocus() ? 2 : 1));
    p.setBrush(couleurApp(c_.couleurFond, QColor(245, 245, 245)));
    const double bord = hasFocus() ? 1 : 0.5;
    p.drawRoundedRect(QRectF(rect()).adjusted(bord, bord, -bord, -bord), 3, 3);
    // La flèche, à droite ; la couleur, à gauche, sous l'icône s'il y en a une.
    const double fleche = std::min(12.0, width() / 3.0);
    QRectF zone = QRectF(rect()).adjusted(4, 4, -fleche - 2, -4);
    const QPointF bas(width() - fleche / 2 - 2, height() / 2.0 + 1.5);
    p.setPen(QPen(QColor(70, 70, 70), 1.3));
    p.drawPolyline(QPolygonF({bas + QPointF(-3, -3), bas, bas + QPointF(3, -3)}));
    const bool avecIcone = !c_.icone.empty() || !icone_.isNull();
    QRectF bande = zone;
    if (avecIcone) {
        bande.setTop(zone.bottom() - std::max(3.0, zone.height() * 0.25));
        zone.setBottom(bande.top() - 1);
    }
    p.setPen(QPen(QColor(120, 120, 120), 0.8));
    p.setBrush(couleur());
    p.drawRect(bande);
    if (!avecIcone) return;
    if (!icone_.isNull()) {
        const QSizeF t = QSizeF(icone_.size()).scaled(zone.size(), Qt::KeepAspectRatio);
        p.drawPixmap(QRectF(zone.center() - QPointF(t.width() / 2, t.height() / 2), t), icone_,
                     QRectF(icone_.rect()));
        return;
    }
    // Les icônes d'office, dans un carré de dix de côté.
    const double c = std::min(zone.width(), zone.height()) / 10;
    p.translate(zone.center());
    p.scale(c, c);
    const QColor encre(50, 50, 50);
    if (c_.icone == "text") {
        QPainterPath a;
        a.moveTo(-4, 5);
        a.lineTo(0, -4.5);
        a.lineTo(4, 5);
        a.moveTo(-2.4, 1.6);
        a.lineTo(2.4, 1.6);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(encre, 1.5));
        p.drawPath(a);
    } else if (c_.icone == "line") {
        // Un crayon, la pointe en bas à gauche.
        p.setPen(Qt::NoPen);
        p.setBrush(encre);
        p.rotate(45);
        p.drawPolygon(QPolygonF({{-1.6, -6}, {1.6, -6}, {1.6, 3}, {0, 6}, {-1.6, 3}}));
    } else {
        // Un pot penché, et sa goutte.
        p.setPen(Qt::NoPen);
        p.setBrush(encre);
        p.drawEllipse(QPointF(4.6, 3), 1, 1.7);
        p.rotate(45);
        p.setBrush(QColor(255, 255, 255));
        p.setPen(QPen(encre, 1.1));
        p.drawRect(QRectF(-3.2, -2.6, 6.4, 6));
        p.fillRect(QRectF(-3.2, 0.4, 6.4, 3), encre);
        p.drawLine(QPointF(0, -5.4), QPointF(0, -0.6));
    }
}

void CouleurApp::deplier() {
    if (nuancier_->isVisible()) {
        nuancier_->hide();
        return;
    }
    nuancier_->poser(couleur());
    // Dessous ; au-dessus si l'écran s'arrête avant.
    QPoint ou = mapToGlobal(QPoint(0, height()));
    if (const QScreen* ecran = screen()) {
        const QRect place = ecran->availableGeometry();
        if (ou.y() + nuancier_->height() > place.bottom())
            ou.setY(mapToGlobal(QPoint(0, 0)).y() - nuancier_->height());
        ou.setX(std::max(place.left(), std::min(ou.x(), place.right() - nuancier_->width())));
    }
    nuancier_->move(ou);
    nuancier_->deplie();
    nuancier_->show();
    nuancier_->setFocus();
}

void CouleurApp::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton) deplier();
    else WidgetPeint::mousePressEvent(e);
}

void CouleurApp::keyPressEvent(QKeyEvent* e) {
    const int cle = e->key();
    if (cle == Qt::Key_Space || cle == Qt::Key_Return || cle == Qt::Key_Enter ||
        cle == Qt::Key_Down)
        deplier();
    else WidgetPeint::keyPressEvent(e);
}
