function H = fsurf(varargin)
%FSURF Trace une surface donnée par une poignée.
%   FSURF(F) trace F sur le carré [-5 5] x [-5 5]. F est une poignée de
%   deux variables, F(X,Y).
%
%   FSURF(F,[A B]) emploie le carré [A B] x [A B].
%   FSURF(F,[A B C D]) emploie le rectangle [A B] x [C D].
%
%   FSURF(FX,FY,FZ) trace la surface paramétrée (FX(u,v),FY(u,v),FZ(u,v)),
%   u et v parcourant [-5 5] ; FSURF(FX,FY,FZ,[A B C D]) fixe leurs
%   intervalles.
%
%   FSURF(...,STYLE) règle le trait, la couleur et le marqueur des arêtes.
%   FSURF(...,NOM,VALEUR) règle les propriétés : EdgeColor, FaceAlpha,
%   LineWidth... 'MeshDensity' est le nombre de points par direction, 35 par
%   défaut. MATLAB en ajoute où il faut, MatLibre non.
%
%   H = FSURF(...) rend un objet FunctionSurface, ou
%   ParameterizedFunctionSurface. Changer sa Function, ses intervalles ou sa
%   MeshDensity retrace la surface.
%
%   FSURF(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   Exemples :
%      fsurf(@(x, y) x .* exp(-x.^2 - y.^2), [-2 2]);
%      fsurf(@(x, y) sin(x) .* cos(y), [-pi pi -pi pi], 'EdgeColor', 'none');
%      r = @(u) 2 + cos(u);
%      fsurf(@(u, v) r(u) .* cos(v), @(u, v) r(u) .* sin(v), ...
%            @(u, v) sin(u), [0 2*pi]);                  % un tore
%
%   Voir aussi SURF, FCONTOUR, FMESH, FPLOT, EZSURF, MESHGRID.
    H = matlibre_trace_fonction('fsurf', varargin);
    if nargout == 0
        clear H;
    end
end
