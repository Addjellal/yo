classdef SpreadsheetImportOptions < matlab.io.ImportOptions
%SPREADSHEETIMPORTOPTIONS Options d'import d'une feuille d'un classeur.
%   OPTS = DETECTIMPORTOPTIONS(FICHIER) les remplit d'après un classeur ;
%   READTABLE, READMATRIX, READCELL et READVARS les suivent.
%
%   Propriétés propres aux classeurs :
%     Sheet                      la feuille, par son nom ou son numéro ;
%                                vide, la première
%     DataRange                  où sont les données : 'A2', 'A2:D9', '2:9',
%                                'A:D', 2, ou des lignes [2 5; 8 Inf]
%     VariableNamesRange         où sont les noms des variables
%     RowNamesRange              où sont les noms des lignes
%     VariableUnitsRange         où sont les unités
%     VariableDescriptionsRange  où sont les descriptions
%     MergedCellColumnRule, MergedCellRowRule   les cases fusionnées
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      writecell({'x', 'y'; 1, 2; 3, 4}, f);
%      opts = detectImportOptions(f);
%      opts.SelectedVariableNames = {'y'};
%      readmatrix(f, opts)'      % [2 4]
%      delete(f);
%
%   Voir aussi DETECTIMPORTOPTIONS, SPREADSHEETIMPORTOPTIONS, SETVARTYPE.
    properties
        Sheet = ''
        DataRange = 'A1'
        VariableNamesRange = ''
        RowNamesRange = ''
        VariableUnitsRange = ''
        VariableDescriptionsRange = ''
        MergedCellColumnRule = 'placeleft'
        MergedCellRowRule = 'placetop'
    end
    methods
        function o = set.MergedCellColumnRule(o, v)
            o.MergedCellColumnRule = matlab.io.ImportOptions.regle('MergedCellColumnRule', v, ...
                        {'placeleft', 'placeright', 'duplicate', 'omitrow', 'error'});
        end
        function o = set.MergedCellRowRule(o, v)
            o.MergedCellRowRule = matlab.io.ImportOptions.regle('MergedCellRowRule', v, ...
                        {'placetop', 'placebottom', 'duplicate', 'omitvar', 'error'});
        end
        function disp(o)
            fprintf('  SpreadsheetImportOptions with properties:\n\n');
            fprintf('   Sheet Properties:\n                       Sheet: %s\n\n', ...
                    dire(o.Sheet));
            fprintf('   Replacement Properties:\n');
            fprintf('                 MissingRule: ''%s''\n', o.MissingRule);
            fprintf('             ImportErrorRule: ''%s''\n', o.ImportErrorRule);
            fprintf('        MergedCellColumnRule: ''%s''\n', o.MergedCellColumnRule);
            fprintf('           MergedCellRowRule: ''%s''\n\n', o.MergedCellRowRule);
            montrerVariables(o);
            fprintf('   Range Properties:\n');
            fprintf('                   DataRange: %s\n', dire(o.DataRange));
            fprintf('          VariableNamesRange: %s\n', dire(o.VariableNamesRange));
            fprintf('               RowNamesRange: %s\n', dire(o.RowNamesRange));
            fprintf('          VariableUnitsRange: %s\n', dire(o.VariableUnitsRange));
            fprintf('   VariableDescriptionsRange: %s\n\n', dire(o.VariableDescriptionsRange));
            fprintf('   To display a preview of the table, use preview\n\n');
        end
    end
end

function t = dire(v)
    if isnumeric(v), t = mat2str(v); else, t = ['''' char(v) '''']; end
end
