classdef ImportOptions
%IMPORTOPTIONS Ce que les options d'import ont en commun.
%   Les deux genres d'options — matlab.io.spreadsheet.SpreadsheetImportOptions
%   pour un classeur, matlab.io.text.DelimitedTextImportOptions pour un
%   texte — héritent d'elle les variables, leurs types et les règles de
%   remplacement.
%
%   Exemple :
%      o = spreadsheetImportOptions('NumVariables', 2);
%      isa(o, 'matlab.io.ImportOptions')      % true
%
%   Voir aussi DETECTIMPORTOPTIONS, SPREADSHEETIMPORTOPTIONS, READTABLE.
    properties
        MissingRule = 'fill'
        ImportErrorRule = 'fill'
        VariableNamingRule = 'modify'
    end
    properties (Dependent)
        VariableNames
        VariableTypes
        SelectedVariableNames
        VariableOptions
    end
    properties (Hidden)
        Variables = {}
        Choisies = []
        NomsLus = {}
    end
    methods
        function o = set.MissingRule(o, v)
            o.MissingRule = matlab.io.ImportOptions.regle('MissingRule', v, ...
                                                {'fill', 'error', 'omitrow', 'omitvar'});
        end
        function o = set.ImportErrorRule(o, v)
            o.ImportErrorRule = matlab.io.ImportOptions.regle('ImportErrorRule', v, ...
                                                {'fill', 'error', 'omitrow', 'omitvar'});
        end
        function o = set.VariableNamingRule(o, v)
            o.VariableNamingRule = matlab.io.ImportOptions.regle('VariableNamingRule', v, ...
                                                {'modify', 'preserve'});
        end
        function n = get.VariableNames(o)
            n = cellfun(@(v) v.Name, o.Variables, 'UniformOutput', false);
        end
        function o = set.VariableNames(o, noms)
            noms = reshape(cellstr(noms), 1, []);
            if numel(unique(noms)) < numel(noms)
                error('MATLAB:textio:io:DuplicateVariableNames', ...
                      'The VariableNames property must contain unique names.');
            end
            for k = numel(noms) + 1:numel(o.Variables)
                noms{k} = sprintf('Var%d', k);
            end
            for k = 1:numel(noms)
                if k > numel(o.Variables)
                    o.Variables{k} = matlab.io.VariableImportOptions(noms{k}, 'char');
                    o.Choisies(end + 1) = k;
                else
                    v = o.Variables{k};
                    v.Name = noms{k};
                    o.Variables{k} = v;
                end
            end
            o.NomsLus = {};
        end
        function t = get.VariableTypes(o)
            t = cellfun(@(v) v.Type, o.Variables, 'UniformOutput', false);
        end
        function o = set.VariableTypes(o, types)
            types = reshape(cellstr(types), 1, []);
            if numel(types) ~= numel(o.Variables)
                error('MATLAB:textio:io:NumVariables', ...
                      'Expected %d variable types.', numel(o.Variables));
            end
            for k = 1:numel(types)
                o = o.poserType(k, types{k});
            end
        end
        function n = get.SelectedVariableNames(o)
            n = o.VariableNames(o.Choisies);
        end
        function o = set.SelectedVariableNames(o, noms)
            o.Choisies = o.rangs(noms);
        end
        function v = get.VariableOptions(o)
            v = [o.Variables{:}];
        end
        function o = set.VariableOptions(o, v)
            o.Variables = num2cell(reshape(v, 1, []));
        end
    end
    methods (Hidden)
        function o = poserType(o, k, type)
            type = char(type);
            connus = {'double', 'single', 'int8', 'int16', 'int32', 'int64', 'uint8', ...
                      'uint16', 'uint32', 'uint64', 'char', 'string', 'logical', ...
                      'datetime', 'duration', 'categorical'};
            if ~any(strcmp(type, connus))
                error('MATLAB:textio:io:UnknownType', ...
                      '''%s'' is not a supported variable type.', type);
            end
            v = o.Variables{k};
            if ~strcmp(v.Type, type)
                v.Type = type;
                v.FillValue = [];
                o.Variables{k} = v;
            end
        end
        function r = rangs(o, lesquelles)
            % Les rangs de variables données par leurs noms ou leurs rangs.
            n = numel(o.Variables);
            if isnumeric(lesquelles) || islogical(lesquelles)
                r = reshape(lesquelles, 1, []);
                if islogical(r), r = find(r); end
                if any(r < 1 | r > n | r ~= fix(r))
                    error('MATLAB:textio:io:BadVariableIndex', ...
                          'Variable indices must be integers from 1 to %d.', n);
                end
                return
            end
            noms = cellstr(lesquelles);
            r = zeros(1, numel(noms));
            for k = 1:numel(noms)
                trouve = find(strcmp(o.VariableNames, noms{k}), 1);
                if isempty(trouve)
                    error('MATLAB:textio:io:UnknownVarName', ...
                          'Unknown variable name: ''%s''.', noms{k});
                end
                r(k) = trouve;
            end
        end
        function montrerVariables(o)
            fprintf('   Variable Import Properties: Set types by name using setvartype\n');
            fprintf('               VariableNames: %s\n', abrege(o.VariableNames));
            fprintf('               VariableTypes: %s\n', abrege(o.VariableTypes));
            fprintf('       SelectedVariableNames: %s\n', abrege(o.SelectedVariableNames));
            fprintf('          VariableNamingRule: ''%s''\n\n', o.VariableNamingRule);
        end
    end
    methods (Static, Hidden)
        function v = regle(nom, v, permises)
            v = lower(char(v));
            if ~any(strcmp(v, permises))
                error('MATLAB:textio:io:InvalidRule', '%s must be one of: %s.', nom, ...
                      strjoin(permises, ', '));
            end
        end
    end
end

function t = abrege(noms)
    cites = cellfun(@(n) ['''' n ''''], noms, 'UniformOutput', false);
    if numel(cites) > 4
        t = sprintf('{%s ... and %d more}', strjoin(cites(1:3), ', '), numel(cites) - 3);
    else
        t = ['{' strjoin(cites, ', ') '}'];
    end
end
