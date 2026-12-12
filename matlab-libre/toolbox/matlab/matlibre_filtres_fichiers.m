function [filtres, dossier, nom] = matlibre_filtres_fichiers(filtre, defaut)
%MATLIBRE_FILTRES_FICHIERS Lit le filtre de UIGETFILE et UIPUTFILE (interne).
%   [FILTRES,DOSSIER,NOM] = MATLIBRE_FILTRES_FICHIERS(FILTRE,DEFAUT)
%   n'existe pas dans MATLAB : il rend les filtres en cellule à deux
%   colonnes (motifs séparés par « ; », description), le dossier où
%   ouvrir et le nom proposé, selon les formes de MATLAB — un nom de
%   fichier ('icone.png'), un dossier (terminé par / ou \), un motif
%   ('*.m', '*.m;*.mlx'), une colonne de motifs, une cellule à deux
%   colonnes {motifs, description}, ou vide (les fichiers de MATLAB). Le
%   filtre « All Files » est ajouté. DEFAUT (un chemin, un nom, un dossier)
%   règle dossier et nom.
%
%   Exemple :
%      [f, d, n] = matlibre_filtres_fichiers('*.txt', '');
%      f{1, 1}                         % '*.txt'
%
%   Voir aussi UIGETFILE, UIPUTFILE.
    dossier = pwd;
    nom = '';
    if nargin < 1 || isempty(filtre)
        filtres = {'*.m;*.mlx;*.mat;*.fig;*.slx;*.mdl', 'All MATLAB Files'};
    elseif iscell(filtre) || isstring(filtre)
        if isstring(filtre)
            filtre = cellstr(filtre);
        end
        if size(filtre, 2) >= 2
            filtres = filtre(:, 1:2);
        else
            filtres = [filtre(:), filtre(:)];
        end
    else
        filtre = char(filtre);
        if any(filtre(end) == '/\')
            dossier = filtre;
            filtres = cell(0, 2);
        elseif ~any(filtre == '*')
            [d, n, e] = fileparts(filtre);
            if ~isempty(d)
                dossier = d;
            end
            nom = [n e];
            if isempty(e)
                filtres = cell(0, 2);
            else
                filtres = {['*' e], ['*' e]};
            end
        else
            % '../*.m' : le dossier part dans DOSSIER, le motif reste.
            [d, n, e] = fileparts(filtre);
            if ~isempty(d)
                dossier = d;
            end
            filtres = {[n e], [n e]};
        end
    end
    filtres(end + 1, :) = {'*.*', 'All Files (*.*)'};
    if nargin >= 2 && ~isempty(defaut)
        defaut = char(defaut);
        if any(defaut(end) == '/\')
            dossier = defaut;
        else
            [d, n, e] = fileparts(defaut);
            if ~isempty(d)
                dossier = d;
            end
            nom = [n e];
        end
    end
end
