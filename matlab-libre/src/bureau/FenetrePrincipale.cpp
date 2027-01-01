// FenetrePrincipale.cpp — la disposition du bureau et ce qui l'anime.
#include "FenetrePrincipale.h"

#include <clocale>
#include <functional>

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFontDatabase>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QClipboard>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QShortcut>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSet>
#include <QSettings>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QThread>
#include <QTimer>
#include <QTreeWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>

#include "ConsoleCommandes.h"
#include "Editeur.h"
#include "EditeurMasque.h"
#include "EditeurVariables.h"
#include "BoitesDialogue.h"
#include "CoucheControles.h"
#include "FenetreFigure.h"
#include "FenetreAide.h"
#include "FenetreInspecteur.h"
#include "FenetreProfileur.h"
#include "FenetreSimulink.h"
#include "Icone.h"
#include "Recherche.h"
#include "Ruban.h"
#include "Theme.h"
#include "VueFigure.h"
#include "matlibre/Pile.h"
#include "matlibre/Version.h"

namespace {

// La taille d'un fichier telle que le panneau de MATLAB l'écrit : des
// kilooctets dès qu'on dépasse le millier, jamais plus de trois chiffres.
QString tailleLisible(qint64 octets) {
    if (octets < 1024) return QStringLiteral("%1 o").arg(octets);
    double valeur = (double)octets / 1024.0;
    const char* unites[] = {"Ko", "Mo", "Go", "To"};
    int k = 0;
    while (valeur >= 1024.0 && k < 3) {
        valeur /= 1024.0;
        ++k;
    }
    return QStringLiteral("%1 %2")
        .arg(valeur, 0, 'f', valeur < 10.0 ? 1 : 0)
        .arg(QLatin1String(unites[k]));
}

// La colonne « Type » : ce que MATLAB y met, en français.
QString typeFichier(const QString& suffixe) {
    const QString s = suffixe.toLower();
    if (s.isEmpty()) return QStringLiteral("Fichier");
    // Court : la colonne partage la largeur du panneau avec le nom, qui
    // passe avant. « Valeurs séparées par des virgules » ne laissait au
    // nom que trois points de suspension.
    if (s == QLatin1String("m")) return QStringLiteral("Fichier M");
    if (s == QLatin1String("mlx")) return QStringLiteral("Live Script");
    if (s == QLatin1String("mat")) return QStringLiteral("Fichier MAT");
    if (s == QLatin1String("fig")) return QStringLiteral("Figure");
    if (s == QLatin1String("svg")) return QStringLiteral("Image SVG");
    if (s == QLatin1String("txt")) return QStringLiteral("Texte");
    if (s == QLatin1String("png") || s == QLatin1String("jpg") ||
        s == QLatin1String("jpeg") || s == QLatin1String("bmp") ||
        s == QLatin1String("gif"))
        return QStringLiteral("Image");
    return QStringLiteral("Fichier %1").arg(suffixe.toUpper());
}

// Un fichier qu'on peut ouvrir dans l'éditeur. On ne se fie pas au
// suffixe seul : un fichier sans extension peut être du texte, et un
// « .dat » peut être binaire. On regarde le début du contenu, comme le
// fait « file ».
bool estFichierTexte(const QString& chemin) {
    QFile f(chemin);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray debut = f.read(4096);
    for (char c : debut) {
        unsigned char o = (unsigned char)c;
        if (o == 0) return false;
        // Les caractères de commande, hors tabulation et fins de ligne.
        if (o < 9 || (o > 13 && o < 32)) return false;
    }
    return true;
}

// Les colonnes de l'espace de travail. Les quatre premières se montrent
// d'elles-mêmes ; les autres se cochent dans le menu de l'en-tête.
enum ColonneEspace { ColNom, ColValeur, ColTaille, ColClasse, ColOctets, ColStatistiques };
const char* const TITRES_ESPACE[] = {"Nom",     "Valeur",  "Taille",  "Classe", "Octets",
                                     "Min",     "Max",     "Étendue", "Moyenne", "Médiane",
                                     "Mode",    "Variance", "Écart type"};
const int COLONNES_ESPACE = ColStatistiques + StatistiquesVariable::Nombre;

// Le nom et la valeur se changent sur place : la case montre un résumé,
// la saisie part de ce qu'on retaperait.
class DelegueEspace : public QStyledItemDelegate {
public:
    DelegueEspace(QObject* parent, std::function<void(QString, int, QString)> valider)
        : QStyledItemDelegate(parent), valider_(std::move(valider)) {}
    void setEditorData(QWidget* editeur, const QModelIndex& i) const override {
        // L'espace de travail se remplit de nouveau après chaque commande,
        // et les lignes se décalent : la saisie garde la variable et le
        // texte qu'elle a trouvés en s'ouvrant.
        auto* champ = qobject_cast<QLineEdit*>(editeur);
        if (!champ || champ->property("variable").isValid()) return;
        const QVariant source = i.data(Qt::UserRole);
        champ->setText(source.isValid() ? source.toString() : i.data(Qt::EditRole).toString());
        champ->setProperty("variable", i.siblingAtColumn(ColNom).data().toString());
        champ->setProperty("depart", champ->text());
    }
    void setModelData(QWidget* editeur, QAbstractItemModel*, const QModelIndex& i) const override {
        if (auto* champ = qobject_cast<QLineEdit*>(editeur))
            if (champ->text() != champ->property("depart").toString())
                valider_(champ->property("variable").toString(), i.column(), champ->text());
    }

private:
    std::function<void(QString, int, QString)> valider_;
};

}  // namespace

FenetrePrincipale::FenetrePrincipale() {
    // QApplication adopte les réglages régionaux du système : en français,
    // printf écrirait « 1,5 » et strtod lirait « 2.5 » comme 2. MATLAB met
    // toujours un point. L'interface, elle, passe par QLocale, qui ne lit
    // pas ce réglage.
    std::setlocale(LC_NUMERIC, "C");
    std::setlocale(LC_TIME, "C");

    setWindowTitle(QStringLiteral("MatLibre %1").arg(QLatin1String(MATLIBRE_VERSION)));
    resize(1280, 820);

    // Le moteur vit dans son fil : la fenêtre reste vivante pendant un calcul.
    filMoteur_ = new QThread(this);
    // Une pile à la mesure de la limite de récursion : celle d'un QThread
    // est celle du système, 512 Ko pour un fil secondaire sous macOS. Sous
    // Windows, une taille donnée à QThread serait engagée d'un coup ; sans
    // elle, le fil prend la réserve de l'exécutable (64 Mo, CMakeLists),
    // engagée au fur et à mesure.
#ifndef Q_OS_WIN
    filMoteur_->setStackSize(static_cast<uint>(matlibre::taillePileInterpreteur));
#endif
    moteur_ = new Moteur();
    moteur_->moveToThread(filMoteur_);
    connect(filMoteur_, &QThread::started, moteur_, &Moteur::demarrer);
    connect(filMoteur_, &QThread::finished, moteur_, &QObject::deleteLater);
    connect(moteur_, &Moteur::sortieProduite, this, &FenetrePrincipale::surSortie);
    connect(moteur_, &Moteur::espaceTravailChange, this,
            &FenetrePrincipale::surEspaceTravail);
    connect(moteur_, &Moteur::variablesRelevees, this,
            &FenetrePrincipale::surVariablesRelevees);
    connect(moteur_, &Moteur::variableDemandee, this, &FenetrePrincipale::ouvrirVariable);
    connect(moteur_, &Moteur::editionDemandee, this, &FenetrePrincipale::surEditionDemandee);
    connect(moteur_, &Moteur::modelesSimulinkChanges, this,
            &FenetrePrincipale::surModelesSimulink);
    connect(moteur_, &Moteur::schemaSimulinkPret, this,
            &FenetrePrincipale::surSchemaSimulink);
    connect(moteur_, &Moteur::figuresChangees, this, &FenetrePrincipale::surFigures);
    connect(moteur_, &Moteur::progresChange, this, [this] {
        for (const auto& boite : moteur_->prendreProgres())
            if (FenetreFigure* f = fenetresFigures_.value(boite.first, nullptr))
                f->controles()->suivreProgres(boite.second);
    });
    connect(moteur_, &Moteur::focusDemande, this, [this](int figure, int controle) {
        FenetreFigure* f = fenetresFigures_.value(figure, nullptr);
        if (!f) return;
        // « The figure containing the component is displayed on top of all other
        // figures » (page focus).
        f->raise();
        f->activateWindow();
        f->controles()->donnerFocus(controle);
    });
    connect(moteur_, &Moteur::dossierChange, this, &FenetrePrincipale::surDossier);
    connect(moteur_, &Moteur::nomsConnus, this,
            [this](const QStringList& noms) { nomsConnus_ = noms; });
    connect(moteur_, &Moteur::commandeFinie, this, &FenetrePrincipale::surCommandeFinie);
    // Une boîte modale que demande le fil de calcul (questdlg, inputdlg,
    // uigetfile...) : elle s'ouvre ici, et sa réponse le réveille.
    connect(moteur_, &Moteur::dialogueDemande, this, [this](const DemandeDialogue& d) {
        ouvrirDialogue(this, d,
                       [m = moteur_](const ReponseDialogue& r) { m->repondreDialogue(r); });
    });
    // Des rappels qui s'exécutent hors commande : occupé le temps qu'ils
    // durent, Ctrl-C les interrompt.
    connect(moteur_, &Moteur::rappelsEnCours, this, [this](bool enCours) {
        rappelEnCours_ = enCours;
        if (enCours && !occupe_) {
            etat_->setText(QStringLiteral("rappel en cours"));
            if (bArreter_) bArreter_->setEnabled(true);
            if (aArreter_) aArreter_->setEnabled(true);
        } else if (!enCours && !occupe_) {
            poserOccupe(false);
        }
        // Les gestes faits a un point d'arret du rappel : aucune commande
        // ne finit apres lui pour les envoyer.
        if (!enCours) {
            envoyerAttenteSimulink();
            envoyerAttenteVariables();
        }
    });
    connect(moteur_, &Moteur::correctionProposee, this,
            [this](const QString& commande) { correctionEnAttente_ = commande; });
    connect(moteur_, &Moteur::effacementDemande, this,
            &FenetrePrincipale::effacerCommandes);
    connect(moteur_, &Moteur::arreteSur, this, &FenetrePrincipale::surArret);
    connect(moteur_, &Moteur::repriseEffectuee, this, &FenetrePrincipale::surReprise);
    connect(moteur_, &Moteur::profilPret, this, &FenetrePrincipale::surProfil);
    connect(moteur_, &Moteur::inspecteurDemande, this, &FenetrePrincipale::montrerInspecteur);
    connect(moteur_, &Moteur::documentationDemandee, this, &FenetrePrincipale::montrerAide);
    connect(moteur_, &Moteur::aidePrete, this, [this](const FicheAide& fiche) {
        if (fenetreAide_) fenetreAide_->poserFiche(fiche);
    });
    connect(moteur_, &Moteur::indexAidePret, this,
            [this](const QVector<EntreeIndexAide>& entrees) {
                if (fenetreAide_) fenetreAide_->poserIndex(entrees);
            });

    construirePanneaux();
    construireMenus();

    etiquetteDossier_ = new QLabel;
    statusBar()->addWidget(etiquetteDossier_, 1);
    etat_ = new QLabel(QStringLiteral("prêt"));
    statusBar()->addPermanentWidget(etat_);

    // La disposition des panneaux et la taille de la fenêtre se retrouvent
    // d'une session à l'autre : c'est ce qu'on attend d'un bureau.
    QSettings reglages;
    restoreGeometry(reglages.value(QStringLiteral("fenetre/geometrie")).toByteArray());
    restoreState(reglages.value(QStringLiteral("fenetre/etat")).toByteArray());

    filMoteur_->start();
    nouveauFichier();
    console_->poserInvite();
    console_->setFocus();
}

FenetrePrincipale::~FenetrePrincipale() {
    // Un fil arrete dans le crochet de debogage n'entendrait pas
    // « quit() » : on le libere d'abord, sinon Qt abandonne le programme
    // sur « QThread: Destroyed while thread is still running ».
    // Un fil qui attend dans uiwait, ou qui calcule, doit aussi repartir.
    if (moteur_->arrete() || moteur_->occupe()) moteur_->libererPourFermeture();
    filMoteur_->quit();
    filMoteur_->wait(3000);
}

