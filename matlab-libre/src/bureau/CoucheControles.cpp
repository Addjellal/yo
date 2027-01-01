// CoucheControles.cpp — les uicontrol d'une figure en vrais widgets Qt.
#include "CoucheControles.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleOptionGroupBox>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <utility>

#include "VueFigure.h"
#include "TableauApp.h"
#include "WidgetsApp.h"

using namespace matlibre;

namespace {

// La plage d'un curseur Qt : le curseur de MATLAB est continu, on le
// découpe en dix mille pas.
const int PAS_CURSEUR = 10000;

// Les couleurs d'une figure à contrôles sont celles d'un document, non
// celles du bureau : un fond gris clair et un texte noir, comme MATLAB, que
// le thème du bureau ne change pas.
QColor couleurDe(const std::string& hex, const QColor& defaut) {
    if (hex.empty()) return defaut;
    QColor c(QString::fromStdString(hex));
    return c.isValid() ? c : defaut;
}

bool estChamp(GenreControle g) {
    return g == GenreControle::Saisie || g == GenreControle::Liste;
}

bool multiligne(const Controle& c) { return c.maximum - c.minimum > 1; }

double valeurPremiere(const Controle& c) {
    return c.valeur.empty() ? c.minimum : c.valeur[0];
}

bool coche(const Controle& c) {
    return c.valeur.size() == 1 && c.valeur[0] == c.maximum;
}

Qt::Alignment alignementDe(const Controle& c) {
    if (c.alignement == "left") return Qt::AlignLeft;
    if (c.alignement == "right") return Qt::AlignRight;
    return Qt::AlignHCenter;
}

}  // namespace

CoucheControles::CoucheControles(QWidget* hote, QObject* parent)
    : QObject(parent), hote_(hote), guetteur_(new GuetteurClicDroit(this)) {
    hote_->installEventFilter(this);
    hote_->installEventFilter(guetteur_);
}

QWidget* CoucheControles::widget(int identifiant) const {
    auto e = entrees_.find(identifiant);
    return e == entrees_.end() ? nullptr : e->second.widget.data();
}

QWidget* CoucheControles::parentDe(const Controle& c) const {
    if (c.parent == 0) return hote_;
    auto p = entrees_.find(c.parent);
    return p == entrees_.end() ? nullptr : p->second.widget.data();
}

QWidget* CoucheControles::creer(const Controle& c, QWidget* parent) {
    QWidget* w = nullptr;
    // Un panneau d'application se peint lui-même : Position y compte
    // autrement que dans le QGroupBox des figures.
    if (application_ && (c.genre == GenreControle::Panneau ||
                         c.genre == GenreControle::GroupeBoutons)) {
        w = new PanneauApp(parent);
        w->setObjectName(QStringLiteral("uicontrol_%1").arg(c.identifiant));
        return w;
    }
    if (estComposantApp(c.genre)) {
        w = creerApp(c, parent);
        w->setObjectName(QStringLiteral("uicontrol_%1").arg(c.identifiant));
        if (qobject_cast<QAbstractButton*>(w)) w->setFocusPolicy(Qt::StrongFocus);
        return w;
    }
    switch (c.genre) {
        case GenreControle::Bouton: w = new QPushButton(parent); break;
        case GenreControle::Bascule: {
            auto* b = new QPushButton(parent);
            b->setCheckable(true);
            w = b;
            break;
        }
        case GenreControle::Radio: {
            auto* r = new QRadioButton(parent);
            // Hors d'un groupe, une radio de MATLAB se coche et se décoche
            // seule : Qt les rendrait exclusives entre sœurs.
            r->setAutoExclusive(false);
            w = r;
            break;
        }
        case GenreControle::Case: w = new QCheckBox(parent); break;
        case GenreControle::Saisie:
            if (multiligne(c)) w = new QPlainTextEdit(parent);
            else w = new QLineEdit(parent);
            break;
        case GenreControle::Texte: {
            // La jauge d'une barre d'attente.
            if (c.jauge >= 0) {
                auto* b = new QProgressBar(parent);
                b->setRange(0, 1000);
                b->setTextVisible(false);
                w = b;
                break;
            }
            auto* l = new QLabel(parent);
            l->setWordWrap(true);
            w = l;
            break;
        }
        case GenreControle::Curseur: {
            auto* s = new QScrollBar(parent);
            s->setRange(0, PAS_CURSEUR);
            w = s;
            break;
        }
        case GenreControle::Liste: w = new QListWidget(parent); break;
        case GenreControle::Menu: w = new QComboBox(parent); break;
        case GenreControle::Cadre: {
            auto* f = new QFrame(parent);
            f->setFrameShape(QFrame::Box);
            f->setFrameShadow(QFrame::Sunken);
            w = f;
            break;
        }
        case GenreControle::Panneau:
        case GenreControle::GroupeBoutons:
            w = new QGroupBox(parent);
            // Ses enfants se replacent quand il change de taille.
            w->installEventFilter(this);
            break;
        default: w = new QWidget(parent); break;
    }
    w->setObjectName(QStringLiteral("uicontrol_%1").arg(c.identifiant));
    // Un bouton garde le regard qu'on lui donne en cliquant : le champ qu'on
    // quitte valide son texte avant que le rappel du bouton ne le lise.
    if (qobject_cast<QAbstractButton*>(w)) w->setFocusPolicy(Qt::StrongFocus);
    brancher(c.identifiant, w, c.genre);
    return w;
}

