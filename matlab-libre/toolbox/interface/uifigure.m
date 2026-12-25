function f = uifigure(varargin)
%UIFIGURE Crée une fenêtre d'application.
%   F = UIFIGURE crée une fenêtre faite pour une application et rend sa
%   figure. UIFIGURE(Nom,Valeur,...) la règle : 'Name' (son titre),
%   'Position' ([gauche bas largeur hauteur], en pixels), 'Color',
%   'Visible', 'CloseRequestFcn'...
%
%   On y pose ses composants avec UIBUTTON, UILABEL, UIEDITFIELD,
%   UIDROPDOWN, UISLIDER... ; UIGRIDLAYOUT les range tout seul. La
%   fermer les emporte.
%
%   C'est une figure, avec trois différences : elle mesure 560 sur 420
%   pixels, elle n'a ni menu ni barre d'outils, et HandleVisibility y vaut
%   'off'. GCF ne la rend donc pas, PLOT n'y trace pas de lui-même, et
%   CLOSE ALL ne la ferme pas (CLOSE ALL FORCE, oui) : on la désigne par
%   sa poignée. FINDALL trouve ses composants, FINDOBJ non.
%
%   Scrollable à 'on' y met des barres quand ce qu'elle porte dépasse en
%   haut ou à droite ; SCROLL la fait défiler.
%
%   Sans bureau, la fenêtre et ses composants gardent leur état et se
%   manient par programme ; rien ne s'affiche.
%
%   Exemple :
%      f = uifigure('Name', 'Convertisseur', 'Position', [100 100 320 200]);
%      f.Name                          % 'Convertisseur'
%      b = uibutton(f, 'Text', 'Convertir');
%      isequal(b.Parent, f)            % true
%      close(f)
%
%   Voir aussi UIGRIDLAYOUT, UIBUTTON, UILABEL, UIEDITFIELD, UIAXES,
%   UIALERT, UIWAIT, SCROLL, FIGURE, CLOSE.
    f = matlibre_uifigure(varargin{:});
end
