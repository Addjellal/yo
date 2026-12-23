// FenetreInspecteur.cpp — les passages, leurs tracés et leur comparaison.
#include "FenetreInspecteur.h"

#include <QAction>
#include <QActionGroup>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "Ruban.h"
#include "Theme.h"

using namespace matlibre;

namespace {

const int kCasesParLigne = 8;   // la grille va jusqu'à huit sur huit
const int kArchive = -1;        // l'identifiant de la ligne « Archive »

int identifiantCase(int ligne, int colonne) {
    return (ligne - 1) * kCasesParLigne + colonne;
}

QString nombre(double v) { return QString::number(v, 'g', 6); }

QColor couleurDe(const double (&c)[3]) {
    auto borne = [](double x) { return std::isfinite(x) ? std::clamp(x, 0.0, 1.0) : 0.0; };
    return QColor::fromRgbF((float)borne(c[0]), (float)borne(c[1]), (float)borne(c[2]));
}

Valeur nombreValeur(double v) { return Valeur::scalaire(v); }
Valeur texteValeur(const QString& t) { return Valeur::texte(t.toStdString()); }

// Un échantillon du trait d'un signal, pour sa ligne dans l'arbre.
QIcon iconeTrait(const SignalInspecteur& s) {
    QPixmap image(36, 14);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing, true);
    QPen crayon(couleurDe(s.couleur), std::clamp(s.epaisseur + 1.0, 1.5, 5.0));
    if (s.trait == QLatin1String("--")) crayon.setStyle(Qt::DashLine);
    else if (s.trait == QLatin1String(":")) crayon.setStyle(Qt::DotLine);
    else if (s.trait == QLatin1String("-.")) crayon.setStyle(Qt::DashDotLine);
    p.setPen(crayon);
    p.drawLine(QPointF(2, 7), QPointF(34, 7));
    return QIcon(image);
}

// La valeur d'une courbe à un instant : celle d'un point relevé, ou celle
// que donne l'interpolation du signal (EXACTE devient faux). Hors de ses
// instants, ou entre deux points d'un signal sans interpolation : NaN.
double valeurEn(const TraceInspecteur& c, double t, bool& exacte) {
    exacte = true;
    if (c.t.empty() || !(t >= c.t.front()) || !(t <= c.t.back())) return NAN;
    // le dernier point à cet instant ou avant : à un instant répété, la
    // dernière valeur compte
    const std::size_t k =
        (std::size_t)(std::upper_bound(c.t.begin(), c.t.end(), t) - c.t.begin()) - 1;
    if (c.t[k] == t || k + 1 >= c.t.size()) return c.y[k];
    exacte = false;
    if (c.mode == QLatin1String("none")) return NAN;
    if (c.mode == QLatin1String("zoh")) return c.y[k];
    const double part = (t - c.t[k]) / (c.t[k + 1] - c.t[k]);
    return c.y[k] + part * (c.y[k + 1] - c.y[k]);
}

Serie courbe(const std::vector<double>& t, const std::vector<double>& y, const QColor& couleur,
             const QString& trait, double epaisseur, const QString& mode) {
    Serie s;
    s.x = t;
    s.y = y;
    s.couleur = couleur.name().toStdString();
    s.epaisseur = std::max(epaisseur, 1.0);
    s.style = trait.toStdString();
    s.genre = mode == QLatin1String("zoh") ? GenreTrace::Escalier : GenreTrace::Ligne;
    if (mode == QLatin1String("none")) {   // des points, sans rien entre eux
        s.style = "none";
        s.marqueur = ".";
        s.tailleMarqueur = 10;
    }
    return s;
}

std::shared_ptr<Axes> axe(int identifiant, int lignes, int colonnes, int position) {
    auto a = std::make_shared<Axes>();
    a->identifiant = identifiant;
    a->rangee = lignes;
    a->colonne = colonnes;
    a->position = position;
    a->grille = true;
    // Les noms des signaux sont du texte : « x_1 » n'y est pas un indice.
    a->interpretes["legend"] = "none";
    a->interpretes["title"] = "none";
    return a;
}

void ajouterCourbe(Axes& a, Serie s, const QString& nom) {
    s.identifiant = ++a.prochaineSerie;
    s.etiquette = nom.toStdString();
    a.series.push_back(std::move(s));
    a.legende.push_back(nom.toStdString());
    a.legendeVisible = true;
}

void bornesTemps(Figure& f, double debut, double fin) {
    if (!(fin > debut)) return;
    for (auto& a : f.axes) {
        a->limitesManuellesX = true;
        a->xmin = debut;
        a->xmax = fin;
    }
}

// Ce que dit une issue de la comparaison, et sa couleur.
struct Issue {
    const char* statut;
    const char* texte;
    const char* couleur;
};
const Issue kIssues[] = {
    {"WithinTolerance", "dans la tolérance", "#1a8a3a"},
    {"OutOfTolerance", "hors tolérance", "#c62828"},
    {"Unaligned", "sans pendant", "#b26a00"},
    {"UnitsMismatch", "unités différentes", "#c62828"},
    {"DataTypeMismatch", "types différents", "#c62828"},
    {"TimeMismatch", "instants différents", "#c62828"},
    {"StartStopMismatch", "début ou fin différents", "#c62828"},
    {"Empty", "vide", "#707070"},
    {"EmptySynced", "aucun instant commun", "#707070"},
    {"Unsupported", "non comparable", "#707070"},
    {"Canceled", "non calculé", "#707070"},
};

Issue issueDe(const QString& statut) {
    for (const Issue& i : kIssues)
        if (statut == QLatin1String(i.statut)) return i;
    return {"", "", "#707070"};
}

