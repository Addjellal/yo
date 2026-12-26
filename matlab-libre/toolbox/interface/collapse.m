function collapse(parent, varargin)
%COLLAPSE Replie un arbre ou un nœud.
%   COLLAPSE(T) replie les nœuds de premier niveau de T, un UITREE. Ceux
%   qu'ils cachent gardent leur état.
%   COLLAPSE(N) replie le nœud N, un UITREENODE.
%   COLLAPSE(...,'all') replie aussi tout ce qu'ils portent.
%
%   Le rappel NodeCollapsedFcn n'est pas lancé : il répond à l'utilisateur.
%
%   Exemple :
%      f = uifigure;
%      t = uitree(f);
%      n = uitreenode(t, 'Text', 'Sports');
%      uitreenode(n, 'Text', 'Course');
%      expand(t)
%      collapse(t)
%      close(f)
%
%   Voir aussi EXPAND, MOVE, UITREE, UITREENODE.
    narginchk(1, 2);
    matlibre_arbre('collapse', parent, varargin{:});
end
