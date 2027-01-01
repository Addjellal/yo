# Graphique

Fonctions natives du groupe `graphique`.

## `addpoints`

```
ADDPOINTS  Ajoute des points à une ligne animée.
    ADDPOINTS(H,X,Y) prolonge la ligne H, que rend ANIMATEDLINE, des points
    X et Y, deux vecteurs de même longueur. ADDPOINTS(H,X,Y,Z) la prolonge
    dans l'espace. DRAWNOW les montre.

    Syntaxe
       addpoints(h,x,y)
       addpoints(h,x,y,z)

    Exemples
       figure
       h = animatedline('Marker', 'o');
       addpoints(h, 1:5, 1:5);
       addpoints(h, 6, 3);
       numel(getpoints(h))             % 6
       close

    Voir aussi ANIMATEDLINE, GETPOINTS, CLEARPOINTS, DRAWNOW.
```

## `animatedline`

```
ANIMATEDLINE  Courbe qui grandit point par point.
    H = ANIMATEDLINE ajoute à l'axe courant une courbe sans points, que
    ADDPOINTS remplit et que DRAWNOW montre.
    H = ANIMATEDLINE(X,Y) ou (X,Y,Z) la commence avec des points.
    H = ANIMATEDLINE(...,Nom,Valeur) règle Color, LineStyle, LineWidth,
    Marker... et MaximumNumPoints : au-delà, les plus vieux points tombent
    (un million par défaut ; Inf les garde tous).
    H = ANIMATEDLINE(AX,...) l'ajoute à l'axe AX.

    Syntaxe
       h = animatedline
       h = animatedline(x,y)
       h = animatedline(x,y,z)
       h = animatedline(___,Name,Value)
       h = animatedline(ax,___)

    Exemples
       figure
       h = animatedline('Color', 'r', 'MaximumNumPoints', 100);
       axis([0 4*pi -1 1]);
       for x = linspace(0, 4*pi, 200)
           addpoints(h, x, sin(x));
           drawnow limitrate
       end
       numel(getpoints(h))             % 100
       close

    Voir aussi ADDPOINTS, GETPOINTS, CLEARPOINTS, DRAWNOW, PLOT.
```

## `area`

```
AREA  Aires empilées sous des courbes.
    AREA(Y) remplit la surface entre la courbe Y et la ligne de base. Pour
    une matrice, une aire par colonne, chacune posée sur la précédente.
    AREA(X,Y) place les points en X, un vecteur ou une matrice de la taille
    de Y ; des abscisses en désordre sont triées.
    AREA(...,BASE) met la ligne de base à la hauteur BASE (0 par défaut).
    AREA(...,NOM,VALEUR) règle les objets : 'FaceColor', 'EdgeColor',
    'FaceAlpha', 'LineStyle', 'LineWidth'...
    A = AREA(...) rend un objet Area par colonne. A(k).YData est la colonne
    telle qu'on l'a donnée, sans ce qui est dessous.

    Syntaxe
       area(y)
       area(x,y)
       area(___,base)
       area(___,nom,valeur)
       a = area(___)

    Exemples
       figure
       area(1:5, [1 3 2 4 3]);
       title('surface sous la courbe');
       a = area([1 5 3; 3 2 7; 1 5 3; 2 6 1], -4);
       numel(a)                        % 3
       a(2).FaceColor = [0.2 0.6 0.5];
       close

    Voir aussi PLOT, BAR, FILL, STAIRS.
```

## `axes`

```
AXES  Créer un axe, ou en désigner un.
    AXES crée un axe neuf, qui occupe toute la figure et devient l'axe
    courant.

    AXES('Position',[G B L H]) en place la boîte où l'on veut : gauche,
    bas, largeur, hauteur, en fractions de ce qui le porte, l'origine en
    bas à gauche. Les axes que le nouveau recouvre restent : c'est
    SUBPLOT qui les supprime.

    AXES(PARENT,...) le pose dans une figure, un panneau (UIPANEL), un
    groupe de boutons ou un onglet ; 'Parent' fait de même.

    AXES(H) rend courant l'axe de la poignée H : le tracé suivant ira
    dedans.

    La place d'un axe tient en quatre propriétés. Position, ou
    InnerPosition, est la boîte où l'on trace, [0.13 0.11 0.775 0.815]
    d'office. OuterPosition est la boîte avec ses textes et leurs
    marges, [0 0 1 1] d'office : tout ce qui porte l'axe. TightInset dit
    ce que les textes prennent autour de la boîte, et ne s'écrit pas.
    PositionConstraint dit laquelle des deux se garde quand un titre ou
    une barre de couleurs demande de la place : 'outerposition' (la
    boîte se serre) ou 'innerposition' (les textes peuvent sortir) ;
    écrire Position choisit la seconde, écrire OuterPosition la
    première. Elles se comptent dans l'unité de Units.

    Syntaxe
       axes
       h = axes('Position',[g b l h])
       h = axes('OuterPosition',[g b l h])
       h = axes(parent,...)
       axes(h)

    Exemples
       figure
       haut = axes('Position', [0.1 0.55 0.8 0.35]);
       plot(1:10);
       bas = axes('Position', [0.1 0.1 0.8 0.35]);
       plot(sin(1:10));
       axes(haut);            % on revient dans le premier
       title('celui du haut');
       close

       f = figure;
       p = uipanel(f, 'Title', 'Mesures', 'Position', [0.5 0 0.5 1]);
       a = axes(p);           % dans le panneau
       plot(a, 1:10);
       isequal(a.Parent, p)   % vrai
       close(f)

    Voir aussi SUBPLOT, GCA, FIGURE, CLA, SET, UIPANEL.
```

## `axis`

```
AXIS  Bornes et proportions des axes.
    AXIS([xmin xmax ymin ymax]) impose les bornes.
    AXIS AUTO revient au calcul automatique.
    AXIS EQUAL donne la même échelle aux deux axes : un cercle est rond.
    Comme dans MATLAB, l'axe qui a trop de place élargit ses bornes si
    elles sont automatiques ; si on les a fixées (XLIM, YLIM), elles
    restent, et c'est la boîte qui se resserre.
    AXIS IMAGE fait de même, la boîte serrée sur les données.
    AXIS SQUARE rend la boîte des axes carrée.
    AXIS TIGHT serre les bornes sur les données.
    AXIS OFF / AXIS ON cache ou montre les axes, comme AXIS(FALSE) et
    AXIS(TRUE) ; c'est la propriété Visible de l'axe.
    V = AXIS rend les bornes courantes.

    Syntaxe
       axis([xmin xmax ymin ymax])
       axis auto | equal | image | square | tight | off | on
       v = axis
       axis(ax,___)

    Exemples

       t = linspace(0, 2*pi);
       plot(cos(t), sin(t)); axis equal    % un vrai cercle
       axis([0 1 -1 1]);
       v = axis

    Voir aussi XLIM, YLIM, GRID, BOX, PLOT.
```

## `bar`

```
BAR  Diagramme en barres.
    BAR(Y) trace une barre par élément de Y ; pour une matrice, un groupe
    par ligne et une couleur par colonne.
    BAR(X,Y) place les barres aux abscisses X.
    BAR(...,LARGEUR) règle la largeur relative des barres (0.8 par défaut).
    BAR(...,'stacked') empile les barres d'un groupe au lieu de les ranger
    côte à côte.
    BAR(...,NOM,VALEUR) règle les objets : 'FaceColor', 'EdgeColor',
    'BarWidth', 'BaseValue', 'FaceAlpha'... Avec 'FaceColor','flat', chaque
    ligne de CData colore une barre.
    B = BAR(...) rend un objet Bar par colonne ; XEndPoints et YEndPoints
    sont les bouts de ses barres.

    Syntaxe
       bar(y)
       bar(x,y)
       bar(___,largeur)
       bar(___,'stacked')
       b = bar(___)

    Exemples

       bar([3 7 2 9]);
       bar(2000:2004, [12 19 7 15 22]);
       b = bar([3 5; 1 4], 'stacked');
       b(2).YEndPoints                 % [8 5]
       b = bar(1:3, 'FaceColor', 'flat');
       b.CData(2,:) = [1 0 0];         % la deuxième en rouge

    Voir aussi BARH, HISTOGRAM, STEM, STAIRS, PLOT.
```

## `box`

```
BOX  Cadre des axes.
    BOX ON entoure les axes d'un cadre complet, BOX OFF ne laisse que les
    deux axes de gauche et du bas.

    Syntaxe
       box on
       box off
       box

    Exemples
       plot(1:10); box off

    Voir aussi GRID, AXIS.
```

## `camlight`

```
CAMLIGHT  Lumière placée par rapport à la caméra.
    CAMLIGHT crée une lumière locale à droite et au-dessus de la caméra
    (CAMLIGHT RIGHT) ; CAMLIGHT LEFT à gauche et au-dessus ; CAMLIGHT
    HEADLIGHT sur la caméra même. CAMLIGHT(AZ,EL) la tourne de AZ degrés
    vers la droite et de EL vers le haut, autour du centre de la boîte.
    MATLAB ne dit pas de combien « right » et « left » s'écartent :
    MatLibre prend 30 degrés dans chaque sens. CAMLIGHT(...,'infinite')
    la pose à l'infini. CAMLIGHT(LT,...) déplace la lumière LT au lieu
    d'en créer une ; CAMLIGHT(AX,...) vise l'axe AX. La lumière ne suit pas
    la caméra quand la vue change.

    Syntaxe
       camlight
       camlight right | left | headlight
       camlight(az, el)
       camlight(..., 'local' | 'infinite')
       camlight(lt, ...)
       lt = camlight(...)

    Exemples
       [x, y, z] = sphere(30);
       surf(x, y, z, 'EdgeColor', 'none'); axis equal
       lt = camlight('headlight'); lighting gouraud
       lt.Style      % 'local'

    Voir aussi LIGHT, LIGHTING, MATERIAL, VIEW.
```

## `caxis`

```
CAXIS  Bornes de la palette des couleurs (nom ancien de CLIM).
    CAXIS fait exactement ce que fait CLIM : CAXIS([BAS HAUT]),
    CAXIS('auto'), CAXIS('manual'), L = CAXIS.

    Syntaxe
       caxis([bas haut])
       caxis('auto')
       lims = caxis

    Exemples
       surf(peaks(30)); caxis([-2 2]); colorbar

    Voir aussi CLIM, COLORMAP.
```

## `cla`

```
CLA  Vide l'axe courant.
    CLA efface les tracés de l'axe courant et garde le reste : son titre,
    ses étiquettes, ses limites et ses autres réglages. Le tracé suivant
    reprend la première couleur. Sous YYAXIS, seul le côté actif se vide.
    CLA RESET efface les tracés et rend aussi à l'axe ses réglages par
    défaut, sauf sa place et son unité.
    CLA(AX) et CLA(AX,'reset') visent l'axe AX au lieu de l'axe courant.

    CLF, lui, vide toute la figure ; CLOSE la ferme.

    Syntaxe
       cla
       cla reset
       cla(ax)
       cla(ax,'reset')

    Exemples
       figure
       plot(1:10); title('mesures');
       cla                      % la courbe part, le titre reste
       plot(10:-1:1);           % le titre part : hold est à off
       cla reset
       close

    Voir aussi CLF, CLOSE, HOLD, NEWPLOT, SUBPLOT.
```

## `clearpoints`

```
CLEARPOINTS  Vide une ligne animée.
    CLEARPOINTS(H) ôte tous les points de la ligne, qui reste dans l'axe.

    Syntaxe
       clearpoints(h)

    Exemples
       figure
       h = animatedline(1:4, 1:4);
       clearpoints(h);
       isempty(getpoints(h))           % 1
       close

    Voir aussi ANIMATEDLINE, ADDPOINTS, GETPOINTS.
```

## `clf`

```
CLF  Efface la figure courante.
    CLF vide la figure courante de ses axes et de ses courbes, sans la
    fermer : elle reste sans axe jusqu'au tracé suivant.
    CLF RESET rend aussi à la figure ses réglages par défaut (son nom, sa
    couleur, sa palette...), sauf sa place et sa taille.
    CLF(F) vide la figure F.

    Syntaxe
       clf
       clf reset
       clf(f)

    Exemples
       plot(1:10);
       clf                        % la fenêtre reste, vide
       isempty(get(gcf, 'Children'))   % 1

    Voir aussi FIGURE, CLOSE, CLA, HOLD.
```

## `clim`

