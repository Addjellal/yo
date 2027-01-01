// TableauApp.cpp — le widget d'« uitable ».
#include "TableauApp.h"

#include <algorithm>
#include <cmath>

#include <QComboBox>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QTimer>

#include "PinceauStyle.h"
#include "WidgetsApp.h"

using namespace matlibre;

namespace {

const int MARGE = 6, FLECHE = 18, TRI = 16;

// Dessine une case et ouvre son éditeur : un champ, ou un menu où l'on peut
// aussi taper (« or enters text to create a new item », page Table).
class PinceauCases : public QStyledItemDelegate {
public:
    explicit PinceauCases(TableauApp* t) : QStyledItemDelegate(t), t_(t) {}

    void paint(QPainter* p, const QStyleOptionViewItem& option,
               const QModelIndex& ou) const override {
        const Controle& c = t_->modele();
        const char sorte = t_->sorte(ou.row(), ou.column());
        const auto& fonds = c.app.fondsLignes;
        QColor fond = ou.row() % 2 && c.app.rayures ? QColor(240, 240, 240) : QColor(Qt::white);
        if (!fonds.empty())
            fond = couleurApp(fonds[c.app.rayures ? (std::size_t)ou.row() % fonds.size() : 0],
                              Qt::white);
        fond = couleurApp(t_->styleCase(ou.row(), ou.column()).fond, fond);
        const bool grise = !(option.state & QStyle::State_Enabled);
        p->save();
        p->fillRect(option.rect, fond);
        if (option.state & QStyle::State_Selected) {
            QColor voile = option.palette.color(QPalette::Highlight);
            voile.setAlpha(90);
            p->fillRect(option.rect, voile);
        }
        if (sorte == 'o' || sorte == 'x') {
            QStyleOptionButton boite;
            boite.rect = t_->caseACocher(option.rect);
            boite.state = sorte == 'x' ? QStyle::State_On : QStyle::State_Off;
            if (!grise) boite.state |= QStyle::State_Enabled;
            t_->style()->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &boite, p, t_);
        } else {
            const QRect zone = zoneTexte(option.rect, ou);
            if (menu(ou)) {
                QStyleOption fleche;
                fleche.rect = t_->fleche(option.rect).adjusted(4, 0, -4, 0);
                fleche.palette = option.palette;
                fleche.state = grise ? QStyle::State_None : QStyle::State_Enabled;
                t_->style()->drawPrimitive(QStyle::PE_IndicatorArrowDown, &fleche, p, t_);
            }
            dessinerTexte(p, zone, texteDe(option, ou));
        }
        if (option.state & QStyle::State_HasFocus) {
            p->setPen(option.palette.color(QPalette::Highlight));
            p->drawRect(option.rect.adjusted(0, 0, -1, -1));
        }
        p->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& ou) const override {
        const QSize s = tailleTexte(texteDe(option, ou));
        return {s.width() + 2 * MARGE + (menu(ou) ? FLECHE : 0), s.height() + 6};
    }

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem&,
                          const QModelIndex& ou) const override {
        if (!t_->modifiable(ou.row(), ou.column())) return nullptr;
        if (!menu(ou)) {
            auto* l = new QLineEdit(parent);
            l->setFrame(false);
            if (t_->sorte(ou.row(), ou.column()) == 'n') l->setAlignment(Qt::AlignRight);
            return l;
        }
        auto* m = new QComboBox(parent);
        m->setEditable(true);
        m->setInsertPolicy(QComboBox::NoInsert);
        m->setCompleter(nullptr);
        for (const auto& e : t_->modele().app.colonnesTableur[(std::size_t)ou.column()].choix)
            m->addItem(QString::fromStdString(e));
        // Choisir une ligne du menu valide aussitôt.
        connect(m, &QComboBox::activated, this, [this, m] {
            auto* moi = const_cast<PinceauCases*>(this);
            emit moi->commitData(m);
            emit moi->closeEditor(m, QAbstractItemDelegate::NoHint);
        });
        QTimer::singleShot(0, m, [m] { m->showPopup(); });
        return m;
    }

    void setEditorData(QWidget* editeur, const QModelIndex& ou) const override {
        const QString texte = ou.data(Qt::DisplayRole).toString();
        if (auto* m = qobject_cast<QComboBox*>(editeur)) m->setEditText(texte);
        else if (auto* l = qobject_cast<QLineEdit*>(editeur)) l->setText(texte);
    }

    // Le tableau ne change pas de lui-même : le modèle reçoit le texte, puis
    // rend ce qu'il en a fait. Sans changement rien ne part, et un nombre
    // montré arrondi garde ses décimales.
    void setModelData(QWidget* editeur, QAbstractItemModel*, const QModelIndex& ou) const override {
        const auto* m = qobject_cast<QComboBox*>(editeur);
        const auto* l = qobject_cast<QLineEdit*>(editeur);
        const QString texte = m ? m->currentText() : l ? l->text() : QString();
        if (texte != ou.data(Qt::DisplayRole).toString())
            emit t_->tape(t_->ligneDonnee(ou.row()) + 1, ou.column() + 1, texte);
    }

    QRect zoneTexte(const QRect& zone, const QModelIndex& ou) const {
        QRect z = zone.adjusted(MARGE, 0, -MARGE, 0);
        if (menu(ou)) z.setRight(zone.right() - FLECHE);
        return z;
    }

    // Un style passe devant les couleurs du tableau et le côté que donne le
    // format de la colonne (page Style, HorizontalAlignment).
    TexteStyle texteDe(const QStyleOptionViewItem& option, const QModelIndex& ou) const {
        TexteStyle t;
        t.style = t_->styleCase(ou.row(), ou.column());
        t.texte = ou.data(Qt::DisplayRole).toString();
        t.police = policeStyle(option.font, t.style);
        const bool grise = !(option.state & QStyle::State_Enabled);
        t.couleur = option.palette.color(grise ? QPalette::Disabled : QPalette::Active,
                                         QPalette::Text);
        if (!grise) t.couleur = couleurApp(t.style.texte, t.couleur);
        const std::string& cote = t.style.alignement;
        t.cote = cote == "center" ? Qt::AlignHCenter
                 : cote == "right" ||
                         (cote.empty() && t_->sorte(ou.row(), ou.column()) == 'n')
                     ? Qt::AlignRight : Qt::AlignLeft;
        t.widget = t_;
        return t;
    }

