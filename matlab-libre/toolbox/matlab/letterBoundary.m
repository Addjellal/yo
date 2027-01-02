function p = letterBoundary(type)
%LETTERBOUNDARY Motif : le bord d'une suite de lettres.
%   P = LETTERBOUNDARY désigne le début ou la fin d'une telle suite, sans
%   prendre de caractère. P = LETTERBOUNDARY("start") ou ("end") n'en
%   garde qu'un des deux. ~P désigne tous les autres endroits.
%
%   Exemple :
%      replace("1ab2", letterBoundary("start"), "|")      % "1|ab2"
%
%   Voir aussi PATTERN, LETTERSPATTERN, DIGITBOUNDARY.
    if nargin < 1, type = 'either'; end
    p = pattern.entre('lettre', 'letterBoundary', type);
end