```
CLIM  Bornes de la palette des couleurs.
    Une image en couleurs indirectes (IMAGESC, SURF, PCOLOR, CONTOURF)
    met la borne basse au premier ton de la palette et la borne haute au
    dernier ; ce qui sort des bornes prend le ton de l'extrémité.
    CLIM([BAS HAUT]) fixe les bornes de l'axe courant.
    CLIM('auto') les rend aux données : du minimum au maximum de CData.
    CLIM('manual') fige les bornes du moment.
    L = CLIM rend les bornes ; M = CLIM('mode') rend 'auto' ou 'manual'.
    CLIM(AX,...) agit sur l'axe AX.

    Syntaxe
       clim([bas haut])
       clim('auto')
       clim('manual')
       lims = clim
       clim(ax, ...)

    Exemples
       imagesc(magic(4)); clim([0 8]); colorbar
       lims = clim

    Voir aussi CAXIS, COLORMAP, IMAGESC, COLORBAR.
```

## `close`

```
CLOSE  Ferme une figure.
    CLOSE ferme la figure courante.
    CLOSE(N) ferme la figure numéro N.
    CLOSE ALL ferme toutes les figures.

    Syntaxe
       close
       close(n)
       close all

    Exemples
       figure; plot(1:10);
       close                      % ferme celle-là
       close all                  % ferme tout

    Voir aussi FIGURE, CLF, GCF.
```

## `colorbar`

```
COLORBAR  Barre de couleurs, avec son échelle.
    COLORBAR ajoute la barre à droite des axes courants : la palette en
    vigueur, graduée sur les bornes de couleur (CLIM).
    COLORBAR(AX) la met sur les axes AX.
    COLORBAR(POSITION) la place hors de la boîte — 'eastoutside' (le
    défaut), 'westoutside', 'northoutside', 'southoutside' — ou dedans,
    le long d'un bord — 'east', 'west', 'north', 'south'.
    COLORBAR(..., 'Ticks', T, 'TickLabels', C) impose les graduations et
    leurs textes.
    COLORBAR('off') la retire.
    CB = COLORBAR rend la poignée : CB.Label.String nomme la barre,
    CB.Location, CB.Ticks et CB.TickLabels se lisent et s'écrivent.

    Syntaxe
       colorbar
       colorbar(ax)
       colorbar(position)
       colorbar(..., 'Ticks', t, 'TickLabels', c)
       colorbar('off')
       cb = colorbar(...)

    Exemples
       imagesc(peaks(30)); colorbar
       cb = colorbar('southoutside');
       cb.Label.String = 'altitude (m)';

    Voir aussi COLORMAP, IMAGESC, SURF, CONTOUR.
```

## `colormap`

```
COLORMAP  Palette de couleurs.
    COLORMAP(NOM) choisit une palette : 'jet', 'hot', 'cool', 'gray',
    'bone', 'copper', 'pink', 'hsv', 'spring', 'summer', 'autumn',
    'winter', 'prism', 'flag', ou 'default'.
    COLORMAP(M) impose une matrice N par 3 de valeurs entre 0 et 1.
    COLORMAP(AX,...) donne sa propre palette à l'axe AX ; sans axe, la
    palette est celle de la figure, que tous ses axes partagent.
    M = COLORMAP rend la palette courante.

    La palette par défaut est viridis (256 tons, du violet au jaune),
    du domaine public : parula, celle de MATLAB, appartient à MathWorks
    et COLORMAP('parula') le dit par une erreur.

    Syntaxe
       colormap(nom)
       colormap(M)
       colormap(ax, M)
       M = colormap

    Exemples
       imagesc(peaks(40)); colormap('hot'); colorbar

    Voir aussi COLORBAR, CLIM, IMAGESC, SURF, SHADING.
```

## `colororder`

```
COLORORDER  Ordre des couleurs des courbes.
    COLORORDER(C) donne aux axes de la figure courante les couleurs que
    leurs courbes prennent tour à tour : une matrice de lignes [r v b],
    ou des noms et des codes, ["red" "#00A0FF" "k"]. Les courbes déjà
    tracées qui avaient pris leur couleur dans l'ordre en changent ; celles
    à qui le programme en a donné une la gardent.
    COLORORDER('gem') ou COLORORDER('default') reprend l'ordre par défaut.
    COLORORDER(CIBLE,...) vise une figure ou un axe. L'ordre d'un axe ne
    survit à un nouveau tracé que sous HOLD ON.
    C = COLORORDER et C = COLORORDER(CIBLE) rendent l'ordre en vigueur.

    Syntaxe
       colororder(C)
       colororder(nom)
       colororder(cible,___)
       C = colororder
       C = colororder(cible)

    Exemples
       figure
       plot(1:3, magic(3));
       colororder([0.8 0.1 0.1; 1 0.5 0; 0.5 0.2 0.8]);
       colororder(["red" "blue"]);
       C = colororder                  % [1 0 0; 0 0 1]
       close

    Voir aussi ORDEREDCOLORS, LINES, COLORMAP, PLOT, YYAXIS.
```

## `contour`

```
CONTOUR  Lignes de niveau.
    CONTOUR(Z) trace les lignes de niveau de Z, à des niveaux ronds choisis
    entre le minimum et le maximum.
    CONTOUR(X,Y,Z) les place aux coordonnées (X,Y). X et Y sont des
    vecteurs, ou les grilles que rend MESHGRID.
    CONTOUR(...,N) demande N niveaux.
    CONTOUR(...,NIVEAUX) impose les niveaux, donnés en vecteur. Un seul
    niveau s'écrit deux fois : CONTOUR(Z,[0 0]) trace la seule courbe
    Z = 0.
    CONTOUR(...,STYLE) prend une chaîne de style, comme PLOT.
    CONTOUR(...,NOM,VALEUR) règle l'objet : 'LineWidth', 'LevelList',
    'LevelStep', 'ShowText' ('on' écrit chaque niveau sur sa ligne)...
    C = CONTOUR(...) rend la matrice des contours ; [C,H] = CONTOUR(...)
    rend en outre l'objet Contour, un seul pour toutes les lignes. Changer
    H.LevelList ou H.ZData refait les lignes.

    Les courbes sont extraites par « marching squares » : dans chaque
    maille, la ligne coupe les arêtes où Z passe de part et d'autre du
    niveau, le point de coupe est interpolé linéairement, et les segments
    sont chaînés bout à bout. Une courbe fermée revient donc exactement
    sur son premier point, et CLABEL peut poser son étiquette au milieu.

    La matrice C est celle de MATLAB : pour chaque courbe, une colonne
    [niveau ; nombre de points] puis les points, en x sur la première
    ligne et en y sur la seconde.

    Syntaxe
       contour(Z)
       contour(X,Y,Z)
       contour(___,n)
       contour(___,niveaux)
       contour(___,style)
       C = contour(___)
       [C,h] = contour(___)

    Exemples
       [X, Y] = meshgrid(-3:0.1:3);
       contour(X, Y, X.^2 + Y.^2, 12);

       Z = X .* exp(-X.^2 - Y.^2);
       [C, h] = contour(X, Y, Z, 10);
       clabel(C);                        % les niveaux ecrits sur les courbes

       contour(X, Y, X.^2 + Y.^2, [1 4 9]);   % trois cercles

       [~, h] = contour(peaks, 'ShowText', 'on');
       h.LevelList                       % -6:2:8

    Voir aussi CONTOURF, CONTOUR3, CONTOURC, CLABEL, SURF, MESH, PCOLOR.
```

## `contour3`

```
CONTOUR3  Lignes de niveau, dans l'espace.
    CONTOUR3(Z) trace les lignes de niveau de Z, chacune posée à la hauteur
    de son niveau et de sa couleur, vues en perspective.
    CONTOUR3(X,Y,Z), CONTOUR3(...,N) et CONTOUR3(...,NIVEAUX) suivent la
    même règle que CONTOUR.
    C = CONTOUR3(...) rend la matrice des contours.

    Syntaxe
       contour3(Z)
       contour3(X,Y,Z)
       contour3(___,n)
       contour3(___,niveaux)
       [C,h] = contour3(___)

    Exemples
       [X, Y] = meshgrid(-2:0.1:2);
       contour3(X, Y, X .* exp(-X.^2 - Y.^2), 20);

    Voir aussi CONTOUR, SURFC, MESHC, CONTOURC.
```

## `contourc`

```
CONTOURC  Matrice des lignes de niveau, sans rien tracer.
    C = CONTOURC(Z) calcule les lignes de niveau de Z et rend la seule
    matrice des contours.
    C = CONTOURC(X,Y,Z), C = CONTOURC(...,N) et C = CONTOURC(...,NIVEAUX)
    suivent la même règle que CONTOUR.

    La matrice se lit ainsi : chaque courbe commence par une colonne
    [niveau ; nombre de points], suivie d'autant de colonnes que de
    points, x sur la première ligne et y sur la seconde. La boucle qui
    la parcourt tient en quatre lignes :

       k = 1;
       while k <= size(C, 2)
           n = C(2, k);
           x = C(1, k+1:k+n);  y = C(2, k+1:k+n);
           k = k + n + 1;
       end

    C'est la fonction à employer quand on veut les courbes elles-mêmes —
    pour mesurer une aire, suivre une isobare, écrire un fichier — et non
    un dessin.

    Syntaxe
       C = contourc(Z)
       C = contourc(X,Y,Z)
       C = contourc(___,n)
       C = contourc(___,niveaux)

    Exemples
       [X, Y] = meshgrid(linspace(-2, 2, 41));
       C = contourc(X, Y, X.^2 + Y.^2, [1 4]);
       C(1, 1)                          % le premier niveau : 1
       C(2, 1)                          % combien de points il porte

    Voir aussi CONTOUR, CONTOURF, CONTOUR3, CLABEL.
```

## `contourf`

```
CONTOURF  Lignes de niveau, sur fond coloré.
    CONTOURF(Z) trace les mêmes lignes que CONTOUR, sur le champ coloré
    des valeurs de Z.
    CONTOURF(X,Y,Z), CONTOURF(...,N) et CONTOURF(...,NIVEAUX) suivent la
    même règle que CONTOUR.
    C = CONTOURF(...) rend la matrice des contours ;
    [C,H] = CONTOURF(...) rend en outre l'objet Contour.

    MATLAB remplit chaque bande entre deux niveaux d'une couleur unie.
    MatLibre pose le champ coloré continu, puis les lignes par-dessus :
    l'image est la même à l'œil, et rien n'y est faux — c'est le
    découpage en bandes qui manque.

    Syntaxe
       contourf(Z)
       contourf(X,Y,Z)
       contourf(___,n)
       contourf(___,niveaux)
       [C,h] = contourf(___)

    Exemples
       [X, Y] = meshgrid(-3:0.1:3);
       contourf(X, Y, X .* exp(-X.^2 - Y.^2), 12);
       colorbar

    Voir aussi CONTOUR, CONTOUR3, CONTOURC, CLABEL, PCOLOR, COLORBAR.
```

## `datacursormode`

```
DATACURSORMODE  Le curseur de données de la figure.
    DATACURSORMODE ON choisit, dans la fenêtre de la figure, l'outil
    « Curseur de données » de la barre d'outils : un clic sur une courbe
    y pose une bulle qui remplace les autres, et Maj-clic en ajoute une.
    DATACURSORMODE OFF rend les gestes par défaut — où un clic sans
    glisser sur une courbe pose aussi une bulle, comme dans MATLAB.
    DATACURSORMODE TOGGLE, ou DATACURSORMODE seul, bascule.
    DATACURSORMODE(FIG,...) et DATACURSORMODE(AX,...) visent une figure.

    DCM = DATACURSORMODE(FIG) rend l'objet DataCursorManager de la
    figure : Enable ('on'/'off'), SnapToDataVertex ('on' : la bulle va
    au point le plus proche ; 'off' : là où l'on clique), DisplayStyle
    ('datatip' ; 'window' n'en garde qu'une à la fois, dessinée comme une
    bulle et non dans une fenêtre à part), Interpreter, UpdateFcn, Figure.
    UPDATEFCN reçoit un vide et une structure (Target, Position) et rend
    le texte de la bulle. On ne déplace pas encore une bulle en la tirant,
    ni aux flèches du clavier.

    Syntaxe
       datacursormode on | off | toggle
       datacursormode
       datacursormode(fig, option)
       datacursormode(ax, option)
       dcm = datacursormode(fig)

    Exemples
       h = plot(1:10);
       dcm = datacursormode(gcf);
       datacursormode on
       dcm.Enable        % 'on'
       dcm.UpdateFcn = @(~, info) sprintf('t = %g', info.Position(1));
       dt = datatip(h, 'DataIndex', 4);
       dt.Content        % {'t = 4'}

    Voir aussi DATATIP, GETCURSORINFO, ZOOM, PAN, ROTATE3D.
```

