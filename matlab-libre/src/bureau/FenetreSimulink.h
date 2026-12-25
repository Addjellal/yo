// FenetreSimulink.h — l'éditeur Simulink, dans sa propre fenêtre.
//
// MATLAB n'ouvre pas Simulink dans un panneau du bureau : c'est une
// fenêtre entière, avec sa barre d'outils, la bibliothèque de blocs sur
// le côté et le schéma au milieu — le bureau MATLAB, lui, reste où il
// est. C'est ce qu'on reproduit, avec la différence qui compte : un
// modèle MatLibre est une valeur de l'espace de travail, non un fichier
// binaire. La fenêtre liste donc les modèles que l'espace de travail
// porte. Comme dans Simulink, « Nouveau modèle » ouvre un modèle vide
// sur la feuille (« untitled », posé dans l'espace de travail), et les
// blocs de la bibliothèque s'y déposent d'un glisser.
//
// L'espace de travail est le même des deux côtés : un gain réglé sur « K »
// vaut ce que vaut K, et un bloc « vers l'espace de travail » y dépose son
// signal. La fenêtre ne fait donc que piloter des commandes ; il n'y a pas
// deux états à tenir d'accord. Le schéma se redessine à chaque changement
// du modèle, y compris quand il vient de la console.
#pragma once

#include <QMainWindow>
#include <QPointF>
#include <QRectF>
#include <QList>
#include <QSet>
#include <QVector>
#include <QString>
#include <QStringList>

#include "Moteur.h"

class QAction;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QDockWidget;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
class EditeurMasque;
class ToileSimulink;

// Un bloc de la bibliothèque : sa famille, son type, ce qu'il fait, et
// les paramètres qu'ADD_BLOCK lui reconnaît. Le nom et la famille qu'on
// montre sont ceux de Simulink, lus dans le catalogue des blocs
// (MATLIBRE_SL_CATALOGUE) ; CHEMIN ne se donne que pour une variante
// d'un type que Simulink range sous son propre nom (« Resettable
// Delay », réglage d'un Delay).
struct BlocBibliotheque {
    const char* famille;
    const char* type;
    const char* resume;
    const char* parametres;   // « Nom, VALEUR » prêts pour ADD_BLOCK
    const char* chemin = nullptr;  // « simulink/Discrete/Resettable Delay »
};

// La bibliothèque entière, terminée par une entrée à famille nulle. Elle
// est publique pour que le test la parcoure sans ouvrir de fenêtre.
const BlocBibliotheque* bibliothequeSimulink();

class FenetreSimulink : public QMainWindow {
    Q_OBJECT
public:
    explicit FenetreSimulink(QWidget* parent = nullptr);

    // La liste des modèles que porte l'espace de travail. Le moteur la
    // publie après chaque commande ; la fenêtre garde la sélection quand
    // le nom choisi y est encore, et redemande son schéma.
    void definirModeles(const QStringList& noms);
    // Le schéma relevé par le moteur : la toile, et l'inventaire du modèle.
    void definirSchema(const SchemaSimulink& schema);
    // Les chemins de chaque type dans les bibliothèques de Simulink : la
    // bibliothèque se range alors comme celle de Simulink — « Simulink »,
    // « Sources », « Sine Wave » —, et un bloc posé prend ce nom.
    void definirCatalogue(const QMap<QString, QStringList>& chemins);
    // Le champ de recherche de la bibliothèque.
    QLineEdit* rechercheBibliotheque() const { return rechercheBibliotheque_; }
    // L'entrée de la bibliothèque d'un type, ou nullptr.
    QTreeWidgetItem* entreeBibliotheque(const QString& type) const;
    // Les blocs que propose l'insertion rapide pour TEXTE, du plus proche
    // au plus lointain : nom qui commence par le texte, nom qui le
    // contient, puis description ou type qui le contiennent.
    QList<QTreeWidgetItem*> blocsPour(const QString& texte) const;
    // Pose à PLACE le bloc ENTREE de la bibliothèque, comme un glisser.
    void poserBloc(QTreeWidgetItem* entree, const QPointF& place);

