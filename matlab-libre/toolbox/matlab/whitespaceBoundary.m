function p = whitespaceBoundary(type)
%WHITESPACEBOUNDARY Motif : le bord d'une suite de blancs.
%   P = WHITESPACEBOUNDARY désigne le début ou la fin d'une telle suite, sans
%   prendre de caractère. P = WHITESPACEBOUNDARY("start") ou ("end") n'en
%   garde qu'un des deux. ~P désigne tous les autres endroits.
%
%   Exemple :
%      replace("un deux", whitespaceBoundary, "|")      % "un| |deux"
%
%   Voir aussi PATTERN, WHITESPACEPATTERN, ALPHANUMERICBOUNDARY.
    if nargin < 1, type = 'either'; end
    p = pattern.entre('blanc', 'whitespaceBoundary', type);
end
