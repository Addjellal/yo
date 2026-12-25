// EditeurMasque.h — l'éditeur de masque (Mask Editor de Simulink).
//
// Quatre volets : les paramètres et la boîte de dialogue, le code, l'icône,
// la documentation. On ajoute un paramètre en cliquant dans la palette ou en
// l'y prenant à la souris, on les range en les tirant, et le panneau de
// droite règle celui qu'on a choisi.
//
// Rien ne change dans le modèle avant « Enregistrer le masque » : la boîte
// rend alors le masque entier (FicheMasque), que l'éditeur Simulink essaie
// puis range en une seule commande, que Ctrl+Z défait.
#pragma once

#include <QDialog>
#include <QMap>
#include <QString>
#include <QVector>

#include "Moteur.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class QTreeWidget;
class QTreeWidgetItem;
class ToileSimulink;

class EditeurMasque : public QDialog {
    Q_OBJECT
public:
    explicit EditeurMasque(const QString& bloc, QWidget* parent = nullptr);

    const QString& bloc() const { return bloc_; }
    // Le bloc vient de changer de nom.
    void renommer(const QString& bloc);
    // Le masque du bloc a pu être lu : avant, rien ne s'édite.
    bool pret() const { return recue_; }
    // Le masque du bloc, tel que le modèle le porte ; sans effet tant que
    // l'éditeur tient des changements qui ne sont pas enregistrés.
    void definirFiche(const FicheMasque& fiche);
    // Celui que décrivent les champs.
    FicheMasque fiche() const;
    bool modifie() const;
    // FICHE, que ces champs décrivaient, vient de partir vers le modèle.
    void noterEnregistre(const FicheMasque& fiche);
    // Le bloc tel que le schéma le dessine : l'aperçu de l'icône.
    void definirBloc(const BlocSchema& bloc);
    // Une ligne sous les boutons ; en rouge si c'est une erreur.
    void dire(const QString& texte, bool erreur);
    // Ajoute un paramètre de ce type, au rang donné ou à la fin.
    void ajouterParametre(const QString& type, int rang = -1);

    // Échap, « Fermer » et la croix : on demande avant de perdre ce qui n'est
    // pas enregistré.
    void reject() override;
    // Vrai s'il n'y a rien à perdre, ou si l'utilisateur accepte de le perdre.
    bool peutFermer();
    void abandonner() { QDialog::reject(); }

signals:
    // Le masque composé est à essayer, et à enregistrer selon BUT.
    void essaiDemande(FicheMasque::But but);
    void suppressionDemandee();

private:
    QWidget* construireParametres();
    QWidget* construireCode();
    QWidget* construireIcone();
    QWidget* construireDocumentation();
    void montrerParametre();
    void ecrireChamp(const QString& champ, const QString& valeur);
    void majLigne(QTreeWidgetItem* ligne);
    void surLigneChangee(QTreeWidgetItem* ligne, int colonne);
    void retirerParametre();
    void rangerParametre(int ligne, int rang);
    void majChoix();
    void demanderEssai(FicheMasque::But but);
    void corrigerValeurs();
    bool eventFilter(QObject* objet, QEvent* evenement) override;

    QString bloc_;
    FicheMasque origine_;
    bool recue_ = false;   // une première fiche est arrivée
    QTabWidget* volets_ = nullptr;
    QVector<QPushButton*> ecriture_;   // les boutons qui touchent au modèle
    QListWidget* palette_ = nullptr;
    QTreeWidget* liste_ = nullptr;
    QWidget* proprietes_ = nullptr;
    // Le contrôle de chaque propriété d'un paramètre, et de chaque réglage
    // du masque, par son nom MATLAB.
    QMap<QString, QWidget*> champs_;
    QMap<QString, QWidget*> reglages_;
    QLabel* variables_ = nullptr;
    QLabel* message_ = nullptr;
    ToileSimulink* apercu_ = nullptr;
    bool remplissage_ = false;
};
