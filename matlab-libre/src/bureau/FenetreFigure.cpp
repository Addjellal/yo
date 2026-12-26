// FenetreFigure.cpp — la fenêtre d'une figure et ce qu'on peut en faire.
#include "FenetreFigure.h"

#include <QAction>
#include <algorithm>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QGuiApplication>
#include <QLayout>
#include <QScreen>
#include <QShowEvent>
#include <QCloseEvent>
#include <QFileDialog>
#include <QImage>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>

#include "CoucheControles.h"
#include "Icone.h"
#include "BarresFigure.h"
#include "MenusFigure.h"
#include "Ruban.h"
#include "Theme.h"
#include "VueFigure.h"

FenetreFigure::FenetreFigure(int numero, QWidget* parent)
    : QMainWindow(parent), numero_(numero) {
    setWindowTitle(QStringLiteral("Figure %1").arg(numero));
    setWindowIcon(iconeApplication());
    setAttribute(Qt::WA_DeleteOnClose, false);
    vue_ = new VueFigure;
    setCentralWidget(vue_);
    couche_ = new CoucheControles(vue_, this);
    connect(couche_, &CoucheControles::evenement, this, &FenetreFigure::evenementControle);
    connect(couche_, &CoucheControles::vueCreee, this, &FenetreFigure::brancherVue);
    resize(700, 520);

    setMenuBar(new BarreMenus);
    menus_ = new MenusFigure(menuBar(), vue_, this);
    menus_->situer([this](double x, double y) { return couche_->pointVu(x, y); });
    connect(menus_, &MenusFigure::evenement, this, &FenetreFigure::evenementControle);
    QMenu* fichier = menuBar()->addMenu(QStringLiteral("&Fichier"));
    fichier_ = fichier;
    QAction* aEnregistrer =
        fichier->addAction(iconeDessinee("enregistrer", 16),
                           QStringLiteral("&Enregistrer l'image…"), this,
                           &FenetreFigure::enregistrerImage);
    aEnregistrer->setShortcut(QKeySequence::Save);
    QAction* aCopier = fichier->addAction(QStringLiteral("&Copier l'image"), this,
                                          &FenetreFigure::copierImage);
    aCopier->setShortcut(QKeySequence::Copy);
    fichier->addSeparator();
    QAction* aFermer = fichier->addAction(QStringLiteral("&Fermer"), this, &QWidget::close);
    aFermer->setShortcut(QKeySequence::Close);

    QToolBar* barre = addToolBar(QStringLiteral("Figure"));
    barre_ = barre;
    barre->setObjectName(QStringLiteral("barreFigure"));
    barre->setMovable(false);
    barre->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    barre->addAction(aEnregistrer);
    barre->addAction(aCopier);

    // Les outils de la figure de MATLAB : loupe, loupe arrière, main,
    // rotation, et le retour à la vue de départ. Sans outil choisi, les
    // gestes par défaut restent : molette, glisser, double-clic.
    QToolBar* outils = addToolBar(QStringLiteral("Outils de la figure"));
    outils_ = outils;
    outils->setObjectName(QStringLiteral("outilsFigure"));
    outils->setMovable(false);
    auto* groupe = new QActionGroup(this);
    groupe->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
    auto outil = [&](const QString& icone, const QString& texte, const QString& bulle,
                     VueFigure::Outil quoi) {
        QAction* a = outils->addAction(iconeDessinee(icone, 16), texte);
        a->setToolTip(bulle);
        a->setCheckable(true);
        a->setObjectName(icone);
        groupe->addAction(a);
        connect(a, &QAction::toggled, this, [this, a, quoi](bool coche) {
            if (coche) outil_ = quoi;
            else if (!a->actionGroup()->checkedAction()) outil_ = VueFigure::Outil::Aucun;
            for (VueFigure* vue : vues()) vue->choisirOutil(outil_);
        });
        return a;
    };
    outil(QStringLiteral("zoom-avant"), QStringLiteral("Zoom avant"),
          QStringLiteral("Zoom avant : un clic grossit deux fois, un rectangle tiré grossit "
                         "sur lui"),
          VueFigure::Outil::ZoomAvant);
    outil(QStringLiteral("zoom-arriere"), QStringLiteral("Zoom arrière"),
          QStringLiteral("Zoom arrière : un clic éloigne deux fois"),
          VueFigure::Outil::ZoomArriere);
    outil(QStringLiteral("deplacer"), QStringLiteral("Déplacer"),
          QStringLiteral("Déplacer : glisser fait défiler l'axe"), VueFigure::Outil::Deplacer);
    outil(QStringLiteral("rotation"), QStringLiteral("Rotation 3D"),
          QStringLiteral("Rotation 3D : glisser tourne le point de vue"),
          VueFigure::Outil::Tourner);
    outil(QStringLiteral("curseur"), QStringLiteral("Curseur de données"),
          QStringLiteral("Curseur de données : un clic sur une courbe y pose une bulle qui "
                         "dit le point ; avec Maj, une bulle de plus"),
          VueFigure::Outil::Curseur);
    QAction* aRestaurer = outils->addAction(iconeDessinee(QStringLiteral("restaurer"), 16),
                                            QStringLiteral("Restaurer la vue"));
    aRestaurer->setObjectName(QStringLiteral("restaurer"));
    aRestaurer->setToolTip(QStringLiteral("Rend aux axes la vue d'avant le zoom ou la "
                                          "rotation (double-clic sur un axe : le même pour "
                                          "lui seul)"));
    connect(aRestaurer, &QAction::triggered, this, [this] {
        for (VueFigure* vue : vues()) vue->restaurerVue();
    });

    // Sous les autres : « It appears below the default figure toolbar » (page
    // uipushtool).
    barres_ = new BarresFigure(this, vue_);
    barres_->situer([this](const QPointF& vu) { return couche_->pointFigure(vu); });
    connect(barres_, &BarresFigure::evenement, this, &FenetreFigure::evenementControle);

    brancherVue(vue_);
    repos_ = new QTimer(this);
    repos_->setSingleShot(true);
    repos_->setInterval(15);
    connect(repos_, &QTimer::timeout, this, &FenetreFigure::direTaille);
    vue_->installEventFilter(this);
}

