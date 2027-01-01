// CoucheApp.cpp — les composants d'une fenêtre « uifigure » en widgets : ce
// que CoucheControles fait pour les genres App (Graphique.h).
//
// La place de chacun vient de disposerControles (Controles.h), la même
// fonction qui répond à « b.Position » : une grille se range donc pareil à
// l'écran et dans le modèle.
#include <QCheckBox>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTabBar>
#include <QTableWidget>
#include <QTimer>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

#include "ChampDate.h"
#include "CoucheControles.h"
#include "CouleurApp.h"
#include "ImagesApp.h"
#include "PinceauStyle.h"
#include "ProgresApp.h"
#include "TableauApp.h"
#include "VueFigure.h"
#include "WidgetsApp.h"

using namespace matlibre;

namespace {

const QColor FOND_APP(245, 245, 245);

QString lignesDe(const Controle& c) {
    QStringList lignes;
    for (const auto& l : c.chaine) lignes << QString::fromStdString(l);
    return lignes.join(QLatin1Char('\n'));
}

// Un bouton de Qt lit « & » comme un raccourci ; MATLAB l'écrit.
QString sansRaccourci(QString t) { return t.replace(QLatin1Char('&'), QStringLiteral("&&")); }

Qt::Alignment alignement(const Controle& c) {
    Qt::Alignment a = c.alignement == "left"    ? Qt::AlignLeft
                      : c.alignement == "right" ? Qt::AlignRight
                                                : Qt::AlignHCenter;
    const std::string& v = c.app.alignementVertical;
    return a | (v == "top" ? Qt::AlignTop : v == "bottom" ? Qt::AlignBottom : Qt::AlignVCenter);
}

// Le nombre tel qu'on le corrige : tous ses chiffres, sans le texte du
// format (page NumericEditField : « 10 MS/s » devient « 10 » quand on
// clique dans le champ).
QString nombreNu(const Controle& c) {
    return c.valeur.empty() ? QString() : QString::number(c.valeur[0], 'g', 15);
}

std::size_t presentes(const Controle& c) {
    return c.app.presents < 0 ? c.chaine.size()
                              : std::min(c.chaine.size(), (std::size_t)c.app.presents);
}

}  // namespace

