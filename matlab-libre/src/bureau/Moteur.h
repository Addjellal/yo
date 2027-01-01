// Moteur.h — l'interpréteur, dans son propre fil.
//
// Le bureau ne doit jamais se figer pendant un calcul. L'interpréteur vit
// donc dans un fil à lui : la fenêtre lui envoie des commandes, il renvoie
// la sortie au fil de l'eau, puis l'état de l'espace de travail et les
// figures quand la commande est finie.
#pragma once

#include <QColor>
#include <QImage>
#include <QMap>
#include <QObject>
#include <QPair>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <set>
#include <memory>

#include "VueVariable.h"
#include "matlibre/Controles.h"
#include "matlibre/Graphique.h"

namespace matlibre {
class Interpreteur;
}

// Une variable telle que l'explorateur d'espace de travail la montre.
struct LigneEspaceTravail {
    QString nom;
    QString taille;
    QString classe;
    QString valeur;
    QString source;      // la valeur à retaper ; nulle si elle ne tient pas
    double octets = 0;
    StatistiquesVariable statistiques;   // seulement si une colonne les montre
};

// Une entrée du profil, telle que la fenêtre du profileur la montre : la
// même chose que « profile viewer » de MATLAB, plus le détail par ligne.
struct LigneProfil {
    QString nom;
    QString fichier;
    long long appels = 0;
    double total = 0.0;    // secondes, appels imbriqués compris
    double propre = 0.0;   // secondes, hors appels imbriqués
    QVector<QPair<int, long long>> lignes;  // ligne -> passages
};

// Une fiche d'aide, découpée en sections : c'est ce que montre le
// navigateur d'aide, et c'est ce que le fil de calcul en sait.
struct FicheAide {
    QString nom;
    QString resume;
    QString description;
    QStringList syntaxe;
    QStringList exemples;
    QStringList voirAussi;
    QString texte;
    QString source;    // « native », « fichier », « script »
    QString fichier;
    bool trouvee = false;
};

// Une entrée de l'index : le nom, son groupe, et sa première ligne d'aide.
struct EntreeIndexAide {
    QString nom;
    QString groupe;
    QString resume;
};

// Une figure recopiée pour être peinte par le fil graphique : le fil de
// calcul peut continuer sans que la peinture lise une structure qui bouge.
//
// L'empreinte résume le contenu. Le fil de calcul ne recopie une figure
// que si son empreinte a changé : sans cela, chaque commande tapée dans
// la console recopiait un tracé d'un million de points — et la fenêtre
// remontait au premier plan alors que rien n'avait bougé.
struct FigureCopiee {
    int numero = 1;
    std::uint64_t empreinte = 0;
    bool contenu = false;   // vrai quand « figure » porte la copie a jour
    matlibre::Figure figure;
};

// Ce que montre l'inspecteur de données (Simulation Data Inspector), relevé
// par « matlibre_sdi_vue » : la fenêtre n'a pas d'autre source.
struct PassageInspecteur {
    int id = 0;
    QString nom, infos;
    bool archive = false;
    int debut = 0, nombre = 0;   // ses signaux, dans la liste commune
};
struct SignalInspecteur {
    int id = 0, niveau = 0;
    QString nom, infos, trait;
    bool groupe = false, coche = false;
    double couleur[3] = {0, 0, 0};
    double epaisseur = 0.5;
};
struct TraceInspecteur {
    int signal = 0, ligne = 1, colonne = 1;
    QString nom, passage, trait, mode;   // mode : « linear », « zoh », « none »
    double couleur[3] = {0, 0, 0};
    double epaisseur = 0.5;
    std::vector<double> t, y;
};
struct ResultatInspecteur {
    QString nom, statut;
    int id1 = 0;
    double ecart = 0;
    double tolerances[3] = {0, 0, 0};   // AbsTol, RelTol, TimeTol
};
struct EtatInspecteur {
    QVector<PassageInspecteur> passages;
    QVector<SignalInspecteur> signaux;
    QVector<TraceInspecteur> traces;
    int lignes = 1, colonnes = 1, ligneActive = 1, colonneActive = 1;
    bool archiver = true;
    QVector<double> curseurs, curseursComparer;
    // La comparaison en cours, s'il y en a une, et les courbes du résultat
    // choisi (compté à partir de un ; zéro : aucun).
    bool comparaison = false;
    int id1 = 0, id2 = 0, choisi = 0;
    QString nom1, nom2;
    double tolerances[3] = {0, 0, 0};
    QVector<ResultatInspecteur> resultats;
    std::vector<double> t, y1, y2, ecart, bas, haut;
};

