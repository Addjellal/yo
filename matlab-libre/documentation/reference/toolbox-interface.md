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
%   closeApp       - Supprime une fenêtre et ses composants
%
% Composants
%   uibutton       - Bouton à presser, ou à deux états
%   uilabel        - Texte
%   uieditfield    - Champ de texte ou de nombre
%   uitextarea     - Zone de texte à plusieurs lignes
%   uispinner      - Champ de nombre à deux flèches
%   uicheckbox     - Case à cocher
%   uiradiobutton  - Bouton radio
%   uitogglebutton - Bouton bascule
%   uiswitch       - Interrupteur
%   uidropdown     - Liste déroulante
%   uilistbox      - Zone de liste
%   uislider       - Curseur
%   uiaxes         - Axes
%   uitable        - Tableau de données
%   uigauge        - Cadran
%   uilamp         - Voyant
%
% Dialogue et attente
%   uialert        - Montre un message dans la fenêtre
%   uiconfirm      - Pose une question dans la fenêtre
%   uiwait         - Attend uiresume ou la fermeture d'une figure
%   uiresume       - Reprend ce qu'uiwait suspend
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

  Voir aussi UICONFIRM, UIFIGURE, ERRORDLG, WARNDLG, MSGBOX.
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

  Voir aussi UIALERT, UIFIGURE, QUESTDLG.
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

  Sans bureau, la fenêtre et ses composants gardent leur état et se
  manient par programme ; rien ne s'affiche.

  Exemple :
     f = uifigure('Name', 'Convertisseur', 'Position', [100 100 320 200]);
     f.Name                          % 'Convertisseur'
     b = uibutton(f, 'Text', 'Convertir');
     isequal(b.Parent, f)            % true
     close(f)

  Voir aussi UIGRIDLAYOUT, UIBUTTON, UILABEL, UIEDITFIELD, UIAXES,
  UIALERT, UIWAIT, FIGURE, CLOSE.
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

  Voir aussi UIFIGURE, UIPANEL, UITABGROUP, UIBUTTON, UILABEL.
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

  Voir aussi UIFIGURE, UIDROPDOWN, UITABLE, UIGRIDLAYOUT.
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

  Voir aussi UICONTROL, UIBUTTONGROUP, UIFIGURE, UITABLE, UIAXES, AXES.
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
  H = UISLIDER(...,Nom,Valeur,...) le règle : 'Limits' ([0 100] par
  défaut), 'Value', 'Orientation' ('horizontal' ou 'vertical'), 'Step'
  (le pas), 'MajorTicks', 'MajorTickLabels', 'MinorTicks'...

  Changer Limits ramène Value entre les nouvelles bornes. Une Value
  donnée hors des bornes est refusée.

  ValueChangingFcn est appelé pendant que l'utilisateur tire le
  curseur : event.Value porte la valeur de passage, Value ne bouge pas
  encore. ValueChangedFcn l'est quand il le lâche, avec Value et
  PreviousValue.

  Le curseur à deux pouces (UISLIDER(PARENT,'range')) n'est pas encore
  fait.

  Exemple :
     f = uifigure;
     s = uislider(f, 'Limits', [0 10], 'Value', 8);
     s.Limits = [0 5];
     s.Value                         % 5
     close(f)

  Voir aussi UIFIGURE, UISPINNER, UIEDITFIELD, UIGAUGE, UIGRIDLAYOUT.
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

  ColumnName et RowName valent 'numbered' par défaut. Écrire Data
  remplace tout le tableau.

  L'utilisateur ne peut pas encore changer une case à l'écran :
  ColumnEditable et CellEditCallback se gardent sans effet.

  Exemple :
     f = uifigure;
     t = uitable(f, 'Data', magic(3), 'ColumnName', {'a', 'b', 'c'});
     t.Data(1, 1)                    % 8
     size(t.Data)                    % [3 3]
     close(f)

  Voir aussi UIFIGURE, UILISTBOX, TABLE, UIGRIDLAYOUT.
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

  Voir aussi UIFIGURE, UIEDITFIELD, UILABEL, UIGRIDLAYOUT.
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

