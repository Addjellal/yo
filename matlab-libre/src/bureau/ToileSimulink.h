// ToileSimulink.h — la toile de l'éditeur : on y pose, déplace et câble.
//
// Simulink ne montre pas une image : il montre une feuille sur laquelle on
// travaille. Un bloc se prend et se déplace, un fil se tire d'une sortie
// vers une entrée, la touche « Suppr » enlève ce qui est choisi, et un
// double-clic ouvre les réglages. C'est ce que fait cette toile.
//
// Elle ne modifie rien elle-même. Chaque geste devient une commande sur le
// modèle — ADD_BLOCK, ADD_LINE, SET_PARAM, DELETE_BLOCK, DELETE_LINE — que
// la console exécute. L'espace de travail reste donc l'unique état : ce
// qu'on voit est ce que la variable porte, et une modification à la souris
// se relit au clavier.
//
// La géométrie vient de MATLIBRE_SL_GEOMETRIE, la même que celle dont
// OPEN_SYSTEM tire sa figure : la toile et la figure s'accordent.
#pragma once

#include <QLineEdit>
#include <QMenu>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <QWidget>

#include "Moteur.h"

class ToileSimulink : public QWidget {
    Q_OBJECT
public:
    explicit ToileSimulink(QWidget* parent = nullptr);

    void definirSchema(const SchemaSimulink& schema);
    void vider();
    const QString& modele() const { return modele_; }
    // Le bloc choisi, ou le premier d'entre eux quand il y en a plusieurs.
    QString blocChoisi() const;
    // Tous les blocs choisis, dans l'ordre du modèle.
    QStringList blocsChoisis() const;
    int lienChoisi() const { return lienChoisi_; }
    // Le rectangle qu'occupe un bloc à l'écran, pour qu'un test puisse y
    // viser sans deviner.
    QRectF cadreEcranDe(const QString& nom) const;
    // Où se trouve, à l'écran, le port physique CODE d'un bloc : +i pour
    // LConn i, -i pour RConn i. Un point nul si le bloc ou le port manque.
    QPointF pointPhysiqueEcran(const QString& nom, int code) const;
    // Le nombre d'entrées qu'un type de bloc accepte : c'est ce qui
    // décide du port où un fil se raccroche.
    static int nombreEntrees(const QString& type, const QString& signes);
    // Le rang du lien qui va de SOURCE à CIBLE, ou -1 ; et un point de son
    // tracé à l'écran, le milieu de son plus long segment : de quoi viser
    // un fil, pour un test comme pour une branche.
    int lienEntre(const QString& source, const QString& cible) const;
    QPointF pointSurLien(int lien) const;
    // Les points où un signal se ramifie, en unités du schéma : là où le
    // fil d'une branche quitte celui de la première destination.
    QVector<QPointF> jonctions() const;
    // Le rectangle qu'occupe à l'écran le nom d'un bloc, sous lui ou à côté :
    // un clic dessus le renomme, comme dans Simulink.
    QRectF cadreDuNomEcran(const QString& nom) const;
    // Ouvre le champ où l'on tape le nouveau nom d'un bloc, sur son nom ;
    // Entrée le valide, Échap l'abandonne. Le champ, pour un test.
    void commencerRenommage(const QString& nom);
    QLineEdit* champDeNom() const { return champNom_; }
    // Les annotations (textes libres) et les zones (Area) : leurs numéros,
    // le cadre de l'une à l'écran, celle qui est choisie (0 : aucune), et
    // le champ où l'on retape son texte. De quoi viser juste dans un test.
    QVector<int> numerosAnnotations() const;
    QRectF cadreAnnotationEcran(int id) const;
    int annotationChoisie() const;
    void commencerEdition(int id);
    // La prochaine annotation ou zone qui paraîtra s'ouvrira à la saisie
    // de son texte : on vient d'en demander une vide.
    void attendreTexte();
    // Le rectangle laissé par une sélection tracée, où l'on peut créer une
    // zone ou un sous-système ; vide quand il n'y en a pas. À l'écran.
    QRectF cadreDeSelection() const { return actionCadre_; }

    // Les étiquettes de valeur des fils (Port Value Display) : la valeur de
    // chaque port de sortie, « bloc:numéro », l'instant où elle a été
    // calculée, et si une simulation est en cours. Une étiquette s'ajoute
    // ou s'ôte par signal ; elle ne se range pas dans le modèle.
    void definirValeurs(const QMap<QString, QString>& valeurs, bool simulation, int course,
                        int avancees);
    void basculerEtiquette(int lien);
    QStringList etiquettes() const { return etiquettes_; }
    QString texteEtiquette(const QString& port) const;