void FenetrePrincipale::construirePanneaux() {
    // --- centre : l'éditeur au-dessus, la fenêtre de commandes en dessous.
    // Les proportions sont celles de MATLAB : l'éditeur occupe les deux
    // tiers, la console le reste.
    onglets_ = new QTabWidget;
    onglets_->setTabsClosable(true);
    onglets_->setDocumentMode(true);
    onglets_->setMovable(true);
    connect(onglets_, &QTabWidget::tabCloseRequested, this, [this](int index) {
        // Un onglet modifié ne se ferme pas sans qu'on l'ait dit : la
        // croix le supprimait, et le travail avec.
        if (!peutFermerOnglet(index)) return;
        QWidget* w = onglets_->widget(index);
        onglets_->removeTab(index);
        delete w;
        surveillerFichiers();
        if (onglets_->count() == 0) nouveauFichier();
    });

    console_ = new ConsoleCommandes;
    // La tabulation complete, comme dans la fenetre de commandes de
    // MATLAB : des fichiers entre guillemets, des noms ailleurs.
    console_->definirCompletions([this](const QString& prefixe, bool fichiers) {
        return completions(prefixe, fichiers);
    });
    // Ctrl-C dans la console coupe le calcul, comme sous MATLAB.
    connect(console_, &ConsoleCommandes::interruptionDemandee, this,
            &FenetrePrincipale::interrompre);
    connect(console_, &ConsoleCommandes::commandeValidee, this,
            [this](const QString& commande) {
                historique_->addItem(commande);
                historique_->scrollToBottom();
                if (enPause_) {
                    // Arrêté sur un point d'arrêt : la commande s'évalue
                    // dans l'espace de travail de l'arrêt, sans reprendre.
                    // C'est le « K>> » de MATLAB.
                    // Appel direct, et non en file : le fil de calcul
                    // dort dans le crochet d'arret, sa boucle d'evenements
                    // ne tourne plus — une connexion en file n'arriverait
                    // jamais. « evaluerALArret » ne touche que l'etat
                    // garde par le verrou du moteur.
                    moteur_->evaluerALArret(commande);
                    return;
                }
                poserOccupe(true);
                QMetaObject::invokeMethod(moteur_, "executer", Qt::QueuedConnection,
                                          Q_ARG(QString, commande));
            });

    // Les figures ne sont pas des onglets du bureau : chacune a sa fenêtre,
    // comme sous MATLAB. Le centre ne porte donc que l'éditeur.
    centre_ = new QTabWidget;
    centre_->setDocumentMode(true);
    centre_->addTab(onglets_, iconeDessinee("script", 16), QStringLiteral("Éditeur"));
    // L'éditeur de variables partage la place de l'éditeur, comme sous
    // MATLAB ; son onglet n'est là que si une variable est ouverte.
    variables_ = new EditeurVariables;
    centre_->addTab(variables_, iconeDessinee("variables", 16), QStringLiteral("Variables"));
    centre_->setTabVisible(1, false);
    connect(variables_, &EditeurVariables::commandeDemandee, this,
            &FenetrePrincipale::envoyerDeVariables);
    connect(variables_, &EditeurVariables::suivisChanges, this,
            &FenetrePrincipale::suivreVariables);
    connect(variables_, &EditeurVariables::vide, this, [this] {
        centre_->setTabVisible(1, false);
        centre_->setCurrentWidget(onglets_);
    });

    // Un fichier ouvert peut changer sous l'éditeur : git, un autre
    // éditeur. On regarde quand le disque bouge — un peu après, le temps
    // que l'écriture finisse — et quand la fenêtre reprend la main.
    surveillance_ = new QFileSystemWatcher(this);
    minuterieFichiers_ = new QTimer(this);
    minuterieFichiers_->setSingleShot(true);
    minuterieFichiers_->setInterval(300);
    connect(minuterieFichiers_, &QTimer::timeout, this,
            &FenetrePrincipale::verifierFichiersOuverts);
    connect(surveillance_, &QFileSystemWatcher::fileChanged, minuterieFichiers_,
            qOverload<>(&QTimer::start));
    rechargerSeul_ =
        QSettings().value(QStringLiteral("editeur/rechargerSeul"), true).toBool();

    // La console porte son titre, comme un panneau de MATLAB.
    auto* boiteConsole = new QWidget;
    auto* dispositionConsole = new QVBoxLayout(boiteConsole);
    dispositionConsole->setContentsMargins(0, 0, 0, 0);
    dispositionConsole->setSpacing(0);
    auto* titreConsole = new QLabel(QStringLiteral("  Fenêtre de commandes"));
    titreConsole->setStyleSheet(
        QStringLiteral("background:%1; padding:5px 4px; border-bottom:1px solid %2;")
            .arg(theme::titrePanneau().name(), theme::bordure().name()));
    dispositionConsole->addWidget(titreConsole);
    dispositionConsole->addWidget(console_, 1);

    auto* separateur = new QSplitter(Qt::Vertical);
    separateur->addWidget(centre_);
    separateur->addWidget(boiteConsole);
    separateur->setStretchFactor(0, 2);
    separateur->setStretchFactor(1, 1);
    separateur->setSizes({520, 260});
    setCentralWidget(separateur);

    // --- panneaux, disposés comme le bureau de MATLAB ---------------------
    listeFichiers_ = new QTreeWidget;
    listeFichiers_->setColumnCount(3);
    listeFichiers_->setHeaderLabels(
        {QStringLiteral("Nom"), QStringLiteral("Taille"), QStringLiteral("Type")});
    listeFichiers_->setRootIsDecorated(false);
    listeFichiers_->setAlternatingRowColors(true);
    listeFichiers_->setUniformRowHeights(true);
    listeFichiers_->setIconSize(QSize(16, 16));
    // Le nom prend la place qui reste ; taille et type se serrent sur leur
    // contenu. Sans cela, trois colonnes de largeur égale coupaient les
    // noms de fichiers dès le huitième caractère.
    listeFichiers_->header()->setStretchLastSection(true);
    listeFichiers_->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    listeFichiers_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    listeFichiers_->setColumnWidth(0, 150);
    // Le clic droit ouvre le menu du dossier courant, comme dans MATLAB :
    // creer, renommer, supprimer, executer, copier le chemin.
    listeFichiers_->setContextMenuPolicy(Qt::CustomContextMenu);
    listeFichiers_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    connect(listeFichiers_, &QTreeWidget::customContextMenuRequested, this,
            &FenetrePrincipale::menuDossierCourant);
    // F2 renomme, Suppr supprime : les raccourcis de l'explorateur, que
    // MATLAB reprend.
    {
        auto* renommer = new QShortcut(QKeySequence(Qt::Key_F2), listeFichiers_);
        renommer->setContext(Qt::WidgetShortcut);
        connect(renommer, &QShortcut::activated, this, [this] { renommerSelection(); });
        auto* supprimer = new QShortcut(QKeySequence(QKeySequence::Delete), listeFichiers_);
        supprimer->setContext(Qt::WidgetShortcut);
        connect(supprimer, &QShortcut::activated, this, [this] { supprimerSelection(); });
    }
    connect(listeFichiers_, &QTreeWidget::itemDoubleClicked, this,
            [this](QTreeWidgetItem*, int) { ouvrirDepuisListe(); });
    auto* dockFichiers = new QDockWidget(QStringLiteral("Dossier courant"), this);
    dockFichiers->setWidget(listeFichiers_);
    dockFichiers->setObjectName(QStringLiteral("dockFichiers"));
    addDockWidget(Qt::LeftDockWidgetArea, dockFichiers);

    tableVariables_ = new QTableWidget(0, COLONNES_ESPACE);
    {
        QStringList titres;
        for (const char* t : TITRES_ESPACE) titres << QString::fromUtf8(t);
        tableVariables_->setHorizontalHeaderLabels(titres);
    }
    tableVariables_->horizontalHeader()->setStretchLastSection(true);
    tableVariables_->verticalHeader()->setVisible(false);
    // Un second clic sur le nom ou la valeur d'une ligne choisie, ou F2 : on
    // renomme la variable, on change sa valeur.
    tableVariables_->setEditTriggers(QAbstractItemView::SelectedClicked |
                                     QAbstractItemView::EditKeyPressed);
    tableVariables_->setItemDelegate(new DelegueEspace(
        tableVariables_, [this](const QString& nom, int colonne, const QString& texte) {
            if (colonne == ColNom) renommerVariable(nom, texte.trimmed());
            else if (!texte.trimmed().isEmpty())
                envoyerDeVariables(QStringLiteral("%1 = %2;").arg(nom, texte.trimmed()));
        }));
    tableVariables_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tableVariables_, &QWidget::customContextMenuRequested, this,
            &FenetrePrincipale::menuEspaceTravail);
    tableVariables_->horizontalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tableVariables_->horizontalHeader(), &QWidget::customContextMenuRequested, this,
            &FenetrePrincipale::menuColonnesEspace);
    {
        auto* supprimer = new QShortcut(QKeySequence(QKeySequence::Delete), tableVariables_);
        supprimer->setContext(Qt::WidgetShortcut);
        connect(supprimer, &QShortcut::activated, this, [this] { supprimerVariables(); });
    }
    tableVariables_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableVariables_->setAlternatingRowColors(true);
    tableVariables_->setShowGrid(false);
    // Double-clic sur une variable : elle s'ouvre dans l'éditeur de
    // variables, comme sous MATLAB.
    connect(tableVariables_, &QTableWidget::itemDoubleClicked, this,
            [this](QTableWidgetItem* item) {
                QTableWidgetItem* nom = tableVariables_->item(item->row(), 0);
                if (nom) ouvrirVariable(nom->text());
            });
    auto* dockVariables = new QDockWidget(QStringLiteral("Espace de travail"), this);
    dockVariables->setWidget(tableVariables_);
    dockVariables->setObjectName(QStringLiteral("dockVariables"));
    addDockWidget(Qt::RightDockWidgetArea, dockVariables);

    historique_ = new QListWidget;
    historique_->setAlternatingRowColors(true);
    connect(historique_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem* item) { envoyer(item->text()); });
    listePointsArret_ = new QListWidget;
    listePointsArret_->setAlternatingRowColors(true);
    connect(listePointsArret_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem* item) {
                // « fichier.m : 12 » — on ouvre le fichier a cette ligne.
                QStringList morceaux = item->text().split(QStringLiteral(" : "));
                if (morceaux.size() != 2) return;
                QString chemin = QDir(dossierCourant_).filePath(morceaux[0]);
                if (!QFileInfo::exists(chemin)) return;
                ouvrirFichier(chemin);
                if (Editeur* e = editeurCourant()) {
                    QTextCursor c(e->document()->findBlockByNumber(morceaux[1].toInt() - 1));
                    e->setTextCursor(c);
                    e->centerCursor();
                }
            });
    auto* dockPointsArret = new QDockWidget(QStringLiteral("Points d'arrêt"), this);
    dockPointsArret->setWidget(listePointsArret_);
    dockPointsArret->setObjectName(QStringLiteral("dockPointsArret"));
    addDockWidget(Qt::RightDockWidgetArea, dockPointsArret);

    auto* dockHistorique = new QDockWidget(QStringLiteral("Historique des commandes"), this);
    dockHistorique->setWidget(historique_);
    dockHistorique->setObjectName(QStringLiteral("dockHistorique"));
    addDockWidget(Qt::RightDockWidgetArea, dockHistorique);
    // L'espace de travail occupe le haut, l'historique le bas — MATLAB.
    // Les largeurs comptent autant que les hauteurs : sans elles, Qt donne
    // aux panneaux de droite la largeur de leur contenu minimal, et leur
    // titre lui-meme se retrouve reduit a « ... ».
    listeFichiers_->setMinimumWidth(240);
    tableVariables_->setMinimumWidth(260);
    historique_->setMinimumWidth(260);
    resizeDocks({dockVariables, dockHistorique}, {520, 260}, Qt::Vertical);
    // Le dossier courant porte trois colonnes : à 240 pixels, « Type » se
    // retrouvait coupé au troisième caractère.
    resizeDocks({dockFichiers, dockVariables, dockHistorique}, {300, 330, 330},
                Qt::Horizontal);
    // Les colonnes de l'espace de travail : « Valeur » prend la place qui
    // reste, les trois autres celle qu'il leur faut.
    tableVariables_->horizontalHeader()->setSectionResizeMode(
        0, QHeaderView::ResizeToContents);
    tableVariables_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tableVariables_->horizontalHeader()->setSectionResizeMode(
        2, QHeaderView::ResizeToContents);
    tableVariables_->horizontalHeader()->setSectionResizeMode(
        3, QHeaderView::ResizeToContents);
    // Les colonnes montrées la dernière fois.
    const QStringList montrees = QSettings()
                                     .value(QStringLiteral("espaceTravail/colonnes"),
                                            QStringList{QStringLiteral("1"), QStringLiteral("2"),
                                                        QStringLiteral("3")})
                                     .toStringList();
    for (int j = 1; j < COLONNES_ESPACE; ++j)
        tableVariables_->setColumnHidden(j, !montrees.contains(QString::number(j)));
    ignorerNaN_ = QSettings().value(QStringLiteral("espaceTravail/ignorerNaN"), false).toBool();
    for (int j = ColStatistiques; j < COLONNES_ESPACE; ++j)
        if (!tableVariables_->isColumnHidden(j)) {
            reglerStatistiques();
            break;
        }
}

