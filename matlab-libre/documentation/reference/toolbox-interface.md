# Toolbox `interface`

```
% Interface — applications à fenêtres.
%
% Une application crée sa fenêtre avec uifigure, y pose des composants, et
% leur donne des rappels. Au bureau, la fenêtre s'affiche et les gestes de
% l'utilisateur lancent les rappels. Sans bureau, les composants gardent
% leur état et se manient par programme : une application se teste donc en
% ligne de commande.
%
% Fenêtre et disposition
%   uifigure       - Fenêtre d'application
%   uigridlayout   - Grille qui range les composants
%   uipanel        - Panneau
%   uitabgroup     - Groupe d'onglets
%   uitab          - Onglet
%   focus          - Donne le clavier à un composant
%   scroll         - Fait défiler un conteneur, une liste, un arbre, un tableau
%   isInScrollView - Un composant se voit-il dans son conteneur ?
%   closeApp       - Supprime une fenêtre et ses composants
%
% Composants
%   uibutton       - Bouton à presser, ou à deux états
%   uilabel        - Texte
%   uieditfield    - Champ de texte ou de nombre
%   uitextarea     - Zone de texte à plusieurs lignes
%   uispinner      - Champ de nombre à deux flèches
%   uidatepicker   - Champ de date, et son calendrier
%   uicolorpicker  - Choix de couleur
%   uicheckbox     - Case à cocher
%   uiradiobutton  - Bouton radio
%   uitogglebutton - Bouton bascule
%   uiswitch       - Interrupteur
%   uidropdown     - Liste déroulante
%   uilistbox      - Zone de liste
%   uislider       - Curseur, à un ou deux pouces
%   uiknob         - Bouton rotatif, gradué ou à positions
%   uiaxes         - Axes
%   uitable        - Tableau de données
%   uistyle        - Style pour une partie d'un tableau, d'un arbre, d'une liste
%   addStyle       - Pose un style sur un composant
%   removeStyle    - Retire des styles
%   uitree         - Arbre, avec ou sans cases à cocher
%   uitreenode     - Nœud d'un arbre
%   expand         - Déplie un arbre ou un nœud
%   collapse       - Replie un arbre ou un nœud
%   move           - Déplace un nœud
%   uimenu         - Menu en haut d'une figure, ou ligne d'un menu
%   uicontextmenu  - Menu qui s'ouvre d'un clic droit
%   open           - Ouvre un menu contextuel, ou un fichier
%   uiimage        - Image, à montrer ou à cliquer
%   uihyperlink    - Lien vers une page
%   uitoolbar      - Barre d'outils en haut d'une figure
%   uipushtool     - Bouton d'une barre d'outils
%   uitoggletool   - Bouton à deux états d'une barre d'outils
%   uigauge        - Cadran
%   uilamp         - Voyant
%
% Dialogue et attente
%   uialert        - Montre un message dans la fenêtre
%   uiconfirm      - Pose une question dans la fenêtre
%   uiprogressdlg  - Montre où en est un calcul
%   uiwait         - Attend uiresume ou la fermeture d'une figure
%   uiresume       - Reprend ce qu'uiwait suspend
```

## `addStyle`

```
ADDSTYLE Pose un style sur un composant, ou sur une de ses parties.
  ADDSTYLE(COMP,S) pose sur tout le composant COMP, un UITABLE, un UITREE,
  un UILISTBOX ou un UIDROPDOWN d'une fenêtre UIFIGURE, le style S que
  UISTYLE a créé.
  ADDSTYLE(COMP,S,CIBLE,INDICE) le pose sur une partie :
     un tableau : 'row' ou 'column' et des numéros, 'cell' et une matrice
        [ligne colonne ; ...] ; pour une table, 'column' et des noms ;
     un arbre : 'node' ou 'subtree' et des nœuds, 'level' et des niveaux ;
     une liste : 'item' et des numéros.

  Le dernier style posé l'emporte là où plusieurs disent la même chose.
  COMP.StyleConfigurations les énumère dans l'ordre. Changer S ensuite ne
  change pas le composant.

  Exemple :
     f = uifigure;
     t = uitable(f, 'Data', magic(4));
     addStyle(t, uistyle('BackgroundColor', 'cyan'), 'row', [1 3])
     t.StyleConfigurations
     close(f)

  Voir aussi UISTYLE, REMOVESTYLE, UITABLE, UITREE.
```

## `closeApp`

```
CLOSEAPP Supprime une fenêtre d'application et ses composants.
  CLOSEAPP(F) supprime la fenêtre F, créée par UIFIGURE, sans passer par
  son CloseRequestFcn. CLOSEAPP sans argument supprime la figure courante.

  Propre à MatLibre : dans MATLAB, on écrit DELETE(F), ou CLOSE(F) pour
  que CloseRequestFcn soit appelé.

  Exemple :
     f = uifigure('Name', 'essai');
     uibutton(f, 'Text', 'ok');
     closeApp(f);
     isvalid(f)                      % false

  Voir aussi UIFIGURE, CLOSE, DELETE.
```

## `collapse`

```
COLLAPSE Replie un arbre ou un nœud.
  COLLAPSE(T) replie les nœuds de premier niveau de T, un UITREE. Ceux
  qu'ils cachent gardent leur état.
  COLLAPSE(N) replie le nœud N, un UITREENODE.
  COLLAPSE(...,'all') replie aussi tout ce qu'ils portent.

  Le rappel NodeCollapsedFcn n'est pas lancé : il répond à l'utilisateur.

  Exemple :
     f = uifigure;
     t = uitree(f);
     n = uitreenode(t, 'Text', 'Sports');
     uitreenode(n, 'Text', 'Course');
     expand(t)
     collapse(t)
     close(f)

  Voir aussi EXPAND, MOVE, UITREE, UITREENODE.
```

## `expand`

```
EXPAND Déplie un arbre ou un nœud.
  EXPAND(T) déplie les nœuds de premier niveau de T, un UITREE.
  EXPAND(N) déplie le nœud N, un UITREENODE.
  EXPAND(...,'all') déplie aussi tout ce qu'ils portent.

  Le rappel NodeExpandedFcn n'est pas lancé : il répond à l'utilisateur.

  Exemple :
     f = uifigure;
     t = uitree(f);
     n = uitreenode(t, 'Text', 'Sports');
     uitreenode(n, 'Text', 'Course');
     expand(t, 'all')
     close(f)

  Voir aussi COLLAPSE, MOVE, UITREE, UITREENODE.
```

## `focus`

```
FOCUS Donne le clavier à un composant d'une fenêtre d'application.
  FOCUS(C) met la fenêtre du composant C devant les autres et lui donne le
  clavier : un bouton se presse alors par la barre d'espace, un champ se
  remplit sans qu'on le clique.

  Un conteneur, un UILABEL, un UIGAUGE ne le reçoivent pas : FOCUS lève une
  erreur. Un composant invisible ou inactif le laisse où il est.

  Exemple :
     f = uifigure;
     champ = uieditfield(f);
     focus(champ)
     close(f)

  Voir aussi UIFIGURE, UIBUTTON, UITEXTAREA, SCROLL.
```

## `isInScrollView`

```
ISINSCROLLVIEW Dit si un composant se voit dans un conteneur qui défile.
  TF = ISINSCROLLVIEW(C,COMP) vaut true si une partie au moins du composant
  COMP se voit dans le conteneur C, à sa taille et à sa place du moment.
  Pour un vecteur de composants, TF en a la taille.

  Exemple :
     f = uifigure('Position', [680 558 300 300], 'Scrollable', 'on');
     s = uispinner(f, 'Position', [400 150 100 22]);
     isInScrollView(f, s)            % 0
     scroll(f, 'right')
     isInScrollView(f, s)            % 1
     close(f)

  Voir aussi SCROLL, UIFIGURE, UIGRIDLAYOUT, UIPANEL.
```

## `matlibre_options_dialogue`

```
MATLIBRE_OPTIONS_DIALOGUE Lit les couples nom-valeur d'UIALERT et d'UICONFIRM.
  O = MATLIBRE_OPTIONS_DIALOGUE(FONCTION,ARGUMENTS,O) écrit dans la
  structure O, qui porte les valeurs par défaut, les couples de la cellule
  ARGUMENTS. Un nom que O n'a pas est refusé.

  Fonction interne : elle n'existe pas dans MATLAB.

  Exemple :
     o = matlibre_options_dialogue('uialert', {'icon', 'info'}, ...
                                   struct('Icon', 'error'));
     o.Icon                          % 'info'

  Voir aussi UIALERT, UICONFIRM.
```

## `matlibre_table_styles`

