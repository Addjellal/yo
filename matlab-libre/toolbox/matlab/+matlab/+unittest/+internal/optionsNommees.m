function o = optionsNommees(arguments, connues)
%OPTIONSNOMMEES Les arguments « Nom=valeur » d'un constructeur (interne).
%   O = matlab.unittest.internal.optionsNommees(ARGUMENTS, CONNUES) range
%   dans une structure les paires de la cellule ARGUMENTS ; CONNUES est la
%   cellule des noms admis, chacun suivi de sa valeur par défaut. Un nom se
%   lit sans égard à la casse ; un nom inconnu lève une erreur.
%
%   Exemple :
%      o = matlab.unittest.internal.optionsNommees({'taille', 3}, {'Taille', 1});
%      o.Taille    % 3
%
%   Voir aussi INPUTPARSER.
    o = struct();
    for k = 1:2:numel(connues)
        o.(connues{k}) = connues{k + 1};
    end
    if mod(numel(arguments), 2) ~= 0
        error('MATLAB:InputParser:ParamMissingValue', 'Name-value arguments must come in pairs.');
    end
    noms = connues(1:2:end);
    for k = 1:2:numel(arguments)
        nom = '';
        if ischar(arguments{k}) || (isstring(arguments{k}) && isscalar(arguments{k}))
            nom = char(arguments{k});
        end
        rang = find(strcmpi(noms, nom), 1);
        if isempty(rang)
            error('MATLAB:InputParser:UnmatchedParameter', ...
                  '''%s'' is not a recognized parameter.', nom);
        end
        o.(noms{rang}) = arguments{k + 1};
    end
end