void CoucheControles::envoyerValeur(int identifiant, const std::vector<double>& valeur,
                                    bool doubleClic, bool enCours) {
    EvenementControle e;
    e.figure = figure_;
    e.controle = identifiant;
    e.aValeur = true;
    e.valeur = valeur;
    e.doubleClic = doubleClic;
    e.enCours = enCours;
    emit evenement(e);
}

void CoucheControles::envoyerTexte(int identifiant) {
    auto it = entrees_.find(identifiant);
    if (it == entrees_.end() || !it->second.widget) return;
    Entree& e = it->second;
    EvenementControle ev;
    ev.figure = figure_;
    ev.controle = identifiant;
    ev.aTexte = true;
    QString texte;
    if (auto* l = qobject_cast<QLineEdit*>(e.widget)) texte = l->text();
    else if (auto* p = qobject_cast<QPlainTextEdit*>(e.widget)) texte = p->toPlainText();
    else if (auto* m = qobject_cast<QComboBox*>(e.widget)) texte = m->currentText();
    else if (auto* t = qobject_cast<ToupieApp*>(e.widget)) texte = t->champ()->text();
    for (const QString& ligne : texte.split(QLatin1Char('\n')))
        ev.texte.push_back(ligne.toStdString());
    e.modifie = false;
    // Le texte validé est celui que le programme connaîtra : la vue est à
    // jour de ce qu'elle montre. (Celui d'un composant d'application peut
    // être refusé, ou reformaté : le modèle répondra.)
    if (!estComposantApp(e.modele.genre)) e.modele.chaine = ev.texte;
    emit evenement(ev);
}