```
MATLIBRE_TABLE_STYLES La table que rend StyleConfigurations.
  T = MATLIBRE_TABLE_STYLES(POSES) fait des styles POSES, une cellule de
  lignes {cible, indice, style}, une table de variables Target,
  TargetIndex et Style.

  Fonction interne : elle n'existe pas dans MATLAB.

  Exemple :
     T = matlibre_table_styles({'row', 3, uistyle('FontColor', 'r')});
     T.TargetIndex{1}                % 3

  Voir aussi ADDSTYLE, REMOVESTYLE.
```

## `matlibre_tableau_cases`

```
MATLIBRE_TABLEAU_CASES Ce qu'un UITABLE montre d'une table.
  [CASES,GENRES,NOMS,LIGNES,CHOIX] = MATLIBRE_TABLEAU_CASES(T) rend les
  cases de la table T, une colonne par variable : un nombre ou un logique
  tel quel, le texte du reste. GENRES a une lettre par case : 'v' pour une
  valeur, 't' pour un texte qui se corrige, 'f' pour un texte figé (une
  durée, une variable à plusieurs colonnes). NOMS et LIGNES sont les noms
  des variables et des lignes ; CHOIX{K} les catégories de la variable K,
  ou {} si elle n'est pas catégorielle.

  Fonction interne : elle n'existe pas dans MATLAB.

  Exemple :
     T = table([1; 2], {'a'; 'b'}, 'VariableNames', {'N', 'Nom'});
     [c, g] = matlibre_tableau_cases(T);
     c{2, 2}                         % 'b'
     g                               % ['vt'; 'vt']

  Voir aussi UITABLE, TABLE.
```

## `matlibre_tableau_editer`

```
MATLIBRE_TABLEAU_EDITER Écrit dans les données d'un UITABLE ce qu'on y tape.
  [D,NEUVE,AVANT,MESSAGE] = MATLIBRE_TABLEAU_EDITER(D,I,J,SAISIE,FORMAT)
  met SAISIE, un texte ou l'état logique d'une case à cocher, dans la case
  (I,J) de D, une matrice, une cellule ou une table, dans le type que D et
  le FORMAT de la colonne demandent. NEUVE est la valeur écrite, AVANT
  celle qu'elle remplace. Si la saisie ne convient pas, D ne change pas,
  NEUVE est vide et MESSAGE dit pourquoi.

  Fonction interne : elle n'existe pas dans MATLAB.

  Exemple :
     d = matlibre_tableau_editer([1 2; 3 4], 2, 1, '7.5', '');
     d(2, 1)                         % 7.5
     [d, v] = matlibre_tableau_editer({1, 'a'}, 1, 2, 'b', '');
     v                               % 'b'

  Voir aussi UITABLE, STR2DOUBLE.
```

## `matlibre_tableau_ordre`

```
MATLIBRE_TABLEAU_ORDRE L'ordre des lignes d'un UITABLE trié par une colonne.
  ORDRE = MATLIBRE_TABLEAU_ORDRE(D,J,DESCENDANT) range les lignes de D selon
  sa colonne J, comme SORT ; à égalité, elles gardent leur ordre.

  Fonction interne : elle n'existe pas dans MATLAB.

  Exemple :
     matlibre_tableau_ordre([4 9; 7 1; 2 3], 1, false)    % [3 1 2]

  Voir aussi UITABLE, SORT, MATLIBRE_TABLEAU_VUE.
```

## `matlibre_tableau_triables`

```
MATLIBRE_TABLEAU_TRIABLES Les colonnes d'un UITABLE qui peuvent se trier.
  T = MATLIBRE_TABLEAU_TRIABLES(D) a un logique par colonne de D, une
  matrice, une cellule ou une table. Une colonne en cellule ne se trie que
  si elle n'a que des nombres, ou que des textes ; une variable de table à
  plusieurs colonnes ne se trie pas.

  Fonction interne : elle n'existe pas dans MATLAB.

  Exemple :
     matlibre_tableau_triables({1, 'a', 2; 3, 'b', 'c'})   % [1 1 0]

  Voir aussi UITABLE, MATLIBRE_TABLEAU_ORDRE.
```

## `matlibre_tableau_vue`

```
MATLIBRE_TABLEAU_VUE Les données d'un UITABLE, dans l'ordre de l'écran.
  V = MATLIBRE_TABLEAU_VUE(D,LIGNES,COLONNES) rend D, une matrice, une
  cellule ou une table, ses lignes et ses colonnes rangées dans cet ordre.
  Un ordre vide laisse celui de D ; une colonne qui n'a qu'un nom, et pas
  de données, n'y est pas.

  Fonction interne : elle n'existe pas dans MATLAB.

  Exemple :
     matlibre_tableau_vue([4 9; 7 1; 2 3], [3 1 2], [])   % [2 3; 4 9; 7 1]

  Voir aussi UITABLE, MATLIBRE_TABLEAU_ORDRE.
```

## `move`

```
MOVE Déplace un nœud d'arbre.
  MOVE(N,FRERE) place le nœud N juste après le nœud FRERE.
  MOVE(N,FRERE,'before') le place juste avant ; 'after' est la place par
  défaut. N emporte les nœuds qu'il porte.

  Si FRERE a un autre parent, N change de parent.

  Exemple :
     f = uifigure;
     t = uitree(f);
     a = uitreenode(t, 'Text', 'Coureurs');
     b = uitreenode(t, 'Text', 'Cyclistes');
     move(b, a, 'before')
     t.Children(1).Text              % 'Cyclistes'
     close(f)

  Voir aussi UITREENODE, UITREE, EXPAND, COLLAPSE.
```

## `open`

```
OPEN Ouvre un menu contextuel, un fichier ou une variable.
  OPEN(CM,X,Y) ouvre le menu contextuel CM au point (X,Y) de sa fenêtre
  UIFIGURE, en pixels depuis le coin inférieur gauche ; OPEN(CM,[X Y])
  aussi. Son ContextMenuOpeningFcn ne se lance pas : seul un clic droit le
  fait. Un point hors de la fenêtre ne montre rien.

  OPEN NOM ouvre un fichier selon son extension : .m dans l'éditeur, .fig
  dans une fenêtre de figure, .htm ou .html dans le navigateur. Une
  fonction OPENXXX que vous écrivez reçoit les fichiers .xxx. Sans
  extension, NOM est une variable, montrée dans l'éditeur de variables, ou
  un fichier .m.
  A = OPEN(NOM) rend les variables d'un fichier .mat dans une structure, la
  poignée de la figure d'un .fig, et [] pour le reste.

  Exemple :
     x = 3;
     save('essai_open.mat', 'x');
     s = open('essai_open.mat');
     s.x                             % 3
     delete('essai_open.mat')

  Voir aussi UICONTEXTMENU, EDIT, LOAD, OPENFIG, WHICH.
```

## `removeStyle`

```
REMOVESTYLE Retire les styles d'un composant.
  REMOVESTYLE(COMP) retire tous les styles qu'ADDSTYLE a posés sur COMP.
  REMOVESTYLE(COMP,N) retire le style de rang N, ou ceux du vecteur N, dans
  l'ordre de COMP.StyleConfigurations. Les suivants remontent d'autant.

  Exemple :
     f = uifigure;
     t = uitable(f, 'Data', magic(4));
     addStyle(t, uistyle('FontColor', 'red'), 'column', 1)
     addStyle(t, uistyle('FontColor', 'blue'), 'column', 2)
     removeStyle(t, 1)
     height(t.StyleConfigurations)   % 1
     close(f)

  Voir aussi ADDSTYLE, UISTYLE.
```

## `scroll`

```
SCROLL Fait défiler un conteneur, une liste, un arbre, un texte, un tableau.
  SCROLL(C,LIEU) va au bord LIEU d'un conteneur C : 'top', 'bottom',
  'left' ou 'right'. SCROLL(C,'right','bottom') va dans un coin.
  SCROLL(C,COMP) montre le composant COMP.
  SCROLL(C,X,Y), ou SCROLL(C,[X Y]), met le point (X,Y), en pixels depuis
  le coin inférieur gauche de C, dans le coin inférieur gauche de ce qu'on
  voit. Dans une grille plus haute que son conteneur, Y est négatif.
  C est une UIFIGURE, une UIGRIDLAYOUT, un UIPANEL, un UIBUTTONGROUP ou un
  UITAB. Il ne défile que si Scrollable y vaut 'on' et si ce qu'il porte
  dépasse, en haut ou à droite.

  SCROLL(T,'top') et SCROLL(T,'bottom') déplacent un UITEXTAREA, un UITREE,
  un UILISTBOX ou un UITABLE.
  SCROLL(ARBRE,NOEUD) montre un nœud ; SCROLL(LISTE,ELEMENT), un élément
  d'Items ou d'ItemsData.
  SCROLL(TABLE,'left'), SCROLL(TABLE,'right'), SCROLL(TABLE,'row',I),
  SCROLL(TABLE,'column',J), SCROLL(TABLE,'cell',[I J]) déplacent un tableau.

  Exemple :
     f = uifigure('Position', [100 100 300 300], 'Scrollable', 'on');
     b = uibutton(f, 'Position', [400 150 100 22]);
     scroll(f, 'right')
     isInScrollView(f, b)            % 1
     close(f)

  Voir aussi ISINSCROLLVIEW, UIFIGURE, UIGRIDLAYOUT, UIPANEL, UITABLE.
```

