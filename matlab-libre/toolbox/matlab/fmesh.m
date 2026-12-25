function H = fmesh(varargin)
%FMESH Trace le maillage d'une surface donnée par une poignée.
%   FMESH(F) fait ce que fait FSURF, en dessinant le maillage — faces
%   blanches, arêtes colorées, comme MESH — plutôt que la surface pleine.
%
%   FMESH(F,[A B]) et FMESH(F,[A B C D]) fixent le domaine, FMESH(FX,FY,FZ)
%   trace une surface paramétrée, comme FSURF.
%   FMESH(...,STYLE) règle le trait, la couleur et le marqueur du maillage ;
%   FMESH(...,NOM,VALEUR), les propriétés, dont 'MeshDensity'.
%
%   FMESH(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   H = FMESH(...) rend un objet FunctionSurface, ou
%   ParameterizedFunctionSurface.
%
%   Exemples :
%      fmesh(@(x, y) x.^2 - y.^2, [-2 2]);
%
%   Voir aussi FSURF, FCONTOUR, MESH, FPLOT, EZMESH.
    H = matlibre_trace_fonction('fmesh', varargin);
    if nargout == 0
        clear H;
    end
end
