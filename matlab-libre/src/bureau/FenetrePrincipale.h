// FenetrePrincipale.h — le bureau : menus, panneaux, éditeur, commandes.
#pragma once

#include <functional>

#include <QMainWindow>
#include <QMap>
#include <QSet>
#include <QVector>

#include "Moteur.h"

class QAction;
class QToolButton;
class QListWidget;
class QTreeWidget;
class QPlainTextEdit;
class QTabWidget;
class QTableWidget;
class QThread;
class QLabel;
class Editeur;
class Ruban;
class ConsoleCommandes;
class VueFigure;
class FenetreFigure;
class FenetreInspecteur;
class FenetreProfileur;
class FenetreSimulink;
class FenetreAide;
class DialogueRecherche;
class EditeurVariables;
class QFileSystemWatcher;
class QTimer;

class FenetrePrincipale : public QMainWindow {
    Q_OBJECT
public:
    FenetrePrincipale();
    ~FenetrePrincipale() override;

    // Ouvre un fichier dans un onglet de l'éditeur ; le rend au premier plan.
    void ouvrirFichier(const QString& chemin);

    // Vrai tant qu'une commande tourne. Publié pour que le bureau se pilote
    // depuis un test, sans ouvrir de fenêtre.
    bool occupe() const { return occupe_ || rappelEnCours_; }
    bool enPause() const { return enPause_; }
    // Nombre de paquets de sortie recus du fil de calcul. Publie pour
    // qu'un test verifie que la sortie arrive groupee : un signal par
    // ligne noyait le fil graphique.
    int paquetsSortie() const { return paquetsSortie_; }
    void envoyerCommande(const QString& commande) { envoyer(commande); }
    // Une commande de l'éditeur Simulink : si la console calcule — un
    // morceau de la simulation, un script —, elle attend son tour et part
    // quand le calcul a fini. Refusée, un geste déjà montré sur la feuille
    // serait perdu.
    void envoyerDeSimulink(const QString& commande);
    void envoyerAttenteSimulink();
    // Relit le dossier courant. Public pour qu'un test puisse deposer des
    // fichiers et verifier ce que le panneau en montre.
    void rafraichirListeFichiers();
    // Ctrl-F : « Rechercher et remplacer » sur ce qui a le regard —
    // l'editeur courant, ou la console. Publiques pour la meme raison.
    void ouvrirRecherche();
    void chercherSuivant();
    // Le menu contextuel du panneau « Dossier courant », et les gestes
    // qu'il commande. Publics pour qu'un test les exerce sans souris.
    void menuDossierCourant(const QPoint& position);
    // Les trois gestes du menu. Sans nom impose, ils le demandent par une
    // boite de dialogue ; avec, ils agissent tout de suite — c'est ainsi
    // qu'un test les exerce sans clavier ni souris.
    void creerDansDossier(const QString& genre, const QString& nomImpose = QString());
    void renommerSelection(const QString& nouveauNom = QString());
    void supprimerSelection(bool confirme = false);
    QStringList selectionFichiers() const;
    // Ouvre un onglet d'editeur vide, comme le bouton « Nouveau script ».
    void ouvrirNouveauScript();

    // L'éditeur de variables, son onglet, et ce que ses gestes envoient :
    // une commande attend que la console soit libre, et s'évalue à l'arrêt
    // dans l'espace de travail de l'arrêt.
    void ouvrirVariable(const QString& expression);
    EditeurVariables* editeurVariables() const { return variables_; }
    void envoyerDeVariables(const QString& commande);
    // L'espace de travail : renommer ou changer la valeur sur place, et les
    // colonnes qu'on montre (Octets, Min, Max...).
    void renommerVariable(const QString& ancien, const QString& nouveau);
    void montrerColonneEspace(int colonne, bool visible);
    void dupliquerVariables();
    void supprimerVariables();

    // Relit les fichiers ouverts qu'un autre programme a changés. Le bureau
    // l'appelle quand le disque bouge et quand la fenêtre reprend la main.
    void verifierFichiersOuverts();

