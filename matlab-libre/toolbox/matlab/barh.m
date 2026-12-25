function H = barh(varargin)
%BARH Diagramme en barres horizontales.
%   BARH(Y) trace une barre horizontale par élément de Y, la première en
%   bas. BARH(X,Y) place les barres aux ordonnées X. Une matrice Y fait une
%   série par colonne.
%
%   BARH(...,LARGEUR) donne aux barres une largeur relative, 0.8 par
%   défaut. Une largeur de 1 les fait se toucher.
%
%   BARH(...,'stacked') empile les séries au lieu de les grouper.
%
%   BARH(...,COULEUR) et BARH(...,NOM,VALEUR) prennent ce que prend BAR.
%
%   H = BARH(...) rend un objet Bar par série, comme BAR, sa propriété
%   Horizontal à 'on'.
%
%   Une barre horizontale se lit mieux qu'une verticale quand les
%   étiquettes sont longues : c'est le seul motif de préférer BARH à BAR.
%
%   BARH(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   Exemples :
%      barh([3 5 2 7]);
%      yticklabels({'nord', 'sud', 'est', 'ouest'});
%
%      b = barh([10 20 30], 0.5);
%      text(b.YEndPoints + 0.3, b.XEndPoints, string(b.YData));
%
%   Voir aussi BAR, BAR3, PARETO, STAIRS, FILL, YTICKLABELS.
    H = bar(varargin{:}, 'Horizontal', 'on');
    if nargout == 0
        clear H;
    end
end
