function [o, g, s] = matlibre_detecter(fonction, fichier, arguments)
%MATLIBRE_DETECTER Lit un fichier et devine comment l'importer.
%   [O,G,S] = MATLIBRE_DETECTER(FONCTION,FICHIER,ARGUMENTS) rend les options
%   d'import O que les couples nom-valeur et le fichier décident, la grille
%   G de ses cases, et S, ce que les options ne portent pas : Classeur,
%   OutputType, TextType, DatetimeType, DurationType, ReadRowNames.
%
%   La détection, dont les pages de MATLAB ne donnent pas les règles :
%   les premières lignes vides, ou qui n'ont qu'une case quand le tableau en
%   a plusieurs, sont un titre ; la suivante porte les noms si elle n'a que
%   du texte et que les données n'en ont pas partout, ou que ces textes sont
%   tous distincts. Une variable a le type que toutes ses cases pleines ont
%   en commun, et du texte sinon.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writecell({'x', 'y'; 1, 'a'}, f);
%      o = matlibre_detecter('readtable', f, {});
%      o.VariableTypes       % {'double', 'char'}
%      delete(f);
%
%   Voir aussi DETECTIMPORTOPTIONS, MATLIBRE_IMPORTER.
    fichier = char(fichier);
    s = lireArguments(fonction, fichier, arguments);
    if ~isfile(fichier)
        error('MATLAB:textio:textio:FileNotFound', ...
              ['Unable to find or open ''%s''. Check the path and filename ' ...
               'or file permissions.'], fichier);
    end
    if s.Classeur
        o = matlab.io.spreadsheet.SpreadsheetImportOptions;
        o.Sheet = s.Sheet;
        if isstring(o.Sheet), o.Sheet = char(o.Sheet); end
        plage = s.Range;
        if isempty(plage), plage = s.DataRange; end
        if isnumeric(plage) && size(plage, 2) == 2 && size(plage, 1) > 1, plage = ''; end
        g = matlibre_classeur_lire(fichier, o.Sheet, plage);
        if ~isempty(plage) && ~isnumeric(plage) && ...
                isempty(regexp(char(plage), '^ *\$?[A-Za-z]{0,3}\$?\d* *(:.*)?$', 'once'))
            % Un nom défini dans le classeur : sa zone est exacte.
            plage = [nomCase(g.Ligne, g.Colonne) ':' ...
                     nomCase(g.Ligne + max(size(g.Genre, 1), 1) - 1, ...
                             g.Colonne + max(size(g.Genre, 2), 1) - 1)];
        end
        if g.Date1904
            % Les dates de ce calendrier comptent 1462 jours de moins.
            m = g.Genre == 5;
            g.Nombre(m) = g.Nombre(m) + 1462;
        end
        o.MergedCellColumnRule = s.MergedCellColumnRule;
        o.MergedCellRowRule = s.MergedCellRowRule;
    else
        o = matlab.io.text.DelimitedTextImportOptions;
        g = matlibre_grille_texte(fichier, s.Delimiter, s.Encoding, s.CommentStyle);
        o.Delimiter = g.Separateurs;
        o.CommentStyle = s.CommentStyle;
        if ~isempty(s.Encoding), o.Encoding = s.Encoding; end
        plage = s.Range;
        if ~isempty(plage)
            g = matlibre_grille_part(g, plageTexte(plage));
        end
    end
    g.Lignes = g.Ligne + (0:size(g.Genre, 1) - 1);
    o.MissingRule = s.MissingRule;
    o.ImportErrorRule = s.ImportErrorRule;
    if s.PreserveVariableNames, s.VariableNamingRule = 'preserve'; end
    o.VariableNamingRule = s.VariableNamingRule;

    n = size(g.Genre, 1);
    m = size(g.Genre, 2);
    if ~isempty(s.ExpectedNumVariables)
        m = s.ExpectedNumVariables;
        g.Genre(:, end + 1:m) = 0;
        g.Nombre(:, end + 1:m) = 0;
        g.Genre = g.Genre(:, 1:m);
        g.Nombre = g.Nombre(:, 1:m);
    end
    manquants = cellstr(s.TreatAsMissing);
    manquants = manquants(~strcmp(manquants, ''));
    effectif = g.Genre;
    if ~isempty(manquants)
        textes = find(effectif == 2);
        effectif(textes(ismember(strtrim(g.Textes(g.Nombre(textes))), manquants))) = 0;
    end

    % Où commencent le tableau, ses noms et ses données.
    debut = 1;
    if ~isempty(s.NumHeaderLines)
        debut = max(1, s.NumHeaderLines + 2 - g.Ligne);
        while debut <= n && all(g.Genre(debut, :) == 0), debut = debut + 1; end
    elseif isempty(plage) && n > 0
        pleines = sum(g.Genre ~= 0, 2);
        large = max(pleines);
        while debut < n && (pleines(debut) == 0 || (large > 1 && pleines(debut) == 1 && ...
                                                    g.Genre(debut, g.Genre(debut, :) ~= 0) == 2))
            debut = debut + 1;
        end
        % Un tableau dont chaque ligne n'a qu'une case n'a pas de titre.
        if pleines(debut) < 2 && large > 1, debut = 1; end
    end
    noms = {};
    ligneNoms = 0;
    demande = s.ReadVariableNames;
    if ~isempty(s.VariableNamesRange) && s.Classeur
        r = matlibre_classeur_plage(plageTexte(s.VariableNamesRange));
        ligneNoms = r(1);
        if ligneNoms >= g.Ligne && ligneNoms < g.Ligne + n
            debut = max(debut, ligneNoms - g.Ligne + 2);
            noms = matlibre_case_texte(g, ligneNoms - g.Ligne + 1, 1:m);
        else
            autre = matlibre_classeur_lire(fichier, o.Sheet, sprintf('%d:%d', r(1), r(1)));
            autre.Lignes = autre.Ligne;
            autre = matlibre_grille_part(autre, sprintf('%d:%d', r(1), r(1)));
            noms = repmat({''}, 1, m);
            lus = matlibre_case_texte(autre, 1, 1:size(autre.Genre, 2));
            decalage = autre.Colonne - g.Colonne;
            for k = 1:numel(lus)
                if k + decalage >= 1 && k + decalage <= m, noms{k + decalage} = lus{k}; end
            end
        end
    elseif ~s.Classeur && ~isempty(s.VariableNamesLine)
        ligneNoms = s.VariableNamesLine;
        if ligneNoms > 0 && ligneNoms <= n
            noms = matlibre_case_texte(g, ligneNoms, 1:m);
            debut = max(debut, ligneNoms + 1);
        end
    elseif debut <= n && ~isequal(demande, false) && ...
            (isequal(demande, true) || sontDesNoms(g, effectif, debut))
        ligneNoms = g.Ligne + debut - 1;
        noms = matlibre_case_texte(g, debut, 1:m);
        debut = debut + 1;
    end
    if isempty(s.DataRange)
        ligneDonnees = g.Ligne + debut - 1;
    else
        r = matlibre_classeur_plage(plageTexte(s.DataRange));
        ligneDonnees = max([r(1) g.Ligne]);
        debut = ligneDonnees - g.Ligne + 1;
    end

    % Les types, puis les noms.
    texte = char(s.TextType);
    variables = cell(1, m);
    premiere = 1;
    if s.ReadRowNames, premiere = 2; end
    for j = 1:m
        v = matlab.io.VariableImportOptions('', ...
                                leType(g, effectif(debut:end, j), j, debut, texte, s));
        v.TreatAsMissing = manquants;
        variables{j} = v;
    end
    lus = {};
    if ~isempty(noms)
        lus = strtrim(noms);
        lus(end + 1:m) = {''};
        noms = lus;
        for j = 1:m
            if isempty(noms{j})
                noms{j} = sprintf('Var%d', j - premiere + 1);
            elseif strcmp(o.VariableNamingRule, 'modify')
                noms{j} = matlab.lang.makeValidName(noms{j});
            end
        end
        noms = matlab.lang.makeUniqueStrings(noms);
    else
        noms = arrayfun(@(k) sprintf('Var%d', k), (1:m) - premiere + 1, 'UniformOutput', false);
    end
    s.NomDimension = '';
    if s.ReadRowNames && m > 0
        if ~isempty(lus) && ~isempty(lus{1}), s.NomDimension = lus{1}; end
        if s.Classeur
            o.RowNamesRange = nomCase(ligneDonnees, g.Colonne);
        else
            o.RowNamesColumn = 1;
            noms{1} = 'RowNames';
        end
    end
    c1 = g.Colonne;
    if s.Classeur && s.ReadRowNames && m > 0
        variables(1) = [];
        noms(1) = [];
        if ~isempty(lus), lus(1) = []; end
        c1 = c1 + 1;
    end
    for j = 1:numel(variables), variables{j}.Name = noms{j}; end
    o.Variables = variables;
    o.Choisies = 1:numel(variables);
    if s.ReadRowNames && ~s.Classeur, o.Choisies = 2:numel(variables); end
    if ~isempty(lus)
        vides = strcmp(lus, '');
        lus(vides) = noms(vides);
        o.NomsLus = lus;
    end

    % Où tout cela se trouve, dans la notation du fichier.
    fin = g.Ligne + n - 1;
    if s.Classeur
        coin = nomCase(ligneDonnees, c1);
        r = matlibre_classeur_plage(plageTexte(plage));
        if isempty(variables)
            o.DataRange = '';
        elseif ~isnan(r(3)) && (isempty(plage) || ischar(plageTexte(plage)))
            o.DataRange = [coin ':' nomCase(max(fin, ligneDonnees), ...
                                            c1 + numel(variables) - 1)];
        else
            o.DataRange = coin;
        end
        if isnumeric(s.DataRange) && size(s.DataRange, 1) > 1, o.DataRange = s.DataRange; end
        if ligneNoms > 0, o.VariableNamesRange = nomCase(ligneNoms, c1); end
        if ~isempty(s.RowNamesRange), o.RowNamesRange = s.RowNamesRange; end
        o.VariableUnitsRange = s.VariableUnitsRange;
        o.VariableDescriptionsRange = s.VariableDescriptionsRange;
    else
        o.VariableNamesLine = ligneNoms;
        if isempty(plage)
            o.DataLines = [ligneDonnees Inf];
        else
            o.DataLines = [ligneDonnees max(fin, ligneDonnees)];
        end
        if ~isempty(s.VariableUnitsLine), o.VariableUnitsLine = s.VariableUnitsLine; end
        if ~isempty(s.VariableDescriptionsLine)
            o.VariableDescriptionsLine = s.VariableDescriptionsLine;
        end
        if ~isempty(s.RowNamesColumn), o.RowNamesColumn = s.RowNamesColumn; end
    end