## `uialert`

```
UIALERT Montre un message dans une fenêtre d'application.
  UIALERT(F,MESSAGE,TITRE) montre MESSAGE et un bouton OK par-dessus la
  fenêtre F, créée par UIFIGURE. MESSAGE est un texte, ou une cellule de
  textes : une ligne par case. La fonction rend la main tout de suite.
  UIALERT(...,Nom,Valeur,...) la règle :
     'Icon'         'error' (par défaut), 'warning', 'info', 'question',
                    'success' ou ''
     'Modal'        true (par défaut) : la fenêtre attend derrière
     'CloseFcn'     la fonction appelée quand on ferme la boîte
     'Interpreter'  'none' (par défaut), 'tex', 'latex' ou 'html'

  Sans bureau, le message s'écrit dans la console.

  Exemple :
     f = uifigure;
     uialert(f, 'Fichier introuvable.', 'Ouverture', 'Icon', 'warning');
     close(f)

  Voir aussi UICONFIRM, UIPROGRESSDLG, UIFIGURE, ERRORDLG, WARNDLG, MSGBOX.
```

## `uiaxes`

```
UIAXES Axes d'une application.
  H = UIAXES(PARENT) pose des axes dans PARENT (une fenêtre UIFIGURE,
  un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UIAXES crée
  une fenêtre UIFIGURE.
  H = UIAXES(...,Nom,Valeur,...) les règle, comme AXES : 'Position',
  'XLim', 'XGrid', 'Title'...

  On y trace en les nommant : PLOT(H,X,Y), TITLE(H,TEXTE),
  XLABEL(H,TEXTE), CLA(H)...

  Position compte en pixels : [10 10 400 300] par défaut. Elle englobe
  les graduations et les étiquettes, comme OuterPosition ; InnerPosition
  est la boîte où l'on trace, et TightInset ce que les textes prennent
  autour d'elle.

  Exemple :
     f = uifigure;
     a = uiaxes(f, 'Position', [20 20 300 200]);
     p = plot(a, 1:3, [2 4 3]);
     title(a, 'Mesures')
     a.Title.String                  % 'Mesures'
     isequal(p.Parent, a)            % true
     close(f)

  Voir aussi UIFIGURE, AXES, PLOT, UIGRIDLAYOUT, UIPANEL.
```

## `uibutton`

```
UIBUTTON Bouton à presser, ou bouton à deux états.
  H = UIBUTTON(PARENT) pose un bouton dans PARENT : une fenêtre
  UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT. Sans parent,
  UIBUTTON crée une fenêtre UIFIGURE.
  H = UIBUTTON(PARENT,'state') pose un bouton à deux états, qui reste
  enfoncé : Value vaut alors 1.
  H = UIBUTTON(...,Nom,Valeur,...) le règle : 'Text', 'Icon' (un
  fichier d'image), 'Position', 'BackgroundColor', 'FontSize',
  'Enable', 'Tooltip'...

  ButtonPushedFcn est appelé quand l'utilisateur presse le bouton. Il
  reçoit le bouton et l'événement. Un bouton à deux états appelle
  ValueChangedFcn, dont l'événement porte Value et PreviousValue.

  Exemple :
     f = uifigure;
     b = uibutton(f, 'Text', 'Tracer', 'Position', [20 20 90 22]);
     b.ButtonPushedFcn = @(source, evenement) disp(source.Text);
     b.Text                          % 'Tracer'
     s = uibutton(f, 'state', 'Text', 'Grille', 'Value', true);
     s.Value                         % 1
     close(f)

  Voir aussi UIFIGURE, UIGRIDLAYOUT, UICHECKBOX, UITOGGLEBUTTON,
  UILABEL.
```

## `uicheckbox`

```
UICHECKBOX Case à cocher.
  H = UICHECKBOX(PARENT) pose une case dans PARENT (une fenêtre
  UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
  UICHECKBOX crée une fenêtre UIFIGURE.
  H = UICHECKBOX(...,Nom,Valeur,...) la règle : 'Text', 'Value' (1
  quand elle est cochée), 'Enable', 'FontSize'...

  ValueChangedFcn est appelé quand l'utilisateur la coche ou la
  décoche, avec Value et PreviousValue.

  Exemple :
     f = uifigure;
     c = uicheckbox(f, 'Text', 'Grille', 'Value', true);
     c.Value                         % 1
     close(f)

  Voir aussi UIFIGURE, UIBUTTON, UISWITCH, UIRADIOBUTTON, UIGRIDLAYOUT.
```

## `uicolorpicker`

```
UICOLORPICKER Choix de couleur : un bouton, et le nuancier qu'il déplie.
  H = UICOLORPICKER(PARENT) pose un choix de couleur dans PARENT (une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, UICOLORPICKER crée une fenêtre UIFIGURE.
  H = UICOLORPICKER(...,Nom,Valeur,...) le règle :
     'Value'  la couleur, [1 0 0] par défaut : un triplet de 0 à 1, un nom
              ('blue', 'b') ou un code ('#FF8800'). Elle se relit toujours
              en triplet.
     'Icon'   'fill', 'line' ou 'text', un fichier d'image ou un tableau de
              pixels : il se dessine au-dessus de la couleur

  L'utilisateur prend une couleur toute faite, ou en compose une dans le
  dégradé. ValueChangedFcn est alors appelé : event.Value et
  event.PreviousValue. Reprendre la même couleur ne l'appelle pas.

  Exemple :
     f = uifigure;
     c = uicolorpicker(f, 'Value', 'blue', 'Icon', 'line');
     c.Value                         % [0 0 1]
     c.Value = '#FF8000';
     round(255 * c.Value)            % [255 128 0]
     close(f)

  Voir aussi UIFIGURE, UIGRIDLAYOUT, UIBUTTON, FOCUS, RGB2HEX.
```

## `uiconfirm`

```
UICONFIRM Pose une question dans une fenêtre d'application.
  CHOIX = UICONFIRM(F,MESSAGE,TITRE) montre MESSAGE et les boutons OK et
  Cancel par-dessus la fenêtre F, créée par UIFIGURE, attend la réponse
  et rend le texte du bouton pressé.
  UICONFIRM(...) sans sortie n'attend pas : la réponse va à CloseFcn.
  UICONFIRM(...,Nom,Valeur,...) la règle :
     'Options'        les textes des boutons, quatre au plus
     'DefaultOption'  le bouton de la touche Entrée (texte ou rang)
     'CancelOption'   le bouton de la touche Échap (texte ou rang)
     'Icon'           'question' (par défaut), 'error', 'warning',
                      'info', 'success' ou ''
     'CloseFcn'       la fonction appelée à la réponse ; son événement
                      porte SelectedOption et SelectedOptionIndex
     'Interpreter'    'none' (par défaut), 'tex', 'latex' ou 'html'

  Sans bureau, personne ne peut répondre : demander CHOIX est une erreur
  (MatLibre:dialog:NoDisplay).

  Exemple :
     f = uifigure;
     uiconfirm(f, 'Fermer le document ?', 'Fermeture', ...
               'Options', {'Fermer', 'Garder'}, ...
               'CloseFcn', @(source, e) disp(e.SelectedOption));
     close(f)

  Voir aussi UIALERT, UIPROGRESSDLG, UIFIGURE, QUESTDLG.
```

## `uicontextmenu`

```
UICONTEXTMENU Menu qui s'ouvre d'un clic droit.
  CM = UICONTEXTMENU(F) crée un menu contextuel dans la figure F (FIGURE
  ou UIFIGURE) ; sans F, dans la figure courante, créée s'il le faut. Ses
  lignes se créent par UIMENU(CM,...). Il s'ouvre quand on clique du bouton
  droit l'objet dont la propriété ContextMenu le désigne : un composant,
  une figure, un axe, une courbe de la même figure.
  CM = UICONTEXTMENU(...,Nom,Valeur,...) le règle. 'ContextMenuOpeningFcn'
  se lance avant qu'il ne s'ouvre ; dans une UIFIGURE, sur un composant,
  son second argument porte :
     ContextObject           l'objet cliqué
     InteractionInformation  Location et ScreenLocation, le point en
                             pixels dans le parent et dans l'écran ; pour un
                             UITABLE, Row, Column, DisplayRow,
                             DisplayColumn, RowHeader et ColumnHeader ;
                             pour un UITREE, Node et Level ; pour un
                             UILISTBOX, Item

  OPEN(CM,X,Y) l'ouvre par programme.

  Exemple :
     f = uifigure;
     b = uibutton(f);
     cm = uicontextmenu(f);
     uimenu(cm, 'Text', 'Renommer');
     uimenu(cm, 'Text', 'Effacer');
     b.ContextMenu = cm;
     get(cm.Children(1), 'Text')     % 'Effacer' : le dernier en tête
     close(f)

  Voir aussi UIMENU, OPEN, UIFIGURE, UITREE.
```

