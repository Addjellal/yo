function mustBeMember(a, ensemble)
%MUSTBEMEMBER Exige une valeur prise dans un ensemble.
%   MUSTBEMEMBER(A,ENSEMBLE) lève une erreur si un élément de A n'est pas
%   dans ENSEMBLE. C'est le validateur des paramètres à choix fermé — un
%   nom de méthode, un mode, une unité.
%
%   Le message nomme les valeurs admises : c'est la moitié de son utilité,
%   puisqu'il évite d'aller lire le code pour savoir quoi écrire.
%
%   Exemple :
%      mustBeMember('linear', {'linear', 'cubic'});     % passe
%      mustBeMember([1 2], [1 2 3]);                    % passe
%
%   Voir aussi ISMEMBER, VALIDATESTRING, MUSTBETEXT.
    textes = ischar(a) || isstring(a) || iscellstr(a);
    if textes && (ischar(ensemble) || isstring(ensemble) || iscellstr(ensemble))
        dedans = all(ismember(cellstr(a), cellstr(ensemble)), 'all');
    elseif textes || iscell(ensemble)
        dedans = false;
    else
        dedans = all(ismember(a(:), ensemble(:)));
    end
    if dedans, return; end
    matlibre_valider(false, 'MATLAB:validators:mustBeMember', '%s', ...
                     sprintf('Value\n%s\nmust be a member of this set:\n%s', ...
                             enumerer(a), enumerer(ensemble)));
end

% Un élément par ligne, en retrait ; un texte entre ses guillemets.
function texte = enumerer(v)
    if ischar(v)
        lignes = strcat('''', cellstr(v), '''');
    elseif iscellstr(v)
        lignes = strcat('''', v(:), '''');
    elseif isstring(v)
        lignes = cellstr(strcat('"', v(:), '"'));
    elseif isnumeric(v) || islogical(v)
        lignes = arrayfun(@(x) num2str(x), v(:), 'UniformOutput', false);
    elseif iscell(v)
        lignes = {class(v)};
    else
        lignes = cellstr(string(v(:)));
    end
    texte = strjoin(strcat({'    '}, lignes(:)'), newline);
end
