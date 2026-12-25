// MenusFigure.cpp — voir MenusFigure.h.
#include "MenusFigure.h"

#include <QHelpEvent>
#include <QPointer>
#include <QStyleOptionMenuItem>
#include <QTimer>
#include <QToolTip>
#include <algorithm>
#include <set>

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

void MenusFigure::retirer(Ligne& l) {
    hote_->removeAction(l.action);
    // L'action d'un menu est la sienne : elle part avec lui.
    if (l.menu) l.menu->deleteLater();
    else l.action->deleteLater();
    if (l.trait) l.trait->deleteLater();
}

MenusFigure::Ligne MenusFigure::creerLigne(int id, int parent, QMenu* porteur, bool deplie) {
    QWidget* hote = porteur ? static_cast<QWidget*>(porteur) : barre_;
    Ligne l;
    l.parent = parent;
    if (porteur) {
        l.trait = new QAction(porteur);
        l.trait->setSeparator(true);
    }
    if (deplie) {
        l.menu = new MenuApp(hote);
        l.action = l.menu->menuAction();
        connect(l.menu, &QMenu::aboutToShow, this, [this, id] { dire(id, "select"); });
    } else {
        l.action = new QAction(hote);
        connect(l.action, &QAction::triggered, this, [this, id, a = l.action] {
            // C'est le programme qui coche, non le clic.
            if (a->isCheckable()) a->setChecked(true);
            dire(id, "select");
        });
        // Les raccourcis d'un menu contextuel marchent menu fermé.
        if (porteur) hote_->addAction(l.action);
    }
    l.action->setObjectName(QStringLiteral("uimenu_%1").arg(id));
    return l;
}

// Les actions de W deviennent VOULUES. Ce qui est en place n'est pas touché :
// un menu ouvert le reste.
static void aligner(QWidget* w, const QList<QAction*>& voulues) {
    for (QAction* a : w->actions())
        if (!voulues.contains(a)) w->removeAction(a);
    for (int k = 0; k < voulues.size(); ++k) {
        const QList<QAction*> la = w->actions();
        if (k < la.size() && la[k] == voulues[k]) continue;
        w->insertAction(k < la.size() ? la[k] : nullptr, voulues[k]);
    }
}

// MENUS : le parent de chacun, puis ses frères, dans l'ordre. Un menu qui
// reste garde son widget : son propre rappel refait souvent ses lignes
// (« Fichiers récents ») alors qu'il est à l'écran.
void MenusFigure::construire(const std::vector<const Controle*>& menus) {
    std::map<int, Ligne> anciennes = std::move(lignes_);
    lignes_.clear();
    QList<QAction*> barre = barre_->actions();
    for (const auto& l : anciennes)
        if (l.second.parent == 0) barre.removeAll(l.second.action);
    std::map<int, QMenu*> gardes;
    for (const Controle* c : menus) {
        if (c->genre != GenreControle::AppContexte) continue;
        const int id = c->identifiant;
        const auto ancien = contextes_.find(id);
        QMenu* m = ancien == contextes_.end() ? nullptr : ancien->second;
        if (!m) {
            m = new MenuApp(hote_);
            connect(m, &QMenu::aboutToHide, this, [this, id] { dire(id, "close"); });
        }
        gardes[id] = m;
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
    std::set<int> neufs;   // les menus dont le widget vient de naître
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
                if (!porteur) continue;
            }
            QList<QAction*> voulues = parent ? QList<QAction*>() : barre;
            for (const Controle* c : siens) {
                const int id = c->identifiant;
                const bool deplie = std::any_of(menus.begin(), menus.end(), [id](const auto* e) {
                    return e->parent == id;
                });
                const auto ancienne = anciennes.find(id);
                bool garder = ancienne != anciennes.end() && ancienne->second.parent == parent &&
                              !neufs.count(parent);
                if (garder) {
                    // Vidé pendant qu'il est ouvert, un menu attend ses
                    // nouvelles lignes.
                    const QMenu* m = ancienne->second.menu;
                    garder = deplie ? m != nullptr : !m || m->isVisible();
                }
                if (garder) {
                    lignes_[id] = ancienne->second;
                    anciennes.erase(ancienne);
                } else {
                    lignes_[id] = creerLigne(id, parent, porteur, deplie);
                    neufs.insert(id);
                }
                const Ligne& l = lignes_[id];
                if (l.trait) voulues << l.trait;
                voulues << l.action;
                suivant.push_back(id);
            }
            aligner(porteur ? static_cast<QWidget*>(porteur) : barre_, voulues);
        }
        niveau = suivant;
    }
    for (auto& l : anciennes) retirer(l.second);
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

// Le point se compte depuis le coin inférieur gauche de la figure, ou de ce
// qui défile, comme le CurrentPoint de l'exemple de la page open ; hors
// d'elle, « the context menu will not be visible » (page open).
void MenusFigure::ouvrir(const Controle& c) {
    const QPointer<QMenu> menu = contextes_[c.identifiant];
    const double x = c.position[0], y = c.position[1];
    // Après que la fenêtre s'est montrée, si elle vient de naître.
    QTimer::singleShot(0, this, [this, menu, x, y] {
        if (!menu || !hote_->isVisible() || menu->isEmpty()) return;
        const QPointF ou = ou_ ? ou_(x, y) : QPointF(x, hote_->height() - y);
        if (!(ou.x() >= 0) || !(ou.y() >= 0) || ou.x() > hote_->width() ||
            ou.y() > hote_->height())
            return;
        menu->popup(hote_->mapToGlobal(QPoint((int)ou.x(), (int)ou.y())));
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
