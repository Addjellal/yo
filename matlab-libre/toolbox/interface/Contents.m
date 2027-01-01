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
