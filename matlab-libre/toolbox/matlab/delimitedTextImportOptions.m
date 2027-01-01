function opts = delimitedTextImportOptions(varargin)
%DELIMITEDTEXTIMPORTOPTIONS Options d'import d'un texte, sans fichier.
%   OPTS = DELIMITEDTEXTIMPORTOPTIONS rend un objet
%   DelimitedTextImportOptions à remplir, d'une seule variable.
%   OPTS = DELIMITEDTEXTIMPORTOPTIONS('NumVariables',N) en prévoit N, et
%   DELIMITEDTEXTIMPORTOPTIONS(...,NOM,VALEUR,...) règle aussi ses
%   propriétés : 'Delimiter', 'DataLines', 'VariableNames',
%   'VariableTypes'...
%
%   Exemple :
%      f = [tempname '.txt'];
%      writelines(["x;y"; "1;2"; "3;4"], f);
%      opts = delimitedTextImportOptions('NumVariables', 2, 'Delimiter', ';', ...
%                     'DataLines', 2, 'VariableTypes', {'double', 'double'});
%      readmatrix(f, opts)       % [1 2; 3 4]
%      delete(f);
%
%   Voir aussi DETECTIMPORTOPTIONS, SPREADSHEETIMPORTOPTIONS, SETVARTYPE.
    opts = matlibre_options_neuves(matlab.io.text.DelimitedTextImportOptions, varargin);
end
