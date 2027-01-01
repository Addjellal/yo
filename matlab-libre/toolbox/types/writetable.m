function writetable(t, nomFichier, varargin)
%WRITETABLE Écrit une table dans un fichier texte ou un classeur.
%   WRITETABLE(T) écrit T dans un fichier texte séparé par des virgules, qui
%   porte le nom de la variable suivi de .txt, ou table.txt.
%
%   WRITETABLE(T,FICHIER) choisit le format d'après l'extension : .txt, .dat
%   ou .csv pour du texte délimité ; .xlsx ou .xlsm pour un classeur Office
%   Open XML. Les noms des variables font la première ligne ; une variable
%   de plusieurs colonnes en fait autant, numérotées : X_1, X_2.
%
%   WRITETABLE(T,FICHIER,NOM,VALEUR,...) accepte, en plus des options de
%   WRITEMATRIX ('Delimiter', 'Sheet', 'Range', 'WriteMode'...) :
%     'WriteVariableNames'  faux pour ne pas écrire les noms ; d'office
%                           faux quand 'WriteMode' est 'append'
%     'WriteRowNames'       vrai pour écrire les noms des lignes dans la
%                           première colonne
%
%   Dans un classeur, les dates s'écrivent en dates d'Excel, et les valeurs
%   manquantes font des cases vides.
%
%   Exemple :
%      t = array2table([1 2; 3 4], 'VariableNames', {'a', 'b'});
%      f = [tempname '.xlsx'];
%      writetable(t, f, 'Sheet', 'Essai');
%      u = readtable(f);
%      u.b'                 % [2 4]
%      delete(f);
%
%   Voir aussi READTABLE, WRITEMATRIX, WRITECELL, SHEETNAMES, TABLE.
    if nargin < 2
        nomFichier = inputname(1);
        if isempty(nomFichier), nomFichier = 'table'; end
        nomFichier = [nomFichier '.txt'];
    end
    if ~istable(t)
        error('MATLAB:writetable:NotTable', 'The first input must be a table.');
    end
    o = matlibre_ecrire_options('writetable', nomFichier, varargin);
    if strcmp(o.WriteMode, 'append')
        demande = any(strcmpi(cellfun(@char, varargin(1:2:end), 'UniformOutput', false), ...
                              'WriteVariableNames'));
        % À la suite, les noms feraient une ligne de données : la page les
        % refuse dans un classeur ; d'office, on ne les écrit pas.
        if demande && o.WriteVariableNames && o.Classeur
            error('MATLAB:writetable:AppendWithVariableNames', ...
                  ['WriteMode ''append'' is not supported when WriteVariableNames ' ...
                   'is true.']);
        elseif ~demande
            o.WriteVariableNames = false;
        end
    end
    noms = t.Properties.VariableNames;
    n = height(t);
    colonnes = {};
    entetes = {};
    if o.WriteRowNames && ~isempty(t.Properties.RowNames)
        colonnes{1} = reshape(t.Properties.RowNames, [], 1);
        entetes{1} = t.Properties.DimensionNames{1};
    end
    for j = 1:numel(noms)
        v = t.(noms{j});
        if istable(v)
            error('MATLAB:writetable:NestedTable', ...
                  'Writing nested tables is not supported. Use SPLITVARS.');
        end
        if ischar(v), v = cellstr(v); end
        if issparse(v), v = full(v); end
        v = reshape(v, n, []);
        largeur = size(v, 2);
        if iscell(v) && largeur == 1 && ~isempty(v)
            [v, largeur] = etaler(v);
        end
        for k = 1:largeur
            colonnes{end + 1} = v(:, k); %#ok<AGROW>
            if largeur == 1
                entetes{end + 1} = noms{j}; %#ok<AGROW>
            else
                entetes{end + 1} = sprintf('%s_%d', noms{j}, k); %#ok<AGROW>
            end
        end
    end
    if o.Classeur
        C = cell(n, numel(colonnes));
        formats = zeros(n, numel(colonnes));
        for j = 1:numel(colonnes)
            v = colonnes{j};
            if isdatetime(v) || isduration(v)
                [v, formats(:, j)] = matlibre_vers_excel(v);
            elseif iscategorical(v) || iscalendarduration(v) || ...
                    (isnumeric(v) && ~isreal(v))
                v = string(v);
            end
            if iscell(v)
                C(:, j) = v;
            elseif n > 0
                C(:, j) = num2cell(v);
            end
        end
        if o.WriteVariableNames
            C = [entetes; C];
            formats = [zeros(1, numel(entetes)); formats];
        end
        matlibre_ecrire_classeur(C, o, false, formats);
        return
    end
    textes = cell(n, numel(colonnes));
    sontTextes = false(n, numel(colonnes));
    for j = 1:numel(colonnes)
        if n > 0
            [textes(:, j), sontTextes(:, j)] = matlibre_en_textes(colonnes{j});
        end
    end
    if o.WriteVariableNames
        textes = [entetes; textes];
        sontTextes = [true(1, numel(entetes)); sontTextes];
    end
    matlibre_ecrire_texte('writetable', textes, sontTextes, o);
end

function [v, largeur] = etaler(v)
% « writetable outputs the contents of each cell as a single row, in
% multiple fields » : un vecteur rangé dans une case prend plusieurs champs.
    largeurs = cellfun(@(x) 1 + (numel(x) - 1) * ...
                       double((isnumeric(x) || islogical(x)) && ~isempty(x)), v);
    largeur = max(largeurs);
    if largeur == 1, return, end
    etale = cell(numel(v), largeur);
    for i = 1:numel(v)
        x = v{i};
        if largeurs(i) > 1
            etale(i, 1:numel(x)) = num2cell(reshape(x, 1, []));
        else
            etale{i, 1} = x;
        end
    end
    v = etale;
end
