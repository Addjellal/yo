function p = matlibre_grille_part(g, plage, largeur)
%MATLIBRE_GRILLE_PART Une part d'une grille, donnée en lignes et colonnes de feuille.
%   P = MATLIBRE_GRILLE_PART(G,PLAGE) rend la part de la grille G que PLAGE
%   désigne : 'B2' et 2 vont jusqu'à la fin des données, 'B2:C9' est exact,
%   '2:9' et 'B:C' prennent les lignes ou les colonnes, [2 5; 8 Inf] des
%   suites de lignes. LARGEUR, s'il est donné, fixe le nombre de colonnes
%   d'une plage qui ne les dit pas. Ce qui dépasse les données est vide.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writematrix(magic(3), f);
%      p = matlibre_grille_part(matlibre_grille_texte(f, {}, '', {}), 'B2:C3');
%      p.Nombre          % [5 7; 9 2]
%      delete(f);
%
%   Voir aussi MATLIBRE_IMPORTER, MATLIBRE_GRILLE_TEXTE.
    if nargin < 3, largeur = []; end
    derniere = g.Ligne + size(g.Genre, 1) - 1;
    finColonnes = g.Colonne + size(g.Genre, 2) - 1;
    if isnumeric(plage) && size(plage, 2) == 2
        lignes = [];
        for k = 1:size(plage, 1)
            lignes = [lignes plage(k, 1):min(plage(k, 2), derniere)]; %#ok<AGROW>
        end
        r = [NaN g.Colonne NaN NaN];
    else
        if isnumeric(plage), plage = sprintf('%d', plage); end
        plage = char(plage);
        if isempty(regexp(plage, '^ *\$?[A-Za-z]{0,3}\$?\d* *(:.*)?$', 'once'))
            plage = '';   % un nom défini : la grille lue est déjà sa zone
        end
        r = matlibre_classeur_plage(plage);
        if isnan(r(1)), r(1) = g.Ligne; end
        if isnan(r(3)), r(3) = derniere; end
        if isnan(r(2)), r(2) = g.Colonne; end
        lignes = r(1):r(3);
    end
    if isnan(r(4))
        r(4) = finColonnes;
        if ~isempty(largeur), r(4) = r(2) + largeur - 1; end
    end
    colonnes = r(2):r(4);
    p = g;
    p.Ligne = r(1);
    if isnan(p.Ligne), p.Ligne = min([lignes derniere + 1]); end
    p.Colonne = r(2);
    p.Lignes = lignes;
    p.Genre = zeros(numel(lignes), numel(colonnes));
    p.Nombre = p.Genre;
    i = lignes >= g.Ligne & lignes <= derniere;
    j = colonnes >= g.Colonne & colonnes <= finColonnes;
    p.Genre(i, j) = g.Genre(lignes(i) - g.Ligne + 1, colonnes(j) - g.Colonne + 1);
    p.Nombre(i, j) = g.Nombre(lignes(i) - g.Ligne + 1, colonnes(j) - g.Colonne + 1);
end