## `datatip`

```
DATATIP  Pose une bulle de données sur un point d'une courbe.
    DATATIP(CIBLE) pose une bulle sur le premier point de CIBLE : une
    courbe, un nuage, des tiges, un escalier, des barres ou une surface.
    DATATIP(CIBLE,X,Y) et DATATIP(CIBLE,X,Y,Z) la posent sur le point le
    plus proche de (X,Y[,Z]), à la plus petite distance euclidienne.
    DATATIP(...,'DataIndex',N) la pose sur le N-ième point.
    'SnapToDataVertex','off' la laisse en (X,Y), même entre deux points.
    DT = DATATIP(...) rend sa poignée.

    La bulle montre X et Y (et Z dans l'espace), ou le texte que rend la
    fonction UpdateFcn du curseur de données. Elle est un enfant de sa
    cible (Children, FINDOBJ ... 'Type','datatip') et disparaît avec elle.
    Propriétés : DataIndex, X, Y, Z (les changer la déplace sur le point
    le plus proche), Location ('northeast' — elle passe de l'autre côté
    plutôt que de sortir de l'axe tant qu'on ne l'impose pas —,
    'northwest', 'southeast', 'southwest'), Content, FontSize (10),
    FontName, FontAngle, Interpreter, Visible, Tag, UserData, Parent,
    Type ('datatip'). Elle se dessine dans la fenêtre comme dans PRINT
    et SAVEAS. DELETE l'efface.

    Syntaxe
       datatip(cible)
       datatip(cible, x, y)
       datatip(cible, x, y, z)
       datatip(..., 'Nom', Valeur)
       dt = datatip(...)

    Exemples
       h = plot(1:10, (1:10).^2);
       dt = datatip(h, 3.2, 10);
       dt.DataIndex      % 3
       dt.Y              % 9
       dt2 = datatip(h, 'DataIndex', 8, 'Location', 'southwest');
       numel(h.Children) % 2

    Voir aussi DATACURSORMODE, GETCURSORINFO, GINPUT, FINDOBJ.
```

## `drawnow`

```
DRAWNOW  Force le rafraîchissement des figures.
    DRAWNOW vide la file d'affichage : ce qui a été tracé apparaît tout de
    suite, sans attendre la fin du script. C'est ce qu'on met dans une
    boucle d'animation.

    Syntaxe
       drawnow

    Exemples
       for k = 1:100
           plot(sin((1:100)/10 + k/5)); ylim([-1 1]);
           drawnow
       end

    Voir aussi PLOT, FIGURE, PAUSE.
```

## `exportgraphics`

```
EXPORTGRAPHICS  Enregistre un axe ou une figure, rogné au plus près.
    EXPORTGRAPHICS(OBJ,NOM) écrit l'axe ou la figure OBJ dans NOM, dont
    l'extension choisit le format : '.png' ou '.svg'.
    EXPORTGRAPHICS(...,'Resolution',R) trame à R points par pouce (150
    par défaut).
    EXPORTGRAPHICS(...,'BackgroundColor',C) colore la marge autour des
    axes ('current' : la couleur de la figure ; 'none' : blanc).
    EXPORTGRAPHICS(...,'Padding',P) : 'tight' (le défaut, une fine marge),
    'figure' (la figure entière) ou une marge de P pixels.

    À la différence de SAVEAS, l'image n'est que le contenu, rogné au plus
    près : c'est ce qu'on insère dans un document. Pour un axe, les autres
    axes de la figure sont laissés de côté. Le SVG, lui, garde la page
    entière. 'ContentType' ('auto', 'image') et 'Colorspace' ('rgb') sont
    acceptés ; les autres formats et arguments lèvent une erreur.

    Syntaxe
       exportgraphics(obj,nom)
       exportgraphics(obj,nom,'Resolution',r)

    Exemples
       figure('Visible', 'off');
       plot(1:10);
       nom = [tempname() '.png'];
       exportgraphics(gca, nom, 'Resolution', 96);
       taille = size(imread(nom));
       taille(2) < 800             % true
       delete(nom);
       close all;

    Voir aussi SAVEAS, PRINT, FIGURE, GCA.
```

## `figure`

```
FIGURE  Crée une fenêtre de figure, ou en active une.
    FIGURE crée une nouvelle fenêtre et en fait la figure courante. La
    figure neuve n'a pas d'axe, comme dans MATLAB : le premier tracé
    (PLOT, SURF...), GCA, AXES, SUBPLOT ou HOLD le crée.
    FIGURE(N) ou FIGURE(F) fait de la figure numéro N, ou de l'objet F,
    la figure courante, et la crée si elle n'existe pas.
    F = FIGURE(...) rend l'objet figure (matlab.ui.Figure), dont on lit et
    écrit les propriétés au point, comme dans MATLAB : Number, Name,
    NumberTitle ('on' : le titre « Figure 1: Nom »), Color (le fond),
    Position, Units ('pixels'), Visible ('off' : pas de fenêtre, la
    figure se trace et s'exporte), Tag, CurrentAxes, Children. Le numéro
    tient lieu de poignée : GET(1,'Name'), SET(1,'Name','x').
    DOUBLE(F) rend le numéro.
    FIGURE('Nom', valeur, ...) règle ces propriétés à la création.

    Syntaxe
       figure
       figure(n)
       figure(f)
       f = figure
       f = figure('Name', 'Mesures', 'NumberTitle', 'off')

    Exemples
       f = figure;                % une fenêtre neuve
       isempty(f.Children)        % 1
       f.Name = 'Mesures';
       plot(1:10);
       figure(2); plot(rand(1,10));
       figure(f);                 % revenir à la première
       f.Number                   % son numéro

    Voir aussi CLF, CLOSE, GCF, GROOT, SUBPLOT, HOLD.
```

## `fill`

```
FILL  Polygones remplis.
    FILL(X,Y,C) trace le polygone dont les sommets sont les points (X,Y),
    le referme et le remplit. Pour des matrices X et Y, un polygone par
    colonne. C est une couleur pour tous — un nom, un triplet RVB —, une
    valeur par polygone ou une valeur par sommet, que la palette traduit ;
    un polygone aux sommets de valeurs différentes prend ici une seule
    couleur, celle de leur moyenne.
    FILL(X1,Y1,C1,X2,Y2,C2,...) en trace plusieurs.
    FILL(...,NOM,VALEUR) règle les objets ; P = FILL(...) les rend, un Patch
    par polygone.

    C'est ce qu'il faut pour marquer une zone, un domaine admissible, un
    intervalle de confiance.

    Syntaxe
       fill(x,y,c)
       fill(x1,y1,c1,___,xn,yn,cn)
       fill(___,nom,valeur)
       p = fill(___)

    Exemples
       figure
       fill([0 1 1 0], [0 0 1 1], 'b');       % un carre
       p = fill([2 0; 2 0; 4 4], [0 2; 1 4; 0 2], [1; 0]);
       numel(p)                               % 2
       close
       figure
       t = linspace(0, 2*pi, 60);
       fill(cos(t), sin(t), 'r', 'FaceAlpha', 0.3);   % un disque
       axis equal
       close

    Voir aussi AREA, PLOT, PATCH, AXIS.
```

## `fill3`

```
FILL3  Polygones remplis de l'espace.
    FILL3(X,Y,Z,C) trace le polygone de sommets (X,Y,Z) rempli de la
    couleur C ; des matrices donnent un polygone par colonne. C est une
    couleur, un triplet, une valeur (mise à l'échelle par CLIM), une
    valeur ou un triplet par polygone, ou une valeur par sommet (le
    polygone prend leur moyenne). Les polygones sont peints du plus
    lointain au plus proche ; un axe neuf passe en VIEW(3).
    Les paires FaceColor, EdgeColor, FaceAlpha, LineWidth, LineStyle et
    DisplayName sont lues. H = FILL3(...) rend la poignée de l'objet.

    Syntaxe
       fill3(x,y,z,c)
       fill3(X,Y,Z,C)
       fill3(...,nom,valeur)
       h = fill3(...)

    Exemples
       fill3([0 1 1 0], [0 0 1 1], [0 0 1 1], 'r');

    Voir aussi FILL, PATCH, SURF, VIEW.
```

## `gca`

```
GCA  Poignée des axes courants.
    AX = GCA rend une poignée vers les axes courants. On règle l'axe en
    écrivant ses propriétés au point. Si la figure courante n'a pas
    d'axe, GCA en crée un (et la figure, s'il n'y en a pas) ; pour lire
    l'axe courant sans en créer, GET(GCF,'CurrentAxes'), vide sans axe.

    Propriétés réglables : XTick, YTick, XTickLabel, YTickLabel, XLim,
    YLim, XScale, YScale, XGrid, YGrid, Box, Visible, FontSize, Title,
    XLabel, YLabel.

    Une poignée n'est pas une copie : deux poignées du même axe le
    modifient toutes deux.

    Syntaxe
       ax = gca

    Exemples
       ax = gca;
       ax.XTick = [15 40 60 85];
       ax.YLim = [-1 1];
       ax.XScale = 'log';
       set(ax, 'Box', 'off');     % la forme historique marche aussi

    Voir aussi GCF, SET, GET, AXIS, SUBPLOT.
```

## `gcf`

```
GCF  Poignée de la figure courante.
    F = GCF rend une poignée vers la figure courante. Propriétés :
    Name, Number, Position, Type. S'il n'y a pas de figure, GCF en crée
    une, sans axe ; GET(GROOT,'CurrentFigure') la lit sans en créer.

    Syntaxe
       f = gcf

    Exemples
       f = gcf;
       f.Name = 'Réponse fréquentielle';
       numero = f.Number;

    Voir aussi GCA, FIGURE, SET, GET.
```

## `get`

```
GET  Lit une propriété d'un objet graphique.
    GET(H,'Nom') rend la valeur de la propriété. Pour M objets, une cellule
    M sur 1.
    GET(H,{'N1','N2',...}) rend une cellule : une ligne par objet, une
    colonne par nom.
    S = GET(H) rend toutes les propriétés en structure, une par objet ;
    sans sortie, GET(H) affiche celles d'un seul objet.

    GET lit aussi les propriétés publiques des objets d'une classe qui dérive
    de matlab.mixin.SetGet. Le nom y accepte une autre casse et son seul
    début (« get(h,'Dia') » pour Diameter), s'il ne désigne qu'une propriété ;
    entre plusieurs, l'attribut PartialMatchPriority le plus petit l'emporte.
    matlab.mixin.SetGetExactNames veut le nom exact.

    Syntaxe
       v = get(h,'Nom')
       c = get(h,{'N1','N2'})
       s = get(h)
       get(h)

    Exemples
       plot(1:10);
       ax = gca;
       get(ax, 'XLim')
       s = get(ax);
       isstruct(s)
       h = plot(1:3, [1 2; 3 4; 5 6]);
       get(h, {'Type', 'LineWidth'})   % une ligne par courbe
       close all

    Voir aussi SET, GCA, GCF, FIGURE.
```

## `getCursorInfo`

```
GETCURSORINFO  Les bulles de données d'une figure.
    INFO = GETCURSORINFO(DCM) rend, pour chaque bulle de la figure de
    l'objet DCM (que donne DATACURSORMODE), une structure de champs
    Target (la poignée de sa cible), Position (ses coordonnées) et
    DataIndex (le rang du point). Sans bulle, INFO est vide.

    Syntaxe
       info = getCursorInfo(dcm)

    Exemples
       h = plot(1:10, (1:10).^2);
       datatip(h, 'DataIndex', 3);
       info = getCursorInfo(datacursormode(gcf));
       info.Position     % [3 9]

    Voir aussi DATACURSORMODE, DATATIP.
```

## `getdisp`

```
GETDISP  Affiche les propriétés d'un objet, pour GET.
    GET(H) sans sortie appelle GETDISP(H). Une classe qui dérive de
    matlab.mixin.SetGet la redéfinit pour choisir ce que GET montre.

    Syntaxe
       getdisp(h)

    Exemples
       t = timer('Name', 'essai');
       getdisp(t)
       delete(t)

    Voir aussi SETDISP, GET.
```

## `getpoints`

```
GETPOINTS  Points d'une ligne animée.
    [X,Y] = GETPOINTS(H) et [X,Y,Z] = GETPOINTS(H) rendent les points de la
    ligne en vecteurs lignes ; Z est nul dans le plan.

    Syntaxe
       [x,y] = getpoints(h)
       [x,y,z] = getpoints(h)

    Exemples
       figure
       h = animatedline(1:4, [2 4 6 8]);
       [x,y] = getpoints(h);
       y                               % [2 4 6 8]
       close

    Voir aussi ANIMATEDLINE, ADDPOINTS, CLEARPOINTS.
```

