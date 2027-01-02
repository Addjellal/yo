function lignes = stream2(varargin)
%STREAM2 Points des lignes de courant d'un champ plan.
%   L = STREAM2(X,Y,U,V,DEPARTX,DEPARTY) suit le
%   champ (U,V), donné aux points (X,Y), depuis chaque point de départ. L
%   est une cellule, une matrice de 2 colonnes par ligne, à passer à
%   STREAMLINE.
%   L = STREAM2(U,V,DEPARTX,DEPARTY) prend les indices pour
%   coordonnées.
%   L = STREAM2(...,[PAS MAXIMUM]) choisit le pas, 0.1 par défaut, et le
%   nombre de points d'une ligne, 10000 au plus par défaut.
%
%   Le pas se compte en mailles. La ligne s'arrête au bord de la grille, ou là
%   où le champ est nul ou NaN. Le champ s'interpole linéairement, et chaque
%   pas suit la méthode du point milieu : la page de MATLAB ne dit pas la
%   sienne.
%
%   Exemple :
%      [x, y] = meshgrid(0:4);
%      l = stream2(x, y, ones(5), ones(5), 0, 1);
%      l{1}(end, :)      % 3  4
%
%   Voir aussi STREAMLINE, STREAM3, QUIVER, MESHGRID, INTERP2.
    [grilles, vitesses, departs, reste] = matlibre_champ_courant(2, varargin);
    options = [0.1 10000];
    if ~isempty(reste)
        v = double(reste{1});
        if isempty(v) || numel(v) > 2 || any(~(v > 0))
            error('MATLAB:stream2:InvalidOptions', ...
                  'Options must be a step size, or a step size and a number of vertices.');
        end
        options(1:numel(v)) = v;
    end
    lignes = matlibre_courant(grilles, vitesses, departs, options);
end
