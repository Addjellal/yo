function ecrireTexte(fichier, texte)
%ECRIRETEXTE Écrit un fichier de texte, en remplaçant celui qui existe (interne).
%   matlab.unittest.internal.ecrireTexte(FICHIER, TEXTE), en UTF-8.
%
%   Exemple :
%      nom = [tempname '.txt'];
%      matlab.unittest.internal.ecrireTexte(nom, 'fini');
%      fileread(nom)    % 'fini'
%      delete(nom)
%
%   Voir aussi FPRINTF, FILEREAD.
    [f, message] = fopen(fichier, 'w');
    if f < 0
        error('MatLibre:unittest:ecriture', 'Unable to write the file ''%s'': %s', fichier, ...
              message);
    end
    fermer = onCleanup(@() fclose(f)); %#ok<NASGU>
    fprintf(f, '%s', texte);
end
