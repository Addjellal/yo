function t = readtable(nomFichier, varargin)
%READTABLE Lit un fichier texte ou un classeur et rend une table.
%   T = READTABLE(FICHIER) choisit le format d'après l'extension : .txt,
%   .dat ou .csv pour du texte délimité ; .xlsx, .xlsm, .xltx ou .xltm pour
%   un classeur Office Open XML. Le séparateur, les lignes de titre, les
%   noms des variables et leurs types sont devinés.
%
%   T = READTABLE(FICHIER,OPTS) suit les options que DETECTIMPORTOPTIONS a
%   faites. T = READTABLE(FICHIER,NOM,VALEUR,...) précise :
%     'ReadVariableNames'   vrai si la première ligne porte les noms
%     'ReadRowNames'        vrai si la première colonne nomme les lignes
%     'VariableNamingRule'  'modify' fait des noms valides (d'office),
%                           'preserve' les garde tels quels
%     'NumHeaderLines'      combien de lignes sauter en tête
%     'ExpectedNumVariables' combien de variables lire
%     'Range'               'B2', 'B2:D9', '2:9', 'B:D' ou un nom défini
%                           dans le classeur
%     'TextType'            'char' (d'office) ou 'string'
%     'DatetimeType'        'datetime' (d'office), 'text', ou pour un
%                           classeur 'exceldatenum'
%     'TreatAsMissing'      les textes à tenir pour manquants
%     'MissingRule', 'ImportErrorRule'   'fill', 'error', 'omitrow',
%                           'omitvar' : que faire d'une case vide, illisible
%     'FileType'            'text' ou 'spreadsheet'
%   Pour un texte : 'Delimiter', 'Encoding', 'CommentStyle',
%   'VariableNamesLine'. Pour un classeur : 'Sheet', 'VariableNamesRange',
%   'DataRange', 'RowNamesRange', 'VariableUnitsRange',
%   'VariableDescriptionsRange', 'MergedCellColumnRule' et
%   'MergedCellRowRule'.
%
%   Une case d'un classeur qui porte une formule vaut sa dernière valeur
%   calculée ; une erreur, comme #N/A, se lit comme une valeur illisible.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writelines(["a,b"; "1,2"; "3,4"], f);
%      t = readtable(f);
%      height(t)                   % 2
%      delete(f);
%
%   Voir aussi WRITETABLE, READMATRIX, READCELL, DETECTIMPORTOPTIONS, TABLE,
%   ARRAY2TABLE.
    if ~isempty(varargin) && isa(varargin{1}, 'matlab.io.ImportOptions')
        o = varargin{1};
        reste = varargin(2:end);
        noms = 0;
        for k = numel(reste) - 1:-2:1
            if strcmpi(char(reste{k}), 'ReadVariableNames')
                noms = logical(reste{k + 1});
                reste(k:k + 1) = [];
            end
        end
        g = matlibre_grille_options(nomFichier, o, reste);
        if isequal(noms, true) && isa(o, 'matlab.io.spreadsheet.SpreadsheetImportOptions') ...
                && ~isempty(o.VariableNamesRange)
            ligne = matlibre_grille_part(g, o.VariableNamesRange, numel(o.Variables));
            lus = matlibre_case_texte(ligne, 1, 1:size(ligne.Genre, 2));
            o.VariableNames = matlab.lang.makeUniqueStrings(matlab.lang.makeValidName(lus));
        end
        t = matlibre_importer(g, o);
        return
    end
    [o, g, s] = matlibre_detecter('readtable', nomFichier, varargin);
    t = matlibre_importer(g, o);
    if ~isempty(s.NomDimension)
        t.Properties.DimensionNames = {s.NomDimension, 'Variables'};
    end
end