bool FenetreFigure::eventFilter(QObject* objet, QEvent* evenement) {
    if (objet == vue_ && application_ && evenement->type() == QEvent::Resize) repos_->start();
    return QMainWindow::eventFilter(objet, evenement);
}

void FenetreFigure::direTaille() {
    if (!application_ || !isVisible() || isMinimized() || aPlacer_) return;
    if (vue_->size() == tailleDite_ && revisionPlace_ == revisionDite_) return;
    tailleDite_ = vue_->size();
    revisionDite_ = revisionPlace_;
    matlibre::EvenementControle e;
    e.figure = numero_;
    e.taille = true;
    e.enCours = true;   // la dernière taille remplace celles qui attendent
    e.valeur = {(double)tailleDite_.width(), (double)tailleDite_.height()};
    e.revisionPlace = revisionPlace_;
    emit evenementControle(e);
}

// La vue de la figure et celles que portent ses panneaux.
QList<VueFigure*> FenetreFigure::vues() const {
    return QList<VueFigure*>{vue_} + vue_->findChildren<VueFigure*>();
}

// Les gestes d'une vue, celle de la figure, d'un panneau ou d'un « uiaxes »,
// vont au moteur par la même porte.
void FenetreFigure::brancherVue(VueFigure* vue) {
    vue->choisirOutil(outil_);
    connect(vue, &VueFigure::vueReglee, this, &FenetreFigure::vueReglee);
    connect(vue, &VueFigure::pointSaisi, this, &FenetreFigure::pointSaisi);
    connect(vue, &VueFigure::bulleDemandee, this, &FenetreFigure::bulleDemandee);
    // Une fenêtre d'application n'a pas de barre d'état : la créer lui
    // prendrait de la hauteur.
    connect(vue, &VueFigure::message, this, [this](const QString& texte) {
        if (!application_) statusBar()->showMessage(texte, 3000);
    });
}

