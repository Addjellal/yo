// EditeurVariables.cpp — voir EditeurVariables.h.
#include "EditeurVariables.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QRegularExpression>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>

#include "Theme.h"

using Genre = VueVariable::Genre;

namespace {

// La marge vide autour du tableau : on y écrit pour l'agrandir.
const int LIGNES_VIDES = 10, COLONNES_VIDES = 5;
const int LIGNES_MIN = 25, COLONNES_MIN = 12;

QString entre(QString t, QChar guillemet) {
    t.replace(guillemet, QString(2, guillemet));
    return guillemet + t + guillemet;
}

// « 2:4 », « 5 » ou « [2 5] » : des indices, comme on les écrirait.
QString indices(const QVector<int>& rangs) {
    if (rangs.size() == 1) return QString::number(rangs[0] + 1);
    if (rangs.last() - rangs.first() + 1 == rangs.size())
        return QStringLiteral("%1:%2").arg(rangs.first() + 1).arg(rangs.last() + 1);
    QStringList t;
    for (int r : rangs) t << QString::number(r + 1);
    return QStringLiteral("[%1]").arg(t.join(QLatin1Char(' ')));
}

}  // namespace

// --- le modèle --------------------------------------------------------------

void ModeleVariable::poser(const VueVariable& vue) {
    // Ni remise à zéro ni insertion : la sélection et une saisie commencée
    // sur la case suivante restent en place.
    emit layoutAboutToBeChanged();
    vue_ = vue;
    const QModelIndexList gardes = persistentIndexList();
    for (const QModelIndex& i : gardes)
        if (i.row() >= rowCount() || i.column() >= columnCount())
            changePersistentIndex(i, QModelIndex());
    emit layoutChanged();
}

bool ModeleVariable::matrice() const {
    return vue_.existe && vue_.dims.size() <= 2 &&
           (vue_.genre == Genre::Nombres || vue_.genre == Genre::Textes ||
            vue_.genre == Genre::Cellules);
}

bool ModeleVariable::extensible() const {
    return vue_.existe && (vue_.genre == Genre::Nombres || vue_.genre == Genre::Textes ||
                           vue_.genre == Genre::Cellules);
}

int ModeleVariable::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    if (extensible()) return std::max(vue_.lignes + LIGNES_VIDES, LIGNES_MIN);
    if (vue_.genre == Genre::Elements && vue_.existe) return vue_.lignes + LIGNES_VIDES;
    return vue_.lignes;
}

int ModeleVariable::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    if (extensible()) return std::max(vue_.colonnes + COLONNES_VIDES, COLONNES_MIN);
    return vue_.colonnes;
}

bool ModeleVariable::dansLeTableau(int ligne, int colonne) const {
    return ligne >= 0 && colonne >= 0 && ligne < vue_.lignes && colonne < vue_.colonnes;
}

SaisieVariable ModeleVariable::saisie(int ligne, int colonne) const {
    const bool dedans = dansLeTableau(ligne, colonne);
    const qsizetype k = ligne + (qsizetype)vue_.lignes * colonne;
    if (dedans && vue_.genre != Genre::Nombres && vue_.sources.value(k).isNull())
        // Une cellule qui porte un grand tableau s'ouvre ; elle ne se
        // retape pas.
        return SaisieVariable::Aucune;
    switch (vue_.genre) {
        case Genre::Nombres: return SaisieVariable::Nombre;
        case Genre::Textes:
        case Genre::Caracteres: return SaisieVariable::Texte;
        case Genre::Cellules: return SaisieVariable::Expression;
        case Genre::Grille:
            return vue_.saisie;
        case Genre::Champs:
        case Genre::Elements:
        case Genre::Table:
            return colonne < vue_.modeles.size() ? vue_.modeles[colonne].saisie
                                                 : SaisieVariable::Aucune;
        case Genre::Autre: break;
    }
    return SaisieVariable::Aucune;
}

QString ModeleVariable::cible(int ligne, int colonne) const {
    const QString& e = vue_.expression;
    switch (vue_.genre) {
        case Genre::Champs: return vue_.entetesLignes.value(ligne);
        case Genre::Elements:
        case Genre::Table:
            if (colonne >= vue_.modeles.size()) return QString();
            return QString(vue_.modeles[colonne].motif)
                .replace(QStringLiteral("%1"), QString::number(ligne + 1));
        case Genre::Caracteres:
            return vue_.lignes <= 1 ? e : QStringLiteral("%1(%2,:)").arg(e).arg(ligne + 1);
        default: break;
    }
    QString t = QStringLiteral("%1,%2").arg(ligne + 1).arg(colonne + 1);
    for (int p : vue_.page) t += QLatin1Char(',') + QString::number(p);
    return vue_.genre == Genre::Cellules ? e + QLatin1Char('{') + t + QLatin1Char('}')
                                         : e + QLatin1Char('(') + t + QLatin1Char(')');
}

