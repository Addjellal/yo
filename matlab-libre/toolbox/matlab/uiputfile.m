function [fichier, dossier, indice] = uiputfile(filtre, titre, defaut)
%UIPUTFILE Boîte de choix d'un fichier à enregistrer.
%   [FICHIER,DOSSIER] = UIPUTFILE ouvre la boîte modale du système, à
%   bouton Save, et rend le nom choisi et son dossier (terminé par le
%   séparateur). Cancel rend 0 et 0. Le fichier n'est pas créé.
%   [FICHIER,DOSSIER,INDX] rend aussi le rang du filtre choisi.
%   UIPUTFILE(FILTRE,TITRE,DEFAUT) : les filtres de UIGETFILE, le titre
%   ('Select File to Write' par défaut) et le nom proposé.
%
%   Dans une console dont l'entrée est un terminal, le chemin se demande
%   au clavier ; sans bureau ni terminal, UIPUTFILE lève
%   MatLibre:dialog:NoDisplay.
%
%   Exemple :
%      try
%          [f, d] = uiputfile('*.csv', 'Enregistrer sous', 'resultats.csv');
%      catch e
%          e.identifier                % sans bureau ni terminal
%      end
%
%   Voir aussi UIGETFILE, UIGETDIR, FULLFILE.
    if nargin < 1
        filtre = '';
    end
    if nargin < 2 || isempty(titre)
        titre = 'Select File to Write';
    end
    if nargin < 3
        defaut = '';
    end
    [fichier, dossier, indice] = matlibre_choisir_fichier('enregistrer', 'UIPUTFILE', ...
                                                          filtre, char(titre), defaut, false);
end
