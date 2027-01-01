function p = regexpPattern(expression, varargin)
%REGEXPPATTERN Motif écrit comme une expression régulière.
%   P = REGEXPPATTERN(EXPRESSION) se compose ensuite avec d'autres motifs.
%   P = REGEXPPATTERN(EXPRESSION,Nom,Valeur) accepte 'DotExceptNewline',
%   'FreeSpacing', 'IgnoreCase' et 'LineAnchors', à true ou false ; tous
%   valent false par défaut.
%
%   Exemple :
%      extract("bat cat coat", regexpPattern('c[aeiou]+t'))      % ["cat"; "coat"]
%
%   Voir aussi PATTERN, REGEXP, REGEXPREP.
    noms = {'DotExceptNewline', 'FreeSpacing', 'IgnoreCase', 'LineAnchors'};
    drapeaux = {'-s', 'x', 'i', 'm'};
    expression = char(expression);
    avant = '';
    ecrit = '';
    for k = 1:2:numel(varargin)
        i = find(strcmpi(varargin{k}, noms));
        if isempty(i) || k == numel(varargin)
            error('MATLAB:pattern:InvalidOption', 'Invalid option ''%s''.', char(varargin{k}));
        end
        if varargin{k+1}
            avant = [avant '(?' drapeaux{i} ')']; %#ok<AGROW>
            ecrit = [ecrit ',' noms{i} '=true']; %#ok<AGROW>
        end
    end
    p = pattern.faire(['(?:' avant expression ')'], ['regexpPattern("' expression '"' ecrit ')']);
end
