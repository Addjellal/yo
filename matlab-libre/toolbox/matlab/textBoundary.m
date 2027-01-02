function p = textBoundary(type)
%TEXTBOUNDARY Motif : le début ou la fin du texte.
%   P = TEXTBOUNDARY désigne les deux, sans prendre de caractère.
%   P = TEXTBOUNDARY("start") ou ("end") n'en garde qu'un. ~P désigne tous
%   les autres endroits.
%
%   Exemple :
%      extract("un deux", lettersPattern + textBoundary("end"))      % "deux"
%
%   Voir aussi PATTERN, LINEBOUNDARY, STARTSWITH, ENDSWITH.
    if nargin < 1, type = 'either'; end
    p = pattern.choisir(pattern.borne('', ''), 'textBoundary', type, ...
                        '(?<![\s\S])', '(?![\s\S])');
end
