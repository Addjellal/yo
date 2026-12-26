// BarresFigure.cpp — voir BarresFigure.h.
#include "BarresFigure.h"

#include <QAction>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QMainWindow>
#include <QPainter>
#include <QScreen>
#include <QSignalBlocker>
#include <QToolBar>
#include <algorithm>

#include "ImagesApp.h"

using namespace matlibre;

namespace {

// La hauteur d'une barre, et le côté de ses images : « If the image you
// specify is larger than 16-by-16 pixels, then the Icon property scales the
// image down » (page PushTool).
const int HAUTEUR = 28, COTE = 16;

bool estOutil(const Controle& c) {
    return c.genre == GenreControle::AppOutil || c.genre == GenreControle::AppOutilBascule;
}

}  // namespace

BarresFigure::BarresFigure(QMainWindow* fenetre, QWidget* hote)
    : QObject(fenetre), fenetre_(fenetre), hote_(hote) {}

QToolBar* BarresFigure::barre(int identifiant) const {
    const auto b = barres_.find(identifiant);
    return b == barres_.end() ? nullptr : b->second;
}

QAction* BarresFigure::action(int identifiant) const {
    const auto o = outils_.find(identifiant);
    return o == outils_.end() ? nullptr : o->second.action;
}

int BarresFigure::hauteur() const {
    return HAUTEUR * (int)std::count_if(barres_.begin(), barres_.end(),
                                        [](const auto& b) { return !b.second->isHidden(); });
}

QPixmap BarresFigure::image(const Controle& c) {
    const double points = 2;   // nette aussi sur un écran dense
    QPixmap sortie(QSize(COTE, COTE) * points);
    sortie.setDevicePixelRatio(points);
    sortie.fill(Qt::transparent);
    QPainter p(&sortie);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QRectF zone(0, 0, COTE, COTE);
    const QPixmap i = imageDe(c);
    if (i.isNull()) {
        // L'icône d'office : « The push tool displays the default icon ».
        p.setPen(QPen(QColor(130, 130, 130), 1));
        p.setBrush(QColor(225, 225, 225));
        p.drawRect(QRectF(2.5, 2.5, 11, 11));
        return sortie;
    }
    p.setClipRect(zone);
    p.drawPixmap(placeImage(i.size(), zone, c), i, QRectF(i.rect()));
    return sortie;
}

void BarresFigure::construire(const std::vector<const Controle*>& tous) {
    for (auto& b : barres_) {
        fenetre_->removeToolBar(b.second);
        b.second->deleteLater();   // avec ses actions
    }
    barres_.clear();
    outils_.clear();
    for (const Controle* c : tous) {
        if (c->genre != GenreControle::AppBarre) continue;
        fenetre_->addToolBarBreak();
        auto* b = new QToolBar(fenetre_);
        b->setObjectName(QStringLiteral("uitoolbar_%1").arg(c->identifiant));
        b->setMovable(false);
        b->setFloatable(false);
        b->setIconSize(QSize(COTE, COTE));
        b->setToolButtonStyle(Qt::ToolButtonIconOnly);
        b->setFixedHeight(HAUTEUR);
        b->installEventFilter(this);
        fenetre_->addToolBar(b);
        barres_[c->identifiant] = b;
        std::vector<const Controle*> siens;
        for (const Controle* o : tous)
            if (estOutil(*o) && o->parent == c->identifiant) siens.push_back(o);
        std::stable_sort(siens.begin(), siens.end(), [](const Controle* x, const Controle* y) {
            return x->app.rang < y->app.rang;
        });
        for (const Controle* o : siens) {
            const int id = o->identifiant;
            Outil neuf;
            neuf.trait = b->addSeparator();
            neuf.action = b->addAction(QString());
            neuf.action->setObjectName(QStringLiteral("outil_%1").arg(id));
            neuf.action->setCheckable(o->genre == GenreControle::AppOutilBascule);
            connect(neuf.action, &QAction::triggered, this, [this, id](bool enfonce) {
                EvenementControle e;
                e.figure = figure_;
                e.controle = id;
                e.aValeur = true;
                e.valeur = {enfonce ? 1.0 : 0.0};
                emit evenement(e);
            });
            outils_[id] = neuf;
            if (QWidget* w = b->widgetForAction(neuf.action)) {
                w->setProperty("outil", id);
                w->installEventFilter(this);
            }
        }
    }
}

