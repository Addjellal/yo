function h = uitreenode(varargin)
%UITREENODE Nœud d'un arbre.
%   H = UITREENODE(PARENT) ajoute un nœud à PARENT, un UITREE ou un autre
%   nœud, après ceux qu'il porte déjà. Sans parent, UITREENODE crée une
%   fenêtre et son arbre.
%   H = UITREENODE(PARENT,FRERE) le place juste après le nœud FRERE, et
%   H = UITREENODE(PARENT,FRERE,'before') juste avant.
%   H = UITREENODE(...,Nom,Valeur,...) le règle : 'Text', 'Icon' (un
%   fichier d'image), 'NodeData' (des données à soi, de toute sorte)...
%
%   Un nœud naît replié : EXPAND le déplie. Children rend ses nœuds dans
%   l'ordre où ils se présentent ; MOVE change cet ordre, et écrire Parent
%   change le nœud de place dans l'arbre.
%
%   Exemple :
%      f = uifigure;
%      t = uitree(f);
%      p = uitreenode(t, 'Text', 'Mesures');
%      a = uitreenode(p, 'Text', 'Essai 2', 'NodeData', [3 5]);
%      b = uitreenode(p, a, 'before', 'Text', 'Essai 1');
%      p.Children(1).Text              % 'Essai 1'
%      close(f)
%
%   Voir aussi UITREE, EXPAND, COLLAPSE, MOVE.
    h = matlibre_uicomposant('uitreenode', varargin{:});
end
