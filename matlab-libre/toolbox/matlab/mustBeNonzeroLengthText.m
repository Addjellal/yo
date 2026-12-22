function mustBeNonzeroLengthText(a)
%MUSTBENONZEROLENGTHTEXT Exige du texte non vide.
%   MUSTBENONZEROLENGTHTEXT(A) refuse la chaîne vide, qui passe pourtant
%   MUSTBETEXT : une chaîne vide est du texte, elle n'est simplement pas
%   utilisable comme nom, comme motif ou comme clé.
%
%   Exemple :
%      mustBeNonzeroLengthText('abc');    % passe
%      mustBeNonzeroLengthText({'a'});    % passe
%
%   Voir aussi MUSTBETEXT, MUSTBETEXTSCALAR, ISEMPTY.
    juste = ischar(a) || isstring(a) || iscellstr(a);
    if juste
        liste = cellstr(a);
        juste = ~isempty(liste) && all(~cellfun(@isempty, liste(:)));
    end
    matlibre_valider(juste, 'MATLAB:validators:mustBeNonzeroLengthText', ...
                     'Value must be text with one or more characters.');
end
