function noms = sheetnames(nomFichier)
%SHEETNAMES Les noms des feuilles d'un classeur.
%   NOMS = SHEETNAMES(FICHIER) rend un tableau de chaînes, en colonne, dans
%   l'ordre du classeur. Les feuilles de graphique, qui n'ont pas de cases,
%   n'y sont pas. Les formats lus sont .xlsx, .xlsm, .xltx et .xltm.
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      writematrix(1, f, 'Sheet', 'Hiver');
%      writematrix(2, f, 'Sheet', 'Été');
%      sheetnames(f)'         % ["Hiver" "Été"]
%      delete(f);
%
%   Voir aussi READTABLE, READMATRIX, READCELL, READVARS, WRITEMATRIX.
    nomFichier = char(nomFichier);
    if ~isfile(nomFichier)
        error('MATLAB:textio:textio:FileNotFound', ...
              ['Unable to find or open ''%s''. Check the path and filename ' ...
               'or file permissions.'], nomFichier);
    end
    matlibre_est_classeur(nomFichier, 'spreadsheet');
    noms = reshape(string(matlibre_classeur_noms(nomFichier)), [], 1);
end