// Ce qu'un geste de la souris change à un axe : ses bornes (zoom,
// déplacement) ou son point de vue (rotation). Le fil de calcul le pose
// dans la figure, sans rien écrire dans la console, comme MATLAB : ensuite
// « xlim » rend les bornes qu'on voit. « manuel » à faux rend l'axe à ses
// bornes automatiques — c'est ce que fait « Restaurer la vue ».
struct ReglageVue {
    int figure = 0;
    int axe = 0;   // l'identifiant de l'axe dans sa figure
    bool poserX = false, manuelX = true;
    double xmin = 0, xmax = 1;
    bool poserY = false, manuelY = true;
    double ymin = 0, ymax = 1;
    bool poserYDroite = false, manuelYDroite = true;
    double yminDroite = 0, ymaxDroite = 1;
    bool poserVue = false;
    double azimut = 0, elevation = 90;
};

// Un clic ou une touche dans une figure qui attend « ginput » : le point,
// en coordonnées de l'axe visé (l'axe cliqué, sinon l'axe courant), et le
// bouton — 1, 2, 3 pour la souris, le numéro Unicode d'une touche. FIN :
// Entrée, qui termine la saisie.
struct PointSaisi {
    int figure = 0;
    int axe = 0;   // l'identifiant de l'axe cliqué ; 0 hors des axes
    double x = 0, y = 0;
    int bouton = 1;
    bool fin = false;
    bool retrait = false;   // Retour arrière ou Suppr : retire le dernier point
};

// Un clic qui pose une bulle de données : la série et le point qu'il
// désigne, l'endroit cliqué (SnapToDataVertex 'off'), et AJOUTER quand la
// bulle s'ajoute aux autres au lieu de les remplacer.
struct DemandeBulle {
    int figure = 0;
    int axe = 0;
    int serie = 0;
    std::size_t indice = 0;
    double point[3] = {0, 0, 0};
    bool ajouter = true;
};

// L'icône d'un bloc masqué : ce que dessinent les commandes de son masque
// (matlibre_sl_icone.m). Les points vont de 0 à 1 dans le cadre du bloc,
// l'origine en bas à gauche.
struct ElementIcone {
    enum class Genre { Texte, Ligne, Face, Image };
    Genre genre = Genre::Texte;
    QVector<QPointF> points;   // d'une image : son coin bas gauche, haut droit
    QString texte;
    bool tex = false;
    QColor couleur = Qt::black;
    int horizontal = 0;        // -1 à gauche du texte, 0 au milieu, 1 à droite
    char vertical = 'm';       // t en haut, c capitales, m, b en bas, l ligne de base
    bool port = false;         // le nom d'un port, qui suit son port
    QImage image;
};
struct IconeBloc {
    QVector<ElementIcone> elements;   // vide : le bloc garde son dessin
    bool cadre = true, opaque = true, tourne = false;
};

