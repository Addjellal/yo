// MenusFigure.cpp — voir MenusFigure.h.
#include "MenusFigure.h"

#include <QHelpEvent>
#include <QPointer>
#include <QStyleOptionMenuItem>
#include <QTimer>
#include <QToolTip>
#include <algorithm>

using namespace matlibre;

namespace {

const char* const COULEUR = "couleurMenu";
const char* const BULLE = "bulleMenu";

void colorer(QStyleOptionMenuItem* option, const QAction* action) {
    const QColor couleur = action ? action->property(COULEUR).value<QColor>() : QColor();
    if (!couleur.isValid() || !action->isEnabled()) return;
    for (const auto role : {QPalette::Text, QPalette::ButtonText, QPalette::WindowText,
                            QPalette::HighlightedText})
        option->palette.setColor(role, couleur);
}

// La bulle est celle du programme, ou rien : Qt montrerait le texte.
bool montrerBulle(QWidget* w, const QAction* action, QEvent* e) {
    if (e->type() != QEvent::ToolTip) return false;
    const QString bulle = action ? action->property(BULLE).toString() : QString();
    if (bulle.isEmpty()) QToolTip::hideText();
    else QToolTip::showText(static_cast<QHelpEvent*>(e)->globalPos(), bulle, w);
    return true;
}

}  // namespace

void MenuApp::initStyleOption(QStyleOptionMenuItem* option, const QAction* action) const {
    QMenu::initStyleOption(option, action);
    colorer(option, action);
}

bool MenuApp::event(QEvent* e) {
    if (e->type() == QEvent::ToolTip)
        return montrerBulle(this, actionAt(static_cast<QHelpEvent*>(e)->pos()), e);
    return QMenu::event(e);
}

void BarreMenus::initStyleOption(QStyleOptionMenuItem* option, const QAction* action) const {
    QMenuBar::initStyleOption(option, action);
    colorer(option, action);
}

bool BarreMenus::event(QEvent* e) {
    if (e->type() == QEvent::ToolTip)
        return montrerBulle(this, actionAt(static_cast<QHelpEvent*>(e)->pos()), e);
    return QMenuBar::event(e);
}

MenusFigure::MenusFigure(QMenuBar* barre, QWidget* hote, QObject* parent)
    : QObject(parent), barre_(barre), hote_(hote) {}

QAction* MenusFigure::action(int identifiant) const {
    const auto l = lignes_.find(identifiant);
    return l == lignes_.end() ? nullptr : l->second.action;
}

QMenu* MenusFigure::menuContexte(int identifiant) const {
    const auto m = contextes_.find(identifiant);
    return m == contextes_.end() ? nullptr : m->second;
}

bool MenusFigure::dansLaBarre() const {
    return std::any_of(lignes_.begin(), lignes_.end(), [](const auto& l) {
        return l.second.parent == 0 && l.second.action->isVisible();
    });
}

void MenusFigure::dire(int identifiant, const char* action) {
    EvenementControle e;
    e.figure = figure_;
    e.controle = identifiant;
    e.action = action;
    emit evenement(e);
}

// MENUS : le parent de chacun, puis ses frères, dans l'ordre.
void MenusFigure::construire(const std::vector<const Controle*>& menus) {
    for (auto& l : lignes_) {
        // Le menu d'abord : son action est la sienne.
        if (l.second.menu) l.second.menu->deleteLater();
        else l.second.action->deleteLater();
        if (l.second.trait) l.second.trait->deleteLater();
        if (l.second.parent == 0) barre_->removeAction(l.second.action);
        hote_->removeAction(l.second.action);
    }
    lignes_.clear();
    std::map<int, QMenu*> gardes;
    for (const Controle* c : menus) {
        if (c->genre != GenreControle::AppContexte) continue;
        const auto ancien = contextes_.find(c->identifiant);
        QMenu* m = ancien == contextes_.end() ? nullptr : ancien->second;
        if (m) {
            m->clear();
        } else {
            m = new MenuApp(hote_);
            const int id = c->identifiant;
            connect(m, &QMenu::aboutToHide, this, [this, id] { dire(id, "close"); });
        }
        gardes[c->identifiant] = m;
    }
    for (auto& m : contextes_)
        if (!gardes.count(m.first)) {
            m.second->hide();
            m.second->deleteLater();
            ouvertures_.erase(m.first);
        }
    contextes_ = gardes;

    // De haut en bas : un menu existe avant ses lignes.
    std::vector<int> niveau = {0};
    for (const auto& m : contextes_) niveau.push_back(m.first);
    while (!niveau.empty()) {
        std::vector<int> suivant;
        for (int parent : niveau) {
            std::vector<const Controle*> siens;
            for (const Controle* c : menus)
                if (c->genre == GenreControle::AppMenu && c->parent == parent)
                    siens.push_back(c);
            std::stable_sort(siens.begin(), siens.end(),
                             [](const Controle* a, const Controle* b) {
                                 return a->app.rang < b->app.rang;
                             });
            QMenu* porteur = nullptr;
            if (parent) {
                const auto m = contextes_.find(parent);
                porteur = m != contextes_.end() ? m->second : lignes_[parent].menu;
            }
            for (const Controle* c : siens) {
                const int id = c->identifiant;
                Ligne l;
                l.parent = parent;
                const bool deplie = std::any_of(menus.begin(), menus.end(), [id](const auto* e) {
                    return e->parent == id;
                });
                if (porteur) l.trait = porteur->addSeparator();
                if (deplie) {
                    l.menu = new MenuApp(porteur ? static_cast<QWidget*>(porteur) : barre_);
                    l.action = l.menu->menuAction();
                    connect(l.menu, &QMenu::aboutToShow, this, [this, id] {
                        dire(id, "select");
                    });
                    if (porteur) porteur->addMenu(l.menu);
                    else barre_->addMenu(l.menu);
                } else {
                    l.action = new QAction(porteur ? static_cast<QObject*>(porteur) : barre_);
                    connect(l.action, &QAction::triggered, this, [this, id, a = l.action] {
                        // C'est le programme qui coche, non le clic.
                        if (a->isCheckable()) a->setChecked(true);
                        dire(id, "select");
                    });
                    if (porteur) porteur->addAction(l.action);
                    else barre_->addAction(l.action);
                    // Les raccourcis d'un menu contextuel marchent menu fermé.
                    if (porteur) hote_->addAction(l.action);
                }
                l.action->setObjectName(QStringLiteral("uimenu_%1").arg(id));
                lignes_[id] = l;
                suivant.push_back(id);
            }
        }
        niveau = suivant;
    }
}

