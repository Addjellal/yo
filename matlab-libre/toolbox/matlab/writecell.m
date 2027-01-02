function writecell(C, nomFichier, varargin)
%WRITECELL Écrit un tableau de cellules dans un fichier texte ou un classeur.
%   WRITECELL(C) écrit C dans un fichier texte séparé par des virgules, qui
%   porte le nom de la variable suivi de .txt, ou cell.txt.
%
%   WRITECELL(C,FICHIER) choisit le format d'après l'extension : .txt, .dat
%   ou .csv pour du texte délimité ; .xlsx ou .xlsm pour un classeur Office
%   Open XML. Chaque case tient un nombre, un logique, un texte, une date,
%   une durée ou une catégorie ; une case vide reste vide.
%
%   WRITECELL(C,FICHIER,NOM,VALEUR,...) accepte les options de
%   WRITEMATRIX : 'FileType', 'WriteMode', 'Delimiter', 'QuoteStrings',
%   'Sheet', 'Range', 'AutoFitWidth', 'PreserveFormat'.
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      writecell({'nom', 'valeur'; 'a', 1}, f);
%      C = readcell(f);
%      C{2, 2}            % 1
%      delete(f);
%
%   Voir aussi READCELL, WRITEMATRIX, WRITETABLE, SHEETNAMES.
    if nargin < 2
        nomFichier = inputname(1);
        if isempty(nomFichier), nomFichier = 'cell'; end
        nomFichier = [nomFichier '.txt'];
    end
    if ~iscell(C)
        C = num2cell(C);
    end
    if ndims(C) > 2
        C = reshape(C, size(C, 1), []);
    end
    o = matlibre_ecrire_options('writecell', nomFichier, varargin);
    if o.Classeur
        matlibre_ecrire_classeur(C, o);
        return
    end
    [textes, sontTextes] = matlibre_en_textes(C);
    matlibre_ecrire_texte('writecell', textes, sontTextes, o);
end