    void zoomer(double facteur);
    void ajusterVue();
    double echelle() const { return echelle_; }

    // Le signal que porte un lien : son nom, et s'il est journalisé.
    QString nomDuSignal(int lien) const;
    bool signalJournalise(int lien) const;
    // Le menu du clic droit sur un lien : nommer le signal, le
    // journaliser. Il est rendu plutôt qu'ouvert, pour qu'un test puisse
    // en déclencher les actions.
    QMenu* menuDuLien(int lien, QWidget* parent);
    // Le menu d'un bloc : « Paramètres du bloc… », « Tourner »,
    // « Retourner », « Copier ».
    QMenu* menuDuBloc(int bloc, QWidget* parent);
    // Ce que font ces actions : une commande sur le modèle, par les
    // signaux ci-dessous.
    void nommerSignal(int lien, const QString& nom);
    void journaliserSignal(int lien, bool actif);

signals:
    // Des blocs ont été déplacés : leurs nouvelles places, en unités du
    // schéma. Plusieurs à la fois quand plusieurs sont choisis.
    void blocsDeplaces(const QStringList& noms, const QVector<QRectF>& places);
    // Un fil a été tiré d'une sortie vers une entrée. SORTIE est le port
    // de sortie de la source : un Demux en a plusieurs.
    void lienDemande(const QString& source, const QString& cible, int port, int sortie);
    // Plusieurs fils d'un coup : les blocs choisis reliés au bloc qu'on a
    // désigné par Ctrl+clic, chacun sur la première entrée libre.
    void liensDemandes(const QStringList& sources, const QString& cible,
                       const QVector<int>& ports, const QVector<int>& sorties);
    // « Suppr » sur ce qui est choisi.
    void blocsSupprimes(const QStringList& noms);
    void lienSupprime(const QString& source, const QString& cible, int port, int sortie);
    // Deux ports physiques à relier, ou à délier : « R1/RConn1 », « C1/LConn1 ».
    void connexionDemandee(const QString& a, const QString& b);
    void connexionSupprimee(const QString& a, const QString& b);
    // Un double-clic : on veut régler le bloc — ou, pour un Scope, voir
    // ses courbes.
    void blocOuvert(const QString& nom);
    // Le menu d'un bloc : sa boîte de paramètres, même pour un Scope, que
    // le double-clic ouvre sur ses courbes.
    void parametresDemandes(const QString& nom);
    // Ctrl+M : l'éditeur de masque ; Ctrl+U : sous le masque.
    void masqueDemande(const QString& nom);
    void dessousDemande(const QString& nom);
    // Quelque chose a été lâché sur la toile depuis la bibliothèque.
    void blocDepose(const QPointF& place);
    // Un double-clic sur le fond : l'insertion rapide de Simulink, où l'on
    // tape le nom d'un bloc pour le poser là. PLACE en unités du schéma,
    // ECRAN où ouvrir la liste.
    void insertionRapideDemandee(const QPointF& place, const QPoint& ecran);
    // Le signal qui part de la sortie SORTIE de SOURCE reçoit un nom, ou
    // est journalisé — ce que SIM range dans logsout — ou ne l'est plus.
    void signalNomme(const QString& source, int sortie, const QString& nom);
    void journalisationDemandee(const QString& source, int sortie, bool actif);
    // Ctrl+Z, Ctrl+Y : défaire et refaire.
    void annulationDemandee();
    // Ctrl+R, Ctrl+I : tourner d'un quart dans le sens des aiguilles, ou
    // retourner, les blocs choisis.
    void rotationDemandee(const QStringList& noms);
    void retournementDemande(const QStringList& noms);
    // Ctrl+C, Ctrl+X, Ctrl+V : copier ou couper les blocs choisis, coller
    // ce qu'on a retenu.
    void copieDemandee(const QStringList& noms);
    void coupeDemandee(const QStringList& noms);
    void collageDemande();
    void retablissementDemande();
    // Ctrl+G : les blocs choisis rangés dans un sous-système neuf.
    void sousSystemeDemande(const QStringList& noms);
    // Un bloc renommé en cliquant son nom.
    void renommageDemande(const QString& ancien, const QString& nouveau);
    // Des annotations ou des zones déplacées, avec les blocs qu'une zone
    // emporte : tout part en une commande. Cadres en unités du schéma.
    void annotationsDeplacees(const QVector<int>& ids, const QVector<QRectF>& cadres,
                              const QStringList& blocs, const QVector<QRectF>& places);
    // Une annotation retirée, ou son texte changé.
    void annotationSupprimee(int id);
    void annotationEditee(int id, const QString& texte);
    // Une zone à créer sur ce cadre, en unités du schéma.
    void zoneDemandee(const QRectF& cadre);
    // De quoi renseigner la barre d'état.
    void etatChange(const QString& texte);
    void choixChange();

protected:
    void paintEvent(QPaintEvent* evenement) override;
    void mousePressEvent(QMouseEvent* evenement) override;
    void mouseMoveEvent(QMouseEvent* evenement) override;
    void mouseReleaseEvent(QMouseEvent* evenement) override;
    void mouseDoubleClickEvent(QMouseEvent* evenement) override;
    void keyPressEvent(QKeyEvent* evenement) override;
    void wheelEvent(QWheelEvent* evenement) override;
    void resizeEvent(QResizeEvent* evenement) override;
    void dragEnterEvent(QDragEnterEvent* evenement) override;
    void dropEvent(QDropEvent* evenement) override;
    void contextMenuEvent(QContextMenuEvent* evenement) override;
    bool eventFilter(QObject* objet, QEvent* evenement) override;

private:
    struct BlocToile {
        QString nom, type, etiquette, signes;
        int entrees = -1, sorties = 1;   // -1 : le type en décide
        int physG = 0, physD = 0;        // ports physiques, à gauche et à droite
        QRectF cadre;   // en unités du schéma, l'ordonnée vers le bas
        // Le sens du signal, comme Orientation dans Simulink : 0 vers la
        // droite (entrées à gauche), 1 vers le bas, 2 vers la gauche, 3 vers
        // le haut. Ctrl+R tourne d'un quart, Ctrl+I retourne.
        int orientation = 0;
        bool masque = false;
        IconeBloc icone;   // d'un bloc masqué ; vide : le dessin de son type
    };
    struct ConnexionToile {
        int a = 0, pa = 1, b = 0, pb = 1;
    };
    // Une annotation : un texte posé là, ou une zone qui encadre.
    struct AnnotationToile {
        int id = 0;
        bool zone = false;
        QString texte, alignement;
        QRectF cadre;   // en unités du schéma
    };
    struct LienToile {
        int source = 0, cible = 0, port = 1, sortie = 1;
        bool retour = false;
        QString nom;
        bool journal = false;
    };