void FenetrePrincipale::construireMenus() {
    QMenu* fichier = menuBar()->addMenu(QStringLiteral("&Fichier"));
    QAction* aNouveau = fichier->addAction(iconeDessinee("nouveau", 16),
                                           QStringLiteral("&Nouveau script"), this,
                                           &FenetrePrincipale::nouveauFichier);
    aNouveau->setShortcut(QKeySequence::New);
    QAction* aOuvrir = fichier->addAction(iconeDessinee("ouvrir", 16),
                                          QStringLiteral("&Ouvrir…"), this,
                                          &FenetrePrincipale::ouvrirParDialogue);
    aOuvrir->setShortcut(QKeySequence::Open);
    QAction* aEnregistrer = fichier->addAction(iconeDessinee("enregistrer", 16),
                                               QStringLiteral("&Enregistrer"), this,
                                               &FenetrePrincipale::enregistrer);
    aEnregistrer->setShortcut(QKeySequence::Save);
    fichier->addAction(QStringLiteral("Enregistrer &sous…"), this,
                       &FenetrePrincipale::enregistrerSous);
    fichier->addSeparator();
    fichier->addAction(iconeDessinee("dossier", 16), QStringLiteral("Changer de &dossier…"),
                       this, &FenetrePrincipale::changerDossierParDialogue);
    fichier->addSeparator();
    QAction* aQuitter = fichier->addAction(QStringLiteral("&Quitter"), this, &QWidget::close);
    aQuitter->setShortcut(QKeySequence::Quit);

    QAction* aRecharger =
        fichier->addAction(QStringLiteral("Recharger les fichiers modifiés ailleurs"));
    aRecharger->setObjectName(QStringLiteral("rechargerSeul"));
    aRecharger->setCheckable(true);
    aRecharger->setChecked(rechargerSeul_);
    aRecharger->setToolTip(QStringLiteral("Un fichier sans modification en attente se "
                                          "recharge de lui-même ; sinon MatLibre demande"));
    connect(aRecharger, &QAction::toggled, this, [this](bool coche) {
        rechargerSeul_ = coche;
        QSettings().setValue(QStringLiteral("editeur/rechargerSeul"), coche);
        verifierFichiersOuverts();
    });

    QMenu* edition = menuBar()->addMenu(QStringLiteral("&Édition"));
    edition->addAction(QStringLiteral("&Annuler"), QKeySequence::Undo, this, [this] {
        if (centre_->currentWidget() == variables_) return;   // rien à y annuler
        if (Editeur* e = editeurCourant()) e->undo();
    });
    edition->addAction(QStringLiteral("&Rétablir"), QKeySequence::Redo, this, [this] {
        if (centre_->currentWidget() == variables_) return;
        if (Editeur* e = editeurCourant()) e->redo();
    });
    edition->addSeparator();
    edition->addAction(QStringLiteral("&Copier"), QKeySequence::Copy, this, [this] {
        // L'onglet qu'on voit : une variable, ou un script.
        if (centre_->currentWidget() == variables_) {
            if (OngletVariable* o = variables_->ongletCourant()) o->copier();
            return;
        }
        if (Editeur* e = editeurCourant()) e->copy();
    });
    edition->addAction(QStringLiteral("Co&ller"), QKeySequence::Paste, this, [this] {
        if (centre_->currentWidget() == variables_) {
            if (OngletVariable* o = variables_->ongletCourant()) o->coller();
            return;
        }
        if (Editeur* e = editeurCourant()) e->paste();
    });
    edition->addSeparator();
    // Ctrl-R et Ctrl-T : les raccourcis de MATLAB pour commenter.
    edition->addAction(QStringLiteral("Co&mmenter"), QKeySequence(QStringLiteral("Ctrl+R")),
                       this, &FenetrePrincipale::commenterSelection);
    edition->addAction(QStringLiteral("Dé&commenter"), QKeySequence(QStringLiteral("Ctrl+T")),
                       this, &FenetrePrincipale::decommenterSelection);
    edition->addSeparator();
    // Ctrl-F : « Rechercher et remplacer », comme dans l'editeur de MATLAB.
    // F3 continue la recherche sans rouvrir la fenetre.
    edition->addAction(QStringLiteral("&Rechercher et remplacer…"),
                       QKeySequence(QKeySequence::Find), this,
                       &FenetrePrincipale::ouvrirRecherche);
    edition->addAction(QStringLiteral("Rechercher le &suivant"),
                       QKeySequence(QKeySequence::FindNext), this,
                       &FenetrePrincipale::chercherSuivant);
    edition->addSeparator();
    edition->addAction(QStringLiteral("Effacer la fenêtre de commandes"),
                       QKeySequence(QStringLiteral("Ctrl+L")), this,
                       &FenetrePrincipale::effacerCommandes);

    QMenu* executer = menuBar()->addMenu(QStringLiteral("E&xécuter"));
    QAction* aExecuter = executer->addAction(iconeDessinee("executer", 16),
                                             QStringLiteral("Exécuter le script"), this,
                                             &FenetrePrincipale::executerScript);
    aExecuter->setShortcut(Qt::Key_F5);
    QAction* aSelection = executer->addAction(iconeDessinee("selection", 16),
                                              QStringLiteral("Exécuter la sélection"), this,
                                              &FenetrePrincipale::executerSelection);
    aSelection->setShortcut(Qt::Key_F9);
    executer->addSeparator();
    aArreter_ = executer->addAction(iconeDessinee("arret", 16),
                                    QStringLiteral("&Interrompre le calcul"), this,
                                    &FenetrePrincipale::interrompre);
    aArreter_->setEnabled(false);

    // « Exécuter et chronométrer » vit dans le menu Exécuter, comme
    // « Run and Time » vit dans l'onglet Éditeur de MATLAB.
    executer->addSeparator();
    QAction* aChronometrer =
        executer->addAction(iconeDessinee("chronometre", 16),
                            QStringLiteral("Exécuter et chronométrer"), this,
                            &FenetrePrincipale::executerEtChronometrer);
    aChronometrer->setShortcut(QKeySequence(QStringLiteral("Ctrl+F5")));

    QMenu* debogage = menuBar()->addMenu(QStringLiteral("&Déboguer"));
    aContinuer_ = debogage->addAction(iconeDessinee("continuer", 16),
                                      QStringLiteral("&Continuer"), this,
                                      &FenetrePrincipale::continuerExecution);
    aContinuer_->setShortcut(Qt::Key_F5 | Qt::ShiftModifier);
    aPasAPas_ = debogage->addAction(iconeDessinee("pasapas", 16),
                                    QStringLiteral("&Pas à pas"), this,
                                    &FenetrePrincipale::pasAPas);
    aPasAPas_->setShortcut(Qt::Key_F10);
    aEntrer_ = debogage->addAction(iconeDessinee("entrer", 16),
                                   QStringLiteral("&Entrer dedans"), this,
                                   &FenetrePrincipale::entrerDedans);
    aEntrer_->setShortcut(Qt::Key_F11);
    aSortir_ = debogage->addAction(iconeDessinee("sortir", 16),
                                   QStringLiteral("&Sortir de"), this,
                                   &FenetrePrincipale::sortirDe);
    aSortir_->setShortcut(Qt::Key_F11 | Qt::ShiftModifier);
    aQuitterDebug_ = debogage->addAction(iconeDessinee("arret", 16),
                                         QStringLiteral("&Arrêter le débogage"), this,
                                         &FenetrePrincipale::quitterDebogage);
    debogage->addSeparator();
    debogage->addAction(iconeDessinee("pointarret", 16),
                        QStringLiteral("Basculer un point d'arrêt"),
                        QKeySequence(Qt::Key_F12), this, [this] {
                            if (Editeur* e = editeurCourant())
                                e->basculerPointArret(e->textCursor().blockNumber() + 1);
                        });
    debogage->addAction(QStringLiteral("Retirer tous les points d'arrêt"), this,
                        &FenetrePrincipale::retirerTousPointsArret);
    debogage->addSeparator();
    debogage->addAction(iconeDessinee("chronometre", 16),
                        QStringLiteral("Ouvrir le profileur"), this,
                        &FenetrePrincipale::montrerProfileur);
    activerCommandesDebogueur(false);

    QMenu* aide = menuBar()->addMenu(QStringLiteral("&Aide"));
    QAction* aDocumentation =
        aide->addAction(iconeDessinee("aide", 16), QStringLiteral("&Documentation"), this,
                        [this] { montrerAide(QString()); });
    aDocumentation->setShortcut(QKeySequence(QStringLiteral("Ctrl+F1")));
    QAction* aAideMot = aide->addAction(QStringLiteral("Aide sur le &mot courant"), this,
                                        &FenetrePrincipale::aideSurMotCourant);
    aAideMot->setShortcut(Qt::Key_F1);
    aide->addSeparator();
    aide->addAction(QStringLiteral("À propos de MatLibre"), this,
                    &FenetrePrincipale::aPropos);

    QMenu* affichage = menuBar()->addMenu(QStringLiteral("&Affichage"));
    // La coche dit si le ruban est visible. Elle partait décochée, ruban
    // affiché, si bien qu'elle disait l'inverse de ce qu'on voyait ; elle
    // est relue à chaque ouverture du menu, le ruban ayant pu changer.
    QAction* afficherRuban = affichage->addAction(QStringLiteral("Afficher le &ruban"));
    afficherRuban->setObjectName(QStringLiteral("afficherRuban"));
    afficherRuban->setCheckable(true);
    afficherRuban->setChecked(true);
    connect(afficherRuban, &QAction::triggered, this, [this](bool coche) {
        if (ruban_) ruban_->setVisible(coche);
    });
    connect(affichage, &QMenu::aboutToShow, this, [this, afficherRuban] {
        if (ruban_) afficherRuban->setChecked(ruban_->isVisible());
    });
    affichage->addAction(QStringLiteral("Rétablir la disposition par défaut"), this, [this] {
        for (QDockWidget* d : findChildren<QDockWidget*>()) d->show();
        QSettings().remove(QStringLiteral("fenetre/etat"));
    });

    // Le ruban : des onglets et des groupes nommes, comme MATLAB. Il tient
    // lieu de barre d'outils, et porte les memes actions que les menus.
    ruban_ = new Ruban;
    auto* barre = new QToolBar(QStringLiteral("Ruban"));
    barre->setObjectName(QStringLiteral("barreRuban"));
    barre->setMovable(false);
    barre->setFloatable(false);
    barre->addWidget(ruban_);
    barre->setStyleSheet(QStringLiteral("QToolBar { padding:0; spacing:0; }"));
    addToolBar(Qt::TopToolBarArea, barre);

    auto* fichierGroupe = new GroupeRuban(QStringLiteral("Fichier"));
    connect(fichierGroupe->ajouter(QStringLiteral("Nouveau\nscript"), QStringLiteral("nouveau"),
                          QStringLiteral("Nouveau script (Ctrl+N)")),
            &QToolButton::clicked, aNouveau, &QAction::trigger);
    connect(fichierGroupe->ajouter(QStringLiteral("Ouvrir"), QStringLiteral("ouvrir"),
                          QStringLiteral("Ouvrir un fichier (Ctrl+O)")),
            &QToolButton::clicked, aOuvrir, &QAction::trigger);
    connect(fichierGroupe->ajouter(QStringLiteral("Enregistrer"), QStringLiteral("enregistrer"),
                          QStringLiteral("Enregistrer (Ctrl+S)")),
            &QToolButton::clicked, aEnregistrer, &QAction::trigger);
    ruban_->ajouterGroupe(QStringLiteral("Accueil"), fichierGroupe);

    auto* variablesGroupe = new GroupeRuban(QStringLiteral("Variable"));
    QToolButton* bEspace = variablesGroupe->ajouter(
        QStringLiteral("Espace de\ntravail"), QStringLiteral("variables"),
        QStringLiteral("Afficher l'espace de travail"));
    connect(bEspace, &QToolButton::clicked, this, [this] { envoyer(QStringLiteral("whos")); });
    QToolButton* bVider = variablesGroupe->ajouter(
        QStringLiteral("Effacer les\nvariables"), QStringLiteral("effacer"),
        QStringLiteral("clear"));
    connect(bVider, &QToolButton::clicked, this, [this] { envoyer(QStringLiteral("clear")); });
    ruban_->ajouterGroupe(QStringLiteral("Accueil"), variablesGroupe);

    auto* codeGroupe = new GroupeRuban(QStringLiteral("Code"));
    connect(codeGroupe->ajouter(QStringLiteral("Exécuter"), QStringLiteral("executer"),
                          QStringLiteral("Exécuter le script (F5)")),
            &QToolButton::clicked, aExecuter, &QAction::trigger);
    connect(codeGroupe->ajouter(QStringLiteral("Exécuter la\nsélection"), QStringLiteral("selection"),
                          QStringLiteral("Exécuter la sélection (F9)")),
            &QToolButton::clicked, aSelection, &QAction::trigger);
    connect(codeGroupe->ajouter(QStringLiteral("Exécuter et\nchronométrer"),
                                QStringLiteral("chronometre"),
                                QStringLiteral("Mesurer le script ligne à ligne (Ctrl+F5)")),
            &QToolButton::clicked, this, &FenetrePrincipale::executerEtChronometrer);
    bArreter_ = codeGroupe->ajouter(QStringLiteral("Arrêter"), QStringLiteral("arret"),
                                    QStringLiteral("Interrompre le calcul (Ctrl+C)"));
    bArreter_->setObjectName(QStringLiteral("boutonArreter"));
    bArreter_->setEnabled(false);
    connect(bArreter_, &QToolButton::clicked, this, &FenetrePrincipale::interrompre);
    QToolButton* bEffacer = codeGroupe->ajouter(QStringLiteral("Effacer les\ncommandes"),
                                                QStringLiteral("effacer"),
                                                QStringLiteral("clc"));
    connect(bEffacer, &QToolButton::clicked, this, &FenetrePrincipale::effacerCommandes);
    ruban_->ajouterGroupe(QStringLiteral("Accueil"), codeGroupe);

    auto* environnementGroupe = new GroupeRuban(QStringLiteral("Environnement"));
    QToolButton* bDossier = environnementGroupe->ajouter(
        QStringLiteral("Dossier\ncourant"), QStringLiteral("dossier"),
        QStringLiteral("Changer de dossier courant"));
    connect(bDossier, &QToolButton::clicked, this,
            &FenetrePrincipale::changerDossierParDialogue);
    QToolButton* bProfileur = environnementGroupe->ajouter(
        QStringLiteral("Profileur"), QStringLiteral("chronometre"),
        QStringLiteral("Ouvrir le profileur : où passe le temps"));
    connect(bProfileur, &QToolButton::clicked, this, &FenetrePrincipale::montrerProfileur);
    ruban_->ajouterGroupe(QStringLiteral("Accueil"), environnementGroupe);

    auto* debogageGroupe = new GroupeRuban(QStringLiteral("Déboguer"));
    connect(debogageGroupe->ajouter(QStringLiteral("Continuer"), QStringLiteral("continuer"),
                                    QStringLiteral("Reprendre l'exécution (Maj+F5)")),
            &QToolButton::clicked, aContinuer_, &QAction::trigger);
    connect(debogageGroupe->ajouter(QStringLiteral("Pas à\npas"), QStringLiteral("pasapas"),
                                    QStringLiteral("Exécuter la ligne suivante (F10)")),
            &QToolButton::clicked, aPasAPas_, &QAction::trigger);
    connect(debogageGroupe->ajouter(QStringLiteral("Entrer\ndedans"), QStringLiteral("entrer"),
                                    QStringLiteral("Entrer dans l'appel (F11)")),
            &QToolButton::clicked, aEntrer_, &QAction::trigger);
    connect(debogageGroupe->ajouter(QStringLiteral("Sortir\nde"), QStringLiteral("sortir"),
                                    QStringLiteral("Sortir de la fonction (Maj+F11)")),
            &QToolButton::clicked, aSortir_, &QAction::trigger);
    connect(debogageGroupe->ajouter(QStringLiteral("Arrêter"), QStringLiteral("arret"),
                                    QStringLiteral("Arrêter le débogage")),
            &QToolButton::clicked, aQuitterDebug_, &QAction::trigger);
    ruban_->ajouterGroupe(QStringLiteral("Accueil"), debogageGroupe);

    // MATLAB donne a Simulink sa place dans le ruban de l'accueil : c'est
    // par la qu'on l'ouvre, et c'est ce qu'on cherche des yeux.
    auto* simulinkGroupe = new GroupeRuban(QStringLiteral("Simulink"));
    QToolButton* bSimulink = simulinkGroupe->ajouter(
        QStringLiteral("Simulink"), QStringLiteral("simulink"),
        QStringLiteral("Bibliothèque de blocs et modèles de l'espace de travail"));
    connect(bSimulink, &QToolButton::clicked, this, &FenetrePrincipale::montrerSimulink);
    QToolButton* bModele = simulinkGroupe->ajouter(
        QStringLiteral("Nouveau\nmodèle"), QStringLiteral("modele"),
        QStringLiteral("Ouvrir un modèle vide dans l'éditeur Simulink"));
    // Comme le « Blank Model » de MATLAB : la fenêtre Simulink s'ouvre sur
    // un modèle vide, prêt à recevoir des blocs.
    connect(bModele, &QToolButton::clicked, this, [this] {
        montrerSimulink();
        fenetreSimulink()->nouveauModele();
    });
    ruban_->ajouterGroupe(QStringLiteral("Accueil"), simulinkGroupe);

    auto* aideGroupe = new GroupeRuban(QStringLiteral("Ressources"));
    QToolButton* bAide = aideGroupe->ajouter(
        QStringLiteral("Aide"), QStringLiteral("aide"),
        QStringLiteral("Ouvrir la documentation (F1)"));
    connect(bAide, &QToolButton::clicked, this, [this] { montrerAide(QString()); });
    ruban_->ajouterGroupe(QStringLiteral("Accueil"), aideGroupe);

    // Onglet TRACÉS : les tracés courants, appliqués à la variable choisie
    // dans l'espace de travail — c'est ce que fait MATLAB.
    auto* tracesGroupe = new GroupeRuban(QStringLiteral("Tracés"));
    struct Trace { const char* libelle; const char* dessin; const char* fonction; };
    const Trace traces[] = {{"plot", "trace", "plot"},   {"bar", "barres", "bar"},
                            {"stem", "trace", "stem"},   {"stairs", "trace", "stairs"},
                            {"area", "trace", "area"},   {"histogram", "barres", "histogram"},
                            {"semilogy", "trace", "semilogy"}};
    for (const Trace& t : traces) {
        QToolButton* b = tracesGroupe->ajouter(QLatin1String(t.libelle),
                                               QLatin1String(t.dessin),
                                               QStringLiteral("Tracer la variable "
                                                              "sélectionnée"));
        QString fonction = QLatin1String(t.fonction);
        connect(b, &QToolButton::clicked, this, [this, fonction] { tracerSelection(fonction); });
    }
    ruban_->ajouterGroupe(QStringLiteral("Tracés"), tracesGroupe);
}