// Un bloc tel que la toile de l'éditeur le dessine : ce qu'il est, ce
// qu'il affiche, et le cadre qu'il occupe. Le cadre est en unités du
// schéma, l'ordonnée vers le bas — la convention de Simulink pour
// POSITION, qui est aussi celle des écrans.
struct BlocSchema {
    QString nom, type, etiquette, signes;
    double gauche = 0, haut = 0, droite = 0, bas = 0;
    bool pose = false;    // vrai quand POSITION fixait la place
    // Le nombre de ports, tel que les paramètres du bloc le fixent : un
    // Demux a autant de sorties que son réglage Outputs. -1 quand le
    // schéma ne le dit pas ; la toile le devine alors par le type.
    int entrees = -1, sorties = 1;
    // Les ports physiques d'un bloc Simscape : LConn à gauche, RConn à
    // droite, après les ports de signal du même bord.
    int physG = 0, physD = 0;
    // Les réglages du bloc, écrits tels qu'un programme les relira. C'est
    // ce que la boîte de dialogue montre au double-clic. POSITION n'y est
    // pas : la place se règle à la souris.
    QStringList reglagesNoms, reglagesValeurs;
    // Tous les paramètres que le type accepte, avec leur valeur — donnée
    // ou par défaut — et, pour un choix, les valeurs admises séparées par
    // « | ». C'est la boîte de Simulink : on y voit tout ce qui se règle.
    QStringList parametresNoms, parametresValeurs, parametresChoix;
    // Ce que le masque écrit devant chacun, son type et sa description.
    QStringList parametresLibelles;
    QString typeMasque, description;
    // Un sous-système masqué : ses paramètres sont les variables de son
    // masque, et le double-clic les règle au lieu de l'ouvrir.
    bool masque = false;
    // Orientation : 0 right, 1 down, 2 left, 3 up — le sens du signal.
    int orientation = 0;
    IconeBloc icone;
};

struct LienSchema {
    int source = 0, cible = 0, port = 1;   // rangs dans blocs, à partir de 1
    int sortie = 1;                        // le port de sortie de la source
    bool retour = false;                   // il referme une boucle
    QString nom;                           // le nom du signal, s'il en a un
    bool journal = false;                  // il va dans logsout
};

// Une connexion physique : deux blocs, rangs à partir de 1, et leurs ports,
// +i pour LConn i, -i pour RConn i. Elle n'a pas de sens.
struct ConnexionSchema {
    int a = 0, pa = 1, b = 0, pb = 1;
};

// Le masque d'un bloc, tel que l'éditeur de masque le montre et le rend :
// tout en texte (matlibre_sl_editeur_masque.m).
struct FicheMasque {
    QString ancre;   // le modèle et le chemin du système qui porte le bloc
    QString bloc;
    QString erreur;  // le bloc ou son masque ne se lit pas
    bool masque = false;
    QMap<QString, QString> reglages, defauts;       // MaskType, MaskDisplay...
    QVector<QMap<QString, QString>> parametres;     // Name, Prompt, Type...
    // Pourquoi l'éditeur le fait essayer, et lequel : la réponse les rend.
    enum class But { Essayer, Enregistrer, Apercu };
    But but = But::Essayer;
    int editeur = 0;
    // Les paires que reçoit la commande : ce qui n'est pas d'office.
    QStringList reglagesDits() const;
    static QStringList parametreDit(const QMap<QString, QString>& parametre);
};

// Une annotation (texte libre) ou une zone (Area) du schéma : son numéro
// dans le système, son texte et son cadre, en unités du schéma.
struct AnnotationSchema {
    int id = 0;
    bool zone = false;
    QString texte;
    QString alignement;   // left, center, right
    double gauche = 0, haut = 0, droite = 0, bas = 0;
};

// La géométrie d'un schéma, relevée en une fois dans le fil de calcul :
// l'éditeur la peint, y cherche ce qu'on a cliqué, et en remplit son
// explorateur. C'est celle de MATLIBRE_SL_GEOMETRIE, la même dont
// OPEN_SYSTEM tire sa figure.
// La simulation que l'éditeur mène pas à pas (MATLIBRE_SL_PAS) : l'instant
// atteint, et la valeur de chaque port de sortie au dernier pas calculé,
// sous le nom « chemin du bloc:numéro du port ».
struct SimulationSchema {
    bool active = false;
    bool terminee = false;
    double t = 0, debut = 0, fin = 0;
    int course = 0;      // le numéro de la simulation, propre à chacune
    int morceaux = 0;    // les avancées qu'elle a faites
    int jeton = 0;       // celui de la dernière demande : c'est sa réponse
    QString erreur;      // celle de la dernière demande
    // La demande n'a pas fini : son calcul dort sur un point d'arrêt.
    bool enSuspens = false;
    QMap<QString, QString> valeurs;
};