QWidget* CoucheControles::creerApp(const Controle& c, QWidget* parent) {
    const int id = c.identifiant;
    auto ici = [this, id]() -> Entree* {
        auto e = entrees_.find(id);
        return e == entrees_.end() ? nullptr : &e->second;
    };
    auto modifie = [ici] {
        if (Entree* e = ici()) e->modifie = true;
    };
    auto valider = [this, ici, id] {
        Entree* e = ici();
        if (e && e->modifie) envoyerTexte(id);
    };
    switch (c.genre) {
        case GenreControle::AppBouton: {
            auto* b = new QPushButton(parent);
            connect(b, &QPushButton::clicked, this, [this, id] {
                EvenementControle e;
                e.figure = figure_;
                e.controle = id;
                emit evenement(e);
            });
            return b;
        }
        case GenreControle::AppBascule:
        case GenreControle::AppBoutonBascule:
        case GenreControle::AppCase:
        case GenreControle::AppRadio: {
            QAbstractButton* b;
            if (c.genre == GenreControle::AppCase) b = new QCheckBox(parent);
            else if (c.genre == GenreControle::AppRadio) b = new QRadioButton(parent);
            else b = new QPushButton(parent);
            b->setCheckable(true);
            b->setAutoExclusive(false);   // le modèle tient le groupe
            connect(b, &QAbstractButton::clicked, this,
                    [this, id](bool etat) { envoyerValeur(id, {etat ? 1.0 : 0.0}); });
            return b;
        }
        case GenreControle::AppEtiquette: return new QLabel(parent);
        case GenreControle::AppSaisie:
        case GenreControle::AppNombre: {
            auto* l = new QLineEdit(parent);
            const bool texte = c.genre == GenreControle::AppSaisie;
            connect(l, &QLineEdit::textEdited, this, [this, id, modifie, texte](const QString& t) {
                modifie();
                if (texte) envoyerPassage(id, t);
            });
            connect(l, &QLineEdit::editingFinished, this, valider);
            if (!texte) l->installEventFilter(this);
            return l;
        }
        case GenreControle::AppToupie: {
            auto* t = new ToupieApp(parent);
            connect(t->champ(), &QLineEdit::textEdited, this, modifie);
            connect(t, &ToupieApp::pas, this, [this, id, modifie](double v) {
                modifie();
                envoyerValeur(id, {v}, false, true);
            });
            // « when the user changes focus or presses the Enter key » (page
            // Spinner, ValueChangedFcn), que la valeur soit tapée ou prise
            // aux flèches.
            connect(t, &ToupieApp::editingFinished, this, valider);
            t->installEventFilter(this);
            return t;
        }
        case GenreControle::AppZoneTexte: {
            auto* z = new QPlainTextEdit(parent);
            z->setTabChangesFocus(true);   // Tab valide (page TextArea)
            connect(z, &QPlainTextEdit::textChanged, this, [this, id, modifie, z] {
                modifie();
                envoyerPassage(id, z->toPlainText());
            });
            z->installEventFilter(this);
            return z;
        }
        case GenreControle::AppDeroulante: {
            auto* m = new QComboBox(parent);
            m->setInsertPolicy(QComboBox::NoInsert);
            m->setItemDelegate(new PinceauStyle(m, false));
            connect(m, qOverload<int>(&QComboBox::activated), this, [this, id, ici](int rang) {
                if (Entree* e = ici()) e->modifie = false;
                envoyerValeur(id, {(double)rang + 1});
            });
            return m;
        }
        case GenreControle::AppListe: {
            auto* l = new QListWidget(parent);
            l->setItemDelegate(new PinceauStyle(l, false));
            connect(l, &QListWidget::itemSelectionChanged, this, [this, id, l] {
                std::vector<double> v;
                for (const QModelIndex& i : l->selectionModel()->selectedIndexes())
                    v.push_back(i.row() + 1);
                std::sort(v.begin(), v.end());
                envoyerValeur(id, v);
            });
            return l;
        }
        case GenreControle::AppCurseur: {
            auto* s = new CurseurApp(parent);
            connect(s, &CurseurApp::change, this,
                    [this, id](const std::vector<double>& v, bool enCours) {
                        envoyerValeur(id, v, false, enCours);
                    });
            return s;
        }
        case GenreControle::AppMolette:
        case GenreControle::AppSelecteur: {
            auto* m = new MoletteApp(parent);
            connect(m, &MoletteApp::change, this, [this, id](double v, bool enCours) {
                envoyerValeur(id, {v}, false, enCours);
            });
            return m;
        }
        case GenreControle::AppInterrupteur: {
            auto* i = new InterrupteurApp(parent);
            connect(i, &InterrupteurApp::bascule, this,
                    [this, id](int rang) { envoyerValeur(id, {(double)rang}); });
            return i;
        }
        case GenreControle::AppOnglets: {
            auto* o = new OngletsApp(parent);
            connect(o, &OngletsApp::choisi, this,
                    [this, id](int onglet) { envoyerValeur(id, {(double)onglet}); });
            return o;
        }
        case GenreControle::AppAxes: {
            auto* v = new VueFigure(parent);
            v->setMinimumSize(0, 0);   // sa taille est celle de Position
            emit vueCreee(v);
            return v;
        }
        case GenreControle::AppJauge: return new CadranApp(parent);
        case GenreControle::AppVoyant: return new VoyantApp(parent);
        case GenreControle::AppTableau: {
            auto* t = new TableauApp(parent);
            connect(t, &TableauApp::tape, this, [this, id](int i, int j, const QString& texte) {
                envoyerAction(id, "edit", 0, {(double)i, (double)j}, texte);
            });
            connect(t, &TableauApp::coche, this, [this, id](int i, int j, bool etat) {
                envoyerAction(id, "edit", 0, {(double)i, (double)j, etat ? 1.0 : 0.0});
            });
            connect(t, &TableauApp::choisies, this, [this, id](const std::vector<double>& s) {
                envoyerAction(id, "cells", 0, s);
            });
            connect(t, &TableauApp::triee, this,
                    [this, id](int j) { envoyerAction(id, "sort", 0, {(double)j}); });
            connect(t, &TableauApp::deplacee, this, [this, id](int de, int vers) {
                envoyerAction(id, "rearrange", 0, {(double)de, (double)vers});
            });
            connect(t, &TableauApp::lien, this,
                    [](const QString& adresse) { ouvrirAdresse(adresse, false); });
            connect(t, &TableauApp::editionFinie, this, [this, ici] {
                Entree* e = ici();
                if (e && e->widget && e->revisionVue != e->modele.revision) poserValeurs(*e);
            }, Qt::QueuedConnection);
            return t;
        }
        case GenreControle::AppArbre: {
            auto* a = new ArbreApp(parent);
            connect(a, &ArbreApp::choisis, this, [this, id](const std::vector<double>& noeuds) {
                envoyerAction(id, "select", 0, noeuds);
            });
            connect(a, &ArbreApp::geste, this, [this, id](const char* action, int noeud) {
                envoyerAction(id, action, noeud);
            });
            connect(a, &ArbreApp::texteTape, this, [this, id](int noeud, const QString& t) {
                envoyerAction(id, "text", noeud, {}, t);
            });
            connect(a, &ArbreApp::clique, this,
                    [this, id](int noeud, bool deux, const QPoint& ou) {
                        envoyerAction(id, deux ? "doubleclick" : "click", noeud,
                                      lieuClic(id, ou));
                    });
            // Ce que le programme a changé pendant la frappe se montre après.
            connect(a, &ArbreApp::editionFinie, this, [this, ici] {
                Entree* e = ici();
                if (e && e->widget && e->revisionVue != e->modele.revision) poserValeurs(*e);
            }, Qt::QueuedConnection);
            return a;
        }
        case GenreControle::AppDate: {
            auto* d = new ChampDate(parent);
            connect(d, &QLineEdit::textEdited, this, modifie);
            connect(d, &QLineEdit::editingFinished, this, valider);
            connect(d, &ChampDate::choisi, this, [this, id, ici](double jour) {
                if (Entree* e = ici()) e->modifie = false;
                envoyerValeur(id, {jour});
            });
            return d;
        }
        case GenreControle::AppCouleur: {
            auto* p = new CouleurApp(parent);
            connect(p, &CouleurApp::choisie, this,
                    [this, id](const std::vector<double>& t) { envoyerValeur(id, t); });
            return p;
        }
        case GenreControle::AppImage:
        case GenreControle::AppLien: {
            CliquableApp* w;
            if (c.genre == GenreControle::AppImage) w = new ImageApp(parent);
            else w = new LienApp(parent);
            // L'adresse s'ouvre, puis le rappel part (pages Image et Hyperlink).
            connect(w, &CliquableApp::clique, this, [this, id](const QString& adresse) {
                ouvrirAdresse(adresse, true);
                EvenementControle e;
                e.figure = figure_;
                e.controle = id;
                emit evenement(e);
            });
            return w;
        }
        case GenreControle::AppDialogue: {
            if (estProgres(c)) {
                auto* p = new ProgresApp(c, parent);
                connect(p, &ProgresApp::annule, this,
                        [this, id] { envoyerAction(id, "cancel", 0); });
                connect(p, &ProgresApp::ferme, this, [this, id, p] {
                    p->hide();
                    rendreFocus();
                    envoyerAction(id, "close", 0);
                });
                return p;
            }
            auto* b = new BoiteApp(c, parent);
            connect(b, &BoiteApp::repondu, this, [this, id, b](int rang) {
                b->hide();   // une réponse, pas deux
                rendreFocus();
                envoyerValeur(id, {(double)rang});
            });
            return b;
        }
        default: return new QWidget(parent);   // une grille, une page d'onglet
    }
}

