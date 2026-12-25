function H = fimplicit(varargin)
%FIMPLICIT Courbe implicite F(x,y) = 0.
%   FIMPLICIT(F) trace l'ensemble des points où F s'annule, sur
%   [-5 5] x [-5 5]. F est une poignée de deux variables.
%
%   FIMPLICIT(F,[A B]) emploie le carré [A B] x [A B].
%   FIMPLICIT(F,[A B C D]) emploie le rectangle donné.
%
%   FIMPLICIT(...,STYLE) et FIMPLICIT(...,NOM,VALEUR) règlent la ligne, comme
%   PLOT ; 'MeshDensity' est le nombre de points par direction, 151 par
%   défaut.
%
%   H = FIMPLICIT(...) rend un objet ImplicitFunctionLine. Changer sa
%   Function, ses intervalles XRange et YRange ou sa MeshDensity retrace la
%   courbe ; XData et YData en sont les points, un NaN entre deux morceaux.
%
%   La courbe est obtenue comme la ligne de niveau zéro de F, par la même
%   méthode que CONTOUR : c'est exactement ce qu'est une courbe
%   implicite.
%
%   FIMPLICIT(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   Exemples :
%      fimplicit(@(x, y) x.^2 + y.^2 - 1);              % le cercle unite
%      fimplicit(@(x, y) x.^3 + y.^3 - 3*x.*y, [-3 3]); % le folium
%      fimplicit(@(x, y) y.^2 - x.^3 + x, [-2 3]);      % une cubique
%
%   Voir aussi FCONTOUR, CONTOUR, FPLOT, EZPLOT, FSURF.
    H = matlibre_trace_fonction('fimplicit', varargin);
    if nargout == 0
        clear H;
    end
end
