// TableauApp.h — « uitable » au bureau : les cases qu'on corrige, qu'on
// coche ou qu'on choisit dans un menu, la sélection et les largeurs.
#pragma once

#include <map>
#include <vector>

#include <QHeaderView>
#include <QTableWidget>

#include "matlibre/Graphique.h"

class TableauApp;

// Les en-têtes de colonne. « A sortable column displays arrows in the header
// when you point to it » (page Table) : elles trient, le reste choisit la
// colonne ou la tire.
class EntetesApp : public QHeaderView {
public:
    explicit EntetesApp(TableauApp* t);
    // La place des flèches d'une colonne ; vide si elle ne se trie pas.
    QRect fleches(int colonne) const;

protected:
    void paintSection(QPainter* p, const QRect& zone, int colonne) const override;
    QSize sectionSizeFromContents(int colonne) const override;
    bool viewportEvent(QEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;

private:
    TableauApp* t_;
    int survolee_ = -1, pressee_ = -1;
};

// Ses lignes sont celles de l'écran ; ses colonnes celles de Data, que
// l'en-tête range. Ce qu'il dit au modèle compte dans Data.
class TableauApp : public QTableWidget {
    Q_OBJECT
public:
    explicit TableauApp(QWidget* parent);
    EntetesApp* entetes() const { return entetes_; }
    bool triable(int j) const;
    // Le rang dans Data, depuis 0, de la ligne I de l'écran.
    int ligneDonnee(int i) const;
    // Met le tableau d'accord avec le modèle.
    void montrer(const matlibre::Controle& c);
    bool enEdition() const { return state() == QAbstractItemView::EditingState; }
    const matlibre::Controle& modele() const { return c_; }
    // 't', 'n', 'o', 'x' ou 'f' (DonneesApp::sortesCases).
    char sorte(int i, int j) const;
    bool modifiable(int i, int j) const;
    // La case à cocher, ou la flèche du menu, dans le rectangle d'une case.
    QRect caseACocher(const QRect& zone) const;
    static QRect fleche(const QRect& zone);
    // Le style d'une case, tous ceux qui la touchent fondus.
    matlibre::StyleApp styleCase(int i, int j) const;

signals:
    // Les rangs partent de 1.
    void tape(int ligne, int colonne, const QString& texte);
    void coche(int ligne, int colonne, bool etat);
    void lien(const QString& adresse);
    void choisies(const std::vector<double>& selection);
    void triee(int colonne);
    // D'une place de l'écran à une autre.
    void deplacee(int de, int vers);
    void editionFinie();

protected:
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void closeEditor(QWidget* editeur, QAbstractItemDelegate::EndEditHint suite) override;
    bool eventFilter(QObject* objet, QEvent* e) override;

private:
    void placerColonnes();
    void rangerColonnes();
    void fondreStyles();
    void poserSelection();
    void direSelection();
    matlibre::Controle c_;
    EntetesApp* entetes_;
    std::vector<matlibre::StyleApp> styles_;   // un par case, ou aucun
    std::map<int, int> tirees_;   // les largeurs que l'utilisateur a prises
    bool place_ = false;          // le programme change les largeurs ou l'ordre
    bool enfonce_ = false, change_ = false;
    QPersistentModelIndex pressee_;   // la case où le bouton s'est enfoncé
    QPersistentModelIndex avant_;     // la case courante avant un clic d'en-tête
};