QString ModeleVariable::valeurTapee(int ligne, int colonne, const QString& texte) const {
    QString t = texte;
    t.replace(QLatin1Char('\n'), QLatin1Char(' '));
    switch (saisie(ligne, colonne)) {
        case SaisieVariable::Texte:
            if (vue_.genre == Genre::Caracteres) return entre(t, QLatin1Char('\''));
            if (t == QLatin1String("<missing>")) return QStringLiteral("missing");
            if (t == QLatin1String("<undefined>") && vue_.genre != Genre::Textes)
                return QStringLiteral("''");
            return entre(t, QLatin1Char('"'));
        case SaisieVariable::Nombre:
            t = t.trimmed();
            return t.isEmpty() ? QStringLiteral("0") : t;
        case SaisieVariable::Date:
        case SaisieVariable::Duree: {
            t = t.trimmed();
            const bool date = saisie(ligne, colonne) == SaisieVariable::Date;
            if (t.isEmpty()) return date ? QStringLiteral("NaT") : QStringLiteral("seconds(NaN)");
            // « 02-Jan-2020 » et « 01:30:00 », tels qu'ils se lisent ; un
            // nombre seul et une expression restent ce qu'ils sont.
            bool nombre = false;
            t.toDouble(&nombre);
            if (nombre || !t[0].isDigit() || t.contains(QLatin1Char('('))) return t;
            const QString format = vue_.genre == Genre::Table ? vue_.modeles[colonne].format
                                                              : vue_.format;
            if (date) {
                // Tapée comme elle se lit : 03/01/2020 est le 3 janvier où
                // le format est dd/MM/yyyy. Un texte d'une autre forme se
                // lit comme DATETIME le ferait.
                static const QRegularExpression mots(QStringLiteral("[A-Za-z0-9]+"));
                const QString cite = entre(t, QLatin1Char('"'));
                const auto forme = [](QString s) { return s.replace(mots, QStringLiteral("x")); };
                return format.isEmpty() || forme(t) != forme(format)
                           ? cite
                           : QStringLiteral("datetime(") + cite +
                                 QStringLiteral(", 'InputFormat', ") +
                                 entre(format, QLatin1Char('\'')) + QLatin1Char(')');
            }
            const QStringList champs = t.split(QLatin1Char(':'));
            if (champs.size() < 2) return t;
            // Deux champs sont des minutes et des secondes, sauf où la
            // colonne montre des heures et des minutes.
            if (champs.size() == 2 && format == QLatin1String("hh:mm"))
                return QStringLiteral("duration(") + champs.join(QLatin1Char(',')) +
                       QStringLiteral(",0)");
            return QStringLiteral("duration(") + entre(t, QLatin1Char('\'')) + QLatin1Char(')');
        }
        default:
            t = t.trimmed();
            return t.isEmpty() ? QStringLiteral("[]") : t;
    }
}

QString ModeleVariable::commande(int ligne, int colonne, const QString& texte) const {
    const QString valeur = valeurTapee(ligne, colonne, texte);
    if (vue_.genre != Genre::Caracteres || vue_.lignes <= 1)
        return QStringLiteral("%1 = %2;").arg(cible(ligne, colonne), valeur);
    // Les lignes d'un tableau de caractères ont toutes la même longueur :
    // la plus courte se complète par des blancs, la plus longue élargit
    // le tableau. Sa largeur se lit quand la commande s'exécute : celle qui
    // la précède, dans un collage, a pu la changer.
    const qsizetype longueur = QString(texte).replace(QLatin1Char('\n'), QLatin1Char(' '))
                                   .toUtf8().size();
    const QString rang = QString::number(ligne + 1);
    QString c;
    if (longueur > vue_.dims.value(1))
        c = vue_.expression + QStringLiteral("(:,end+1:%1) = ' '; ").arg(longueur);
    c += cible(ligne, colonne) + QStringLiteral(" = ' ';");
    if (longueur > 0)
        c += QLatin1Char(' ') + vue_.expression + QLatin1Char('(') + rang +
             QStringLiteral(",1:%1) = ").arg(longueur) + valeur + QLatin1Char(';');
    return c;
}

QString ModeleVariable::remplissage() const {
    if (vue_.genre == Genre::Textes) return QStringLiteral("\"\"");
    if (vue_.genre == Genre::Cellules) return QStringLiteral("{[]}");
    return QStringLiteral("0");
}

QVariant ModeleVariable::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return QVariant();
    const int i = index.row(), j = index.column();
    const bool nombres = vue_.genre == Genre::Nombres;
    if (role == Qt::TextAlignmentRole)
        return QVariant::fromValue(Qt::Alignment(
            (nombres || saisie(i, j) == SaisieVariable::Nombre ? Qt::AlignRight : Qt::AlignLeft) |
            Qt::AlignVCenter));
    if (!dansLeTableau(i, j)) return QVariant();
    const qsizetype k = i + (qsizetype)vue_.lignes * j;
    if (nombres) {
        if (k >= vue_.re.size()) return QVariant();
        const double im = vue_.im.isEmpty() ? 0 : vue_.im[k];
        if (role == Qt::DisplayRole) return nombreCourt(vue_.re[k], im);
        if (role == Qt::EditRole || role == Qt::ToolTipRole) return nombreExact(vue_.re[k], im);
        return QVariant();
    }
    if (role == Qt::DisplayRole) return vue_.textes.value(k);
    if (role == Qt::EditRole) {
        const QString source = vue_.sources.value(k);
        return source.isNull() ? vue_.textes.value(k) : source;
    }
    if (role == Qt::ForegroundRole && vue_.genre == Genre::Champs && j != 1 && j != 0)
        return theme::texteEteint();
    return QVariant();
}

