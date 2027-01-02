function [genre, feuilles, format] = xlsfinfo(nomFichier)
%XLSFINFO Dit si un fichier est un classeur qu'on sait lire.
%   GENRE = XLSFINFO(FICHIER) rend 'Microsoft Excel Spreadsheet' si XLSREAD
%   sait lire le fichier, '' sinon.
%   [GENRE,FEUILLES] = XLSFINFO(FICHIER) rend aussi les noms des feuilles,
%   ou le message d'erreur d'un fichier illisible.
%   [GENRE,FEUILLES,FORMAT] = XLSFINFO(FICHIER) rend '' pour FORMAT, comme
%   MATLAB hors de Windows.
%
%   SHEETNAMES est recommandée à sa place.
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      xlswrite(f, magic(3));
%      xlsfinfo(f)            % 'Microsoft Excel Spreadsheet'
%      delete(f);
%
%   Voir aussi SHEETNAMES, XLSREAD, XLSWRITE.
    nomFichier = char(nomFichier);
    if ~isfile(nomFichier)
        error('MATLAB:xlsfinfo:FileNotFound', 'File ''%s'' not found.', nomFichier);
    end
    format = '';
    try
        matlibre_est_classeur(nomFichier, 'spreadsheet');
        feuilles = matlibre_classeur_noms(nomFichier);
        genre = 'Microsoft Excel Spreadsheet';
    catch e
        feuilles = e.message;
        genre = '';
    end
end
