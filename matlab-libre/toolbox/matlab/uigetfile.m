function [fichier, dossier, indice] = uigetfile(filtre, titre, defaut, varargin)
%UIGETFILE Boîte de choix d'un fichier à ouvrir.
%   [FICHIER,DOSSIER] = UIGETFILE ouvre la boîte modale du système et rend
%   le nom du fichier choisi et son dossier (terminé par le séparateur :
%   FULLFILE(DOSSIER,FICHIER) donne le chemin). Cancel rend 0 et 0.
%   [FICHIER,DOSSIER,INDX] rend aussi le rang du filtre choisi (0 sur
%   Cancel).
%   UIGETFILE(FILTRE) : '*.m', '*.m;*.mlx', une colonne de motifs, une
%   cellule {motifs, description} à deux colonnes, un nom de fichier
%   ('icone.png') ou un dossier (terminé par / ou \) ; « All Files » est
%   ajouté. Vide : les fichiers de MATLAB.
%   UIGETFILE(FILTRE,TITRE) ('Select File to Open' par défaut) ;
%   UIGETFILE(FILTRE,TITRE,DEFAUT) propose un nom ou un dossier.
%   UIGETFILE(...,'MultiSelect','on') permet plusieurs fichiers : FICHIER
%   est alors une cellule s'il y en a plusieurs.
%
%   Dans une console dont l'entrée est un terminal, le chemin se demande
%   au clavier ; sans bureau ni terminal, UIGETFILE lève
%   MatLibre:dialog:NoDisplay.
%
%   Exemple :
%      try
%          [f, d] = uigetfile('*.csv', 'Choisir les mesures');
%      catch e
%          e.identifier                % sans bureau ni terminal
%      end
%
%   Voir aussi UIPUTFILE, UIGETDIR, FULLFILE.
    if nargin < 1
        filtre = '';
    end
    if nargin < 2 || isempty(titre)
        titre = 'Select File to Open';
    end
    if nargin < 3
        defaut = '';
    end
    multiple = false;
    if ~isempty(varargin)
        if numel(varargin) ~= 2 || ~strcmpi(varargin{1}, 'MultiSelect')
            error('MATLAB:uigetfile:InvalidInput', 'Invalid parameter/value pair arguments.');
        end
        multiple = strcmpi(varargin{2}, 'on');
    end
    [fichier, dossier, indice] = matlibre_choisir_fichier('ouvrir', 'UIGETFILE', filtre, ...
                                                          char(titre), defaut, multiple);
end