// Seuls les signaux de l'utilisateur sont branchés : un « set » du
// programme ne lance pas Callback dans MATLAB, et les écritures de la vue
// se font sous QSignalBlocker.
void CoucheControles::brancher(int id, QWidget* w, GenreControle genre) {
    auto modele = [this, id]() -> const Controle* {
        auto e = entrees_.find(id);
        return e == entrees_.end() ? nullptr : &e->second.modele;
    };
    switch (genre) {
        case GenreControle::Bouton:
            connect(static_cast<QPushButton*>(w), &QPushButton::clicked, this, [this, id] {
                EvenementControle e;
                e.figure = figure_;
                e.controle = id;
                emit evenement(e);
            });
            break;
        case GenreControle::Bascule:
        case GenreControle::Radio:
        case GenreControle::Case:
            connect(static_cast<QAbstractButton*>(w), &QAbstractButton::clicked, this,
                    [this, id, modele](bool etat) {
                        const Controle* c = modele();
                        if (!c) return;
                        envoyerValeur(id, {etat ? c->maximum : c->minimum});
                    });
            break;
        case GenreControle::Saisie:
            if (auto* l = qobject_cast<QLineEdit*>(w)) {
                connect(l, &QLineEdit::textEdited, this, [this, id] {
                    auto e = entrees_.find(id);
                    if (e != entrees_.end()) e->second.modifie = true;
                });
                // Entrée valide toujours ; quitter le champ, seulement s'il a
                // changé — editingFinished suit returnPressed, une fois suffit.
                connect(l, &QLineEdit::returnPressed, this, [this, id] { envoyerTexte(id); });
                connect(l, &QLineEdit::editingFinished, this, [this, id] {
                    auto e = entrees_.find(id);
                    if (e != entrees_.end() && e->second.modifie) envoyerTexte(id);
                });
            } else if (auto* p = qobject_cast<QPlainTextEdit*>(w)) {
                connect(p, &QPlainTextEdit::textChanged, this, [this, id] {
                    auto e = entrees_.find(id);
                    if (e != entrees_.end()) e->second.modifie = true;
                });
                p->installEventFilter(this);
            }
            break;
        case GenreControle::Curseur: {
            auto* s = static_cast<QScrollBar*>(w);
            auto envoyer = [this, id, s, modele] {
                const Controle* c = modele();
                if (!c) return;
                const double v =
                    c->minimum + (c->maximum - c->minimum) * s->value() / (double)PAS_CURSEUR;
                envoyerValeur(id, {v});
            };
            // Pendant qu'on le tire, le curseur suit la souris sans rappel ;
            // le rappel part quand on le lâche, ou à chaque pas (flèches,
            // gouttière, clavier).
            connect(s, &QScrollBar::valueChanged, this, [s, envoyer] {
                if (!s->isSliderDown()) envoyer();
            });
            connect(s, &QScrollBar::sliderReleased, this, envoyer);
            break;
        }
        case GenreControle::Liste: {
            auto* l = static_cast<QListWidget*>(w);
            auto choisis = [l] {
                std::vector<double> v;
                for (const QModelIndex& i : l->selectionModel()->selectedIndexes())
                    v.push_back(i.row() + 1);
                std::sort(v.begin(), v.end());
                return v;
            };
            // MATLAB lance le rappel à chaque clic, même sur l'élément déjà
            // choisi : la sélection qui change l'envoie, et le clic qui ne
            // change rien aussi — une seule fois par clic.
            auto envoye = std::make_shared<bool>(false);
            connect(l, &QListWidget::itemSelectionChanged, this, [this, id, choisis, envoye] {
                *envoye = true;
                envoyerValeur(id, choisis());
            });
            connect(l, &QListWidget::itemClicked, this, [this, id, choisis, envoye] {
                if (!*envoye) envoyerValeur(id, choisis());
                *envoye = false;
            });
            // Le double-clic : le rappel repart avec SelectionType 'open'.
            connect(l, &QListWidget::itemDoubleClicked, this,
                    [this, id, choisis] { envoyerValeur(id, choisis(), true); });
            break;
        }
        case GenreControle::Menu:
            connect(static_cast<QComboBox*>(w), qOverload<int>(&QComboBox::activated), this,
                    [this, id](int index) { envoyerValeur(id, {(double)index + 1}); });
            break;
        default:
            break;
    }
}

bool CoucheControles::manipule(const Entree& e) const {
    if (!e.widget) return false;
    if (auto* s = qobject_cast<QScrollBar*>(e.widget)) return s->isSliderDown();
    if (auto* s = qobject_cast<CurseurApp*>(e.widget)) return s->tenu();
    if (auto* m = qobject_cast<MoletteApp*>(e.widget)) return m->tenu();
    if (auto* a = qobject_cast<ArbreApp*>(e.widget)) return a->enEdition();
    if (auto* t = qobject_cast<TableauApp*>(e.widget)) return t->enEdition();
    if (estComposantApp(e.modele.genre)) return e.modifie;
    if (estChamp(e.modele.genre) && e.modele.genre == GenreControle::Saisie)
        return e.widget->hasFocus() && e.modifie;
    return false;
}

