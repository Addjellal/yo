function H = fplot3(varargin)
%FPLOT3 Courbe paramétrée de l'espace.
%   FPLOT3(FX,FY,FZ) trace la courbe (FX(t),FY(t),FZ(t)) pour t allant de
%   -5 à 5. Les trois arguments sont des poignées d'une variable.
%   FPLOT3(FX,FY,FZ,[A B]) emploie l'intervalle donné.
%   FPLOT3(...,STYLE) et FPLOT3(...,NOM,VALEUR) prennent ce que prend PLOT3 ;
%   'MeshDensity' est le nombre de points.
%
%   H = FPLOT3(...) rend un objet ParameterizedFunctionLine : XFunction,
%   YFunction, ZFunction et TRange se changent.
%
%   L'échantillonnage est régulier en paramètre, non en longueur d'arc :
%   une courbe qui accélère est donc moins finement décrite là où elle va
%   vite. Serrer l'intervalle est le remède.
%
%   FPLOT3(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   Exemple :
%      fplot3(@(t) sin(t), @(t) cos(t), @(t) t, [0 6*pi]);   % une helice
%
%   Voir aussi FPLOT, PLOT3, FSURF, FIMPLICIT3.
    H = matlibre_trace_fonction('fplot3', varargin);
    if nargout == 0
        clear H;
    end
end
