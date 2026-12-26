// ImagesApp.cpp — l'image et le lien d'une fenêtre d'application.
//
// Pages lues : uiimage, Image, uihyperlink, Hyperlink.
#include "ImagesApp.h"

#include <QDesktopServices>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QMovie>
#include <QPainter>
#include <QUrl>
#include <algorithm>

using namespace matlibre;

namespace {

// Un paysage gris, tant qu'aucune image n'est donnée (« The default image
// displays », page uiimage).
QPixmap imageOffice() {
    QPixmap image(100, 100);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor gris(160, 160, 160);
    p.setPen(QPen(gris, 4));
    p.drawRoundedRect(QRectF(12, 20, 76, 60), 5, 5);
    p.setPen(Qt::NoPen);
    p.setBrush(gris);
    p.drawEllipse(QPointF(32, 38), 7, 7);
    p.drawPolygon(QPolygonF({{20, 73}, {38, 53}, {48, 62}, {64, 40}, {81, 62}, {81, 73}}));
    return image;
}

Qt::Alignment cotes(const Controle& c) {
    const std::string& v = c.app.alignementVertical;
    return (c.alignement == "left"    ? Qt::AlignLeft
            : c.alignement == "right" ? Qt::AlignRight
                                      : Qt::AlignHCenter) |
           (v == "top" ? Qt::AlignTop : v == "bottom" ? Qt::AlignBottom : Qt::AlignVCenter);
}

}  // namespace

void ouvrirAdresse(const QString& adresse, bool fichiers) {
    const QUrl url(adresse);
    const QString s = url.scheme();
    if (s == "http" || s == "https" || (fichiers && (s == "file" || s == "mailto")))
        QDesktopServices::openUrl(url);
}

QPixmap imageDe(const Controle& c) {
    if (const auto& p = c.app.pixels) {
        if (p->rvba.empty()) return {};
        return QPixmap::fromImage(QImage(p->rvba.data(), p->largeur, p->hauteur,
                                         4 * p->largeur, QImage::Format_RGBA8888));
    }
    return c.icone.empty() ? QPixmap() : QPixmap(QString::fromStdString(c.icone));
}

QRectF placeImage(const QSizeF& taille, const QRectF& zone, const Controle& c) {
    const std::string& mode = c.app.miseEchelle;
    if (mode == "stretch" || taille.isEmpty()) return zone;
    const double l = zone.width() / taille.width(), h = zone.height() / taille.height();
    const double tient = std::min(l, h);
    const double echelle = mode == "fill"        ? std::max(l, h)
                           : mode == "none"      ? 1
                           : mode == "scaledown" ? std::min(1.0, tient)
                           : mode == "scaleup"   ? std::max(1.0, tient)
                                                 : tient;
    const QSizeF s = taille * echelle;
    const double libreX = zone.width() - s.width(), libreY = zone.height() - s.height();
    const double x = c.alignement == "left" ? 0 : c.alignement == "right" ? libreX : libreX / 2;
    const std::string& v = c.app.alignementVertical;
    const double y = v == "top" ? 0 : v == "bottom" ? libreY : libreY / 2;
    return QRectF(zone.topLeft() + QPointF(x, y), s);
}

// --- un clic -----------------------------------------------------------------

void CliquableApp::surChangement() {
    if (c_.app.adresse.empty() && c_.genre == GenreControle::AppImage) unsetCursor();
    else setCursor(Qt::PointingHandCursor);
}

void CliquableApp::mousePressEvent(QMouseEvent* e) {
    presse_ = e->button() == Qt::LeftButton;
    e->setAccepted(presse_);
}

void CliquableApp::mouseReleaseEvent(QMouseEvent* e) {
    const bool complet = presse_ && e->button() == Qt::LeftButton &&
                         rect().contains(e->position().toPoint());
    presse_ = false;
    if (complet) cliquer();
}

// --- l'image -----------------------------------------------------------------

void ImageApp::surChangement() {
    CliquableApp::surChangement();
    setAccessibleName(QString::fromStdString(c_.app.description));
    const bool neuve = image_.isNull() && !film_;
    if (!neuve && fichier_ == c_.icone && pixels_ == c_.app.pixels) return;
    fichier_ = c_.icone;
    pixels_ = c_.app.pixels;
    delete film_;
    image_ = {};
    if (!fichier_.empty() && !pixels_) {
        film_ = new QMovie(QString::fromStdString(fichier_), {}, this);
        if (film_->isValid() && film_->frameCount() > 1) {
            connect(film_, &QMovie::frameChanged, this, [this] { update(); });
            film_->start();
            return;
        }
        delete film_;
    }
    image_ = imageDe(c_);
    if (image_.isNull()) image_ = imageOffice();
}

QPixmap ImageApp::image() const { return film_ ? film_->currentPixmap() : image_; }

void ImageApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    if (!c_.couleurFond.empty() && c_.couleurFond != "none")
        p.fillRect(rect(), couleurApp(c_.couleurFond, Qt::white));
    if (!isEnabled()) p.setOpacity(0.4);
    const QPixmap i = image();
    if (!i.isNull()) p.drawPixmap(placeImage(i.size(), rect(), c_), i, QRectF(i.rect()));
}

// --- le lien -----------------------------------------------------------------

QColor LienApp::couleur() const {
    if (!isEnabled()) return QColor(150, 150, 150);
    if (!c_.app.suivi) return couleurApp(c_.couleurTexte, QColor(0, 102, 203));
    return c_.app.couleur == "none" ? QColor(Qt::transparent)
                                    : couleurApp(c_.app.couleur, QColor(128, 0, 128));
}

void LienApp::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (!c_.couleurFond.empty() && c_.couleurFond != "none")
        p.fillRect(rect(), couleurApp(c_.couleurFond, Qt::white));
    QStringList lignes;
    for (const auto& l : c_.chaine) lignes << QString::fromStdString(l);
    QFont f = policeApp(c_);
    f.setUnderline(true);
    p.setFont(f);
    p.setPen(couleur());
    const int comment = (int)cotes(c_) | (c_.app.retourLigne ? (int)Qt::TextWordWrap : 0);
    const QString texte = lignes.join(QLatin1Char('\n'));
    p.drawText(rect(), comment, texte);
    if (hasFocus()) {
        p.setPen(QPen(QColor(120, 120, 120), 1, Qt::DotLine));
        p.setBrush(Qt::NoBrush);
        const QRect autour = p.boundingRect(rect(), comment, texte).adjusted(-2, 0, 1, 0);
        p.drawRect(autour.intersected(rect().adjusted(0, 0, -1, -1)));
    }
}

void LienApp::keyPressEvent(QKeyEvent* e) {
    const int cle = e->key();
    if (cle != Qt::Key_Return && cle != Qt::Key_Enter && cle != Qt::Key_Space)
        QWidget::keyPressEvent(e);
    else if (!e->isAutoRepeat())   // tenue, la touche n'ouvre qu'une fois
        cliquer();
}
