function p = lineBoundary(type)
%LINEBOUNDARY Motif : le début ou la fin d'une ligne.
%   P = LINEBOUNDARY désigne les deux, sans prendre de caractère.
%   P = LINEBOUNDARY("start") ou ("end") n'en garde qu'un. ~P désigne tous
%   les autres endroits.
%
%   Exemple :
%      extract("un." + newline + "deux.", lineBoundary + lettersPattern)      % ["un"; "deux"]
%
%   Voir aussi PATTERN, TEXTBOUNDARY, SPLITLINES.
    if nargin < 1, type = 'either'; end
    p = pattern.choisir(pattern.borne('', ''), 'lineBoundary', type, ...
                        '(?<![^\n])', '(?![^\n])');
end
