function [racine, relatifs] = dossierCommun(fichiers)
%DOSSIERCOMMUN Le dossier qui contient des fichiers, et leurs noms depuis lui (interne).
%   [RACINE, RELATIFS] = matlab.unittest.internal.dossierCommun(FICHIERS)
%   pour une cellule de chemins absolus ; RELATIFS emploie « / » partout.
%   Sans dossier commun, des disques différents sous Windows, RACINE est vide.
%
%   Exemple :
%      noms = {fullfile(pwd, 'a', 'f.m'), fullfile(pwd, 'g.m')};
%      [racine, relatifs] = matlab.unittest.internal.dossierCommun(noms);
%      relatifs{1}    % 'a/f.m'
%
%   Voir aussi FILEPARTS, FULLFILE.
    racine = '';
    relatifs = strrep(fichiers, filesep, '/');
    if isempty(fichiers)
        return;
    end
    racine = fileparts(fichiers{1});
    while true
        prefixe = racine;
        if ~isempty(prefixe) && prefixe(end) ~= filesep
            prefixe = [prefixe filesep]; %#ok<AGROW>
        end
        if all(strncmp(fichiers, prefixe, numel(prefixe)))
            break;
        end
        parent = fileparts(racine);
        if strcmp(parent, racine)
            racine = '';
            return;
        end
        racine = parent;
    end
    relatifs = cellfun(@(f) strrep(f(numel(prefixe) + 1:end), filesep, '/'), fichiers, ...
                       'UniformOutput', false);
end