void CoucheControles::poserValeursApp(Entree& e) {
    const Controle& c = e.modele;
    QWidget* w = e.widget;
    switch (c.genre) {
        case GenreControle::AppBouton:
        case GenreControle::AppBascule:
        case GenreControle::AppBoutonBascule:
        case GenreControle::AppCase:
        case GenreControle::AppRadio: {
            auto* b = static_cast<QAbstractButton*>(w);
            b->setText(sansRaccourci(lignesDe(c)));
            if (b->isCheckable()) b->setChecked(!c.valeur.empty() && c.valeur[0] != 0);
            const QPixmap image = imageDe(c);
            b->setIcon(image.isNull() ? QIcon() : QIcon(image));
            break;
        }
        case GenreControle::AppEtiquette: {
            auto* l = static_cast<QLabel*>(w);
            const bool html = c.app.interprete == "html";
            l->setTextFormat(html ? Qt::RichText : Qt::PlainText);
            l->setText(lignesDe(c));
            l->setWordWrap(c.app.retourLigne);
            break;
        }
        case GenreControle::AppSaisie: {
            auto* l = static_cast<QLineEdit*>(w);
            const QString t = lignesDe(c);
            if (l->text() != t) l->setText(t);
            break;
        }
        case GenreControle::AppNombre:
        case GenreControle::AppToupie: {
            auto* toupie = qobject_cast<ToupieApp*>(w);
            auto* l = toupie ? toupie->champ() : static_cast<QLineEdit*>(w);
            const QSignalBlocker bloque(l);
            if (toupie) toupie->regler(c);
            l->setText(w->hasFocus() ? nombreNu(c) : lignesDe(c));
            break;
        }
        case GenreControle::AppZoneTexte: {
            auto* z = static_cast<QPlainTextEdit*>(w);
            z->setLineWrapMode(c.app.retourLigne ? QPlainTextEdit::WidgetWidth
                                                 : QPlainTextEdit::NoWrap);
            if (z->toPlainText() != lignesDe(c)) z->setPlainText(lignesDe(c));
            break;
        }
        case GenreControle::AppDeroulante: {
            auto* m = static_cast<QComboBox*>(w);
            if (m->isEditable() != c.app.editable) {
                m->setEditable(c.app.editable);
                // Le compléteur de Qt changerait ce qu'on tape (« app » en
                // « apple », un élément de la liste).
                if (c.app.editable) m->setCompleter(nullptr);
                if (QLineEdit* l = m->lineEdit()) {
                    const int id = c.identifiant;
                    connect(l, &QLineEdit::textEdited, this, [this, id] {
                        auto it = entrees_.find(id);
                        if (it != entrees_.end()) it->second.modifie = true;
                    });
                    connect(l, &QLineEdit::editingFinished, this, [this, id] {
                        auto it = entrees_.find(id);
                        if (it != entrees_.end() && it->second.modifie) envoyerTexte(id);
                    });
                }
            }
            m->clear();
            for (std::size_t k = 0; k < presentes(c); ++k)
                m->addItem(QString::fromStdString(c.chaine[k]));
            static_cast<PinceauStyle*>(m->itemDelegate())->poser(stylesElements(c));
            m->setPlaceholderText(QString::fromStdString(c.app.indication));
            m->setCurrentIndex(c.valeur.empty() || c.app.saisieLibre ? -1
                                                                     : (int)c.valeur[0] - 1);
            if (c.app.editable && c.app.saisieLibre)
                m->setEditText(QString::fromStdString(c.app.texteLibre));
            break;
        }
        case GenreControle::AppListe: {
            auto* l = static_cast<QListWidget*>(w);
            const int defilement = l->currentRow();
            // Les mêmes lignes ne se refont pas : l'utilisateur peut être en
            // train d'en choisir plusieurs.
            QStringList lignes, vues;
            for (std::size_t k = 0; k < presentes(c); ++k)
                lignes << QString::fromStdString(c.chaine[k]);
            for (int k = 0; k < l->count(); ++k) vues << l->item(k)->text();
            if (lignes != vues) {
                l->clear();
                l->addItems(lignes);
            } else {
                l->clearSelection();
            }
            l->setSelectionMode(c.app.multiple ? QAbstractItemView::ExtendedSelection
                                               : QAbstractItemView::SingleSelection);
            if (defilement >= 0 && defilement < l->count())
                l->setCurrentRow(defilement, QItemSelectionModel::NoUpdate);
            if (static_cast<PinceauStyle*>(l->itemDelegate())->poser(stylesElements(c)))
                l->doItemsLayout();
            for (double v : c.valeur)
                if (QListWidgetItem* i = l->item((int)v - 1)) i->setSelected(true);
            break;
        }
        case GenreControle::AppTableau: static_cast<TableauApp*>(w)->montrer(c); break;
        case GenreControle::AppArbre: static_cast<ArbreApp*>(w)->montrer(c, noeuds_); break;
        case GenreControle::AppDate: static_cast<ChampDate*>(w)->montrer(c); break;
        case GenreControle::AppDialogue: static_cast<BoiteApp*>(w)->montrer(c); break;
        default:
            break;   // un widget qui se peint lit son Controle tout seul
    }
    e.modifie = false;
}

