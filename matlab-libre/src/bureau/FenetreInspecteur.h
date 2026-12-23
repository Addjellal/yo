// FenetreInspecteur.h — l'inspecteur de données (Simulation Data Inspector).
//
// Deux volets, comme dans Simulink. « Inspecter » liste les passages et
// leurs signaux, trace ceux qu'on coche dans la case active de la grille et
// montre un ou deux curseurs avec leurs valeurs. « Comparer » confronte deux
// passages sous des tolérances, et trace le résultat choisi.
//
// La fenêtre ne garde aucune donnée : elle montre l'état que relève le fil
// de calcul (EtatInspecteur) et lui envoie chaque geste. « Simulink.sdi »
// dans la console et la souris agissent ainsi sur la même chose.
#pragma once

#include <QMainWindow>
#include <QMap>
#include <QSet>
#include <vector>

#include "Moteur.h"
#include "VueFigure.h"

class QActionGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;
class QTabWidget;
class QTreeWidget;
class QTreeWidgetItem;

// Les tracés d'un volet : une figure, et les curseurs par-dessus. Un curseur
// se tire à la souris ; ailleurs, les gestes sont ceux d'une figure.
class VueTraces : public VueFigure {
    Q_OBJECT
public:
    explicit VueTraces(QWidget* parent = nullptr);

    // ACTIF : l'identifiant de l'axe à encadrer, zéro pour aucun.
    void definirTraces(const matlibre::Figure& figure, const QVector<double>& curseurs,
                       int actif);
    const QVector<double>& curseurs() const { return curseurs_; }
    // Oublie les zooms : chaque axe revient à ses données.
    void ajuster();

signals:
    void curseursBougent();
    void curseursPlaces(const QVector<double>& instants);
    void axeChoisi(int identifiant);

protected:
    void paintEvent(QPaintEvent* evenement) override;
    void mousePressEvent(QMouseEvent* evenement) override;
    void mouseMoveEvent(QMouseEvent* evenement) override;
    void mouseReleaseEvent(QMouseEvent* evenement) override;

private:
    void surVueReglee(const ReglageVue& reglage);
    void poser();

    matlibre::Figure figure_;
    QVector<double> curseurs_;
    int actif_ = 0;
    int tire_ = -1;   // le curseur que la souris tient
    // Ce que les zooms ont réglé : l'axe du temps, commun à toutes les
    // cases, et les ordonnées de chacune.
    ReglageVue temps_;
    QMap<int, ReglageVue> ordonnees_;
};

class FenetreInspecteur : public QMainWindow {
    Q_OBJECT
public:
    explicit FenetreInspecteur(QWidget* parent = nullptr);

    void choisirVolet(int volet);   // 1 : Inspecter, 2 : Comparer

public slots:
    void definirEtat(const EtatInspecteur& etat);
    void montrerErreur(const QString& message);

signals:
    void suiviDemande(bool suivre);
    // Un geste, avec ses arguments (voir matlibre_sdi_geste).
    void geste(const QString& action, const std::vector<matlibre::Valeur>& args);

protected:
    void showEvent(QShowEvent* evenement) override;
    void hideEvent(QHideEvent* evenement) override;

private:
    QWidget* construireInspecter();
    QWidget* construireComparer();
    void construireBarre();
    void envoyer(const QString& action, std::vector<matlibre::Valeur> args = {});

    void remplirArbre();
    void remplirTraces();
    void remplirValeurs();
    void remplirComparaison();
    void menuArbre(const QPoint& point);
    void surElementChange(QTreeWidgetItem* element, int colonne);
    void surToleranceChangee(int ligne, int colonne);
    void comparer();
    void importer();
    void exporter(int passage);
    void supprimerChoisi();
    const SignalInspecteur* signalDe(int id) const;
    const PassageInspecteur* passageDe(int id) const;
    int choisi() const;   // l'identifiant de la ligne courante, ou zéro
    bool voletComparer() const;

    EtatInspecteur etat_;
    QTabWidget* volets_ = nullptr;
    QTreeWidget* arbre_ = nullptr;
    VueTraces* traces_ = nullptr;
    QTableWidget* valeurs_ = nullptr;
    QComboBox* reference_ = nullptr;
    QComboBox* compare_ = nullptr;
    QLineEdit* tolerances_[3] = {nullptr, nullptr, nullptr};
    QLabel* resume_ = nullptr;
    QTableWidget* resultats_ = nullptr;
    VueTraces* ecarts_ = nullptr;
    QActionGroup* nombreCurseurs_ = nullptr;
    QCheckBox* archiver_ = nullptr;
    // Les lignes repliées par l'utilisateur, par identifiant : l'arbre est
    // rebâti à chaque état.
    QSet<int> repliees_;
    bool remplissage_ = false;
};
