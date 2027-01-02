function p = whitespacePattern(varargin)
%WHITESPACEPATTERN Motif : une suite de blancs.
%   P = WHITESPACEPATTERN en prend une ou plus, autant que possible.
%   P = WHITESPACEPATTERN(N) en prend exactement N.
%   P = WHITESPACEPATTERN(MINI,MAXI) en prend entre MINI et MAXI, le plus
%   possible ; MAXI peut être Inf.
%   Espaces, tabulations, fins de ligne et espaces insécables en sont.
%
%   Exemple :
%      replace("trop   large", whitespacePattern, " ")      % "trop large"
%
%   Voir aussi PATTERN, WILDCARDPATTERN, WHITESPACEBOUNDARY, STRTRIM.
    narginchk(0, 2);
    [quantite, ecrit] = pattern.repetition('+', false, varargin);
    p = pattern.faire([pattern.classe('blanc') quantite], ['whitespacePattern' ecrit]);
end