QTableWidgetItem* caseFixe(const QString& texte) {
    auto* c = new QTableWidgetItem(texte);
    c->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    return c;
}

QString nomPassage(const PassageInspecteur& p) {
    return p.nom.isEmpty() ? QStringLiteral("(sans nom)") : p.nom;
}

}  // namespace

// --- les tracés et leurs curseurs -------------------------------------------

VueTraces::VueTraces(QWidget* parent) : VueFigure(parent) {
    connect(this, &VueFigure::vueReglee, this, &VueTraces::surVueReglee);
}

void VueTraces::definirTraces(const Figure& figure, const QVector<double>& curseurs, int actif) {
    figure_ = figure;
    actif_ = actif;
    // Un curseur que la souris tient garde la place qu'elle lui donne.
    if (tire_ < 0 || tire_ >= curseurs.size()) {
        curseurs_ = curseurs;
        tire_ = -1;
    }
    poser();
}

void VueTraces::ajuster() {
    temps_ = ReglageVue();
    ordonnees_.clear();
    poser();
}

// L'axe du temps est commun aux cases : le zoom de l'une les zoome toutes.
void VueTraces::surVueReglee(const ReglageVue& r) {
    if (r.poserX) temps_ = r;
    if (r.poserY) ordonnees_[r.axe] = r;
    poser();
}

void VueTraces::poser() {
    FigureCopiee f;
    f.contenu = true;
    f.figure = figure_;
    f.figure.axes.clear();
    for (const auto& origine : figure_.axes) {
        auto a = std::make_shared<Axes>(*origine);
        if (temps_.poserX && temps_.manuelX) {
            a->limitesManuellesX = true;
            a->xmin = temps_.xmin;
            a->xmax = temps_.xmax;
        }
        const auto y = ordonnees_.constFind(a->identifiant);
        if (y != ordonnees_.constEnd() && y->manuelY) {
            a->limitesManuellesY = true;
            a->ymin = y->ymin;
            a->ymax = y->ymax;
        }
        f.figure.axes.push_back(a);
    }
    definirFigure(f);
}

void VueTraces::paintEvent(QPaintEvent* evenement) {
    VueFigure::paintEvent(evenement);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    if (cadres().size() > 1)
        for (const CadreAxe& c : cadres())
            if (c.identifiant == actif_) {
                p.setPen(QPen(QColor("#0072bd"), 2));
                p.setBrush(Qt::NoBrush);
                p.drawRect(QRectF(QPointF(c.gauche, c.haut), QPointF(c.droite, c.bas)));
            }
    QFont police = font();
    police.setPixelSize(11);
    p.setFont(police);
    const QFontMetricsF metrique(police);
    // Une étiquette centrée sur X, tenue dans la boîte de l'axe.
    auto etiquette = [&](const CadreAxe& c, double x, double haut, const QString& texte,
                         const QColor& fond) {
        const double l = metrique.horizontalAdvance(texte) + 10, h = metrique.height() + 2;
        const double g = std::max(c.gauche, std::min(x - l / 2, c.droite - l));
        p.setPen(Qt::NoPen);
        p.setBrush(fond);
        p.drawRoundedRect(QRectF(g, haut, l, h), 3, 3);
        p.setPen(Qt::white);
        p.drawText(QRectF(g, haut, l, h), Qt::AlignCenter, texte);
    };
    for (const CadreAxe& c : cadres()) {
        double places[2] = {NAN, NAN};
        for (int k = 0; k < curseurs_.size() && k < 2; ++k) {
            double x = 0, y = 0;
            if (!pixelDuPoint(c, curseurs_[k], c.ymin, 0, x, y)) continue;
            if (x < c.gauche - 0.5 || x > c.droite + 0.5) continue;
            places[k] = x;
            p.setPen(QPen(QColor("#303030"), 1.5));
            p.drawLine(QPointF(x, c.haut), QPointF(x, c.bas));
            etiquette(c, x, c.haut + 2, nombre(curseurs_[k]), QColor("#303030"));
        }
        if (std::isfinite(places[0]) && std::isfinite(places[1])) {
            const double y = c.bas - 12;
            p.setPen(QPen(QColor("#606060"), 1, Qt::DashLine));
            p.drawLine(QPointF(places[0], y), QPointF(places[1], y));
            etiquette(c, (places[0] + places[1]) / 2, y - metrique.height() / 2 - 1,
                      nombre(std::fabs(curseurs_[1] - curseurs_[0])), QColor("#606060"));
        }
    }
}

void VueTraces::mousePressEvent(QMouseEvent* evenement) {
    const QPointF point = evenement->position();
    if (evenement->button() == Qt::LeftButton) {
        for (const CadreAxe& c : cadres()) {
            if (point.x() < c.gauche - 6 || point.x() > c.droite + 6 || point.y() < c.haut ||
                point.y() > c.bas)
                continue;
            double proche = 6;
            for (int k = 0; k < curseurs_.size(); ++k) {
                double x = 0, y = 0;
                if (!pixelDuPoint(c, curseurs_[k], c.ymin, 0, x, y)) continue;
                if (std::fabs(x - point.x()) > proche) continue;
                proche = std::fabs(x - point.x());
                tire_ = k;
            }
            if (tire_ >= 0) {
                setCursor(Qt::SizeHorCursor);
                return;
            }
            if (c.identifiant != actif_) emit axeChoisi(c.identifiant);
            break;
        }
    }
    VueFigure::mousePressEvent(evenement);
}