// Met le dessin à PLACE_ : sa taille, et son coin inférieur gauche compté
// depuis celui de l'écran. La fenêtre doit être montrée : ses barres n'ont
// leur taille qu'alors.
void FenetreFigure::placer() {
    aPlacer_ = false;
    vue_->setMinimumSize(80, 40);
    if (layout()) layout()->activate();
    resize(size() + place_.size() - vue_->size());
    if (layout()) layout()->activate();
    const QScreen* ecran = QGuiApplication::primaryScreen();
    if (!ecran) return;
    const QRect e = ecran->geometry();
    const QPoint coin = vue_->mapTo(this, QPoint(0, vue_->height()));
    // Une barre de titre laissée hors de l'écran rendrait la fenêtre
    // insaisissable.
    const int haut = e.top() + e.height() - place_.y() - coin.y();
    move(e.left() + place_.x() - coin.x(), std::max(e.top(), haut));
}

void FenetreFigure::showEvent(QShowEvent* evenement) {
    QMainWindow::showEvent(evenement);
    if (aPlacer_) placer();
    if (application_) repos_->start();
}

void FenetreFigure::definirFigure(const FigureCopiee& figure) {
    const matlibre::Figure& f = figure.figure;
    application_ = f.application;
    // Les « uiaxes » et les axes d'un panneau se dessinent dans la vue de ce
    // qui les porte, à leur place parmi les composants.
    const auto ailleurs = [](const std::shared_ptr<matlibre::Axes>& a) {
        return a && (a->application || a->conteneur != 0);
    };
    const auto cadres = matlibre::tousLesCadres(f);
    if (std::any_of(cadres.begin(), cadres.end(), ailleurs)) {
        FigureCopiee fond = figure;
        matlibre::garderCadresDe(fond.figure, 0);
        fond.figure.axes.clear();
        fond.figure.axeCourant = 0;
        for (std::size_t k = 0; k < f.axes.size(); ++k) {
            if (ailleurs(f.axes[k])) continue;
            if ((int)k == f.axeCourant) fond.figure.axeCourant = (int)fond.figure.axes.size();
            fond.figure.axes.push_back(f.axes[k]);
        }
        vue_->definirFigure(fond);
    } else {
        vue_->definirFigure(figure);
    }
    couche_->appliquer(f);
    fermetureGeree_ = f.fermetureGeree;
    // WindowState : une fois par changement, l'utilisateur garde la main.
    if (f.etatFenetre != etatFenetre_) {
        etatFenetre_ = f.etatFenetre;
        setWindowState(etatFenetre_ == "maximized"    ? Qt::WindowMaximized
                       : etatFenetre_ == "minimized"  ? Qt::WindowMinimized
                       : etatFenetre_ == "fullscreen" ? Qt::WindowFullScreen
                                                      : Qt::WindowNoState);
    }
    // MenuBar et ToolBar à 'none' : une fenêtre de dialogue, sans menu ni
    // barre d'outils.
    poserMenus(f);
    if (barre_) barre_->setVisible(!f.sansOutils);
    if (outils_) outils_->setVisible(!f.sansOutils);
    poserBarres(f);
    // Une figure qui porte des contrôles prend la taille que demande sa
    // Position : c'est la zone où ils se placent, au pixel près.
    // Position donnée par un programme (« set(f,'Position',...) »,
    // movegui) : la fenêtre s'y met, une fois ; l'utilisateur peut ensuite
    // la déplacer.
    const QRect place(f.gauche, f.bas, f.largeur, f.hauteur);
    const bool ecrite = f.revisionPlace != revisionPlace_;
    revisionPlace_ = f.revisionPlace;
    if (application_ && ecrite) repos_->start();
    if (f.placee && (application_ ? ecrite : place != place_)) {
        place_ = place;
        aPlacer_ = true;
        tailleAjustee_ = true;
        if (isVisible()) placer();
    }
    if ((!couche_->vide() || application_) && !tailleAjustee_) {
        tailleAjustee_ = true;
        vue_->setMinimumSize(80, 40);
        const QSize ecart = size() - vue_->size();
        resize(f.largeur + std::max(0, ecart.width()), f.hauteur + std::max(0, ecart.height()));
    }
    // « zoom on », « pan on », « rotate3d on » : l'outil se coche.
    const std::string& outil = figure.figure.outilSouris;
    if (outil != outilProgramme_) {
        outilProgramme_ = outil;
        const QString nom = outil == "zoom"       ? QStringLiteral("zoom-avant")
                            : outil == "pan"      ? QStringLiteral("deplacer")
                            : outil == "rotate3d" ? QStringLiteral("rotation")
                            : outil == "datacursor" ? QStringLiteral("curseur")
                                                  : QString();
        for (QAction* a : findChildren<QAction*>()) {
            if (!a->isCheckable() || !a->actionGroup()) continue;
            if (nom.isEmpty()) a->setChecked(false);
            else if (a->objectName() == nom) a->setChecked(true);
        }
    }
    // Le titre de MATLAB : « Figure 1: Mesures », ou le nom seul quand
    // NumberTitle est 'off'.
    const QString nom = QString::fromStdString(figure.figure.nom);
    if (!figure.figure.titreNumero) setWindowTitle(nom);
    else if (nom.isEmpty()) setWindowTitle(QStringLiteral("Figure %1").arg(numero_));
    else setWindowTitle(QStringLiteral("Figure %1: %2").arg(numero_).arg(nom));
}

