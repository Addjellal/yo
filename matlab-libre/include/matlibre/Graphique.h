// Graphique.h — figures, axes et tracés.
//
// Le rendu se fait en SVG : un format vectoriel, lisible, qu'aucune
// bibliothèque externe n'est nécessaire pour produire, et que tous les
// navigateurs et éditeurs savent afficher. « print » et « saveas » écrivent
// le fichier ; en session interactive, la figure est aussi écrite dans le
// dossier indiqué par MATLIBRE_FIGURES si la variable existe.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "matlibre/Valeur.h"

namespace matlibre {

class Interpreteur;

enum class GenreTrace {
    Ligne, Barres, Points, Escalier, Tige, Aire, Image, Contour, Surface,
    // Un polygone ferme et rempli : « fill ».
    Polygone,
    // Une droite qui traverse tout l'axe : « xline » et « yline ». Elle
    // suit les bornes au lieu de les imposer, ce qu'aucune serie
    // ordinaire ne sait faire.
    Constante,
    // Un texte pose dans l'axe : « text(x,y,'ici') ». Comme la droite
    // constante, il ne fixe pas les bornes — un mot ne dilate pas le
    // dessin.
    Texte,
    // Une source de lumière (« light », « camlight ») : un enfant de l'axe,
    // comme dans MATLAB, qui ne se dessine pas mais éclaire les surfaces et
    // les patchs. Sa position est en x[0], y[0], z[0].
    Lumiere
};

// Une bulle de données (« datatip », page DataTip de MathWorks) : le
// point de la série qu'elle désigne (DataIndex, compté ici à partir de
// zéro), sa place autour du point (Location), sa police, son interprète,
// Visible. LIGNES : le texte que la fonction UpdateFcn du curseur de
// données a rendu ; vide, la bulle montre X, Y (et Z).
struct BulleDonnees {
    int identifiant = 0;
    std::size_t indice = 0;
    std::string position = "northeast";
    // LocationMode 'manual' : Location a été imposée ; sinon la bulle
    // change de côté pour rester dans l'axe.
    bool positionImposee = false;
    double taillePolice = 10;
    std::string interprete = "tex";
    bool visible = true;
    std::vector<std::string> lignes;
    // SnapToDataVertex 'off' : la bulle est là où l'on a cliqué, entre
    // deux points ; POINT porte alors ses coordonnées.
    bool accrochee = true;
    double point[3] = {0, 0, 0};
    std::string nomPolice = "Helvetica", anglePolice = "normal", etiquette;
    Valeur donneesUtilisateur = Valeur::vide();
};

// Les propriétés que tous les objets d'un axe partagent, et l'axe aussi
// (ObjetsTraces.cpp) : Tag, HandleVisibility, et celles qui se gardent et se
// relisent sans rien changer au dessin (HitTest, ButtonDownFcn, DeleteFcn...),
// rangées par leur nom en minuscules quand un programme les a posées.
struct Communes {
    std::string marque;                      // Tag
    std::string visibilitePoignee = "on";    // HandleVisibility
    std::map<std::string, Valeur> autres;
};

// Ce que la page « Text Properties » règle de l'apparence d'un texte — posé
// par TEXT, titre, étiquette d'un axe, étiquette d'une droite constante —, en
// plus de sa chaîne et de son interprète. Un champ vide ou nul laisse au
// dessin son choix d'office.
struct AspectTexte {
    std::string couleur, police;   // Color, FontName
    std::string graisse;           // FontWeight : 'normal', 'bold'
    bool italique = false;         // FontAngle
    double taille = 0;             // FontSize, en points
    std::string unitesPolice = "points";
    bool angleDonne = false;       // Rotation, en degrés
    double angle = 0;
    char horizontal = 0, vertical = 0;   // comme ALIGNEMENT d'une série
    // Sa boîte : BackgroundColor, EdgeColor, LineStyle, LineWidth et Margin.
    std::string fond = "none", bord = "none", trait = "-";
    double epaisseur = 0.5, marge = 3;
    std::string unites = "data";   // Units : l'unité de sa Position
};

// Une tuile d'une mosaïque (« ax.Layout ») : son numéro et combien de rangées
// et de colonnes elle prend, ou le bord de la grille — « north », « south »,
// « east », « west » —, où le numéro ne compte pas.
struct Tuile {
    int numero = 1;
    int emprise[2] = {1, 1};
    std::string bord;
};

// Le titre ou une étiquette d'un axe, en tant qu'objet.
struct TexteAxe {
    AspectTexte aspect;
    Communes communes;
    bool visible = true;
    Valeur donneesUtilisateur = Valeur::vide();
};

struct Serie {
    Communes communes;
    // Visible : l'objet se dessine. AffectAutoLimits : ses données comptent
    // dans les bornes automatiques.
    bool visible = true;
    bool compteLimites = true;
    // L'objet que rend la fonction de tracé, quand le genre ne le dit pas :
    // une clé de la table de ObjetsTraces.cpp (« errorbar », « quiver »...).
    std::string sorte;
    // Un objet dessiné en plusieurs tracés (« contour », « stem3 ») : le
    // premier porte la poignée, les autres son identifiant ici. Ils partent
    // et se règlent avec lui.
    int maitre = 0;
    // Les propriétés qui n'existent que pour cette sorte d'objet (UData d'un
    // Quiver, Curvature d'un Rectangle...), par leur nom en minuscules.
    std::map<std::string, Valeur> propres;
    // « UserData » : ce que le programme range sur l'objet ([] par défaut).
    Valeur donneesUtilisateur = Valeur::vide();
    // Identifiant stable dans son axe : « h = plot(...) » rend une
    // poignee qui designe la courbe par lui, et non par son rang, ce qui
    // la laisse valide quand une autre courbe est ajoutee ou retiree.
    int identifiant = 0;
    GenreTrace genre = GenreTrace::Ligne;
    // « SeriesIndex » : le rang, compté à partir de un, que la série tient
    // dans l'ordre des couleurs de son axe (ColorOrder). Zéro : sa couleur
    // lui a été donnée, et l'ordre ne la change pas.
    int rangCouleur = 0;
    // Une ligne animée (« animatedline ») : des points s'y ajoutent un à
    // un, et au-delà de POINTSMAX (MaximumNumPoints) les plus vieux tombent.
    bool animee = false;
    double pointsMax = 1000000;
    std::vector<double> x, y, z;
    // Les coordonnees d'origine d'une courbe de l'espace. « plot3 » range
    // dans x et y la projection — c'est elle qu'on dessine, le rendu etant
    // plan —, et garde ici ce qu'on lui a donne, pour que « XData » et
    // « YData » rendent les vraies valeurs et non l'ombre portee.
    std::vector<double> xVraies, yVraies;
    int largeurImage = 0, hauteurImage = 0;
    std::string couleur = "#0072BD";
    // Le contour d'une surface remplie se règle à part : « patch(x,y,c,
    // 'EdgeColor',k) » veut un bord noir sur un fond clair, et sans ce
    // champ la couleur de remplissage servait aussi de contour — un
    // polygone blanc y devenait invisible.
    std::string couleurBord;
    // L'opacité du remplissage. MATLAB remplit opaque ; « FaceAlpha » la
    // baisse quand on veut voir au travers.
    double opacite = 1.0;
    std::string style = "-";
    std::string marqueur;
    std::string etiquette;
    double epaisseur = 1.5;
    // Pour une droite constante : 'x' pour une verticale — « xline » —,
    // 'y' pour une horizontale. La valeur est dans x[0].
    char axeConstante = 'x';
    // Le texte pose le long de la droite, s'il y en a un ; pour une serie
    // « Texte », c'est le texte lui-meme.
    std::string legendeConstante;
    // L'aspect d'un texte posé, ou de l'étiquette d'une droite constante.
    AspectTexte aspect;
    // Une droite constante : la place de son étiquette (« aspect » en dit
    // les alignements), son orientation, et si elle passe sur le reste.
    bool etiquetteHorizontale = false;
    bool auDessus = false;
    // Alignement horizontal d'un texte pose : 'l', 'c' ou 'r' ; vertical :
    // 'm' au milieu (le défaut de MATLAB), 't' en haut, 'c' au sommet des
    // capitales, 'b' en bas, 'l' sur la ligne de base.
    char alignement = 'l';
    char alignementVertical = 'm';
    // Vrai si ses lignes viennent d'une cellule : « String » la rend.
    bool texteEnLignes = false;
    // Marqueurs : la taille en points (6 par défaut, comme MATLAB), la
    // couleur de face (« none » : creux) et celle du bord (vide : celle du
    // trait).
    double tailleMarqueur = 6;
    std::string couleurFaceMarqueur = "none";
    std::string couleurBordMarqueur;
    // Hors de la légende : les niveaux d'un contour après le premier —
    // MATLAB n'y met qu'un objet par appel à « contour ».
    bool horsLegende = false;
    // Des barres d'histogramme : l'axe se gradue normalement, non d'une
    // graduation par barre comme sous BAR — les bords des classes, écrits
    // en pleine précision, se chevauchaient.
    bool histogramme = false;
    // Couleur tirée de la palette : un niveau de contour, un polygone
    // « fill » de couleur numérique. VALEURCOULEUR passe par CLim comme un
    // pixel d'image ; CBAS et CHAUT élargissent la CLim automatique (la
    // plage de Z d'un contour).
    bool couleurIndexee = false;
    double valeurCouleur = 0;
    double cBas = NAN, cHaut = NAN;
    // Une image : en couleurs vraies (z porte trois plans, valeurs dans
    // [0,1]), à indices directs dans la palette (« image »), ou mise à
    // l'échelle par CLim (« imagesc », le défaut). IMAGEENTIERE : en
    // direct, la valeur zéro d'un entier désigne la première couleur.
    bool imageRvb = false;
    bool imageDirecte = false;
    bool imageEntiere = false;
    // La classe de CData, et ce par quoi une image entière en couleurs vraies
    // a été divisée : la propriété rend les valeurs données.
    Classe classeImage = Classe::Double;
    double echelleImage = 1.0;
    // pcolor : X et Y placent les sommets des mailles, non le centre des pixels.
    bool sommetsImage = false;
    // Barres : la largeur, en fraction de l'écart entre deux abscisses
    // (BarWidth, 0,8 comme MATLAB), et le pied de chaque barre — vide : la
    // ligne de base zéro ; rempli : des barres empilées, chacune posée sur
    // la précédente.
    double largeurBarre = 0.8;
    std::vector<double> basesBarres;
    // Ce que l'appel à « bar » a donné : les barres tracées ensemble portent
    // le même lot (l'identifiant de la première), et disposerBarres en tire
    // x, y, largeurBarre et basesBarres. xVraies et yVraies gardent XData et
    // YData. PIED : la ligne de base (BaseValue), des aires et des tiges
    // aussi. COUCHEES : barres horizontales, x se lit sur l'axe des y.
    int lotBarres = 0;
    double largeurVoulue = 0.8;
    // Un histogramme aux faces vides, un autre dont le bord a sa couleur.
    bool facesVides = false, bordImpose = false;
    double pied = 0;
    bool empilees = false;
    bool couchees = false;
    // Un histogramme : les bords de ses classes, un de plus que de barres,
    // et DisplayStyle 'stairs', le seul contour.
    std::vector<double> bordsClasses;
    bool contourSeul = false;
    // Les barres d'erreur d'un « errorbar » : ce qui descend, monte, va à
    // gauche et va à droite de chaque point (vide : rien), et la longueur
    // de leur trait de bout, en points.
    std::vector<double> ecarts[4];
    double tailleCapuchon = 6;
    // Un nuage de points (« scatter ») : l'aire de chaque marqueur en
    // points carrés (vide : celle de tailleMarqueur), la couleur de chaque
    // point — une valeur que la palette met à l'échelle par CLim, ou une
    // couleur propre —, et « 'filled' », qui remplit les marqueurs de leur
    // couleur au lieu de les laisser creux.
    std::vector<double> airesPoints;
    std::vector<double> valeursCouleurPoints;
    std::vector<std::string> couleursPoints;
    bool pointsRemplis = false;
    // Une surface (« surf », « mesh ») est une grille de LIGNESGRILLE x
    // COLONNESGRILLE sommets : x, y et z rangés par colonnes, la couleur de
    // chaque sommet dans valeursCouleurPoints (Z par défaut). Un polygone
    // peut porter plusieurs faces, séparées par des NaN, et une couleur par
    // face dans valeursCouleurPoints ou couleursPoints.
    int lignesGrille = 0, colonnesGrille = 0;
    // Le rendu des faces et des arêtes d'une surface ou d'un polygone à
    // couleurs : « flat » (une couleur par maille ou par face), « interp »
    // (la moyenne de ses sommets), « none », ou une couleur. « surf » :
    // faces « flat », arêtes noires ; « mesh » : faces blanches, arêtes
    // « flat ».
    std::string modeFaces = "flat";
    std::string modeAretes = "#000000";
    // L'interprète d'un texte posé (« Interpreter ») : 'tex', 'none',
    // 'latex'.
    std::string interprete = "tex";
    // Sous « yyaxis », le côté de la série : 0 à gauche, 1 à droite.
    int cote = 0;
    // L'éclairage d'une surface ou d'un patch (pages Surface Properties et
    // Patch Properties de MathWorks) : FaceLighting ('flat', 'gouraud',
    // 'none'), EdgeLighting, BackFaceLighting ('reverselit', 'unlit',
    // 'lit'), les forces ambiante, diffuse et spéculaire, l'exposant et la
    // couleur de la tache (SpecularColorReflectance). Valeurs par défaut de
    // ces pages.
    std::string eclairageFaces = "flat";
    std::string eclairageAretes = "none";
    std::string eclairageDos = "reverselit";
    double forceAmbiante = 0.3, forceDiffuse = 0.6, forceSpeculaire = 0.9;
    double exposantSpeculaire = 10, reflexionSpeculaire = 1;
    // VertexNormals imposées (VertexNormalsMode 'manual') : trois plans,
    // x, y puis z, d'une valeur par sommet, en coordonnées des données.
    // Vides : calculées.
    std::vector<double> normalesSommets;
    // Un patch décrit par Faces et Vertices : pour chaque point de x, le
    // numéro (base 1) de son sommet dans Vertices, NaN entre deux faces ;
    // le nombre de lignes de Vertices ; et les VertexNormals imposées telles
    // que données, une ligne par sommet. Vides pour un patch donné par X, Y.
    std::vector<double> numerosSommets;
    std::size_t nombreSommets = 0;
    std::vector<double> normalesParSommet;
    // Un patch dont la couleur est donnée par sommet : la valeur de chaque
    // sommet, rangée comme x (un NaN entre deux faces). « interp » en fait
    // un dégradé.
    std::vector<double> valeursSommets;
    // Une lumière : sa couleur, son genre (« local » : un point ;
    // sinon à l'infini, dans la direction de sa position).
    double couleurLumiere[3] = {1, 1, 1};
    bool lumiereLocale = false;
    // Les bulles de données (« datatip ») posées sur la série : ses
    // enfants dans MATLAB, qui disparaissent avec elle.
    std::vector<BulleDonnees> bulles;
    int prochaineBulle = 1;
};

// Vrai si la série a une troisième coordonnée à projeter : une surface,
// ou une courbe, un nuage, un polygone ou un texte qui porte un z par
// point. (Le z d'une image est la valeur de ses pixels, non une
// coordonnée.)
bool serieEspace(const Serie& s);

// Les graduations d'un axe et leurs étiquettes. Imposées (« XTickMode » ou
// « XTickLabelMode » à 'manual'), ce sont PLACES et TEXTES, vides pour n'en
// montrer aucune ; sinon l'axe les choisit.
struct Graduations {
    std::vector<double> places;
    std::vector<std::string> textes;
    bool placesImposees = false, textesImposes = false;
};

struct Axes {
    Communes communes;
    // « UserData » : ce que le programme range sur l'objet ([] par défaut).
    Valeur donneesUtilisateur = Valeur::vide();
    // Identifiant stable dans sa figure : les poignees designent un axe par
    // lui, et non par son rang, ce qui les laisse valides quand « subplot »
    // en efface un autre.
    int identifiant = 0;
    // Un axe créé par « uiaxes » : un composant de même identifiant (genre
    // AppAxes) dit où il est, et sa classe est matlab.ui.control.UIAxes.
    bool application = false;
    std::vector<Serie> series;
    // Compteur des identifiants de courbes de cet axe.
    int prochaineSerie = 0;
    std::string titre, etiquetteX, etiquetteY, etiquetteZ;
    std::string sousTitre;   // « subtitle », sous le titre
    // TitleHorizontalAlignment : 'c', 'l' ou 'r', le long de la boîte, pour
    // le titre et le sous-titre.
    char alignementTitre = 'c';
    bool grille = false;
    // « NextPlot » : TENIR, c'est 'add' (« hold on ») ; sinon SUITETRACE dit
    // ce que fait le tracé suivant — 'replace', le défaut, 'replaceall' ou
    // 'replacechildren', le défaut d'un « uiaxes ».
    bool tenir = false;
    std::string suiteTrace = "replace";
    bool logX = false, logY = false;
    bool limitesManuellesX = false, limitesManuellesY = false;
    double xmin = 0, xmax = 1, ymin = 0, ymax = 1;
    std::vector<std::string> legende;
    bool legendeVisible = false;
    int rangee = 1, colonne = 1, position = 1;  // découpage subplot
    // « subplot(2,2,[1 2]) » : la case va de « position » à « positionFin ».
    // Zéro veut dire une seule case.
    int positionFin = 0;
    // Le panneau, le groupe ou l'onglet qui porte l'axe ; zéro, la figure.
    int conteneur = 0;
    // La mosaïque (« tiledlayout ») qui le range, zéro s'il n'y en a pas, et
    // la tuile qu'il y prend : c'est elle qui donne alors sa place. La barre
    // de couleurs et la légende posées en 'layout' ont la leur.
    int mosaique = 0;
    Tuile tuile, tuileBarre, tuileLegende;
    // Une mosaïque, ou le titre commun que pose « sgtitle » : un cadre qui a
    // d'un axe la place et les textes, et rien d'autre.
    bool cadre = false;
    // Position imposée, en fractions du conteneur, l'origine en bas à
    // gauche. Sans elle, la case du découpage donne la place. Elle est celle
    // de la boîte du tracé (« axes('Position',[g b l h]) »,
    // PositionConstraint 'innerposition') si BOITEIMPOSEE, sinon celle du
    // contour, textes compris (« OuterPosition ») ; MARGES mènent de l'un à
    // l'autre, en fractions du contour : gauche, bas, droite, haut.
    // UNITES : celle où Position se lit et s'écrit (« Units »).
    std::string unites = "normalized";
    bool positionManuelle = false;
    bool boiteImposee = false;
    double posGauche = 0, posBas = 0, posLargeur = 1, posHauteur = 1;
    double marges[4] = {0.13, 0.11, 0.095, 0.075};
    // La taille du conteneur où ses fractions se comptent, gardée tant que ce
    // conteneur est réduit à rien ; zéro sinon.
    double tailleRetenue[2] = {0, 0};
    Graduations graduationsX, graduationsY, graduationsZ;
    bool boite = true;
    std::string fond = "#FFFFFF";   // Color, ou « none »
    double taillePolice = 10;
    // Le titre et les étiquettes, sous les noms de INTERPRETES.
    std::map<std::string, TexteAxe> textes;
    // « axis equal » / « axis square » / « axis off ». MATLAB : equal
    // donne la meme echelle aux deux axes — un cercle est rond —, square
    // rend la boite carree, off cache le cadre, les graduations et les
    // etiquettes sans toucher aux courbes.
    // « daspect » et « pbaspect » le règlent plus finement : equal est
    // DataAspectRatio = [1 1 1], square est PlotBoxAspectRatio = [1 1 1].
    bool donneesManuelles = false, boiteManuelle = false;
    double rapportDonnees[3] = {1, 1, 1};
    double rapportBoite[3] = {1, 1, 1};
    void proportionner(bool donnees, bool boite) {
        donneesManuelles = donnees;
        boiteManuelle = boite;
        for (int k = 0; k < 3; ++k) rapportDonnees[k] = rapportBoite[k] = 1;
    }
    // Sens des axes : « axis ij » et « set(gca,'YDir','reverse') » font
    // descendre les ordonnees, ce qu'attend toute image affichee par
    // « imagesc » — la ligne 1 en haut.
    bool xInverse = false, yInverse = false;
    bool axesVisibles = true;
    // L'ordre des couleurs des courbes (« colororder », ColorOrder), m
    // lignes de trois valeurs rangées ligne par ligne ; vide, l'ordre par
    // défaut. L'axe naît avec celui de sa figure. RANGCOULEURIMPOSE : la
    // prochaine couleur quand le programme a écrit ColorOrderIndex ; zéro
    // laisse compter les séries.
    std::vector<double> ordreCouleurs;
    int rangCouleurImpose = 0;
    // La palette de l'axe (m lignes de trois valeurs dans [0,1], rangées
    // ligne par ligne) : « colormap(ax, gray) » et « imshow » la posent.
    // Vide, c'est celle de la figure.
    std::vector<double> palette;
    // Les bornes de couleur : « clim([a b]) ». Sans elles, l'étendue des
    // données mises à l'échelle.
    bool climManuelle = false;
    double cmin = 0, cmax = 1;
    // « colorbar » : la barre des couleurs, sa position (« Location » de
    // MATLAB, en minuscules : « eastoutside » par défaut, « southoutside »,
    // « east » dans la boîte…), son étiquette (« cb.Label.String »), ses
    // graduations et leurs textes, s'ils sont imposés.
    bool barreCouleurs = false;
    std::string positionBarre = "eastoutside";
    std::string etiquetteBarre;
    std::vector<double> ticksBarre;
    std::vector<std::string> etiquettesTicksBarre;
    // L'inclinaison des étiquettes de graduation, en degrés dans le sens
    // trigonométrique : « xtickangle(45) », « XTickLabelRotation ».
    double angleTicksX = 0, angleTicksY = 0, angleTicksZ = 0;
    // La vue (« view ») : azimut et élévation, en degrés. (0, 90), la vue
    // de dessus, est celle d'un tracé plan ; « surf », « plot3 »… posent
    // (-37,5, 30), la vue par défaut de MATLAB en trois dimensions. La
    // troisième dimension a ses bornes, ses graduations et leurs textes.
    double azimut = 0, elevation = 90;
    // L'interprète de chaque texte de l'axe (« Interpreter » de MATLAB) :
    // « title », « xlabel », « ylabel », « zlabel », « legend »,
    // « colorbarlabel » et « ticks » (« TickLabelInterpreter »). Absent :
    // 'tex', le défaut de MATLAB.
    std::map<std::string, std::string> interpretes;
    // Ceux de ces textes que le programme a donnés en cellule, une ligne par
    // élément : « String » rend une cellule. Leurs lignes sont séparées par
    // un saut de ligne.
    std::map<std::string, bool> enLignes;
    // « yyaxis » : un second axe des ordonnées, à droite. Chaque série
    // porte son côté ; le côté actif reçoit les tracés, ylim, ylabel et
    // yticks. La droite a ses bornes, ses graduations et son étiquette.
    bool deuxOrdonnees = false;
    int coteActif = 0;
    bool limitesManuellesYDroite = false;
    double yminDroite = 0, ymaxDroite = 1;
    bool logYDroite = false;
    Graduations graduationsYDroite;
    std::string etiquetteYDroite;
    bool limitesManuellesZ = false;
    double zmin = 0, zmax = 1;
    // La légende : sa position (« Location » de MATLAB, en minuscules), son
    // orientation, son cadre, et les courbes qu'elle nomme quand
    // « legend(h, ...) » les désigne (vide : toutes).
    std::string positionLegende = "northeast";
    bool legendeHorizontale = false;
    bool boiteLegende = true;
    std::vector<int> seriesLegende;
    // AmbientLightColor : la lumière sans direction, qui ne paraît que si
    // une lumière visible est dans l'axe (page Axes Properties).
    double couleurAmbiante[3] = {1, 1, 1};
};

// Une disposition en tuiles (« t = tiledlayout(...) »). Elle a la place et les
// textes d'un axe ; les axes et les mosaïques qu'elle range la nomment par
// MOSAIQUE.
struct Mosaique : Axes {
    // La grille donnée (« tiledlayout(m,n) »), qui ne vaut que pour
    // l'arrangement 'fixed' : 'flow', 'vertical' et 'horizontal' la déduisent
    // de ce qu'ils portent (grilleMosaique).
    int lignes = 1, colonnes = 1;
    std::string arrangement = "fixed";       // TileArrangement
    std::string espacement = "loose";        // TileSpacing
    std::string marge = "loose";             // Padding
    bool parColonnes = false;                // TileIndexing 'columnmajor'
    // L'ordre qu'on a donné à ses enfants (Children), le premier dessus.
    std::vector<int> ordre;
    // La grille que GridSizeChangedFcn a vue la dernière.
    int grilleVue[2] = {1, 1};
};

struct Figure;
// La place d'un axe (PlaceAxes.cpp) avant que ses textes ne la resserrent :
// la boîte du tracé et le contour, chacun [gauche bas largeur hauteur] en
// fractions du conteneur. Sans position imposée, c'est la case du découpage
// subplot, ce qui laisse coexister dans une même figure des découpages
// différents : « subplot(2,2,1) » puis « subplot(2,1,2) » ne se déplacent
// pas l'un l'autre, comme dans MATLAB.
void placeDemandee(const Axes& a, double boite[4], double contour[4]);
// Le rectangle [gauche haut largeur hauteur] où le conteneur d'un axe pose
// ses enfants, en pixels d'une figure de LARGEUR sur HAUTEUR, l'origine en
// haut ; faux s'il ne se voit pas.
bool conteneurAxe(const Figure& f, const Axes& a, double largeur, double hauteur,
                  double zone[4]);

// Les mosaïques (PlaceMosaiques.cpp). CADREDE : l'axe, la mosaïque ou le titre
// commun de ce numéro, ou rien ; MOSAIQUEDE : la mosaïque seule ; TITRECOMMUN :
// celui du conteneur.
std::shared_ptr<Axes> cadreDe(const Figure& f, int identifiant);
std::shared_ptr<Mosaique> mosaiqueDe(const Figure& f, int identifiant);
std::shared_ptr<Axes> titreCommun(const Figure& f, int conteneur);
// Les axes de la figure, ses mosaïques et ses titres communs.
std::vector<std::shared_ptr<Axes>> tousLesCadres(const Figure& f);
// Ne garde de la figure que l'axe, ou la mosaïque et ce qu'elle porte, à la
// place qu'il avait ; faux s'il n'y est pas.
bool isolerCadre(Figure& f, int identifiant);
// Sort un axe de la sienne : sa barre de couleurs et sa légende, si elles y
// avaient leur tuile, reviennent à leur place d'office.
void quitterMosaique(Axes& a);
// Ne garde des mosaïques et des titres communs que ceux du conteneur donné,
// comptés depuis ses bords, et donne sa taille à la figure : pour la vue du
// bureau qui ne montre que lui. À appeler avant d'ôter ses contrôles.
void garderCadresDe(Figure& f, int conteneur);
// Ce que ses tuiles portent : un axe, une mosaïque, ou la barre de couleurs
// ou la légende d'un axe, dont IDENTIFIANT est alors le numéro.
struct ElementMosaique {
    enum class Sorte { Axe, Mosaique, Barre, Legende } sorte = Sorte::Axe;
    int identifiant = 0;
    Tuile tuile;
};
std::vector<ElementMosaique> elementsMosaique(const Figure& f, int mosaique);
// Sa grille, [rangées, colonnes] : celle qu'on lui a donnée, ou celle que
// demande ce qu'elle porte (GridSize).
std::array<int, 2> grilleMosaique(const Figure& f, const Mosaique& m);
// La première tuile vide où tiennent les rangées et les colonnes d'EMPRISE,
// zéro s'il n'y en a pas ; un arrangement qui n'est pas fixe s'agrandit.
int tuileLibre(const Figure& f, const Mosaique& m, const int emprise[2]);
// Vrai si la tuile T tient dans la grille.
bool tuileDansGrille(const Mosaique& m, const Tuile& t, const std::array<int, 2>& grille);
// Vrai si les deux tuiles ont une case commune dans cette grille.
bool tuilesSeTouchent(const Mosaique& m, const Tuile& a, const Tuile& b,
                      const std::array<int, 2>& grille);

// Les bornes d'un axe : celles qu'on a fixées, ou celles des données.
// C'est ce que rend « xlim » sans argument, et ce que lit « get(gca,
// 'XLim') » — les deux doivent dire la même chose.
void limitesAxe(const Axes& a, double& xmin, double& xmax, double& ymin, double& ymax);
// L'étendue des données d'un axe, sans arrondi ni limite imposée : ce que
// « axis tight » et « axis image » serrent.
void etendueDonnees(const Axes& a, double& xmin, double& xmax, double& ymin, double& ymax);
// Les bornes de l'axe des ordonnées de droite (« yyaxis right ») : celles
// qu'on a fixées, ou l'étendue des séries de droite, arrondie.
void limitesAxeDroite(const Axes& a, double& ymin, double& ymax);
// La couleur d'un côté sous « yyaxis » : la première couleur de MATLAB à
// gauche, la deuxième à droite. Les courbes et l'axe de ce côté la
// prennent.
std::string couleurCote(const Axes& a, int cote);
// L'opacité du bord d'un tracé (« EdgeAlpha »).
double opaciteBord(const Serie& s);
// L'ordre des couleurs (CouleursOrdre.cpp) : la palette par défaut, la
// couleur d'un rang compté à partir de zéro — l'ordre reprend au début
// quand il est épuisé —, et le rang de la prochaine série de l'axe.
const std::vector<double>& ordreCouleursParDefaut();
std::string couleurOrdre(const Axes& a, std::size_t rang);
std::size_t rangCouleurSuivant(const Axes& a);
// Donne à la série la prochaine couleur de l'axe où elle va entrer.
void couleurAutomatique(Axes& a, Serie& s);
// Pose l'ordre d'un axe, et recolore les séries qui en suivent un.
void poserOrdreCouleurs(Axes& a, const std::vector<double>& ordre);
// Un ordre écrit comme MATLAB l'accepte : matrice de triplets, noms de
// couleurs, codes hexadécimaux, ou nom de palette.
std::vector<double> ordreCouleursDepuis(const Valeur& v);
Valeur ordreCouleursEnValeur(const std::vector<double>& ordre);
// Les bornes de la troisième dimension : celles qu'on a fixées (« zlim »),
// ou l'étendue des z des séries de l'espace, arrondie aux graduations.
void limitesAxeZ(const Axes& a, double& zmin, double& zmax);
// L'interprète d'un texte de l'axe : 'tex', 'none' ou 'latex'.
const std::string& interpreteDe(const Axes& a, const std::string& cible);
// Le titre ou l'étiquette CIBLE d'un axe : sa chaîne, et le reste.
std::string& chaineTexteAxe(Axes& a, const std::string& cible);
const TexteAxe& texteAxeDe(const Axes& a, const std::string& cible);
// Les normales d'une surface en chaque sommet (Facettes.cpp), unitaires,
// rangées comme VertexNormals (m×n×3, par colonnes) : celles de la grille
// dont chaque coordonnée est multipliée par E (1 : les données mêmes).
void normalesSurface(const Serie& s, const double e[3], std::vector<double>& n);
// Celles d'un patch : une par face (méthode de Newell), trois valeurs à la
// suite, et une par sommet (la somme des faces qui le partagent), rangée
// comme x.
void normalesPolygone(const Serie& s, const double e[3], std::vector<double>& faces,
                      std::vector<double>& sommets);
// Vrai si l'axe se dessine en perspective : une vue autre que celle de
// dessus. La vue de dessus est le tracé plan ordinaire.
bool vueEspace(const Axes& a);

// Vrai si les deux axes, posés hors d'une mosaïque, se recouvrent. MATLAB
// efface les axes qu'une nouvelle case recouvre : « subplot(2,1,1) » après
// « subplot(2,2,1) » remplace bien les deux cases du haut.
bool axesSeRecouvrent(const Axes& a, const Axes& b);
// Vrai si leurs boîtes sont au même endroit du même conteneur.
bool memePlace(const Axes& a, const Axes& b);

// Graduations d'un axe. En échelle linéaire, un pas de 1, 2 ou 5 fois une
// puissance de dix ; en échelle logarithmique, les décades — 0,01, 0,1, 1,
// 10 —, avec un repli sur les 1-2-5 de la décade quand l'intervalle en
// couvre moins d'une. C'est ce que montre MATLAB.
std::vector<double> graduationsAxe(double bas, double haut, int cible, bool log);

// La couleur d'une valeur normalisee dans [0,1], suivant la carte des
// couleurs employee par « imagesc » et « surf ». Les deux rendus — le SVG
// et la fenetre — passent par la, faute de quoi la meme figure sortait
// bleue d'un cote et verte de l'autre.
void couleurCarte(double t, int& r, int& v, int& b);

// Bornes d'un axe logarithmique : les valeurs nulles ou négatives n'y ont
// pas de place. Rend faux si aucune donnée ne peut être portée.
bool bornesLog(double& bas, double& haut);

// Les graduations d'un axe (« x », « y », « z », ou « d » pour les ordonnées
// de droite) telles que le tracé les montre entre BAS et HAUT : celles qu'on a imposées ; sinon, sous des
// barres, une par barre tant qu'elles sont peu nombreuses — c'est ce que
// fait MATLAB, et ce qui met « xticklabels » sous les bonnes barres — ;
// sinon des graduations rondes. « xticks » et « get(ax,'XTick') » rendent
// les mêmes.
std::vector<double> graduationsEffectives(const Axes& a, char axe, double bas, double haut,
                                          bool log);
// Les mêmes, entre les bornes et à l'échelle où l'axe est.
std::vector<double> graduationsMontrees(const Axes& a, char axe);
const Graduations& graduationsDe(const Axes& a, char axe);
// L'étiquette imposée de la graduation de rang K : les textes se répètent
// quand ils manquent.
std::string texteImpose(const Graduations& g, std::size_t k);
// Les étiquettes montrées, imposées ou non ; « 10^{3} » sous une échelle
// logarithmique.
std::vector<std::string> etiquettesMontrees(const Axes& a, char axe);

// Applique « axis equal » et « axis square » : ajuste la boite en pixels
// et les bornes pour tenir les proportions demandees. Les deux rendus —
// le SVG et le bureau — passent par la, pour donner la meme image.
// Les demi-longueurs de la boîte en trois dimensions, la plus grande à 0.5.
void demiBoite(const Axes& a, const double etendues[3], double demi[3]);
void appliquerProportions(const Axes& a, int& gauche, int& droite, int& haut, int& bas,
                          double& xmin, double& xmax, double& ymin, double& ymax);

// Le genre d'un objet d'interface posé dans une figure : le Style d'un
// « uicontrol », ou l'un des deux conteneurs, « uipanel » et
// « uibuttongroup ».
//
// Puis les composants d'une application (« uifigure ») : ceux que créent
// uibutton, uilabel, uieditfield... Leur code est dans ComposantsApp.cpp.
enum class GenreControle {
    Bouton, Bascule, Radio, Case, Saisie, Texte, Curseur, Liste, Menu, Cadre,
    Panneau, GroupeBoutons,
    AppBouton, AppBascule, AppEtiquette, AppSaisie, AppNombre, AppCase,
    AppDeroulante, AppListe, AppCurseur, AppToupie, AppZoneTexte,
    AppInterrupteur, AppRadio, AppBoutonBascule, AppGrille, AppOnglets,
    AppOnglet, AppAxes, AppJauge, AppVoyant, AppTableau, AppArbre, AppNoeud,
    AppDate, AppMolette, AppSelecteur, AppMenu, AppContexte, AppImage, AppLien,
    AppBarre, AppOutil, AppOutilBascule, AppDialogue, AppCouleur
};

// Une ligne ou une colonne d'un « uigridlayout » : une part de la place
// libre ('x'), un nombre de pixels ('p'), ou la taille du contenu ('f').
struct PisteGrille {
    char genre = 'x';
    double valeur = 1;
};

// Ce que les composants d'une application ajoutent à un contrôle. Rien que
// des données simples, comme Controle.
// Un style d'« uistyle » : une propriété vide laisse l'aspect du composant.
struct StyleApp {
    std::string fond, texte;          // '#RRGGBB'
    std::string police, graisse, angle, alignement, coupe, interprete, icone, placeIcone;
};

// Un style posé par « addStyle » sur une partie d'un composant : table, row,
// column, cell (la ligne et la colonne de chaque case), tree, node, subtree
// (les identifiants des nœuds), level, listbox, dropdown, item.
struct StylePose {
    std::string cible;
    std::vector<int> indices;
    StyleApp style;
};

// Une colonne d'« uitable » : ce que ColumnFormat, ColumnEditable et
// ColumnWidth en disent.
struct ColonneTableau {
    // '' (selon la donnée), char, logical, numeric, popup, ou un nom que
    // « format » accepte.
    std::string format;
    std::vector<std::string> choix;   // les éléments d'un menu
    bool modifiable = false;
    bool triable = false;   // ColumnSortable, et des données d'une seule sorte
    // Triée, puis corrigée en données de deux sortes : ses flèches restent,
    // et ne font plus que rendre l'ordre de Data.
    bool melangee = false;
    // 'a' (auto), 'f' (fit), 'x' (une part de la place libre), 'p' (pixels).
    char largeur = 'a';
    double taille = 0;
};

// Où en est un conteneur qui défile : « Scrollable » et le coin inférieur
// gauche de ce qu'on voit, en pixels depuis le sien ; Y infini, le haut de ce
// qu'il porte.
struct EtatDefilement {
    bool permis = false;
    double x = 0, y = INFINITY;
    // « scroll » l'augmente : le bureau obéit alors une fois.
    unsigned commande = 0;
    // Ce que les derniers « scroll » demandent à un texte, une liste, un
    // arbre ou un tableau, le dernier portant le numéro COMMANDE : un bord
    // ('t', 'b', 'l', 'r'), ou la ligne (le nœud) et la colonne à montrer.
    struct Ordre {
        char bord = 0;
        int ligne = 0, colonne = 0;
    };
    std::vector<Ordre> ordres;
};

// Les pixels d'une image donnée par un tableau, ligne après ligne du haut
// vers le bas : rouge, vert, bleu, opacité.
struct PixelsApp {
    int largeur = 0, hauteur = 0;
    std::vector<unsigned char> rvba;
};

struct DonneesApp {
    EtatDefilement defilement;
    std::string alignementVertical = "center";
    bool retourLigne = false;       // WordWrap
    bool editable = true;           // Editable
    bool multiple = false;          // Multiselect
    std::string indication;         // Placeholder
    bool antihoraire = false;       // ScaleDirection 'counterclockwise'
    std::string interprete = "none";   // Interpreter : none, tex, latex, html
    bool secret = false;            // InputType 'password'
    // Une liste déroulante Editable dont Value n'est pas dans Items.
    bool saisieLibre = false;
    std::string texteLibre;
    // Le nombre d'éléments présentés, ou -1 : tous (ItemsData plus court).
    int presents = -1;
    // Un champ numérique, une toupie : le nombre écrit selon
    // ValueDisplayFormat est dans « chaine ».
    std::string format = "%11.4g";
    bool arrondi = false, videPermis = false;
    bool basInclus = true, hautInclus = true;
    double pas = 1;                 // Step
    bool pasManuel = false;
    double caracteres[2] = {0, 0};  // CharacterLimits ; [1] nul : sans fin
    std::string orientation = "horizontal";
    // « uiswitch » : slider, rocker, toggle ; « uigauge » : circular,
    // linear, ninetydegree, semicircular.
    std::string variante;
    std::vector<double> graduations, petitesGraduations;
    std::vector<std::string> etiquettesGraduations;
    bool graduationsManuelles = false, petitesManuelles = false,
         etiquettesManuelles = false;
    // Les bandes de couleur d'une jauge : des '#RRGGBB' et leurs bornes, deux
    // par bande.
    std::vector<std::string> couleursEchelle;
    std::vector<double> bornesCouleurs;
    std::string couleur;            // Color d'un voyant, VisitedColor d'un lien
    // « uiimage », « uihyperlink » : URL, AltText, ScaleMethod, et si le lien
    // a été suivi. Le fichier de l'image est dans ICONE, ou ses pixels ici.
    std::string adresse, description, miseEchelle = "fit";
    bool suivi = false;
    std::shared_ptr<const PixelsApp> pixels;
    // Un « uigridlayout ».
    std::vector<PisteGrille> lignes, colonnes;
    double espaceLignes = 10, espaceColonnes = 10;
    double marges[4] = {10, 10, 10, 10};   // gauche bas droite haut
    // Layout.Row et Layout.Column : première et dernière case, 0 sans.
    int rangee[2] = {0, 0}, colonne[2] = {0, 0};
    std::string placeOnglets = "top";      // TabLocation
    // Un « uitable » : ses cases, colonne après colonne, dans « chaine ».
    int lignesTableau = 0, colonnesTableau = 0;
    std::vector<std::string> nomsColonnes, nomsLignes;
    // L'aspect de chaque case, dans le même ordre : 't' un texte à gauche,
    // 'n' un nombre à droite, 'o' une case à cocher vide et 'x' pleine, 'f'
    // un texte que l'utilisateur ne peut pas corriger.
    std::string sortesCases;
    std::vector<ColonneTableau> colonnesTableur;
    bool sansNomsColonnes = false, sansNomsLignes = false;
    // SelectionType : cell, row, column. Le choix est dans « valeur » : des
    // numéros, ou la ligne et la colonne de chaque case.
    std::string typeSelection = "cell";
    bool rayures = true;                 // RowStriping
    // Ce que l'utilisateur a trié et déplacé : pour chaque ligne et chaque
    // colonne de l'écran, son rang dans Data ; vides, l'ordre de Data.
    std::vector<int> ordreLignes, ordreColonnes;
    int colonneTriee = 0;                // son rang dans Data, 0 sans tri
    bool triDescendant = false;
    bool deplacable = false;             // ColumnRearrangeable
    std::vector<std::string> fondsLignes;   // BackgroundColor, en '#RRGGBB'
    // Les styles d'un tableau, d'un arbre ou d'une liste, dans l'ordre où ils
    // ont été posés : le dernier l'emporte.
    std::vector<StylePose> styles;
    // Un « uidatepicker » : les dates (en jours de datenum) et les jours de la
    // semaine (1 : dimanche) qu'on ne peut pas choisir.
    std::vector<double> datesExclues;
    std::vector<int> joursExclus;
    // Un nœud d'« uitree » : son rang parmi ses frères, s'il montre les siens,
    // et sa case (0, 1 quand une partie de ses enfants est cochée, 2). Les
    // nœuds choisis sont dans « valeur » de l'arbre, par leur identifiant.
    int rang = 0;
    bool deplie = false;
    int coche = 0;
    bool suppression = false;       // le nœud s'en va, avec les siens
    // Un « uimenu », un outil d'« uitoolbar » : son rang parmi ses frères est
    // dans RANG ; Checked d'un menu dans COCHE. Un « uicontextmenu » : RANG compte ses ouvertures, VISIBLE dit
    // s'il est ouvert, et POSITION où, dans la figure.
    std::string raccourci;          // Accelerator
    bool separateur = false;        // Separator
    bool rappelPose = false;        // MenuSelectedFcn n'est pas vide
    // Un contrôle quelconque : un clic droit ouvre son ContextMenu.
    bool menuContexte = false;
    // Une boîte d'uialert ou d'uiconfirm : ses boutons sont dans « chaine »,
    // son titre dans « titre », son message ici.
    std::vector<std::string> message;
    int boutonDefaut = 1, boutonAnnuler = 1;
    bool modale = true;
    // Celle d'uiprogressdlg : sa fraction est dans « valeur », CancelText dans
    // « chaine ». Cancelable, CancelRequested, Indeterminate, ShowPercentage.
    bool annulable = false, annulation = false, indetermine = false, pourcentage = false;
};

// Un uicontrol, un uipanel ou un uibuttongroup. Rien que des données
// simples : la copie que le bureau peint ne porte aucune Valeur — les
// rappels et UserData restent dans le fil de calcul (ValeursInterface,
// Controles.h).
struct Controle {
    // Tiré du même compteur que les axes : l'ordre des identifiants est
    // l'ordre de création, donc celui de l'empilement de MATLAB.
    int identifiant = 0;
    // 0 : la figure ; sinon l'identifiant d'un panneau ou d'un groupe.
    int parent = 0;
    GenreControle genre = GenreControle::Bouton;
    // « String », une entrée par ligne (les éléments d'une liste).
    std::vector<std::string> chaine;
    // « Value » : un nombre, ou les indices choisis d'une liste multiple.
    std::vector<double> valeur{0.0};
    double minimum = 0, maximum = 1;
    // [gauche bas largeur hauteur] dans les unités du contrôle, l'origine
    // en bas à gauche de la zone intérieure du parent, comme MATLAB.
    double position[4] = {20, 20, 60, 20};
    std::string unites = "pixels";
    // « Enable » : on, off ou inactive.
    std::string actif = "on";
    bool visible = true;
    std::string etiquette;     // Tag
    std::string titre;         // Title d'un conteneur
    std::string couleurFond, couleurTexte;   // '#RRGGBB' ; vide : défaut
    double taillePolice = 8;   // en points
    std::string graisse = "normal";
    std::string alignement = "center";
    std::string infobulle;
    double pasPetit = 0.01, pasGrand = 0.1;  // SliderStep
    // Un groupe de boutons : l'identifiant du bouton choisi, 0 sans.
    int selection = 0;
    // L'icône d'une boîte standard (errordlg, warndlg, helpdlg, msgbox) :
    // 'error', 'warn', 'help', ou vide.
    std::string icone;
    // La jauge d'une barre d'attente (waitbar) : sa fraction dans [0, 1],
    // ou négative pour un contrôle ordinaire.
    double jauge = -1;
    // Un composant d'application.
    DonneesApp app;
    // Le nombre d'écritures du programme (set, h.Value = …). Un geste de
    // l'utilisateur ne le change pas : la fenêtre ne réécrit un widget que
    // lorsque le programme y a touché, jamais sous les doigts de celui qui
    // le manipule.
    std::uint64_t revision = 0;
};

struct ValeursInterface;   // Controles.h

// L'écran que décrit get(groot,'ScreenSize') ; le bureau y met le sien.
struct Ecran {
    int largeur = 1920, hauteur = 1080;
};
inline Ecran& ecranDesFigures() {
    static Ecran ecran;
    return ecran;
}

struct Figure {
    // « UserData » : ce que le programme range sur l'objet ([] par défaut).
    Valeur donneesUtilisateur = Valeur::vide();
    int numero = 1;
    int prochainIdentifiant = 1;
    std::vector<std::shared_ptr<Axes>> axes;
    int axeCourant = 0;
    // Les mosaïques (« tiledlayout »), et les titres communs (« sgtitle »),
    // un par conteneur au plus : leur chaîne est TITRE.
    std::vector<std::shared_ptr<Mosaique>> mosaiques;
    std::vector<std::shared_ptr<Axes>> titresCommuns;
    int largeur = 800, hauteur = 600;
    // Les deux premiers nombres de Position : le coin inférieur gauche dans
    // l'écran. Tant qu'un programme n'a rien dit (PLACEE), la fenêtre va où
    // le bureau la met, et Position se lit comme si elle était au centre.
    int gauche = 0, bas = 0;
    bool placee = false;
    // Combien de fois un programme a écrit Position : la fenêtre se replace
    // à chaque fois, et non quand c'est elle qui a dit sa taille.
    unsigned revisionPlace = 0;
    // La dernière taille qu'a montrée une fenêtre d'application.
    int tailleMontree[2] = {0, 0};
    std::string nom;
    // La palette de la figure : « colormap(map) ». Vide, la palette par
    // défaut — viridis, faute de pouvoir reprendre parula, propre à
    // MathWorks.
    std::vector<double> palette;
    // L'ordre des couleurs que prennent ses axes : « colororder(C) ».
    std::vector<double> ordreCouleurs;
    // « Color » (vide : le blanc par défaut, peint), « NumberTitle » (le
    // titre de la fenêtre porte « Figure N: »), « Visible » (sans fenêtre
    // au bureau), « Tag ».
    std::string couleur;
    bool titreNumero = true;
    bool visible = true;
    std::string etiquette;
    // L'outil de la souris dans la fenêtre : « zoom », « pan »,
    // « rotate3d », ou vide — les gestes par défaut. « zoom on » le pose.
    std::string outilSouris;
    // « NextPlot » : 'add' (le défaut), 'new', 'replace', 'replacechildren'.
    std::string suiteTrace = "add";
    // Les contrôles et conteneurs de la figure (« uicontrol », « uipanel »,
    // « uibuttongroup »), dans l'ordre de création.
    std::vector<Controle> controles;
    // Ce que l'interface porte de valeurs MATLAB : rappels, UserData,
    // guidata. Elles ne quittent jamais le fil de calcul : la copie que le
    // bureau reçoit a ce pointeur à nul.
    std::shared_ptr<ValeursInterface> valeursInterface;
    // « MenuBar » et « ToolBar » à 'none' : la fenêtre n'a ni menu ni barre
    // d'outils, comme une boîte de dialogue.
    bool sansMenu = false, sansOutils = false;
    // Vrai quand CloseRequestFcn n'est pas 'closereq' : la croix de la
    // fenêtre demande alors au programme au lieu de fermer.
    bool fermetureGeree = false;
    // Une fenêtre d'application, créée par « uifigure ».
    bool application = false;
    EtatDefilement defilement;
    // « WindowState » : normal, maximized, minimized, fullscreen.
    std::string etatFenetre = "normal";
    // « SelectionType » : 'normal' pour un clic, 'open' pour un double-clic.
    std::string typeSelection = "normal";
    // « ginput » attend des points : la fenêtre prend la croix, et chaque
    // clic ou touche y ajoute un point (x, y, bouton). ARRETEE : Entrée a
    // mis fin à la saisie.
    bool saisiePoints = false;
    bool saisieArretee = false;
    std::vector<double> pointsSaisis;
    // Le curseur de données (« datacursormode ») : SnapToDataVertex,
    // DisplayStyle et Interpreter de son objet DataCursorManager.
    bool curseurAccroche = true;
    std::string styleCurseur = "datatip";
    std::string interpreteCurseur = "tex";
};

// Les figures sans numéro ordinaire (IntegerHandle 'off') : boîtes standard
// et fenêtres d'application. Leur poignée est cachée : ni gcf ni la figure
// qui devient courante quand une autre se ferme ne les prennent.
const int PREMIER_NUMERO_CACHE = 100000;
int numeroCacheLibre(Interpreteur& it);
// La figure qui devient courante quand la courante disparaît ; 0 : aucune.
int figureSuivante(const Interpreteur& it);

// La classe d'un axe : matlab.graphics.axis.Axes, ou matlab.ui.control.UIAxes
// pour celui d'« uiaxes ».
bool estClasseAxes(const std::string& nom);
const char* classeAxes(const Figure& f, int identifiant);
// Celle d'une mosaïque, « t = tiledlayout(...) », et celle du titre commun
// d'un conteneur, « sgtitle(...) ».
extern const char* const CLASSE_MOSAIQUE;
extern const char* const CLASSE_TITRE_COMMUN;

// La palette par défaut : viridis à 256 couleurs (van der Walt et Smith,
// domaine public), choisie comme le fait GNU Octave.
const std::vector<double>& paletteParDefaut();
// La palette en vigueur pour un axe : la sienne, celle de sa figure, ou
// celle par défaut.
const std::vector<double>& paletteEnVigueur(const Figure& f, const Axes& a);
// Les bornes de couleur d'un axe : celles qu'on a fixées, ou l'étendue des
// données que la palette met à l'échelle (images, niveaux, polygones).
void limitesCouleur(const Axes& a, double& cmin, double& cmax);
// La couleur qu'une valeur prend dans une palette, mise à l'échelle entre
// CMIN et CMAX comme MATLAB le fait : rang = fix((v-cmin)/(cmax-cmin)*m)+1,
// borné à [1,m].
void couleurEchelle(const std::vector<double>& palette, double valeur, double cmin,
                    double cmax, int& r, int& v, int& b);
// La barre de couleurs (« colorbar ») : la couleur de ses tranches, du
// bas vers le haut (trois composantes par tranche), et ses graduations
// avec leur place en fraction de la longueur de la barre — celles qu'on a
// imposées (« cb.Ticks »), sinon des graduations rondes sur CLim — et
// leurs textes.
const int LARGEUR_BARRE_COULEURS = 74;
struct BarreCouleurs {
    std::vector<int> tranches;
    std::vector<double> valeurs, fractions;
    std::vector<std::string> textes;
};
BarreCouleurs barreCouleurs(const Figure& f, const Axes& a);
// La couleur du pixel K d'une image, selon son mode (couleurs vraies,
// indices directs, mise à l'échelle).
void couleurPixelImage(const std::vector<double>& palette, const Serie& s, std::size_t k,
                       double cmin, double cmax, int& r, int& v, int& b);
// La couleur d'une série, hexadécimale : celle qu'elle porte, ou celle que
// la palette donne à sa valeur quand elle est indexée.
std::string couleurDeSerie(const Figure& f, const Axes& a, const Serie& s);

// Une entrée de légende : la série qu'elle désigne, par son rang dans
// l'axe, et son texte.
struct EntreeLegende {
    std::size_t serie = 0;
    std::string texte;
};
// Les entrées de la légende d'un axe, comme MATLAB les choisit : les
// courbes désignées, ou toutes sauf les textes, les images et les niveaux
// d'un contour après le premier ; autant d'entrées que d'étiquettes
// données, ou « data1 », « data2 »... sans étiquettes.
std::vector<EntreeLegende> entreesLegende(const Axes& a);

// La forme d'un marqueur de MATLAB, centrée sur l'origine, en pixels :
// un cercle, un polygone, ou des traits. TAILLE est en points.
struct FormeMarqueur {
    enum Genre { Rien, Cercle, Polygone, Traits } genre = Rien;
    double rayon = 0;
    // Polygone : les sommets ; Traits : des paires d'extrémités.
    std::vector<std::pair<double, double>> points;
    // Le point « . » est toujours plein.
    bool toujoursPlein = false;
};
FormeMarqueur formeMarqueur(const std::string& marqueur, double taille);

// Réduit une polyligne à ce qu'un écran peut montrer.
//
// Un tracé de cent mille points sur huit cents pixels de large dessine
// cent vingt-cinq points par colonne : cent vingt-quatre d'entre eux sont
// invisibles, mais ils pèsent — un SVG de 1,6 Mo que le navigateur met des
// secondes à lire. Pour chaque colonne de pixels on ne garde donc que ce
// qui se voit : le premier point, le minimum, le maximum et le dernier,
// dans l'ordre où ils arrivent. L'enveloppe tracée est identique au pixel
// près ; c'est ce que font les bibliothèques de tracé sérieuses.
//
// Les indices sont rendus dans l'ordre croissant. Un tracé déjà court, ou
// dont les x ne progressent pas régulièrement, est rendu tel quel.
//
// LOGX dit que l'axe des abscisses est logarithmique : les colonnes sont
// alors celles de l'écran, égales en décades et non en unités. Sans cela,
// un Bode de 1e-4 à 1e4 rad/s sur cinq cents pixels mettait tout ce qui est
// sous 20 rad/s dans la première colonne, et n'en gardait que quatre
// points : la courbe devenait un segment.
std::vector<std::size_t> indicesVisibles(const std::vector<double>& x,
                                         const std::vector<double>& y, double xmin,
                                         double xmax, int colonnes, bool logX = false);

// Poignées de MATLAB : « ax = gca » puis « ax.XTick = [...] ».
Valeur poigneeAxesCourants(Interpreteur& it);
// La poignee du titre ou d'une etiquette de l'axe courant : « title »,
// « xlabel » et « ylabel » la rendent quand on la demande.
Valeur poigneeTexteCourant(Interpreteur& it, const std::string& cible);
// Le même texte (titre, étiquette, légende, barre) de l'axe A, où qu'il soit.
Valeur poigneeTexteDe(Interpreteur& it, const Axes& a, const std::string& cible);
Valeur poigneeFigureCourante(Interpreteur& it);
// Pose une propriété d'une figure par son numéro (« figure('Color','w') ») :
// la même règle que « f.Color = 'w' » ; un nom inconnu est refusé.
void ecrireProprieteFigure(Interpreteur& it, int numero, const std::string& nom,
                           const Valeur& valeur);
// Ce qu'un tracé est pour un programme : sa propriété Type, la classe de sa
// poignée et le nom court de cette classe.
struct SorteTrace {
    const char* type;
    const char* classe;
    const char* nom;
};
const SorteTrace& sorteTrace(const Serie& s);
bool estSorteTrace(const std::string& cle);
bool estClasseTrace(const std::string& classe);
const char* nomCourtTrace(const std::string& classe);
// Les propriétés communes ; faux si NOM n'en est pas une.
bool lireCommune(const Communes& c, const std::string& nom, Valeur& sortie);
bool ecrireCommune(Communes& c, const std::string& nom, const Valeur& v);
// « empty GraphicsPlaceholder array », et ce qu'on peut écrire dans
// ContextMenu : un menu contextuel, ou rien (MenusApp.cpp).
Valeur poigneeVide();
Valeur menuContexteOuErreur(const Valeur& v);
// HandleVisibility : ce que Children, findobj, gca et cla voient.
bool estDecouvrable(const Communes& c);
// La poignée d'un tracé, sous la classe de l'objet qu'il est : « h =
// plot(x,y) ; set(h,'LineWidth',2) ».
Valeur poigneeTrace(int figure, const Axes& axe, int serie);
// Une ligne animée (LignesAnimees.cpp) : la classe de sa poignée, et ses
// points ramenés à MaximumNumPoints.
inline const char* const CLASSE_LIGNE_ANIMEE = "matlab.graphics.animation.AnimatedLine";
void bornerLigneAnimee(Serie& s);
// Les propriétés tenues égales par linkaxes et linkprop
// (LiensGraphiques.cpp) : celle qui a changé donne sa valeur aux autres.
void synchroniserLiens(Interpreteur& it);
// Les bulles de données et le curseur de données (Pointage.cpp) : leurs
// poignées (DataTip, DataCursorManager), lues, écrites, supprimées et
// montrées par les crochets des poignées graphiques.
bool estPoigneePointage(const Valeur& v);
bool lirePointage(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie);
bool ecrirePointage(Interpreteur& it, const Valeur& p, const std::string& nom,
                    const Valeur& v);
bool supprimerPointage(Interpreteur& it, const Valeur& p);
bool vuePointage(Interpreteur& it, const Valeur& p, Valeur& vue);
// Les poignées des bulles d'une série : ses enfants (Children, findobj).
void enfantsBulles(const Figure& f, const Axes& a, const Serie& s, std::vector<Valeur>& sortie);
Valeur poigneesBulles(int figure, int axe, const Serie& s);
// Un clic du curseur de données : une bulle sur le point INDICE de la
// série (POINT : là où l'on a cliqué, pour SnapToDataVertex 'off').
// Sans AJOUTER (pas de Maj), elle remplace les bulles de la figure.
void poserBulleDonnees(Interpreteur& it, int figure, int axe, int serie, std::size_t indice,
                       const double point[3], bool ajouter);
// Les propriétés d'éclairage d'une surface ou d'un patch (FaceLighting,
// AmbientStrength, VertexNormals…) : écrites ou lues ; faux pour un autre
// nom. 'phong', retiré de MATLAB, se lit 'gouraud' ; avec IT, un
// avertissement le dit.
bool ecrireEclairageSerie(Serie& s, const std::string& nom, const Valeur& v,
                          Interpreteur* it = nullptr);
// L'avertissement de 'phong' : la note des pages Surface et Patch
// Properties (« The 'phong' value has been removed. Use 'gouraud' instead. »).
void avertirPhong(Interpreteur& it);
bool lireEclairageSerie(const Serie& s, const std::string& nom, Valeur& sortie);
// La position d'une lumière que « camlight » pose : AZ et EL degrés à
// droite et au-dessus de la caméra de l'axe (sa vue), une source locale ou
// à l'infini, en coordonnées des données.
void positionCamlight(const Axes& a, double az, double el, bool locale, double sortie[3]);
// Le texte d'une bulle de données posée sur le point K de la série :
// « X 3 », « Y 9 » (et « Z » pour un point de l'espace), ou celui que
// UpdateFcn a rendu.
std::vector<std::string> lignesBulle(const Serie& s, const BulleDonnees& b);
// Le point K d'une série, en coordonnées des données ; faux s'il n'existe
// pas ou n'est pas fini.
bool pointBulle(const Serie& s, std::size_t indice, double& x, double& y, double& z);
// Le point où une bulle se pose : le point qu'elle désigne, ou celui où
// on l'a posée hors des sommets.
bool pointBulle(const Serie& s, const BulleDonnees& b, double& x, double& y, double& z);
// Plusieurs tracés d'un coup : « h = plot(x, Y) » rend une colonne.
Valeur poigneeTraces(int figure, const Axes& axe, const std::vector<int>& series);
// Lance les DeleteFcn de ce qui va partir de l'axe : tous ses tracés, ou les
// seuls identifiants donnés.
void prevenirSuppression(Interpreteur& it, int figure, const std::shared_ptr<Axes>& a,
                         const std::vector<int>* seuls = nullptr);
// Une couleur ecrite comme MATLAB l'accepte — 'r', 'red', '#D95319' ou
// le triplet [0.85 0.55 0] — rendue sous forme hexadecimale.
std::string couleurDepuisValeur(const Valeur& v);
// XData et YData d'une image donnent le centre de son premier et de son
// dernier pixel ; la série garde ses bords. N : le nombre de pixels.
std::vector<double> bordsImage(const std::vector<double>& centres, int n);
// Donne à une image ses couleurs, un tableau m x n, ou m x n x 3.
void poserCouleursImage(struct Serie& s, const Valeur& z);
std::vector<double> centresImage(const std::vector<double>& bords, int n);
// Un texte de plusieurs lignes — une cellule, un tableau de string, une
// matrice de char : ses lignes, séparées par des sauts de ligne ; ENLIGNES
// dit que V les donnait une à une. Et l'inverse, pour « String ».
std::string texteEnLignes(const Valeur& v, bool& enLignes);
Valeur lignesDuTexte(const std::string& texte, bool enLignes);
// « VerticalAlignment » : 'm', 't', 'c', 'b' ou 'l' (voir Serie).
char alignementVertical(const Valeur& v);
// Le plus petit écart entre deux abscisses de barres (1 pour une seule).
double ecartBarres(const std::vector<double>& x);

// Ajoute un axe a une figure et lui donne son identifiant. Tout axe cree
// passe par la.
std::shared_ptr<Axes> ajouterAxes(Figure& f);

// Un nombre comme les graduations l'écrivent : court, sans zéros inutiles,
// en notation scientifique au-delà de 1e5 ou en deçà de 1e-3.
std::string nombreCourt(double v);

// Une poignée graphique (un objet matlab.ui.* ou matlab.graphics.* qui
// désigne une figure ou la racine), la classe de son élément K — un tableau
// mêlé, de classe matlab.graphics.Graphics, garde celle de chacun —, et
// l'identité de deux éléments : « == » et « isequal » la comparent.
bool estPoigneeGraphique(const Valeur& v);
std::string classeElementGraphique(const Valeur& p, std::size_t k);
bool memePoigneeGraphique(const Valeur& a, std::size_t i, const Valeur& b, std::size_t j);
// Un texte propre à l'objet que désigne la K-ième poignée : de quoi ranger des
// poignées, dans un ordre quelconque mais toujours le même.
std::string clePoigneeGraphique(const Valeur& p, std::size_t k);

// La figure en SVG (voir Toile.h : le dessin est commun aux deux rendus).
std::string rendreSVG(const Figure& figure);

// Une image tramée : rouge, vert, bleu, un octet chacun, ligne après ligne
// depuis le haut.
struct ImageRVB {
    int largeur = 0, hauteur = 0;
    std::vector<unsigned char> pixels;
};
// La figure tramée (ToileImage.cpp), sans Qt ni police du système :
// ECHELLE pixels de l'image par pixel de la figure — la résolution
// demandée divisée par 96, la résolution d'un écran pour MATLAB.
// CADRES, s'il est donné, reçoit la boîte de chaque axe dessiné, en pixels
// de la figure.
struct CadreAxe;
// Position d'une figure, [gauche bas largeur hauteur] en pixels. L'écrire
// garde leur place aux axes dont Units n'est pas « normalized ».
std::array<double, 4> positionFigure(const Figure& figure);
void placerFigure(Figure& figure, const double (&position)[4]);
ImageRVB tramerFigure(const Figure& figure, double echelle,
                      std::vector<CadreAxe>* cadres = nullptr);
// Le fichier PNG d'une image RVB sur 8 bits (Images.cpp, qui sert aussi
// IMWRITE).
std::string encoderPNG(const ImageRVB& image);
std::shared_ptr<Figure> figureCourante(Interpreteur& it);
// La figure du parent donné à un axe — une figure, son numéro, un panneau, un
// groupe ou un onglet — et, dans CONTENEUR, celui des trois derniers qui le
// porte (zéro : la figure elle-même). Lève l'erreur de MATLAB sinon.
std::shared_ptr<Figure> conteneurDonne(Interpreteur& it, const Valeur& parent, int& conteneur,
                                       int* mosaique = nullptr);
// La taille en pixels où se comptent les fractions de la place d'un axe : celle
// de son conteneur, ou la dernière qu'il avait s'il est réduit à rien.
void tailleConteneur(const Figure& f, const Axes& a, double taille[2]);
// La taille du conteneur de chaque axe mesuré dans une unité fixe ; quand elle
// a changé, garderPlacesFixes leur rend la place qu'ils avaient en pixels.
using TaillesConteneurs = std::vector<std::pair<std::shared_ptr<Axes>, std::array<double, 2>>>;
TaillesConteneurs taillesConteneurs(const Figure& f);
void garderPlacesFixes(const Figure& f, const TaillesConteneurs& avant);
std::shared_ptr<Axes> axesCourants(Interpreteur& it);
// Ce que fait « cla » : les tracés partent (ceux du côté actif, sous
// « yyaxis »), les réglages et les textes de l'axe restent.
void effacerTraces(Axes& a);
// Ce que fait « cla reset » : l'axe redevient neuf, sauf sa place, son unité
// et son numéro.
void remettreAxe(Axes& a, const Figure& f);

}  // namespace matlibre