private:
    bool menu(const QModelIndex& ou) const {
        const auto& colonnes = t_->modele().app.colonnesTableur;
        return (std::size_t)ou.column() < colonnes.size() &&
               colonnes[(std::size_t)ou.column()].format == "popup" &&
               t_->modifiable(ou.row(), ou.column());
    }
    TableauApp* t_;
};

}  // namespace

EntetesApp::EntetesApp(TableauApp* t) : QHeaderView(Qt::Horizontal, t), t_(t) {
    setSectionsClickable(true);
    setMouseTracking(true);
}

QRect EntetesApp::fleches(int colonne) const {
    if (colonne < 0 || !t_->triable(colonne)) return {};
    const int l = sectionSize(colonne), x = sectionViewportPosition(colonne);
    // Le bord reste à la souris qui change la largeur.
    return l < TRI + 8 ? QRect() : QRect(x + l - TRI - 4, 0, TRI, viewport()->height());
}

QSize EntetesApp::sectionSizeFromContents(int colonne) const {
    QSize s = QHeaderView::sectionSizeFromContents(colonne);
    if (t_->triable(colonne)) s.rwidth() += 2 * TRI;   // le nom reste au milieu
    return s;
}

void EntetesApp::paintSection(QPainter* p, const QRect& zone, int colonne) const {
    p->save();
    QHeaderView::paintSection(p, zone, colonne);
    p->restore();
    const auto& app = t_->modele().app;
    const bool triee = app.colonneTriee == colonne + 1;
    const QRect z = fleches(colonne);
    if (z.isEmpty() || (!triee && survolee_ != colonne)) return;
    const QColor encre = palette().color(QPalette::ButtonText);
    QColor pale = encre;
    pale.setAlpha(90);
    auto triangle = [&](bool haut) {
        const double x = z.center().x() + 0.5, y = z.center().y() + (haut ? -2 : 3),
                     sens = haut ? -5 : 5;
        const bool active = triee && app.triDescendant != haut;
        if (triee && !active && survolee_ != colonne) return;
        p->setBrush(active ? encre : pale);
        p->drawPolygon(QPolygonF({{x - 4, y}, {x + 4, y}, {x, y + sens}}));
    };
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(Qt::NoPen);
    triangle(true);
    triangle(false);
    p->restore();
}

bool EntetesApp::viewportEvent(QEvent* e) {
    int sous = survolee_;
    if (e->type() == QEvent::MouseMove)
        sous = logicalIndexAt(static_cast<QMouseEvent*>(e)->position().toPoint());
    else if (e->type() == QEvent::Leave) sous = -1;
    if (sous != survolee_) {
        survolee_ = sous;
        viewport()->update();
    }
    return QHeaderView::viewportEvent(e);
}

