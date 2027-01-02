function p = alphanumericBoundary(type)
%ALPHANUMERICBOUNDARY Motif : le bord d'une suite de lettres et de chiffres.
%   P = ALPHANUMERICBOUNDARY désigne le début ou la fin d'une telle suite, sans
%   prendre de caractère. P = ALPHANUMERICBOUNDARY("start") ou ("end") n'en
%   garde qu'un des deux. ~P désigne tous les autres endroits.
%
%   Exemple :
%      replace("un 2", alphanumericBoundary("end"), "|")      % "un| 2|"
%
%   Voir aussi PATTERN, ALPHANUMERICSPATTERN, WHITESPACEBOUNDARY.
    if nargin < 1, type = 'either'; end
    p = pattern.entre('alphanumerique', 'alphanumericBoundary', type);
end
