function h = uitable(varargin)
%UITABLE Tableau de données.
%   H = UITABLE(PARENT) pose un tableau dans PARENT (une figure, une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, il va dans la figure courante.
%   H = UITABLE(...,Nom,Valeur,...) le règle : 'Data' (une matrice, une
%   cellule ou une table), 'ColumnName', 'RowName', 'Position'...
%
%   ColumnName et RowName valent 'numbered' par défaut. Écrire Data
%   remplace tout le tableau.
%
%   L'utilisateur ne peut pas encore changer une case à l'écran :
%   ColumnEditable et CellEditCallback se gardent sans effet.
%
%   Exemple :
%      f = uifigure;
%      t = uitable(f, 'Data', magic(3), 'ColumnName', {'a', 'b', 'c'});
%      t.Data(1, 1)                    % 8
%      size(t.Data)                    % [3 3]
%      close(f)
%
%   Voir aussi UIFIGURE, UILISTBOX, TABLE, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uitable', varargin{:});
end