void CoucheControles::poserApparenceApp(Entree& e) {
    const Controle& c = e.modele;
    QWidget* w = e.widget;
    if (auto* p = qobject_cast<WidgetPeint*>(w)) p->montrer(c);
    if (c.genre != GenreControle::AppAxes) {
        w->setFont(policeApp(c));
        QPalette p = w->palette();
        const QColor texte = couleurApp(c.couleurTexte, Qt::black);
        const QColor fond = couleurApp(c.couleurFond, FOND_APP);
        for (auto role : {QPalette::WindowText, QPalette::ButtonText, QPalette::Text})
            p.setColor(QPalette::Active, role, texte), p.setColor(QPalette::Inactive, role, texte);
        p.setColor(QPalette::Window, fond);
        p.setColor(QPalette::Button, fond);
        p.setColor(QPalette::Base, couleurApp(c.couleurFond, Qt::white));
        w->setPalette(p);
        // Une étiquette sans fond laisse voir ce qu'elle recouvre.
        w->setAutoFillBackground(c.genre == GenreControle::AppGrille ||
                                 c.genre == GenreControle::AppOnglet ||
                                 (c.genre == GenreControle::AppEtiquette &&
                                  !c.couleurFond.empty() && c.couleurFond != "none"));
    }
    if (auto* l = qobject_cast<QLabel*>(w)) l->setAlignment(alignement(c));
    auto* toupie = qobject_cast<ToupieApp*>(w);
    if (auto* l = toupie ? toupie->champ() : qobject_cast<QLineEdit*>(w)) {
        // Un champ de date vide rappelle son format : « The watermark in the
        // running app displays the new format » (page uidatepicker).
        const bool date = c.genre == GenreControle::AppDate;
        l->setAlignment(date ? Qt::AlignLeft | Qt::AlignVCenter : alignement(c));
        l->setPlaceholderText(QString::fromStdString(
            date && c.app.indication.empty() ? c.app.format : c.app.indication));
        l->setReadOnly(!c.app.editable);
    }
    if (auto* z = qobject_cast<QPlainTextEdit*>(w)) {
        z->setPlaceholderText(QString::fromStdString(c.app.indication));
        z->setReadOnly(!c.app.editable);
    }
    // « When Tooltip is set to '' [...] the component displays a message with
    // the value of URL » (page Hyperlink).
    w->setToolTip(QString::fromStdString(
        c.genre == GenreControle::AppLien && c.infobulle.empty() ? c.app.adresse
                                                                 : c.infobulle));
    w->setProperty("etiquette", QString::fromStdString(c.etiquette));   // Tag, pour les tests
    w->setEnabled(c.actif == "on");
}

// Le fond autour des axes de C : le sien, ou celui de ce qui le porte.
std::string CoucheControles::fondDe(const Controle& c, const std::string& figure) const {
    std::string fond = c.couleurFond;
    for (int p = c.parent; p != 0 && (fond.empty() || fond == "none");) {
        const auto parent = entrees_.find(p);
        if (parent == entrees_.end()) break;
        fond = parent->second.modele.couleurFond;
        if (fond.empty()) fond = "#F5F5F5";
        p = parent->second.modele.parent;
    }
    return fond.empty() || fond == "none" ? figure : fond;
}

// L'axe d'« uiaxes », dans une vue à lui : celle des figures, avec sa loupe,
// son déplacement et ses bulles.
void CoucheControles::poserAxesApp(const Figure& figure) {
    for (auto& kv : entrees_) {
        auto* vue = qobject_cast<VueFigure*>(kv.second.widget);
        if (!vue) continue;
        FigureCopiee seule;
        seule.numero = figure.numero;
        seule.contenu = true;
        seule.figure = figure;
        seule.figure.controles.clear();
        seule.figure.axes.clear();
        seule.figure.mosaiques.clear();
        seule.figure.titresCommuns.clear();
        for (const auto& a : figure.axes)
            if (a && a->identifiant == kv.first) {
                auto copie = std::make_shared<Axes>(*a);
                copie->positionManuelle = true;
                copie->posGauche = copie->posBas = 0;
                copie->posLargeur = copie->posHauteur = 1;
                seule.figure.axes.push_back(copie);
            }
        seule.figure.axeCourant = 0;
        seule.figure.couleur = fondDe(kv.second.modele, figure.couleur);
        vue->definirFigure(seule);
    }
}

