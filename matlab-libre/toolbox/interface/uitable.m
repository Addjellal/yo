function h = uitable(varargin)
%UITABLE Tableau de données.
%   H = UITABLE(PARENT) pose un tableau dans PARENT (une figure, une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, il va dans la figure courante.
%   H = UITABLE(...,Nom,Valeur,...) le règle : 'Data' (une matrice, une
%   cellule ou une table), 'ColumnName', 'RowName', 'Position'...
%
%   ColumnName et RowName valent 'numbered' par défaut ; {} retire
%   l'en-tête. ColumnWidth vaut 'auto', 'fit', '1x', ou une cellule de ces
%   mots et de largeurs en pixels. Une table ne va que dans une UIFIGURE.
%
%   ColumnEditable, un logique ou un par colonne, laisse l'utilisateur
%   corriger les cases : Data suit, puis CellEditCallback reçoit Indices,
%   PreviousData, EditData, NewData et Error. ColumnFormat donne l'aspect
%   d'une colonne : 'char', 'logical' (des cases à cocher), 'numeric', un nom
%   de FORMAT, ou une cellule de textes (un menu).
%
%   Selection est le choix de l'utilisateur : des cases [ligne colonne], ou
%   des lignes ou des colonnes selon SelectionType ('cell', 'row',
%   'column') ; Multiselect 'off' n'en laisse qu'une. SelectionChangedFcn et
%   CellSelectionCallback le suivent.
%
%   ColumnSortable, un logique ou un par colonne, laisse l'utilisateur trier
%   les lignes par les flèches d'un en-tête ; ColumnRearrangeable 'on', tirer
%   les colonnes. Data n'en change pas : DisplayData est ce qu'on voit, et
%   DisplaySelection la sélection à l'écran. Selection et Indices comptent
%   toujours dans Data, DisplayIndices à l'écran. DisplayDataChangedFcn suit
%   un tri, un déplacement ou une correction (Interaction).
%
%   Exemple :
%      f = uifigure;
%      t = uitable(f, 'Data', magic(3), 'ColumnName', {'a', 'b', 'c'});
%      t.Data(1, 1)                    % 8
%      t.ColumnEditable = [true false false];
%      t.CellEditCallback = @(s, e) disp(e.NewData);
%      t.ColumnSortable = true;
%      t.DisplayDataChangedFcn = @(s, e) disp(s.DisplayData);
%      close(f)
%
%   Voir aussi UIFIGURE, UISTYLE, ADDSTYLE, UILISTBOX, TABLE, SORTROWS, FORMAT.
    h = matlibre_uicomposant('uitable', varargin{:});
end
