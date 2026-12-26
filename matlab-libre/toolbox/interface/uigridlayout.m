function h = uigridlayout(varargin)
%UIGRIDLAYOUT Grille qui range les composants.
%   G = UIGRIDLAYOUT(PARENT) pose une grille de deux lignes et deux
%   colonnes qui occupe tout PARENT : une fenêtre UIFIGURE, un UIPANEL, un
%   UITAB ou une autre grille. Sans parent, UIGRIDLAYOUT crée une fenêtre
%   UIFIGURE.
%   G = UIGRIDLAYOUT(PARENT,[M N]) la fait de M lignes et N colonnes.
%   G = UIGRIDLAYOUT(...,Nom,Valeur,...) la règle.
%
%   RowHeight et ColumnWidth donnent la taille de chaque ligne et de
%   chaque colonne : un nombre de pixels ; 'fit', juste ce qu'il faut à
%   son contenu ; '1x', '2x'..., une part de la place qui reste.
%   RowSpacing et ColumnSpacing sont les espaces entre les cases (10
%   pixels), Padding les marges [gauche bas droite haut].
%
%   Un composant posé dans la grille prend la première case libre, de
%   gauche à droite puis de haut en bas. Sa propriété Layout le déplace :
%   H.Layout.Row = 2 ; H.Layout.Column = [1 3] l'étale sur trois colonnes.
%   Sa Position se lit, mais ne s'écrit pas.
%
%   Scrollable à 'on' lui donne des barres quand ses rangées ou ses colonnes
%   de taille fixe dépassent.
%
%   Exemple :
%      f = uifigure('Position', [100 100 320 120]);
%      g = uigridlayout(f, [2 2]);
%      g.RowHeight = {22, '1x'};
%      g.ColumnWidth = {100, '1x'};
%      t = uilabel(g, 'Text', 'Nom');
%      e = uieditfield(g);
%      b = uibutton(g, 'Text', 'Valider');
%      b.Layout.Column = [1 2];
%      b.Layout.Row                    % 2
%      e.Position(3)                   % 190
%      close(f)
%
%   Voir aussi UIFIGURE, UIPANEL, UITABGROUP, SCROLL, UIBUTTON, UILABEL.
    h = matlibre_uicomposant('uigridlayout', varargin{:});
end