struct SchemaSimulink {
    QString nom;
    QVector<BlocSchema> blocs;
    QVector<LienSchema> liens;
    QVector<ConnexionSchema> connexions;
    QVector<AnnotationSchema> annotations;
    SimulationSchema simulation;
    // Les réglages de simulation du modèle — ceux de la boîte « Paramètres
    // de configuration » —, en texte, et les solveurs disponibles.
    QMap<QString, QString> configuration;
    QStringList solveursFixes, solveursVariables;
    double hauteurType = 1.0;   // hauteur d'un bloc par défaut
    QString erreur;             // vide quand le schéma s'est relevé
    bool trouve = false;
};

// Une boîte de dialogue modale que le fil de calcul demande à la fenêtre
// (questdlg, inputdlg, listdlg, uigetfile, uiputfile, uigetdir), et la
// réponse. Rien que des textes et des nombres : la demande traverse les
// fils.
struct DemandeDialogue {
    QString genre;   // question, saisie, liste, ouvrir, enregistrer, dossier
    QString titre;
    QString invite;
    QStringList textes;    // la question, les invites, les éléments
    QStringList boutons;   // les boutons ; pour une liste, OK puis Cancel
    QString defaut;        // le bouton par défaut
    QStringList valeurs;   // les textes proposés d'une saisie
    QVector<double> lignes, initiales, taille;
    bool multiple = false;
    QStringList motifs, descriptions;   // les filtres d'un fichier
    QString dossier, nom;
};

struct ReponseDialogue {
    bool annule = true;
    QStringList textes;       // le bouton, les saisies, les chemins
    QVector<double> indices;  // les éléments choisis, ou le rang du filtre
};

class Moteur : public QObject {
    Q_OBJECT

public:
    explicit Moteur(QObject* parent = nullptr);
    ~Moteur() override;

    // Vrai tant qu'une commande est en cours. Lu par le fil graphique.
    bool occupe() const { return occupe_.load(); }
    // Demande l'arrêt de la commande en cours (Ctrl-C).
    void demanderArret();

    // Vrai quand l'exécution est arrêtée sur un point d'arrêt.
    bool arrete() const { return arrete_.load(); }
    // Arrêté et endormi dans le crochet : rien ne lit l'interpréteur, la
    // fenêtre peut agir en direct. Faux pendant une évaluation à « K>> ».
    bool endormi() const { return arrete_.load() && !evaluationArret_.load(); }

    // La fenêtre a fini d'écrire un paquet de sortie. Sans cet accusé, le
    // fil de calcul produit plus vite que la fenêtre ne consomme : la file
    // d'événements enfle, la fenêtre ne répond plus — Windows propose de
    // tuer le programme — et le Ctrl-C qui l'aurait arrêtée n'est jamais
    // lu, puisqu'il faudrait justement que la fenêtre réponde.
    void accuserSortie();

