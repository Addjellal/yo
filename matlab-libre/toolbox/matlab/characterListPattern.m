function p = characterListPattern(premier, dernier)
%CHARACTERLISTPATTERN Motif : un caractère parmi ceux d'une liste.
%   P = CHARACTERLISTPATTERN(CARACTERES) prend un caractère de ce texte.
%   P = CHARACTERLISTPATTERN(PREMIER,DERNIER) prend un caractère de
%   l'intervalle, bornes comprises.
%
%   Exemple :
%      extract("bonjour", characterListPattern("aeiou"))      % ["o"; "o"; "u"]
%
%   Voir aussi PATTERN, LETTERSPATTERN, WILDCARDPATTERN.
    premier = char(premier);
    if nargin > 1
        dernier = char(dernier);
        if ~isscalar(premier) || ~isscalar(dernier) || double(premier) > double(dernier)
            error('MATLAB:pattern:InvalidCharacterRange', ...
                  'The range must go from one character to a later one.');
        end
        p = pattern.faire(['[' proteger(premier) '-' proteger(dernier) ']'], ...
                          ['characterListPattern("' premier '","' dernier '")']);
        return
    end
    if isempty(premier)
        error('MATLAB:pattern:EmptyCharacterList', 'The list of characters must not be empty.');
    end
    p = pattern.faire(['[' proteger(premier) ']'], ...
                      ['characterListPattern("' strrep(premier, '"', '""') '")']);
end

function t = proteger(t)
    t = regexprep(t, '[\\\[\]^\-]', '\\$0');
end
