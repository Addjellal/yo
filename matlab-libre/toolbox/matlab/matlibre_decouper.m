function morceaux = matlibre_decouper(ligne, separateurs)
%MATLIBRE_DECOUPER Découpe une ligne d'un fichier délimité.
%   M = MATLIBRE_DECOUPER(LIGNE,SEPARATEURS) rend les champs de LIGNE. Un
%   champ entre guillemets garde les séparateurs qu'il contient, et deux
%   guillemets de suite y valent un guillemet.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_decouper('"a,b",1', {','})      % {'a,b', '1'}
%
%   Voir aussi MATLIBRE_GRILLE_TEXTE, STRSPLIT.
    separateurs = cellstr(separateurs);
    if ~any(ligne == '"')
        morceaux = strsplit(ligne, separateurs, 'CollapseDelimiters', false);
        return
    end
    dedans = mod(cumsum(ligne == '"'), 2) == 1;
    debuts = [];
    longueurs = [];
    for k = 1:numel(separateurs)
        p = strfind(ligne, separateurs{k});
        p = p(~dedans(p));
        debuts = [debuts p];                                          %#ok<AGROW>
        longueurs = [longueurs repmat(numel(separateurs{k}), size(p))]; %#ok<AGROW>
    end
    [debuts, ordre] = sort(debuts);
    fins = [debuts - 1, numel(ligne)];
    departs = [1, debuts + longueurs(ordre)];
    morceaux = cell(1, numel(fins));
    for k = 1:numel(fins)
        m = ligne(departs(k):fins(k));
        net = strtrim(m);
        if numel(net) >= 2 && net(1) == '"' && net(end) == '"'
            m = strrep(net(2:end - 1), '""', '"');
        end
        morceaux{k} = m;
    end
end