    // --- les gestes faits dans les fenêtres de figure -------------------
    //
    // Un clic sur un bouton, un curseur qu'on lâche, la croix d'une figure :
    // le fil graphique les dépose ici, de n'importe quel moment, et le fil
    // de calcul les traite — aussitôt s'il est libre ; sinon aux points où
    // MATLAB les traite, drawnow, pause, uiwait, waitfor, ou à la
    // fin de la commande. Jamais ailleurs : un rappel ne s'exécute pas au
    // milieu d'une boucle de calcul. Sûr depuis n'importe quel fil.
    void deposerGeste(std::function<void()> action);
    // Un geste sur un contrôle. Un geste en cours (un curseur qu'on tire)
    // remplace le précédent s'il attend encore : un rappel lent suit la
    // souris au lieu de rejouer tout son chemin après coup.
    void deposerEvenementControle(const matlibre::EvenementControle& e);
    // Dans le fil de calcul (appelées par les gestes déposés).
    void appliquerEvenementControle(const matlibre::EvenementControle& e);
    // La fenêtre a fermé la boîte demandée : sûre depuis le fil graphique,
    // elle réveille le fil de calcul qui l'attend.
    void repondreDialogue(const ReponseDialogue& reponse);
    void demanderFermeture(int numero);
    // Un point pour « ginput », une bulle de données posée à la souris.
    // Les boîtes d'« uiprogressdlg » qui ont changé depuis la dernière fois, et
    // leur figure. Depuis le fil graphique, à chaque « progresChange ».
    std::vector<std::pair<int, matlibre::Controle>> prendreProgres();
    void saisirPoint(const PointSaisi& point);
    void poserBulle(const DemandeBulle& demande);
    // Appelé par le tampon de sortie, dans le fil de calcul, avant chaque
    // envoi : attend que la fenêtre ait rattrapé son retard.
    void attendreLaFenetre();

public slots:
    void demarrer();                      // construit l'interpréteur dans ce fil
    void executer(const QString& texte);  // évalue, puis publie l'état
    // « Exécuter et chronométrer » du ruban de MATLAB : le profileur est
    // allumé le temps de la commande, puis son relevé part vers la fenêtre.
    void executerEtChronometrer(const QString& texte);
    void changerDossier(const QString& chemin);
    void reindexer();                     // apres l'ecriture d'un fichier
    // La fenêtre d'une figure vient d'être fermée à la main : la figure
    // disparaît du moteur, sinon la commande suivante la ferait revenir.
    void fermerFigure(int numero);
    // Un zoom, un déplacement ou une rotation faits à la souris dans la
    // fenêtre d'une figure.
    void reglerVue(const ReglageVue& reglage);
    // L'inspecteur de données est ouvert, ou ne l'est plus : son état suit
    // chaque commande tant qu'il l'est.
    void suivreInspecteur(bool suivre);
    // L'éditeur de masque : lire le masque d'un bloc, puis essayer celui
    // qu'on y a composé, sans rien ranger.
    void demanderMasque(const QString& ancre, const QString& bloc);
    void essayerMasque(const FicheMasque& fiche);
    // Un geste fait dans l'inspecteur (voir matlibre_sdi_geste).
    void gesteInspecteur(const QString& action, std::vector<matlibre::Valeur> args);
    // Le navigateur d'aide demande une fiche, ou l'index complet ; le fil
    // de calcul répond par un signal, sans jamais bloquer la fenêtre.
    void demanderAide(const QString& nom);
    void demanderIndexAide();
    // Les expressions que l'éditeur de variables montre : relevées tout de
    // suite, puis après chaque commande.
    void suivreVariables(const QVector<SuiviVariable>& suivies);
    // Les statistiques de l'espace de travail : seulement si on les montre,
    // et avec ou sans les NaN.
    void reglerStatistiques(bool calculer, bool ignorerNaN);
    // L'éditeur Simulink demande le schéma d'un modèle : le fil de
    // calcul le trace, le recopie, puis efface la figure — le schéma
    // appartient à l'éditeur, non à la liste des fenêtres de figures.
    void demanderSchemaSimulink(const QString& nom);
    // Le catalogue des blocs : pour chaque type, ses chemins dans les
    // bibliothèques de Simulink (« simulink/Sources/Sine Wave »). C'est ce
    // qui donne à la bibliothèque du bureau les noms et les familles de
    // Simulink ; MATLIBRE_SL_CATALOGUE en est la source unique.
    void demanderCatalogueSimulink();

