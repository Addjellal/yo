function p = lettersPattern(varargin)
%LETTERSPATTERN Motif : une suite de lettres.
%   P = LETTERSPATTERN en prend une ou plus, autant que possible.
%   P = LETTERSPATTERN(N) en prend exactement N.
%   P = LETTERSPATTERN(MINI,MAXI) en prend entre MINI et MAXI, le plus
%   possible ; MAXI peut être Inf.
%   Les lettres accentuées en sont.
%
%   Exemple :
%      extract("été 2020", lettersPattern)      % "été"
%
%   Voir aussi PATTERN, DIGITSPATTERN, ALPHANUMERICSPATTERN, EXTRACT.
    narginchk(0, 2);
    [quantite, ecrit] = pattern.repetition('+', false, varargin);
    p = pattern.faire([pattern.classe('lettre') quantite], ['lettersPattern' ecrit]);
end
