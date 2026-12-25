function h = uitabgroup(varargin)
%UITABGROUP Groupe d'onglets.
%   G = UITABGROUP(PARENT) pose un groupe d'onglets dans PARENT : une
%   figure, une fenêtre UIFIGURE, un UIPANEL, un UITAB ou une
%   UIGRIDLAYOUT. Sans parent, il va dans la figure courante.
%   G = UITABGROUP(...,Nom,Valeur,...) le règle : 'TabLocation' ('top',
%   'bottom', 'left' ou 'right'), 'SelectedTab', 'Position'...
%
%   On y pose des onglets avec UITAB. SelectedTab est celui qu'on voit,
%   le premier par défaut. SelectionChangedFcn est appelé quand
%   l'utilisateur change d'onglet, avec OldValue et NewValue.
%
%   Exemple :
%      f = uifigure;
%      g = uitabgroup(f, 'Position', [20 20 300 200]);
%      a = uitab(g, 'Title', 'Données');
%      b = uitab(g, 'Title', 'Options');
%      g.SelectedTab.Title             % 'Données'
%      g.SelectedTab = b;
%      numel(g.Children)               % 2
%      close(f)
%
%   Voir aussi UITAB, UIPANEL, UIGRIDLAYOUT, UIFIGURE.
    h = matlibre_uicomposant('uitabgroup', varargin{:});
end