void EntetesApp::mousePressEvent(QMouseEvent* e) {
    const QPoint ou = e->position().toPoint();
    const int j = logicalIndexAt(ou);
    pressee_ = e->button() == Qt::LeftButton && fleches(j).contains(ou) ? j : -1;
    if (pressee_ < 0) QHeaderView::mousePressEvent(e);
}

// Deux clics vite sur les flèches trient deux fois.
void EntetesApp::mouseDoubleClickEvent(QMouseEvent* e) {
    const QPoint ou = e->position().toPoint();
    if (fleches(logicalIndexAt(ou)).contains(ou)) mousePressEvent(e);
    else QHeaderView::mouseDoubleClickEvent(e);
}

void EntetesApp::mouseReleaseEvent(QMouseEvent* e) {
    const int j = pressee_;
    pressee_ = -1;
    if (j < 0) QHeaderView::mouseReleaseEvent(e);
    else if (fleches(j).contains(e->position().toPoint())) emit t_->triee(j + 1);
}

TableauApp::TableauApp(QWidget* parent)
    : QTableWidget(parent), entetes_(new EntetesApp(this)) {
    setHorizontalHeader(entetes_);
    setItemDelegate(new PinceauCases(this));
    setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed |
                    QAbstractItemView::AnyKeyPressed);
    setWordWrap(false);
    setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    connect(this, &QTableWidget::itemSelectionChanged, this, [this] {
        // Un glissé dit la sélection une fois, quand la souris se lève.
        if (enfonce_) change_ = true;
        else direSelection();
    });
    for (QHeaderView* h : {horizontalHeader(), verticalHeader()}) {
        h->viewport()->installEventFilter(this);
        h->setHighlightSections(false);
    }
    // « the resized column width persists even if you later update the
    // ColumnWidth property » (page Table).
    connect(horizontalHeader(), &QHeaderView::sectionResized, this,
            [this](int j, int, int largeur) {
                if (!place_ && enfonce_) tirees_[j] = largeur;
            });
    connect(horizontalHeader(), &QHeaderView::sectionMoved, this, [this](int, int de, int vers) {
        if (place_) return;
        // Tirer une colonne n'est pas la choisir.
        change_ = false;
        {
            const QSignalBlocker muet(this);
            selectionModel()->setCurrentIndex(avant_, QItemSelectionModel::NoUpdate);
            poserSelection();
        }
        emit deplacee(de + 1, vers + 1);
    });
}

bool TableauApp::triable(int j) const {
    const auto& colonnes = c_.app.colonnesTableur;
    return j >= 0 && j < (int)colonnes.size() && colonnes[(std::size_t)j].triable;
}

int TableauApp::ligneDonnee(int i) const {
    const auto& ordre = c_.app.ordreLignes;
    return i >= 0 && i < (int)ordre.size() ? ordre[(std::size_t)i] - 1 : i;
}

char TableauApp::sorte(int i, int j) const {
    const std::size_t k = (std::size_t)j * (std::size_t)c_.app.lignesTableau +
                          (std::size_t)ligneDonnee(i);
    return i >= 0 && j >= 0 && i < c_.app.lignesTableau && k < c_.app.sortesCases.size()
               ? c_.app.sortesCases[k] : 'f';
}

bool TableauApp::modifiable(int i, int j) const {
    return j >= 0 && j < (int)c_.app.colonnesTableur.size() && sorte(i, j) != 'f' &&
           c_.app.colonnesTableur[(std::size_t)j].modifiable;
}

QRect TableauApp::caseACocher(const QRect& zone) const {
    const int l = style()->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, this),
              h = style()->pixelMetric(QStyle::PM_IndicatorHeight, nullptr, this);
    return {zone.center().x() - l / 2, zone.center().y() - h / 2, l, h};
}

QRect TableauApp::fleche(const QRect& zone) {
    return {zone.right() - FLECHE + 1, zone.top(), FLECHE, zone.height()};
}

// Un style suit la case de Data où il est posé.
StyleApp TableauApp::styleCase(int i, int j) const {
    const std::size_t k = (std::size_t)j * (std::size_t)c_.app.lignesTableau +
                          (std::size_t)ligneDonnee(i);
    return i >= 0 && j >= 0 && k < styles_.size() ? styles_[k] : StyleApp{};
}