void MenusFigure::regler(const Controle& c, QString& pris) {
    const auto trouve = lignes_.find(c.identifiant);
    if (trouve == lignes_.end()) return;
    const Ligne& l = trouve->second;
    QAction* a = l.action;
    QString texte = c.chaine.empty() ? QString() : QString::fromStdString(c.chaine[0]);
    // « Accelerators cannot be used on top-level menus » ; ils ne marchent
    // qu'avec un rappel, sans sous-menu, et pour un seul menu (page Menu).
    const QString lettre = QString::fromStdString(c.app.raccourci).toUpper();
    QKeySequence raccourci;
    if (!lettre.isEmpty() && l.parent != 0 && !l.menu) {
        const QKeySequence voulu(QStringLiteral("Ctrl+") + lettre);
        if (c.app.rappelPose && c.visible && !pris.contains(lettre)) {
            raccourci = voulu;
            pris += lettre;
        } else {
            texte += QLatin1Char('\t') + voulu.toString(QKeySequence::NativeText);
        }
    }
    a->setText(texte);
    a->setShortcut(raccourci);
    a->setShortcutContext(Qt::WindowShortcut);
    a->setVisible(c.visible);
    a->setEnabled(c.actif == "on");
    if (l.trait) l.trait->setVisible(c.app.separateur && c.visible);
    // « The Checked property is ignored when the menu item is a top-level
    // menu item [or] contains one or more child menu items » (page Menu).
    const bool coche = c.app.coche != 0 && l.parent != 0 && !l.menu;
    a->setCheckable(coche);
    a->setChecked(coche);
    a->setProperty(COULEUR, c.couleurTexte.empty()
                                ? QVariant() : QVariant(QColor(QString::fromStdString(
                                                   c.couleurTexte))));
    a->setProperty(BULLE, QString::fromStdString(c.infobulle));
}

// Le point se compte depuis le coin inférieur gauche de la figure ; hors
// d'elle, « the context menu will not be visible » (page open).
void MenusFigure::ouvrir(const Controle& c) {
    const QPointer<QMenu> menu = contextes_[c.identifiant];
    const double x = c.position[0], y = c.position[1];
    // Après que la fenêtre s'est montrée, si elle vient de naître.
    QTimer::singleShot(0, this, [this, menu, x, y] {
        if (!menu || !hote_->isVisible() || menu->isEmpty()) return;
        if (!(x >= 0) || !(y >= 0) || x > hote_->width() || y > hote_->height()) return;
        menu->popup(hote_->mapToGlobal(QPoint((int)x, hote_->height() - (int)y)));
    });
}

void MenusFigure::appliquer(const Figure& figure, const QString& pris) {
    figure_ = figure.numero;
    std::vector<const Controle*> menus;
    std::vector<std::vector<int>> structure;
    for (const auto& c : figure.controles) {
        const bool contexte = c.genre == GenreControle::AppContexte;
        if (!contexte && c.genre != GenreControle::AppMenu) continue;
        menus.push_back(&c);
        // Le rang d'un menu contextuel compte ses ouvertures : il ne
        // change pas sa place.
        structure.push_back({c.identifiant, c.parent, contexte ? 0 : c.app.rang});
    }
    if (structure != structure_) {
        construire(menus);
        structure_ = structure;
    }
    QString lettres = pris;
    for (const Controle* c : menus) {
        if (c->genre == GenreControle::AppMenu) {
            regler(*c, lettres);
            continue;
        }
        int& vues = ouvertures_[c->identifiant];
        if (c->app.rang != vues) {
            vues = c->app.rang;
            if (c->visible) ouvrir(*c);
        } else if (!c->visible && contextes_[c->identifiant]->isVisible()) {
            contextes_[c->identifiant]->hide();
        }
    }
}
