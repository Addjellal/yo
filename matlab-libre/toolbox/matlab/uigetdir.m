function chemin = uigetdir(depart, titre)
%UIGETDIR Boîte de choix d'un dossier.
%   CHEMIN = UIGETDIR ouvre la boîte modale du système dans le dossier
%   courant et rend le dossier choisi ; Cancel ou la croix rendent 0.
%   UIGETDIR(DEPART) part de DEPART (le dossier courant s'il est vide ou
%   n'existe pas) ; UIGETDIR(DEPART,TITRE) donne le titre ('Select Folder
%   to Open' par défaut).
%
%   Dans une console dont l'entrée est un terminal, le chemin se demande
%   au clavier ; sans bureau ni terminal, UIGETDIR lève
%   MatLibre:dialog:NoDisplay.
%
%   Exemple :
%      try
%          d = uigetdir(pwd, 'Dossier des mesures');
%      catch e
%          e.identifier                % sans bureau ni terminal
%      end
%
%   Voir aussi UIGETFILE, UIPUTFILE, PWD.
    if nargin < 1 || isempty(depart) || ~isfolder(depart)
        depart = pwd;
    end
    if nargin < 2 || isempty(titre)
        titre = 'Select Folder to Open';
    end
    chemin = 0;
    if matlibre_avec_bureau()
        r = matlibre_dialogue(struct('Genre', 'dossier', 'Titre', char(titre), ...
                                     'Dossier', char(depart)));
        if ~r.Annule && ~isempty(r.Textes)
            chemin = r.Textes{1};
        end
        return;
    end
    matlibre_exiger_terminal('UIGETDIR');
    saisie = strtrim(input(sprintf('%s [%s]: ', char(titre), char(depart)), 's'));
    if isempty(saisie)
        saisie = char(depart);
    end
    chemin = saisie;
end