QVariant ModeleVariable::headerData(int section, Qt::Orientation sens, int role) const {
    if (role != Qt::DisplayRole) return QVariant();
    if (sens == Qt::Horizontal && !vue_.modeles.isEmpty())
        return vue_.modeles.value(section).entete;
    if (sens == Qt::Vertical && vue_.genre == Genre::Table && !vue_.entetesLignes.isEmpty())
        return vue_.entetesLignes.value(section);
    return section + 1;
}

Qt::ItemFlags ModeleVariable::flags(const QModelIndex& index) const {
    Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.isValid() && saisie(index.row(), index.column()) != SaisieVariable::Aucune)
        f |= Qt::ItemIsEditable;
    return f;
}

bool ModeleVariable::setData(const QModelIndex& index, const QVariant& valeur, int role) {
    if (role != Qt::EditRole || !index.isValid()) return false;
    const int i = index.row(), j = index.column();
    if (saisie(i, j) == SaisieVariable::Aucune) return false;
    const QString texte = valeur.toString();
    // Rien n'a changé, ou la case vide est restée vide : pas de commande.
    if (dansLeTableau(i, j) ? texte == data(index, Qt::EditRole).toString() : texte.isEmpty())
        return false;
    emit commandeDemandee(commande(i, j, texte));
    return true;
}

// --- la table ---------------------------------------------------------------

void TableVariable::closeEditor(QWidget* editeur, QAbstractItemDelegate::EndEditHint indice) {
    QTableView::closeEditor(editeur, indice);
    if (indice != QAbstractItemDelegate::SubmitModelCache) return;
    const bool haut = QApplication::keyboardModifiers() & Qt::ShiftModifier;
    const QModelIndex i = currentIndex();
    const QModelIndex suivant = i.siblingAtRow(i.row() + (haut ? -1 : 1));
    if (suivant.isValid()) setCurrentIndex(suivant);
}

void TableVariable::keyPressEvent(QKeyEvent* evenement) {
    if (evenement->key() == Qt::Key_Delete || evenement->key() == Qt::Key_Backspace) {
        emit effacementDemande();
        return;
    }
    QTableView::keyPressEvent(evenement);
}

// --- un onglet --------------------------------------------------------------

OngletVariable::OngletVariable(const QString& expression, QWidget* parent) : QWidget(parent) {
    suivi_.expression = expression;
    modele_ = new ModeleVariable(this);
    table_ = new TableVariable;
    table_->setModel(modele_);
    table_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed |
                            QAbstractItemView::AnyKeyPressed);
    table_->setContextMenuPolicy(Qt::CustomContextMenu);
    table_->verticalHeader()->setDefaultSectionSize(22);
    table_->horizontalHeader()->setDefaultSectionSize(90);
    table_->setTabKeyNavigation(true);
    connect(modele_, &ModeleVariable::commandeDemandee, this, &OngletVariable::commandeDemandee);
    connect(table_, &TableVariable::effacementDemande, this, &OngletVariable::effacerContenu);
    connect(table_, &QWidget::customContextMenuRequested, this, &OngletVariable::menuContextuel);
    for (QHeaderView* entete : {table_->verticalHeader(), table_->horizontalHeader()}) {
        entete->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(entete, &QWidget::customContextMenuRequested, this, [this, entete](QPoint p) {
            // Le clic droit sur un en-tête choisit d'abord sa ligne.
            const bool lignes = entete->orientation() == Qt::Vertical;
            const int rang = entete->logicalIndexAt(p);
            if (rang < 0) return;
            const auto choisis = lignes ? lignesChoisies() : colonnesChoisies();
            if (!choisis.contains(rang)) {
                if (lignes) table_->selectRow(rang);
                else table_->selectColumn(rang);
            }
            QMenu menu(this);
            remplirMenu(menu);
            menu.exec(entete->mapToGlobal(p));
        });
    }
    // Une case qui ne se retape pas s'ouvre dans son onglet.
    connect(table_, &QAbstractItemView::doubleClicked, this, [this](const QModelIndex& i) {
        const VueVariable& v = modele_->vue();
        const qsizetype k = i.row() + (qsizetype)v.lignes * i.column();
        if (!modele_->dansLeTableau(i.row(), i.column()) || k >= v.ouvrables.size() ||
            !v.ouvrables[k])
            return;
        if (v.genre != Genre::Champs && modele_->saisie(i.row(), i.column()) !=
                                            SaisieVariable::Aucune)
            return;
        if (v.genre == Genre::Champs && i.column() == 1 && !v.sources.value(k).isNull()) return;
        emit ouvertureDemandee(modele_->cible(i.row(), i.column()));
    });

    titre_ = new QLabel;
    titre_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    pages_ = new QWidget;
    rangPages_ = new QHBoxLayout(pages_);
    rangPages_->setContentsMargins(0, 0, 0, 0);
    pages_->hide();
    auto* rang = new QHBoxLayout;
    rang->setContentsMargins(6, 3, 6, 3);
    rang->addWidget(titre_, 1);
    rang->addWidget(pages_);
    message_ = new QLabel;
    message_->setAlignment(Qt::AlignCenter);
    message_->setWordWrap(true);
    message_->setTextFormat(Qt::PlainText);
    pile_ = new QStackedWidget;
    pile_->addWidget(table_);
    pile_->addWidget(message_);
    auto* disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);
    disposition->addLayout(rang);
    disposition->addWidget(pile_, 1);
    titre_->setText(expression);
}

