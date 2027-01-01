function opts = spreadsheetImportOptions(varargin)
%SPREADSHEETIMPORTOPTIONS Options d'import d'un classeur, sans fichier.
%   OPTS = SPREADSHEETIMPORTOPTIONS rend un objet SpreadsheetImportOptions à
%   remplir, d'une seule variable.
%   OPTS = SPREADSHEETIMPORTOPTIONS('NumVariables',N) en prévoit N, et
%   SPREADSHEETIMPORTOPTIONS(...,NOM,VALEUR,...) règle aussi ses propriétés :
%   'VariableNames', 'VariableTypes', 'Sheet', 'DataRange',
%   'VariableNamesRange'...
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      writecell({'x', 'y'; 1, 2; 3, 4}, f);
%      opts = spreadsheetImportOptions('NumVariables', 2, 'DataRange', 'A2', ...
%                          'VariableTypes', {'double', 'double'});
%      readmatrix(f, opts)       % [1 2; 3 4]
%      delete(f);
%
%   Voir aussi DETECTIMPORTOPTIONS, DELIMITEDTEXTIMPORTOPTIONS, SETVARTYPE.
    opts = matlibre_options_neuves(matlab.io.spreadsheet.SpreadsheetImportOptions, varargin);
end