void VueTraces::mouseMoveEvent(QMouseEvent* evenement) {
    if (tire_ < 0) {
        VueFigure::mouseMoveEvent(evenement);
        return;
    }
    if (cadres().empty()) return;
    // Les cases d'une même colonne ont le même axe du temps ; celle sous la
    // souris donne l'instant, ou à défaut la plus proche.
    const CadreAxe* cadre = &cadres().front();
    double ecart = INFINITY;
    for (const CadreAxe& c : cadres()) {
        const double x = evenement->position().x();
        const double d = x < c.gauche ? c.gauche - x : x > c.droite ? x - c.droite : 0;
        if (d < ecart) {
            ecart = d;
            cadre = &c;
        }
    }
    double point[3] = {0, 0, 0};
    const double x = std::clamp(evenement->position().x(), cadre->gauche, cadre->droite);
    pointDuPixel(*cadre, x, evenement->position().y(), point);
    curseurs_[tire_] = point[0];
    update();
    emit curseursBougent();
}

void VueTraces::mouseReleaseEvent(QMouseEvent* evenement) {
    if (tire_ < 0) {
        VueFigure::mouseReleaseEvent(evenement);
        return;
    }
    tire_ = -1;
    unsetCursor();
    // Un curseur passé de l'autre côté échange son rôle avec l'autre.
    std::sort(curseurs_.begin(), curseurs_.end());
    update();
    emit curseursBougent();
    emit curseursPlaces(curseurs_);
}

// --- la fenêtre ---------------------------------------------------------------

FenetreInspecteur::FenetreInspecteur(QWidget* parent) : QMainWindow(parent) {
    setObjectName(QStringLiteral("fenetreInspecteur"));
    setWindowTitle(QStringLiteral("Inspecteur de données de simulation"));
    resize(1120, 720);
    volets_ = new QTabWidget;
    volets_->setDocumentMode(true);
    volets_->addTab(construireInspecter(), QStringLiteral("Inspecter"));
    volets_->addTab(construireComparer(), QStringLiteral("Comparer"));
    setCentralWidget(volets_);
    construireBarre();
    statusBar();
    // Le menu des curseurs dit ceux du volet qu'on regarde.
    connect(volets_, &QTabWidget::currentChanged, this, [this] { definirEtat(etat_); });
    definirEtat(etat_);
}

void FenetreInspecteur::construireBarre() {
    auto* barre = addToolBar(QStringLiteral("Inspecteur"));
    barre->setObjectName(QStringLiteral("barreInspecteur"));
    barre->setMovable(false);
    barre->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    QAction* a = barre->addAction(iconeDessinee(QStringLiteral("ouvrir"), 20),
                                  QStringLiteral("Importer"));
    a->setToolTip(QStringLiteral("Un fichier .mat, dans un passage neuf"));
    connect(a, &QAction::triggered, this, &FenetreInspecteur::importer);
    a = barre->addAction(iconeDessinee(QStringLiteral("enregistrer"), 20),
                         QStringLiteral("Exporter"));
    a->setToolTip(QStringLiteral("Le passage choisi, dans un fichier .mat"));
    connect(a, &QAction::triggered, this, [this] {
        for (const PassageInspecteur& p : etat_.passages)
            for (int k = p.debut; k < p.debut + p.nombre && k < etat_.signaux.size(); ++k)
                if (etat_.signaux[k].id == choisi()) return exporter(p.id);
        if (passageDe(choisi())) return exporter(choisi());
        montrerErreur(QStringLiteral("choisissez d'abord un passage dans la liste"));
    });
    a = barre->addAction(iconeDessinee(QStringLiteral("effacer"), 20),
                         QStringLiteral("Supprimer"));
    a->setToolTip(QStringLiteral("Le passage ou le signal choisi"));
    connect(a, &QAction::triggered, this, &FenetreInspecteur::supprimerChoisi);
    barre->addSeparator();

    // La grille des tracés.
    auto* bGrille = new QToolButton;
    bGrille->setText(QStringLiteral("Disposition"));
    bGrille->setToolTip(QStringLiteral("Le nombre de cases des tracés ; un clic dans une case "
                                       "la rend active, et les coches y tracent"));
    bGrille->setPopupMode(QToolButton::InstantPopup);
    auto* mGrille = new QMenu(bGrille);
    const int grilles[][2] = {{1, 1}, {2, 1}, {3, 1}, {4, 1}, {1, 2}, {2, 2}, {3, 2}, {3, 3}};
    for (const auto& g : grilles) {
        QAction* choix =
            mGrille->addAction(QStringLiteral("%1 × %2").arg(g[0]).arg(g[1]));
        const int l = g[0], c = g[1];
        connect(choix, &QAction::triggered, this, [this, l, c] {
            envoyer(QStringLiteral("grille"), {nombreValeur(l), nombreValeur(c)});
        });
    }
    bGrille->setMenu(mGrille);
    barre->addWidget(bGrille);

    auto* bCurseurs = new QToolButton;
    bCurseurs->setText(QStringLiteral("Curseurs"));
    bCurseurs->setToolTip(QStringLiteral("Aucun, un ou deux curseurs, qui se tirent à la "
                                         "souris"));
    bCurseurs->setPopupMode(QToolButton::InstantPopup);
    auto* mCurseurs = new QMenu(bCurseurs);
    nombreCurseurs_ = new QActionGroup(this);
    const QString noms[] = {QStringLiteral("Aucun curseur"), QStringLiteral("Un curseur"),
                            QStringLiteral("Deux curseurs")};
    for (int n = 0; n < 3; ++n) {
        QAction* choix = mCurseurs->addAction(noms[n]);
        choix->setObjectName(QStringLiteral("curseurs%1").arg(n));
        choix->setCheckable(true);
        nombreCurseurs_->addAction(choix);
        connect(choix, &QAction::triggered, this, [this, n] {
            envoyer(QStringLiteral("curseurs"),
                    {texteValeur(voletComparer() ? QStringLiteral("compare")
                                                 : QStringLiteral("inspect")),
                     nombreValeur(n)});
        });
    }
    bCurseurs->setMenu(mCurseurs);
    barre->addWidget(bCurseurs);

    a = barre->addAction(iconeDessinee(QStringLiteral("restaurer"), 20),
                         QStringLiteral("Ajuster à la vue"));
    a->setObjectName(QStringLiteral("ajuster"));
    a->setToolTip(QStringLiteral("Montrer toutes les données tracées"));
    connect(a, &QAction::triggered, this,
            [this] { (voletComparer() ? ecarts_ : traces_)->ajuster(); });
    a = barre->addAction(QStringLiteral("Effacer les tracés"));
    a->setToolTip(QStringLiteral("Décocher tous les signaux, dans toutes les cases"));
    connect(a, &QAction::triggered, this, [this] { envoyer(QStringLiteral("effacerTraces")); });
    barre->addSeparator();

    archiver_ = new QCheckBox(QStringLiteral("Archiver"));
    archiver_->setToolTip(QStringLiteral("À chaque simulation, ranger la précédente du même "
                                         "modèle dans l'archive et reprendre ses tracés"));
    connect(archiver_, &QCheckBox::clicked, this, [this](bool oui) {
        envoyer(QStringLiteral("archiver"), {Valeur::booleen(oui)});
    });
    barre->addWidget(archiver_);
}