end

function oui = sontDesNoms(g, genre, l)
    n = size(genre, 1);
    rangee = g.Genre(l, :);
    pleines = rangee ~= 0;
    oui = any(pleines) && all(rangee(pleines) == 2) && l < n;
    if ~oui, return, end
    suite = genre(l + 1:end, pleines);
    if any(suite(:) ~= 0 & suite(:) ~= 2), return, end
    textes = g.Textes(g.Nombre(l, pleines));
    oui = numel(unique(textes)) == numel(textes);
end

function type = leType(g, genre, j, debut, texte, s)
    pleins = genre(genre ~= 0 & genre ~= 4);
    type = texte;
    if isempty(pleins)
        if any(genre == 4), type = 'double'; end
    elseif all(pleins == 1)
        type = 'double';
    elseif all(pleins == 3)
        type = 'logical';
    elseif all(pleins == 1 | pleins == 3)
        type = 'double';
    elseif all(pleins == 5)
        switch lower(char(s.DatetimeType))
            case 'datetime',     type = 'datetime';
            case 'exceldatenum', type = 'double';
        end
    elseif all(pleins == 6)
        if strcmpi(char(s.DurationType), 'duration'), type = 'duration'; end
    elseif ~s.Classeur && all(pleins == 2) && strcmpi(char(s.DatetimeType), 'datetime')
        textes = g.Textes(g.Nombre(debut - 1 + find(genre == 2), j));
        iso = '^\d{4}-\d{2}-\d{2}([ T]\d{2}:\d{2}:\d{2})?$';
        matlab = '^\d{2}-[A-Z][a-z]{2}-\d{4}( \d{2}:\d{2}:\d{2})?$';
        if all(~cellfun('isempty', regexp(textes, iso, 'once'))) || ...
                all(~cellfun('isempty', regexp(textes, matlab, 'once')))
            type = 'datetime';
        end
    end