void TableauApp::fondreStyles() {
    const int m = c_.app.lignesTableau, n = c_.app.colonnesTableau;
    styles_.clear();
    if (c_.app.styles.empty()) return;
    styles_.resize((std::size_t)m * (std::size_t)n);
    for (const StylePose& p : c_.app.styles) {
        auto poser = [&](int i, int j) {
            if (i >= 0 && j >= 0 && i < m && j < n)
                poserDessus(styles_[(std::size_t)j * (std::size_t)m + (std::size_t)i], p.style);
        };
        if (p.cible == "cell") {
            for (std::size_t k = 0; k + 1 < p.indices.size(); k += 2)
                poser(p.indices[k] - 1, p.indices[k + 1] - 1);
        } else if (p.cible == "row") {
            for (int i : p.indices)
                for (int j = 0; j < n; ++j) poser(i - 1, j);
        } else if (p.cible == "column") {
            for (int j : p.indices)
                for (int i = 0; i < m; ++i) poser(i, j - 1);
        } else {
            for (int j = 0; j < n; ++j)
                for (int i = 0; i < m; ++i) poser(i, j);
        }
    }
}

void TableauApp::montrer(const Controle& c) {
    const QSignalBlocker muet(this);
    const bool memes = c.chaine == c_.chaine && c.app.lignesTableau == c_.app.lignesTableau &&
                       c.app.colonnesTableau == c_.app.colonnesTableau &&
                       c.app.ordreLignes == c_.app.ordreLignes &&
                       c.app.styles.empty() && styles_.empty();
    const int courante = currentRow() < 0 ? -1 : ligneDonnee(currentRow());
    const bool autreOrdre = c.app.ordreLignes != c_.app.ordreLignes;
    c_ = c;
    fondreStyles();
    const int m = c.app.lignesTableau, n = c.app.colonnesTableau;
    if (rowCount() != m) setRowCount(m);
    if (columnCount() != n) setColumnCount(n);
    auto nom = [](const std::vector<std::string>& noms, int k, bool deuxLignes) {
        QString t = k < (int)noms.size() ? QString::fromStdString(noms[(std::size_t)k])
                    : noms.empty()       ? QString::number(k + 1) : QString();
        // « Specify a multiline column name by including a vertical slash ».
        return deuxLignes ? t.replace(QLatin1Char('|'), QLatin1Char('\n')) : t;
    };
    rangerColonnes();
    // Un nom suit sa ligne ou sa colonne ; un numéro dit la place à l'écran.
    QStringList colonnes, lignes;
    for (int j = 0; j < n; ++j)
        colonnes << nom(c.app.nomsColonnes,
                        c.app.nomsColonnes.empty() ? entetes_->visualIndex(j) : j, true);
    for (int i = 0; i < m; ++i)
        lignes << nom(c.app.nomsLignes, c.app.nomsLignes.empty() ? i : ligneDonnee(i), false);
    setHorizontalHeaderLabels(colonnes);
    setVerticalHeaderLabels(lignes);
    horizontalHeader()->setVisible(!c.app.sansNomsColonnes);
    verticalHeader()->setVisible(!c.app.sansNomsLignes);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < m; ++i) {
            const std::size_t k = (std::size_t)j * (std::size_t)m +
                                  (std::size_t)ligneDonnee(i);
            const QString texte = k < c.chaine.size() ? QString::fromStdString(c.chaine[k])
                                                      : QString();
            QTableWidgetItem* e = item(i, j);
            if (!e) setItem(i, j, e = new QTableWidgetItem);
            if (e->text() != texte) e->setText(texte);
            const char s = sorte(i, j);
            Qt::ItemFlags etat = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
            if (modifiable(i, j) && s != 'o' && s != 'x') etat |= Qt::ItemIsEditable;
            if (e->flags() != etat) e->setFlags(etat);
        }
    setSelectionMode(c.app.multiple ? QAbstractItemView::ExtendedSelection
                                    : QAbstractItemView::SingleSelection);
    setSelectionBehavior(c.app.typeSelection == "row"      ? QAbstractItemView::SelectRows
                         : c.app.typeSelection == "column" ? QAbstractItemView::SelectColumns
                                                           : QAbstractItemView::SelectItems);
    // La case courante suit sa ligne.
    for (int i = 0; autreOrdre && !enfonce_ && i < m; ++i)
        if (ligneDonnee(i) == courante) {
            selectionModel()->setCurrentIndex(model()->index(i, currentColumn()),
                                              QItemSelectionModel::NoUpdate);
            break;
        }
    if (!enfonce_) poserSelection();
    if (!memes) resizeRowsToContents();
    placerColonnes();
    viewport()->update();
}