// La place et la visibilité de chacun, toutes ensemble : une grille répartit
// ce que ses enfants lui laissent, un onglet ne montre que la page choisie.
void CoucheControles::disposerApp() {
    std::vector<Controle> modeles;
    for (const auto& kv : entrees_) {
        modeles.push_back(kv.second.modele);
        EtatDefilement& d = modeles.back().app.defilement;
        if (estConteneur(modeles.back().genre)) d = defilementVu(kv.first, d);
    }
    const EtatDefilement fenetre = defilementVu(0, defilementFigure_);
    std::map<int, VueDefilement> vues;
    const auto places =
        disposerControles(modeles, hote_->width(), hote_->height(), &fenetre, &vues);
    for (auto& g : glisses_) g.second.vue = vues[g.first];
    poserBarres(0, hote_, hote_->rect());
    for (auto& kv : entrees_) {
        Entree& e = kv.second;
        if (!e.widget) continue;
        const Controle& c = e.modele;
        if (auto* b = qobject_cast<BoiteApp*>(e.widget)) {
            b->placer();
            b->raise();
            continue;
        }
        const auto place = places.find(kv.first);
        if (place == places.end()) continue;   // son parent n'est pas encore là
        const RectangleApp r = place->second;
        // La zone intérieure du parent, l'origine en haut à gauche.
        QRectF zone(hote_->rect());
        bool choisi = true;
        auto parent = entrees_.find(c.parent);
        if (c.parent != 0 && parent != entrees_.end()) {
            const auto placeParent = places.find(c.parent);
            if (placeParent == places.end()) continue;
            const RectangleApp rp = placeParent->second;
            const RectangleApp z =
                zoneConteneur(parent->second.modele, rp.largeur, rp.hauteur);
            zone = QRectF(z.x, rp.hauteur - z.y - z.hauteur, z.largeur, z.hauteur);
            if (c.genre == GenreControle::AppOnglet)
                choisi = parent->second.modele.selection == c.identifiant;
        }
        // Ce que montre ce parent : l'enfant glisse dessous.
        const VueDefilement& vue = vues[c.parent];
        const double gauche = zone.x() - vue.x, haut = zone.bottom() - vue.bas + vue.y;
        const int x0 = (int)std::lround(gauche + r.x), x1 = (int)std::lround(gauche + r.x + r.largeur);
        const int y0 = (int)std::lround(haut - r.y - r.hauteur), y1 = (int)std::lround(haut - r.y);
        QRect g(x0, y0, x1 - x0, y1 - y0);
        const bool tient = g.width() > 0 && g.height() > 0;
        // Un curseur, un bouton rotatif, un interrupteur débordent de leur Position, sauf
        // dans une grille : là, la case les contient.
        const bool enGrille = parent != entrees_.end() &&
                              parent->second.modele.genre == GenreControle::AppGrille;
        if (c.genre == GenreControle::AppCurseur) {
            const int m = CurseurApp::MARGE, t = CurseurApp::GRADUATIONS;
            if (c.app.orientation == "vertical") {
                if (enGrille) g.setWidth(std::max(g.width(), m + t));
                else g = QRect(g.center().x() - m, g.top() - m, m + t + 20, g.height() + 2 * m);
            } else if (enGrille) {
                const int h = std::min(g.height(), m + t);
                g = QRect(g.left(), g.top() + (g.height() - h) / 2, g.width(), h);
            } else {
                g = QRect(g.left() - m, g.center().y() - m, g.width() + 2 * m, m + t);
            }
        }
        if (c.genre == GenreControle::AppInterrupteur && !enGrille)
            g = g.marginsAdded(InterrupteurApp::debord(c));
        if ((c.genre == GenreControle::AppMolette || c.genre == GenreControle::AppSelecteur) &&
            !enGrille)
            g = g.marginsAdded(MoletteApp::debord(c));
        if (tient && e.widget->geometry() != g) e.widget->setGeometry(g);
        const bool montrer = c.visible && tient && choisi;
        if (e.widget->isHidden() == montrer) e.widget->setHidden(!montrer);
        if (vue.verticale || vue.horizontale) {
            // Ce qui dépasse ne couvre ni le bord, ni le titre, ni les barres.
            const QRect vu = QRectF(zone.x(), zone.y(), vue.largeur, vue.hauteur).toRect();
            const QRect reste = vu.intersected(g).translated(-g.topLeft());
            e.widget->setMask(reste.isEmpty() ? QRegion(-2, -2, 1, 1) : QRegion(reste));
        } else if (!e.widget->mask().isEmpty()) {
            e.widget->clearMask();
        }
        if (estConteneur(c.genre) && glisses_.count(kv.first)) {
            const RectangleApp z = zoneConteneur(c, r.largeur, r.hauteur);
            poserBarres(kv.first, e.widget,
                        QRectF(z.x, r.hauteur - z.y - z.hauteur, z.largeur, z.hauteur).toRect());
        }
        poserOngletsApp(e);
    }
}

