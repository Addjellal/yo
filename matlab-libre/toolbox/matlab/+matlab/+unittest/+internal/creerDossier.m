function creerDossier(dossier)
%CREERDOSSIER Crée le dossier d'un rapport s'il n'existe pas (interne).
%   matlab.unittest.internal.creerDossier(DOSSIER) ; une erreur dit
%   pourquoi il ne s'est pas fait.
%
%   Exemple :
%      matlab.unittest.internal.creerDossier(pwd)
%
%   Voir aussi MKDIR.
    if ~isfolder(dossier)
        [fait, message] = mkdir(dossier);
        if ~fait
            error('MatLibre:unittest:ecriture', 'Unable to create the folder ''%s'': %s', ...
                  dossier, message);
        end
    end
end