// L'ordre du modèle : un glissé que le programme a refusé se défait ici.
void TableauApp::rangerColonnes() {
    const QScopedValueRollback<bool> place(place_, true);
    entetes_->setSectionsMovable(c_.app.deplacable);
    const auto& ordre = c_.app.ordreColonnes;
    for (int k = 0; k < columnCount(); ++k) {
        const int j = k < (int)ordre.size() ? ordre[(std::size_t)k] - 1 : k;
        if (entetes_->visualIndex(j) != k) entetes_->moveSection(entetes_->visualIndex(j), k);
    }
}

void TableauApp::poserSelection() {
    const int m = rowCount(), n = columnCount();
    std::vector<int> vues((std::size_t)m);
    for (int i = 0; i < m; ++i)
        if (ligneDonnee(i) < m) vues[(std::size_t)ligneDonnee(i)] = i;
    auto vue = [&](double i) {
        return i >= 1 && i <= m ? vues[(std::size_t)i - 1] : (int)i - 1;
    };
    QItemSelection s;
    const auto& v = c_.valeur;
    auto ajouter = [&](int i1, int j1, int i2, int j2) {
        if (i1 >= 0 && j1 >= 0 && i1 <= i2 && j1 <= j2 && i2 < m && j2 < n)
            s.select(model()->index(i1, j1), model()->index(i2, j2));
    };
    if (c_.app.typeSelection == "cell")
        for (std::size_t k = 0; k + 1 < v.size(); k += 2)
            ajouter(vue(v[k]), (int)v[k + 1] - 1, vue(v[k]), (int)v[k + 1] - 1);
    else if (c_.app.typeSelection == "row")
        for (double i : v) ajouter(vue(i), 0, vue(i), n - 1);
    else
        for (double j : v) ajouter(0, (int)j - 1, m - 1, (int)j - 1);
    selectionModel()->select(s, QItemSelectionModel::ClearAndSelect);
}

void TableauApp::direSelection() {
    std::vector<double> s;
    const QItemSelectionModel* choix = selectionModel();
    if (c_.app.typeSelection == "row")
        for (const QModelIndex& i : choix->selectedRows()) s.push_back(ligneDonnee(i.row()) + 1);
    else if (c_.app.typeSelection == "column")
        for (const QModelIndex& j : choix->selectedColumns()) s.push_back(j.column() + 1);
    else
        for (const QModelIndex& e : choix->selectedIndexes())
            s.insert(s.end(), {ligneDonnee(e.row()) + 1.0, e.column() + 1.0});
    emit choisies(s);
}

// Les largeurs de ColumnWidth. « 'fit' [...] allows narrower columns than
// 'auto' does » : 'auto' a donc un minimum.
void TableauApp::placerColonnes() {
    const QScopedValueRollback<bool> place(place_, true);
    const int n = columnCount();
    double reste = viewport()->width(), parts = 0;
    std::vector<int> largeurs((std::size_t)n, 0);
    for (int j = 0; j < n; ++j) {
        const ColonneTableau& col = c_.app.colonnesTableur[(std::size_t)j];
        const auto tiree = tirees_.find(j);
        int& l = largeurs[(std::size_t)j];
        if (tiree != tirees_.end()) l = tiree->second;
        else if (col.largeur == 'p') l = (int)std::lround(col.taille);
        else if (col.largeur == 'x') {
            parts += col.taille;
            l = -1;
        } else {
            l = std::max(sizeHintForColumn(j), horizontalHeader()->sectionSizeHint(j));
            if (col.largeur == 'a') l = std::max(l, 60);
        }
        if (l > 0) reste -= l;
    }
    for (int j = 0; j < n; ++j) {
        int l = largeurs[(std::size_t)j];
        if (l < 0)
            l = std::max(20, (int)(std::max(0.0, reste) *
                                   c_.app.colonnesTableur[(std::size_t)j].taille / parts));
        if (columnWidth(j) != l) setColumnWidth(j, l);
    }
}

void TableauApp::resizeEvent(QResizeEvent* e) {
    QTableWidget::resizeEvent(e);
    if (std::any_of(c_.app.colonnesTableur.begin(), c_.app.colonnesTableur.end(),
                    [](const ColonneTableau& c) { return c.largeur == 'x'; }))
        placerColonnes();
}