void OngletVariable::poser(const VueVariable& vue) {
    modele_->poser(vue);
    titre_->setText(vue.existe ? QStringLiteral("%1  —  %2 %3")
                                     .arg(vue.expression, vue.taille, vue.classe)
                               : vue.expression);
    const bool montrable = vue.existe && vue.genre != Genre::Autre;
    message_->setText(vue.message);
    pile_->setCurrentWidget(montrable ? static_cast<QWidget*>(table_) : message_);
    // Les textes veulent plus de place que les nombres : une seule fois,
    // pour ne pas défaire une largeur choisie à la souris.
    if (montrable && !property("largeursPosees").toBool()) {
        setProperty("largeursPosees", true);
        if (vue.genre == Genre::Caracteres) table_->setColumnWidth(0, 420);
        else if (vue.genre != Genre::Nombres)
            for (int j = 0; j < vue.colonnes && j < 200; ++j) table_->setColumnWidth(j, 130);
    }
    // Un choix par dimension au-delà de la deuxième : (:,:,1), puis des
    // champs numériques, comme dans MATLAB.
    const int n = montrable ? (int)vue.page.size() : 0;
    while (choixPages_.size() > n) delete choixPages_.takeLast();
    while (choixPages_.size() < n) {
        auto* choix = new QSpinBox;
        choix->setMinimum(1);
        choix->setKeyboardTracking(false);
        connect(choix, &QSpinBox::valueChanged, this, &OngletVariable::changerPage);
        rangPages_->addWidget(choix);
        choixPages_ << choix;
    }
    for (int d = 0; d < n; ++d) {
        const QSignalBlocker muet(choixPages_[d]);
        choixPages_[d]->setMaximum(std::max(1, vue.dims[d + 2]));
        choixPages_[d]->setPrefix(QStringLiteral("page (dim. %1) ").arg(d + 3));
        choixPages_[d]->setValue(vue.page[d]);
    }
    suivi_.page = n ? vue.page : suivi_.page;
    pages_->setVisible(n > 0);
}

void OngletVariable::changerPage() {
    suivi_.page.clear();
    for (QSpinBox* choix : choixPages_) suivi_.page << choix->value();
    emit pageChangee();
}

void OngletVariable::dire(const QString& message) {
    titre_->setText(QStringLiteral("%1  —  %2").arg(suivi_.expression, message));
}

QVector<int> OngletVariable::lignesChoisies() const {
    QVector<int> r;
    for (const QItemSelectionRange& s : table_->selectionModel()->selection())
        for (int k = s.top(); k <= s.bottom(); ++k)
            if (!r.contains(k)) r << k;
    std::sort(r.begin(), r.end());
    return r;
}

QVector<int> OngletVariable::colonnesChoisies() const {
    QVector<int> r;
    for (const QItemSelectionRange& s : table_->selectionModel()->selection())
        for (int k = s.left(); k <= s.right(); ++k)
            if (!r.contains(k)) r << k;
    std::sort(r.begin(), r.end());
    return r;
}

bool OngletVariable::peutInserer() const { return modele_->matrice(); }

bool OngletVariable::peutSupprimer() const {
    const Genre g = modele_->vue().genre;
    return modele_->vue().existe &&
           (modele_->matrice() || g == Genre::Table || g == Genre::Elements ||
            (g == Genre::Grille && modele_->vue().dims.size() <= 2));
}

void OngletVariable::insererLigne(bool dessous) {
    const QVector<int> choisies = lignesChoisies();
    if (!peutInserer() || choisies.isEmpty()) return;
    const VueVariable& v = modele_->vue();
    // Le rang, à partir de 1, de la ligne neuve.
    const int r = std::min(dessous ? choisies.last() + 2 : choisies.first() + 1, v.lignes + 1);
    const QString& e = v.expression;
    QString commande;
    if (r <= v.lignes)
        commande = QStringLiteral("%1(%2:end+1,:) = %1(%3:end,:); ").arg(e).arg(r + 1).arg(r);
    commande += QStringLiteral("%1(%2,:) = %3;").arg(e).arg(r).arg(modele_->remplissage());
    emit commandeDemandee(commande);
}