// « MenuBar » ne règle que le menu d'office : « If you are using uimenu to
// add menus, the menus you add do appear » (page Figure). La barre se prend
// hors de Position : la fenêtre grandit d'autant.
void FenetreFigure::poserMenus(const matlibre::Figure& f) {
    fichier_->menuAction()->setVisible(!f.sansMenu);
    QString pris;
    if (!f.sansMenu)
        for (const QAction* a : fichier_->actions())
            if (!a->shortcut().isEmpty())
                pris += a->shortcut().toString().section(QLatin1Char('+'), -1);
    menus_->appliquer(f, pris);
    const bool montree = !f.sansMenu || menus_->dansLaBarre();
    if (montree == !menuBar()->isHidden()) return;
    const int avant = menuBar()->isHidden() ? 0 : menuBar()->height();
    menuBar()->setVisible(montree);
    grandir((montree ? menuBar()->sizeHint().height() : 0) - avant);
}

void FenetreFigure::poserBarres(const matlibre::Figure& f) {
    const int avant = barres_->hauteur();
    barres_->appliquer(f);
    if (barres_->hauteur() != avant) grandir(barres_->hauteur() - avant);
}

void FenetreFigure::grandir(int pixels) {
    if (!isVisible() || (windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen))) return;
    resize(width(), height() + pixels);
}

void FenetreFigure::closeEvent(QCloseEvent* evenement) {
    if (fermetureGeree_) {
        evenement->ignore();
        emit fermetureDemandee(numero_);
        return;
    }
    emit fermee(numero_);
    evenement->accept();
}

void FenetreFigure::enregistrerImage() {
    QString chemin = QFileDialog::getSaveFileName(
        this, QStringLiteral("Enregistrer la figure"),
        QStringLiteral("figure%1.png").arg(numero_),
        QStringLiteral("Image PNG (*.png);;Image JPEG (*.jpg)"));
    if (chemin.isEmpty()) return;
    // On peint sur un fond blanc : une image à fond transparent est
    // illisible dans un document, et ce n'est pas ce que rend MATLAB.
    QImage image(vue_->size() * 2, QImage::Format_ARGB32);
    image.setDevicePixelRatio(2.0);
    image.fill(Qt::white);
    vue_->render(&image);
    if (!image.save(chemin))
        QMessageBox::warning(this, QStringLiteral("MatLibre"),
                             QStringLiteral("Impossible d'écrire « %1 ».").arg(chemin));
    else
        statusBar()->showMessage(QStringLiteral("Enregistré : %1").arg(chemin), 4000);
}

void FenetreFigure::copierImage() {
    QImage image(vue_->size() * 2, QImage::Format_ARGB32);
    image.setDevicePixelRatio(2.0);
    image.fill(Qt::white);
    vue_->render(&image);
    QApplication::clipboard()->setImage(image);
    statusBar()->showMessage(QStringLiteral("Figure copiée dans le presse-papiers"), 4000);
}