## `uidatepicker`

```
UIDATEPICKER Champ de date, et son calendrier.
  H = UIDATEPICKER(PARENT) pose un champ de date dans PARENT (une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, UIDATEPICKER crée une fenêtre UIFIGURE.
  H = UIDATEPICKER(...,Nom,Valeur,...) le règle :
     'Value'               la date choisie, un datetime ; NaT (par défaut)
                           si aucune ne l'est. Son heure est oubliée.
     'Limits'              [PREMIERE DERNIERE], les dates permises
     'DisplayFormat'       l'écriture de la date, 'dd/MM/yyyy' par exemple
     'DisabledDates'       des dates qu'on ne peut pas choisir, en ordre
                           croissant ; NaT(0) les rend toutes
     'DisabledDaysOfWeek'  des jours de la semaine, de 1 (dimanche) à 7,
                           ou leurs noms anglais, {'F','Sa'} par exemple
     'Placeholder'         le texte montré quand Value vaut NaT
     'Editable'            'off' : le champ ne se tape plus

  ValueChangedFcn est appelé quand l'utilisateur tape une autre date ou
  la prend dans le calendrier : event.Value et event.PreviousValue.

  Exemple :
     f = uifigure;
     d = uidatepicker(f, 'DisplayFormat', 'dd/MM/yyyy');
     d.Value = datetime(2014, 4, 9);
     char(d.Value)                   % '09/04/2014'
     close(f)

  Voir aussi UIFIGURE, UIEDITFIELD, UIDROPDOWN, DATETIME, NAT.
```

## `uidropdown`

```
UIDROPDOWN Liste déroulante.
  H = UIDROPDOWN(PARENT) pose une liste déroulante dans PARENT (une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, UIDROPDOWN crée une fenêtre UIFIGURE.
  H = UIDROPDOWN(...,Nom,Valeur,...) la règle : 'Items' (les textes),
  'Value' (celui qui est choisi, le premier par défaut), 'Editable',
  'Placeholder'...

  ItemsData associe une donnée à chaque texte : Value est alors cette
  donnée. ValueIndex est le rang de l'élément choisi. Une liste
  Editable accepte un texte qui n'est pas dans Items ; ValueIndex vaut
  alors [].

  ValueChangedFcn est appelé quand l'utilisateur choisit un autre
  élément. L'événement porte Value, PreviousValue, ValueIndex,
  PreviousValueIndex et Edited.

  Exemple :
     f = uifigure;
     d = uidropdown(f, 'Items', {'Rouge', 'Vert', 'Bleu'}, 'Value', 'Vert');
     d.ValueIndex                    % 2
     d.ItemsData = [10 20 30];
     d.Value                         % 20
     close(f)

  Voir aussi UIFIGURE, UILISTBOX, UISWITCH, UIEDITFIELD, UIGRIDLAYOUT.
```

## `uieditfield`

```
UIEDITFIELD Champ où taper un texte ou un nombre.
  H = UIEDITFIELD(PARENT) pose un champ de texte dans PARENT (une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, UIEDITFIELD crée une fenêtre UIFIGURE.
  H = UIEDITFIELD(PARENT,'numeric') pose un champ de nombre.
  H = UIEDITFIELD(...,Nom,Valeur,...) le règle : 'Value', 'Editable',
  'Placeholder', 'HorizontalAlignment'...

  Un champ de texte a CharacterLimits, les longueurs permises. Un champ
  de nombre a Limits, les valeurs permises ; ValueDisplayFormat, le
  format d'affichage ('%11.4g' par défaut) ; RoundFractionalValues, qui
  arrondit à l'entier ; AllowEmpty, qui permet Value = []. Un nombre
  refusé (hors de Limits, ou qui n'en est pas un) laisse la valeur
  d'avant.

  ValueChangedFcn est appelé quand l'utilisateur valide une valeur
  neuve, avec Value et PreviousValue ; ValueChangingFcn, pour un champ
  de texte, à chaque frappe.

  Exemple :
     f = uifigure;
     n = uieditfield(f, 'numeric', 'Limits', [0 10], 'Value', 1.5);
     n.Value                         % 1.5
     n.Limits = [2 10];
     n.Value                         % 2
     e = uieditfield(f, 'Value', 'Marie', 'Position', [20 60 120 22]);
     e.Value                         % 'Marie'
     close(f)

  Voir aussi UIFIGURE, UITEXTAREA, UISPINNER, UILABEL, UIGRIDLAYOUT.
```

## `uifigure`

```
UIFIGURE Crée une fenêtre d'application.
  F = UIFIGURE crée une fenêtre faite pour une application et rend sa
  figure. UIFIGURE(Nom,Valeur,...) la règle : 'Name' (son titre),
  'Position' ([gauche bas largeur hauteur], en pixels), 'Color',
  'Visible', 'CloseRequestFcn'...

  On y pose ses composants avec UIBUTTON, UILABEL, UIEDITFIELD,
  UIDROPDOWN, UISLIDER... ; UIGRIDLAYOUT les range tout seul. La
  fermer les emporte.

  C'est une figure, avec trois différences : elle mesure 560 sur 420
  pixels, elle n'a ni menu ni barre d'outils, et HandleVisibility y vaut
  'off'. GCF ne la rend donc pas, PLOT n'y trace pas de lui-même, et
  CLOSE ALL ne la ferme pas (CLOSE ALL FORCE, oui) : on la désigne par
  sa poignée. FINDALL trouve ses composants, FINDOBJ non.

  Scrollable à 'on' y met des barres quand ce qu'elle porte dépasse en
  haut ou à droite ; SCROLL la fait défiler.

  Sans bureau, la fenêtre et ses composants gardent leur état et se
  manient par programme ; rien ne s'affiche.

  Exemple :
     f = uifigure('Name', 'Convertisseur', 'Position', [100 100 320 200]);
     f.Name                          % 'Convertisseur'
     b = uibutton(f, 'Text', 'Convertir');
     isequal(b.Parent, f)            % true
     close(f)

  Voir aussi UIGRIDLAYOUT, UIBUTTON, UILABEL, UIEDITFIELD, UIAXES,
  UIALERT, UIWAIT, SCROLL, FIGURE, CLOSE.
```

## `uigauge`

```
UIGAUGE Cadran qui montre une valeur.
  H = UIGAUGE(PARENT) pose un cadran rond dans PARENT (une fenêtre
  UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
  UIGAUGE crée une fenêtre UIFIGURE.
  H = UIGAUGE(PARENT,STYLE) en choisit le dessin : 'circular',
  'linear', 'ninetydegree' ou 'semicircular'.
  H = UIGAUGE(...,Nom,Valeur,...) le règle : 'Value', 'Limits' ([0 100]
  par défaut), 'MajorTicks', 'ScaleColors' et 'ScaleColorLimits' (les
  zones de couleur)...

  L'utilisateur ne peut pas changer sa valeur.

  Exemple :
     f = uifigure;
     j = uigauge(f, 'linear', 'Limits', [0 10], 'Value', 7);
     j.ScaleColors = {'green', 'red'};
     j.ScaleColorLimits = [0 6; 6 10];
     j.Value                         % 7
     close(f)

  Voir aussi UIFIGURE, UILAMP, UISLIDER, UIGRIDLAYOUT.
```

## `uigridlayout`

