function t = matlibre_importer(g, o, sortie)
%MATLIBRE_IMPORTER Fait une table d'une grille, selon des options d'import.
%   T = MATLIBRE_IMPORTER(G,O) convertit chaque variable choisie de la
%   grille G au type que les options O lui donnent, puis applique les règles
%   des valeurs manquantes et illisibles. SORTIE, une structure facultative,
%   dit ce que les options ne portent pas : EstTexte pour un fichier texte,
%   dont les lignes vides ne comptent pas.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writecell({'x'; 1; 2}, f);
%      o = detectImportOptions(f);
%      t = matlibre_importer(matlibre_grille_texte(f, {','}, '', {}), o);
%      t.x'          % [1 2]
%      delete(f);
%
%   Voir aussi MATLIBRE_DETECTER, READTABLE, READMATRIX.
    estTexte = nargin > 2 && sortie.EstTexte;
    estTexte = estTexte || isa(o, 'matlab.io.text.DelimitedTextImportOptions');
    nv = numel(o.Variables);
    if isa(o, 'matlab.io.text.DelimitedTextImportOptions')
        donnees = matlibre_grille_part(g, o.DataLines, nv);
        places = struct('Noms', o.VariableNamesLine, 'Unites', o.VariableUnitsLine, ...
                        'Descriptions', o.VariableDescriptionsLine);
        lignes = '';
        if o.RowNamesColumn > 0
            lignes = nomColonne(o.RowNamesColumn);
        end
    else
        donnees = matlibre_grille_part(g, o.DataRange, nv);
        places = struct('Noms', o.VariableNamesRange, 'Unites', o.VariableUnitsRange, ...
                        'Descriptions', o.VariableDescriptionsRange);
        lignes = o.RowNamesRange;
        if isnumeric(lignes) && ~isempty(lignes), lignes = nomColonne(lignes); end
    end
    if size(donnees.Genre, 2) ~= nv
        error('MATLAB:textio:io:NumVariables', ...
              'The data range has %d columns, but the options describe %d variables.', ...
              size(donnees.Genre, 2), nv);
    end
    gardees = true(size(donnees.Genre, 1), 1);
    choisies = reshape(o.Choisies, 1, []);
    varsOmises = false(1, nv);
    if estTexte
        gardees = any(donnees.Genre ~= 0, 2);
    else
        [donnees, lignesOmises, varsOmises] = matlibre_fusions(donnees, ...
                                         o.MergedCellColumnRule, o.MergedCellRowRule);
        gardees(lignesOmises) = false;
    end

    colonnes = cell(1, nv);
    for j = choisies
        v = o.Variables{j};
        [valeurs, manque, illisible] = convertir(donnees, j, v);
        for cas = {{manque & ~illisible, o.MissingRule, 'missing'}, ...
                   {illisible, o.ImportErrorRule, 'invalid'}}
            [ou, regle, genre] = cas{1}{:};
            ou = ou & gardees;
            if ~any(ou), continue, end
            switch regle
                case 'fill'
                    if ~isempty(v.FillValue)
                        valeurs = remplir(valeurs, ou, v.FillValue);
                    end
                case 'error'
                    error('MATLAB:textio:io:ImportError', ...
                          'The variable ''%s'' has %s data in row %d.', v.Name, genre, ...
                          donnees.Lignes(find(ou, 1)));
                case 'omitrow'
                    gardees(ou) = false;
                case 'omitvar'
                    varsOmises(j) = true;
            end
        end
        colonnes{j} = valeurs;
    end
    choisies = choisies(~varsOmises(choisies));
    noms = o.VariableNames;
    for j = choisies
        colonnes{j} = colonnes{j}(gardees, :);
    end
    if isempty(choisies)
        t = table();
        return
    end
    t = table(colonnes{choisies}, 'VariableNames', noms(choisies));
    if ~isempty(lignes)
        nl = matlibre_grille_part(g, lignes);
        if size(nl.Genre, 1) ~= numel(gardees)
            % Une colonne entière : ses lignes sont celles des données.
            r = matlibre_classeur_plage(char(lignes));
            nl = matlibre_grille_part(g, sprintf('%s%d', strtok(nomColonne(r(2)), ':'), ...
                                                 max([donnees.Ligne 1])));
            nl.Genre(end + 1:numel(gardees), :) = 0;
            nl.Nombre(end + 1:numel(gardees), :) = 0;
        end
        t.Properties.RowNames = matlibre_case_texte(nl, find(gardees), 1);
    end
    for champ = {'Unites', 'Descriptions'; 'VariableUnits', 'VariableDescriptions'}
        ou = places.(champ{1});
        if isempty(ou) || (isnumeric(ou) && ou == 0), continue, end
        if isnumeric(ou), ou = sprintf('%d:%d', ou, ou); end
        ligne = matlibre_grille_part(g, ou, nv);
        textes = matlibre_case_texte(ligne, 1, 1:size(ligne.Genre, 2));
        textes(end + 1:nv) = {''};
        t.Properties.(champ{2}) = textes(choisies);
    end
    if ~isempty(o.NomsLus) && ~isequal(o.NomsLus(choisies), noms(choisies))
        t.Properties.VariableDescriptions = o.NomsLus(choisies);
        warning('MATLAB:table:ModifiedAndSavedVarnames', ...
                ['Column headers from the file were modified to make them valid MATLAB ' ...
                 'identifiers before creating variable names for the table. The original ' ...
                 'column headers are saved in the VariableDescriptions property.\n' ...
                 'Set ''VariableNamingRule'' to ''preserve'' to use the original column ' ...
                 'headers as table variable names.']);
    end
