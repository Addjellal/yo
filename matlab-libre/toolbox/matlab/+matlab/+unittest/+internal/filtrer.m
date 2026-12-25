function suite = filtrer(suite, options)
%FILTRER Garde les tests d'une suite qui répondent aux options.
%   SUITE = matlab.unittest.internal.filtrer(SUITE, {NOM, VALEUR, ...}) :
%   Name et ProcedureName comparent le nom du test ou de sa méthode, Tag
%   veut l'une de ses étiquettes, BaseFolder son dossier, ParameterProperty
%   et ParameterName la propriété et le nom d'un de ses paramètres,
%   Superclass une classe dont dérive la sienne ; les jokers * et ?
%   valent, comme dans MATLAB, sauf pour Superclass.
%
%   Exemple :
%      s = matlab.unittest.Test.empty(1, 0);
%      isempty(matlab.unittest.internal.filtrer(s, {'Name', 'X*'}))    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTSUITE.
    if isempty(options) || isempty(suite)
        return;
    end
    if mod(numel(options), 2) ~= 0
        error('MATLAB:InputParser:ParamMissingValue', 'Name-value arguments must come in pairs.');
    end
    garder = true(1, numel(suite));
    for o = 1:2:numel(options)
        motifs = cellstr(options{o + 1});
        for k = 1:numel(suite)
            switch lower(char(options{o}))
                case 'name'
                    valeurs = {suite(k).Name};
                case 'procedurename'
                    valeurs = {suite(k).ProcedureName};
                case 'tag'
                    valeurs = suite(k).Tags;
                case 'basefolder'
                    valeurs = {suite(k).BaseFolder};
                case 'parameterproperty'
                    valeurs = arrayfun(@(p) p.Property, suite(k).Parameterization, ...
                                       'UniformOutput', false);
                case 'parametername'
                    valeurs = arrayfun(@(p) p.Name, suite(k).Parameterization, ...
                                       'UniformOutput', false);
                case 'superclass'
                    garder(k) = garder(k) && derive(suite(k).TestClass, motifs);
                    continue;
                otherwise
                    error('MatLibre:unittest:optionNonPrise', ...
                          'MatLibre does not support the ''%s'' selector.', char(options{o}));
            end
            garder(k) = garder(k) && correspond(valeurs, motifs);
        end
    end
    suite = suite(garder);
end

function oui = derive(classe, meres)
% La classe de test CLASSE est l'une de MERES, ou en dérive.
    oui = false;
    if ~isempty(classe)
        oui = any(ismember(meres, [{classe}; reshape(superclasses(classe), [], 1)]));
    end
end

function oui = correspond(valeurs, motifs)
    oui = false;
    for m = 1:numel(motifs)
        expression = regexprep(regexptranslate('escape', motifs{m}), '\\\*', '.*');
        expression = ['^' regexprep(expression, '\\\?', '.') '$'];
        for v = 1:numel(valeurs)
            if ~isempty(regexp(valeurs{v}, expression, 'once', 'emptymatch'))
                oui = true;
                return;
            end
        end
    end
end
