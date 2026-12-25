function m = uimenu(varargin)
%UIMENU Menu en haut d'une figure, ou ligne d'un menu.
%   M = UIMENU(PARENT) crée un menu. PARENT est une figure (FIGURE ou
%   UIFIGURE) : le menu va dans la barre en haut de sa fenêtre ; ou un autre
%   menu, ou un UICONTEXTMENU : c'est une de ses lignes. Sans parent, le
%   menu va dans la figure courante, créée s'il le faut.
%   M = UIMENU(...,Nom,Valeur,...) le règle :
%      'Text'             son texte ; « & » souligne la lettre qui suit, que
%                         l'on tape avec Alt, et « && » écrit un « & »
%      'MenuSelectedFcn'  ce qui se lance quand on le choisit ou le déplie
%      'Accelerator'      une lettre : Ctrl et elle choisissent la ligne ;
%                         sans effet en haut de la figure, ni sur un menu
%                         qui en porte d'autres
%      'Separator'        'on' : un trait au-dessus de la ligne
%      'Checked'          'on' : la ligne est cochée
%      'Enable', 'Visible', 'ForegroundColor', 'Tooltip'...
%
%   Children rend ses lignes, la dernière en tête ; l'écrire dans un autre
%   ordre les range autrement.
%
%   Le second argument de MenuSelectedFcn porte ContextObject et
%   InteractionInformation quand le menu contextuel s'est ouvert sur un
%   composant d'UIFIGURE : ce sont ceux d'UICONTEXTMENU.
%
%   Exemple :
%      f = uifigure;
%      fichier = uimenu(f, 'Text', '&Fichier');
%      ouvrir = uimenu(fichier, 'Text', '&Ouvrir', 'Accelerator', 'O');
%      fermer = uimenu(fichier, 'Text', '&Fermer', 'Separator', 'on', ...
%                      'MenuSelectedFcn', @(src, evt) close(f));
%      numel(fichier.Children)         % 2
%      close(f)
%
%   Voir aussi UICONTEXTMENU, UIFIGURE, FIGURE, UITREE.
    m = matlibre_uicomposant('uimenu', varargin{:});
end
