function p = digitsPattern(varargin)
%DIGITSPATTERN Motif : une suite de chiffres.
%   P = DIGITSPATTERN en prend une ou plus, autant que possible.
%   P = DIGITSPATTERN(N) en prend exactement N.
%   P = DIGITSPATTERN(MINI,MAXI) en prend entre MINI et MAXI, le plus
%   possible ; MAXI peut être Inf.
%
%   Exemple :
%      extract("12 rue, 75011", digitsPattern)      % ["12"; "75011"]
%
%   Voir aussi PATTERN, LETTERSPATTERN, ALPHANUMERICSPATTERN, EXTRACT.
    narginchk(0, 2);
    [quantite, ecrit] = pattern.repetition('+', false, varargin);
    p = pattern.faire([pattern.classe('chiffre') quantite], ['digitsPattern' ecrit]);
end