```
UIGRIDLAYOUT Grille qui range les composants.
  G = UIGRIDLAYOUT(PARENT) pose une grille de deux lignes et deux
  colonnes qui occupe tout PARENT : une fenêtre UIFIGURE, un UIPANEL, un
  UITAB ou une autre grille. Sans parent, UIGRIDLAYOUT crée une fenêtre
  UIFIGURE.
  G = UIGRIDLAYOUT(PARENT,[M N]) la fait de M lignes et N colonnes.
  G = UIGRIDLAYOUT(...,Nom,Valeur,...) la règle.

  RowHeight et ColumnWidth donnent la taille de chaque ligne et de
  chaque colonne : un nombre de pixels ; 'fit', juste ce qu'il faut à
  son contenu ; '1x', '2x'..., une part de la place qui reste.
  RowSpacing et ColumnSpacing sont les espaces entre les cases (10
  pixels), Padding les marges [gauche bas droite haut].

  Un composant posé dans la grille prend la première case libre, de
  gauche à droite puis de haut en bas. Sa propriété Layout le déplace :
  H.Layout.Row = 2 ; H.Layout.Column = [1 3] l'étale sur trois colonnes.
  Sa Position se lit, mais ne s'écrit pas.

  Scrollable à 'on' lui donne des barres quand ses rangées ou ses colonnes
  de taille fixe dépassent.

  Exemple :
     f = uifigure('Position', [100 100 320 120]);
     g = uigridlayout(f, [2 2]);
     g.RowHeight = {22, '1x'};
     g.ColumnWidth = {100, '1x'};
     t = uilabel(g, 'Text', 'Nom');
     e = uieditfield(g);
     b = uibutton(g, 'Text', 'Valider');
     b.Layout.Column = [1 2];
     b.Layout.Row                    % 2
     e.Position(3)                   % 190
     close(f)

  Voir aussi UIFIGURE, UIPANEL, UITABGROUP, SCROLL, UIBUTTON, UILABEL.
```

## `uihyperlink`

```
UIHYPERLINK Lien vers une page.
  H = UIHYPERLINK(PARENT) pose un lien dans PARENT (une fenêtre UIFIGURE,
  un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UIHYPERLINK crée
  une fenêtre UIFIGURE.
  H = UIHYPERLINK(...,Nom,Valeur,...) le règle : 'Text', 'URL',
  'FontColor', 'VisitedColor' (sa couleur une fois suivi), 'WordWrap',
  'Position', 'Tooltip' (vide, il montre l'adresse)...

  Un clic ouvre l'adresse 'URL', une page du web ('https://...'), un
  fichier ('file:///...') ou un courrier ('mailto:...'), puis lance
  'HyperlinkClickedFcn', dont le second argument porte Source et EventName
  ('HyperlinkClicked').

  Exemple :
     f = uifigure;
     h = uihyperlink(f, 'Text', 'MathWorks');
     h.URL = 'https://www.mathworks.com/';
     h.Position                      % [100 100 70 22]
     close(f)

  Voir aussi UIFIGURE, UIIMAGE, UILABEL, UIBUTTON.
```

## `uiimage`

```
UIIMAGE Image, à montrer ou à cliquer.
  H = UIIMAGE(PARENT) pose une image dans PARENT (une fenêtre UIFIGURE, un
  UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UIIMAGE crée une
  fenêtre UIFIGURE.
  H = UIIMAGE(...,Nom,Valeur,...) la règle :

  'ImageSource' : un fichier (PNG, JPEG, GIF, animé ou non), nommé par son
  chemin ou trouvé sur le chemin de recherche ; ou un tableau M×N×3 en
  couleurs ou M×N en gris, de réels entre 0 et 1 ou d'entiers uint8.
  'ScaleMethod' dit comment elle remplit sa place :
     'fit'       agrandie ou réduite, en entier, sans la déformer
     'fill'      agrandie ou réduite pour tout couvrir, et coupée
     'none'      à sa taille, coupée si elle dépasse
     'scaledown' comme 'fit' si elle est trop grande, sinon à sa taille
     'scaleup'   comme 'fit' si elle est plus petite, sinon à sa taille
     'stretch'   étirée sur toute la place
  'HorizontalAlignment' et 'VerticalAlignment' la rangent d'un côté ;
  'BackgroundColor' colore ce qu'elle laisse libre ; 'AltText' la décrit
  aux lecteurs d'écran.

  Un clic ouvre l'adresse 'URL', puis lance 'ImageClickedFcn', dont le
  second argument porte Source et EventName ('ImageClicked').

  Exemple :
     f = uifigure;
     damier = kron([0 1; 1 0], ones(20));
     h = uiimage(f, 'ImageSource', damier, 'ScaleMethod', 'stretch');
     h.ImageClickedFcn = @(src, evt) disp(evt.EventName);
     h.Position                      % [100 100 100 100]
     close(f)

  Voir aussi UIFIGURE, UIHYPERLINK, UIBUTTON, UIGRIDLAYOUT, IMSHOW.
```

## `uiknob`

```
UIKNOB Bouton rotatif.
  H = UIKNOB(PARENT) pose un bouton rotatif gradué dans PARENT (une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, UIKNOB crée une fenêtre UIFIGURE.
  H = UIKNOB(PARENT,STYLE) en choisit la sorte : 'continuous' (par
  défaut), ou 'discrete' pour un bouton à positions.
  H = UIKNOB(...,Nom,Valeur,...) le règle :
     gradué        'Value', 'Limits' ([0 100] par défaut), 'MajorTicks',
                   'MajorTickLabels', 'MinorTicks'...
     à positions   'Items' ({'Off','Low','Medium','High'} par défaut, deux
                   au moins), 'ItemsData', 'Value', 'ValueIndex'

  ValueChangedFcn est appelé quand l'utilisateur lâche le bouton, avec
  Value et PreviousValue. ValueChangingFcn, du seul bouton gradué, l'est
  pendant qu'il le tourne : event.Value porte la valeur de passage.

  Exemple :
     f = uifigure;
     b = uiknob(f, 'Limits', [-10 10], 'Value', 5);
     p = uiknob(f, 'discrete', 'Items', {'Froid', 'Tiède', 'Chaud'}, ...
                'ItemsData', [32 80 212]);
     p.Value                         % 32
     close(f)

  Voir aussi UIFIGURE, UISLIDER, UISWITCH, UIGAUGE, UISPINNER.
```

## `uilabel`

```
UILABEL Texte posé dans une application.
  H = UILABEL(PARENT) pose un texte dans PARENT (une fenêtre UIFIGURE,
  un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UILABEL crée
  une fenêtre UIFIGURE.
  H = UILABEL(...,Nom,Valeur,...) le règle : 'Text' (une cellule de
  textes fait plusieurs lignes), 'HorizontalAlignment' ('left' par
  défaut), 'VerticalAlignment' ('center' par défaut), 'WordWrap',
  'FontSize', 'FontWeight', 'FontColor', 'BackgroundColor'...

  Exemple :
     f = uifigure;
     t = uilabel(f, 'Text', 'Amplitude', 'Position', [20 20 80 22]);
     t.FontWeight = 'bold';
     t.Text                          % 'Amplitude'
     close(f)

  Voir aussi UIFIGURE, UIEDITFIELD, UIGRIDLAYOUT, UIBUTTON.
```

## `uilamp`

```
UILAMP Voyant de couleur.
  H = UILAMP(PARENT) pose un voyant rond et vert dans PARENT (une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, UILAMP crée une fenêtre UIFIGURE.
  H = UILAMP(...,Nom,Valeur,...) le règle : 'Color', 'Position',
  'Enable', 'Tooltip'...

  Exemple :
     f = uifigure;
     v = uilamp(f, 'Color', 'red');
     v.Color                         % [1 0 0]
     close(f)

  Voir aussi UIFIGURE, UISWITCH, UIGAUGE, UIGRIDLAYOUT.
```

## `uilistbox`

```
UILISTBOX Zone de liste.
  H = UILISTBOX(PARENT) pose une liste dans PARENT (une fenêtre
  UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
  UILISTBOX crée une fenêtre UIFIGURE.
  H = UILISTBOX(...,Nom,Valeur,...) la règle : 'Items' (les textes),
  'Value' (celui qui est choisi, le premier par défaut)...

  Avec Multiselect à 'on', on peut en choisir plusieurs : Value est une
  cellule. Value = {} n'en choisit aucun. ItemsData associe une donnée à
  chaque texte : Value est alors faite de ces données. ValueIndex est le
  rang des éléments choisis.

  ValueChangedFcn est appelé quand l'utilisateur change son choix, avec
  Value, PreviousValue, ValueIndex et PreviousValueIndex.

  Exemple :
     f = uifigure;
     l = uilistbox(f, 'Items', {'Pomme', 'Poire', 'Prune'}, ...
                   'Multiselect', 'on', 'Value', {'Pomme', 'Prune'});
     l.ValueIndex                    % [1 3]
     close(f)

  Voir aussi UIFIGURE, UIDROPDOWN, UITABLE, ADDSTYLE, UIGRIDLAYOUT.
```

## `uimenu`

