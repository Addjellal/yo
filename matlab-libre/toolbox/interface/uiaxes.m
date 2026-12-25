function h = uiaxes(varargin)
%UIAXES Axes d'une application.
%   H = UIAXES(PARENT) pose des axes dans PARENT (une fenêtre UIFIGURE,
%   un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UIAXES crée
%   une fenêtre UIFIGURE.
%   H = UIAXES(...,Nom,Valeur,...) les règle, comme AXES : 'Position',
%   'XLim', 'XGrid', 'Title'...
%
%   On y trace en les nommant : PLOT(H,X,Y), TITLE(H,TEXTE),
%   XLABEL(H,TEXTE), CLA(H)...
%
%   Position compte en pixels : [10 10 400 300] par défaut. Elle englobe
%   les graduations et les étiquettes, comme OuterPosition ; InnerPosition
%   est la boîte où l'on trace, et TightInset ce que les textes prennent
%   autour d'elle.
%
%   Exemple :
%      f = uifigure;
%      a = uiaxes(f, 'Position', [20 20 300 200]);
%      p = plot(a, 1:3, [2 4 3]);
%      title(a, 'Mesures')
%      a.Title.String                  % 'Mesures'
%      isequal(p.Parent, a)            % true
%      close(f)
%
%   Voir aussi UIFIGURE, AXES, PLOT, UIGRIDLAYOUT, UIPANEL.
    h = matlibre_uicomposant('uiaxes', varargin{:});
end
