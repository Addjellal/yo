classdef DelimitedTextImportOptions < matlab.io.ImportOptions
%DELIMITEDTEXTIMPORTOPTIONS Options d'import d'un fichier texte délimité.
%   OPTS = DETECTIMPORTOPTIONS(FICHIER) les remplit d'après un fichier .csv,
%   .txt ou .dat ; READTABLE, READMATRIX, READCELL et READVARS les suivent.
%
%   Propriétés propres aux textes :
%     Delimiter                 le séparateur, ou une cellule de séparateurs
%     CommentStyle              ce qui commence une ligne de commentaire
%     Encoding                  l'encodage du fichier
%     DataLines                 les lignes de données : 2, [2 Inf] ou
%                               [2 5; 8 Inf]
%     VariableNamesLine         la ligne des noms de variables, 0 sans elle
%     RowNamesColumn            la colonne des noms de lignes, 0 sans elle
%     VariableUnitsLine         la ligne des unités, 0 sans elle
%     VariableDescriptionsLine  la ligne des descriptions, 0 sans elle
%
%   Exemple :
%      f = [tempname '.csv'];
%      writecell({'x', 'y'; 1, 2; 3, 4}, f);
%      opts = detectImportOptions(f);
%      opts.DataLines            % [2 Inf]
%      delete(f);
%
%   Voir aussi DETECTIMPORTOPTIONS, DELIMITEDTEXTIMPORTOPTIONS, SETVARTYPE.
    properties
        Delimiter = {','}
        CommentStyle = {}
        Encoding = 'UTF-8'
        DataLines = [1 Inf]
        VariableNamesLine = 0
        RowNamesColumn = 0
        VariableUnitsLine = 0
        VariableDescriptionsLine = 0
    end
    methods
        function o = set.Delimiter(o, v)
            o.Delimiter = reshape(cellstr(v), 1, []);
        end
        function o = set.DataLines(o, v)
            if isscalar(v), v = [v Inf]; end
            if size(v, 2) ~= 2 || any(v(:) < 1) || any(diff(reshape(v', [], 1)) < 0)
                error('MATLAB:textio:io:DataLines', ...
                      'DataLines must be a positive N-by-2 array of increasing line ranges.');
            end
            o.DataLines = v;
        end
        function disp(o)
            fprintf('  DelimitedTextImportOptions with properties:\n\n');
            fprintf('   Format Properties:\n');
            cites = cellfun(@(d) ['''' strrep(d, sprintf('\t'), '\t') ''''], ...
                            o.Delimiter, 'UniformOutput', false);
            fprintf('                   Delimiter: {%s}\n', strjoin(cites, ', '));
            fprintf('                    Encoding: ''%s''\n\n', char(o.Encoding));
            fprintf('   Replacement Properties:\n');
            fprintf('                 MissingRule: ''%s''\n', o.MissingRule);
            fprintf('             ImportErrorRule: ''%s''\n\n', o.ImportErrorRule);
            montrerVariables(o);
            fprintf('   Location Properties:\n');
            fprintf('                   DataLines: %s\n', mat2str(o.DataLines));
            fprintf('           VariableNamesLine: %d\n', o.VariableNamesLine);
            fprintf('              RowNamesColumn: %d\n', o.RowNamesColumn);
            fprintf('           VariableUnitsLine: %d\n', o.VariableUnitsLine);
            fprintf('    VariableDescriptionsLine: %d\n\n', o.VariableDescriptionsLine);
            fprintf('   To display a preview of the table, use preview\n\n');
        end
    end
end