// --- le défilement -------------------------------------------------------------

// Où en est un conteneur : là où l'utilisateur l'a mis, tant que « scroll »
// ne demande pas autre chose.
EtatDefilement CoucheControles::defilementVu(int conteneur, const EtatDefilement& modele) {
    if (!modele.permis && !glisses_.count(conteneur)) return modele;
    Glisse& g = glisses_[conteneur];
    if (!g.connue || g.etat.commande != modele.commande) g.etat = modele;
    g.connue = true;
    g.etat.permis = modele.permis;
    return g.etat;
}

// Les barres d'un conteneur dont la zone intérieure est ZONE, dans W.
void CoucheControles::poserBarres(int conteneur, QWidget* w, const QRect& zone) {
    const auto trouve = glisses_.find(conteneur);
    if (trouve == glisses_.end() || !w) return;
    Glisse& g = trouve->second;
    const VueDefilement& v = g.vue;
    auto poser = [&](QPointer<QScrollBar>& barre, Qt::Orientation sens, bool utile,
                     const QRect& place, double etendue, double valeur, double page) {
        if (!utile) {
            if (barre) barre->hide();
            return;
        }
        if (!barre) {
            barre = new QScrollBar(sens, w);
            barre->setObjectName(QStringLiteral("defilement_%1").arg(conteneur));
            barre->setSingleStep(20);
            connect(barre, &QScrollBar::valueChanged, this,
                    [this, conteneur] { glisser(conteneur); });
            w->installEventFilter(this);
        }
        const QSignalBlocker muet(barre);
        barre->setRange(0, (int)std::lround(etendue));
        barre->setPageStep((int)page);
        barre->setValue((int)std::lround(valeur));
        barre->setGeometry(place);
        barre->show();
        barre->raise();
    };
    const int epais = (int)BARRE_DEFILEMENT;
    const int l = (int)std::lround(v.largeur), h = (int)std::lround(v.hauteur);
    poser(g.verticale, Qt::Vertical, v.verticale, QRect(zone.x() + l, zone.y(), epais, h),
          v.yMax - v.yMin, v.yMax - v.y, v.hauteur);
    poser(g.horizontale, Qt::Horizontal, v.horizontale, QRect(zone.x(), zone.y() + h, l, epais),
          v.xMax, v.x, v.largeur);
}

// L'utilisateur a bougé une barre : tout suit, et le modèle l'apprend.
void CoucheControles::glisser(int conteneur) {
    Glisse& g = glisses_[conteneur];
    if (g.horizontale && g.vue.horizontale) g.etat.x = g.horizontale->value();
    if (g.verticale && g.vue.verticale)
        g.etat.y = g.verticale->value() == 0 ? INFINITY : g.vue.yMax - g.verticale->value();
    EvenementControle e;
    e.figure = figure_;
    e.controle = conteneur;
    e.action = "scroll";
    e.enCours = true;   // la dernière place remplace celles qui attendent
    e.valeur = {g.etat.x, g.etat.y};
    disposer();
    emit evenement(e);
}

// La molette fait défiler le conteneur qu'elle survole ; au bout, elle passe
// à celui qui le porte.
bool CoucheControles::rouler(QObject* objet, const QWheelEvent& e) {
    for (auto& kv : glisses_) {
        const auto entree = entrees_.find(kv.first);
        QObject* w = kv.first == 0 ? hote_
                     : entree == entrees_.end() ? nullptr : entree->second.widget.data();
        if (w != objet) continue;
        Glisse& g = kv.second;
        const QPoint crans = e.angleDelta();
        // Un pavé tactile tremble : le plus grand des deux sens l'emporte.
        const bool travers = std::abs(crans.x()) > std::abs(crans.y());
        const bool cote = travers || (e.modifiers() & Qt::ShiftModifier);
        QScrollBar* barre = cote ? g.horizontale : g.verticale;
        if (!barre || !barre->isVisible()) return false;
        const int avant = barre->value();
        const int tourne = (travers ? crans.x() : crans.y()) * 3 * barre->singleStep() + g.reste;
        const int pas = tourne / 120;
        g.reste = tourne % 120;
        // Moins d'un pixel : il attend le geste suivant, sauf au bout.
        if (pas == 0)
            return tourne != 0 && avant != (tourne > 0 ? barre->minimum() : barre->maximum());
        barre->setValue(avant - pas);
        return barre->value() != avant;
    }
    return false;
}

// Un ordre de « scroll » à un texte, une liste, un arbre ou un tableau.
static void obeir(QAbstractScrollArea* zone, const EtatDefilement::Ordre& o) {
    QScrollBar *v = zone->verticalScrollBar(), *h = zone->horizontalScrollBar();
    switch (o.bord) {
        case 't': v->setValue(v->minimum()); return;
        case 'b': v->setValue(v->maximum()); return;
        case 'l': h->setValue(h->minimum()); return;
        case 'r': h->setValue(h->maximum()); return;
        default: break;
    }
    if (auto* a = qobject_cast<ArbreApp*>(zone)) {
        // Sous un parent replié, un nœud ne se montre pas.
        const QTreeWidgetItem* l = a->ligne(o.ligne);
        for (auto* p = l ? l->parent() : nullptr; p; p = p->parent())
            if (!p->isExpanded()) return;
        if (l) a->scrollToItem(l);
    } else if (auto* vue = qobject_cast<QAbstractItemView*>(zone)) {
        const int gauche = h->value(), haut = v->value();
        int colonne = std::max(0, o.colonne - 1);
        if (auto* t = qobject_cast<TableauApp*>(vue))
            colonne = std::max(0, t->horizontalHeader()->logicalIndex(colonne));
        vue->scrollTo(vue->model()->index(std::max(0, o.ligne - 1), colonne));
        if (!o.colonne) h->setValue(gauche);
        if (!o.ligne) v->setValue(haut);
    }
}