void TableauApp::mousePressEvent(QMouseEvent* e) {
    enfonce_ = e->button() == Qt::LeftButton;
    pressee_ = enfonce_ ? indexAt(e->position().toPoint()) : QModelIndex();
    // Un clic droit ouvre un menu, il ne choisit pas.
    if (e->button() != Qt::RightButton) QTableWidget::mousePressEvent(e);
}

void TableauApp::mouseReleaseEvent(QMouseEvent* e) {
    QTableWidget::mouseReleaseEvent(e);
    if (e->button() != Qt::LeftButton) return;
    enfonce_ = false;
    if (change_) direSelection();
    change_ = false;
    // Un glissé choisit des cases ; il n'actionne pas celle où il finit.
    const QModelIndex ou = indexAt(e->position().toPoint()), debut = pressee_;
    pressee_ = QModelIndex();
    if (!ou.isValid() || ou != debut || ou != currentIndex()) return;
    if (styleCase(ou.row(), ou.column()).interprete == "html") {
        const auto* pinceau = static_cast<const PinceauCases*>(itemDelegate());
        QStyleOptionViewItem o;
        initViewItemOption(&o);
        const QString adresse = lienSous(pinceau->zoneTexte(visualRect(ou), ou),
                                         pinceau->texteDe(o, ou), e->position().toPoint());
        if (!adresse.isEmpty()) {
            emit lien(adresse);
            return;
        }
    }
    if (!modifiable(ou.row(), ou.column())) return;
    const char s = sorte(ou.row(), ou.column());
    const QRect zone = visualRect(ou);
    const QPoint p = e->position().toPoint();
    if (s == 'o' || s == 'x') {
        if (caseACocher(zone).adjusted(-2, -2, 2, 2).contains(p))
            emit coche(ligneDonnee(ou.row()) + 1, ou.column() + 1, s == 'o');
    } else if (c_.app.colonnesTableur[(std::size_t)ou.column()].format == "popup" &&
               fleche(zone).contains(p) && !enEdition()) {
        edit(ou);
    }
}

// Deux clics vite sur une case à cocher la cochent, puis la décochent.
void TableauApp::mouseDoubleClickEvent(QMouseEvent* e) {
    const QModelIndex ou = indexAt(e->position().toPoint());
    const char s = ou.isValid() ? sorte(ou.row(), ou.column()) : 'f';
    if (s == 'o' || s == 'x') mousePressEvent(e);
    else QTableWidget::mouseDoubleClickEvent(e);
}

void TableauApp::keyPressEvent(QKeyEvent* e) {
    const QModelIndex ou = currentIndex();
    if (e->key() == Qt::Key_Space && ou.isValid() && c_.app.multiple &&
        (e->modifiers() == Qt::ControlModifier || e->modifiers() == Qt::ShiftModifier)) {
        // « Ctrl+Space to select all the cells in that column [...]
        // Shift+Space to select all the cells in that row ».
        const bool colonne = e->modifiers() == Qt::ControlModifier;
        selectionModel()->select(ou, QItemSelectionModel::ClearAndSelect |
                                         (colonne ? QItemSelectionModel::Columns
                                                  : QItemSelectionModel::Rows));
        return;
    }
    const char s = ou.isValid() ? sorte(ou.row(), ou.column()) : 'f';
    if (e->key() == Qt::Key_Space && (s == 'o' || s == 'x') &&
        modifiable(ou.row(), ou.column())) {
        emit coche(ligneDonnee(ou.row()) + 1, ou.column() + 1, s == 'o');
        return;
    }
    QTableWidget::keyPressEvent(e);
}

// Les en-têtes choisissent une ligne ou une colonne : la souris s'y suit de
// la même façon que dans les cases.
bool TableauApp::eventFilter(QObject* objet, QEvent* e) {
    const bool entete = objet == horizontalHeader()->viewport() ||
                        objet == verticalHeader()->viewport();
    if (entete && e->type() == QEvent::MouseButtonPress) {
        enfonce_ = static_cast<QMouseEvent*>(e)->button() == Qt::LeftButton;
        avant_ = currentIndex();
    }
    if (entete && e->type() == QEvent::MouseButtonRelease && enfonce_)
        QTimer::singleShot(0, this, [this] {
            enfonce_ = false;
            if (change_) direSelection();
            change_ = false;
        });
    return QTableWidget::eventFilter(objet, e);
}

void TableauApp::closeEditor(QWidget* editeur, QAbstractItemDelegate::EndEditHint suite) {
    QTableWidget::closeEditor(editeur, suite);
    emit editionFinie();
}
