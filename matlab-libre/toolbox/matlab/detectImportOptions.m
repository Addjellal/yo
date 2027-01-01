function opts = detectImportOptions(nomFichier, varargin)
%DETECTIMPORTOPTIONS Devine comment importer un fichier, et le rend à régler.
%   OPTS = DETECTIMPORTOPTIONS(FICHIER) trouve le tableau d'un fichier et
%   rend ses options d'import : un objet SpreadsheetImportOptions pour un
%   classeur (.xlsx, .xlsm, .xltx, .xltm), DelimitedTextImportOptions pour un
%   texte (.csv, .txt, .dat). On les change, puis READTABLE, READMATRIX,
%   READCELL ou READVARS les suivent.
%
%   OPTS = DETECTIMPORTOPTIONS(FICHIER,NOM,VALEUR,...) accepte les couples
%   de READTABLE : 'Sheet', 'Range', 'NumHeaderLines', 'Delimiter',
%   'ReadVariableNames', 'TextType', 'TreatAsMissing'...
%
%   Les variables se choisissent par OPTS.SelectedVariableNames, leurs types
%   se changent par SETVARTYPE, et le reste par SETVAROPTS.
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      writecell({'nom', 'age'; 'Ada', 36; 'Alan', 41}, f);
%      opts = detectImportOptions(f);
%      opts.VariableTypes                 % {'char', 'double'}
%      opts.SelectedVariableNames = 'age';
%      t = readtable(f, opts);
%      t.age'                             % [36 41]
%      delete(f);
%
%   Voir aussi READTABLE, READMATRIX, SETVARTYPE, SETVAROPTS, GETVAROPTS,
%   PREVIEW, SPREADSHEETIMPORTOPTIONS, DELIMITEDTEXTIMPORTOPTIONS.
    opts = matlibre_detecter('detectImportOptions', nomFichier, varargin);
end
