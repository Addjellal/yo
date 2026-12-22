// EditeurVariables.h — l'éditeur de variables, comme celui de MATLAB.
//
// Un onglet par variable ouverte, et un tableau dont les cases se changent.
// Chaque geste devient une ligne de MATLAB — « A(2,3) = 5; » — que la
// fenêtre exécute dans la console : on voit ce qui a été fait, et la suite
// de commandes se rejoue. Le contenu revient ensuite du fil de calcul.
#pragma once

#include <QAbstractTableModel>
#include <QTableView>
#include <QVector>
#include <QWidget>

#include "VueVariable.h"

class QAction;
class QHBoxLayout;
class QLabel;
class QMenu;
class QSpinBox;
class QStackedWidget;
class QTabWidget;

class ModeleVariable : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit ModeleVariable(QObject* parent = nullptr) : QAbstractTableModel(parent) {}

    void poser(const VueVariable& vue);
    const VueVariable& vue() const { return vue_; }

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation sens, int role) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& valeur, int role) override;

    // Vrai quand la case porte une valeur, faux dans la marge vide qui
    // entoure le tableau : y écrire l'agrandit.
    bool dansLeTableau(int ligne, int colonne) const;
    // La case, telle qu'un programme l'écrit ; vide quand elle n'a pas de
    // nom à elle. Lignes et colonnes partent de zéro.
    QString cible(int ligne, int colonne) const;
    SaisieVariable saisie(int ligne, int colonne) const;
    // Le texte tapé, devenu une expression de MATLAB.
    QString valeurTapee(int ligne, int colonne, const QString& texte) const;
    // La commande qui range TEXTE dans la case.
    QString commande(int ligne, int colonne, const QString& texte) const;
    // Ce que MATLAB met dans une case vide : 0, "", [].
    QString remplissage() const;
    // Une page d'un tableau à deux dimensions au plus se coupe et s'étend.
    bool matrice() const;

signals:
    void commandeDemandee(const QString& commande);

private:
    bool extensible() const;
    VueVariable vue_;
};

class TableVariable : public QTableView {
    Q_OBJECT
public:
    using QTableView::QTableView;

signals:
    void effacementDemande();

protected:
    // Entrée valide et descend d'une ligne, Maj+Entrée remonte.
    void closeEditor(QWidget* editeur, QAbstractItemDelegate::EndEditHint indice) override;
    void keyPressEvent(QKeyEvent* evenement) override;
};

class OngletVariable : public QWidget {
    Q_OBJECT
public:
    explicit OngletVariable(const QString& expression, QWidget* parent = nullptr);

    QString expression() const { return suivi_.expression; }
    const SuiviVariable& suivi() const { return suivi_; }
    ModeleVariable* modele() const { return modele_; }
    TableVariable* table() const { return table_; }
    void poser(const VueVariable& vue);

    // Les gestes des menus ; ils portent sur la sélection.
    void insererLigne(bool dessous);
    void insererColonne(bool aDroite);
    void supprimerLignes();
    void supprimerColonnes();
    void transposer();
    void effacerContenu();
    void copier();
    void coller();
    void ajouterChamp(const QString& nomImpose = QString());

    bool peutInserer() const;
    bool peutSupprimer() const;

signals:
    void commandeDemandee(const QString& commande);
    void ouvertureDemandee(const QString& expression);
    void variableDemandee(const QString& valeur);   // « New from Selection »
    void pageChangee();

private:
    void menuContextuel(const QPoint& position);
    void remplirMenu(QMenu& menu);
    void changerPage();
    QVector<int> lignesChoisies() const;
    QVector<int> colonnesChoisies() const;
    void dire(const QString& message);

    SuiviVariable suivi_;
    ModeleVariable* modele_;
    TableVariable* table_;
    QLabel* titre_;
    QLabel* message_;
    QWidget* pages_;
    QHBoxLayout* rangPages_;
    QVector<QSpinBox*> choixPages_;
    QStackedWidget* pile_;
};

class EditeurVariables : public QWidget {
    Q_OBJECT
public:
    explicit EditeurVariables(QWidget* parent = nullptr);

    // Ouvre la variable, ou ramène son onglet devant.
    void ouvrir(const QString& expression);
    OngletVariable* onglet(const QString& expression) const;
    OngletVariable* ongletCourant() const;
    int nombreOnglets() const;
    QVector<SuiviVariable> suivis() const;
    void poser(const QVector<VueVariable>& vues);
    void definirNoms(const QStringList& noms) { noms_ = noms; }
    // Le nom d'une variable neuve : unnamed, unnamed1, unnamed2…
    QString nomNeuf() const;
    // « A » pour « A{2}.champ(3) » : ce que Monter ouvre.
    static QString parent(const QString& expression);

public slots:
    void nouvelleVariable();
    void monter();

signals:
    void commandeDemandee(const QString& commande);
    void suivisChanges();
    void vide();   // le dernier onglet vient de se fermer

private:
    void creerVariable(const QString& valeur);
    void majActions();

    QTabWidget* onglets_;
    QStringList noms_;
    QAction *aMonter_, *aLigneDessus_, *aLigneDessous_, *aColonneGauche_, *aColonneDroite_,
        *aSupprimerLignes_, *aSupprimerColonnes_, *aTransposer_;
};