Editeur* FenetrePrincipale::editeurCourant() const {
    return qobject_cast<Editeur*>(onglets_->currentWidget());
}

void FenetrePrincipale::nouveauFichier() {
    auto* editeur = new Editeur;
    editeur->definirTitre(nomSansTitre());
    ajouterOnglet(editeur);
}

// « Untitled.m », le nom de la page d'EDIT, puis Untitled2.m, Untitled3.m…
// tant qu'un onglet ou un fichier du dossier courant le porte. C'est aussi un
// nom de script valable : il s'appelle par son nom une fois enregistré.
QString FenetrePrincipale::nomSansTitre() const {
    QStringList pris;
    for (int k = 0; k < onglets_->count(); ++k)
        if (auto* e = qobject_cast<Editeur*>(onglets_->widget(k))) pris << e->titre();
    const QDir dossier(dossierCourant_);
    QString nom = QStringLiteral("Untitled.m");
    for (int k = 2; pris.contains(nom, Qt::CaseInsensitive) || dossier.exists(nom); ++k)
        nom = QStringLiteral("Untitled%1.m").arg(k);
    return nom;
}

void FenetrePrincipale::ajouterOnglet(Editeur* editeur) {
    connect(editeur, &Editeur::pointArretBascule, this, &FenetrePrincipale::surPointArret);
    // Une étoile à côté du nom tant que des modifications attendent.
    connect(editeur->document(), &QTextDocument::modificationChanged, this,
            [this, editeur] { majTitreOnglet(editeur); });
    onglets_->addTab(editeur, editeur->titre());
    onglets_->setCurrentWidget(editeur);
    centre_->setCurrentWidget(onglets_);
    editeur->setFocus();
    surveillerFichiers();
}

void FenetrePrincipale::majTitreOnglet(Editeur* editeur) {
    const int rang = onglets_->indexOf(editeur);
    if (rang < 0) return;
    onglets_->setTabText(rang, editeur->titre() + (editeur->document()->isModified()
                                                       ? QStringLiteral("*")
                                                       : QString()));
    onglets_->setTabToolTip(rang, editeur->fichier());
}

void FenetrePrincipale::ouvrirFichier(const QString& demande) {
    // Un seul nom par fichier : « ./f.m », ou « C:\d\f.m » que donne EDIT sous
    // Windows, ouvriraient sinon un second onglet sur le même.
    const QString chemin =
        QDir::cleanPath(QFileInfo(QDir::fromNativeSeparators(demande)).absoluteFilePath());
    for (int k = 0; k < onglets_->count(); ++k) {
        auto* e = qobject_cast<Editeur*>(onglets_->widget(k));
        if (e && e->fichier() == chemin) {
            onglets_->setCurrentIndex(k);
            centre_->setCurrentWidget(onglets_);
            return;
        }
    }
    auto* editeur = new Editeur;
    if (!editeur->chargerFichier(chemin)) {
        delete editeur;
        QMessageBox::warning(this, QStringLiteral("MatLibre"),
                             QStringLiteral("Impossible d'ouvrir « %1 ».").arg(chemin));
        return;
    }
    ajouterOnglet(editeur);
}

void FenetrePrincipale::ouvrirParDialogue() {
    QString chemin = QFileDialog::getOpenFileName(
        this, QStringLiteral("Ouvrir un script"), dossierCourant_,
        QStringLiteral("Scripts MATLAB (*.m);;Tous les fichiers (*)"));
    if (!chemin.isEmpty()) ouvrirFichier(chemin);
}

// Double-clic dans le dossier courant : MATLAB n'ouvre pas tout dans
// l'éditeur, il fait ce que le type de fichier appelle — un dossier s'y
// entre, un .m s'édite, un .mat se charge, une image et une figure
// s'affichent. C'est ce qu'on reproduit ici.
void FenetrePrincipale::ouvrirDepuisListe() {
    QTreeWidgetItem* item = listeFichiers_->currentItem();
    if (!item) return;
    QString chemin = QDir(dossierCourant_).filePath(item->text(0));
    QFileInfo info(chemin);
    if (info.isDir()) {
        QMetaObject::invokeMethod(moteur_, "changerDossier", Qt::QueuedConnection,
                                  Q_ARG(QString, QDir(chemin).absolutePath()));
        return;
    }
    const QString suffixe = info.suffix().toLower();
    // Le chemin part dans une commande : les apostrophes s'y doublent.
    QString cite = QDir::toNativeSeparators(info.absoluteFilePath());
    cite.replace(QLatin1String("'"), QLatin1String("''"));

    if (suffixe == QLatin1String("mat")) {
        // MATLAB charge le fichier dans l'espace de travail.
        envoyer(QStringLiteral("load('%1')").arg(cite));
        return;
    }
    if (suffixe == QLatin1String("fig")) {
        // Le .fig de MathWorks est un fichier MAT qui porte leur modèle
        // d'objets graphiques ; MatLibre n'a pas ce modèle, et ne prétend
        // pas le lire. On le dit plutôt que d'ouvrir une fenêtre vide.
        etat_->setText(QStringLiteral("MatLibre ne lit pas les figures .fig de MATLAB ; "
                                      "les figures s'enregistrent en SVG ou en PNG"));
        return;
    }
    static const QStringList images = {QStringLiteral("png"),  QStringLiteral("jpg"),
                                       QStringLiteral("jpeg"), QStringLiteral("bmp"),
                                       QStringLiteral("gif"),  QStringLiteral("tif"),
                                       QStringLiteral("tiff")};
    if (images.contains(suffixe)) {
        // « imshow » ouvre la figure, comme le visualiseur de MATLAB.
        envoyer(QStringLiteral("figure; imshow(imread('%1')); title('%2')")
                    .arg(cite, info.fileName()));
        return;
    }
    if (suffixe == QLatin1String("csv")) {
        // MATLAB propose l'outil d'importation ; à défaut, on lit le
        // tableau dans une variable qui porte le nom du fichier.
        QString nom = info.completeBaseName();
        nom.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_]")), QStringLiteral("_"));
        if (nom.isEmpty() || nom[0].isDigit()) nom = QStringLiteral("X") + nom;
        envoyer(QStringLiteral("%1 = readmatrix('%2')").arg(nom, cite));
        return;
    }
    // Le reste s'édite, à condition d'être du texte : déverser les octets
    // d'un binaire dans l'éditeur ne rend service à personne.
    if (!estFichierTexte(chemin)) {
        etat_->setText(QStringLiteral("%1 n'est pas un fichier texte")
                           .arg(info.fileName()));
        return;
    }
    ouvrirFichier(chemin);
}

void FenetrePrincipale::enregistrer() {
    if (Editeur* editeur = editeurCourant()) enregistrerEditeur(editeur);
}

bool FenetrePrincipale::enregistrerEditeur(Editeur* editeur) {
    if (editeur->fichier().isEmpty()) {
        onglets_->setCurrentWidget(editeur);
        enregistrerSous();
        return !editeur->fichier().isEmpty();
    }
    if (editeur->etatDisque() == Editeur::Disque::Change) {
        // Écrire sans rien dire effacerait le travail de l'autre programme.
        QMessageBox boite(QMessageBox::Warning, QStringLiteral("MatLibre"),
                          QStringLiteral("« %1 » a été modifié en dehors de MatLibre depuis "
                                         "sa lecture.").arg(editeur->titre()),
                          QMessageBox::NoButton, this);
        QPushButton* ecraser =
            boite.addButton(QStringLiteral("Écraser le fichier"), QMessageBox::DestructiveRole);
        QPushButton* recharger = boite.addButton(QStringLiteral("Recharger le fichier"),
                                                 QMessageBox::AcceptRole);
        boite.addButton(QMessageBox::Cancel);
        boite.setDefaultButton(QMessageBox::Cancel);
        verificationEnCours_ = true;
        boite.exec();
        verificationEnCours_ = false;
        if (boite.clickedButton() == recharger) {
            editeur->rechargerFichier();
            majTitreOnglet(editeur);
            return true;
        }
        if (boite.clickedButton() != ecraser) return false;
    }
    if (!editeur->enregistrerFichier(editeur->fichier())) {
        etat_->setText(QStringLiteral("impossible d'écrire %1").arg(editeur->fichier()));
        return false;
    }
    etat_->setText(QStringLiteral("enregistré : %1").arg(editeur->fichier()));
    majTitreOnglet(editeur);
    surveillerFichiers();
    rafraichirListeFichiers();
    QMetaObject::invokeMethod(moteur_, "reindexer", Qt::QueuedConnection);
    return true;
}

// --- les fichiers modifiés ailleurs -----------------------------------------

void FenetrePrincipale::surveillerFichiers() {
    QStringList voulus;
    for (int k = 0; k < onglets_->count(); ++k) {
        auto* e = qobject_cast<Editeur*>(onglets_->widget(k));
        if (e && !e->fichier().isEmpty() && QFileInfo::exists(e->fichier()))
            voulus << e->fichier();
    }
    // Un fichier remplacé — la façon d'écrire de bien des éditeurs — sort
    // de la surveillance : on l'y remet.
    const QStringList suivis = surveillance_->files();
    for (const QString& f : suivis)
        if (!voulus.contains(f)) surveillance_->removePath(f);
    for (const QString& f : voulus)
        if (!suivis.contains(f)) surveillance_->addPath(f);
}

void FenetrePrincipale::verifierFichiersOuverts() {
    // Une boîte de question en attente ouvre une boucle d'événements : on
    // ne repose pas la question par-dessus.
    if (verificationEnCours_) return;
    verificationEnCours_ = true;
    QVector<QPointer<Editeur>> editeurs;
    for (int k = 0; k < onglets_->count(); ++k)
        if (auto* e = qobject_cast<Editeur*>(onglets_->widget(k))) editeurs << e;
    for (const QPointer<Editeur>& e : editeurs) {
        if (e.isNull()) continue;
        const Editeur::Disque etat = e->etatDisque();
        if (etat == Editeur::Disque::Inchange) continue;
        if (etat == Editeur::Disque::Disparu) {
            // Le texte n'existe plus que dans l'éditeur : il redevient un
            // travail à enregistrer.
            e->accepterDisque();
            e->document()->setModified(true);
            etat_->setText(QStringLiteral("« %1 » a été supprimé du disque").arg(e->titre()));
            continue;
        }
        const bool modifie = e->document()->isModified();
        if (modifie || !rechargerSeul_) {
            onglets_->setCurrentWidget(e);
            QMessageBox boite(
                QMessageBox::Question, QStringLiteral("MatLibre"),
                modifie ? QStringLiteral("« %1 » a été modifié en dehors de MatLibre, et "
                                         "l'éditeur a des modifications non enregistrées.\n"
                                         "Recharger le fichier les perd.").arg(e->titre())
                        : QStringLiteral("« %1 » a été modifié en dehors de MatLibre. Le "
                                         "recharger ?").arg(e->titre()),
                QMessageBox::NoButton, this);
            QPushButton* recharger = boite.addButton(QStringLiteral("Recharger le fichier"),
                                                     QMessageBox::DestructiveRole);
            QPushButton* garder = boite.addButton(QStringLiteral("Garder ma version"),
                                                  QMessageBox::RejectRole);
            boite.setDefaultButton(garder);
            boite.setEscapeButton(garder);
            boite.exec();
            if (e.isNull()) continue;
            if (boite.clickedButton() != recharger) {
                // Le choix vaut pour cet état du fichier : ni question de
                // plus, ni seconde question à l'enregistrement.
                e->accepterDisque();
                e->document()->setModified(true);
                continue;
            }
        }
        if (e->rechargerFichier()) {
            majTitreOnglet(e);
            etat_->setText(QStringLiteral("rechargé : %1").arg(e->fichier()));
            QMetaObject::invokeMethod(moteur_, "reindexer", Qt::QueuedConnection);
        }
    }
    verificationEnCours_ = false;
    surveillerFichiers();
}

void FenetrePrincipale::changeEvent(QEvent* evenement) {
    QMainWindow::changeEvent(evenement);
    if (evenement->type() == QEvent::ActivationChange && isActiveWindow() && minuterieFichiers_)
        minuterieFichiers_->start();
}

