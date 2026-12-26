function move(noeud, frere, place)
%MOVE Déplace un nœud d'arbre.
%   MOVE(N,FRERE) place le nœud N juste après le nœud FRERE.
%   MOVE(N,FRERE,'before') le place juste avant ; 'after' est la place par
%   défaut. N emporte les nœuds qu'il porte.
%
%   Si FRERE a un autre parent, N change de parent.
%
%   Exemple :
%      f = uifigure;
%      t = uitree(f);
%      a = uitreenode(t, 'Text', 'Coureurs');
%      b = uitreenode(t, 'Text', 'Cyclistes');
%      move(b, a, 'before')
%      t.Children(1).Text              % 'Cyclistes'
%      close(f)
%
%   Voir aussi UITREENODE, UITREE, EXPAND, COLLAPSE.
    narginchk(2, 3);
    if nargin < 3
        place = 'after';
    end
    matlibre_arbre('move', noeud, frere, place);
end
