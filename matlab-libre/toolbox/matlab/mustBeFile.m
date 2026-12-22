function mustBeFile(nom)
%MUSTBEFILE Exige le nom d'un fichier qui existe.
%   MUSTBEFILE(NOM) lève une erreur, qui nomme les fichiers absents, si
%   l'un des textes de NOM n'est pas un fichier.
%
%   Exemple :
%      nom = [tempname '.txt']; fclose(fopen(nom, 'w'));
%      mustBeFile(nom);                   % passe
%
%   Voir aussi MUSTBEFOLDER, MUSTBENONZEROLENGTHTEXT, ISFILE.
    mustBeNonzeroLengthText(nom);
    noms = cellstr(nom);
    faux = noms(~cellfun(@isfile, noms));
    matlibre_valider(isempty(faux), 'MATLAB:validators:mustBeFile', 'These files do not exist: %s.', ...
                     strjoin(strcat('''', faux(:)', ''''), ', '));
end