void CoucheControles::poserValeurs(Entree& e) {
    const Controle& c = e.modele;
    QWidget* w = e.widget;
    const QSignalBlocker bloque(w);
    if (estComposantApp(c.genre) || qobject_cast<PanneauApp*>(w)) {
        poserValeursApp(e);
        e.revisionVue = c.revision;
        return;
    }
    const QString premier = c.chaine.empty() ? QString() : QString::fromStdString(c.chaine[0]);
    switch (c.genre) {
        case GenreControle::Bouton:
            static_cast<QPushButton*>(w)->setText(premier);
            break;
        case GenreControle::Bascule:
        case GenreControle::Radio:
        case GenreControle::Case: {
            auto* b = static_cast<QAbstractButton*>(w);
            b->setText(premier);
            b->setChecked(coche(c));
            break;
        }
        case GenreControle::Saisie: {
            QStringList lignes;
            for (const auto& l : c.chaine) lignes << QString::fromStdString(l);
            if (auto* l = qobject_cast<QLineEdit*>(w)) l->setText(lignes.join(QString()));
            else if (auto* p = qobject_cast<QPlainTextEdit*>(w))
                p->setPlainText(lignes.join(QLatin1Char('\n')));
            e.modifie = false;
            break;
        }
        case GenreControle::Texte: {
            if (auto* b = qobject_cast<QProgressBar*>(w)) {
                b->setValue((int)std::lround(std::min(1.0, std::max(0.0, c.jauge)) * 1000));
                break;
            }
            auto* label = static_cast<QLabel*>(w);
            if (!c.icone.empty()) {
                // L'icône d'une boîte standard, celle du système.
                const QStyle::StandardPixmap genre =
                    c.icone == "error"  ? QStyle::SP_MessageBoxCritical
                    : c.icone == "warn" ? QStyle::SP_MessageBoxWarning
                                        : QStyle::SP_MessageBoxInformation;
                label->setPixmap(label->style()->standardIcon(genre).pixmap(32, 32));
                break;
            }
            QStringList lignes;
            for (const auto& l : c.chaine) lignes << QString::fromStdString(l);
            label->setText(lignes.join(QLatin1Char('\n')));
            break;
        }
        case GenreControle::Curseur: {
            auto* s = static_cast<QScrollBar*>(w);
            const double etendue = c.maximum - c.minimum;
            double t = etendue > 0 ? (valeurPremiere(c) - c.minimum) / etendue : 0;
            t = std::min(1.0, std::max(0.0, t));
            s->setSingleStep(std::max(1, (int)std::lround(c.pasPetit * PAS_CURSEUR)));
            s->setPageStep(std::max(1, (int)std::lround(c.pasGrand * PAS_CURSEUR)));
            s->setValue((int)std::lround(t * PAS_CURSEUR));
            break;
        }
        case GenreControle::Liste: {
            auto* l = static_cast<QListWidget*>(w);
            l->clear();
            for (const auto& item : c.chaine) l->addItem(QString::fromStdString(item));
            l->setSelectionMode(multiligne(c) ? QAbstractItemView::ExtendedSelection
                                              : QAbstractItemView::SingleSelection);
            for (double v : c.valeur) {
                const int rang = (int)v - 1;
                if (rang >= 0 && rang < l->count()) l->item(rang)->setSelected(true);
            }
            break;
        }
        case GenreControle::Menu: {
            auto* m = static_cast<QComboBox*>(w);
            m->clear();
            for (const auto& item : c.chaine) m->addItem(QString::fromStdString(item));
            const int rang = (int)valeurPremiere(c) - 1;
            if (rang >= 0 && rang < m->count()) m->setCurrentIndex(rang);
            break;
        }
        case GenreControle::Panneau:
        case GenreControle::GroupeBoutons:
            static_cast<QGroupBox*>(w)->setTitle(QString::fromStdString(c.titre));
            break;
        default: break;
    }
    e.revisionVue = c.revision;
}