## `ginput`

```
GINPUT  Lit des points cliqués dans la figure.
    [X,Y] = GINPUT(N) attend N clics dans la fenêtre de la figure
    courante et rend leurs coordonnées, en colonnes, dans l'axe cliqué ;
    hors des axes, dans l'axe courant, prolongées au-delà de ses bornes.
    Entrée termine avant le N-ième point. [X,Y] = GINPUT lit des points
    jusqu'à Entrée. [X,Y,BOUTON] = GINPUT(...) rend aussi le bouton de
    chaque point : 1, 2 ou 3 pour les boutons gauche, du milieu et droit
    de la souris ; une touche du clavier donne un point sous le pointeur,
    avec son numéro Unicode ; Retour arrière et Suppr retirent le dernier
    point au lieu d'en donner un. Un double-clic compte deux points, le second
    avec le bouton 1. La fenêtre prend la croix tant que GINPUT attend ;
    une figure sans axe en reçoit un.

    GINPUT ne marche que dans le bureau, où l'on peut cliquer. Dans la
    console, il lève MATLAB:ginput:NoInteractiveFigure plutôt que de
    rendre des points inventés. Dans un axe en perspective, le point est
    l'avant de la boîte sur la ligne de visée (la première ligne de
    CurrentPoint) : X et Y en sont l'abscisse et l'ordonnée.

    Syntaxe
       [x, y] = ginput(n)
       [x, y] = ginput
       [x, y, bouton] = ginput(...)

    Exemples
       % Dans le bureau : trois clics, ou moins si l'on tape Entrée.
       % Dans la console, GINPUT le dit au lieu d'inventer des points.
       plot(1:10);
       try
           [x, y] = ginput(3);
       catch e
           e.identifier      % 'MATLAB:ginput:NoInteractiveFigure'
       end

    Voir aussi DATATIP, DATACURSORMODE, WAITFORBUTTONPRESS, INPUT.
```

## `gobjects`

```
GOBJECTS  Prépare un tableau d'objets graphiques.
    H = GOBJECTS(N) rend un tableau N x N de places libres ; H =
    GOBJECTS(M,N,...) et H = GOBJECTS([M N ...]) en donnent les tailles. Une
    taille négative compte pour zéro, et GOBJECTS seul rend une place.

    Chaque place reçoit ensuite un objet graphique de n'importe quelle
    sorte. ZEROS ne convient pas : une poignée ne se range pas parmi des
    nombres. ISGRAPHICS rend faux tant que la place est libre.

    Syntaxe
       h = gobjects(n)
       h = gobjects(m,n,...)
       h = gobjects([m n ...])
       h = gobjects

    Exemples
       h = gobjects(1, 3);
       figure
       h(1) = plot(1:3);
       h(2) = title('essai');
       isgraphics(h)                      % 1 1 0
       close

    Voir aussi ISGRAPHICS, ISHANDLE, GCA, GROOT, ZEROS.
```

## `grid`

```
GRID  Quadrillage des axes.
    GRID ON dessine le quadrillage, GRID OFF l'efface.
    GRID sans argument bascule entre les deux.

    Syntaxe
       grid on
       grid off
       grid
       grid(ax,___)

    Exemples
       plot(1:10); grid on

    Voir aussi AXIS, BOX, XLIM, YLIM.
```

## `groot`

```
GROOT  La racine de l'arbre graphique.
    R = GROOT rend la racine (matlab.ui.Root), dont dépendent toutes les
    figures. Ses propriétés : CurrentFigure (la figure courante, qu'on
    peut régler), Children (les figures ouvertes, la courante en tête),
    ScreenSize, MonitorPositions, ScreenPixelsPerInch, Units. Le numéro
    0 tient lieu de racine : GET(0,'ScreenSize').
    RecursionLimit est le nombre d'appels imbriqués permis : 500 au
    départ, comme MATLAB. SET(0,'RecursionLimit',N) le change, pour la
    session ; un ouvrier de PARFOR ou de PARFEVAL a le sien, qui se règle
    dans l'ouvrier. Au-delà, l'erreur est MATLAB:recursionLimit.
    MatLibre ne lit pas l'écran : ScreenSize vaut [1 1 1920 1080] et
    ScreenPixelsPerInch 96. Les valeurs par défaut
    (SET(GROOT,'defaultLineLineWidth',2)) ne sont pas tenues : un
    avertissement le dit.

    Syntaxe
       r = groot
       get(groot, 'Nom')
       set(groot, 'CurrentFigure', f)
       set(groot, 'RecursionLimit', n)

    Exemples
       get(0, 'RecursionLimit')   % 500
       figure; plot(1:3);
       r = groot;
       r.CurrentFigure.Number     % le numéro de la figure courante
       numel(get(groot, 'Children'))

    Voir aussi FIGURE, GCF, GET, SET.
```

## `histogram`

```
HISTOGRAM  Histogramme des données.
    HISTOGRAM(X) répartit X en classes choisies automatiquement.
    HISTOGRAM(X,N) demande N classes.
    HISTOGRAM(X,BORDS) impose les bords des classes.
    HISTOGRAM('BinEdges',BORDS,'BinCounts',N) trace des effectifs comptés.
    HISTOGRAM(...,NOM,VALEUR) règle l'objet : 'BinWidth', 'BinLimits',
    'BinMethod', 'Normalization' (voir HISTCOUNTS), 'DisplayStyle' ('bar' ou
    'stairs', le contour seul), 'Orientation', 'FaceColor', 'EdgeColor',
    'FaceAlpha'...
    H = HISTOGRAM(...) rend l'objet : H.Values, H.NumBins, H.BinEdges...
    Changer ses classes recompte les données.

    Syntaxe
       histogram(x)
       histogram(x,n)
       histogram(x,bords)
       histogram(___,nom,valeur)
       h = histogram(___)

    Exemples
       histogram(randn(1,10000), 50);
       h = histogram([2 3 5 7 11 13 17 19 23 29], 6);
       h.Values                        % [2 2 2 2 1 1]
       h.BinWidth = 10;
       h.BinEdges                      % [0 10 20 30]

    Voir aussi HISTCOUNTS, HISTOGRAM2, MOREBINS, FEWERBINS, BAR, MEAN, STD.
```

## `hold`

```
HOLD  Conserve ou efface le tracé précédent.
    HOLD ON conserve le tracé courant : les tracés suivants s'y ajoutent.
    HOLD OFF, l'état par défaut : chaque nouveau tracé efface le précédent
    et rend à l'axe ses réglages par défaut. Le titre, les étiquettes, les
    limites, la grille se donnent donc après le tracé, ou sous HOLD ON.
    HOLD bascule d'un état à l'autre.
    La propriété NextPlot de l'axe dit la même chose : 'add' ou 'replace' ;
    'replacechildren' n'efface que les tracés et garde les réglages.
    Si la figure n'a pas d'axe, HOLD en crée un.

    Syntaxe
       hold on
       hold off
       hold
       hold(ax,___)

    Exemples

       x = linspace(0, 2*pi);
       y1 = sin(x);  y2 = cos(x);
       plot(x, y1); hold on; plot(x, y2); hold off

    Voir aussi PLOT, FIGURE, CLA, NEWPLOT.
```

## `image`

```
IMAGE  Affiche une matrice comme une image.
    IMAGE(C) affiche C, chaque élément étant un indice dans la palette.
    IMAGE(X,Y,C) place l'image dans le repère : le premier et le dernier
    élément de X donnent le centre de ses colonnes extrêmes, ceux de Y le
    centre de ses lignes extrêmes. Un scalaire place C(1,1), chaque élément
    suivant une unité plus loin.
    IMAGE('CData',C,'XData',X,'YData',Y), la forme de bas niveau, ajoute
    l'image sans remplacer ce qui est tracé ni retourner l'axe des y.

    Syntaxe
       image(C)
       image(x,y,C)
       image('CData',C)

    Exemples
       image(magic(8)); colormap(gray); axis image
       plot([0 5], [0 5]); image('CData', magic(3), 'XData', [1 2], 'YData', [3 4]);

    Voir aussi IMAGESC, COLORMAP, COLORBAR, IMSHOW.
```

## `imagesc`

```
IMAGESC  Affiche une matrice en étalant ses valeurs sur toute la palette.
    IMAGESC(C) met le minimum de C au premier ton de la palette et son
    maximum au dernier : c'est la façon de regarder des données dont on
    ignore l'échelle.
    IMAGESC(C,[bas haut]) impose les bornes.

    Syntaxe
       imagesc(C)
       imagesc(C,[bas haut])
       imagesc(x,y,C)

    Exemples
       imagesc(randn(50)); colorbar

    Voir aussi IMAGE, COLORMAP, COLORBAR, AXIS.
```

## `ishold`

```
ISHOLD  L'état de « hold » sur l'axe courant.
    ISHOLD rend vrai quand les tracés s'ajoutent au lieu de remplacer,
    c'est-à-dire quand HOLD ON est en vigueur. Sur une figure sans axe,
    ISHOLD rend faux sans créer d'axe ; sans figure, il en crée une.

    Une fonction qui dessine par-dessus une figure — une grille, un
    repère — s'en sert pour laisser l'axe comme elle l'a trouvé : elle
    note l'état, met HOLD ON, trace, puis le remet.

    Syntaxe
       t = ishold
       t = ishold(ax)

    Exemples
       figure
       plot(1:10);
       ishold                 % faux
       hold on
       ishold                 % vrai
       hold off
       close

    Voir aussi HOLD, CLA, PLOT, SGRID.
```

## `legend`

```
LEGEND  Légende des courbes.
    LEGEND(ETIQ1,ETIQ2,...) nomme les courbes dans l'ordre où elles ont
    été tracées.
    LEGEND({ETIQ1,ETIQ2,...}) accepte une cellule.
    LEGEND('off') retire la légende.
    LEGEND(...,'Interpreter',I) choisit l'interprète des étiquettes :
    'tex' (le défaut, comme TITLE l'explique), 'none' ou 'latex'.

    Syntaxe
       legend(etiq1,...,etiqN)
       legend(cellule)
       legend('off')

    Exemples

       x = linspace(0, 1);
       y1 = x.^2;  y2 = sqrt(x);
       plot(x, y1, x, y2);
       legend('mesure', 'modèle');

    Voir aussi PLOT, TITLE, XLABEL, YLABEL.
```

## `light`

```
LIGHT  Source de lumière.
    LIGHT crée une lumière dans l'axe courant : blanche, à l'infini, dans
    la direction [1 0 1] (les défauts de MATLAB). Les surfaces et les
    patchs de l'axe s'en éclairent, selon LIGHTING et MATERIAL.
    LIGHT('Position',[X Y Z]) la place : pour une lumière à l'infini
    ('Style','infinite'), c'est la direction d'où elle vient ; pour une
    lumière locale ('Style','local'), le point d'où elle rayonne.
    'Color' règle sa couleur, 'Visible' l'éteint ('off').
    LIGHT(AX,...) la pose dans l'axe AX. LT = LIGHT(...) rend l'objet
    Light, dont on écrit les propriétés (LT.Color = 'r').
    Un nouveau tracé ou CLA retire les lumières, comme les courbes.

    Syntaxe
       light
       light('Position', p, 'Color', c, 'Style', s)
       light(ax, ...)
       lt = light(...)

    Exemples
       surf(peaks(30)); lt = light('Position', [-1 0 1]);
       lt.Style      % 'infinite'

    Voir aussi LIGHTING, MATERIAL, CAMLIGHT, SHADING.
```

## `lighting`

```
LIGHTING  Méthode d'éclairage des surfaces et des patchs.
    LIGHTING FLAT éclaire chaque face d'une seule teinte ; LIGHTING
    GOURAUD calcule la lumière aux sommets et la fond sur les faces ;
    LIGHTING NONE ne les éclaire plus. LIGHTING pose FaceLighting et
    EdgeLighting des surfaces et des patchs de l'axe courant (ou de l'axe
    AX). Sans lumière (LIGHT, CAMLIGHT), elle n'a pas d'effet visible.
    LIGHTING PHONG, que MATLAB a retiré, se lit GOURAUD et avertit.

    Syntaxe
       lighting flat | gouraud | none
       lighting(ax, ...)

    Exemples
       h = surf(peaks(30)); camlight; lighting gouraud
       h.FaceLighting      % 'gouraud'

    Voir aussi LIGHT, MATERIAL, CAMLIGHT, SHADING.
```

## `line`