QWidget* FenetreInspecteur::construireInspecter() {
    arbre_ = new QTreeWidget;
    arbre_->setObjectName(QStringLiteral("arbrePassages"));
    arbre_->setHeaderLabels({QStringLiteral("Nom"), QStringLiteral("Trait")});
    arbre_->header()->setStretchLastSection(false);
    arbre_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    arbre_->header()->setSectionResizeMode(1, QHeaderView::Fixed);
    arbre_->setColumnWidth(1, 52);
    arbre_->setIconSize(QSize(36, 14));
    arbre_->setEditTriggers(QAbstractItemView::EditKeyPressed |
                            QAbstractItemView::SelectedClicked);
    arbre_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(arbre_, &QTreeWidget::itemChanged, this, &FenetreInspecteur::surElementChange);
    connect(arbre_, &QTreeWidget::customContextMenuRequested, this,
            &FenetreInspecteur::menuArbre);
    connect(arbre_, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* e) {
        if (!remplissage_) repliees_.insert(e->data(0, Qt::UserRole).toInt());
    });
    connect(arbre_, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* e) {
        if (!remplissage_) repliees_.remove(e->data(0, Qt::UserRole).toInt());
    });

    traces_ = new VueTraces;
    traces_->setObjectName(QStringLiteral("tracesInspecter"));
    connect(traces_, &VueTraces::axeChoisi, this, [this](int identifiant) {
        envoyer(QStringLiteral("case"),
                {nombreValeur((identifiant - 1) / kCasesParLigne + 1),
                 nombreValeur((identifiant - 1) % kCasesParLigne + 1)});
    });
    connect(traces_, &VueTraces::curseursBougent, this, &FenetreInspecteur::remplirValeurs);
    connect(traces_, &VueTraces::curseursPlaces, this, [this](const QVector<double>& t) {
        envoyer(QStringLiteral("placer"),
                {Valeur::texte("inspect"), Valeur::ligne({t.begin(), t.end()})});
    });

    valeurs_ = new QTableWidget;
    valeurs_->setObjectName(QStringLiteral("valeursCurseurs"));
    valeurs_->verticalHeader()->hide();
    valeurs_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    valeurs_->setMaximumHeight(190);

    auto* droite = new QSplitter(Qt::Vertical);
    droite->addWidget(traces_);
    droite->addWidget(valeurs_);
    droite->setStretchFactor(0, 1);
    auto* volet = new QSplitter(Qt::Horizontal);
    volet->addWidget(arbre_);
    volet->addWidget(droite);
    volet->setStretchFactor(1, 1);
    volet->setSizes({320, 800});
    return volet;
}