void FenetrePrincipale::enregistrerSous() {
    Editeur* editeur = editeurCourant();
    if (!editeur) return;
    QString chemin = QFileDialog::getSaveFileName(
        this, QStringLiteral("Enregistrer le script"),
        editeur->fichier().isEmpty() ? QDir(dossierCourant_).filePath(editeur->titre())
                                     : editeur->fichier(),
        QStringLiteral("Scripts MATLAB (*.m)"));
    if (chemin.isEmpty()) return;
    if (editeur->enregistrerFichier(chemin)) {
        majTitreOnglet(editeur);
        surveillerFichiers();
        etat_->setText(QStringLiteral("enregistré : %1").arg(chemin));
        rafraichirListeFichiers();
        QMetaObject::invokeMethod(moteur_, "reindexer", Qt::QueuedConnection);
    } else {
        etat_->setText(QStringLiteral("impossible d'écrire %1").arg(chemin));
    }
}

void FenetrePrincipale::executerScript() {
    Editeur* editeur = editeurCourant();
    if (!editeur) return;
    // Un script s'exécute depuis son fichier : c'est ce qui donne les bons
    // numéros de ligne dans les erreurs. On l'enregistre donc d'abord.
    if (editeur->fichier().isEmpty()) {
        enregistrerSous();
        if (editeur->fichier().isEmpty()) return;
    } else if (editeur->document()->isModified() && !enregistrerEditeur(editeur)) {
        return;
    }
    // On passe par run('chemin') et non par le nom du fichier : un fichier
    // dont le nom n'est pas un identifiant MATLAB — « sans-titre.m » —
    // donnerait sinon « Unrecognized
    // function or variable 'sans' ». run accepte n'importe quel chemin, et
    // n'exige pas que le dossier soit sur le chemin de recherche.
    QString chemin = QDir::toNativeSeparators(editeur->fichier());
    chemin.replace(QLatin1Char('\''), QStringLiteral("''"));
    envoyer(QStringLiteral("run('%1')").arg(chemin));
}

// « Exécuter et chronométrer » : le même script, mais mesuré. Le relevé
// ouvre la fenêtre du profileur, comme « Run and Time » sous MATLAB.
void FenetrePrincipale::executerEtChronometrer() {
    Editeur* editeur = editeurCourant();
    if (!editeur) return;
    if (editeur->fichier().isEmpty()) {
        enregistrerSous();
        if (editeur->fichier().isEmpty()) return;
    } else if (editeur->document()->isModified() && !enregistrerEditeur(editeur)) {
        return;
    }
    if (occupe_) {
        if (!refusOccupeDit_) {
            refusOccupeDit_ = true;
            ecrire(QStringLiteral("MatLibre est occupé ; Ctrl+C interrompt le calcul.\n"),
                   theme::avertissement().name());
        }
        return;
    }
    QString chemin = QDir::toNativeSeparators(editeur->fichier());
    chemin.replace(QLatin1Char('\''), QStringLiteral("''"));
    QString commande = QStringLiteral("run('%1')").arg(chemin);
    console_->poserInvite();
    console_->ecrireSortie(commande + QStringLiteral("\n"), theme::texte());
    historique_->addItem(commande);
    historique_->scrollToBottom();
    poserOccupe(true);
    etat_->setText(QStringLiteral("mesure en cours"));
    QMetaObject::invokeMethod(moteur_, "executerEtChronometrer", Qt::QueuedConnection,
                              Q_ARG(QString, commande));
}

// La fenêtre du profileur, construite à la demande : tant qu'on ne mesure
// rien, elle n'existe pas.
// Le navigateur d'aide, construit a la demande. L'index des fonctions est
// demande une seule fois : le fil de calcul le fabrique pendant que la
// fenetre s'ouvre.
FenetreAide* FenetrePrincipale::fenetreAide() {
    if (!fenetreAide_) {
        fenetreAide_ = new FenetreAide(this);
        fenetreAide_->setWindowFlag(Qt::Window);
        connect(fenetreAide_, &FenetreAide::pageDemandee, this, [this](const QString& nom) {
            versMoteur([this, nom] { moteur_->demanderAide(nom); });
        });
        versMoteur([this] { moteur_->demanderIndexAide(); });
    }
    return fenetreAide_;
}

void FenetrePrincipale::montrerAide(const QString& nom) {
    FenetreAide* aide = fenetreAide();
    aide->show();
    aide->raise();
    aide->activateWindow();
    if (!nom.trimmed().isEmpty()) aide->afficher(nom);
}

// F1 dans l'editeur ouvre la documentation du mot sous le curseur, comme
// sous MATLAB.
void FenetrePrincipale::aideSurMotCourant() {
    Editeur* editeur = editeurCourant();
    QString mot;
    if (editeur) {
        QTextCursor curseur = editeur->textCursor();
        if (!curseur.hasSelection()) curseur.select(QTextCursor::WordUnderCursor);
        mot = curseur.selectedText().trimmed();
    }
    montrerAide(mot);
}

FenetreProfileur* FenetrePrincipale::profileur() {
    if (!profileur_) profileur_ = new FenetreProfileur(this);
    return profileur_;
}

void FenetrePrincipale::montrerProfileur() {
    profileur()->show();
    profileur()->raise();
}

// L'inspecteur de données : VOLET 1 montre « Inspecter », 2 « Comparer », et
// zéro ferme la fenêtre. Le fil de calcul n'en relève l'état que tant qu'elle
// est ouverte.
void FenetrePrincipale::montrerInspecteur(int volet) {
    if (volet == 0) {
        if (inspecteur_) inspecteur_->close();
        return;
    }
    if (!inspecteur_) {
        inspecteur_ = new FenetreInspecteur(this);
        connect(moteur_, &Moteur::inspecteurPret, inspecteur_, &FenetreInspecteur::definirEtat);
        connect(moteur_, &Moteur::inspecteurErreur, inspecteur_,
                &FenetreInspecteur::montrerErreur);
        connect(inspecteur_, &FenetreInspecteur::suiviDemande, this, [this](bool suivre) {
            versMoteur([this, suivre] { moteur_->suivreInspecteur(suivre); });
        });
        connect(inspecteur_, &FenetreInspecteur::geste, this,
                [this](const QString& action, const std::vector<matlibre::Valeur>& args) {
                    versMoteur([this, action, args] { moteur_->gesteInspecteur(action, args); });
                });
    }
    inspecteur_->choisirVolet(volet);
    inspecteur_->show();
    inspecteur_->raise();
}

FenetreSimulink* FenetrePrincipale::fenetreSimulink() {
    if (!simulink_) {
        simulink_ = new FenetreSimulink(this);
        connect(simulink_, &FenetreSimulink::commandeDemandee, this,
                &FenetrePrincipale::envoyerDeSimulink);
        connect(simulink_, &FenetreSimulink::insertionDemandee, this,
                &FenetrePrincipale::insererLigne);
        connect(simulink_, &FenetreSimulink::inspecteurDemande, this,
                [this] { montrerInspecteur(1); });
        connect(simulink_, &FenetreSimulink::masqueDemande, this,
                [this](const QString& ancre, const QString& bloc) {
                    versMoteur([this, ancre, bloc] { moteur_->demanderMasque(ancre, bloc); });
                });
        connect(simulink_, &FenetreSimulink::essaiMasqueDemande, this,
                [this](const FicheMasque& fiche) {
                    versMoteur([this, fiche] { moteur_->essayerMasque(fiche); });
                });
        connect(moteur_, &Moteur::masquePret, simulink_, &FenetreSimulink::definirMasque);
        connect(moteur_, &Moteur::masqueEssaye, simulink_, &FenetreSimulink::surMasqueEssaye);
        connect(simulink_, &FenetreSimulink::schemaDemande, this,
                &FenetrePrincipale::demanderSchemaSimulink);
        // La fenetre peut naitre apres que le moteur a publie sa liste :
        // on lui donne ce qu'on a retenu, sinon elle s'ouvrirait vide sur
        // un espace de travail qui, lui, porte deja des modeles.
        simulink_->definirModeles(modelesSimulink_);
        // Les noms et les familles de Simulink viennent du catalogue des
        // blocs, que tient l'interpréteur : on le demande une fois.
        connect(moteur_, &Moteur::catalogueSimulinkPret, simulink_,
                &FenetreSimulink::definirCatalogue);
        versMoteur([this] { moteur_->demanderCatalogueSimulink(); });
    }
    return simulink_;
}

void FenetrePrincipale::montrerSimulink() {
    fenetreSimulink()->show();
    fenetreSimulink()->raise();
}

void FenetrePrincipale::surModelesSimulink(const QStringList& noms) {
    modelesSimulink_ = noms;
    if (simulink_) simulink_->definirModeles(noms);
}

// L'editeur veut le schema d'un modele : c'est le fil de calcul qui le
// trace, puisque c'est lui qui tient l'interpreteur.
void FenetrePrincipale::demanderSchemaSimulink(const QString& nom) {
    versMoteur([this, nom] { moteur_->demanderSchemaSimulink(nom); });
}

void FenetrePrincipale::surSchemaSimulink(const SchemaSimulink& schema) {
    if (simulink_) simulink_->definirSchema(schema);
}

// Une ligne venue de la bibliotheque de blocs. Elle va dans l'editeur —
// c'est la que vit un modele MatLibre, qui est un programme — et dans la
// console seulement s'il n'y a pas d'editeur ouvert.
void FenetrePrincipale::insererLigne(const QString& ligne) {
    Editeur* editeur = editeurCourant();
    if (!editeur) {
        envoyer(ligne);
        return;
    }
    QTextCursor curseur = editeur->textCursor();
    curseur.movePosition(QTextCursor::EndOfLine);
    curseur.insertText(QStringLiteral("\n") + ligne);
    editeur->setTextCursor(curseur);
    editeur->setFocus();
    onglets_->setCurrentWidget(editeur);
}

void FenetrePrincipale::surProfil(const QVector<LigneProfil>& entrees, double duree) {
    profileur()->definirProfil(entrees, duree);
    profileur()->show();
    profileur()->raise();
}

void FenetrePrincipale::executerSelection() {
    Editeur* editeur = editeurCourant();
    if (!editeur) return;
    QString texte = editeur->textCursor().selectedText();
    if (texte.isEmpty()) texte = editeur->textCursor().block().text();
    texte.replace(QChar(0x2029), QLatin1Char('\n'));  // séparateur de paragraphe Qt
    if (!texte.trimmed().isEmpty()) envoyer(texte);
}