    // --- débogueur ------------------------------------------------------
    //
    // Attention au fil : pendant un arrêt, le fil de calcul dort DANS le
    // crochet, sa boucle d'événements ne tourne donc plus. Une connexion
    // en file n'y arriverait jamais — c'est le fil graphique qui appelle
    // « reprendre » et « evaluerALArret » directement. Ces deux-là ne
    // touchent que l'état gardé par « verrouArret_ », ce qui les rend sûrs
    // depuis n'importe quel fil ; les points d'arrêt, eux, passent en file
    // tant que le calcul tourne, et en direct quand il dort.
    void poserPointArret(const QString& fichier, int ligne);
    void retirerPointArret(const QString& fichier, int ligne);
    void retirerTousPointsArret();
    void reprendre(int action);           // ActionDebogueur, en entier
    void evaluerALArret(const QString& texte);
    // Réveille un fil arrêté et lui demande d'abandonner : sans cela, la
    // fenêtre se fermerait sur un fil qui dort, et Qt abandonne le
    // programme (« QThread: Destroyed while thread is still running »).
    void libererPourFermeture();

signals:
    void sortieProduite(const QString& texte);
    void commandeFinie();
    // La commande corrigée à proposer après une faute de frappe : la
    // fenêtre la pose dans la saisie, sous « Did you mean: ».
    void correctionProposee(const QString& commande);
    // L'exécution s'est arrêtée : le fichier et la ligne, pour que
    // l'éditeur y amène le regard.
    void arreteSur(const QString& fichier, int ligne);
    void repriseEffectuee();
    void espaceTravailChange(const QVector<LigneEspaceTravail>& lignes);
    void variablesRelevees(const QVector<VueVariable>& vues);
    // « openvar nom » et « edit fichier », tapés dans la console.
    void variableDemandee(const QString& expression);
    void editionDemandee(const QString& fichier);
    // Les modeles Simulink que porte l'espace de travail : une structure a
    // champs « nom », « blocs » et « liens ». La fenetre Simulink en fait sa
    // liste, qui se met ainsi a jour comme l'espace de travail — les deux
    // cotes partagent les memes variables, il n'y a pas deux etats a tenir.
    void modelesSimulinkChanges(const QStringList& noms);
    void schemaSimulinkPret(const SchemaSimulink& schema);
    void catalogueSimulinkPret(const QMap<QString, QStringList>& chemins);
    void effacementDemande();   // « clc »
    void aidePrete(const FicheAide& fiche);
    void indexAidePret(const QVector<EntreeIndexAide>& entrees);
    // « doc nom » tapé dans la console : la fenêtre d'aide s'ouvre.
    void documentationDemandee(const QString& nom);
    void profilPret(const QVector<LigneProfil>& entrees, double duree);
    // « Simulink.sdi.view » : le volet à montrer, 1 ou 2 ; zéro ferme.
    void inspecteurDemande(int volet);
    void masquePret(const FicheMasque& fiche);
    // Ce qui ne va pas dans un masque essayé, vide si tout va ; REFUS : il ne
    // peut pas se poser ; JOUE : son code a tourné.
    void masqueEssaye(const FicheMasque& fiche, const QString& texte, bool refus, bool joue);
    void inspecteurPret(const EtatInspecteur& etat);
    void inspecteurErreur(const QString& message);
    void figuresChangees(const QVector<FigureCopiee>& figures, int courante);
    // « focus(c) » : ce composant reçoit le clavier.
    void focusDemande(int figure, int controle);
    void dossierChange(const QString& chemin);
    // Tous les noms qu'on peut ecrire : fonctions natives, fichiers .m du
    // chemin, classes et mots-cles. La console s'en sert pour completer a
    // la tabulation.
    void nomsConnus(const QStringList& noms);
    void pret();
    // Des rappels s'exécutent hors de toute commande : la fenêtre se dit
    // occupée le temps qu'ils finissent.
    void rappelsEnCours(bool enCours);
    // Le fil de calcul attend la réponse : la fenêtre ouvre la boîte.
    void dialogueDemande(const DemandeDialogue& demande);
    // Une boîte d'« uiprogressdlg » a avancé : prendreProgres() dit où elle en
    // est. Un seul signal attend à la fois, le dernier état l'emporte.
    void progresChange();

private slots:
    // Posé en file à chaque dépôt : traite les gestes quand le moteur est
    // libre.
    void traiterGestes();
    // Le moteur est au repos : appelle les rappels dus des minuteries
    // (timer), de tcpclient, tcpserver et serialport, puis revient à
    // l'heure du prochain.
    void traiterRappelsAuRepos();

private:
    // Exécute les gestes en attente, dans l'ordre, et republie les figures
    // après chacun ; s'arrête dès qu'ARRET tient (uiresume rend la main
    // à la fin du rappel qui l'appelle). Rend vrai si un geste a été traité.
    bool viderGestes(const std::function<bool()>& arret);
    // uiwait, waitfor, pause : attend en traitant les gestes.
    void attendreInterface(const std::function<bool()>& fini, double delai);
    matlibre::Valeur attendreDialogue(const matlibre::Valeur& demande);
    void publierFigures();
    // Au plus toutes les trente millisecondes : un drawnow dans une boucle
    // rapide ne recopie pas les figures à chaque tour.
    void publierFiguresBornee();
    std::mutex verrouGestes_;
    // Le geste en cours de chaque contrôle qui attend dans la file (figure,
    // contrôle) ; sous le même verrou.
    std::map<std::pair<int, int>, std::shared_ptr<matlibre::EvenementControle>> passages_;
    std::condition_variable signalGestes_;
    // Les boîtes d'« uiprogressdlg » à montrer, et celles dont l'annulation est
    // demandée sans que le geste soit encore traité (figure, contrôle).
    bool suivreProgres(int figure, int controle, const matlibre::Controle* boite);
    std::mutex verrouProgres_;
    std::map<std::pair<int, int>, matlibre::Controle> progres_;
    std::set<std::pair<int, int>> annulations_;
    std::deque<std::function<void()>> gestes_;
    std::chrono::steady_clock::time_point dernierePublication_;
    std::mutex verrouDialogue_;
    std::condition_variable signalDialogue_;
    bool reponsePrete_ = false;
    ReponseDialogue reponse_;