void OngletVariable::insererColonne(bool aDroite) {
    const QVector<int> choisies = colonnesChoisies();
    if (!peutInserer() || choisies.isEmpty()) return;
    const VueVariable& v = modele_->vue();
    const int r = std::min(aDroite ? choisies.last() + 2 : choisies.first() + 1, v.colonnes + 1);
    const QString& e = v.expression;
    QString commande;
    if (r <= v.colonnes)
        commande = QStringLiteral("%1(:,%2:end+1) = %1(:,%3:end); ").arg(e).arg(r + 1).arg(r);
    commande += QStringLiteral("%1(:,%2) = %3;").arg(e).arg(r).arg(modele_->remplissage());
    emit commandeDemandee(commande);
}

void OngletVariable::supprimerLignes() {
    if (!peutSupprimer()) return;
    const VueVariable& v = modele_->vue();
    QVector<int> choisies = lignesChoisies();
    while (!choisies.isEmpty() && choisies.last() >= v.lignes) choisies.removeLast();
    if (choisies.isEmpty()) return;
    emit commandeDemandee((v.genre == Genre::Elements ? QStringLiteral("%1(%2) = [];")
                                                      : QStringLiteral("%1(%2,:) = [];"))
                              .arg(v.expression, indices(choisies)));
}

void OngletVariable::supprimerColonnes() {
    const VueVariable& v = modele_->vue();
    if (!peutSupprimer() || v.genre == Genre::Elements) return;
    QVector<int> choisies = colonnesChoisies();
    while (!choisies.isEmpty() && choisies.last() >= v.colonnes) choisies.removeLast();
    if (choisies.isEmpty()) return;
    if (v.genre == Genre::Table) {
        // Une variable à plusieurs colonnes part d'un bloc : on la nomme.
        QStringList noms;
        for (int j : choisies) {
            QString motif = v.modeles[j].motif;
            const qsizetype fin = motif.lastIndexOf(QStringLiteral("%1"));
            if (fin > 0) motif = motif.left(fin - 1);
            if (!noms.contains(motif)) noms << motif;
        }
        for (QString& n : noms) n += QStringLiteral(" = [];");
        emit commandeDemandee(noms.join(QLatin1Char(' ')));
        return;
    }
    emit commandeDemandee(
        QStringLiteral("%1(:,%2) = [];").arg(v.expression, indices(choisies)));
}

void OngletVariable::transposer() {
    if (!modele_->matrice()) return;
    // « ' » conjugue ; « .' » échange seulement les lignes et les colonnes.
    emit commandeDemandee(QStringLiteral("%1 = %1.';").arg(modele_->vue().expression));
}

void OngletVariable::effacerContenu() {
    const VueVariable& v = modele_->vue();
    QStringList commandes;
    if (modele_->matrice()) {
        for (const QItemSelectionRange& s : table_->selectionModel()->selection()) {
            const int bas = std::min(s.bottom(), v.lignes - 1);
            const int droite = std::min(s.right(), v.colonnes - 1);
            if (s.top() > bas || s.left() > droite) continue;
            auto plage = [](int a, int b) {
                return a == b ? QString::number(a + 1)
                              : QStringLiteral("%1:%2").arg(a + 1).arg(b + 1);
            };
            commandes << QStringLiteral("%1(%2,%3) = %4;")
                             .arg(v.expression, plage(s.top(), bas), plage(s.left(), droite),
                                  modele_->remplissage());
        }
    } else {
        for (const QModelIndex& i : table_->selectionModel()->selectedIndexes()) {
            if (!modele_->dansLeTableau(i.row(), i.column()) ||
                modele_->saisie(i.row(), i.column()) == SaisieVariable::Aucune)
                continue;
            commandes << modele_->commande(i.row(), i.column(), QString());
        }
    }
    if (!commandes.isEmpty()) emit commandeDemandee(commandes.join(QLatin1Char(' ')));
}

// Des tabulations entre les colonnes, un saut entre les lignes : ce qu'un
// tableur donne et comprend.
// Une date y va telle qu'elle se lit ; l'expression qui la réécrit part à
// côté, pour qui recolle ici.
static const char* kCasesMatlab = "application/x-matlibre-cases";

void OngletVariable::copier() {
    const QVector<int> lignes = lignesChoisies(), colonnes = colonnesChoisies();
    QStringList rangs, sources;
    for (int i : lignes) {
        if (i >= modele_->vue().lignes) break;
        QStringList rang, source;
        for (int j : colonnes) {
            if (j >= modele_->vue().colonnes) continue;
            const SaisieVariable s = modele_->saisie(i, j);
            const bool lue = s == SaisieVariable::Date || s == SaisieVariable::Duree ||
                             s == SaisieVariable::DureeCalendaire;
            source << modele_->index(i, j).data(Qt::EditRole).toString();
            rang << (lue ? modele_->index(i, j).data(Qt::DisplayRole).toString() : source.last());
        }
        rangs << rang.join(QLatin1Char('\t'));
        sources << source.join(QLatin1Char('\t'));
    }
    if (rangs.isEmpty()) return;
    auto* contenu = new QMimeData;
    contenu->setText(rangs.join(QLatin1Char('\n')));
    if (sources != rangs)
        contenu->setData(QLatin1String(kCasesMatlab), sources.join(QLatin1Char('\n')).toUtf8());
    QApplication::clipboard()->setMimeData(contenu);
}