// Envoyer une commande depuis ailleurs que la console — un double-clic
// dans l'historique, F5 sur un script — passe par le même chemin : la
// commande s'écrit à l'invite, puis part.
void FenetrePrincipale::envoyer(const QString& commande) {
    // A l'arret, le bureau est « occupe » — le script tourne encore — mais
    // MATLAB accepte quand meme les commandes a l'invite « K>> ».
    if (occupe_ && !enPause_) {
        // Une fois suffit : repeter la phrase a chaque frappe n'apprend
        // rien et noie la console.
        if (!refusOccupeDit_) {
            refusOccupeDit_ = true;
            ecrire(QStringLiteral("MatLibre est occupé ; Ctrl+C interrompt le calcul.\n"),
                   theme::avertissement().name());
        }
        return;
    }
    if (enPause_) console_->poserInvite(QStringLiteral("K>> "));
    else console_->poserInvite();
    // La commande remplace la saisie : une correction proposée (« Did you
    // mean: ») ou un début de frappe s'y colleraient sinon.
    console_->proposerSaisie(commande);
    QKeyEvent entree(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QCoreApplication::sendEvent(console_, &entree);
}

// Les commandes de l'editeur Simulink passent dans l'ordre des gestes, une
// par une. A un point d'arret aussi elles attendent : passer devant celles
// qui attendent deja les ferait porter sur un modele qu'elles n'ont pas
// encore change. Et le rappel d'une figure peut s'arreter sans qu'aucune
// commande n'occupe la console : l'arret se regarde a part.
void FenetrePrincipale::envoyerDeSimulink(const QString& commande) {
    attenteSimulink_ << commande;
    envoyerAttenteSimulink();
}

// Une seule : elle rend la console occupee, et sa fin enverra la suivante.
void FenetrePrincipale::envoyerAttenteSimulink() {
    if (occupe_ || enPause_ || attenteSimulink_.isEmpty()) return;
    envoyer(attenteSimulink_.takeFirst());
}

void FenetrePrincipale::ecrire(const QString& texte, const QString& couleur) {
    console_->ecrireSortie(texte, couleur.isEmpty() ? theme::texte() : QColor(couleur));
}

void FenetrePrincipale::surSortie(const QString& texte) {
    ++paquetsSortie_;
    const bool estErreur = texte.contains(QStringLiteral("Error:")) ||
                           texte.startsWith(QStringLiteral("Error"));
    console_->ecrireSortie(texte, estErreur ? theme::erreur() : theme::texte());
    // Le calcul attend cet accusé pour envoyer la suite : il ne prend
    // ainsi jamais plus d'avance que la console n'en peut peindre.
    moteur_->accuserSortie();
}

// Ctrl-C, ou le bouton « Arrêter ». Le moteur ne fait que lever un
// drapeau : le calcul s'arrête à son prochain point de contrôle — avant
// une instruction, ou pendant l'affichage d'un grand tableau.
void FenetrePrincipale::interrompre() {
    if (!occupe_ && !rappelEnCours_) return;
    moteur_->demanderArret();
    etat_->setText(QStringLiteral("interruption demandée…"));
}

// Un seul endroit décide de l'état « occupé » : le bandeau, le bouton
// d'arrêt et le message le suivent.
void FenetrePrincipale::poserOccupe(bool occupe) {
    occupe_ = occupe;
    if (!occupe) refusOccupeDit_ = false;
    etat_->setText(occupe ? QStringLiteral("occupé") : QStringLiteral("prêt"));
    if (bArreter_) bArreter_->setEnabled(occupe);
    if (aArreter_) aArreter_->setEnabled(occupe);
}

void FenetrePrincipale::surCommandeFinie() {
    const bool aucuneAttente = attenteSimulink_.isEmpty();
    poserOccupe(false);
    console_->poserInvite();
    if (!correctionEnAttente_.isEmpty()) {
        console_->proposerSaisie(correctionEnAttente_);
        correctionEnAttente_.clear();
    }
    if (aucuneAttente && simulink_) simulink_->surCommandesFinies();
    envoyerAttenteSimulink();
    envoyerAttenteVariables();
}

void FenetrePrincipale::surEspaceTravail(const QVector<LigneEspaceTravail>& lignes) {
    if (enPause_) console_->poserInvite(QStringLiteral("K>> "));
    envoiVariables_ = false;
    tableVariables_->setRowCount(lignes.size());
    nomsVariables_.clear();
    for (int k = 0; k < lignes.size(); ++k) {
        const LigneEspaceTravail& l = lignes[k];
        for (int j = 0; j < COLONNES_ESPACE; ++j) {
            QTableWidgetItem* case_ = tableVariables_->item(k, j);
            if (!case_) tableVariables_->setItem(k, j, case_ = new QTableWidgetItem);
            bool modifiable = j == ColNom;
            QString texte;
            switch (j) {
                case ColNom: texte = l.nom; break;
                case ColValeur:
                    texte = l.valeur;
                    modifiable = !l.source.isNull();
                    case_->setData(Qt::UserRole, modifiable ? QVariant(l.source) : QVariant());
                    break;
                case ColTaille: texte = l.taille; break;
                case ColClasse: texte = l.classe; break;
                case ColOctets: texte = QString::number(l.octets, 'f', 0); break;
                default:
                    if (l.statistiques.calculees)
                        texte = nombreCourt(l.statistiques.valeurs[j - ColStatistiques]);
            }
            if (case_->text() != texte) case_->setText(texte);
            case_->setFlags(modifiable ? case_->flags() | Qt::ItemIsEditable
                                       : case_->flags() & ~Qt::ItemIsEditable);
        }
        nomsVariables_ << l.nom;
    }
    variables_->definirNoms(nomsVariables_);
    if (enPause_) envoyerAttenteVariables();
}

// --- l'éditeur de variables -------------------------------------------------

void FenetrePrincipale::ouvrirVariable(const QString& expression) {
    centre_->setTabVisible(1, true);
    centre_->setCurrentWidget(variables_);
    variables_->ouvrir(expression);
}

void FenetrePrincipale::suivreVariables() {
    if (variables_->nombreOnglets() > 0) {
        centre_->setTabVisible(1, true);
        centre_->setCurrentWidget(variables_);
    }
    versFileFigures([m = moteur_, s = variables_->suivis()] { m->suivreVariables(s); });
}

void FenetrePrincipale::surVariablesRelevees(const QVector<VueVariable>& vues) {
    variables_->poser(vues);
}

void FenetrePrincipale::envoyerDeVariables(const QString& commande) {
    attenteVariables_ << commande;
    envoyerAttenteVariables();
}

// Une par une : chacune porte sur ce que la précédente a laissé. A un point
// d'arrêt, la commande s'évalue dans l'espace de travail de l'arrêt, celui
// que l'éditeur montre alors ; il n'a de place que pour une à la fois.
void FenetrePrincipale::envoyerAttenteVariables() {
    if (attenteVariables_.isEmpty() || envoiVariables_ || (occupe_ && !enPause_)) return;
    if (enPause_ && !moteur_->endormi()) return;
    envoiVariables_ = true;
    envoyer(attenteVariables_.takeFirst());
}

void FenetrePrincipale::surEditionDemandee(const QString& fichier) {
    if (fichier.isEmpty()) {
        nouveauFichier();
        return;
    }
    if (!QFileInfo::exists(fichier)) {
        const auto reponse = QMessageBox::question(
            this, QStringLiteral("MatLibre"),
            QStringLiteral("Le fichier « %1 » n'existe pas. Le créer ?")
                .arg(QDir::toNativeSeparators(fichier)));
        if (reponse != QMessageBox::Yes) return;
        QFile f(fichier);
        if (!f.open(QIODevice::WriteOnly)) {
            etat_->setText(QStringLiteral("impossible d'écrire %1").arg(fichier));
            return;
        }
        f.close();
        rafraichirListeFichiers();
        QMetaObject::invokeMethod(moteur_, "reindexer", Qt::QueuedConnection);
    }
    ouvrirFichier(fichier);
}

// --- l'espace de travail ----------------------------------------------------

QStringList FenetrePrincipale::variablesChoisies() const {
    QStringList noms;
    for (int k = 0; k < tableVariables_->rowCount(); ++k)
        if (tableVariables_->selectionModel()->isRowSelected(k))
            if (QTableWidgetItem* i = tableVariables_->item(k, ColNom)) noms << i->text();
    return noms;
}

void FenetrePrincipale::renommerVariable(const QString& ancien, const QString& nouveau) {
    if (nouveau == ancien || nouveau.isEmpty()) return;
    if (!estNomValide(nouveau)) {
        etat_->setText(QStringLiteral("« %1 » n'est pas un nom de variable").arg(nouveau));
        return;
    }
    if (nomsVariables_.contains(nouveau)) {
        etat_->setText(QStringLiteral("la variable « %1 » existe déjà").arg(nouveau));
        return;
    }
    envoyerDeVariables(QStringLiteral("%1 = %2; clear %2").arg(nouveau, ancien));
}

void FenetrePrincipale::dupliquerVariables() {
    QStringList commandes, pris = nomsVariables_;
    for (const QString& nom : variablesChoisies()) {
        QString copie = nom + QStringLiteral("Copy");
        for (int k = 1; pris.contains(copie); ++k)
            copie = nom + QStringLiteral("Copy%1").arg(k);
        pris << copie;
        commandes << QStringLiteral("%1 = %2;").arg(copie, nom);
    }
    if (!commandes.isEmpty()) envoyerDeVariables(commandes.join(QLatin1Char(' ')));
}

void FenetrePrincipale::supprimerVariables() {
    const QStringList noms = variablesChoisies();
    if (!noms.isEmpty())
        envoyerDeVariables(QStringLiteral("clear ") + noms.join(QLatin1Char(' ')));
}

void FenetrePrincipale::enregistrerVariables() {
    const QStringList noms = variablesChoisies();
    if (noms.isEmpty()) return;
    QString chemin = QFileDialog::getSaveFileName(
        this, QStringLiteral("Enregistrer les variables"),
        QDir(dossierCourant_).filePath(QStringLiteral("matlab.mat")),
        QStringLiteral("Fichiers MAT (*.mat)"));
    if (chemin.isEmpty()) return;
    chemin.replace(QLatin1Char('\''), QStringLiteral("''"));
    QString commande = QStringLiteral("save('%1'").arg(chemin);
    for (const QString& nom : noms) commande += QStringLiteral(",'%1'").arg(nom);
    envoyerDeVariables(commande + QStringLiteral(")"));
}

void FenetrePrincipale::menuEspaceTravail(const QPoint& position) {
    QMenu menu(this);
    if (QTableWidgetItem* vise = tableVariables_->itemAt(position)) {
        const int ligne = vise->row();
        if (!tableVariables_->selectionModel()->isRowSelected(ligne))
            tableVariables_->selectRow(ligne);
        const QStringList noms = variablesChoisies();
        menu.addAction(QStringLiteral("Ouvrir la sélection"), this, [this, noms] {
            for (const QString& nom : noms) ouvrirVariable(nom);
        });
        menu.addSeparator();
        QAction* renommer = menu.addAction(QStringLiteral("Renommer"), this, [this, ligne] {
            tableVariables_->editItem(tableVariables_->item(ligne, ColNom));
        });
        renommer->setEnabled(noms.size() == 1);
        QAction* valeur = menu.addAction(QStringLiteral("Changer la valeur"), this, [this, ligne] {
            tableVariables_->editItem(tableVariables_->item(ligne, ColValeur));
        });
        valeur->setEnabled(noms.size() == 1 &&
                           tableVariables_->item(ligne, ColValeur)->flags() & Qt::ItemIsEditable);
        menu.addAction(QStringLiteral("Dupliquer"), this, &FenetrePrincipale::dupliquerVariables);
        menu.addAction(QStringLiteral("Supprimer"), this, &FenetrePrincipale::supprimerVariables);
        menu.addAction(QStringLiteral("Enregistrer la sélection…"), this,
                       &FenetrePrincipale::enregistrerVariables);
        menu.addSeparator();
    }
    menu.addAction(QStringLiteral("Nouvelle variable"), variables_,
                   &EditeurVariables::nouvelleVariable);
    menu.addAction(QStringLiteral("Vider l'espace de travail"), this,
                   [this] { envoyerDeVariables(QStringLiteral("clear")); });
    menu.exec(tableVariables_->viewport()->mapToGlobal(position));
}

void FenetrePrincipale::menuColonnesEspace(const QPoint& position) {
    QMenu menu(this);
    for (int j = 1; j < COLONNES_ESPACE; ++j) {
        QAction* a = menu.addAction(QString::fromUtf8(TITRES_ESPACE[j]));
        a->setCheckable(true);
        a->setChecked(!tableVariables_->isColumnHidden(j));
        connect(a, &QAction::toggled, this, [this, j](bool v) { montrerColonneEspace(j, v); });
    }
    menu.addSeparator();
    QAction* nan = menu.addAction(QStringLiteral("Ignorer les NaN dans les statistiques"));
    nan->setCheckable(true);
    nan->setChecked(ignorerNaN_);
    connect(nan, &QAction::toggled, this, [this](bool v) {
        ignorerNaN_ = v;
        QSettings().setValue(QStringLiteral("espaceTravail/ignorerNaN"), v);
        reglerStatistiques();
    });
    menu.exec(tableVariables_->horizontalHeader()->mapToGlobal(position));
}

void FenetrePrincipale::montrerColonneEspace(int colonne, bool visible) {
    if (colonne < 1 || colonne >= COLONNES_ESPACE) return;
    tableVariables_->setColumnHidden(colonne, !visible);
    QStringList montrees;
    for (int j = 1; j < COLONNES_ESPACE; ++j)
        if (!tableVariables_->isColumnHidden(j)) montrees << QString::number(j);
    QSettings().setValue(QStringLiteral("espaceTravail/colonnes"), montrees);
    if (colonne >= ColStatistiques) reglerStatistiques();
}

// Les statistiques ne se calculent que si une colonne les montre : un
// million de points à trier après chaque commande se sentirait.
void FenetrePrincipale::reglerStatistiques() {
    bool montrees = false;
    for (int j = ColStatistiques; j < COLONNES_ESPACE; ++j)
        montrees = montrees || !tableVariables_->isColumnHidden(j);
    versFileFigures([m = moteur_, montrees, nan = ignorerNaN_] {
        m->reglerStatistiques(montrees, nan);
    });
}

// Ce que la tabulation propose dans la console.
//
// Entre guillemets, MATLAB propose des fichiers : c'est ce qu'on attend
// apres « load(' » ou « run(' ». Le prefixe peut porter un dossier — on
// cherche alors dedans, et l'on rend le chemin complet pour que le
// remplacement soit direct. Ailleurs, ce sont les noms qu'on peut
// ecrire : les variables d'abord, puis les fonctions et les mots-cles.
QStringList FenetrePrincipale::completions(const QString& prefixe, bool fichiers) const {
    QStringList trouves;
    if (fichiers) {
        QString debutChemin, base = prefixe;
        int coupe = std::max(prefixe.lastIndexOf(QLatin1Char('/')),
                             prefixe.lastIndexOf(QLatin1Char('\\')));
        if (coupe >= 0) {
            debutChemin = prefixe.left(coupe + 1);
            base = prefixe.mid(coupe + 1);
        }
        QDir dossier(dossierCourant_);
        if (!debutChemin.isEmpty()) {
            QString absolu = QDir::isAbsolutePath(debutChemin)
                                 ? debutChemin
                                 : dossier.filePath(debutChemin);
            dossier = QDir(absolu);
        }
        if (!dossier.exists()) return trouves;
        const QFileInfoList entrees =
            dossier.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name);
        for (const QFileInfo& info : entrees) {
            if (!info.fileName().startsWith(base, Qt::CaseInsensitive)) continue;
            // Un dossier se termine par une barre : on continue a taper
            // dedans sans avoir a l'ajouter soi-meme.
            trouves << debutChemin + info.fileName() +
                           (info.isDir() ? QStringLiteral("/") : QString());
        }
        return trouves;
    }
    if (prefixe.isEmpty()) return trouves;
    for (const QString& nom : nomsVariables_)
        if (nom.startsWith(prefixe)) trouves << nom;
    for (const QString& nom : nomsConnus_)
        if (nom.startsWith(prefixe)) trouves << nom;
    // MATLAB propose aussi les noms qui ne different que par la casse
    // quand rien ne correspond exactement.
    if (trouves.isEmpty())
        for (const QString& nom : nomsConnus_)
            if (nom.startsWith(prefixe, Qt::CaseInsensitive)) trouves << nom;
    return trouves;
}