void CoucheControles::suivreDefilement(Entree& e) {
    const EtatDefilement& d = e.modele.app.defilement;
    if (!e.widget || estConteneur(e.modele.genre) || d.commande == e.defilementSuivi) return;
    const std::size_t n = std::min<std::size_t>(d.commande - e.defilementSuivi, d.ordres.size());
    e.defilementSuivi = d.commande;
    // Un widget qui vient de naître n'a pas encore rangé ses lignes.
    QTimer::singleShot(0, e.widget, [w = e.widget.data(),
                                     ordres = std::vector<EtatDefilement::Ordre>(
                                         d.ordres.end() - (std::ptrdiff_t)n, d.ordres.end())] {
        if (auto* vue = qobject_cast<QAbstractItemView*>(w)) vue->doItemsLayout();
        if (auto* zone = qobject_cast<QAbstractScrollArea*>(w))
            for (const auto& o : ordres) obeir(zone, o);
    });
}

// Les titres d'un groupe d'onglets, et celui qu'on voit.
void CoucheControles::poserOngletsApp(Entree& e) {
    auto* o = qobject_cast<OngletsApp*>(e.widget);
    if (!o) return;
    std::vector<std::pair<int, std::string>> onglets;
    for (const auto& f : entrees_)
        if (f.second.modele.parent == e.modele.identifiant)
            onglets.push_back({f.first, f.second.modele.titre});
    o->poserOnglets(onglets, e.modele.selection);
}

// Entrer dans un champ de nombre y montre le nombre nu ; en sortir sans rien
// changer y remet son format.
// --- le clic droit ------------------------------------------------------------

GuetteurClicDroit::GuetteurClicDroit(CoucheControles* couche) : QObject(couche), couche_(couche) {}

bool GuetteurClicDroit::eventFilter(QObject* objet, QEvent* evenement) {
    if (evenement->type() != QEvent::ContextMenu) return false;
    auto* w = qobject_cast<QWidget*>(objet);
    if (!w || !couche_->clicDroit(w, static_cast<QContextMenuEvent*>(evenement)->pos()))
        return false;
    evenement->accept();
    return true;
}

// Un composant qui a un menu contextuel le prend aussi à ses parties, dont
// le champ de texte ouvrirait sinon le menu de Qt (Copier, Coller...).
void CoucheControles::guetter(Entree& e) {
    if (!e.widget) return;
    e.widget->installEventFilter(guetteur_);
    if (!e.modele.app.menuContexte) return;
    for (QWidget* partie : e.widget->findChildren<QWidget*>())
        if (!partie->objectName().startsWith(QLatin1String("uicontrol_")))
            partie->installEventFilter(guetteur_);
}

void CoucheControles::detaillerClic(const Entree& e, const QPoint& ou,
                                    EvenementControle& clic) const {
    if (auto* a = qobject_cast<ArbreApp*>(e.widget)) {
        clic.cible = ArbreApp::noeudDe(a->itemAt(a->viewport()->mapFrom(a, ou)));
    } else if (auto* l = qobject_cast<QListWidget*>(e.widget)) {
        const QModelIndex i = l->indexAt(l->viewport()->mapFrom(l, ou));
        clic.valeur[6] = i.isValid() ? i.row() + 1 : 0;
    } else if (auto* t = qobject_cast<QTableWidget*>(e.widget)) {
        const QPoint p = t->viewport()->mapFrom(t, ou);
        const QRect zone = t->viewport()->rect();
        const int ligne = t->rowAt(p.y()), colonne = t->columnAt(p.x());
        const bool haut = p.y() < 0, gauche = p.x() < 0;
        if (!haut && zone.contains(QPoint(0, p.y()))) clic.valeur[6] = ligne + 1;
        if (!gauche && zone.contains(QPoint(p.x(), 0))) clic.valeur[7] =
            t->horizontalHeader()->visualIndex(colonne) + 1;
        clic.valeur[8] = gauche && ligne >= 0 && !haut;
        clic.valeur[9] = haut && colonne >= 0 && !gauche;
    }
}

QPointF CoucheControles::pointVu(double x, double y) const {
    const auto fenetre = glisses_.find(0);
    const VueDefilement vue = fenetre == glisses_.end() ? VueDefilement() : fenetre->second.vue;
    return QPointF(x - vue.x, hote_->height() - (y - vue.y + vue.bas));
}

QPointF CoucheControles::pointFigure(const QPointF& vu) const {
    const auto fenetre = glisses_.find(0);
    const VueDefilement vue = fenetre == glisses_.end() ? VueDefilement() : fenetre->second.vue;
    return QPointF(vu.x() + vue.x, hote_->height() - vu.y() + vue.y - vue.bas);
}

