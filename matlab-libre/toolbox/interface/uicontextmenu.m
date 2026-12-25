function cm = uicontextmenu(varargin)
%UICONTEXTMENU Menu qui s'ouvre d'un clic droit.
%   CM = UICONTEXTMENU(F) crée un menu contextuel dans la figure F (FIGURE
%   ou UIFIGURE) ; sans F, dans la figure courante, créée s'il le faut. Ses
%   lignes se créent par UIMENU(CM,...). Il s'ouvre quand on clique du bouton
%   droit l'objet dont la propriété ContextMenu le désigne : un composant,
%   une figure, un axe, une courbe de la même figure.
%   CM = UICONTEXTMENU(...,Nom,Valeur,...) le règle. 'ContextMenuOpeningFcn'
%   se lance avant qu'il ne s'ouvre ; dans une UIFIGURE, sur un composant,
%   son second argument porte :
%      ContextObject           l'objet cliqué
%      InteractionInformation  Location et ScreenLocation, le point en
%                              pixels dans le parent et dans l'écran ; pour un
%                              UITABLE, Row, Column, DisplayRow,
%                              DisplayColumn, RowHeader et ColumnHeader ;
%                              pour un UITREE, Node et Level ; pour un
%                              UILISTBOX, Item
%
%   OPEN(CM,X,Y) l'ouvre par programme.
%
%   Exemple :
%      f = uifigure;
%      b = uibutton(f);
%      cm = uicontextmenu(f);
%      uimenu(cm, 'Text', 'Renommer');
%      uimenu(cm, 'Text', 'Effacer');
%      b.ContextMenu = cm;
%      get(cm.Children(1), 'Text')     % 'Effacer' : le dernier en tête
%      close(f)
%
%   Voir aussi UIMENU, OPEN, UIFIGURE, UITREE.
    cm = matlibre_uicomposant('uicontextmenu', varargin{:});
end