end

function n = nomColonne(k)
    n = '';
    while k > 0
        n = [char('A' + mod(k - 1, 26)) n]; %#ok<AGROW>
        k = floor((k - 1) / 26);
    end
    n = [n ':' n];
end

function [v, manque, illisible] = convertir(g, j, var)
% La colonne J au type voulu, où elle manque et où elle ne se convertit pas.
    genre = g.Genre(:, j);
    x = g.Nombre(:, j);
    n = numel(genre);
    manque = genre == 0;
    illisible = genre == 4;
    if ~isempty(var.TreatAsMissing)
        k = find(genre == 2);
        k = k(ismember(strtrim(g.Textes(x(k))), cellstr(var.TreatAsMissing)));
        manque(k) = true;
        genre(k) = 0;
        g.Genre(k, j) = 0;
    end
    texte = genre == 2;
    switch var.Type
        case {'double', 'single', 'int8', 'int16', 'int32', 'int64', ...
              'uint8', 'uint16', 'uint32', 'uint64'}
            v = NaN(n, 1);
            m = genre == 1 | genre == 3 | genre == 5 | genre == 6;
            v(m) = x(m);
            for k = find(texte)'
                t = strtrim(g.Textes{x(k)});
                v(k) = matlibre_nombre_lu(t);
                illisible(k) = isnan(v(k)) && ~strcmpi(t, 'nan');
            end
            v = cast(v, var.Type);
        case {'char', 'string', 'categorical'}
            g.Nombre(:, j) = x;
            v = matlibre_case_texte(g, 1:n, j);
            if ~strcmp(var.Type, 'char')
                v = string(v);
                v(manque | illisible) = missing;
                if strcmp(var.Type, 'categorical'), v = categorical(v); end
            end
        case 'logical'
            v = false(n, 1);
            m = genre == 1 | genre == 3;
            v(m) = x(m) ~= 0;
            illisible(genre > 4) = true;
            for k = find(texte)'
                t = lower(strtrim(g.Textes{x(k)}));
                v(k) = any(strcmp(t, {'true', 't', '1'}));
                illisible(k) = ~v(k) && ~any(strcmp(t, {'false', 'f', '0'}));
            end
        case 'datetime'
            y = NaN(n, 1);
            m = genre == 1 | genre == 5 | genre == 6;
            y(m) = x(m);
            v = matlibre_depuis_excel(y);
            illisible(genre == 3) = true;
            if any(texte)
                k = find(texte);
                lues = NaT(numel(k), 1);
                try
                    lues = lireDates(g.Textes(x(k)), var.InputFormat);
                catch
                    for q = 1:numel(k)
                        try
                            lues(q) = lireDates(g.Textes(x(k(q))), var.InputFormat);
                        catch
                        end
                    end
                end
                if ~any(m), v = NaT(n, 1); v.Format = lues.Format; end
                v(k) = reshape(lues, [], 1);
                illisible(k) = isnat(v(k));
            end
            if ~isempty(var.DatetimeFormat), v.Format = var.DatetimeFormat; end
        case 'duration'
            y = NaN(n, 1);
            m = genre == 1 | genre == 5 | genre == 6;
            y(m) = round(x(m) * 86400000) / 86400000;
            illisible(genre == 3) = true;
            for k = find(texte)'
                try
                    y(k) = days(duration(g.Textes{x(k)}));
                catch
                end
                illisible(k) = isnan(y(k));
            end
            v = days(y);
            v.Format = 'hh:mm:ss';
    end
end

function t = lireDates(textes, format)
    if isempty(format)
        t = datetime(textes);
    else
        t = datetime(textes, 'InputFormat', format);
    end
end

function v = remplir(v, ou, valeur)
    if iscell(v)
        v(ou) = {char(valeur)};
    else
        if ischar(valeur), valeur = string(valeur); end
        v(ou) = valeur;
    end
end