    // Publiés pour que la fenêtre se vérifie sans être montrée.
    QTreeWidget* bibliotheque() const { return bibliotheque_; }
    QListWidget* listeModeles() const { return modeles_; }
    QComboBox* choixSolveur() const { return solveur_; }
    QLineEdit* champDuree() const { return duree_; }
    QAction* actionConfiguration() const { return aConfiguration_; }
    QAction* actionSousMasque() const { return aSousMasque_; }
    QTreeWidget* explorateur() const { return explorateur_; }
    ToileSimulink* toile() const { return toile_; }
    QLabel* description() const { return description_; }
    // La simulation de l'éditeur : en lecture (« Simuler » tourne, morceau
    // après morceau), et l'instant simulé que montre la barre d'état.
    bool enLecture() const { return lecture_; }
    // Le débogueur s'est arrêté, ou a repris : les commandes attendent.
    void definirArretDebogueur(bool arrete);
    QLabel* tempsSimule() const { return tempsSimule_; }
    QAction* actionPause() const { return aPause_; }
    QAction* actionPas() const { return aPas_; }
    QAction* actionArreter() const { return aArreter_; }
    QString modeleChoisi() const;
    QString modeleAffiche() const { return affiche_; }
    // Le chemin ouvert dans le modèle : vide en surface, « boite » ou
    // « boite/interne » quand on est descendu dans un sous-système.
    QString cheminOuvert() const { return chemin_; }
    const SchemaSimulink& schemaAffiche() const { return dernier_; }
    // Le modèle et le chemin réunis, tels que le moteur les attend.
    QString ancreAffichee() const;
    // L'éditeur de masque ouvert, ou nullptr ; ce que le moteur en a lu, et
    // ce qu'il a trouvé en essayant le masque composé.
    EditeurMasque* editeurMasque() const { return editeurMasque_; }
    void definirMasque(const FicheMasque& fiche);
    void surMasqueEssaye(const FicheMasque& fiche, const QString& texte, bool refus, bool joue);
    // Les commandes demandées par cette fenêtre ont toutes fini.
    void surCommandesFinies();
    // Remonter d'un cran dans les sous-systèmes ouverts.
    void remonter();
    // La ligne qu'insérerait « Insérer », pour le bloc choisi.
    QString ligneInsertion() const;
    // « Nouveau modèle » : un modèle vide, « untitled », posé dans
    // l'espace de travail et choisi dès que le moteur le publie.
    void nouveauModele();

