function g = matlibre_grille_texte(fichier, separateurs, encodage, commentaire)
%MATLIBRE_GRILLE_TEXTE Les cases d'un fichier délimité, comme d'une feuille.
%   G = MATLIBRE_GRILLE_TEXTE(FICHIER,SEPARATEURS,ENCODAGE,COMMENTAIRE) lit
%   un fichier texte et rend la structure que MATLIBRE_CLASSEUR_LIRE rend
%   d'une feuille : Genre (0 vide, 1 nombre, 2 texte), Nombre, Textes, et
%   Ligne = Colonne = 1. Une rangée y est une ligne du fichier, vide
%   comprise. Séparateurs vides, ils sont devinés, et rendus dans
%   G.Separateurs. Un champ entre guillemets peut contenir le séparateur.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writecell({'a,b', 1}, f);
%      g = matlibre_grille_texte(f, {}, '', {});
%      g.Genre         % [2 1]
%      delete(f);
%
%   Voir aussi MATLIBRE_DETECTER, MATLIBRE_IMPORTER, READTABLE.
    if isempty(encodage)
        texte = fileread(fichier);
    else
        texte = fileread(fichier, 'Encoding', encodage);
    end
    if ~isempty(texte) && double(texte(1)) == 65279
        texte(1) = [];
    end
    texte = strrep(texte, sprintf('\r\n'), sprintf('\n'));
    texte = strrep(texte, sprintf('\r'), sprintf('\n'));
    lignes = strsplit(texte, sprintf('\n'), 'CollapseDelimiters', false);
    while ~isempty(lignes) && isempty(strtrim(lignes{end}))
        lignes(end) = [];
    end
    if ~isempty(commentaire)
        commentaire = cellstr(commentaire);
        lignes(strncmp(strtrim(lignes), commentaire{1}, numel(commentaire{1}))) = {''};
    end
    pleines = find(~strcmp(strtrim(lignes), ''));
    if isempty(separateurs)
        separateurs = {deviner(lignes(pleines))};
    end
    separateurs = cellstr(separateurs);
    for k = 1:numel(separateurs)
        separateurs{k} = matlibre_separateur(separateurs{k});
    end
    n = numel(lignes);
    morceaux = cell(1, n);
    m = 0;
    for i = pleines
        morceaux{i} = matlibre_decouper(lignes{i}, separateurs);
        m = max(m, numel(morceaux{i}));
    end
    cases = repmat({''}, n, m);
    for i = pleines
        cases(i, 1:numel(morceaux{i})) = morceaux{i};
    end
    cases = reshape(strtrim(cases), n, m);
    nombres = reshape(str2double(cases), n, m);
    % Ni séparateur de milliers ni virgule décimale sans option qui le dise.
    nombres(reshape(contains(cases, ','), n, m)) = NaN;
    vides = reshape(cellfun('isempty', cases), n, m);
    sontNombres = ~isnan(nombres) | reshape(strcmpi(cases, 'nan'), n, m);
    sontTextes = ~sontNombres & ~vides;
    genre = double(sontNombres) + 2 * double(sontTextes);
    nombres(sontTextes) = 1:nnz(sontTextes);
    nombres(vides) = 0;
    g = struct('Genre', genre, 'Nombre', nombres, 'Textes', {reshape(cases(sontTextes), 1, [])}, ...
               'Ligne', 1, 'Colonne', 1, 'Fusions', zeros(0, 4), 'Feuille', '', ...
               'Date1904', false);
    g.Separateurs = separateurs;
end

function d = deviner(lignes)
% Celui qui découpe le plus régulièrement les premières lignes. L'espace ne
% sert que si aucun autre ne convient : les textes et les dates en portent.
    candidats = {',', sprintf('\t'), ';', '|', ' '};
    d = ',';
    meilleur = 0;
    lignes = lignes(1:min(20, numel(lignes)));
    for c = 1:numel(candidats)
        nombres = cellfun(@(l) numel(matlibre_decouper(l, candidats(c))), lignes);
        if isempty(nombres), return, end
        courant = mode(nombres);
        part = mean(nombres == courant);
        if c == numel(candidats) && meilleur > 0, return, end
        if courant > 1 && part > 0.5 && courant * part > meilleur
            meilleur = courant * part;
            d = candidats{c};
        end
    end
end
