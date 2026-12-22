function mustBeFolder(nom)
%MUSTBEFOLDER Exige le nom d'un dossier qui existe.
%   MUSTBEFOLDER(NOM) lève une erreur, qui nomme les dossiers absents, si
%   l'un des textes de NOM n'est pas un dossier.
%
%   Exemple :
%      mustBeFolder(tempdir);             % passe
%
%   Voir aussi MUSTBEFILE, MUSTBENONZEROLENGTHTEXT, ISFOLDER.
    mustBeNonzeroLengthText(nom);
    noms = cellstr(nom);
    faux = noms(~cellfun(@isfolder, noms));
    matlibre_valider(isempty(faux), 'MATLAB:validators:mustBeFolder', 'These folders do not exist: %s.', ...
                     strjoin(strcat('''', faux(:)', ''''), ', '));
end
