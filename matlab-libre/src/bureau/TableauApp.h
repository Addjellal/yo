// TableauApp.h — « uitable » au bureau : les cases qu'on corrige, qu'on
// coche ou qu'on choisit dans un menu, la sélection et les largeurs.
#pragma once

#include <map>
#include <vector>

#include <QTableWidget>

#include "matlibre/Graphique.h"

class TableauApp : public QTableWidget {
    Q_OBJECT
public:
    explicit TableauApp(QWidget* parent);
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
    void fondreStyles();
    void poserSelection();
    void direSelection();
    matlibre::Controle c_;
    std::vector<matlibre::StyleApp> styles_;   // un par case, ou aucun
    std::map<int, int> tirees_;   // les largeurs que l'utilisateur a prises
    bool place_ = false;          // les largeurs changent du fait du programme
    bool enfonce_ = false, change_ = false;
    QPersistentModelIndex pressee_;   // la case où le bouton s'est enfoncé
};