void CoucheControles::poserApparence(Entree& e) {
    const Controle& c = e.modele;
    QWidget* w = e.widget;
    if (estComposantApp(c.genre) || qobject_cast<PanneauApp*>(w)) {
        poserApparenceApp(e);
        return;
    }
    QFont police = w->font();
    police.setPointSizeF(c.taillePolice > 0 ? c.taillePolice : 8);
    police.setBold(c.graisse == "bold");
    w->setFont(police);
    QPalette p = w->palette();
    const QColor fond = couleurDe(c.couleurFond, QColor(240, 240, 240));
    const QColor texte = couleurDe(c.couleurTexte, Qt::black);
    p.setColor(QPalette::Window, fond);
    p.setColor(QPalette::Button, fond);
    p.setColor(QPalette::WindowText, texte);
    p.setColor(QPalette::ButtonText, texte);
    p.setColor(QPalette::Text, texte);
    // Un champ et une liste gardent un fond blanc, sauf couleur donnée.
    p.setColor(QPalette::Base, couleurDe(c.couleurFond, Qt::white));
    w->setPalette(p);
    if (c.genre == GenreControle::Texte || c.genre == GenreControle::Case ||
        c.genre == GenreControle::Radio || c.genre == GenreControle::Cadre ||
        c.genre == GenreControle::Panneau || c.genre == GenreControle::GroupeBoutons)
        w->setAutoFillBackground(true);
    if (auto* l = qobject_cast<QLabel*>(w)) l->setAlignment(alignementDe(c) | Qt::AlignTop);
    if (auto* l = qobject_cast<QLineEdit*>(w)) l->setAlignment(alignementDe(c));
    w->setToolTip(QString::fromStdString(c.infobulle));
    // Enable : 'off' grise ; 'inactive' garde l'aspect et avale les gestes.
    w->setEnabled(c.actif != "off");
    if (c.actif == "inactive") {
        if (!inactifs_.contains(w)) {
            inactifs_.insert(w);
            w->installEventFilter(this);
            for (QObject* enfant : w->findChildren<QWidget*>()) {
                inactifs_.insert(enfant);
                enfant->installEventFilter(this);
            }
        }
        if (w->hasFocus()) w->clearFocus();
        w->setFocusPolicy(Qt::NoFocus);
    } else if (inactifs_.contains(w)) {
        inactifs_.remove(w);
        for (QObject* enfant : w->findChildren<QWidget*>()) inactifs_.remove(enfant);
        w->setFocusPolicy(Qt::StrongFocus);
    }
    w->setHidden(!c.visible);
}

QRect CoucheControles::zoneInterieure(QWidget* conteneur) const {
    if (auto* g = qobject_cast<QGroupBox*>(conteneur)) {
        QStyleOptionGroupBox option;
        option.initFrom(g);
        option.text = g->title();
        option.lineWidth = 1;
        option.subControls = QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel;
        option.features = QStyleOptionFrame::None;
        return g->style()->subControlRect(QStyle::CC_GroupBox, &option,
                                          QStyle::SC_GroupBoxContents, g);
    }
    return conteneur->rect();
}