```
UIMENU Menu en haut d'une figure, ou ligne d'un menu.
  M = UIMENU(PARENT) crée un menu. PARENT est une figure (FIGURE ou
  UIFIGURE) : le menu va dans la barre en haut de sa fenêtre ; ou un autre
  menu, ou un UICONTEXTMENU : c'est une de ses lignes. Sans parent, le
  menu va dans la figure courante, créée s'il le faut.
  M = UIMENU(...,Nom,Valeur,...) le règle :
     'Text'             son texte ; « & » souligne la lettre qui suit, que
                        l'on tape avec Alt, et « && » écrit un « & »
     'MenuSelectedFcn'  ce qui se lance quand on le choisit ou le déplie
     'Accelerator'      une lettre : Ctrl et elle choisissent la ligne ;
                        sans effet en haut de la figure, ni sur un menu
                        qui en porte d'autres
     'Separator'        'on' : un trait au-dessus de la ligne
     'Checked'          'on' : la ligne est cochée
     'Enable', 'Visible', 'ForegroundColor', 'Tooltip'...

  Children rend ses lignes, la dernière en tête ; l'écrire dans un autre
  ordre les range autrement.

  Le second argument de MenuSelectedFcn porte ContextObject et
  InteractionInformation quand le menu contextuel s'est ouvert sur un
  composant d'UIFIGURE : ce sont ceux d'UICONTEXTMENU.

  Exemple :
     f = uifigure;
     fichier = uimenu(f, 'Text', '&Fichier');
     ouvrir = uimenu(fichier, 'Text', '&Ouvrir', 'Accelerator', 'O');
     fermer = uimenu(fichier, 'Text', '&Fermer', 'Separator', 'on', ...
                     'MenuSelectedFcn', @(src, evt) close(f));
     numel(fichier.Children)         % 2
     close(f)

  Voir aussi UICONTEXTMENU, UIFIGURE, FIGURE, UITREE.
```

## `uipanel`

```
UIPANEL Panneau qui groupe des composants.
  H = UIPANEL crée un panneau dans la figure courante.
  H = UIPANEL(PARENT,'Title',TITRE,'Position',P,...) le pose dans
  PARENT (une figure, un autre panneau, un UIBUTTONGROUP...) et le
  règle. Dans une figure, Units vaut 'normalized' et Position
  [0 0 1 1] par défaut : le panneau occupe son parent. Les UICONTROL
  et les axes posés dedans (AXES(P), SUBPLOT(...,'Parent',P)) se
  placent par rapport à lui ; le cacher les cache, le supprimer les
  supprime.

  Dans une fenêtre UIFIGURE, il se mesure en pixels : Position vaut
  [20 20 260 221] par défaut. On peut y poser une UIGRIDLAYOUT.

  Exemples :
     f = figure('Visible', 'off');
     p = uipanel(f, 'Title', 'Options', 'Position', [0.05 0.05 0.5 0.9]);
     c = uicontrol(p, 'Style', 'checkbox', 'String', 'Journaliser');
     isequal(c.Parent, p)            % true
     a = axes(p, 'Position', [0.2 0.3 0.7 0.6]);
     plot(a, 1:5);
     numel(p.Children)               % 2
     close(f)

     f = uifigure;
     p = uipanel(f, 'Title', 'Options', 'Position', [20 20 200 150]);
     uicheckbox(p, 'Text', 'Journaliser');
     numel(p.Children)               % 1
     close(f)

  Voir aussi UICONTROL, UIBUTTONGROUP, UIFIGURE, SCROLL, UIAXES, AXES.
```

## `uiprogressdlg`

```
UIPROGRESSDLG Montre où en est un calcul, dans une fenêtre d'application.
  D = UIPROGRESSDLG(F) pose une barre par-dessus la fenêtre F, créée par
  UIFIGURE, et rend la main tout de suite. La fenêtre attend derrière
  jusqu'à CLOSE(D).
  D = UIPROGRESSDLG(F,Nom,Valeur,...) règle les propriétés de D, qui se
  changent aussi en cours de route :
     Value            la part faite, de 0 (par défaut) à 1
     Message          un texte, ou une cellule de textes : une ligne par case
     Title            le titre
     Indeterminate    'on' : la barre va et vient, sans dire où l'on en est
     ShowPercentage   'on' : la part faite s'écrit aussi en pour cent
     Cancelable       'on' : un bouton d'annulation
     CancelText       son texte, 'Cancel' par défaut
     Icon             '' (par défaut), 'error', 'warning', 'info',
                      'question', 'success', un fichier d'image ou un
                      tableau de pixels
     Interpreter      'none' (par défaut), 'tex', 'latex' ou 'html'

  D.CancelRequested vaut true dès que l'utilisateur a pressé le bouton
  d'annulation : au programme de le lire et de fermer la boîte. Ce qu'on
  écrit dans D se voit aussitôt, sans DRAWNOW.

  Sans bureau, le titre et le message du départ s'écrivent dans la console,
  et personne ne peut annuler.

  Exemple :
     f = uifigure;
     d = uiprogressdlg(f, 'Title', 'Somme', 'Cancelable', 'on');
     total = 0;
     for k = 1:100
         if d.CancelRequested, break, end
         total = total + k;
         d.Value = k / 100;
         d.Message = sprintf('Pas %d sur 100', k);
     end
     close(d)
     total                           % 5050
     close(f)

  Voir aussi UIALERT, UICONFIRM, UIFIGURE, WAITBAR, DRAWNOW, CLOSE.
```

## `uipushtool`

```
UIPUSHTOOL Bouton d'une barre d'outils.
  H = UIPUSHTOOL(B) ajoute un bouton à la barre d'outils B (UITOOLBAR), à
  droite des autres. Sans B, il va dans la barre de la figure courante,
  créée s'il le faut.
  H = UIPUSHTOOL(...,Nom,Valeur,...) le règle :

  'Icon' : un fichier d'image, nommé par son chemin ou trouvé sur le chemin
  de recherche, ou un tableau M×N×3 en couleurs. Plus grande que 16 pixels
  de côté, l'image se réduit. 'CData', plus ancien, ne prend qu'un tableau,
  dont il ne garde que les 16×16 pixels du centre.
  'ClickedCallback' est lancé par un clic ; 'Tooltip' s'affiche au survol ;
  'Separator' à 'on' trace un trait à sa gauche.

  Exemple :
     f = uifigure;
     b = uitoolbar(f);
     bleu = cat(3, zeros(16), zeros(16), ones(16));
     h = uipushtool(b, 'Icon', bleu, 'Tooltip', 'Bleu');
     h.ClickedCallback = @(src, evt) disp(src.Tooltip);
     h.Enable                        % 'on'
     close(f)

  Voir aussi UITOOLBAR, UITOGGLETOOL, UIBUTTON, UIIMAGE.
```

## `uiradiobutton`

```
UIRADIOBUTTON Bouton radio d'un groupe.
  H = UIRADIOBUTTON(GROUPE) pose un bouton radio dans GROUPE, un UIBUTTONGROUP
  d'une fenêtre UIFIGURE. Un seul bouton du groupe est choisi ; le
  premier posé l'est d'abord.
  H = UIRADIOBUTTON(...,Nom,Valeur,...) le règle : 'Text', 'Value',
  'Position'...

  Mettre Value à 1 choisit le bouton et relâche les autres. C'est le
  groupe qui répond quand l'utilisateur change de bouton, par son
  SelectionChangedFcn.

  Dans une figure ordinaire, employer UICONTROL.

  Exemple :
     f = uifigure;
     g = uibuttongroup(f, 'Position', [20 20 150 90]);
     a = uiradiobutton(g, 'Text', 'Rouge', 'Position', [10 50 100 22]);
     b = uiradiobutton(g, 'Text', 'Vert', 'Position', [10 20 100 22]);
     b.Value = 1;
     a.Value                         % 0
     g.SelectedObject.Text           % 'Vert'
     close(f)

  Voir aussi UIBUTTONGROUP, UITOGGLEBUTTON, UICHECKBOX, UIFIGURE,
  UICONTROL.
```

## `uiresume`

```
UIRESUME Reprend l'exécution suspendue par uiwait.
  UIRESUME(F) rend la main au UIWAIT qui attend la figure F ;
  UIRESUME, à celui qui attend la figure courante. On l'appelle
  d'ordinaire depuis un rappel : UIRESUME(GCBF). Sans attente en cours,
  il ne fait rien.

  Exemple :
     f = figure('Visible', 'off');
     uiresume(f)                     % aucune attente : sans effet
     close(f)

  Voir aussi UIWAIT, WAITFOR, UIFIGURE, GCBF.
```

## `uislider`