QWidget* FenetreInspecteur::construireComparer() {
    reference_ = new QComboBox;
    reference_->setObjectName(QStringLiteral("reference"));
    compare_ = new QComboBox;
    compare_->setObjectName(QStringLiteral("compare"));
    for (QComboBox* c : {reference_, compare_})
        c->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* haut = new QHBoxLayout;
    haut->addWidget(new QLabel(QStringLiteral("Référence")));
    haut->addWidget(reference_, 1);
    haut->addWidget(new QLabel(QStringLiteral("Comparé à")));
    haut->addWidget(compare_, 1);
    const QString noms[] = {QStringLiteral("Tolérance absolue"), QStringLiteral("relative"),
                            QStringLiteral("en temps")};
    const QString aides[] = {
        QStringLiteral("L'écart admis, dans l'unité du signal"),
        QStringLiteral("L'écart admis, en fraction de la référence : 0.01 pour 1 %"),
        QStringLiteral("Le décalage admis, en secondes")};
    for (int k = 0; k < 3; ++k) {
        tolerances_[k] = new QLineEdit(QStringLiteral("0"));
        tolerances_[k]->setObjectName(QStringLiteral("tolerance%1").arg(k));
        tolerances_[k]->setMaximumWidth(70);
        tolerances_[k]->setToolTip(aides[k] +
                                   QStringLiteral(" ; un signal peut avoir la sienne"));
        connect(tolerances_[k], &QLineEdit::returnPressed, this, &FenetreInspecteur::comparer);
        haut->addWidget(new QLabel(noms[k]));
        haut->addWidget(tolerances_[k]);
    }
    auto* bouton = new QPushButton(QStringLiteral("Comparer"));
    bouton->setObjectName(QStringLiteral("boutonComparer"));
    connect(bouton, &QPushButton::clicked, this, &FenetreInspecteur::comparer);
    haut->addWidget(bouton);

    resume_ = new QLabel;
    resume_->setObjectName(QStringLiteral("resumeComparaison"));
    resultats_ = new QTableWidget(0, 6);
    resultats_->setObjectName(QStringLiteral("resultatsComparaison"));
    resultats_->setHorizontalHeaderLabels(
        {QStringLiteral("Signal"), QStringLiteral("Résultat"), QStringLiteral("Écart max."),
         QStringLiteral("Tol. abs."), QStringLiteral("Tol. rel."), QStringLiteral("Tol. temps")});
    resultats_->verticalHeader()->hide();
    resultats_->setSelectionBehavior(QAbstractItemView::SelectRows);
    resultats_->setSelectionMode(QAbstractItemView::SingleSelection);
    resultats_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    resultats_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    connect(resultats_, &QTableWidget::cellChanged, this,
            &FenetreInspecteur::surToleranceChangee);
    connect(resultats_, &QTableWidget::currentCellChanged, this, [this](int ligne) {
        if (!remplissage_ && ligne >= 0)
            envoyer(QStringLiteral("resultat"), {nombreValeur(ligne + 1)});
    });
    ecarts_ = new VueTraces;
    ecarts_->setObjectName(QStringLiteral("tracesComparer"));
    connect(ecarts_, &VueTraces::curseursPlaces, this, [this](const QVector<double>& t) {
        envoyer(QStringLiteral("placer"),
                {Valeur::texte("compare"), Valeur::ligne({t.begin(), t.end()})});
    });

    auto* milieu = new QSplitter(Qt::Horizontal);
    milieu->addWidget(resultats_);
    milieu->addWidget(ecarts_);
    milieu->setStretchFactor(1, 1);
    milieu->setSizes({560, 560});
    auto* page = new QWidget;
    auto* colonne = new QVBoxLayout(page);
    colonne->addLayout(haut);
    colonne->addWidget(resume_);
    colonne->addWidget(milieu, 1);
    return page;
}

void FenetreInspecteur::envoyer(const QString& action, std::vector<Valeur> args) {
    statusBar()->clearMessage();
    emit geste(action, args);
}

void FenetreInspecteur::choisirVolet(int volet) { volets_->setCurrentIndex(volet == 2 ? 1 : 0); }

bool FenetreInspecteur::voletComparer() const { return volets_->currentIndex() == 1; }

void FenetreInspecteur::showEvent(QShowEvent* evenement) {
    QMainWindow::showEvent(evenement);
    if (!evenement->spontaneous()) emit suiviDemande(true);
}

void FenetreInspecteur::hideEvent(QHideEvent* evenement) {
    QMainWindow::hideEvent(evenement);
    if (!evenement->spontaneous()) emit suiviDemande(false);
}

void FenetreInspecteur::montrerErreur(const QString& message) {
    statusBar()->showMessage(message);
}

void FenetreInspecteur::definirEtat(const EtatInspecteur& etat) {
    if (&etat != &etat_) etat_ = etat;
    remplissage_ = true;
    remplirArbre();
    remplirTraces();
    remplirValeurs();
    remplirComparaison();
    const int n =
        (int)std::min<qsizetype>(2, voletComparer() ? etat_.curseursComparer.size()
                                                    : etat_.curseurs.size());
    nombreCurseurs_->actions().at(n)->setChecked(true);
    archiver_->setChecked(etat_.archiver);
    remplissage_ = false;
}

const SignalInspecteur* FenetreInspecteur::signalDe(int id) const {
    for (const SignalInspecteur& s : etat_.signaux)
        if (s.id == id) return &s;
    return nullptr;
}

const PassageInspecteur* FenetreInspecteur::passageDe(int id) const {
    for (const PassageInspecteur& p : etat_.passages)
        if (p.id == id) return &p;
    return nullptr;
}

int FenetreInspecteur::choisi() const {
    const QTreeWidgetItem* e = arbre_->currentItem();
    return e ? e->data(0, Qt::UserRole).toInt() : 0;
}

