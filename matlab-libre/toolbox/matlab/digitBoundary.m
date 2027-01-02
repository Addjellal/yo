function p = digitBoundary(type)
%DIGITBOUNDARY Motif : le bord d'une suite de chiffres.
%   P = DIGITBOUNDARY désigne le début ou la fin d'une telle suite, sans
%   prendre de caractère. P = DIGITBOUNDARY("start") ou ("end") n'en
%   garde qu'un des deux. ~P désigne tous les autres endroits.
%
%   Exemple :
%      replace("a12b", digitBoundary, "|")      % "a|12|b"
%
%   Voir aussi PATTERN, DIGITSPATTERN, LETTERBOUNDARY.
    if nargin < 1, type = 'either'; end
    p = pattern.entre('chiffre', 'digitBoundary', type);
end