// Les géométries, des parents vers les enfants : la position d'un contrôle
// se compte depuis le coin bas-gauche de la zone intérieure de son parent.
void CoucheControles::disposer() {
    if (application_) {
        disposerApp();
        placerVuesConteneurs();
        return;
    }
    std::vector<int> ordre;
    std::set<int> places;
    std::size_t avant = 0;
    do {
        avant = places.size();
        for (const auto& kv : entrees_) {
            if (places.count(kv.first)) continue;
            const int parent = kv.second.modele.parent;
            if (parent == 0 || places.count(parent) || !entrees_.count(parent)) {
                ordre.push_back(kv.first);
                places.insert(kv.first);
            }
        }
    } while (places.size() != avant);
    for (int id : ordre) {
        Entree& e = entrees_[id];
        if (!e.widget) continue;
        QWidget* parent = e.widget->parentWidget();
        if (!parent) continue;
        auto p = entrees_.find(e.modele.parent);
        if (e.modele.genre == GenreControle::AppOnglet && p != entrees_.end()) {
            // La page d'un groupe d'onglets le remplit, sous sa barre.
            const RectangleApp z =
                zoneConteneur(p->second.modele, parent->width(), parent->height());
            e.widget->setGeometry((int)std::lround(z.x),
                                  (int)std::lround(parent->height() - z.y - z.hauteur),
                                  (int)std::lround(z.largeur), (int)std::lround(z.hauteur));
            e.widget->setHidden(p->second.modele.selection != id);
            continue;
        }
        const QRect zone = zoneInterieure(parent);
        double r[4];
        positionPixels(e.modele, zone.width(), zone.height(), r);
        const int x = zone.left() + (int)std::lround(r[0]);
        const int hauteur = std::max(1, (int)std::lround(r[3]));
        const int y = zone.top() + zone.height() - (int)std::lround(r[1]) - hauteur;
        e.widget->setGeometry(x, y, std::max(1, (int)std::lround(r[2])), hauteur);
        if (estComposantApp(e.modele.genre)) {
            e.widget->setHidden(!e.modele.visible);
            poserOngletsApp(e);
        }
        if (auto* s = qobject_cast<QScrollBar*>(e.widget)) {
            // Plus haut que large : un curseur vertical, le minimum en bas.
            const bool vertical = r[3] > r[2];
            s->setOrientation(vertical ? Qt::Vertical : Qt::Horizontal);
            s->setInvertedAppearance(vertical);
            s->setInvertedControls(vertical);
        }
    }
    placerVuesConteneurs();
}

void CoucheControles::placerVuesConteneurs() {
    for (auto& kv : vuesConteneurs_) {
        auto e = entrees_.find(kv.first);
        if (!kv.second || e == entrees_.end() || !e->second.widget) continue;
        QWidget* w = e->second.widget;
        QRect zone = zoneInterieure(w);
        if (application_) {
            const RectangleApp z = zoneConteneur(e->second.modele, w->width(), w->height());
            zone = QRectF(z.x, w->height() - z.y - z.hauteur, z.largeur, z.hauteur).toRect();
        }
        kv.second->setGeometry(zone);
    }
}

void CoucheControles::poserAxesConteneurs(const Figure& figure) {
    std::map<int, std::vector<std::shared_ptr<Axes>>> portes;
    int courant = -1, conteneurCourant = 0;
    for (std::size_t k = 0; k < figure.axes.size(); ++k) {
        const auto& a = figure.axes[k];
        if (!a || a->application || a->conteneur == 0) continue;
        auto& siens = portes[a->conteneur];
        if ((int)k == figure.axeCourant) {
            courant = (int)siens.size();
            conteneurCourant = a->conteneur;
        }
        // Dans cette vue, l'axe se compte depuis ses bords.
        siens.push_back(std::make_shared<Axes>(*a));
        siens.back()->conteneur = 0;
    }
    // Une disposition en tuiles ou un titre commun se montre, même sans axe.
    for (const auto& c : matlibre::tousLesCadres(figure))
        if (c->cadre && c->conteneur != 0) portes[c->conteneur];
    for (auto it = vuesConteneurs_.begin(); it != vuesConteneurs_.end();) {
        if (it->second && portes.count(it->first)) {
            ++it;
            continue;
        }
        if (it->second) it->second->deleteLater();
        it = vuesConteneurs_.erase(it);
    }
    for (auto& kv : portes) {
        auto e = entrees_.find(kv.first);
        if (e == entrees_.end() || !e->second.widget) continue;
        auto& vue = vuesConteneurs_[kv.first];
        if (!vue) {
            vue = new VueFigure(e->second.widget);
            vue->setMinimumSize(0, 0);
            vue->setObjectName(QStringLiteral("axes_%1").arg(kv.first));
            vue->installEventFilter(guetteur_);
            emit vueCreee(vue);
            vue->show();
        } else if (vue->parentWidget() != e->second.widget) {
            // Le panneau a changé de parent : son widget est neuf, l'ancien
            // emporterait la vue avec lui.
            vue->setParent(e->second.widget);
            vue->show();
        }
        vue->lower();
        FigureCopiee seule;
        seule.numero = figure.numero;
        seule.contenu = true;
        seule.figure = figure;
        matlibre::garderCadresDe(seule.figure, kv.first);
        seule.figure.controles.clear();
        seule.figure.axes = kv.second;
        seule.figure.axeCourant = kv.first == conteneurCourant ? courant : 0;
        seule.figure.couleur = fondDe(e->second.modele, figure.couleur);
        vue->definirFigure(seule);
    }
    placerVuesConteneurs();
}

