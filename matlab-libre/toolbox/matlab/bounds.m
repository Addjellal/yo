function [bas, haut] = bounds(x, varargin)
%BOUNDS Minimum et maximum en un seul appel.
%   [B,H] = BOUNDS(X) rend le plus petit et le plus grand élément d'un
%   vecteur, ou de chaque colonne d'une matrice : la réduction suit la
%   première dimension qui n'est pas de taille 1.
%   [B,H] = BOUNDS(X,DIM) suit la dimension DIM, ou toutes celles du vecteur
%   DIM ; BOUNDS(X,"all") réduit tout le tableau.
%   [B,H] = BOUNDS(...,"includemissing") rend NaN dès qu'une valeur manque ;
%   "omitmissing", par défaut, ignore les valeurs manquantes.
%
%   Exemple :
%      [bas, haut] = bounds([3 1 4 1 5]);
%      [bas haut]                              % [1 5]
%      [bas, haut] = bounds([1 2; 3 0], 2);
%      [bas haut]                              % [1 2; 0 3]
%
%   Voir aussi MIN, MAX, RANGE.
    if isempty(varargin)
        bas = min(x);
        haut = max(x);
    else
        bas = min(x, [], varargin{:});
        haut = max(x, [], varargin{:});
    end
end