// Le dernier passage en haut, comme dans Simulink ; l'archive dessous.
void FenetreInspecteur::remplirArbre() {
    const int courant = choisi();
    arbre_->clear();
    QTreeWidgetItem* archive = nullptr;
    QTreeWidgetItem* aChoisir = nullptr;
    int archives = 0;
    auto deplier = [this](QTreeWidgetItem* e, int id) { e->setExpanded(!repliees_.contains(id)); };
    for (int k = (int)etat_.passages.size() - 1; k >= 0; --k) {
        const PassageInspecteur& p = etat_.passages[k];
        auto* ligne = new QTreeWidgetItem({nomPassage(p)});
        ligne->setData(0, Qt::UserRole, p.id);
        ligne->setToolTip(0, p.infos);
        ligne->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable);
        QFont gras = ligne->font(0);
        gras.setBold(true);
        ligne->setFont(0, gras);
        if (p.archive) {
            if (!archive) {
                archive = new QTreeWidgetItem;
                archive->setData(0, Qt::UserRole, kArchive);
                archive->setFlags(Qt::ItemIsEnabled);
                archive->setForeground(0, theme::texteEteint());
            }
            ++archives;
            archive->addChild(ligne);
        } else {
            arbre_->addTopLevelItem(ligne);
        }
        if (p.id == courant) aChoisir = ligne;
        QVector<QTreeWidgetItem*> parents{ligne};
        for (int j = p.debut; j < p.debut + p.nombre && j < etat_.signaux.size(); ++j) {
            const SignalInspecteur& s = etat_.signaux[j];
            parents.resize(std::min<qsizetype>(parents.size(), s.niveau + 1));
            auto* e = new QTreeWidgetItem(parents.last(), {s.nom});
            e->setData(0, Qt::UserRole, s.id);
            e->setToolTip(0, s.infos);
            Qt::ItemFlags drapeaux = Qt::ItemIsEnabled | Qt::ItemIsSelectable |
                                     Qt::ItemIsEditable;
            if (!s.groupe) {
                drapeaux |= Qt::ItemIsUserCheckable;
                e->setCheckState(0, s.coche ? Qt::Checked : Qt::Unchecked);
                e->setIcon(1, iconeTrait(s));
            }
            e->setFlags(drapeaux);
            if (s.id == courant) aChoisir = e;
            parents.push_back(e);
        }
    }
    if (archive) {
        archive->setText(0, QStringLiteral("Archive (%1)").arg(archives));
        arbre_->addTopLevelItem(archive);
        deplier(archive, kArchive);
    }
    for (QTreeWidgetItemIterator it(arbre_); *it; ++it)
        if ((*it)->childCount() > 0) deplier(*it, (*it)->data(0, Qt::UserRole).toInt());
    if (aChoisir) arbre_->setCurrentItem(aChoisir);
}

void FenetreInspecteur::remplirTraces() {
    Figure f;
    f.lignes = etat_.lignes;
    f.colonnes = etat_.colonnes;
    // Deux passages tracés ensemble : la légende dit de qui est chaque
    // courbe.
    bool plusieurs = false;
    for (const TraceInspecteur& t : etat_.traces)
        if (t.passage != etat_.traces.first().passage) plusieurs = true;
    double debut = INFINITY, fin = -INFINITY;
    for (int l = 1; l <= etat_.lignes; ++l) {
        for (int c = 1; c <= etat_.colonnes; ++c) {
            auto a = axe(identifiantCase(l, c), etat_.lignes, etat_.colonnes,
                         (l - 1) * etat_.colonnes + c);
            for (const TraceInspecteur& t : etat_.traces) {
                if (t.ligne != l || t.colonne != c) continue;
                ajouterCourbe(*a, courbe(t.t, t.y, couleurDe(t.couleur), t.trait, t.epaisseur,
                                         t.mode),
                              plusieurs ? QStringLiteral("%1 (%2)").arg(t.nom, t.passage)
                                        : t.nom);
                if (t.t.empty()) continue;
                debut = std::min(debut, t.t.front());
                fin = std::max(fin, t.t.back());
            }
            f.axes.push_back(a);
        }
    }
    bornesTemps(f, debut, fin);
    traces_->definirTraces(f, etat_.curseurs,
                           identifiantCase(etat_.ligneActive, etat_.colonneActive));
}

// Une valeur interpolée porte un astérisque, comme dans Simulink.
void FenetreInspecteur::remplirValeurs() {
    const QVector<double>& t = traces_->curseurs();
    valeurs_->setVisible(!t.isEmpty());
    if (t.isEmpty()) return;
    QStringList titres{QStringLiteral("Signal"), QStringLiteral("Passage")};
    for (double instant : t) titres << QStringLiteral("t = %1").arg(nombre(instant));
    if (t.size() > 1) titres << QStringLiteral("Écart (%1)").arg(nombre(t[1] - t[0]));
    valeurs_->setColumnCount((int)titres.size());
    valeurs_->setHorizontalHeaderLabels(titres);
    valeurs_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    valeurs_->setRowCount((int)etat_.traces.size());
    for (int k = 0; k < etat_.traces.size(); ++k) {
        const TraceInspecteur& c = etat_.traces[k];
        auto* nom = caseFixe(c.nom);
        QPixmap pastille(10, 10);
        pastille.fill(couleurDe(c.couleur));
        nom->setIcon(QIcon(pastille));
        valeurs_->setItem(k, 0, nom);
        valeurs_->setItem(k, 1, caseFixe(c.passage));
        double v[2] = {NAN, NAN};
        for (int j = 0; j < t.size() && j < 2; ++j) {
            bool exacte = true;
            v[j] = valeurEn(c, t[j], exacte);
            valeurs_->setItem(k, 2 + j,
                              caseFixe(std::isnan(v[j]) ? QString()
                                       : exacte         ? nombre(v[j])
                                                        : nombre(v[j]) + QLatin1Char('*')));
        }
        if (t.size() > 1)
            valeurs_->setItem(k, 4,
                              caseFixe(std::isnan(v[1] - v[0]) ? QString()
                                                               : nombre(v[1] - v[0])));
    }
}

