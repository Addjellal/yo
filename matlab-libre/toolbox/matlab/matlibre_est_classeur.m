function oui = matlibre_est_classeur(fichier, genre)
%MATLIBRE_EST_CLASSEUR Vrai si un fichier est un classeur qu'on sait traiter.
%   OUI = MATLIBRE_EST_CLASSEUR(FICHIER,GENRE) en décide d'après
%   l'extension, comme READMATRIX et WRITEMATRIX, ou d'après GENRE, la
%   valeur de leur option 'FileType' ('text' ou 'spreadsheet'), quand elle
%   n'est pas vide. Un format de tableur que MatLibre ne lit ni n'écrit —
%   .xls, .xlsb, .ods — est une erreur : le traiter en texte rendrait
%   n'importe quoi.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_est_classeur('a.xlsx', '')               % true
%      matlibre_est_classeur('a.dat', 'spreadsheet')     % true
%      matlibre_est_classeur('a.csv', '')                % false
%
%   Voir aussi SHEETNAMES, READMATRIX, WRITEMATRIX.
    genre = char(genre);
    if ~isempty(genre) && ~any(strcmpi(genre, {'text', 'spreadsheet'}))
        error('MATLAB:textio:io:FileTypeUnknown', ...
              'FileType must be ''text'' or ''spreadsheet''.');
    end
    [~, ~, ext] = fileparts(char(fichier));
    ext = lower(ext);
    if strcmpi(genre, 'text')
        oui = false;
        return
    end
    if any(strcmp(ext, {'.xls', '.xlsb', '.ods'}))
        error('MATLAB:spreadsheet:book:unsupportedFormat', ...
              ['The %s format is not supported by MatLibre. ' ...
               'Use an Office Open XML workbook (.xlsx).'], ext);
    end
    oui = strcmpi(genre, 'spreadsheet') || ...
          any(strcmp(ext, {'.xlsx', '.xlsm', '.xltx', '.xltm'}));
end
