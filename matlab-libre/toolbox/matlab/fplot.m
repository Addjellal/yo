function [H, y] = fplot(varargin)
%FPLOT Trace une fonction donnée par une poignée.
%   FPLOT(F) trace F sur l'intervalle [-5 5], ou entre les limites de l'axe
%   si elles sont fixées et qu'il garde ses tracés (HOLD). F est une poignée
%   d'une variable.
%
%   FPLOT(F,[A B]) trace sur l'intervalle donné.
%
%   FPLOT(FX,FY) trace la courbe paramétrée dont l'abscisse est FX(t) et
%   l'ordonnée FY(t), t parcourant [-5 5].
%   FPLOT(FX,FY,[A B]) fixe l'intervalle du paramètre.
%
%   FPLOT(...,STYLE) prend une chaîne de style, comme PLOT.
%   FPLOT(...,NOM,VALEUR) règle les propriétés : LineWidth, Color, Marker,
%   DisplayName... 'MeshDensity' est le nombre de points, 23 par défaut.
%   MATLAB en ajoute là où la courbe tourne vite ; MatLibre emploie un pas
%   constant et au moins 400 points.
%
%   H = FPLOT(...) rend un objet FunctionLine, ou ParameterizedFunctionLine.
%   Changer sa Function, son XRange (TRange) ou sa MeshDensity retrace la
%   courbe ; XData et YData en sont les points.
%
%   [X,Y] = FPLOT(...) rend les points sans tracer.
%
%   FPLOT(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   Exemples :
%      fplot(@(x) sin(x) ./ x, [-20 20]);
%      fplot(@(t) cos(3*t), @(t) sin(2*t), [0 2*pi]);   % une Lissajous
%      h = fplot(@sin, [0 2*pi], 'r--');
%      h.Function = @cos;
%
%   Voir aussi PLOT, FSURF, FCONTOUR, EZPLOT, FIMPLICIT.
    if nargout > 1
        [H, y] = matlibre_echantillon(matlibre_trace_fonction('points', varargin), false);
        H = H';
        y = y';
        return;
    end
    H = matlibre_trace_fonction('fplot', varargin);
    if nargout == 0
        clear H;
    end
end