bool CoucheControles::clicDroit(QWidget* w, const QPoint& ou) {
    EvenementControle clic;
    clic.figure = figure_;
    clic.action = "context";
    clic.aValeur = true;
    clic.valeur.assign(10, 0.0);
    // Le composant touché : le widget, ou celui dont il est une partie.
    QWidget* p = w;
    auto e = entrees_.end();
    for (; p && p != hote_; p = p->parentWidget()) {
        e = std::find_if(entrees_.begin(), entrees_.end(),
                         [p](const auto& kv) { return kv.second.widget == p; });
        if (e != entrees_.end()) break;
    }
    const QPoint dedans = p ? w->mapTo(p, ou) : ou;
    const QPointF figure = pointFigure(w->mapTo(hote_, ou));
    const double x = figure.x(), y = figure.y();
    if (e != entrees_.end()) {
        clic.controle = e->first;
        const std::vector<double> lieu = lieuClic(e->first, dedans);
        std::copy(lieu.begin(), lieu.end(), clic.valeur.begin());
    } else {
        const QPoint ecran = w->mapToGlobal(ou);
        const QScreen* principal = QGuiApplication::primaryScreen();
        clic.valeur[0] = x;
        clic.valeur[1] = y;
        clic.valeur[2] = ecran.x();
        clic.valeur[3] = (principal ? principal->geometry().height() : 0) - ecran.y();
    }
    clic.valeur[4] = x;
    clic.valeur[5] = y;
    bool menuDeQt = false;
    if (auto* vue = qobject_cast<VueFigure*>(w)) {
        if (vue->saisie()) return true;   // ginput prend tous les clics
        int axe = 0, serie = 0;
        vue->objetSous(ou, axe, serie);
        // À côté de sa boîte, un « uiaxes » reste l'objet cliqué.
        if (!axe && e != entrees_.end() && e->second.modele.genre == GenreControle::AppAxes)
            axe = e->first;
        if (axe) {
            clic.controle = 0;
            clic.cible = axe;
            clic.valeur[6] = serie;
        }
    } else if (e != entrees_.end()) {
        if (!e->second.widget->isEnabled() || inactifs_.contains(e->second.widget)) return true;
        detaillerClic(e->second, dedans, clic);
        menuDeQt = !e->second.modele.app.menuContexte &&
                   (qobject_cast<QLineEdit*>(w) || qobject_cast<QPlainTextEdit*>(w) ||
                    qobject_cast<QAbstractSpinBox*>(w));
    }
    emit evenement(clic);
    return !menuDeQt;
}

void CoucheControles::foyerNombre(QObject* objet, bool entre) {
    for (auto& kv : entrees_) {
        Entree& e = kv.second;
        if (e.widget != objet || e.modifie || (e.modele.genre != GenreControle::AppNombre &&
                                               e.modele.genre != GenreControle::AppToupie))
            continue;
        auto* toupie = qobject_cast<ToupieApp*>(e.widget);
        auto* l = toupie ? toupie->champ() : static_cast<QLineEdit*>(e.widget.data());
        if (l->isReadOnly()) return;
        const QSignalBlocker bloque(l);
        l->setText(entre ? nombreNu(e.modele) : lignesDe(e.modele));
        if (entre) l->selectAll();
        return;
    }
}

void CoucheControles::envoyerPassage(int identifiant, const QString& texte) {
    EvenementControle e;
    e.figure = figure_;
    e.controle = identifiant;
    e.aTexte = true;
    e.enCours = true;
    for (const QString& ligne : texte.split(QLatin1Char('\n')))
        e.texte.push_back(ligne.toStdString());
    emit evenement(e);
}

void CoucheControles::envoyerAction(int identifiant, const char* action, int cible,
                                    const std::vector<double>& valeur, const QString& texte) {
    EvenementControle e;
    e.figure = figure_;
    e.controle = identifiant;
    e.action = action;
    e.cible = cible;
    e.valeur = valeur;
    e.texte = {texte.toStdString()};
    emit evenement(e);
}

std::vector<double> CoucheControles::lieuClic(int identifiant, const QPoint& ou) const {
    const auto e = entrees_.find(identifiant);
    if (e == entrees_.end() || !e->second.widget) return {0, 0, 0, 0};
    const QWidget* w = e->second.widget;
    const QPoint p = w->mapToParent(ou);
    const QWidget* pere = w->parentWidget();
    double gauche = 0, bas = pere ? pere->height() : 0;
    // « If the figure is scrollable, the coordinates are measured from the
    // lower-left corner of the scrollable area » (page Figure, CurrentPoint).
    const auto glisse = glisses_.find(e->second.modele.parent);
    if (glisse != glisses_.end()) {
        gauche -= glisse->second.vue.x;
        bas += glisse->second.vue.y - glisse->second.vue.bas;
    }
    const auto parent = entrees_.find(e->second.modele.parent);
    if (pere && parent != entrees_.end()) {
        const RectangleApp z = zoneConteneur(parent->second.modele, pere->width(), pere->height());
        gauche += z.x;
        bas -= z.y;
    }
    const QPoint ecran = w->mapToGlobal(ou);
    const QScreen* principal = QGuiApplication::primaryScreen();
    const int hauteur = principal ? principal->geometry().height() : 0;
    return {p.x() - gauche, bas - p.y(), (double)ecran.x(), (double)(hauteur - ecran.y())};
}