    // Une variable de l'espace de base, où vivent les modèles, même quand
    // le calcul est arrêté dans une fonction.
    const matlibre::Valeur* variableDeBase(const std::string& nom) const;
    void publierEtat();
    void publierVariables();
    void publierInspecteur();
    bool inspecteurSuivi_ = false;
    double versionInspecteur_ = -1;   // celle que la fenêtre montre
    QVector<SuiviVariable> suivies_;
    bool statistiques_ = false, ignorerNaN_ = false;
    void programmerRappels();
    QTimer* reveilRappels_ = nullptr;
    // L'espace de travail, après un rappel parti au repos : quand il a été
    // publié, et s'il a changé depuis.
    static constexpr std::chrono::milliseconds ENTRE_DEUX_ETATS{100};
    std::chrono::steady_clock::time_point dernierEtat_;
    bool etatDu_ = false;
    // Envoie a la fenetre la liste des noms qu'on peut ecrire.
    void publierNoms();
    // Purge complète de la sortie en attente vers le fil graphique.
    void viderSortie();
    // Au plus ce nombre de paquets en vol vers la fenêtre. Huit paquets de
    // seize kilooctets : de quoi peindre sans à-coups, pas de quoi noyer.
    static const int PAQUETS_MAX = 8;
    std::mutex verrouSortie_;
    std::condition_variable signalSortie_;
    int paquetsEnVol_ = 0;

    // Le fil de calcul dort ici pendant un arrêt, et se réveille sur une
    // reprise ou sur une expression à évaluer.
    std::mutex verrouArret_;
    std::condition_variable signalArret_;
    bool repriseDemandee_ = false;
    // L'action demandée voyage sous le verrou, et c'est le fil de calcul
    // qui la pose dans le débogueur : l'interpréteur n'est ainsi jamais
    // touché depuis le fil graphique.
    int actionDemandee_ = 0;
    QString aEvaluer_;
    std::atomic<bool> arrete_{false};
    std::atomic<bool> evaluationArret_{false};
    std::atomic<bool> fermeture_{false};

    // Ce qui a deja ete envoye au fil graphique, pour ne pas recopier deux
    // fois la meme figure.
    std::map<int, std::uint64_t> empreintesEnvoyees_;

    // Releve a la construction, dans le fil graphique.
    QString cheminExecutable_;
    // Le dernier dossier annonce a la fenetre : « cd » dans la console doit
    // remuer le panneau comme le bouton du ruban.
    QString dernierDossier_;

    std::unique_ptr<matlibre::Interpreteur> it_;
    std::unique_ptr<std::streambuf> tampon_;
    // Le meme tampon, dans son type concret : la purge complete n'est pas
    // dans l'interface de std::streambuf.
    std::streambuf* tamponConcret_ = nullptr;
    std::unique_ptr<std::ostream> flux_;
    std::atomic<bool> occupe_{false};
};