void OngletVariable::coller() {
    const QModelIndex coin = table_->currentIndex();
    const QMimeData* depot = QApplication::clipboard()->mimeData();
    QString texte = depot ? depot->text() : QString();
    // Les expressions vont dans une case qui en attend une ; un tableau de
    // textes prend ce qui se lit.
    if (depot && depot->hasFormat(QLatin1String(kCasesMatlab)) && coin.isValid() &&
        modele_->vue().genre != Genre::Textes && modele_->vue().genre != Genre::Caracteres)
        texte = QString::fromUtf8(depot->data(QLatin1String(kCasesMatlab)));
    texte.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    while (texte.endsWith(QLatin1Char('\n'))) texte.chop(1);
    if (!coin.isValid() || texte.isEmpty()) return;
    const QStringList rangs = texte.split(QLatin1Char('\n'));
    if (!modele_->matrice()) {
        // Hors d'une matrice, chaque case a son nom : une commande chacune.
        QStringList commandes;
        for (int i = 0; i < rangs.size(); ++i) {
            const QStringList rang = rangs[i].split(QLatin1Char('\t'));
            for (int j = 0; j < rang.size(); ++j) {
                const int l = coin.row() + i, c = coin.column() + j;
                if (l >= modele_->rowCount() || c >= modele_->columnCount() ||
                    modele_->saisie(l, c) == SaisieVariable::Aucune)
                    continue;
                commandes << modele_->commande(l, c, rang[j]);
            }
        }
        if (!commandes.isEmpty()) emit commandeDemandee(commandes.join(QLatin1Char(' ')));
        return;
    }
    const Genre genre = modele_->vue().genre;
    qsizetype largeur = 0;
    for (const QString& r : rangs) largeur = std::max(largeur, r.count(QLatin1Char('\t')) + 1);
    QStringList blocs;
    for (const QString& r : rangs) {
        QStringList rang = r.split(QLatin1Char('\t'));
        while (rang.size() < largeur) rang << QString();
        for (QString& t : rang) {
            if (genre == Genre::Textes) {
                t = entre(t, QLatin1Char('"'));
                continue;
            }
            t = t.trimmed();
            bool nombre = false;
            QString chiffre = t;
            chiffre.toDouble(&nombre);
            if (!nombre) {
                // Un tableur en français écrit 1,5.
                chiffre.replace(QLatin1Char(','), QLatin1Char('.'));
                chiffre.toDouble(&nombre);
            }
            // « nan » et « inf » se lisent en Qt ; MATLAB les écrit ainsi.
            if (nombre && !chiffre.contains(QRegularExpression(QStringLiteral("[0-9]"))))
                chiffre = nombreExact(chiffre.toDouble());
            if (genre == Genre::Nombres) {
                if (t.isEmpty()) chiffre = QStringLiteral("0");
                else if (!nombre) {
                    dire(QStringLiteral("« %1 » n'est pas un nombre : rien n'a été collé.")
                             .arg(t.left(40)));
                    return;
                }
                t = chiffre;
            } else if (t.isEmpty()) {
                t = QStringLiteral("[]");
            } else if (nombre) {
                t = chiffre;
            } else if (!(t.size() > 1 && (t.startsWith(QLatin1Char('\'')) ||
                                          t.startsWith(QLatin1Char('"'))) &&
                         t.endsWith(t[0]))) {
                t = entre(t, QLatin1Char('\''));
            }
        }
        blocs << rang.join(QLatin1Char(' '));
    }
    const QString contenu = blocs.join(QLatin1Char(';'));
    const bool cellules = genre == Genre::Cellules;
    emit commandeDemandee(
        QStringLiteral("%1(%2:%3,%4:%5) = ")
            .arg(modele_->vue().expression)
            .arg(coin.row() + 1)
            .arg(coin.row() + rangs.size())
            .arg(coin.column() + 1)
            .arg(coin.column() + largeur) +
        (cellules ? QLatin1Char('{') : QLatin1Char('[')) + contenu +
        (cellules ? QStringLiteral("};") : QStringLiteral("];")));
}

void OngletVariable::ajouterChamp(const QString& nomImpose) {
    const VueVariable& v = modele_->vue();
    if (v.genre != Genre::Champs && v.genre != Genre::Elements) return;
    QString nom = nomImpose;
    if (nom.isEmpty())
        nom = QInputDialog::getText(this, QStringLiteral("Nouveau champ"),
                                    QStringLiteral("Nom du champ :"))
                  .trimmed();
    if (nom.isEmpty()) return;
    if (!estNomValide(nom)) {
        dire(QStringLiteral("« %1 » n'est pas un nom de champ.").arg(nom));
        return;
    }
    emit commandeDemandee(
        QStringLiteral("%1.%2 = [];")
            .arg(v.genre == Genre::Champs ? v.expression : v.expression + QStringLiteral("(1)"),
                 nom));
}

