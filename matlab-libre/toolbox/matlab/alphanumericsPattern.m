function p = alphanumericsPattern(varargin)
%ALPHANUMERICSPATTERN Motif : une suite de lettres et de chiffres.
%   P = ALPHANUMERICSPATTERN en prend une ou plus, autant que possible.
%   P = ALPHANUMERICSPATTERN(N) en prend exactement N.
%   P = ALPHANUMERICSPATTERN(MINI,MAXI) en prend entre MINI et MAXI, le plus
%   possible ; MAXI peut être Inf.
%
%   Exemple :
%      extract("R2020b !", alphanumericsPattern)      % "R2020b"
%
%   Voir aussi PATTERN, DIGITSPATTERN, LETTERSPATTERN.
    narginchk(0, 2);
    [quantite, ecrit] = pattern.repetition('+', false, varargin);
    p = pattern.faire([pattern.classe('alphanumerique') quantite], ['alphanumericsPattern' ecrit]);
end