void BarresFigure::regler(const Controle& c) {
    if (c.genre == GenreControle::AppBarre) {
        QToolBar* b = barres_[c.identifiant];
        const QString nom = b->objectName(), fond = QString::fromStdString(c.couleurFond);
        // Enfoncé, un outil se voit : « the toggle button appears in the down
        // (depressed) position » (page ToggleTool).
        QString style = QStringLiteral(
            "#%1 QToolButton { padding: 3px; }"
            "#%1 QToolButton:checked { background: #c4dbf7; border: 1px solid #7aa7dc; }")
                            .arg(nom);
        if (!fond.isEmpty())
            style += QStringLiteral("#%1 { background: %2; border: none; }").arg(nom, fond);
        if (b->styleSheet() != style) b->setStyleSheet(style);
        b->setVisible(c.visible);
        return;
    }
    Outil& o = outils_[c.identifiant];
    // Un clic en route garde l'outil comme l'utilisateur l'a mis : seul le
    // programme change la révision.
    if (o.connu && o.revision == c.revision) return;
    o.connu = true;
    o.revision = c.revision;
    const bool actif = c.actif == "on";
    o.action->setIcon(QIcon(image(c)));
    o.action->setEnabled(actif);
    o.action->setVisible(c.visible);
    o.trait->setVisible(c.app.separateur && c.visible);
    // « The tooltip does not appear when the component is disabled ».
    o.action->setToolTip(actif ? QString::fromStdString(c.infobulle) : QString());
    if (o.action->isCheckable()) {
        const QSignalBlocker muet(o.action);
        o.action->setChecked(!c.valeur.empty() && c.valeur[0] != 0);
    }
    if (QWidget* w = barres_.count(c.parent) ? barres_[c.parent]->widgetForAction(o.action)
                                             : nullptr) {
        w->setProperty("etiquette", QString::fromStdString(c.etiquette));   // Tag, pour les tests
        w->update();
    }
}

void BarresFigure::appliquer(const Figure& figure) {
    figure_ = figure.numero;
    std::vector<const Controle*> tous;
    std::vector<std::vector<int>> structure;
    for (const auto& c : figure.controles) {
        if (c.genre != GenreControle::AppBarre && !estOutil(c)) continue;
        tous.push_back(&c);
        structure.push_back({c.identifiant, c.parent, c.app.rang});
    }
    if (structure != structure_) {
        construire(tous);
        structure_ = structure;
    }
    for (const Controle* c : tous) regler(*c);
}

// Un clic droit sur une barre ou un outil : son ContextMenu s'ouvre sous elle,
// au bord de la zone de dessin.
bool BarresFigure::eventFilter(QObject* objet, QEvent* evenement) {
    if (evenement->type() != QEvent::ContextMenu) return QObject::eventFilter(objet, evenement);
    auto* w = static_cast<QWidget*>(objet);
    const QPoint ecran = static_cast<QContextMenuEvent*>(evenement)->globalPos();
    const QScreen* principal = QGuiApplication::primaryScreen();
    EvenementControle e;
    e.figure = figure_;
    e.action = "context";
    e.controle = w->property("outil").toInt();
    for (const auto& b : barres_)
        if (b.second == w) e.controle = b.first;
    e.aValeur = true;
    e.valeur.assign(10, 0.0);
    const QPoint dedans = hote_->mapFromGlobal(ecran);
    const QPointF bord(std::min(std::max(0, dedans.x()), hote_->width()), 0);
    const QPointF point = ou_ ? ou_(bord) : QPointF(bord.x(), hote_->height());
    e.valeur[0] = e.valeur[4] = point.x();
    e.valeur[1] = e.valeur[5] = point.y();
    e.valeur[2] = ecran.x();
    e.valeur[3] = (principal ? principal->geometry().height() : 0) - ecran.y();
    if (w->isEnabled() && e.controle) emit this->evenement(e);
    evenement->accept();
    return true;
}