    // Les trois chemins, sans boite de dialogue : c'est par la que le
    // test passe, et les boutons ne font que leur choisir un fichier.
    void enregistrerVers(const QString& chemin);
    void genererVers(const QString& chemin);
    void ouvrirDepuis(const QString& chemin);

signals:
    // Une commande à exécuter dans la console.
    void commandeDemandee(const QString& commande);
    // Une ligne à insérer dans l'éditeur, ou à défaut dans la console.
    void insertionDemandee(const QString& ligne);
    // Le schéma d'un modèle : c'est le moteur qui le trace.
    void schemaDemande(const QString& nom);
    // L'inspecteur de données, que la fenêtre principale tient.
    void inspecteurDemande();
    // L'éditeur de masque : le masque d'un bloc à lire, un autre à essayer.
    void masqueDemande(const QString& ancre, const QString& bloc);
    void essaiMasqueDemande(const FicheMasque& fiche);

private slots:
    void ouvrirSchema();
    // « Simuler » (Ctrl+T, F5) mène la simulation par morceaux, pour que
    // « Pause » puisse l'arrêter entre deux ; « Pas suivant » avance d'un
    // pas, « Arrêter » (Ctrl+Maj+T) l'abandonne. La barre d'état montre
    // l'instant simulé.
    void simuler();
    void mettreEnPause();
    void pasSuivant();
    void arreterSimulation();
    void insererBloc();
    void enregistrerModele();
    void genererProgramme();
    void ouvrirModele();
    void montrerBloc();
    void surModeleChoisi();
    // Les gestes de la toile, traduits en commandes sur le modele.
    void surBlocsDeplaces(const QStringList& noms, const QVector<QRectF>& places);
    void surLienDemande(const QString& source, const QString& cible, int port, int sortie);
    void grouperBlocs(const QStringList& noms);
    void renommerBloc(const QString& ancien, const QString& nouveau);
    // Les annotations et les zones : MATLIBRE_SL_ANNOTATIONS les pose, les
    // déplace, en change le texte et les retire.
    void poserAnnotation(const QPointF& place, const QString& texte);
    void poserZone(const QRectF& cadre);
    void deplacerAnnotations(const QVector<int>& ids, const QVector<QRectF>& cadres,
                             const QStringList& blocs, const QVector<QRectF>& places);
    void editerAnnotation(int id, const QString& texte);
    void retirerAnnotation(int id);
    void surLiensDemandes(const QStringList& sources, const QString& cible,
                          const QVector<int>& ports, const QVector<int>& sorties);
    void surBlocsSupprimes(const QStringList& noms);
    void surAnnulation();
    void surRetablissement();
    void surLienSupprime(const QString& source, const QString& cible, int port, int sortie);
    void surConnexionDemandee(const QString& a, const QString& b);
    void surConnexionSupprimee(const QString& a, const QString& b);
    void surSignalNomme(const QString& source, int sortie, const QString& nom);
    void surJournalisation(const QString& source, int sortie, bool actif);
    void surBlocOuvert(const QString& nom);
    // La boîte des paramètres du bloc, que le double-clic ouvre pour tout
    // bloc sauf un Scope, et le menu du bloc pour tous.
    void reglerBloc(const QString& nom);
    void surRemontee();
    void surBlocDepose(const QPointF& place);
    // Ctrl+R tourne d'un quart dans le sens des aiguilles d'une montre —
    // le cadre tourne autour de son centre —, Ctrl+I retourne : le réglage
    // Orientation de Simulink, posé sur chaque bloc choisi.
    void tournerBlocs(const QStringList& noms);
    void retournerBlocs(const QStringList& noms);
    // Ctrl+C, Ctrl+X, Ctrl+V : le presse-papiers des blocs, tenu par
    // MATLIBRE_SL_PRESSEPAPIERS. Il survit au modèle : on colle dans un
    // autre, ou après avoir coupé.
    void copierBlocs(const QStringList& noms);
    void couperBlocs(const QStringList& noms);
    void collerBlocs();
    // Double-clic sur le fond : la liste où l'on tape le nom d'un bloc.
    void ouvrirInsertionRapide(const QPointF& place, const QPoint& ecran);
    void ajusterVue();
    // Ctrl+E : les paramètres de configuration du modèle.
    void ouvrirConfiguration();
    void regarderSousMasque(const QString& nom);
    // Ctrl+M : l'éditeur de masque, sur le bloc choisi.
    void editerMasque(const QString& nom);
    // Le solveur choisi dans la barre se pose sur le modèle, comme dans
    // la boîte de configuration.
    void surSolveurChoisi(int rang);
    void surDureeChangee();


private:
    void construireBibliotheque();
    // Pose sur les blocs NOMS l'orientation que rend NOUVELLE à partir de
    // l'ancienne ; TOURNE dit si le cadre tourne aussi.
    void orienterBlocs(const QStringList& noms, int (*nouvelle)(int), bool tourne,
                       const QString& annonce);
    void filtrerBibliotheque(const QString& texte);
    // Un nom de bloc libre dans le schéma affiché : « Gain », puis
    // « Gain1 », « Gain2 »… comme Simulink.
    QString nomLibre(const QString& base) const;
    // Un modèle va naître de la commande qu'on envoie : on retient les
    // modèles d'avant, et le premier nom neuf que publie le moteur sera
    // choisi, comme Simulink ouvre le modèle qu'il vient de créer.
    void attendreNouveauModele();
    // Toute modification part par ici : une seule ligne, precedee de la
    // mise en reserve de l etat courant pour Ctrl+Z.
    void envoyerModification(const QString& corps, const QString& annonce);
    // La même, sur un système qui n'est peut-être plus celui qu'on voit.
    void modifierSysteme(const QString& ancre, const QString& corps, const QString& annonce);
    // La variable sur laquelle les gestes travaillent : le modèle
    // lui-même en surface, une variable de passage dans un sous-système.
    QString cibleModele() const;
    static QString cibleDe(const QString& ancre);
    void suivreMasque(const SchemaSimulink& schema);
    void suivreNomMasque(const SchemaSimulink& schema);
    void enregistrerMasque(const FicheMasque& fiche);
    void demanderRenommage(const QString& bloc);
    // Le fil d'Ariane, et le bouton qui remonte.
    void majChemin();
    void construireBarre();
    void ajusterBoutons();
    void poserEtat(const QString& texte);