```
UISLIDER Curseur.
  H = UISLIDER(PARENT) pose un curseur dans PARENT (une fenêtre
  UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
  UISLIDER crée une fenêtre UIFIGURE.
  H = UISLIDER(PARENT,'range') pose un curseur à deux pouces : Value est
  alors un vecteur de deux nombres.
  H = UISLIDER(...,Nom,Valeur,...) le règle : 'Limits' ([0 100] par
  défaut), 'Value', 'Orientation' ('horizontal' ou 'vertical'), 'Step'
  (le pas), 'MajorTicks', 'MajorTickLabels', 'MinorTicks'...

  Changer Limits ramène Value entre les nouvelles bornes. Une Value
  donnée hors des bornes est refusée.

  ValueChangingFcn est appelé pendant que l'utilisateur tire le
  curseur : event.Value porte la valeur de passage, Value ne bouge pas
  encore. ValueChangedFcn l'est quand il le lâche, avec Value et
  PreviousValue.

  Exemple :
     f = uifigure;
     s = uislider(f, 'Limits', [0 10], 'Value', 8);
     s.Limits = [0 5];
     s.Value                         % 5
     r = uislider(f, 'range', 'Value', [20 70]);
     r.Limits = [50 100];
     r.Value                         % [50 70]
     close(f)

  Voir aussi UIFIGURE, UISPINNER, UIEDITFIELD, UIKNOB, UIGAUGE.
```

## `uispinner`

```
UISPINNER Champ de nombre à deux flèches.
  H = UISPINNER(PARENT) pose un champ de nombre et ses flèches dans
  PARENT (une fenêtre UIFIGURE, un UIPANEL, un UITAB ou une
  UIGRIDLAYOUT). Sans parent, UISPINNER crée une fenêtre UIFIGURE.
  H = UISPINNER(...,Nom,Valeur,...) le règle : 'Value', 'Limits',
  'Step' (ce qu'ajoute une flèche, 1 par défaut),
  'RoundFractionalValues', 'ValueDisplayFormat', 'Editable'...

  ValueChangedFcn est appelé quand l'utilisateur donne une valeur
  neuve, avec Value et PreviousValue ; ValueChangingFcn, pendant qu'il
  presse une flèche.

  Exemple :
     f = uifigure;
     s = uispinner(f, 'Limits', [0 10], 'Step', 0.5, 'Value', 2.5);
     s.Value                         % 2.5
     close(f)

  Voir aussi UIFIGURE, UIEDITFIELD, UISLIDER, UIGRIDLAYOUT.
```

## `uistyle`

```
UISTYLE Style pour une partie d'un tableau, d'un arbre ou d'une liste.
  S = UISTYLE crée un style vide.
  S = UISTYLE(Nom,Valeur,...) règle ses propriétés : 'BackgroundColor',
  'FontColor', 'FontName', 'FontWeight' ('bold'), 'FontAngle' ('italic'),
  'HorizontalAlignment', 'HorizontalClipping', 'Interpreter' ('tex',
  'latex', 'html'), 'Icon' et 'IconAlignment'. ADDSTYLE pose ensuite S sur
  un UITABLE, un UITREE, un UILISTBOX ou un UIDROPDOWN.

  Un style posé passe devant les couleurs et la police du composant.

  Exemple :
     f = uifigure;
     t = uitable(f, 'Data', magic(4));
     s = uistyle('BackgroundColor', 'yellow', 'FontWeight', 'bold');
     addStyle(t, s, 'column', 2)
     close(f)

  Voir aussi ADDSTYLE, REMOVESTYLE, UITABLE, UITREE, UILISTBOX.
```

## `uiswitch`

```
UISWITCH Interrupteur à deux positions.
  H = UISWITCH(PARENT) pose un interrupteur à glissière dans PARENT
  (une fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT).
  Sans parent, UISWITCH crée une fenêtre UIFIGURE.
  H = UISWITCH(PARENT,STYLE) en choisit le dessin : 'slider', 'rocker'
  ou 'toggle'.
  H = UISWITCH(...,Nom,Valeur,...) le règle : 'Items' (les deux
  textes, {'Off','On'} par défaut), 'Value', 'ItemsData',
  'Orientation'...

  ValueChangedFcn est appelé quand l'utilisateur le bascule, avec Value
  et PreviousValue.

  Exemple :
     f = uifigure;
     s = uiswitch(f, 'Items', {'Arrêt', 'Marche'});
     s.Value                         % 'Arrêt'
     s.Value = 'Marche';
     s.ValueIndex                    % 2
     close(f)

  Voir aussi UIFIGURE, UICHECKBOX, UIBUTTON, UILAMP, UIGRIDLAYOUT.
```

## `uitab`

```
UITAB Onglet d'un groupe.
  H = UITAB(GROUPE) ajoute un onglet à GROUPE, un UITABGROUP. Sans
  parent, UITAB crée le groupe dans la figure courante.
  H = UITAB(...,Nom,Valeur,...) le règle : 'Title', 'BackgroundColor',
  'ForegroundColor'...

  Les composants posés dans l'onglet ne se voient que quand il est
  choisi. Sa Position se lit, mais ne s'écrit pas : il occupe son
  groupe.

  Exemple :
     f = uifigure;
     g = uitabgroup(f);
     t = uitab(g, 'Title', 'Réglages');
     b = uibutton(t, 'Text', 'Appliquer');
     isequal(b.Parent, t)            % true
     close(f)

  Voir aussi UITABGROUP, UIPANEL, UIGRIDLAYOUT, UIFIGURE.
```

## `uitabgroup`

```
UITABGROUP Groupe d'onglets.
  G = UITABGROUP(PARENT) pose un groupe d'onglets dans PARENT : une
  figure, une fenêtre UIFIGURE, un UIPANEL, un UITAB ou une
  UIGRIDLAYOUT. Sans parent, il va dans la figure courante.
  G = UITABGROUP(...,Nom,Valeur,...) le règle : 'TabLocation' ('top',
  'bottom', 'left' ou 'right'), 'SelectedTab', 'Position'...

  On y pose des onglets avec UITAB. SelectedTab est celui qu'on voit,
  le premier par défaut. SelectionChangedFcn est appelé quand
  l'utilisateur change d'onglet, avec OldValue et NewValue.

  Exemple :
     f = uifigure;
     g = uitabgroup(f, 'Position', [20 20 300 200]);
     a = uitab(g, 'Title', 'Données');
     b = uitab(g, 'Title', 'Options');
     g.SelectedTab.Title             % 'Données'
     g.SelectedTab = b;
     numel(g.Children)               % 2
     close(f)

  Voir aussi UITAB, UIPANEL, UIGRIDLAYOUT, UIFIGURE.
```

## `uitable`

```
UITABLE Tableau de données.
  H = UITABLE(PARENT) pose un tableau dans PARENT (une figure, une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, il va dans la figure courante.
  H = UITABLE(...,Nom,Valeur,...) le règle : 'Data' (une matrice, une
  cellule ou une table), 'ColumnName', 'RowName', 'Position'...

  ColumnName et RowName valent 'numbered' par défaut ; {} retire
  l'en-tête. ColumnWidth vaut 'auto', 'fit', '1x', ou une cellule de ces
  mots et de largeurs en pixels. Une table ne va que dans une UIFIGURE.

  ColumnEditable, un logique ou un par colonne, laisse l'utilisateur
  corriger les cases : Data suit, puis CellEditCallback reçoit Indices,
  PreviousData, EditData, NewData et Error. ColumnFormat donne l'aspect
  d'une colonne : 'char', 'logical' (des cases à cocher), 'numeric', un nom
  de FORMAT, ou une cellule de textes (un menu).

  Selection est le choix de l'utilisateur : des cases [ligne colonne], ou
  des lignes ou des colonnes selon SelectionType ('cell', 'row',
  'column') ; Multiselect 'off' n'en laisse qu'une. SelectionChangedFcn et
  CellSelectionCallback le suivent.

  ColumnSortable, un logique ou un par colonne, laisse l'utilisateur trier
  les lignes par les flèches d'un en-tête ; ColumnRearrangeable 'on', tirer
  les colonnes. Data n'en change pas : DisplayData est ce qu'on voit, et
  DisplaySelection la sélection à l'écran. Selection et Indices comptent
  toujours dans Data, DisplayIndices à l'écran. DisplayDataChangedFcn suit
  un tri, un déplacement ou une correction (Interaction).

  Exemple :
     f = uifigure;
     t = uitable(f, 'Data', magic(3), 'ColumnName', {'a', 'b', 'c'});
     t.Data(1, 1)                    % 8
     t.ColumnEditable = [true false false];
     t.CellEditCallback = @(s, e) disp(e.NewData);
     t.ColumnSortable = true;
     t.DisplayDataChangedFcn = @(s, e) disp(s.DisplayData);
     close(f)

  Voir aussi UIFIGURE, UISTYLE, ADDSTYLE, UILISTBOX, TABLE, SORTROWS, FORMAT.
```

## `uitextarea`

