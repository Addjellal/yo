function lignes = stream3(varargin)
%STREAM3 Points des lignes de courant d'un champ de l'espace.
%   L = STREAM3(X,Y,Z,U,V,W,DEPARTX,DEPARTY,DEPARTZ) suit le
%   champ (U,V,W), donné aux points (X,Y,Z), depuis chaque point de départ. L
%   est une cellule, une matrice de 3 colonnes par ligne, à passer à
%   STREAMLINE.
%   L = STREAM3(U,V,W,DEPARTX,DEPARTY,DEPARTZ) prend les indices pour
%   coordonnées.
%   L = STREAM3(...,[PAS MAXIMUM]) choisit le pas, 0.1 par défaut, et le
%   nombre de points d'une ligne, 10000 au plus par défaut.
%
%   Le pas se compte en mailles. La ligne s'arrête au bord de la grille, ou là
%   où le champ est nul ou NaN. Le champ s'interpole linéairement, et chaque
%   pas suit la méthode du point milieu : la page de MATLAB ne dit pas la
%   sienne.
%
%   Exemple :
%      u = ones(3, 3, 3);
%      l = stream3(u, 0 * u, 0 * u, 1, 2, 2);
%      l{1}(end, :)      % 3  2  2
%
%   Voir aussi STREAMLINE, STREAM2, QUIVER, MESHGRID, INTERP3.
    [grilles, vitesses, departs, reste] = matlibre_champ_courant(3, varargin);
    options = [0.1 10000];
    if ~isempty(reste)
        v = double(reste{1});
        if isempty(v) || numel(v) > 2 || any(~(v > 0))
            error('MATLAB:stream3:InvalidOptions', ...
                  'Options must be a step size, or a step size and a number of vertices.');
        end
        options(1:numel(v)) = v;
    end
    lignes = matlibre_courant(grilles, vitesses, departs, options);
end