// Les menus et les barres d'outils sont dans la fenêtre, autour de la zone de
// dessin (MenusFigure, BarresFigure).
static bool horsDeLaZone(GenreControle g) {
    return g == GenreControle::AppMenu || g == GenreControle::AppContexte ||
           g == GenreControle::AppBarre || g == GenreControle::AppOutil ||
           g == GenreControle::AppOutilBascule;
}

void CoucheControles::appliquer(const Figure& figure) {
    figure_ = figure.numero;
    application_ = figure.application;
    defilementFigure_ = figure.defilement;
    std::set<int> presents;
    noeuds_.clear();
    for (const auto& c : figure.controles) {
        if (c.genre == GenreControle::AppNoeud) noeuds_.push_back(c);
        else if (!horsDeLaZone(c.genre))
            presents.insert(c.identifiant);
    }
    // Ce que le programme a supprimé.
    for (auto it = entrees_.begin(); it != entrees_.end();) {
        if (!presents.count(it->first)) {
            oublier(it->second.widget);
            if (it->second.widget) it->second.widget->deleteLater();
            glisses_.erase(it->first);
            it = entrees_.erase(it);
        } else {
            ++it;
        }
    }
    // Un contrôle dont le style ou le parent a changé est recréé, et avec
    // lui ses descendants, dont les widgets meurent avec le sien. Une entrée
    // dont le widget a disparu se recrée aussi.
    std::set<int> aRecreer;
    for (const auto& c : figure.controles) {
        auto it = entrees_.find(c.identifiant);
        if (it == entrees_.end()) continue;
        if (!it->second.widget || it->second.modele.genre != c.genre ||
            it->second.modele.parent != c.parent ||
            (it->second.modele.jauge >= 0) != (c.jauge >= 0) ||
            (c.genre == GenreControle::Saisie &&
             multiligne(c) != multiligne(it->second.modele)))
            aRecreer.insert(c.identifiant);
    }
    for (bool ajout = true; ajout;) {
        ajout = false;
        for (const auto& c : figure.controles)
            if (!aRecreer.count(c.identifiant) && aRecreer.count(c.parent)) {
                aRecreer.insert(c.identifiant);
                ajout = true;
            }
    }
    for (int id : aRecreer) {
        auto it = entrees_.find(id);
        if (it == entrees_.end()) continue;
        oublier(it->second.widget);
        if (it->second.widget) it->second.widget->deleteLater();
        glisses_.erase(id);
        entrees_.erase(it);
    }
    // Création et mise à jour, dans l'ordre de création : le dernier créé
    // est dessus. Un parent créé plus tard que son enfant (Parent changé)
    // est attendu par un second tour.
    std::set<int> faits;
    std::size_t avant = 0;
    do {
        avant = faits.size();
        for (const auto& c : figure.controles) {
            if (faits.count(c.identifiant) || !presents.count(c.identifiant)) continue;
            QWidget* parent = parentDe(c);
            if (!parent) continue;
            auto it = entrees_.find(c.identifiant);
            if (it == entrees_.end()) {
                Entree e;
                e.modele = c;
                e.widget = creer(c, parent);
                it = entrees_.emplace(c.identifiant, e).first;
                poserValeurs(it->second);
                it->second.widget->show();
            } else {
                Entree& e = it->second;
                // Une figure partie avant ce que suivreProgres a déjà montré.
                if (estProgres(c) && c.revision < e.modele.revision) {
                    faits.insert(c.identifiant);
                    it->second.widget->raise();
                    continue;
                }
                const std::uint64_t vue = e.revisionVue;
                const bool enMain = manipule(e);
                const std::vector<std::string> texteVu = e.modele.chaine;
                e.modele = c;
                if (enMain) {
                    // Sous les doigts de l'utilisateur : on garde ce qu'il
                    // montre, et la révision vue.
                    if (c.genre == GenreControle::Saisie) e.modele.chaine = texteVu;
                    if (estComposantApp(c.genre)) {
                        // Sa couleur, Enable... suivent ; sa valeur attend.
                        poserApparence(e);
                        guetter(e);
                        faits.insert(c.identifiant);
                        it->second.widget->raise();
                        continue;
                    }
                    e.revisionVue = vue;
                } else if (c.revision != vue) {
                    poserValeurs(e);
                }
            }
            poserApparence(it->second);
            guetter(it->second);
            it->second.widget->raise();
            faits.insert(c.identifiant);
        }
    } while (faits.size() != avant && faits.size() < figure.controles.size());
    disposer();
    if (application_)
        for (auto& kv : entrees_) suivreDefilement(kv.second);
    poserAxesApp(figure);
    poserAxesConteneurs(figure);
    rendreFocus();
}