void FenetreInspecteur::remplirComparaison() {
    // Les passages qu'on peut comparer. On garde le choix fait ; à défaut,
    // ceux de la comparaison en cours, ou les deux derniers.
    const int n = (int)etat_.passages.size();
    auto remplir = [&](QComboBox* liste, int compares, int defaut) {
        const int avant = liste->currentData().toInt();
        liste->clear();
        for (const PassageInspecteur& p : etat_.passages)
            liste->addItem(p.archive ? QStringLiteral("%1 (archive)").arg(nomPassage(p))
                                     : nomPassage(p),
                           p.id);
        int rang = liste->findData(avant);
        if (rang < 0 && etat_.comparaison) rang = liste->findData(compares);
        liste->setCurrentIndex(rang >= 0 ? rang : defaut);
    };
    remplir(reference_, etat_.id1, std::max(0, n - 2));
    remplir(compare_, etat_.id2, n - 1);

    resultats_->setRowCount((int)etat_.resultats.size());
    QMap<QString, int> comptes;
    for (int k = 0; k < etat_.resultats.size(); ++k) {
        const ResultatInspecteur& r = etat_.resultats[k];
        const Issue issue = issueDe(r.statut);
        ++comptes[r.statut];
        resultats_->setItem(k, 0, caseFixe(r.nom));
        auto* statut = caseFixe(QString::fromUtf8(issue.texte));
        statut->setForeground(QColor(issue.couleur));
        statut->setData(Qt::UserRole, r.statut);
        resultats_->setItem(k, 1, statut);
        resultats_->setItem(k, 2, caseFixe(std::isnan(r.ecart) ? QString() : nombre(r.ecart)));
        for (int j = 0; j < 3; ++j) {
            auto* tolerance = new QTableWidgetItem(nombre(r.tolerances[j]));
            tolerance->setToolTip(QStringLiteral("Double-clic : une tolérance propre à ce "
                                                 "signal de la référence"));
            resultats_->setItem(k, 3 + j, tolerance);
        }
    }
    if (etat_.choisi > 0 && etat_.choisi <= resultats_->rowCount()) {
        if (resultats_->currentRow() != etat_.choisi - 1)
            resultats_->setCurrentCell(etat_.choisi - 1, 0);
        resultats_->selectRow(etat_.choisi - 1);
    }

    if (!etat_.comparaison) {
        resume_->setText(n < 2 ? QStringLiteral("Il faut deux passages pour comparer.")
                               : QStringLiteral("Choisissez deux passages, puis Comparer."));
    } else {
        QStringList mots;
        for (const Issue& i : kIssues)
            if (const int c = comptes.value(QString::fromLatin1(i.statut)))
                mots << QStringLiteral("%1 %2").arg(c).arg(QString::fromUtf8(i.texte));
        resume_->setText(QStringLiteral("%1 et %2 : %3")
                             .arg(etat_.nom1, etat_.nom2,
                                  mots.isEmpty() ? QStringLiteral("aucun signal")
                                                 : mots.join(QStringLiteral(", "))));
    }

    Figure f;
    f.lignes = 2;
    auto haut = axe(identifiantCase(1, 1), 2, 1, 1);
    auto bas = axe(identifiantCase(2, 1), 2, 1, 2);
    bas->titre = "Écart";
    if (!etat_.t.empty()) {
        const QString plein = QStringLiteral("-"), droit = QStringLiteral("linear");
        haut->titre = etat_.resultats[etat_.choisi - 1].nom.toStdString();
        ajouterCourbe(*haut, courbe(etat_.t, etat_.y1, QColor("#0072bd"), plein, 1.5, droit),
                      QStringLiteral("référence"));
        ajouterCourbe(*haut, courbe(etat_.t, etat_.y2, QColor("#d95319"), plein, 1.5, droit),
                      QStringLiteral("comparé"));
        // La bande de tolérance : le bord haut, puis le bas à rebours. Un
        // point sans bande (NaN) n'y entre pas.
        Serie bande;
        bande.genre = GenreTrace::Polygone;
        std::vector<double> x, y;
        for (std::size_t k = 0; k < etat_.t.size(); ++k)
            if (std::isfinite(etat_.haut[k])) x.push_back(etat_.t[k]), y.push_back(etat_.haut[k]);
        for (std::size_t k = etat_.t.size(); k-- > 0;)
            if (std::isfinite(etat_.bas[k])) x.push_back(etat_.t[k]), y.push_back(etat_.bas[k]);
        bande.x = x;
        bande.y = y;
        bande.couleur = "#77ac30";
        bande.couleurBord = "#77ac30";
        bande.opacite = 0.3;
        bande.epaisseur = 1;
        ajouterCourbe(*bas, bande, QStringLiteral("tolérance"));
        ajouterCourbe(*bas, courbe(etat_.t, etat_.ecart, QColor("#7e2f8e"), plein, 1.5, droit),
                      QStringLiteral("comparé − référence"));
    }
    f.axes = {haut, bas};
    if (!etat_.t.empty()) bornesTemps(f, etat_.t.front(), etat_.t.back());
    ecarts_->definirTraces(f, etat_.curseursComparer, 0);
}

// --- les gestes -----------------------------------------------------------------

void FenetreInspecteur::surElementChange(QTreeWidgetItem* element, int colonne) {
    if (remplissage_ || colonne != 0) return;
    const int id = element->data(0, Qt::UserRole).toInt();
    const SignalInspecteur* s = signalDe(id);
    const PassageInspecteur* p = s ? nullptr : passageDe(id);
    if (!s && !p) return;
    if (s && !s->groupe && (element->checkState(0) == Qt::Checked) != s->coche) {
        envoyer(QStringLiteral("cocher"),
                {nombreValeur(id), Valeur::booleen(element->checkState(0) == Qt::Checked)});
        return;
    }
    const QString nom = element->text(0).trimmed();
    if (nom != (s ? s->nom : nomPassage(*p)))
        envoyer(QStringLiteral("nommer"), {nombreValeur(id), texteValeur(nom)});
}

