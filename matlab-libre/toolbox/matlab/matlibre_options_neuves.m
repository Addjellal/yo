function opts = matlibre_options_neuves(opts, arguments)
%MATLIBRE_OPTIONS_NEUVES Remplit des options d'import faites sans fichier.
%   OPTS = MATLIBRE_OPTIONS_NEUVES(OPTS,ARGUMENTS) prévoit 'NumVariables'
%   variables de type 'char', puis règle les propriétés nommées.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = matlibre_options_neuves(matlab.io.text.DelimitedTextImportOptions, ...
%                                  {'NumVariables', 2});
%      o.VariableNames        % {'Var1', 'Var2'}
%
%   Voir aussi SPREADSHEETIMPORTOPTIONS, DELIMITEDTEXTIMPORTOPTIONS.
    if mod(numel(arguments), 2) ~= 0
        error('MATLAB:textio:io:InvalidArguments', 'Options must be name-value pairs.');
    end
    noms = cellfun(@char, arguments(1:2:end), 'UniformOutput', false);
    valeurs = arguments(2:2:end);
    n = 1;
    ou = find(strcmpi(noms, 'NumVariables'), 1);
    if ~isempty(ou)
        n = valeurs{ou};
        noms(ou) = [];
        valeurs(ou) = [];
    end
    opts.VariableNames = arrayfun(@(k) sprintf('Var%d', k), 1:n, 'UniformOutput', false);
    permis = properties(opts);
    for k = 1:numel(noms)
        ou = find(strcmpi(permis, noms{k}), 1);
        if isempty(ou)
            error('MATLAB:textio:io:UnknownParameter', 'Unknown option ''%s''.', noms{k});
        end
        opts.(permis{ou}) = valeurs{k};
    end
end