// Ce que MATLAB fait des fenêtres de figure, et rien de plus : une figure
// remonte au premier plan quand on trace dedans, pas quand on tape une
// commande sans rapport ; une figure fermée reste fermée ; « close all »
// ferme vraiment.
void FenetrePrincipale::surFigures(const QVector<FigureCopiee>& figures, int courante) {
    QSet<int> recues;
    for (const FigureCopiee& f : figures) recues.insert(f.numero);

    // Les fermetures faites à la main attendent que le moteur en prenne
    // acte : tant qu'il rapporte encore la figure, on l'ignore ; dès
    // qu'il ne la rapporte plus, on oublie — retracer dedans la rouvrira.
    for (auto it = fermeturesEnAttente_.begin(); it != fermeturesEnAttente_.end();)
        it = recues.contains(*it) ? ++it : fermeturesEnAttente_.erase(it);

    // Ce que le moteur ne rapporte plus n'existe plus : « close », « clf »
    // sur la dernière figure, « close all ».
    for (auto it = fenetresFigures_.begin(); it != fenetresFigures_.end();) {
        if (recues.contains(it.key())) {
            ++it;
            continue;
        }
        FenetreFigure* morte = it.value();
        it = fenetresFigures_.erase(it);
        empreintesFigures_.remove(morte->numero());
        morte->deleteLater();
    }

    for (const FigureCopiee& f : figures) {
        if (fermeturesEnAttente_.contains(f.numero)) continue;
        FenetreFigure* fenetre = fenetresFigures_.value(f.numero, nullptr);
        bool neuve = false;
        if (!fenetre) {
            neuve = true;
            fenetre = new FenetreFigure(f.numero, this);
            fenetre->setWindowFlag(Qt::Window);
            connect(fenetre, &FenetreFigure::fermee, this,
                    &FenetrePrincipale::surFermetureFigure);
            // Un geste de la souris entre dans la figure du moteur, sans
            // rien écrire dans la console : c'est ainsi que MATLAB le fait.
            connect(fenetre, &FenetreFigure::vueReglee, this, [this](const ReglageVue& r) {
                versFileFigures([m = moteur_, r] { m->reglerVue(r); });
            });
            // Un geste sur un contrôle, et la croix d'une figure qui a son
            // CloseRequestFcn : le fil de calcul les traite, même quand il
            // attend dans uiwait.
            connect(fenetre, &FenetreFigure::evenementControle, this,
                    [this](const matlibre::EvenementControle& e) {
                        moteur_->deposerEvenementControle(e);
                    });
            // Un clic pour ginput, une bulle de données : par la file des
            // gestes, que ginput dépile en attendant. La bulle n'agit jamais
            // en direct, même sur un point d'arrêt : son UpdateFcn est du
            // code de l'utilisateur, qui ne tourne que dans le fil de calcul.
            connect(fenetre, &FenetreFigure::pointSaisi, this, [this](const PointSaisi& p) {
                moteur_->deposerGeste([m = moteur_, p] { m->saisirPoint(p); });
            });
            connect(fenetre, &FenetreFigure::bulleDemandee, this,
                    [this](const DemandeBulle& d) {
                        moteur_->deposerGeste([m = moteur_, d] { m->poserBulle(d); });
                    });
            connect(fenetre, &FenetreFigure::fermetureDemandee, this, [this](int numero) {
                moteur_->deposerGeste([m = moteur_, numero] { m->demanderFermeture(numero); });
            });
            fenetresFigures_.insert(f.numero, fenetre);
            // Les figures se décalent l'une de l'autre pour ne pas se
            // recouvrir exactement, comme le fait MATLAB.
            int rang = fenetresFigures_.size() - 1;
            fenetre->move(x() + 90 + rang * 26, y() + 90 + rang * 26);
        }
        // Le moteur n'envoie la copie que lorsque le tracé a bougé.
        bool aChange = neuve || empreintesFigures_.value(f.numero, 0) != f.empreinte;
        if (f.contenu) fenetre->definirFigure(f);
        empreintesFigures_.insert(f.numero, f.empreinte);
        if (!aChange) continue;
        // « figure('Visible','off') » : la figure existe, se trace et
        // s'exporte, sans fenêtre — ce qu'on fait pour écrire des images.
        if (f.contenu) fenetre->setProperty("invisible", !f.figure.visible);
        if (fenetre->property("invisible").toBool()) {
            fenetre->hide();
            continue;
        }
        if (!fenetre->isVisible()) fenetre->show();
        fenetre->raise();
    }

    // « figure(2) » ramène la figure 2 devant, sans rien y tracer.
    if (courante != 0 && courante != figureCouranteVue_) {
        if (FenetreFigure* fenetre = fenetresFigures_.value(courante, nullptr)) {
            if (!fenetre->property("invisible").toBool()) {
                if (!fenetre->isVisible()) fenetre->show();
                fenetre->raise();
            }
        }
    }
    figureCouranteVue_ = courante;
}

// Fermer la fenêtre ferme la figure : sans cela le moteur la garderait, et
// la commande suivante la ferait revenir sous le nez de l'utilisateur.
void FenetrePrincipale::surFermetureFigure(int numero) {
    fermeturesEnAttente_.insert(numero);
    if (FenetreFigure* fenetre = fenetresFigures_.take(numero)) fenetre->deleteLater();
    empreintesFigures_.remove(numero);
    versFileFigures([m = moteur_, numero] { m->fermerFigure(numero); });
}

// Ce que fait une fenêtre de figure passe par la file des gestes : un
// moteur qui attend dans uiwait ne dépile plus sa file d'événements, mais
// il traite les gestes. Endormi au débogueur, il ne traite rien ; l'action
// se fait alors en direct, comme versMoteur. Pendant une évaluation à
// « K>> », il calcule : l'action passe par la file.
void FenetrePrincipale::versFileFigures(std::function<void()> action) {
    if (moteur_->endormi()) {
        action();
        return;
    }
    moteur_->deposerGeste(std::move(action));
}

// Ctrl-F. La fenetre vise ce qui a le regard : l'editeur courant si
// l'onglet en montre un, la console sinon — ou l'on cherche sans
// remplacer, comme dans la fenetre de commandes de MATLAB.
void FenetrePrincipale::ouvrirNouveauScript() { nouveauFichier(); }

void FenetrePrincipale::ouvrirRecherche() {
    if (!recherche_) recherche_ = new DialogueRecherche(this);
    QPlainTextEdit* cible = editeurCourant();
    if (!cible) cible = console_;
    recherche_->viser(cible);
    // Ce qui est selectionne remplit le champ : le geste habituel est de
    // selectionner un mot puis de presser Ctrl-F.
    QTextCursor c = cible->textCursor();
    if (c.hasSelection() && !c.selectedText().contains(QChar(0x2029)))
        recherche_->definirRecherche(c.selectedText());
    recherche_->show();
    recherche_->raise();
    recherche_->activateWindow();
}

void FenetrePrincipale::chercherSuivant() {
    if (!recherche_ || !recherche_->cible()) {
        ouvrirRecherche();
        return;
    }
    QPlainTextEdit* cible = editeurCourant();
    if (!cible) cible = console_;
    recherche_->viser(cible);
    recherche_->chercherSuivant(true);
}

void FenetrePrincipale::surDossier(const QString& chemin) {
    dossierCourant_ = chemin;
    // Le titre porte le nom du produit, pas un chemin de trois lignes : le
    // dossier courant a sa place dans la barre d'etat, comme sous MATLAB.
    setWindowTitle(QStringLiteral("MatLibre %1").arg(QLatin1String(MATLIBRE_VERSION)));
    etiquetteDossier_->setText(QStringLiteral("  ") + QDir::toNativeSeparators(chemin));
    rafraichirListeFichiers();
}

// --- le menu du clic droit, dans le dossier courant ---------------------
//
// MATLAB y met ce qu'on fait d'un fichier sans quitter la fenêtre :
// l'ouvrir, l'exécuter, le renommer, le supprimer, en copier le chemin,
// et créer à côté. On reprend cela, avec les raccourcis de l'explorateur
// — F2 renomme, Suppr supprime.

QStringList FenetrePrincipale::selectionFichiers() const {
    QStringList noms;
    for (QTreeWidgetItem* item : listeFichiers_->selectedItems()) {
        if (item->text(0) == QLatin1String("..")) continue;
        noms << item->text(0);
    }
    return noms;
}

void FenetrePrincipale::menuDossierCourant(const QPoint& position) {
    QTreeWidgetItem* item = listeFichiers_->itemAt(position);
    if (item && !item->isSelected()) listeFichiers_->setCurrentItem(item);
    const QStringList noms = selectionFichiers();
    const bool unSeul = noms.size() == 1;
    QFileInfo info(QDir(dossierCourant_).filePath(unSeul ? noms.first() : QString()));
    const bool dossier = unSeul && info.isDir();
    const QString suffixe = unSeul ? info.suffix().toLower() : QString();

    QMenu menu(this);
    if (unSeul) {
        menu.addAction(iconeDessinee(QStringLiteral("ouvrir"), 16),
                       dossier ? QStringLiteral("Ouvrir le dossier") : QStringLiteral("Ouvrir"),
                       this, &FenetrePrincipale::ouvrirDepuisListe);
        if (suffixe == QLatin1String("m")) {
            QString cite = QDir::toNativeSeparators(info.absoluteFilePath());
            cite.replace(QLatin1String("'"), QLatin1String("''"));
            menu.addAction(iconeDessinee(QStringLiteral("executer"), 16),
                           QStringLiteral("Exécuter"), this,
                           [this, cite] { envoyer(QStringLiteral("run('%1')").arg(cite)); });
            menu.addAction(QStringLiteral("Ouvrir dans l'éditeur"), this,
                           [this, info] { ouvrirFichier(info.absoluteFilePath()); });
        }
        if (dossier) {
            QString cite = QDir::toNativeSeparators(info.absoluteFilePath());
            cite.replace(QLatin1String("'"), QLatin1String("''"));
            menu.addAction(QStringLiteral("Ajouter au chemin"), this, [this, cite] {
                envoyer(QStringLiteral("addpath('%1')").arg(cite));
            });
        }
        menu.addSeparator();
    }
    if (!noms.isEmpty()) {
        if (unSeul)
            menu.addAction(QStringLiteral("Renommer\tF2"), this,
                           [this] { renommerSelection(); });
        menu.addAction(QStringLiteral("Supprimer\tSuppr"), this,
                       [this] { supprimerSelection(); });
        menu.addSeparator();
        menu.addAction(QStringLiteral("Copier le nom"), this, [noms] {
            QApplication::clipboard()->setText(noms.join(QLatin1Char('\n')));
        });
        menu.addAction(QStringLiteral("Copier le chemin complet"), this, [this, noms] {
            QStringList chemins;
            for (const QString& nom : noms)
                chemins << QDir::toNativeSeparators(QDir(dossierCourant_).filePath(nom));
            QApplication::clipboard()->setText(chemins.join(QLatin1Char('\n')));
        });
        menu.addSeparator();
    }

    QMenu* nouveau = menu.addMenu(iconeDessinee(QStringLiteral("nouveau"), 16),
                                  QStringLiteral("Nouveau"));
    nouveau->addAction(QStringLiteral("Script"), this,
                       [this] { creerDansDossier(QStringLiteral("script")); });
    nouveau->addAction(QStringLiteral("Fonction"), this,
                       [this] { creerDansDossier(QStringLiteral("fonction")); });
    nouveau->addAction(QStringLiteral("Classe"), this,
                       [this] { creerDansDossier(QStringLiteral("classe")); });
    nouveau->addSeparator();
    nouveau->addAction(QStringLiteral("Dossier"), this,
                       [this] { creerDansDossier(QStringLiteral("dossier")); });
    menu.addAction(QStringLiteral("Actualiser"), this,
                   &FenetrePrincipale::rafraichirListeFichiers);
    menu.exec(listeFichiers_->viewport()->mapToGlobal(position));
}

void FenetrePrincipale::creerDansDossier(const QString& genre, const QString& nomImpose) {
    // Le nom proposé est celui de MATLAB : « untitled », puis untitled2,
    // untitled3… tant que le nom est pris.
    const bool estDossier = genre == QLatin1String("dossier");
    const QString extension = estDossier ? QString() : QStringLiteral(".m");
    QDir dossier(dossierCourant_);
    QString base = estDossier ? QStringLiteral("nouveau_dossier") : QStringLiteral("untitled");
    QString nom = base + extension;
    for (int k = 2; dossier.exists(nom); ++k) nom = base + QString::number(k) + extension;

    if (nomImpose.isEmpty()) {
        bool valide = false;
        nom = QInputDialog::getText(this, QStringLiteral("Nouveau"),
                                    estDossier ? QStringLiteral("Nom du dossier :")
                                               : QStringLiteral("Nom du fichier :"),
                                    QLineEdit::Normal, nom, &valide);
        if (!valide || nom.trimmed().isEmpty()) return;
    } else {
        nom = nomImpose;
    }
    nom = nom.trimmed();
    // Un nom impose vient d'un appel direct — un test : on ne lui montre
    // aucune boite de dialogue, qui n'aurait personne pour la fermer.
    const bool interactif = nomImpose.isEmpty();
    const QString chemin = dossier.filePath(nom);
    if (QFileInfo::exists(chemin)) {
        if (interactif)
            QMessageBox::warning(this, QStringLiteral("Nouveau"),
                                 QStringLiteral("« %1 » existe déjà.").arg(nom));
        return;
    }
    if (estDossier) {
        if (!dossier.mkpath(nom) && interactif)
            QMessageBox::warning(this, QStringLiteral("Nouveau"),
                                 QStringLiteral("Le dossier n'a pas pu être créé."));
        rafraichirListeFichiers();
        return;
    }
    // Un fichier neuf porte déjà ce qu'on y écrirait de toute façon : une
    // ligne de fonction, un bloc classdef, ou rien pour un script.
    QString modele;
    QString racine = QFileInfo(nom).completeBaseName();
    if (genre == QLatin1String("fonction"))
        modele = QStringLiteral("function sortie = %1(entree)\n"
                                "%%%1 Résumé de la fonction, en une ligne.\n"
                                "%%   Description plus longue.\n"
                                "    sortie = entree;\nend\n")
                     .arg(racine);
    else if (genre == QLatin1String("classe"))
        modele = QStringLiteral("classdef %1\n"
                                "%%%1 Résumé de la classe, en une ligne.\n"
                                "    properties\n    end\n\n"
                                "    methods\n    end\nend\n")
                     .arg(racine);
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (interactif)
            QMessageBox::warning(this, QStringLiteral("Nouveau"),
                                 QStringLiteral("Le fichier n'a pas pu être créé."));
        return;
    }
    fichier.write(modele.toUtf8());
    fichier.close();
    rafraichirListeFichiers();
    versMoteur([this] { moteur_->reindexer(); });
    if (interactif) ouvrirFichier(chemin);
}

void FenetrePrincipale::renommerSelection(const QString& nouveauNom) {
    const QStringList noms = selectionFichiers();
    if (noms.size() != 1) return;
    const QString ancien = noms.first();
    QString nouveau = nouveauNom;
    if (nouveau.isEmpty()) {
        bool valide = false;
        nouveau = QInputDialog::getText(this, QStringLiteral("Renommer"),
                                        QStringLiteral("Nouveau nom :"), QLineEdit::Normal,
                                        ancien, &valide);
        if (!valide) return;
    }
    if (nouveau.trimmed().isEmpty() || nouveau == ancien) return;
    QDir dossier(dossierCourant_);
    const bool interactif = nouveauNom.isEmpty();
    if (QFileInfo::exists(dossier.filePath(nouveau.trimmed()))) {
        if (interactif)
            QMessageBox::warning(this, QStringLiteral("Renommer"),
                                 QStringLiteral("« %1 » existe déjà.").arg(nouveau.trimmed()));
        return;
    }
    if (!dossier.rename(ancien, nouveau.trimmed())) {
        if (interactif)
            QMessageBox::warning(this, QStringLiteral("Renommer"),
                                 QStringLiteral("« %1 » n'a pas pu être renommé.").arg(ancien));
        return;
    }
    rafraichirListeFichiers();
    versMoteur([this] { moteur_->reindexer(); });
}

