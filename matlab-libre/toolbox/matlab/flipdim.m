function b = flipdim(a, dim)
%FLIPDIM Retourne un tableau le long d'une dimension.
%   B = FLIPDIM(A,DIM) : DIM 1 renverse les lignes, DIM 2 les colonnes.
%   MATLAB conseille FLIP, qui fait la même chose.
%
%   Exemple :
%      flipdim([1 4; 2 5; 3 6], 1)      % [3 6; 2 5; 1 4]
%
%   Voir aussi FLIP, FLIPUD, FLIPLR.
    b = flip(a, dim);
end