    // Vrai si l'onglet INDEX peut être fermé sans rien perdre : il n'est
    // pas modifié, ou l'utilisateur l'a enregistré, ou il a choisi de
    // l'abandonner. Faux s'il a annulé, ou si l'enregistrement n'a pas
    // abouti — on ne ferme alors rien.
    bool peutFermerOnglet(int index);

protected:
    void closeEvent(QCloseEvent* evenement) override;
    void changeEvent(QEvent* evenement) override;

private slots:
    void nouveauFichier();
    void ouvrirParDialogue();
    void enregistrer();
    void enregistrerSous();
    void executerScript();
    void executerSelection();
    void executerEtChronometrer();
    void montrerProfileur();
    void montrerSimulink();
    void montrerAide(const QString& nom);
    void aideSurMotCourant();
    void interrompre();
    void surProfil(const QVector<LigneProfil>& entrees, double duree);
    void surSortie(const QString& texte);
    void surEspaceTravail(const QVector<LigneEspaceTravail>& lignes);
    void surVariablesRelevees(const QVector<VueVariable>& vues);
    void surEditionDemandee(const QString& fichier);
    void menuEspaceTravail(const QPoint& position);
    void menuColonnesEspace(const QPoint& position);
    void surModelesSimulink(const QStringList& noms);
    void surSchemaSimulink(const SchemaSimulink& schema);
    void demanderSchemaSimulink(const QString& nom);
    // Une ligne venue de la bibliotheque de blocs : dans l'editeur
    // s'il y en a un, dans la console sinon.
    void insererLigne(const QString& ligne);
    void surFigures(const QVector<FigureCopiee>& figures, int courante);
    void surFermetureFigure(int numero);
    void surDossier(const QString& chemin);
    void surCommandeFinie();
    void changerDossierParDialogue();
    void ouvrirDepuisListe();
    void effacerCommandes();
    void commenterSelection();
    void tracerSelection(const QString& fonction);
    void surArret(const QString& fichier, int ligne);
    void surReprise();
    void surPointArret(int ligne, bool pose);
    void continuerExecution();
    void pasAPas();
    void entrerDedans();
    void sortirDe();
    void quitterDebogage();
    void retirerTousPointsArret();
    void decommenterSelection();
    void aPropos();

private:
    void construireMenus();
    void construireDebogueur();
    void activerCommandesDebogueur(bool actif);
    void rafraichirPointsArret();
    // Appeler le moteur sans se soucier de l'etat de son fil : en file
    // quand il tourne, en direct quand il dort dans le crochet d'arret.
    void versMoteur(std::function<void()> action);
    void versFileFigures(std::function<void()> action);
    Editeur* editeurDuFichier(const QString& fichier);
    void construirePanneaux();
    void ecrire(const QString& texte, const QString& couleur = QString());
    void envoyer(const QString& commande);
    void envoyerAttenteVariables();
    void suivreVariables();
    void reglerStatistiques();
    QStringList variablesChoisies() const;
    void enregistrerVariables();
    // Un nouvel onglet d'éditeur, branché et mis devant.
    void ajouterOnglet(Editeur* editeur);
    void majTitreOnglet(Editeur* editeur);
    QString nomSansTitre() const;
    // Écrit l'onglet dans son fichier, ou demande où. Demande aussi ce
    // qu'il faut faire quand un autre programme a changé le fichier.
    bool enregistrerEditeur(Editeur* editeur);
    void surveillerFichiers();
    Editeur* editeurCourant() const;
    FenetreProfileur* profileur();
    void montrerInspecteur(int volet);
    FenetreSimulink* fenetreSimulink();
    FenetreAide* fenetreAide();
    void poserOccupe(bool occupe);

    QThread* filMoteur_;
    Moteur* moteur_;

    Ruban* ruban_ = nullptr;
    QTabWidget* onglets_;
    ConsoleCommandes* console_;
    QTabWidget* centre_ = nullptr;
    EditeurVariables* variables_ = nullptr;
    // Les commandes de l'éditeur de variables qui attendent, et vrai entre
    // l'envoi de l'une et l'espace de travail qui en revient.
    QStringList attenteVariables_;
    bool envoiVariables_ = false;
    bool ignorerNaN_ = false;
    QFileSystemWatcher* surveillance_ = nullptr;
    QTimer* minuterieFichiers_ = nullptr;
    bool verificationEnCours_ = false;
    bool rechargerSeul_ = true;
    QTableWidget* tableVariables_;
    // Le panneau « Dossier courant » : un arbre à colonnes, comme celui de
    // MATLAB — nom, taille, type — et une icône par famille de fichier.
    QTreeWidget* listeFichiers_;
    QListWidget* historique_;
    QMap<int, FenetreFigure*> fenetresFigures_;
    // Ce qui est deja peint, pour ne remonter une fenetre que lorsque son
    // trace a change ; et les fermetures faites a la main, en attente que
    // le moteur en prenne acte.
    QMap<int, quint64> empreintesFigures_;
    QSet<int> fermeturesEnAttente_;
    int figureCouranteVue_ = 0;
    FenetreProfileur* profileur_ = nullptr;
    FenetreInspecteur* inspecteur_ = nullptr;
    FenetreSimulink* simulink_ = nullptr;
    // Les derniers modeles annonces par le moteur : la fenetre
    // Simulink les recoit meme si elle est construite apres coup.
    QStringList modelesSimulink_;
    FenetreAide* fenetreAide_ = nullptr;
    // « Rechercher et remplacer » : une seule fenetre, qui suit le regard
    // — l'editeur courant, ou la console.
    DialogueRecherche* recherche_ = nullptr;
    // Les commandes du débogueur : grisées tant que rien n'est arrêté.
    QAction* aContinuer_ = nullptr;
    QAction* aPasAPas_ = nullptr;
    QAction* aEntrer_ = nullptr;
    QAction* aSortir_ = nullptr;
    QAction* aQuitterDebug_ = nullptr;
    QListWidget* listePointsArret_ = nullptr;
    bool enPause_ = false;
    QLabel* etat_;
    QLabel* etiquetteDossier_;
    QString dossierCourant_;
    // Ce que la tabulation propose dans la console : les noms que le
    // moteur connait, et ceux des variables de l'espace de travail.
    QStringList nomsConnus_;
    QStringList nomsVariables_;
    // La commande corrigée que la prochaine invite proposera.
    QString correctionEnAttente_;
    QStringList completions(const QString& prefixe, bool fichiers) const;
    bool occupe_ = false;
    bool rappelEnCours_ = false;
    // « MatLibre est occupé » se dit une fois par calcul, pas a chaque
    // frappe : repeter la phrase noyait la console.
    bool refusOccupeDit_ = false;
    // Les commandes de l'éditeur Simulink qui attendent la console.
    QStringList attenteSimulink_;
    int paquetsSortie_ = 0;
    QAction* aArreter_ = nullptr;
    QToolButton* bArreter_ = nullptr;
};