```
LINE  Ajoute une courbe sans effacer ce qui est tracé.
    LINE(X,Y) ajoute une courbe à l'axe courant. Contrairement à PLOT,
    elle n'efface rien et ne touche ni au titre ni à la légende : c'est le
    tracé de bas niveau, celui qu'on emploie pour ajouter un repère à une
    figure déjà faite.

    LINE(X,Y,Z) la trace dans l'espace. Si X ou Y est une matrice, il
    trace une courbe par colonne. LINE seul va de (0,0) à (1,1).
    LINE(...,'Nom',valeur) règle les propriétés de la courbe : 'Color',
    'LineWidth', 'LineStyle', 'Marker'... Les données peuvent venir ainsi :
    LINE('XData',X,'YData',Y).
    LINE(AX,...) trace dans l'axe AX. P = LINE(...) rend les courbes.

    Syntaxe
       line
       line(x,y)
       line(x,y,z)
       line(___,'Nom',valeur,...)
       line(ax,___)
       p = line(___)

    Exemples
       figure
       plot(1:10);
       line([1 10], [5 5], 'Color', '#D95319', 'LineWidth', 2);
       line([5 5], [0 10], 'LineStyle', '--');
       close

    Voir aussi PLOT, XLINE, YLINE, HOLD, PATCH.
```

## `linkaxes`

```
LINKAXES  Tient égales les bornes de plusieurs axes.
    LINKAXES(AX) lie les bornes en x, y et z des axes du tableau AX : zoomer
    dans l'un ou écrire ses bornes les change dans tous. Les premières
    bornes communes contiennent celles de tous les axes.
    LINKAXES(AX,DIM) ne lie que 'x', 'y', 'z', 'xy', 'xz' ou 'yz'.
    LINKAXES(AX,'off') défait tous les liens de ces axes.

    Syntaxe
       linkaxes(ax)
       linkaxes(ax,dim)
       linkaxes(ax,'off')

    Exemples
       figure
       ax1 = subplot(2,1,1); plot(0:10, (0:10).^2);
       ax2 = subplot(2,1,2); plot(0:10, sqrt(0:10));
       linkaxes([ax1 ax2], 'x');
       ax1.XLim = [2 5];
       ax2.XLim                        % [2 5]
       close

    Voir aussi LINKPROP, SUBPLOT, XLIM, YLIM, AXIS.
```

## `loglog`

```
LOGLOG  Trace avec les deux axes en échelle logarithmique.
    LOGLOG(X,Y) est PLOT(X,Y) avec les deux axes logarithmiques : une loi
    de puissance y devient une droite.

    Syntaxe
       loglog(y)
       loglog(x,y)

    Exemples
       x = logspace(0, 3, 50);
       loglog(x, x.^-2); grid on

    Voir aussi SEMILOGX, SEMILOGY, PLOT.
```

## `material`

```
MATERIAL  Façon dont les surfaces renvoient la lumière.
    MATERIAL SHINY, DULL, METAL et DEFAULT posent les forces ambiante,
    diffuse et spéculaire, l'exposant de la tache et sa couleur
    (SpecularColorReflectance) des surfaces et des patchs de la figure
    courante, avec les valeurs de MATLAB :
       shiny    0.3  0.6  0.9  20  1
       dull     0.3  0.8  0.0  10  1
       metal    0.3  0.3  1.0  25  0.5
       default  0.3  0.6  0.9  10  1
    MATERIAL([KA KD KS]), MATERIAL([KA KD KS N]) et
    MATERIAL([KA KD KS N SC]) les donnent. MATERIAL(CIBLE,...) vise des
    axes, des surfaces ou des patchs.

    Syntaxe
       material shiny | dull | metal | default
       material([ka kd ks n sc])
       material(cible, ...)

    Exemples
       h = surf(peaks(30)); camlight; material dull
       h.SpecularStrength      % 0

    Voir aussi LIGHT, LIGHTING, CAMLIGHT.
```

## `matlibre_copier`

```
matlibre_copier  Copie un objet graphique dans un parent.
```

## `matlibre_cote_axe`

```
matlibre_cote_axe  Poignee d'un cote d'un axe a deux ordonnees.
```

## `matlibre_figures_ouvertes`

```
matlibre_figures_ouvertes  Numeros des figures ouvertes.
```

## `matlibre_getframe`

```
matlibre_getframe  Les pixels d'une figure ou d'un axe (interne a GETFRAME).
```

## `matlibre_lien`

```
matlibre_lien  Enregistre un lien de linkprop.
```

## `matlibre_lire_trace`

```
matlibre_lire_trace  Donnees, style et paires d'un trace.
```

## `matlibre_nouveau_trace`

```
matlibre_nouveau_trace  Prepare l'axe courant a un trace.
```

## `matlibre_objet`

```
matlibre_objet  Cree un ErrorBar, un Quiver, un Rectangle ou un Stem.
```

## `matlibre_outil_souris`

```
MATLIBRE_OUTIL_SOURIS  Outil de la souris dans la fenêtre d'une figure.
    Fonction interne de MatLibre, sans équivalent dans MATLAB.
    MATLIBRE_OUTIL_SOURIS(OUTIL) choisit l'outil de la figure courante :
    'zoom' (la loupe), 'pan' (la main), 'rotate3d' (la rotation), ou ''
    (les gestes par défaut : molette, glisser, double-clic). ZOOM ON, PAN ON
    et ROTATE3D ON s'en servent ; la fenêtre du bureau coche l'outil.
    O = MATLIBRE_OUTIL_SOURIS rend l'outil courant.

    Syntaxe
       matlibre_outil_souris(outil)
       o = matlibre_outil_souris

    Exemples
       plot(1:10); matlibre_outil_souris('zoom');
       o = matlibre_outil_souris   % 'zoom'

    Voir aussi ZOOM, PAN, ROTATE3D.
```

## `matlibre_patch`

```
MATLIBRE_PATCH  Faces d'un patch, sans effacer le tracé.
    Fonction interne : elle n'existe pas dans MATLAB. PATCH l'appelle
    avec les faces rangées en colonnes, MATLIBRE_PATCH(X,Y,Z,C,...), Z
    pouvant être vide. Elle lit X, Y, Z, C et les paires comme FILL3, mais
    ajoute les faces à l'axe sans effacer ni changer la vue, comme le
    PATCH de bas niveau de MATLAB.

    Syntaxe
       h = matlibre_patch(X,Y,Z,C,...)

    Exemples
       matlibre_patch([0 1 1], [0 0 1], [], 'r');

    Voir aussi PATCH, FILL3.
```

## `matlibre_region`

```
matlibre_region  Une bande a travers l'axe (interne a XREGION et YREGION).
```

## `matlibre_sorte`

```
matlibre_sorte  Donne sa classe a un objet trace.
```

## `matlibre_svg`

```
matlibre_svg  Rend la figure courante en SVG (texte).
```

## `mesh`

```
MESH  Maillage d'une surface, en perspective.
    MESH(Z) trace les arêtes de la grille de Z, aux nœuds (J, I).
    MESH(X,Y,Z) les place aux points (X,Y) : des vecteurs (colonnes et
    lignes de la grille) ou des matrices de la forme de Z.
    MESH(...,C) colore les arêtes par C au lieu de Z.
    Les faces sont blanches et cachent ce qui est derrière elles ; les
    arêtes prennent leur couleur dans la palette (CLIM). Les paires
    FaceColor, EdgeColor, FaceAlpha, LineStyle, LineWidth et DisplayName
    sont lues ; un axe neuf passe en VIEW(3).

    Syntaxe
       mesh(Z)
       mesh(X,Y,Z)
       mesh(X,Y,Z,C)
       h = mesh(...)
       mesh(ax,___)

    Exemples
       [X, Y] = meshgrid(-3:0.2:3);
       mesh(X, Y, peaks(X, Y));

    Voir aussi SURF, MESHC, MESHZ, SHADING, VIEW, PLOT3.
```

## `nexttile`

```
NEXTTILE  L'axe de la tuile suivante d'une disposition.
    NEXTTILE crée un axe dans la première tuile vide de la disposition de
    la figure courante, et le rend courant. Sans disposition, il en crée
    une, en 'flow'.

    NEXTTILE([R C]) prend un pavé de R lignes et C colonnes : le premier
    où tout est vide.
    NEXTTILE(K) va à la tuile K. Si un axe y a son coin, il devient
    courant ; s'il la recouvre seulement, un axe neuf le remplace.
    NEXTTILE(K,[R C]) va au pavé dont le coin est la tuile K.
    NEXTTILE('north'), 'south', 'east' et 'west' vont au bord : une tuile
    de plus autour de la grille, qui ne prend de la place qu'occupée.

    NEXTTILE(T,...) avance dans la disposition T.
    AX = NEXTTILE(...) rend l'axe.

    Une grille pleine, ou une tuile qui n'y tient pas, est une erreur.

    Syntaxe
       nexttile
       nexttile([r c])
       nexttile(k)
       nexttile(k,[r c])
       nexttile(t,...)
       ax = nexttile(...)

    Exemples
       figure
       tiledlayout(3, 3);
       grand = nexttile([2 2]); plot(1:10);
       a = nexttile; plot(rand(5, 1));
       b = nexttile; plot(rand(5, 1));
       [grand.Layout.Tile a.Layout.Tile b.Layout.Tile]     % 1  3  6
       nexttile(1);                        % revient au grand
       isequal(gca, grand)                 % 1
       close

    Voir aussi TILEDLAYOUT, SUBPLOT, AXES, GCA.
```

## `orderedcolors`

```
ORDEREDCOLORS  Couleurs d'une palette nommée.
    C = ORDEREDCOLORS(NOM) rend les couleurs de la palette, une par
    ligne : "gem", l'ordre par défaut des courbes, ou "reef".

    Syntaxe
       C = orderedcolors(nom)

    Exemples
       C = orderedcolors("gem");
       size(C)                         % 7  3
       C(1,:)                          % 0  0.4470  0.7410

    Voir aussi COLORORDER, LINES.
```

## `pcolor`

```
PCOLOR  Damier coloré : une case par élément.
    PCOLOR(C) colore une grille selon C.
    PCOLOR(X,Y,C) la place aux coordonnées (X,Y).

    Syntaxe
       pcolor(C)
       pcolor(X,Y,C)

    Exemples
       pcolor(peaks(30)); shading interp

    Voir aussi IMAGESC, SURF, CONTOUR, SHADING.
```

## `plot`

```
PLOT  Trace des courbes en deux dimensions.
    PLOT(Y) trace Y en fonction de son indice.
    PLOT(X,Y) trace Y en fonction de X.
    PLOT(X,Y,STYLE) impose la couleur, le style de trait et le marqueur.
    PLOT(X1,Y1,X2,Y2,...) trace plusieurs courbes.
    PLOT(...,'Nom',Valeur) règle 'LineWidth', 'Color', 'DisplayName'.
    PLOT(AX,...) trace dans l'axe AX au lieu de l'axe courant ; AX ne
    devient pas l'axe courant. Même règle pour SURF, MESH, SCATTER, HOLD,
    GRID, AXIS, CLA, XTICKS, XTICKLABELS et les autres tracés. La paire
    PLOT(...,'Parent',AX) fait de même.

    Le style est une chaîne : une couleur (b r g c m y k w), un style de
    trait (- -- : -.) et un marqueur (o + * . x s d), dans n'importe quel
    ordre. « 'r--o' » donne un trait rouge tireté à marqueurs ronds.

    Syntaxe
       plot(Y)
       plot(X,Y)
       plot(X,Y,style)
       plot(X1,Y1,...,Xn,Yn)
       plot(___,'Nom',Valeur)
       plot(ax,___)

    Exemples
       x = 0:0.01:2*pi;
       plot(x, sin(x));
       plot(x, sin(x), 'r--', x, cos(x), 'b');
       plot(x, sin(x), 'LineWidth', 2);

       hold on                    % superposer sans effacer
       plot(x, cos(x));
       hold off

    Voir aussi HOLD, XLABEL, YLABEL, TITLE, LEGEND, GRID, SUBPLOT, AXIS.
```

## `plot3`

```
PLOT3  Courbe en trois dimensions.
    PLOT3(X,Y,Z) trace la courbe passant par les points (X,Y,Z), vue en
    perspective : un axe neuf prend la vue par défaut de MATLAB (azimut
    -37,5, élévation 30, VIEW(3)) et sa grille. Des matrices de même forme
    tracent une courbe par colonne.
    PLOT3(X,Y,Z,STYLE) impose couleur, trait et marqueur ; plusieurs
    triplets se suivent. Les paires LineWidth, Color, DisplayName,
    LineStyle, Marker, MarkerSize, MarkerFaceColor et MarkerEdgeColor
    sont lues.
    H = PLOT3(...) rend les poignées : XData, YData et ZData sont les
    coordonnées données.

    Syntaxe
       plot3(x,y,z)
       plot3(x,y,z,style)
       plot3(X,Y,Z)
       h = plot3(...)

    Exemples
       t = linspace(0, 10*pi, 500);
       plot3(cos(t), sin(t), t);
       xlabel('x'); ylabel('y'); zlabel('t');

    Voir aussi PLOT, VIEW, MESH, SURF, SCATTER3, ZLABEL.
```

