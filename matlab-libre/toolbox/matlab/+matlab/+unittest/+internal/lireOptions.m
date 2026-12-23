function options = lireOptions(donnees, admises)
%LIREOPTIONS Options nom-valeur d'une contrainte de matlab.unittest.
%   O = matlab.unittest.internal.lireOptions(DONNEES, ADMISES) rend les
%   paires de DONNEES, chaque nom écrit comme dans ADMISES ; un autre nom
%   est refusé.
%
%   Exemple :
%      o = matlab.unittest.internal.lireOptions({'within', 1}, {'Within'});
%      o{1}    % 'Within'
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.ISEQUALTO.
    if mod(numel(donnees), 2) ~= 0
        error('MATLAB:InputParser:ParamMissingValue', 'Name-value arguments must come in pairs.');
    end
    options = reshape(donnees, 1, []);
    for k = 1:2:numel(options)
        rang = find(strcmpi(admises, char(options{k})), 1);
        if isempty(rang)
            error('MatLibre:unittest:optionNonPrise', ...
                  'MatLibre does not support the ''%s'' option of this constraint.', ...
                  char(options{k}));
        end
        options{k} = admises{rang};
    end
end