```
UITEXTAREA Zone de texte à plusieurs lignes.
  H = UITEXTAREA(PARENT) pose une zone de texte dans PARENT (une
  fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
  parent, UITEXTAREA crée une fenêtre UIFIGURE.
  H = UITEXTAREA(...,Nom,Valeur,...) la règle : 'Value', 'Editable',
  'WordWrap' ('on' par défaut), 'Placeholder',
  'HorizontalAlignment'...

  Value est une cellule en colonne, une ligne par case.

  ValueChangedFcn est appelé quand l'utilisateur quitte la zone après
  l'avoir changée ; ValueChangingFcn, à chaque frappe.

  Exemple :
     f = uifigure;
     t = uitextarea(f, 'Value', {'Premier essai'; 'Second essai'});
     numel(t.Value)                  % 2
     close(f)

  Voir aussi UIFIGURE, UIEDITFIELD, SCROLL, UIGRIDLAYOUT.
```

## `uitogglebutton`

```
UITOGGLEBUTTON Bouton bascule d'un groupe.
  H = UITOGGLEBUTTON(GROUPE) pose un bouton bascule dans GROUPE, un UIBUTTONGROUP
  d'une fenêtre UIFIGURE. Un seul bouton du groupe est choisi ; le
  premier posé l'est d'abord.
  H = UITOGGLEBUTTON(...,Nom,Valeur,...) le règle : 'Text', 'Value',
  'Position'...

  Mettre Value à 1 choisit le bouton et relâche les autres. C'est le
  groupe qui répond quand l'utilisateur change de bouton, par son
  SelectionChangedFcn.

  Dans une figure ordinaire, employer UICONTROL.

  Exemple :
     f = uifigure;
     g = uibuttongroup(f, 'Position', [20 20 150 90]);
     a = uitogglebutton(g, 'Text', 'Rouge', 'Position', [10 50 100 22]);
     b = uitogglebutton(g, 'Text', 'Vert', 'Position', [10 20 100 22]);
     b.Value = 1;
     a.Value                         % 0
     g.SelectedObject.Text           % 'Vert'
     close(f)

  Voir aussi UIBUTTONGROUP, UIRADIOBUTTON, UICHECKBOX, UIFIGURE,
  UICONTROL.
```

## `uitoggletool`

```
UITOGGLETOOL Bouton à deux états d'une barre d'outils.
  H = UITOGGLETOOL(B) ajoute un bouton bascule à la barre d'outils B
  (UITOOLBAR), à droite des autres. Sans B, il va dans la barre de la
  figure courante, créée s'il le faut.
  H = UITOGGLETOOL(...,Nom,Valeur,...) le règle comme UIPUSHTOOL : 'Icon',
  'CData', 'Tooltip', 'Separator'...

  'State' dit s'il est enfoncé ('on') ou non ('off'). Un clic le change,
  lance 'OnCallback' ou 'OffCallback', puis 'ClickedCallback'. Changer State
  par programme lance aussi l'un des deux premiers.

  Exemple :
     f = uifigure;
     b = uitoolbar(f);
     h = uitoggletool(b, 'State', 'on');
     h.OffCallback = @(src, evt) disp('relevé');
     h.State = 'off';
     close(f)

  Voir aussi UITOOLBAR, UIPUSHTOOL, UITOGGLEBUTTON, UISWITCH.
```

## `uitoolbar`

```
UITOOLBAR Barre d'outils en haut d'une figure.
  H = UITOOLBAR(F) ajoute une barre d'outils à la figure F, ordinaire
  (FIGURE) ou d'application (UIFIGURE), sous celles qu'elle a déjà. Sans F,
  la barre va dans la figure courante.
  H = UITOOLBAR(...,Nom,Valeur,...) la règle : 'BackgroundColor',
  'Visible', 'ContextMenu'...

  UIPUSHTOOL et UITOGGLETOOL y posent des outils, de gauche à droite.
  H.Children les rend du plus à droite au plus à gauche ; y ranger les
  mêmes dans un autre ordre les déplace.

  Exemple :
     f = uifigure;
     h = uitoolbar(f);
     a = uipushtool(h, 'Tooltip', 'Ouvrir');
     b = uitoggletool(h, 'Tooltip', 'Grille');
     h.Children = flipud(h.Children);   % b passe à gauche de a
     close(f)

  Voir aussi UIPUSHTOOL, UITOGGLETOOL, UIMENU, UIFIGURE, FIGURE.
```

## `uitree`

```
UITREE Arbre, ou arbre à cases à cocher.
  H = UITREE(PARENT) pose un arbre dans PARENT (une fenêtre UIFIGURE, un
  UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UITREE crée une
  fenêtre UIFIGURE. Ses nœuds se créent par UITREENODE.
  H = UITREE(PARENT,'checkbox') pose un arbre dont chaque nœud a une case.
  H = UITREE(...,Nom,Valeur,...) le règle : 'Position', 'Editable' (le
  texte des nœuds se corrige sur place), 'Multiselect' (choisir plusieurs
  nœuds, sauf dans un arbre à cases)...

  SelectedNodes rend et règle les nœuds choisis ; CheckedNodes, les nœuds
  cochés d'un arbre à cases. Cocher un nœud coche tout ce qu'il porte ; un
  nœud dont tous les enfants sont cochés l'est aussi.

  Les rappels, et ce que porte leur second argument :
     SelectionChangedFcn     SelectedNodes, PreviousSelectedNodes
     NodeExpandedFcn         Node, le nœud déplié
     NodeCollapsedFcn        Node, le nœud replié
     NodeTextChangedFcn      Node, Text, PreviousText
     CheckedNodesChangedFcn  CheckedNodes, LeafCheckedNodes,
                             ParentCheckedNodes, IndeterminateCheckedNodes,
                             et les mêmes précédés de Previous
     ClickedFcn, DoubleClickedFcn   InteractionInformation : Node, Level,
                             Location, ScreenLocation

  Exemple :
     f = uifigure;
     t = uitree(f, 'checkbox');
     fruits = uitreenode(t, 'Text', 'Fruits');
     pomme = uitreenode(fruits, 'Text', 'Pomme');
     poire = uitreenode(fruits, 'Text', 'Poire');
     expand(t)
     t.CheckedNodes = [pomme poire];
     numel(t.CheckedNodes)           % 3 : Fruits l'est aussi
     close(f)

  Voir aussi UITREENODE, EXPAND, COLLAPSE, MOVE, ADDSTYLE, UIFIGURE.
```

## `uitreenode`

```
UITREENODE Nœud d'un arbre.
  H = UITREENODE(PARENT) ajoute un nœud à PARENT, un UITREE ou un autre
  nœud, après ceux qu'il porte déjà. Sans parent, UITREENODE crée une
  fenêtre et son arbre.
  H = UITREENODE(PARENT,FRERE) le place juste après le nœud FRERE, et
  H = UITREENODE(PARENT,FRERE,'before') juste avant.
  H = UITREENODE(...,Nom,Valeur,...) le règle : 'Text', 'Icon' (un
  fichier d'image), 'NodeData' (des données à soi, de toute sorte)...

  Un nœud naît replié : EXPAND le déplie. Children rend ses nœuds dans
  l'ordre où ils se présentent ; MOVE change cet ordre, et écrire Parent
  change le nœud de place dans l'arbre.

  Exemple :
     f = uifigure;
     t = uitree(f);
     p = uitreenode(t, 'Text', 'Mesures');
     a = uitreenode(p, 'Text', 'Essai 2', 'NodeData', [3 5]);
     b = uitreenode(p, a, 'before', 'Text', 'Essai 1');
     p.Children(1).Text              % 'Essai 1'
     close(f)

  Voir aussi UITREE, EXPAND, COLLAPSE, MOVE.
```

## `uiwait`

```
UIWAIT Attend uiresume ou la fermeture d'une figure.
  UIWAIT bloque l'exécution jusqu'à ce que UIRESUME soit appelé ou que
  la figure courante soit supprimée. UIWAIT(F) attend la figure F ;
  UIWAIT(F,DELAI) rend aussi la main au bout de DELAI secondes.

  Dans le bureau, les rappels des contrôles s'exécutent pendant
  l'attente : c'est ainsi qu'un bouton dont le rappel appelle
  UIRESUME(GCBF) rend la main au programme. Ctrl-C l'interrompt.

  Sans bureau (console, script en lot), il n'y a pas de fenêtre où
  cliquer : une attente sans délai rendrait la main jamais. UIWAIT
  avertit (MatLibre:uiwait:NoDisplay) et rend la main tout de suite ;
  avec un délai, il attend ce délai. La documentation de MATLAB ne dit
  rien de ce cas (hors-fonctions.md).

  F peut être une figure ou une fenêtre UIFIGURE.

  Exemple :
     f = figure('Visible', 'off');
     uicontrol(f, 'String', 'Continuer', 'Callback', 'uiresume(gcbf)');
     uiwait(f, 0.1);                 % rend la main au bout de 0,1 s
     close(f)

  Voir aussi UIRESUME, WAITFOR, UICONTROL, UIFIGURE, GCBF.
```