## `print`

```
PRINT  Enregistre une figure dans un fichier.
    PRINT(NOM,'-dpng') écrit la figure courante en PNG ; PRINT(NOM,'-dsvg')
    en SVG. Un nom sans extension reçoit celle du format ; sans '-d', le
    format se déduit de l'extension (SVG s'il n'y en a pas).
    PRINT(F,...) ou PRINT('-fN',...) enregistre la figure F, ou la figure N.
    PRINT(...,'-rR') trame à R points par pouce ; '-r0' prend la résolution
    de l'écran (96 : l'image a la taille de la figure en pixels). Sans
    '-r', 150 points par pouce, comme SAVEAS.
    CDATA = PRINT('-RGBImage') rend l'image tramée, un tableau uint8 de
    M × N × 3, au lieu de l'écrire.

    L'image est tramée par MatLibre lui-même, sans bibliothèque ni police
    du système : les textes y prennent une police de traits (Hershey).
    PRINT sans nom de fichier, qui imprime sous MATLAB, lève une erreur ;
    les formats autres que PNG et SVG aussi. Les options '-vector',
    '-image', '-painters', '-opengl', '-fillpage' et '-bestfit' sont
    acceptées sans effet.

    Syntaxe
       print(nom,format)
       print(f,nom,format)
       print(nom,format,'-rR')
       cdata = print('-RGBImage')

    Exemples
       figure('Visible', 'off');
       plot(1:10);
       nom = tempname();
       print(nom, '-dpng', '-r0');
       size(imread([nom '.png']))  % [600 800 3]
       delete([nom '.png']);
       cdata = print('-RGBImage', '-r48');
       size(cdata)                 % [300 400 3]
       close all;

    Voir aussi SAVEAS, EXPORTGRAPHICS, FIGURE, IMWRITE.
```

## `saveas`

```
SAVEAS  Enregistre une figure dans un fichier.
    SAVEAS(H,NOM) enregistre la figure H — ou celle qui porte l'objet
    graphique H, un axe par exemple — sous le nom donné ; le format se
    déduit de l'extension.
    SAVEAS(H,NOM,FORMAT) impose le format ; un nom sans extension reçoit
    celle du format.

    Deux formats : 'png', une image tramée à 150 points par pouce, à la
    taille de la figure à l'écran (un pixel de figure vaut 1/96 de pouce :
    une figure de 800 × 600 donne une image de 1250 × 938), et 'svg',
    vectoriel. Les autres formats de MATLAB ('jpeg', 'pdf', 'epsc'...)
    lèvent une erreur. Sans extension ni format, MATLAB écrit un .fig ;
    MatLibre écrit un .svg.

    Syntaxe
       saveas(h,nom)
       saveas(h,nom,format)

    Exemples
       f = figure('Visible', 'off');
       plot(1:10);
       nom = [tempname() '.png'];
       saveas(f, nom);
       size(imread(nom))           % [938 1250 3]
       delete(nom);
       close(f);

    Voir aussi PRINT, EXPORTGRAPHICS, SAVEFIG, FIGURE, GCF.
```

## `scatter`

```
SCATTER  Nuage de points.
    SCATTER(X,Y) place un cercle creux à chaque couple (X,Y), comme
    MATLAB.
    SCATTER(X,Y,SZ) règle l'aire des marqueurs, en points carrés (36 par
    défaut) : un nombre pour tous, ou un par point.
    SCATTER(X,Y,SZ,C) donne leur couleur : un nom ou un triplet pour
    tous, une valeur par point que la palette met à l'échelle (CLIM), ou
    une ligne RVB par point.
    SCATTER(..., 'filled') remplit les marqueurs de leur couleur, sans
    bord ; SCATTER(..., MARQUEUR) choisit la forme ('d', 's', '^'...).
    SCATTER(AX, ...) trace dans les axes AX. Les paires MarkerEdgeColor,
    MarkerFaceColor, LineWidth, DisplayName, SizeData et CData sont lues.

    Syntaxe
       scatter(x,y)
       scatter(x,y,sz)
       scatter(x,y,sz,c)
       scatter(...,'filled')
       scatter(...,marqueur)
       h = scatter(...)
       scatter(ax,___)

    Exemples

       scatter(randn(1,200), randn(1,200));
       x = rand(1,50);  y = rand(1,50);
       scatter(x, y, 36, 'r');
       scatter(x, y, 200 * y, x, 'filled'); colorbar

    Voir aussi PLOT, PLOT3, BAR.
```

## `scatter3`

```
SCATTER3  Nuage de points de l'espace.
    SCATTER3(X,Y,Z) place un cercle creux en chaque point (X,Y,Z), vu en
    perspective ; un axe neuf passe en VIEW(3).
    SCATTER3(X,Y,Z,SZ,C), 'filled', le marqueur et les paires suivent la
    même règle que SCATTER.

    Syntaxe
       scatter3(x,y,z)
       scatter3(x,y,z,sz,c)
       scatter3(...,'filled')
       h = scatter3(...)

    Exemples
       scatter3(randn(1,100), randn(1,100), randn(1,100), 30, 'filled');

    Voir aussi SCATTER, PLOT3, VIEW.
```

## `semilogx`

```
SEMILOGX  Trace avec l'axe des abscisses en échelle logarithmique.
    SEMILOGX(X,Y) est PLOT(X,Y) avec l'axe des x logarithmique.

    Syntaxe
       semilogx(y)
       semilogx(x,y)
       semilogx(x,y,style)

    Exemples

       f = logspace(0, 4, 200);
       h = 1 ./ (1 + 1i*f/100);
       semilogx(f, 20*log10(abs(h))); grid on

    Voir aussi SEMILOGY, LOGLOG, PLOT, LOGSPACE.
```

## `semilogy`

```
SEMILOGY  Trace avec l'axe des ordonnées en échelle logarithmique.
    SEMILOGY(X,Y) est PLOT(X,Y) avec l'axe des y logarithmique.

    Syntaxe
       semilogy(y)
       semilogy(x,y)

    Exemples
       semilogy(0:20, exp(-(0:20)/3));

    Voir aussi SEMILOGX, LOGLOG, PLOT.
```

## `set`

```
SET  Écrit une propriété d'un objet graphique.
    SET(H,'Nom',VALEUR) pose la propriété, sur chaque objet de H.
    SET(H,'N1',V1,'N2',V2) en pose plusieurs ; SET(H,S) celles que nomment
    les champs de la structure S.
    SET(H,NOMS,VALEURS) prend deux cellules : une ligne de VALEURS par
    objet, une colonne par nom.
    V = SET(H,'Nom') rend les valeurs possibles, une cellule vide quand
    elles ne se comptent pas ; S = SET(H) les propriétés qui se règlent,
    chacune avec ses valeurs. Sans sortie, elles s'affichent.

    SET règle aussi les propriétés des objets d'une classe qui dérive de
    matlab.mixin.SetGet, par leurs méthodes set.Nom ; voir GET pour les noms.

    Syntaxe
       set(h,'Nom',valeur)
       set(h,'N1',v1,'N2',v2)
       set(h,noms,valeurs)
       v = set(h,'Nom')
       s = set(h)

    Exemples
       plot(1:10);
       ax = gca;
       set(ax, 'XLim', [2 8]);
       get(ax, 'XLim')
       set(ax, 'XTick', [2 5 8], 'YGrid', 'on');
       h = plot(1:3, [1 2; 3 4; 5 6]);
       set(h, {'Tag'}, {'premiere'; 'seconde'});
       set(h(1), 'LineStyle')          % '-', '--', ':', '-.' et 'none'
       close all

    Voir aussi GET, GCA, GCF, AXIS.
```

## `setdisp`

```
SETDISP  Affiche les propriétés réglables d'un objet, pour SET.
    SET(H) sans autre argument ni sortie appelle SETDISP(H). Une classe qui
    dérive de matlab.mixin.SetGet la redéfinit pour choisir ce que SET
    montre.

    Syntaxe
       setdisp(h)

    Exemples
       t = timer('Name', 'essai');
       setdisp(t)
       delete(t)

    Voir aussi GETDISP, SET.
```

## `sgtitle`

```
SGTITLE  Titre commun à tous les axes d'une figure.
    SGTITLE(TEXTE) écrit TEXTE en haut de la figure, au milieu : TITLE
    nomme un axe, SGTITLE la figure entière. Les axes placés par SUBPLOT
    ou d'office descendent pour lui laisser la place. Une cellule fait
    plusieurs lignes, un nombre s'écrit comme avec '%g'.

    SGTITLE(CIBLE,TEXTE) le met dans une figure, un panneau ou un onglet.
    SGTITLE(...,'Nom',Valeur) règle l'aspect : 'Color', 'FontSize',
    'FontWeight' ('normal' d'office), 'HorizontalAlignment'...
    H = SGTITLE(...) rend l'objet ; DELETE(H) l'enlève.
    Un second SGTITLE récrit le premier.

    Une disposition en tuiles a son propre titre : TITLE(T,...).

    Syntaxe
       sgtitle(texte)
       sgtitle(cible,texte)
       sgtitle(...,'Nom',Valeur)
       h = sgtitle(...)

    Exemples
       figure
       subplot(1,2,1); plot(1:10);    title('montée');
       subplot(1,2,2); plot(10:-1:1); title('descente');
       h = sgtitle('Deux vues', 'Color', 'red');
       h.String                            % Deux vues
       close

    Voir aussi TITLE, SUBTITLE, SUBPLOT, TILEDLAYOUT.
```

## `shading`

```
SHADING  Rendu des mailles d'une surface.
    SHADING FACETED : une couleur par maille, bordée de noir (le défaut).
    SHADING FLAT : une couleur par maille, sans bord.
    SHADING INTERP : les couleurs des sommets fondues sur la maille, sans
    bord. MatLibre peint le dégradé en découpant chaque maille en petits
    morceaux unis (au plus cinq par côté) : le SVG d'une surface en
    shading interp pèse quelques fois celui de shading flat.
    Sur un maillage (MESH), le réglage porte sur les arêtes.
    SHADING(AX,...) agit sur l'axe AX. Le damier de PCOLOR, qui est une
    image dans MatLibre, n'en est pas changé.

    Syntaxe
       shading faceted | flat | interp
       shading(ax, ...)

    Exemples
       surf(peaks(40)); shading interp

    Voir aussi SURF, MESH, COLORMAP, LIGHTING.
```

## `stairs`

```
STAIRS  Trace en escalier.
    STAIRS(Y) relie les points par des paliers horizontaux.
    STAIRS(X,Y) place les paliers aux abscisses X.

    C'est le tracé d'un signal bloqué entre deux échantillons — la sortie
    d'un bloqueur d'ordre zéro, par exemple.

    Syntaxe
       stairs(y)
       stairs(x,y)

    Exemples
       stairs(0:10, rand(1,11));

    Voir aussi STEM, PLOT, BAR.
```

## `stem`

```
STEM  Trace un signal discret : une tige et un cercle par échantillon.
    STEM(Y) trace Y en fonction de son indice.
    STEM(X,Y) trace Y en fonction de X. Une matrice donne une suite par
    colonne.
    STEM(...,'filled') remplit les cercles.
    STEM(...,STYLE) prend une chaîne de style ; STEM(...,NOM,VALEUR) règle
    l'objet, dont 'BaseValue', la hauteur d'où partent les tiges.
    H = STEM(...) rend un objet Stem par suite.

    C'est le tracé naturel d'une suite : on voit les échantillons, pas une
    courbe continue qui n'existe pas entre eux.

    Syntaxe
       stem(y)
       stem(x,y)
       stem(___,'filled')
       stem(___,style)
       h = stem(___)

    Exemples
       n = 0:20;
       h = stem(n, 0.9.^n, 'filled');
       h.BaseValue = 0.5;

    Voir aussi STEM3, PLOT, STAIRS, BAR.
```

## `subplot`

