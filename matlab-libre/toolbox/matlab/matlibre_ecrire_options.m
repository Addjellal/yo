function o = matlibre_ecrire_options(fonction, fichier, arguments)
%MATLIBRE_ECRIRE_OPTIONS Les options de WRITEMATRIX, WRITECELL et WRITETABLE.
%   O = MATLIBRE_ECRIRE_OPTIONS(FONCTION,FICHIER,ARGUMENTS) lit les couples
%   nom-valeur. O porte en plus Fichier, le nom complet, et Classeur, vrai
%   s'il faut écrire un classeur .xlsx. Une option inconnue, ou qui ne vaut
%   pas pour ce genre de fichier, est une erreur : l'ignorer écrirait autre
%   chose que ce qui est demandé.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = matlibre_ecrire_options('writematrix', 'a.csv', {'Delimiter', 'semi'});
%      o.Delimiter      % ';'
%
%   Voir aussi WRITEMATRIX, WRITECELL, WRITETABLE, XLSWRITE.
    o = struct('FileType', '', 'DateLocale', '', 'WriteMode', '', ...
               'Delimiter', ',', 'QuoteStrings', 'minimal', 'Encoding', 'UTF-8', ...
               'Sheet', '', 'Range', '', 'UseExcel', false, ...
               'AutoFitWidth', true, 'PreserveFormat', true);
    if strcmp(fonction, 'writetable')
        o.WriteVariableNames = true;
        o.WriteRowNames = false;
    end
    noms = fieldnames(o);
    if mod(numel(arguments), 2) ~= 0
        error(['MATLAB:' fonction ':InvalidArguments'], ...
              'Options must be name-value pairs.');
    end
    donnees = {};
    for k = 1:2:numel(arguments)
        nom = char(arguments{k});
        rang = find(strcmpi(noms, nom), 1);
        if isempty(rang)
            error(['MATLAB:' fonction ':UnknownOption'], ...
                  'Unknown option ''%s''.', nom);
        end
        o.(noms{rang}) = arguments{k + 1};
        donnees{end + 1} = noms{rang}; %#ok<AGROW>
    end
    fichier = char(fichier);
    [~, ~, ext] = fileparts(fichier);
    o.Classeur = matlibre_est_classeur(fichier, o.FileType);
    if isempty(ext)
        if o.Classeur
            fichier = [fichier '.xlsx'];
        else
            fichier = [fichier '.txt'];
        end
    elseif ~o.Classeur && isempty(char(o.FileType)) && ...
            ~any(strcmpi(ext, {'.txt', '.dat', '.csv'}))
        error(['MATLAB:' fonction ':UnrecognizedFileExtension'], ...
              ['Unrecognized file extension ''%s''. Use the ''FileType'' option ' ...
               'to specify the file type.'], ext);
    end
    o.Fichier = fichier;
    if o.Classeur
        etrangeres = {'Delimiter', 'QuoteStrings', 'Encoding'};
        genre = 'text';
        modes = {'inplace', 'overwritesheet', 'append', 'replacefile'};
    else
        etrangeres = {'Sheet', 'Range', 'UseExcel', 'AutoFitWidth', 'PreserveFormat'};
        genre = 'spreadsheet';
        modes = {'overwrite', 'append'};
    end
    for k = 1:numel(donnees)
        if any(strcmp(donnees{k}, etrangeres))
            error(['MATLAB:' fonction ':ParameterNotSupported'], ...
                  'The ''%s'' option applies only to %s files.', donnees{k}, genre);
        end
    end
    if isempty(char(o.WriteMode))
        o.WriteMode = modes{1};
    end
    rang = find(strcmpi(modes, char(o.WriteMode)), 1);
    if isempty(rang)
        error(['MATLAB:' fonction ':InvalidWriteMode'], ...
              'WriteMode must be one of: %s.', strjoin(modes, ', '));
    end
    o.WriteMode = modes{rang};
    if o.Classeur && strcmp(o.WriteMode, 'append') && ~isempty(o.Range)
        error(['MATLAB:' fonction ':AppendWithRange'], ...
              'The ''Range'' option is not supported when WriteMode is ''append''.');
    end
    o.Delimiter = char(o.Delimiter);
    switch lower(o.Delimiter)
        case 'comma', o.Delimiter = ',';
        case 'semi',  o.Delimiter = ';';
        case {'tab', '\t'}, o.Delimiter = sprintf('\t');
        case 'space', o.Delimiter = ' ';
        case 'bar',   o.Delimiter = '|';
    end
    o.QuoteStrings = lower(char(string(o.QuoteStrings)));
    % Avant R2021, l'option était un booléen.
    if any(strcmp(o.QuoteStrings, {'true', '1'})), o.QuoteStrings = 'all'; end
    if any(strcmp(o.QuoteStrings, {'false', '0'})), o.QuoteStrings = 'none'; end
    if ~any(strcmp(o.QuoteStrings, {'minimal', 'all', 'none'}))
        error(['MATLAB:' fonction ':InvalidQuoteStrings'], ...
              'QuoteStrings must be ''minimal'', ''all'', or ''none''.');
    end
end