    QPointF versEcran(const QPointF& point) const;
    QPointF versSchema(const QPointF& point) const;
    QRectF cadreEcran(const QRectF& cadre) const;
    // Les points du fil LIEN, en unités du schéma.
    QVector<QPointF> traceLien(const LienToile& lien, double basRetour) const;
    int blocSous(const QPointF& ecran) const;
    // Vrai quand ECRAN est près du bord où sortent les signaux du bloc :
    // c'est là qu'on tire un fil.
    bool presDesSorties(int bloc, const QPointF& ecran) const;
    int lienSous(const QPointF& ecran) const;
    int portVise(int bloc, const QPointF& ecran) const;
    int sortieVisee(int bloc, const QPointF& ecran) const;
    int entreesDe(int bloc) const;
    QPointF pointEntree(int bloc, int port) const;
    QPointF pointSortie(int bloc, int sortie = 1) const;
    QPointF pointPhysique(int bloc, int code) const;
    // Le port physique le plus proche d'un point de l'écran, à moins de
    // TOLERANCE pixels : le bloc et le code, ou -1.
    int portPhysiqueSous(const QPointF& ecran, double tolerance, int& code) const;
    int connexionSous(const QPointF& ecran) const;
    QVector<QPointF> traceConnexion(const ConnexionToile& c) const;
    QString nomPortPhysique(int bloc, int code) const;
    void dessinerBloc(QPainter& peintre, const BlocToile& bloc, bool choisi) const;
    void dessinerIcone(QPainter& peintre, const BlocToile& bloc) const;
    void dessinerFil(QPainter& peintre, const LienToile& lien, double basRetour) const;
    void annoncerChoix();
    // Le fil qu'on tirait est lâché en ECRAN : il devient un lien, ou rien.
    void terminerFil(const QPointF& ecran);
    // Une branche commence sur le fil LIEN, au point ECRAN.
    void commencerBranche(int lien, const QPointF& ecran);
    // Ctrl+clic sur CIBLE, d'autres blocs étant choisis : on les y relie.
    void relierAuChoix(int cible);
    double basDesRetours() const;
    QRectF cadreDuNom(int bloc) const;
    int nomSous(const QPointF& ecran) const;
    void validerRenommage();
    // Le port qui produit le signal du lien : « bloc:numéro ».
    QString portDuLien(int lien) const;
    void dessinerEtiquettes(QPainter& peintre, double basRetour) const;
    // Les annotations : où elles sont, ce qu'on y a pris, comment on les
    // peint, et le menu des actions d'une sélection tracée.
    QRectF cadreAnnotation(int k) const;   // à l'écran, texte compris
    QRectF bandeauZone(int k) const;       // le titre d'une zone, à l'écran
    int annotationSous(const QPointF& ecran) const;
    int rangAnnotation(int id) const;
    void dessinerAnnotation(QPainter& peintre, int k) const;
    void prendreAnnotation(int k, const QPointF& ecran, bool seule);
    QMenu* menuDeSelection(QWidget* parent);
    // Une zone sur CADRE (à l'écran) ; elle englobe aussi les blocs choisis.
    void creerZone(const QRectF& cadre);
    // Le champ partagé par le renommage d'un bloc et le texte d'une
    // annotation, créé au premier usage.
    void preparerChamp();

