function writematrix(A, nomFichier, varargin)
%WRITEMATRIX Écrit une matrice dans un fichier texte ou un classeur.
%   WRITEMATRIX(A) écrit A dans un fichier texte séparé par des virgules,
%   qui porte le nom de la variable suivi de .txt, ou matrix.txt.
%
%   WRITEMATRIX(A,FICHIER) choisit le format d'après l'extension : .txt,
%   .dat ou .csv pour du texte délimité ; .xlsx ou .xlsm pour un classeur
%   Office Open XML. A est numérique, logique, ou un tableau de chaînes, de
%   dates, de durées ou de catégories ; au-delà de deux dimensions, les
%   suivantes se replient sur les colonnes.
%
%   WRITEMATRIX(A,FICHIER,NOM,VALEUR,...) précise :
%     'FileType'        'text' ou 'spreadsheet', quelle que soit l'extension
%     'WriteMode'       texte : 'overwrite' (d'office) ou 'append' ;
%                       classeur : 'inplace' (d'office) ne touche que les
%                       cases écrites, 'overwritesheet' vide la feuille,
%                       'append' écrit à la suite, 'replacefile' ne garde
%                       aucune autre feuille
%     'Delimiter'       texte : un caractère, ou 'comma', 'semi', 'tab',
%                       'space', 'bar'
%     'QuoteStrings'    texte : 'minimal', 'all' ou 'none'
%     'Sheet'           classeur : le nom ou le numéro de la feuille ;
%                       ajoutée si elle manque
%     'Range'           classeur : 'B2', ou 'B2:D5', qui n'écrit que ce qui
%                       y tient
%     'AutoFitWidth'    classeur : élargir les colonnes (d'office), quand la
%                       feuille n'a pas déjà ses largeurs
%     'PreserveFormat'  classeur : garder le format des cases (d'office)
%
%   Dans un texte, les nombres ont quinze chiffres significatifs, un NaN
%   s'écrit « NaN », un infini « Inf ». Dans un classeur, NaN, NaT et les
%   manquants font des cases vides, et un infini devient 65535 (-65535 s'il
%   est négatif), faute d'infini dans Excel.
%
%   Exemple :
%      f = fullfile(tempdir, 'essai.csv');
%      writematrix(magic(4), f);
%      isequal(readmatrix(f), magic(4))   % true
%      g = [tempname '.xlsx'];
%      writematrix([1 2; 3 4], g, 'Sheet', 'Mesures', 'Range', 'B2');
%      readmatrix(g, 'Sheet', 'Mesures')  % [1 2; 3 4]
%      delete(g);
%
%   Voir aussi READMATRIX, WRITETABLE, WRITECELL, SHEETNAMES, DLMWRITE, SAVE.
    if nargin < 2
        nomFichier = inputname(1);
        if isempty(nomFichier), nomFichier = 'matrix'; end
        nomFichier = [nomFichier '.txt'];
    end
    if issparse(A)
        error('MATLAB:writematrix:UnsupportedType', ...
              'Sparse matrices are not supported. Use FULL to convert the input.');
    end
    if iscell(A) || isstruct(A) || istable(A)
        error('MATLAB:writematrix:UnsupportedType', ...
              'The first input must be a homogeneous array. Use WRITECELL or WRITETABLE.');
    end
    if ndims(A) > 2
        A = reshape(A, size(A, 1), []);
    end
    o = matlibre_ecrire_options('writematrix', nomFichier, varargin);
    if o.Classeur
        matlibre_ecrire_classeur(A, o);
        return
    end
    [textes, sontTextes] = matlibre_en_textes(A);
    matlibre_ecrire_texte('writematrix', textes, sontTextes, o);
end