void CoucheControles::suivreProgres(const Controle& c) {
    const auto e = entrees_.find(c.identifiant);
    if (e == entrees_.end() || !e->second.widget || !estProgres(e->second.modele) ||
        c.revision <= e->second.modele.revision)
        return;
    e->second.modele = c;
    poserValeurs(e->second);
    static_cast<BoiteApp*>(e->second.widget.data())->placer();
}

bool CoucheControles::boiteOuverte() const {
    return std::any_of(entrees_.begin(), entrees_.end(), [](const auto& kv) {
        const Entree& e = kv.second;
        return e.modele.genre == GenreControle::AppDialogue && e.modele.app.modale &&
               e.widget && !e.widget->isHidden();
    });
}

void CoucheControles::rendreFocus() {
    if (!focusAttendu_ || boiteOuverte()) return;
    donnerFocus(std::exchange(focusAttendu_, 0));
}

void CoucheControles::donnerFocus(int controle) {
    if (boiteOuverte()) {
        focusAttendu_ = controle;
        return;
    }
    const auto e = entrees_.find(controle);
    if (e != entrees_.end() && e->second.widget)
        e->second.widget->setFocus(Qt::OtherFocusReason);
}

// Un widget qui s'en va sort de la liste des inactifs, ses enfants avec
// lui : une adresse rendue au tas ne doit pas avaler les gestes d'un autre.
void CoucheControles::oublier(QWidget* w) {
    if (!w) return;
    inactifs_.remove(w);
    for (QObject* enfant : w->findChildren<QObject*>()) inactifs_.remove(enfant);
}

bool CoucheControles::eventFilter(QObject* objet, QEvent* evenement) {
    const QEvent::Type t = evenement->type();
    if (objet == hote_ && t == QEvent::Resize) {
        disposer();
        return false;
    }
    if (inactifs_.contains(objet)) {
        switch (t) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::MouseMove:
            case QEvent::Wheel:
            case QEvent::KeyPress:
            case QEvent::KeyRelease:
                return true;
            default:
                break;
        }
    }
    if (t == QEvent::Wheel && rouler(objet, *static_cast<QWheelEvent*>(evenement))) {
        evenement->accept();   // sinon elle remonterait encore
        return true;
    }
    if (t == QEvent::FocusIn) foyerNombre(objet, true);
    if (t == QEvent::FocusOut) {
        foyerNombre(objet, false);
        if (auto* p = qobject_cast<QPlainTextEdit*>(objet)) {
            for (auto& kv : entrees_)
                if (kv.second.widget == p && kv.second.modifie) envoyerTexte(kv.first);
        }
    }
    if (t == QEvent::Resize && qobject_cast<QGroupBox*>(objet)) disposer();
    return false;
}