    QString modele_;
    QVector<BlocToile> blocs_;
    QVector<LienToile> liens_;
    QVector<ConnexionToile> connexions_;
    double hauteurType_ = 1.0;

    double echelle_ = 40.0;
    QPointF origine_{0.0, 0.0};   // le point du schéma peint en haut à gauche

    QVector<int> choisis_;    // les blocs choisis, rangs dans blocs_
    int lienChoisi_ = -1;     // lien choisi
    int connexionChoisie_ = -1;   // connexion physique choisie
    int physDepuis_ = -1;     // bloc d'où part la connexion en cours
    int physCode_ = 0;        // et son port physique
    int saisi_ = -1;          // bloc par lequel on tient le lot
    QPointF saisiDepart_;     // là où la souris a pris le bloc, en schéma
    QVector<QRectF> saisiCadres_;   // les cadres au moment de la prise
    // Le rectangle d'élastique, quand on trace une sélection sur le vide.
    bool elastique_ = false;
    QPointF elastiqueDe_, elastiqueA_;
    int filDepuis_ = -1;      // bloc d'où part le fil en cours
    int filSortie_ = 1;       // et le port de sortie qu'on y a pris
    QPointF filVers_;         // le bout libre du fil, à l'écran
    bool deplacementFait_ = false;
    // Une branche : le fil part d'un point d'un fil existant, non du port.
    bool branche_ = false;
    QPointF brancheDepuis_;   // en unités du schéma
    // Le bouton droit pressé sur un fil : on ne sait pas encore s'il
    // ouvrira le menu ou s'il tirera une branche. Le menu attend le
    // relâchement quand Qt l'annonce dès la pression (X11).
    int droitLien_ = -1;
    QPointF droitDepart_;
    bool droitGlisse_ = false;
    bool droitMenuDiffere_ = false;
    bool droitApresBranche_ = false;
    // Le champ du renommage, et le bloc qu'il renomme.
    QLineEdit* champNom_ = nullptr;
    QString renomme_;
    // Les valeurs des ports, et les étiquettes posées sur les fils ; celles
    // qui attendent que la simulation avance pour montrer une valeur.
    QMap<QString, QString> valeurs_;
    bool simulationEnCours_ = false;
    QPair<int, int> etapeValeurs_{0, 0};
    QStringList etiquettes_;
    QStringList sansDonnee_;
    // Les annotations et les zones, celle qui est choisie (rang), et celle
    // dont le champ retape le texte (numéro, 0 : aucune).
    QVector<AnnotationToile> annotations_;
    int annotChoisie_ = -1;
    int annotEditee_ = 0;
    // Une annotation qu'on déplace, et ce qu'une zone emporte avec elle.
    int annotSaisie_ = -1;
    QPointF annotDepart_;
    QVector<int> emporteesAnnot_;      // rangs dans annotations_, la prise en tête
    QVector<QRectF> emporteesCadres_;
    QVector<int> emportesBlocs_;
    QVector<QRectF> emportesCadres_;
    bool annotBougee_ = false;
    // Le cadre d'une sélection tracée, qui reste pour qu'on en fasse une
    // zone ou un sous-système ; et une zone neuve dont on attend le titre.
    QRectF actionCadre_;
    QVector<int> idsAvantZone_;
    bool titreAttendu_ = false;
};