void OngletVariable::remplirMenu(QMenu& menu) {
    const VueVariable& v = modele_->vue();
    const QModelIndex i = table_->currentIndex();
    const qsizetype k = i.isValid() ? i.row() + (qsizetype)v.lignes * i.column() : -1;
    if (i.isValid() && modele_->dansLeTableau(i.row(), i.column()) && k < v.ouvrables.size() &&
        v.ouvrables[k]) {
        menu.addAction(QStringLiteral("Ouvrir « %1 »").arg(modele_->cible(i.row(), i.column())),
                       this, [this, i] {
                           emit ouvertureDemandee(modele_->cible(i.row(), i.column()));
                       });
        menu.addSeparator();
    }
    menu.addAction(QStringLiteral("Copier"), this, &OngletVariable::copier);
    menu.addAction(QStringLiteral("Coller"), this, &OngletVariable::coller);
    menu.addAction(QStringLiteral("Effacer le contenu"), this, &OngletVariable::effacerContenu);
    if (peutInserer()) {
        menu.addSeparator();
        menu.addAction(QStringLiteral("Insérer une ligne au-dessus"), this,
                       [this] { insererLigne(false); });
        menu.addAction(QStringLiteral("Insérer une ligne en dessous"), this,
                       [this] { insererLigne(true); });
        menu.addAction(QStringLiteral("Insérer une colonne à gauche"), this,
                       [this] { insererColonne(false); });
        menu.addAction(QStringLiteral("Insérer une colonne à droite"), this,
                       [this] { insererColonne(true); });
    }
    if (peutSupprimer()) {
        menu.addSeparator();
        menu.addAction(QStringLiteral("Supprimer les lignes"), this,
                       &OngletVariable::supprimerLignes);
        if (v.genre != Genre::Elements)
            menu.addAction(QStringLiteral("Supprimer les colonnes"), this,
                           &OngletVariable::supprimerColonnes);
    }
    if (v.genre == Genre::Champs || v.genre == Genre::Elements)
        menu.addAction(QStringLiteral("Ajouter un champ…"), this, [this] { ajouterChamp(); });
    if (modele_->matrice()) {
        menu.addSeparator();
        menu.addAction(QStringLiteral("Transposer"), this, &OngletVariable::transposer);
        menu.addAction(QStringLiteral("Nouvelle variable depuis la sélection"), this, [this] {
            const VueVariable& vue = modele_->vue();
            QVector<int> l = lignesChoisies(), c = colonnesChoisies();
            while (!l.isEmpty() && l.last() >= vue.lignes) l.removeLast();
            while (!c.isEmpty() && c.last() >= vue.colonnes) c.removeLast();
            if (l.isEmpty() || c.isEmpty()) return;
            emit variableDemandee(
                QStringLiteral("%1(%2,%3)").arg(vue.expression, indices(l), indices(c)));
        });
    }
}

void OngletVariable::menuContextuel(const QPoint& position) {
    QMenu menu(this);
    remplirMenu(menu);
    menu.exec(table_->viewport()->mapToGlobal(position));
}

// --- l'éditeur --------------------------------------------------------------

EditeurVariables::EditeurVariables(QWidget* parent) : QWidget(parent) {
    auto* barre = new QToolBar;
    barre->setToolButtonStyle(Qt::ToolButtonTextOnly);
    barre->addAction(QStringLiteral("Nouvelle variable"), this,
                     &EditeurVariables::nouvelleVariable);
    aMonter_ = barre->addAction(QStringLiteral("Monter"), this, &EditeurVariables::monter);
    aMonter_->setToolTip(QStringLiteral("Ouvrir la variable qui contient celle-ci"));
    barre->addSeparator();
    auto menuDe = [barre](const QString& nom) {
        auto* bouton = new QToolButton;
        bouton->setText(nom);
        bouton->setPopupMode(QToolButton::InstantPopup);
        auto* menu = new QMenu(bouton);
        bouton->setMenu(menu);
        barre->addWidget(bouton);
        return menu;
    };
    auto geste = [this](QWidget* lieu, const QString& nom,
                        std::function<void(OngletVariable*)> f) {
        auto* action = new QAction(nom, this);
        connect(action, &QAction::triggered, this, [this, f] {
            if (OngletVariable* o = ongletCourant()) f(o);
        });
        lieu->addAction(action);
        return action;
    };
    QMenu* inserer = menuDe(QStringLiteral("Insérer"));
    aLigneDessus_ = geste(inserer, QStringLiteral("Une ligne au-dessus"),
                          [](OngletVariable* o) { o->insererLigne(false); });
    aLigneDessous_ = geste(inserer, QStringLiteral("Une ligne en dessous"),
                           [](OngletVariable* o) { o->insererLigne(true); });
    aColonneGauche_ = geste(inserer, QStringLiteral("Une colonne à gauche"),
                            [](OngletVariable* o) { o->insererColonne(false); });
    aColonneDroite_ = geste(inserer, QStringLiteral("Une colonne à droite"),
                            [](OngletVariable* o) { o->insererColonne(true); });
    QMenu* supprimer = menuDe(QStringLiteral("Supprimer"));
    aSupprimerLignes_ = geste(supprimer, QStringLiteral("Les lignes choisies"),
                              [](OngletVariable* o) { o->supprimerLignes(); });
    aSupprimerColonnes_ = geste(supprimer, QStringLiteral("Les colonnes choisies"),
                                [](OngletVariable* o) { o->supprimerColonnes(); });
    aTransposer_ =
        geste(barre, QStringLiteral("Transposer"), [](OngletVariable* o) { o->transposer(); });

    onglets_ = new QTabWidget;
    onglets_->setObjectName(QStringLiteral("ongletsVariables"));
    onglets_->setTabsClosable(true);
    onglets_->setDocumentMode(true);
    onglets_->setMovable(true);
    connect(onglets_, &QTabWidget::tabCloseRequested, this, [this](int rang) {
        QWidget* o = onglets_->widget(rang);
        onglets_->removeTab(rang);
        o->deleteLater();
        emit suivisChanges();
        if (onglets_->count() == 0) emit vide();
    });
    connect(onglets_, &QTabWidget::currentChanged, this, &EditeurVariables::majActions);
    auto* disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);
    disposition->addWidget(barre);
    disposition->addWidget(onglets_, 1);
    majActions();
}

