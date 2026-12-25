function expand(parent, varargin)
%EXPAND Déplie un arbre ou un nœud.
%   EXPAND(T) déplie les nœuds de premier niveau de T, un UITREE.
%   EXPAND(N) déplie le nœud N, un UITREENODE.
%   EXPAND(...,'all') déplie aussi tout ce qu'ils portent.
%
%   Le rappel NodeExpandedFcn n'est pas lancé : il répond à l'utilisateur.
%
%   Exemple :
%      f = uifigure;
%      t = uitree(f);
%      n = uitreenode(t, 'Text', 'Sports');
%      uitreenode(n, 'Text', 'Course');
%      expand(t, 'all')
%      close(f)
%
%   Voir aussi COLLAPSE, MOVE, UITREE, UITREENODE.
    narginchk(1, 2);
    matlibre_arbre('expand', parent, varargin{:});
end