void FenetrePrincipale::supprimerSelection(bool confirme) {
    const QStringList noms = selectionFichiers();
    if (noms.isEmpty()) return;
    if (!confirme) {
        const QString question =
            noms.size() == 1
                ? QStringLiteral("Supprimer « %1 » ?").arg(noms.first())
                : QStringLiteral("Supprimer ces %1 éléments ?").arg(noms.size());
        if (QMessageBox::question(this, QStringLiteral("Supprimer"), question,
                                  QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
            return;
    }
    QDir dossier(dossierCourant_);
    QStringList echecs;
    for (const QString& nom : noms) {
        QFileInfo info(dossier.filePath(nom));
        bool fait = info.isDir() ? QDir(info.absoluteFilePath()).removeRecursively()
                                 : QFile::remove(info.absoluteFilePath());
        if (!fait) echecs << nom;
    }
    if (!echecs.isEmpty() && !confirme)
        QMessageBox::warning(this, QStringLiteral("Supprimer"),
                             QStringLiteral("Ceci n'a pas pu être supprimé :\n%1")
                                 .arg(echecs.join(QLatin1Char('\n'))));
    rafraichirListeFichiers();
    versMoteur([this] { moteur_->reindexer(); });
}

// Ce que le panneau montre du dossier courant : tout ce qu'il contient,
// dossiers d'abord, avec la taille et le type — c'est la colonne « Type »
// de MATLAB, et l'icône qui va avec.
void FenetrePrincipale::rafraichirListeFichiers() {
    // La sélection survit au rafraîchissement : le panneau se reconstruit
    // à chaque commande, il ne doit pas sauter sous les yeux.
    const QString selection =
        listeFichiers_->currentItem() ? listeFichiers_->currentItem()->text(0) : QString();
    listeFichiers_->clear();
    QDir dossier(dossierCourant_);

    auto ajouter = [&](const QFileInfo& info, const QString& nom, const QIcon& icone,
                       const QString& taille, const QString& type) {
        auto* ligne = new QTreeWidgetItem(listeFichiers_);
        ligne->setText(0, nom);
        ligne->setIcon(0, icone);
        ligne->setText(1, taille);
        ligne->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
        ligne->setText(2, type);
        ligne->setToolTip(0, QDir::toNativeSeparators(info.absoluteFilePath()));
    };

    if (QDir(dossierCourant_).cdUp()) {
        auto* parent = new QTreeWidgetItem(listeFichiers_);
        parent->setText(0, QStringLiteral(".."));
        parent->setIcon(0, iconeDessinee(QStringLiteral("dossier-parent"), 16));
        parent->setText(2, QStringLiteral("Dossier parent"));
    }
    for (const QFileInfo& e :
         dossier.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
        ajouter(e, e.fileName(), iconeEntree(QString(), true), QString(),
                QStringLiteral("Dossier"));
    for (const QFileInfo& e : dossier.entryInfoList(QDir::Files, QDir::Name))
        ajouter(e, e.fileName(), iconeEntree(e.suffix(), false), tailleLisible(e.size()),
                typeFichier(e.suffix()));

    if (!selection.isEmpty()) {
        const auto trouves =
            listeFichiers_->findItems(selection, Qt::MatchExactly | Qt::MatchCaseSensitive, 0);
        if (!trouves.isEmpty()) listeFichiers_->setCurrentItem(trouves.first());
    }
}

void FenetrePrincipale::changerDossierParDialogue() {
    // Le dialogue montre les fichiers en plus des dossiers : on se repère
    // à ce qu'un dossier contient, pas à son seul nom. « ShowDirsOnly »,
    // que Qt pose par défaut, les cachait ; il faut aussi demander le
    // dialogue de Qt, celui du système ignorant l'option.
    QFileDialog dialogue(this, QStringLiteral("Choisir le dossier courant"),
                         dossierCourant_);
    dialogue.setFileMode(QFileDialog::Directory);
    dialogue.setOption(QFileDialog::ShowDirsOnly, false);
    dialogue.setOption(QFileDialog::DontUseNativeDialog, true);
    // Les fichiers paraissent, mais ne se choisissent pas : c'est un
    // dossier qu'on vient prendre.
    dialogue.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::AllDirs |
                       QDir::Hidden);
    if (dialogue.exec() != QDialog::Accepted) return;
    QStringList choisis = dialogue.selectedFiles();
    if (choisis.isEmpty()) return;
    QString chemin = choisis.first();
    // Un clic sur un fichier désigne le dossier qui le contient.
    QFileInfo info(chemin);
    if (info.exists() && !info.isDir()) chemin = info.absolutePath();
    if (chemin.isEmpty()) return;
    QMetaObject::invokeMethod(moteur_, "changerDossier", Qt::QueuedConnection,
                              Q_ARG(QString, chemin));
}

void FenetrePrincipale::effacerCommandes() { console_->effacer(); }

// Trace la variable choisie dans l'espace de travail, comme l'onglet
// TRACÉS de MATLAB. Sans sélection, on le dit plutôt que de ne rien faire.
void FenetrePrincipale::tracerSelection(const QString& fonction) {
    int ligne = tableVariables_->currentRow();
    if (ligne < 0 || !tableVariables_->item(ligne, 0)) {
        ecrire(QStringLiteral("Choisissez d'abord une variable dans l'espace de "
                              "travail.\n"),
               theme::avertissement().name());
        return;
    }
    envoyer(fonction + QLatin1Char('(') + tableVariables_->item(ligne, 0)->text() +
            QLatin1Char(')'));
}

// --- débogueur ------------------------------------------------------------

Editeur* FenetrePrincipale::editeurDuFichier(const QString& fichier) {
    // Le débogueur nomme les fichiers par leur nom court ; on retrouve
    // l'onglet qui le porte, ou on l'ouvre.
    QFileInfo cible(fichier);
    for (int k = 0; k < onglets_->count(); ++k) {
        auto* e = qobject_cast<Editeur*>(onglets_->widget(k));
        if (!e || e->fichier().isEmpty()) continue;
        QFileInfo info(e->fichier());
        if (info.completeBaseName() == cible.completeBaseName() ||
            info.absoluteFilePath() == cible.absoluteFilePath())
            return e;
    }
    if (cible.isFile()) {
        ouvrirFichier(cible.absoluteFilePath());
        return qobject_cast<Editeur*>(onglets_->currentWidget());
    }
    // Le fichier n'est pas ouvert : on le cherche dans le dossier courant.
    QString essai = QDir(dossierCourant_).filePath(cible.completeBaseName() + ".m");
    if (QFileInfo::exists(essai)) {
        ouvrirFichier(essai);
        return qobject_cast<Editeur*>(onglets_->currentWidget());
    }
    return nullptr;
}

// Un appel au moteur qui marche dans les deux etats du fil de calcul :
// en file quand il tourne — la modification arrive alors entre deux
// commandes, sans course —, en direct quand il dort dans le crochet
// d'arret, ou plus rien ne depile la file mais ou rien non plus ne lit
// l'interpreteur.
void FenetrePrincipale::versMoteur(std::function<void()> action) {
    if (moteur_->arrete()) {
        action();
        return;
    }
    QMetaObject::invokeMethod(moteur_, std::move(action), Qt::QueuedConnection);
}

void FenetrePrincipale::surArret(const QString& fichier, int ligne) {
    enPause_ = true;
    if (simulink_) simulink_->definirArretDebogueur(true);
    activerCommandesDebogueur(true);
    etat_->setText(QStringLiteral("arrêté ligne %1").arg(ligne));
    if (Editeur* e = editeurDuFichier(fichier)) {
        onglets_->setCurrentWidget(e);
        centre_->setCurrentWidget(onglets_);
        e->definirLigneArret(ligne);
    }
    // L'invite passe à « K>> », comme MATLAB : on peut regarder et
    // modifier les variables sans reprendre l'exécution.
    console_->poserInvite(QStringLiteral("K>> "));
    console_->setFocus();
}

void FenetrePrincipale::surReprise() {
    enPause_ = false;
    // Ce qui attendait portait sur les variables de l'arrêt.
    attenteVariables_.clear();
    envoiVariables_ = false;
    if (simulink_) simulink_->definirArretDebogueur(false);
    activerCommandesDebogueur(false);
    poserOccupe(occupe_);
    for (int k = 0; k < onglets_->count(); ++k)
        if (auto* e = qobject_cast<Editeur*>(onglets_->widget(k))) e->definirLigneArret(0);
}

void FenetrePrincipale::surPointArret(int ligne, bool pose) {
    auto* editeur = qobject_cast<Editeur*>(sender());
    if (!editeur) return;
    if (editeur->fichier().isEmpty()) {
        ecrire(QStringLiteral("Enregistrez le fichier avant d'y poser un point "
                              "d'arrêt.\n"),
               theme::avertissement().name());
        editeur->basculerPointArret(ligne);   // annule la pastille
        return;
    }
    QString fichier = editeur->fichier();
    versMoteur([this, pose, fichier, ligne] {
        if (pose) moteur_->poserPointArret(fichier, ligne);
        else moteur_->retirerPointArret(fichier, ligne);
    });
    rafraichirPointsArret();
}

void FenetrePrincipale::rafraichirPointsArret() {
    if (!listePointsArret_) return;
    listePointsArret_->clear();
    for (int k = 0; k < onglets_->count(); ++k) {
        auto* e = qobject_cast<Editeur*>(onglets_->widget(k));
        if (!e || e->fichier().isEmpty()) continue;
        QString nom = QFileInfo(e->fichier()).fileName();
        QList<int> lignes = e->pointsArret().values();
        std::sort(lignes.begin(), lignes.end());
        for (int ligne : lignes)
            listePointsArret_->addItem(QStringLiteral("%1 : %2").arg(nom).arg(ligne));
    }
}

void FenetrePrincipale::activerCommandesDebogueur(bool actif) {
    for (QAction* a : {aContinuer_, aPasAPas_, aEntrer_, aSortir_, aQuitterDebug_})
        if (a) a->setEnabled(actif);
}

// Les cinq commandes. ActionDebogueur : 0 continuer, 1 pas a pas,
// 2 entrer, 3 sortir, 4 quitter. Toutes appellent le moteur DIRECTEMENT :
// le fil de calcul dort dans le crochet, il n'y a plus de boucle
// d'evenements pour delivrer une connexion en file.
void FenetrePrincipale::continuerExecution() { moteur_->reprendre(0); }
void FenetrePrincipale::pasAPas()            { moteur_->reprendre(1); }
void FenetrePrincipale::entrerDedans()       { moteur_->reprendre(2); }
void FenetrePrincipale::sortirDe()           { moteur_->reprendre(3); }
void FenetrePrincipale::quitterDebogage()    { moteur_->reprendre(4); }

void FenetrePrincipale::retirerTousPointsArret() {
    versMoteur([this] { moteur_->retirerTousPointsArret(); });
    for (int k = 0; k < onglets_->count(); ++k) {
        auto* e = qobject_cast<Editeur*>(onglets_->widget(k));
        if (!e) continue;
        for (int ligne : e->pointsArret().values()) e->basculerPointArret(ligne);
    }
    rafraichirPointsArret();
}

void FenetrePrincipale::commenterSelection() {
    if (Editeur* e = editeurCourant()) e->commenter();
}

void FenetrePrincipale::decommenterSelection() {
    if (Editeur* e = editeurCourant()) e->decommenter();
}

void FenetrePrincipale::aPropos() {
    QMessageBox::about(
        this, QStringLiteral("À propos de MatLibre"),
        QStringLiteral("<b>MatLibre %1</b><br><br>"
                       "Clone libre du langage MATLAB, écrit en C++17.<br>"
                       "Aucun code MathWorks n'est repris.<br><br>"
                       "L'interpréteur tourne dans ce processus : l'espace de "
                       "travail que montre le panneau de droite est celui de la "
                       "fenêtre de commandes.")
            .arg(QLatin1String(MATLIBRE_VERSION)));
}

void FenetrePrincipale::closeEvent(QCloseEvent* evenement) {
    QSettings reglages;
    reglages.setValue(QStringLiteral("fenetre/geometrie"), saveGeometry());
    reglages.setValue(QStringLiteral("fenetre/etat"), saveState());
    EditeurMasque* masque = simulink_ ? simulink_->editeurMasque() : nullptr;
    if (masque && !masque->peutFermer()) {
        evenement->ignore();
        return;
    }
    for (int k = 0; k < onglets_->count(); ++k) {
        if (!peutFermerOnglet(k)) {
            evenement->ignore();
            return;
        }
    }
    if (masque) masque->abandonner();   // sans redemander
    evenement->accept();
}

// « Enregistrer » ne suffisait pas à dire que c'était fait : un script
// sans nom ouvre « Enregistrer sous », que l'on peut annuler, et
// l'écriture peut échouer. On relit donc l'état du document après coup —
// la fenêtre se fermait sinon sur un travail qui n'était nulle part.
bool FenetrePrincipale::peutFermerOnglet(int index) {
    auto* e = qobject_cast<Editeur*>(onglets_->widget(index));
    if (!e || !e->document()->isModified()) return true;
    auto reponse = QMessageBox::question(
        this, QStringLiteral("MatLibre"),
        QStringLiteral("« %1 » a été modifié. Enregistrer les modifications ?")
            .arg(e->titre()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (reponse == QMessageBox::Discard) return true;
    if (reponse != QMessageBox::Save) return false;
    onglets_->setCurrentIndex(index);
    enregistrer();
    if (e->document()->isModified()) {
        etat_->setText(QStringLiteral("« %1 » n'a pas été enregistré")
                           .arg(e->titre()));
        return false;
    }
    return true;
}