    QTreeWidget* bibliotheque_;
    QLineEdit* rechercheBibliotheque_ = nullptr;
    QMap<QString, QStringList> catalogue_;
    QListWidget* modeles_;
    QTreeWidget* explorateur_;
    ToileSimulink* toile_;
    QLabel* description_;
    QLabel* etatModeles_;
    QLabel* titreToile_;
    QLineEdit* duree_;
    // Le solveur du modèle : la liste suit son réglage Solver, et le
    // changer le pose sur le modèle.
    QComboBox* solveur_ = nullptr;
    // Vrai pendant que la fenêtre met la liste et la durée à jour d'après
    // le modèle : ce n'est pas un choix de l'utilisateur, rien ne part.
    bool majReglages_ = false;
    QAction* aConfiguration_ = nullptr;
    QAction* aSousMasque_ = nullptr;
    EditeurMasque* editeurMasque_ = nullptr;   // nul dès qu'il se ferme
    QString ancreMasque_;          // le système du bloc qu'il édite
    int numeroMasque_ = 0;         // compte les éditeurs ouverts l'un après l'autre
    // La boîte du bloc doit s'ouvrir : quand l'enregistrement aura fini, puis
    // au schéma qui le suit.
    enum class ApercuMasque { Aucun, AttendCommande, AttendSchema };
    ApercuMasque apercuMasque_ = ApercuMasque::Aucun;
    bool renommageParti_ = false;  // un bloc, ou un parent, va changer de nom
    // Les blocs de chaque système tels qu'on les a vus : un bloc renommé s'y
    // reconnaît à son rang, son type et sa place.
    struct BlocVu { QString nom, type; QRectF place; };
    QMap<QString, QVector<BlocVu>> vus_;
    QDockWidget* dockBibliotheque_;
    QPushButton* bInserer_;
    QAction* aOuvrir_ = nullptr;
    QAction* aSimuler_ = nullptr;
    QAction* aPause_ = nullptr;
    QAction* aPas_ = nullptr;
    QAction* aArreter_ = nullptr;
    QLabel* tempsSimule_ = nullptr;
    // La lecture en cours. Chaque demande d'avancer porte un jeton, que
    // l'état de la simulation rend : on y reconnaît sa réponse parmi les
    // schémas qui arrivent, même quand elle a échoué.
    bool lecture_ = false;
    bool attendReponse_ = false;
    bool arretDemande_ = false;   // depuis la dernière demande d'avancer
    bool simulationEnCours() const;
    int jeton_ = 0;
    // Le modèle dont on mène la simulation, et le StopTime que le modèle
    // affiché porte, ou portera quand la console aura passé la commande.
    QString modeleLu_;
    QString dureeModele_;
    void envoyerMorceau(const QString& duree, bool neuve);
    // Rend ce qu'il y a à dire de la simulation dans la barre d'état.
    QString suivreSimulation(const SimulationSchema& simulation);
    // La commande qui arrête la simulation de MODELE, à mettre devant ce
    // qui le change ; vide si l'on sait qu'il n'y en a pas.
    QString arretAvantModification(const QString& modele);
    // On regarde un autre modèle : la lecture de celui-ci se suspend.
    void quitterLecture();
    bool dureeValable();
    QAction* aEnregistrer_ = nullptr;
    QAction* aProgramme_ = nullptr;
    QAction* aRemonter_ = nullptr;
    // Le chemin des sous-systèmes ouverts, « boite/interne ». Vide en
    // surface.
    QString chemin_;
    // Le modèle dont la toile porte le schéma. Sert à savoir s'il faut le
    // redemander quand l'espace de travail change.
    QString affiche_;
    // Le dernier schema recu : c'est la qu'on retrouve les reglages d'un
    // bloc quand on double-clique dessus.
    SchemaSimulink dernier_;
    // Le compte des blocs posés depuis la bibliothèque : de quoi donner
    // un nom neuf à chacun sans écraser le précédent.
    // Combien de fois on a collé depuis la dernière copie : chaque collage
    // se décale un peu plus, pour ne pas tomber sur le précédent.
    int collages_ = 0;
    bool presseRempli_ = false;
    // Les noms des blocs lâchés dont le schéma n'est pas encore revenu.
    QSet<QString> nomsPoses_;
    // Les modèles d'avant la création demandée, et le nombre de
    // publications qu'on attend encore le neuf (zéro : rien n'est attendu).
    QStringList avantNouveau_;
    int attenteNouveau_ = 0;
};
