function H = fcontour(varargin)
%FCONTOUR Lignes de niveau d'une fonction donnée par une poignée.
%   FCONTOUR(F) trace les lignes de niveau de F sur [-5 5] x [-5 5].
%
%   FCONTOUR(F,[A B]) emploie le carré [A B] x [A B].
%   FCONTOUR(F,[A B C D]) emploie le rectangle donné.
%
%   FCONTOUR(...,STYLE) règle le trait et la couleur des lignes.
%   FCONTOUR(...,NOM,VALEUR) règle les propriétés : 'LevelList' impose les
%   niveaux, 'LevelStep' leur écart, 'Fill' à 'on' colore entre les lignes ;
%   'MeshDensity' est le nombre de points par direction, 71 par défaut. Une
%   grille trop grossière donne des lignes anguleuses.
%
%   FCONTOUR(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   H = FCONTOUR(...) rend un objet FunctionContour. Changer sa Function, ses
%   intervalles XRange et YRange ou sa MeshDensity retrace les lignes.
%
%   Exemples :
%      fcontour(@(x, y) x.^2 + y.^2, [-2 2]);
%      h = fcontour(@(x, y) sin(x) + cos(y), [-pi pi], 'LevelList', -1:0.5:1);
%      h.Fill = 'on';
%
%   Voir aussi CONTOUR, FSURF, FMESH, FPLOT, EZCONTOUR.
    H = matlibre_trace_fonction('fcontour', varargin);
    if nargout == 0
        clear H;
    end
end