void FenetreInspecteur::menuArbre(const QPoint& point) {
    QTreeWidgetItem* element = arbre_->itemAt(point);
    if (!element) return;
    const int id = element->data(0, Qt::UserRole).toInt();
    if (id == kArchive) return;
    arbre_->setCurrentItem(element);
    QMenu menu(this);
    if (const SignalInspecteur* trouve = signalDe(id); trouve && !trouve->groupe) {
        const SignalInspecteur s = *trouve;
        auto style = [this, s](const QColor& c, const QString& trait, double epaisseur) {
            envoyer(QStringLiteral("style"),
                    {nombreValeur(s.id), Valeur::ligne({c.redF(), c.greenF(), c.blueF()}),
                     texteValeur(trait), nombreValeur(epaisseur)});
        };
        const QColor couleur = couleurDe(s.couleur);
        menu.addAction(QStringLiteral("Couleur…"), this, [this, s, style, couleur] {
            const QColor c = QColorDialog::getColor(couleur, this);
            if (c.isValid()) style(c, s.trait, s.epaisseur);
        });
        QMenu* traits = menu.addMenu(QStringLiteral("Trait"));
        const QString choix[][2] = {{QStringLiteral("Continu"), QStringLiteral("-")},
                                    {QStringLiteral("Tirets"), QStringLiteral("--")},
                                    {QStringLiteral("Pointillés"), QStringLiteral(":")},
                                    {QStringLiteral("Mixte"), QStringLiteral("-.")}};
        for (const auto& c : choix) {
            const QString trait = c[1];
            QAction* a = traits->addAction(c[0], this, [s, style, couleur, trait] {
                style(couleur, trait, s.epaisseur);
            });
            a->setCheckable(true);
            a->setChecked(trait == s.trait);
        }
        QMenu* epaisseurs = menu.addMenu(QStringLiteral("Épaisseur"));
        for (double e : {1.0, 2.0, 3.0, 5.0, 8.0}) {   // des entiers de 1 à 20
            QAction* a = epaisseurs->addAction(
                nombre(e), this, [s, style, couleur, e] { style(couleur, s.trait, e); });
            a->setCheckable(true);
            a->setChecked(e == s.epaisseur);
        }
        menu.addSeparator();
    }
    if (passageDe(id))
        menu.addAction(QStringLiteral("Exporter…"), this, [this, id] { exporter(id); });
    menu.addAction(QStringLiteral("Renommer"), this,
                   [this] { arbre_->editItem(arbre_->currentItem(), 0); });
    menu.addAction(QStringLiteral("Supprimer"), this, &FenetreInspecteur::supprimerChoisi);
    menu.exec(arbre_->viewport()->mapToGlobal(point));
}

void FenetreInspecteur::supprimerChoisi() {
    if (choisi() > 0) envoyer(QStringLiteral("supprimer"), {nombreValeur(choisi())});
    else montrerErreur(QStringLiteral("choisissez d'abord un passage ou un signal"));
}

void FenetreInspecteur::importer() {
    const QString fichier = QFileDialog::getOpenFileName(
        this, QStringLiteral("Importer un fichier"), QString(),
        QStringLiteral("Fichiers MAT (*.mat)"));
    if (!fichier.isEmpty()) envoyer(QStringLiteral("importer"), {texteValeur(fichier)});
}

void FenetreInspecteur::exporter(int passage) {
    // Une boîte à soi, et non getSaveFileName : l'extension s'ajoute avant que
    // la boîte ne cherche si le fichier existe, et ne demande à l'écraser.
    QFileDialog boite(this, QStringLiteral("Exporter le passage"), QString(),
                      QStringLiteral("Fichiers MAT (*.mat)"));
    boite.setObjectName(QStringLiteral("boiteExporter"));
    boite.setAcceptMode(QFileDialog::AcceptSave);
    boite.setDefaultSuffix(QStringLiteral("mat"));
    if (boite.exec() != QDialog::Accepted) return;
    const QString fichier = boite.selectedFiles().value(0);
    if (!fichier.isEmpty())
        envoyer(QStringLiteral("exporter"), {nombreValeur(passage), texteValeur(fichier)});
}

void FenetreInspecteur::comparer() {
    if (reference_->currentIndex() < 0 || compare_->currentIndex() < 0) {
        montrerErreur(QStringLiteral("il faut deux passages pour comparer"));
        return;
    }
    std::vector<double> tolerances;
    for (QLineEdit* champ : tolerances_) {
        bool lu = false;
        QString texte = champ->text();
        const double v = texte.replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&lu);
        if (!lu || !(v >= 0)) {
            montrerErreur(QStringLiteral("une tolérance est un nombre positif ou nul"));
            champ->setFocus();
            champ->selectAll();
            return;
        }
        tolerances.push_back(v);
    }
    envoyer(QStringLiteral("comparer"),
            {nombreValeur(reference_->currentData().toInt()),
             nombreValeur(compare_->currentData().toInt()), Valeur::ligne(tolerances)});
}

void FenetreInspecteur::surToleranceChangee(int ligne, int colonne) {
    if (remplissage_ || colonne < 3 || ligne >= etat_.resultats.size()) return;
    const char* noms[] = {"AbsTol", "RelTol", "TimeTol"};
    bool lu = false;
    QString texte = resultats_->item(ligne, colonne)->text();
    const double v = texte.replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&lu);
    if (!lu || !(v >= 0)) {
        definirEtat(etat_);
        montrerErreur(QStringLiteral("une tolérance est un nombre positif ou nul"));
        return;
    }
    envoyer(QStringLiteral("tolerance"), {nombreValeur(etat_.resultats[ligne].id1),
                                          Valeur::texte(noms[colonne - 3]), nombreValeur(v)});
}
