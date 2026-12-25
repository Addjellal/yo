function h = uilamp(varargin)
%UILAMP Voyant de couleur.
%   H = UILAMP(PARENT) pose un voyant rond et vert dans PARENT (une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, UILAMP crée une fenêtre UIFIGURE.
%   H = UILAMP(...,Nom,Valeur,...) le règle : 'Color', 'Position',
%   'Enable', 'Tooltip'...
%
%   Exemple :
%      f = uifigure;
%      v = uilamp(f, 'Color', 'red');
%      v.Color                         % [1 0 0]
%      close(f)
%
%   Voir aussi UIFIGURE, UISWITCH, UIGAUGE, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uilamp', varargin{:});
end