OngletVariable* EditeurVariables::ongletCourant() const {
    return qobject_cast<OngletVariable*>(onglets_->currentWidget());
}

int EditeurVariables::nombreOnglets() const { return onglets_->count(); }

OngletVariable* EditeurVariables::onglet(const QString& expression) const {
    for (int k = 0; k < onglets_->count(); ++k) {
        auto* o = qobject_cast<OngletVariable*>(onglets_->widget(k));
        if (o && o->expression() == expression) return o;
    }
    return nullptr;
}

void EditeurVariables::ouvrir(const QString& expression) {
    if (expression.isEmpty()) return;
    if (OngletVariable* o = onglet(expression)) {
        onglets_->setCurrentWidget(o);
        return;
    }
    auto* o = new OngletVariable(expression);
    connect(o, &OngletVariable::commandeDemandee, this, &EditeurVariables::commandeDemandee);
    connect(o, &OngletVariable::ouvertureDemandee, this, &EditeurVariables::ouvrir);
    connect(o, &OngletVariable::variableDemandee, this, &EditeurVariables::creerVariable);
    connect(o, &OngletVariable::pageChangee, this, &EditeurVariables::suivisChanges);
    onglets_->addTab(o, expression);
    onglets_->setCurrentWidget(o);
    emit suivisChanges();
}

QVector<SuiviVariable> EditeurVariables::suivis() const {
    QVector<SuiviVariable> s;
    for (int k = 0; k < onglets_->count(); ++k)
        if (auto* o = qobject_cast<OngletVariable*>(onglets_->widget(k))) s << o->suivi();
    return s;
}

void EditeurVariables::poser(const QVector<VueVariable>& vues) {
    for (const VueVariable& vue : vues)
        if (OngletVariable* o = onglet(vue.expression)) o->poser(vue);
    majActions();
}

QString EditeurVariables::nomNeuf() const {
    const QString base = QStringLiteral("unnamed");
    QString nom = base;
    for (int k = 1; noms_.contains(nom); ++k) nom = base + QString::number(k);
    return nom;
}

void EditeurVariables::creerVariable(const QString& valeur) {
    const QString nom = nomNeuf();
    noms_ << nom;
    emit commandeDemandee(QStringLiteral("%1 = %2;").arg(nom, valeur));
    ouvrir(nom);
}

void EditeurVariables::nouvelleVariable() { creerVariable(QStringLiteral("0")); }

// Retire le dernier accès : « .champ », « .('un champ') », « (3) », « {2} ».
QString EditeurVariables::parent(const QString& expression) {
    // Où commence le dernier accès : hors des parenthèses et des chaînes.
    int profondeur = 0;
    QChar chaine;
    int dernier = -1;
    for (int k = 0; k < expression.size(); ++k) {
        const QChar c = expression[k];
        if (!chaine.isNull()) {
            if (c == chaine) chaine = QChar();
            continue;
        }
        if (profondeur > 0 && (c == QLatin1Char('\'') || c == QLatin1Char('"'))) {
            chaine = c;
        } else if (c == QLatin1Char('(') || c == QLatin1Char('{')) {
            const bool nomDynamique = k > 0 && expression[k - 1] == QLatin1Char('.');
            if (profondeur == 0 && !nomDynamique) dernier = k;
            ++profondeur;
        } else if (c == QLatin1Char(')') || c == QLatin1Char('}')) {
            --profondeur;
        } else if (c == QLatin1Char('.') && profondeur == 0) {
            dernier = k;
        }
    }
    return dernier <= 0 ? QString() : expression.left(dernier);
}

void EditeurVariables::monter() {
    if (OngletVariable* o = ongletCourant()) ouvrir(parent(o->expression()));
}

void EditeurVariables::majActions() {
    OngletVariable* o = ongletCourant();
    const bool inserer = o && o->peutInserer(), supprimer = o && o->peutSupprimer();
    for (QAction* a : {aLigneDessus_, aLigneDessous_, aColonneGauche_, aColonneDroite_,
                       aTransposer_})
        a->setEnabled(inserer);
    aSupprimerLignes_->setEnabled(supprimer);
    aSupprimerColonnes_->setEnabled(supprimer &&
                                    o->modele()->vue().genre != Genre::Elements);
    aMonter_->setEnabled(o && !parent(o->expression()).isEmpty());
}