```
SUBPLOT  Découpe la figure en une grille d'axes.
    SUBPLOT(M,N,P) découpe la figure en M lignes et N colonnes, et rend
    courant l'axe de rang P — numéroté ligne par ligne, de gauche à
    droite puis de haut en bas.
    SUBPLOT(M,N,P) sur un rang déjà occupé le rend simplement courant ;
    les axes que la case neuve recouvre disparaissent. P peut donner
    plusieurs rangs : l'axe va du premier au dernier.

    SUBPLOT(M,N,P,'replace') y met un axe neuf, à la place de celui qui
    s'y trouvait ; 'align' est le comportement d'office.
    SUBPLOT(M,N,P,AX) y met l'axe existant AX.
    SUBPLOT('Position',[G B L H]) met la boîte où l'on veut.
    SUBPLOT(...,Nom,Valeur,...) règle l'axe ; 'Parent' le met dans un
    panneau (UIPANEL) ou un onglet.
    SUBPLOT(AX) rend courant l'axe AX.

    Syntaxe
       subplot(m,n,p)
       subplot(mnp)
       subplot(m,n,p,'replace')
       subplot(m,n,p,ax)
       subplot('Position',[g b l h])
       ax = subplot(...,nom,valeur,...)

    Exemples

       f = (0:63) / 64;
       Y = fft(sin(2*pi*8*(0:63)/64));
       subplot(2,1,1); plot(f, abs(Y));   title('Amplitude');
       subplot(2,1,2); plot(f, angle(Y)); title('Phase');

       donnees = randn(50,4);
       figure
       for k = 1:4
           subplot(2,2,k); plot(donnees(:,k));
       end

       figure
       large = subplot(2,2,[1 2]);      % toute la première ligne
       round(large.Position(3), 3)      % 0.775

    Voir aussi TILEDLAYOUT, PLOT, FIGURE, HOLD, GCA, AXES, UIPANEL.
```

## `subtitle`

```
SUBTITLE  Sous-titre des axes, sous leur titre.
    SUBTITLE(TEXTE) écrit TEXTE sous le titre des axes courants, sans gras.
    SUBTITLE(CIBLE,TEXTE) le pose sur des axes ou sur une disposition
    TILEDLAYOUT.
    SUBTITLE(...,'Nom',Valeur) règle l'aspect, comme TITLE.
    H = SUBTITLE(...) rend l'objet, qui est aussi « AX.Subtitle ».

    Syntaxe
       subtitle(texte)
       subtitle(cible,texte)
       subtitle(...,'Nom',Valeur)
       h = subtitle(...)

    Exemples
       figure
       plot(1:10);
       title('Signal');
       h = subtitle('mesure du 3 mars', 'Color', 'blue');
       h.String                            % mesure du 3 mars
       get(get(gca, 'Title'), 'String')    % Signal
       close

    Voir aussi TITLE, SGTITLE, XLABEL, TILEDLAYOUT.
```

## `surf`

```
SURF  Surface pleine, en perspective.
    SURF(Z) trace la surface de Z sur la grille des nœuds (J, I).
    SURF(X,Y,Z) la place aux points (X,Y) : des vecteurs (colonnes et
    lignes de la grille) ou des matrices de la forme de Z.
    SURF(...,C) colore les sommets par C au lieu de Z.
    Chaque maille prend la couleur de son premier sommet dans la palette
    (CLIM), bordée de noir ; SHADING règle le rendu. Les mailles sont
    peintes de la plus lointaine à la plus proche. Les paires FaceColor
    ('flat', 'interp', 'none' ou une couleur), EdgeColor, FaceAlpha,
    LineStyle, LineWidth et DisplayName sont lues ; un axe neuf passe en
    VIEW(3), avec sa grille. H = SURF(...) rend la poignée : XData, YData,
    ZData et CData en matrices.

    Syntaxe
       surf(Z)
       surf(X,Y,Z)
       surf(X,Y,Z,C)
       surf(...,nom,valeur)
       h = surf(...)
       surf(ax,___)

    Exemples
       [X, Y] = meshgrid(-2:0.1:2);
       surf(X, Y, X.^2 - Y.^2); shading interp
       surf(peaks(30), 'EdgeColor', 'none'); view(45, 25); colorbar

    Voir aussi MESH, SURFC, SHADING, VIEW, COLORMAP, COLORBAR.
```

## `text`

```
TEXT  Écrit du texte dans les axes.
    TEXT(X,Y,TEXTE) place le texte au point (X,Y) ; TEXT(X,Y,Z,TEXTE) au
    point de l'espace (X,Y,Z), que la perspective projette.
    Pour un point, une cellule, un tableau de string ou une matrice de
    char donne les lignes du texte ; sprintf('\n') coupe aussi. Pour
    plusieurs points — X et Y des vecteurs —, une cellule donne le texte de
    chacun ; une cellule imbriquée, plusieurs lignes.
    TEXT(...,'Nom',Valeur) règle 'HorizontalAlignment' ('left' par défaut,
    'center', 'right'), 'VerticalAlignment' ('middle' par défaut, 'top',
    'cap', 'baseline', 'bottom'), 'Rotation' (en degrés, dans le sens
    trigonométrique), 'Color', 'FontSize', 'FontName', 'FontWeight'
    ('normal', 'bold'), 'FontAngle' ('normal', 'italic'), et la boîte du
    texte : 'BackgroundColor', 'EdgeColor', 'LineStyle', 'LineWidth',
    'Margin'. 'Interpreter' vaut 'tex' par défaut, comme TITLE l'explique.
    'Units' dit l'unité de 'Position' : 'data' par défaut ; 'normalized',
    'inches', 'centimeters', 'points', 'pixels' ou 'characters' se
    comptent depuis le coin bas gauche de l'axe. Donner 'Units' avant
    'Position'. 'Extent' rend la place que prend le texte, [gauche bas
    largeur hauteur] ; elle ne s'écrit pas.

    Syntaxe
       text(x,y,texte)
       text(x,y,z,texte)
       text(x,y,texte,'Nom',Valeur)

    Exemples
       plot(1:10);
       text(5, 5, 'ici', 'FontSize', 14, 'Color', 'r');
       text(2, 8, '\leftarrow y = x^2 au voisinage');
       text(7, 3, {'deux', 'lignes'}, 'HorizontalAlignment', 'center');
       text([1 2], [9 9], {'un', 'deux'});
       t = text(0.5, 0.9, 'en haut', 'Units', 'normalized', 'EdgeColor', 'k');
       t.Extent

    Voir aussi TITLE, XLABEL, LEGEND.
```

## `tiledlayout`

```
TILEDLAYOUT  Dispose plusieurs axes en tuiles, avec un titre commun.
    TILEDLAYOUT(M,N) prépare dans la figure courante une grille de M
    lignes et N colonnes. NEXTTILE y crée ensuite les axes, l'un après
    l'autre. La figure se vide de ses axes : la disposition les remplace.

    TILEDLAYOUT('flow') laisse la grille grandir à chaque axe, au plus
    près de la proportion 4:3 ; c'est aussi ce que fait TILEDLAYOUT seul.
    TILEDLAYOUT('vertical') empile les axes, TILEDLAYOUT('horizontal') les
    met côte à côte.

    T = TILEDLAYOUT(...) rend la disposition. TITLE(T,...), SUBTITLE(T,...),
    XLABEL(T,...) et YLABEL(T,...) écrivent autour de l'ensemble.

    TILEDLAYOUT(...,'Nom',Valeur) la règle :
       'TileSpacing'   l'espace entre les tuiles : 'loose' (d'office),
                       'compact', 'tight' ou 'none', qui colle les boîtes
       'Padding'       la marge autour : 'loose' (d'office), 'compact' ou
                       'tight'
       'TileIndexing'  'rowmajor' (d'office), les tuiles se comptent de
                       gauche à droite puis de haut en bas ;
                       'columnmajor', de haut en bas puis de gauche à droite
       'GridSize'      la grille ; ne se change que sans aucun axe
       'GridSizeChangedFcn'  ce qui s'appelle quand la grille change

    TILEDLAYOUT(PARENT,...) la met dans une figure, un panneau, un onglet
    ou une autre disposition ; « T.Layout.Tile » dit alors quelle tuile de
    sa mère elle occupe, « T.Layout.TileSpan » combien.

    La disposition place elle-même ses axes : leur 'Position' se lit, mais
    l'écrire est sans effet. « AX.Layout.Tile » et « AX.Layout.TileSpan »
    les déplacent. Une légende ou une barre de couleurs peut prendre une
    tuile à elle, ou un bord : « CB.Layout.Tile = 'east' ».

    Syntaxe
       tiledlayout(m,n)
       tiledlayout('flow')
       tiledlayout('vertical')
       tiledlayout('horizontal')
       tiledlayout(...,'Nom',Valeur)
       tiledlayout(parent,...)
       t = tiledlayout(...)

    Exemples
       figure
       t = tiledlayout(2, 2, 'TileSpacing', 'compact');
       nexttile; plot(1:10);
       nexttile; bar([3 1 2]);
       nexttile([1 2]); surf(peaks(20));
       cb = colorbar; cb.Layout.Tile = 'east';
       title(t, 'Trois vues'); xlabel(t, 'commun aux trois');
       t.GridSize                          % 2  2
       close

       figure
       t = tiledlayout('flow');
       for k = 1:5, nexttile; plot(rand(5, 1)); end
       t.GridSize                          % 3  2
       close

    Voir aussi NEXTTILE, SUBPLOT, SGTITLE, TITLE, COLORBAR, FIGURE.
```

## `title`

```
TITLE  Titre des axes.
    TITLE(TEXTE) écrit un titre au-dessus des axes courants, en gras ;
    une cellule ou un tableau de string, une ligne par élément.
    TITLE(AX,TEXTE) le pose sur les axes AX.
    TITLE(TEXTE,'Nom',Valeur) règle l'aspect : 'Color', 'FontSize',
    'FontName', 'FontWeight' ('bold' par défaut, 'normal'), 'FontAngle',
    'BackgroundColor', 'EdgeColor', 'Interpreter', 'Visible'...
    TITLE(TEXTE,SOUSTITRE) écrit aussi le sous-titre, comme SUBTITLE ; les
    paires valent alors pour les deux.
    TITLE(T,...) donne son titre à une disposition TILEDLAYOUT.
    H = TITLE(...) rend l'objet, pour le changer après coup ; [H,S] =
    TITLE(...) rend aussi celui du sous-titre.
    « AX.TitleHorizontalAlignment » met les deux à gauche ('left'), au
    milieu ('center', d'office) ou à droite ('right').
    Comme dans MATLAB, le texte passe par l'interprète TeX : « x^2 » met
    le 2 en exposant, « Z_L » le L en indice, « x_{max} » tout un groupe,
    « \alpha », « \pi », « \leq », « \infty »... écrivent leur symbole,
    « \bf » et « \it » passent en gras et en italique, « \color{red} »
    colore la suite, « \_ » écrit un souligné. 'Interpreter','none' écrit
    le texte tel quel ; 'latex' le lit comme du TeX, sans les dollars.

    Syntaxe
       title(texte)
       title(texte,soustitre)
       title(cible,...)
       title(...,'Nom',Valeur)
       [h,s] = title(...)

    Exemples
       plot(1:10); title('Ma courbe');
       title(sprintf('n = %d', 10));
       title('Grand', 'FontSize', 16, 'Color', 'b', 'FontWeight', 'normal');
       title({'Première ligne', 'Seconde ligne'});
       title('Réponse en \omega, gain K_p^2');
       title('nom_de_fichier.m', 'Interpreter', 'none');
       title('Tension', 'mesurée le 3 mars');

    Voir aussi SUBTITLE, SGTITLE, XLABEL, YLABEL, ZLABEL, LEGEND, TEXT.
```

## `view`

```
VIEW  Point de vue d'un tracé tridimensionnel.
    VIEW(AZ,EL) ou VIEW([AZ EL]) pose l'azimut — la rotation autour de
    l'axe des z, comptée depuis l'axe des y négatifs — et l'élévation, en
    degrés. VIEW(2) demande la vue de dessus (0, 90), celle d'un tracé
    plan ; VIEW(3) la vue par défaut de MATLAB (-37,5, 30). VIEW([X Y Z])
    regarde depuis la direction donnée. [AZ,EL] = VIEW rend la vue.
    La projection est orthographique, celle de VIEWMTX ; la boîte est
    étirée pour remplir l'axe, sauf sous AXIS EQUAL.

    Syntaxe
       view(az,el)
       view([az el])
       view(2)
       view(3)
       [az,el] = view

    Exemples
       figure
       surf(peaks(20));
       view(45, 25);
       [az, el] = view                 % 45 et 25
       view(2);
       close

    Voir aussi ZLIM, SURF, MESH, PLOT3, AXIS.
```

## `xlabel`

