function [fichier, dossier, indice] = matlibre_choisir_fichier(genre, fonction, filtre, ...
                                                                titre, defaut, multiple)
%MATLIBRE_CHOISIR_FICHIER Le corps de UIGETFILE et UIPUTFILE (interne).
%   N'existe pas dans MATLAB. GENRE vaut 'ouvrir' ou 'enregistrer'. Rend
%   le nom (une cellule si plusieurs sont choisis), le dossier, terminé
%   par le séparateur, et le rang du filtre ; 0, 0, 0 sur Cancel.
%
%   Exemple :
%      try
%          f = matlibre_choisir_fichier('ouvrir', 'UIGETFILE', '*.m', '', '', false);
%      catch e
%          e.identifier                % sans bureau ni terminal
%      end
%
%   Voir aussi UIGETFILE, UIPUTFILE.
    [filtres, depart, nom] = matlibre_filtres_fichiers(filtre, defaut);
    fichier = 0;
    dossier = 0;
    indice = 0;
    if matlibre_avec_bureau()
        demande = struct('Genre', genre, 'Titre', titre, 'Filtres', {filtres}, ...
                         'Dossier', depart, 'Nom', nom, 'Multiple', multiple);
        r = matlibre_dialogue(demande);
        if r.Annule || isempty(r.Textes)
            return;
        end
        chemins = r.Textes;
        indice = r.Indices;
    else
        matlibre_exiger_terminal(fonction);
        if ~isempty(titre)
            fprintf('\n--- %s ---\n', titre);
        end
        saisie = strtrim(input(sprintf('File name [%s]: ', fullfile(depart, nom)), 's'));
        if isempty(saisie)
            saisie = nom;
        end
        if isempty(saisie)
            return;
        end
        [d, ~] = fileparts(saisie);
        if isempty(d)
            saisie = fullfile(depart, saisie);
        end
        chemins = {saisie};
        indice = 1;
    end
    [d, n, e] = fileparts(chemins{1});
    dossier = [d filesep];
    if numel(chemins) == 1
        fichier = [n e];
    else
        fichier = cell(1, numel(chemins));
        for k = 1:numel(chemins)
            [~, n, e] = fileparts(chemins{k});
            fichier{k} = [n e];
        end
    end
end