end

function t = plageTexte(p)
    t = p;
    if isstring(p), t = char(p); return, end
    if ~isnumeric(p) || isempty(p), t = char(p); return, end
    switch numel(p)
        case 1, t = sprintf('%d', p);
        case 2, t = nomCase(p(1), p(2));
        case 4, t = [nomCase(p(1), p(2)) ':' nomCase(p(3), p(4))];
        otherwise, t = sprintf('%d', p(1));
    end
end

function t = nomCase(ligne, colonne)
    t = '';
    while colonne > 0
        t = [char('A' + mod(colonne - 1, 26)) t]; %#ok<AGROW>
        colonne = floor((colonne - 1) / 26);
    end
    t = sprintf('%s%d', t, ligne);
end

function s = lireArguments(fonction, fichier, arguments)
    s = struct('FileType', '', 'NumHeaderLines', [], 'ExpectedNumVariables', [], ...
               'Range', '', 'DataRange', '', 'Sheet', '', 'UseExcel', false, ...
               'MergedCellColumnRule', 'placeleft', 'MergedCellRowRule', 'placetop', ...
               'ReadVariableNames', [], 'ReadRowNames', false, 'RowNamesRange', '', ...
               'VariableNamesRange', '', 'VariableNamingRule', 'modify', ...
               'VariableUnitsRange', '', 'VariableDescriptionsRange', '', ...
               'PreserveVariableNames', false, 'TextType', 'char', ...
               'DatetimeType', 'datetime', 'DurationType', 'duration', ...
               'TreatAsMissing', '', 'MissingRule', 'fill', 'ImportErrorRule', 'fill', ...
               'OutputType', '', 'Basic', true, ...
               'Delimiter', {{}}, 'Encoding', '', 'CommentStyle', {{}}, ...
               'VariableNamesLine', [], 'RowNamesColumn', [], ...
               'VariableUnitsLine', [], 'VariableDescriptionsLine', []);
    noms = fieldnames(s);
    if mod(numel(arguments), 2) ~= 0
        error(['MATLAB:' fonction ':InvalidArguments'], 'Options must be name-value pairs.');
    end
    donnees = {};
    for k = 1:2:numel(arguments)
        nom = char(arguments{k});
        rang = find(strcmpi(noms, nom), 1);
        if isempty(rang)
            error(['MATLAB:' fonction ':UnknownOption'], 'Unknown option ''%s''.', nom);
        end
        s.(noms{rang}) = arguments{k + 1};
        donnees{end + 1} = noms{rang}; %#ok<AGROW>
    end
    s.Classeur = matlibre_est_classeur(fichier, s.FileType);
    if s.Classeur
        etrangeres = noms(find(strcmp(noms, 'Delimiter')):end);
        genre = 'text';
    else
        etrangeres = {'DataRange', 'Sheet', 'UseExcel', 'MergedCellColumnRule', ...
                      'MergedCellRowRule', 'RowNamesRange', 'VariableNamesRange', ...
                      'VariableUnitsRange', 'VariableDescriptionsRange', 'Basic'};
        genre = 'spreadsheet';
    end
    for k = 1:numel(donnees)
        if any(strcmp(donnees{k}, etrangeres))
            error(['MATLAB:' fonction ':ParameterNotSupported'], ...
                  'The ''%s'' option applies only to %s files.', donnees{k}, genre);
        end
    end
    if ~any(strcmpi(char(s.TextType), {'char', 'string'}))
        error(['MATLAB:' fonction ':InvalidTextType'], ...
              'TextType must be ''char'' or ''string''.');
    end
    s.TextType = lower(char(s.TextType));
    if ~any(strcmpi(char(s.DatetimeType), {'datetime', 'text', 'exceldatenum'}))
        error(['MATLAB:' fonction ':InvalidDatetimeType'], ...
              'DatetimeType must be ''datetime'', ''text'', or ''exceldatenum''.');
    end
    if ~isempty(s.ReadVariableNames), s.ReadVariableNames = logical(s.ReadVariableNames); end
    s.ReadRowNames = logical(s.ReadRowNames);
end