```
XLABEL  Étiquette de l'axe des abscisses.
    XLABEL(TEXTE) nomme l'axe des x des axes courants ; XLABEL(AX,TEXTE)
    celui des axes AX. Le texte passe par l'interprète TeX, comme TITLE
    l'explique ; 'Interpreter','none' l'écrit tel quel. 'Color',
    'FontSize', 'FontWeight', 'FontAngle'... en règlent l'aspect.

    Syntaxe
       xlabel(texte)
       xlabel(texte,'Nom',Valeur)

    Exemples

       t = 0:0.01:1;
       y = sin(2*pi*5*t);
       plot(t, y); xlabel('temps (s)'); ylabel('amplitude');
       xlabel('\omega (rad/s)', 'FontWeight', 'bold');

    Voir aussi YLABEL, ZLABEL, TITLE, LEGEND.
```

## `xlim`

```
XLIM  Bornes de l'axe des abscisses.
    XLIM([min max]) impose les bornes.
    L = XLIM rend les bornes courantes.
    XLIM AUTO revient au calcul automatique ; XLIM MANUAL fige les bornes
    qu'on voit. M = XLIM('mode') rend 'auto' ou 'manual'. XLIM(AX, ...)
    vise l'axe AX.

    Syntaxe
       xlim([min max])
       l = xlim
       xlim auto
       xlim manual
       m = xlim('mode')
       xlim(ax, ...)

    Exemples
       plot(0:100); xlim([20 60]);
       l = xlim
       xlim('mode')    % 'manual'

    Voir aussi YLIM, AXIS, GRID.
```

## `xline`

```
XLINE  Droite verticale sur toute la hauteur de l'axe.
    XLINE(X) trace une droite verticale à l'abscisse X. Elle traverse tout
    l'axe et le suit : contrairement à un tracé de deux points, elle ne
    change pas les bornes et reste entière quand elles bougent.

    XLINE(X,STYLE) prend une chaîne de style, comme PLOT.
    XLINE(X,STYLE,TEXTE) écrit une étiquette le long de la droite.

    X peut être un vecteur : autant de droites.

    XLINE(...,'Nom',Valeur) règle l'étiquette : 'LabelOrientation'
    ('aligned' par défaut, de bas en haut le long de la droite, ou
    'horizontal'), 'LabelHorizontalAlignment' ('right' par défaut, 'left',
    ou 'center', qui coupe la droite), 'LabelVerticalAlignment' ('top',
    'middle', 'bottom'), 'LabelColor', 'FontSize'... ; et la droite :
    'Color', 'LineWidth' (0.5), 'Alpha' (0.7), 'Layer' ('bottom' sous les
    courbes, 'top' par-dessus). 'Value' la déplace.

    Syntaxe
       xline(x)
       xline(x,style)
       xline(x,style,texte)
       xline(...,'Nom',Valeur)

    Exemples
       figure
       plot(1:10);
       xline(5);                       % la mediane
       xline([2 8], ':k');             % deux reperes
       xline(3, '--r', 'seuil');       % avec son nom
       d = xline(6, '-', 'ici', 'LabelOrientation', 'horizontal');
       d.Value = 7;
       close

    Voir aussi YLINE, PLOT, GRID, XLIM, LINE.
```

## `xticklabels`

```
XTICKLABELS  Étiquettes des graduations en abscisse.
    XTICKLABELS(C) écrit les textes de C sous les graduations, dans l'ordre,
    au lieu des nombres. C est une cellule de textes ou un tableau de
    chaînes. Les graduations sont alors figées ; celles qui n'ont pas reçu
    d'étiquette en ont une vide. XTICKLABELS({}) n'en montre aucune.

    XTICKLABELS sans argument rend les étiquettes montrées, une par ligne
    d'une cellule. XTICKLABELS('auto') rend les nombres, XTICKLABELS('manual')
    fige les étiquettes, XTICKLABELS('mode') dit lequel est en cours.

    Les étiquettes vont avec les graduations : poser les unes sans les
    autres donne un axe qui ment. On écrit donc XTICKS puis XTICKLABELS.

    Par la propriété, AX.XTICKLABEL = C, les étiquettes se répètent s'il en
    manque.

    Syntaxe
       xticklabels(c)
       c = xticklabels
       xticklabels('auto')
       m = xticklabels('mode')
       xticklabels(ax,___)

    Exemples
       figure
       bar([3 1 2]);
       xticks([1 2 3]);
       xticklabels({'lundi', 'mardi', 'mercredi'});
       numel(xticklabels)              % 3
       xticklabels('mode')             % 'manual'
       close

    Voir aussi XTICKS, YTICKLABELS, BAR, SET.
```

## `xticks`

```
XTICKS  Graduations de l'axe des abscisses.
    XTICKS(V) place les graduations aux valeurs de V, un vecteur croissant,
    au lieu de les laisser choisir ; XTICKS([]) n'en montre aucune.

    XTICKS sans argument rend les graduations que montre le tracé, même
    choisies d'office.

    XTICKS('auto') rend le choix automatique, XTICKS('manual') fige les
    graduations montrées, XTICKS('mode') dit lequel des deux est en cours.

    Syntaxe
       xticks(v)
       v = xticks
       xticks('auto')
       xticks('manual')
       m = xticks('mode')
       xticks(ax,___)

    Exemples
       figure
       plot(1:10);
       xticks([1 5 10]);
       xticks                          % 1  5  10
       xticks('mode')                  % 'manual'
       xticks('auto');
       close

    Voir aussi YTICKS, XTICKLABELS, XLIM, GRID, SET.
```

## `ylabel`

```
YLABEL  Étiquette de l'axe des ordonnées.
    YLABEL(TEXTE) nomme l'axe des y des axes courants ; YLABEL(AX,TEXTE)
    celui des axes AX. Le texte passe par l'interprète TeX, comme TITLE
    l'explique.

    Syntaxe
       ylabel(texte)
       ylabel(texte,'Nom',Valeur)

    Exemples

       f = logspace(0, 3, 100);
       module = 1 ./ sqrt(1 + (f/100).^2);
       plot(f, module); ylabel('|H(f)|');

    Voir aussi XLABEL, ZLABEL, TITLE.
```

## `ylim`

```
YLIM  Bornes de l'axe des ordonnées.
    YLIM([min max]) impose les bornes.
    L = YLIM rend les bornes courantes.
    YLIM AUTO revient au calcul automatique.

    Syntaxe
       ylim([min max])
       l = ylim
       ylim auto

    Exemples
       plot(randn(1,100)); ylim([-3 3]);

    Voir aussi XLIM, AXIS, GRID.
```

## `yline`

```
YLINE  Droite horizontale sur toute la largeur de l'axe.
    YLINE(Y) trace une droite horizontale à l'ordonnée Y. Comme XLINE,
    elle suit les bornes de l'axe au lieu de les imposer : c'est ce qu'il
    faut pour marquer un seuil, une consigne, un zéro.

    YLINE(Y,STYLE), YLINE(Y,STYLE,TEXTE) et YLINE(...,'Nom',Valeur) comme
    pour XLINE ; 'LabelVerticalAlignment','middle' coupe la droite.

    Syntaxe
       yline(y)
       yline(y,style)
       yline(y,style,texte)

    Exemples
       figure
       plot(sin(linspace(0, 6, 100)));
       yline(0);                       % l'axe des zeros
       yline([-1 1], ':');             % les saturations
       yline(0.7, '--r', 'consigne');
       close

    Voir aussi XLINE, PLOT, GRID, YLIM.
```

## `yticklabels`

```
YTICKLABELS  Étiquettes des graduations en ordonnée.
    YTICKLABELS(C) écrit les textes de C en regard des graduations, et les
    fige ; YTICKLABELS({}) n'en montre aucune. YTICKLABELS sans argument les
    rend, YTICKLABELS('auto') rend les nombres, YTICKLABELS('manual') les
    fige, YTICKLABELS('mode') dit lequel est en cours.

    Syntaxe
       yticklabels(c)
       c = yticklabels
       yticklabels('auto')
       m = yticklabels('mode')

    Exemples
       figure
       bar([1 2 3]);
       yticks([1 2 3]);
       yticklabels({'bas', 'milieu', 'haut'});
       numel(yticklabels)              % 3
       close

    Voir aussi YTICKS, XTICKLABELS, YLIM.
```

## `yticks`

```
YTICKS  Graduations de l'axe des ordonnées.
    YTICKS(V) place les graduations aux valeurs de V, YTICKS([]) n'en montre
    aucune. YTICKS sans argument les rend, YTICKS('auto') rend le choix
    automatique, YTICKS('manual') le fige, YTICKS('mode') dit lequel est en
    cours.

    Syntaxe
       yticks(v)
       v = yticks
       yticks('auto')
       m = yticks('mode')

    Exemples
       figure
       plot([0 5 10]);
       yticks(0:2:10);
       numel(yticks)                   % 6
       close

    Voir aussi XTICKS, YTICKLABELS, YLIM, GRID.
```

## `yyaxis`

```
YYAXIS  Second axe des ordonnées, à droite.
    YYAXIS LEFT et YYAXIS RIGHT choisissent le côté actif de l'axe
    courant : les tracés qui suivent s'y rangent, et YLIM, YLABEL, YTICKS
    et YTICKLABELS le visent. Le premier appel range à gauche ce qui est
    déjà tracé. Chaque côté a ses bornes, ses graduations, son étiquette
    et sa couleur — la première de MATLAB à gauche, la deuxième à droite
    —, que prennent ses courbes et son axe. Un tracé sans HOLD ON ne
    remplace que les courbes de son côté.
    YYAXIS(AX,...) agit sur l'axe AX ; CLA revient à un seul axe.

    Syntaxe
       yyaxis left
       yyaxis right
       yyaxis(ax, ...)

    Exemples
       figure
       x = 0:0.1:10;
       yyaxis left;  plot(x, sin(x));  ylabel('sinus');
       yyaxis right; plot(x, 1000 * exp(-x)); ylabel('exponentielle');
       ylim                              % [0 1000], celles de droite
       close

    Voir aussi PLOTYY, YLIM, YLABEL, HOLD.
```

## `zlabel`

```
ZLABEL  Étiquette de l'axe des cotes.
    ZLABEL(TEXTE) nomme l'axe des z des axes courants, le long de l'arête
    verticale de la boîte. Le texte passe par l'interprète TeX, comme
    TITLE l'explique.

    Syntaxe
       zlabel(texte)
       zlabel(ax,texte)
       zlabel(texte,'Nom',Valeur)

    Exemples

       t = linspace(0, 10*pi, 300);
       x = cos(t);  y = sin(t);  z = t;
       plot3(x, y, z); zlabel('hauteur');

    Voir aussi XLABEL, YLABEL, PLOT3, SURF, MESH.
```

## `zlim`

```
ZLIM  Bornes de l'axe des cotes.
    ZLIM([BAS HAUT]) pose les bornes de l'axe des z ; ZLIM sans argument
    les rend : celles qu'on a posées, ou l'étendue des z des tracés de
    l'espace, arrondie aux graduations. ZLIM('auto') revient au choix
    automatique, ZLIM('manual') fige les bornes du moment.
    ZLIM(AX,...) agit sur l'axe AX.

    Syntaxe
       zlim([bas haut])
       zlim('auto')
       v = zlim

    Exemples
       figure
       surf(peaks(20));
       zlim([-10 10]);
       zlim                            % [-10 10]
       close

    Voir aussi XLIM, YLIM, AXIS, VIEW.
```

## `zticklabels`

```
ZTICKLABELS  Textes des graduations de l'axe des z.
    ZTICKLABELS(C) écrit les textes de la cellule C sous les graduations
    de l'axe des z, dans l'ordre ; ZTICKLABELS les rend ;
    ZTICKLABELS('auto') rend les nombres.

    Syntaxe
       zticklabels(c)
       c = zticklabels

    Exemples
       figure
       surf(peaks(20));
       zticks([-5 0 5]);
       zticklabels({'bas', 'zero', 'haut'});
       close

    Voir aussi ZTICKS, XTICKLABELS, YTICKLABELS.
```

## `zticks`

```
ZTICKS  Graduations de l'axe des z.
    ZTICKS(V) pose les graduations de l'axe des z ; ZTICKS rend celles
    que montre le tracé, même choisies d'office ; ZTICKS('auto') revient
    au choix automatique.

    Syntaxe
       zticks(v)
       zticks('auto')
       v = zticks

    Exemples
       figure
       surf(peaks(20));
       zticks([-5 0 5]);
       zticks                          % [-5 0 5]
       close

    Voir aussi XTICKS, YTICKS, ZTICKLABELS, ZLIM.
```

