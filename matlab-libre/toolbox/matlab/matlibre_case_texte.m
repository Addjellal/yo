function t = matlibre_case_texte(g, lignes, colonnes)
%MATLIBRE_CASE_TEXTE Le texte de cases d'une grille, quel que soit leur genre.
%   T = MATLIBRE_CASE_TEXTE(G,LIGNES,COLONNES) rend une cellule de textes :
%   un nombre y a quinze chiffres au plus, un logique s'écrit true ou false,
%   une date et une durée comme elles s'affichent. Une case vide ou en
%   erreur donne ''.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      g = struct('Genre', [1 2], 'Nombre', [3.5 1], 'Textes', {{'x'}});
%      matlibre_case_texte(g, 1, 1:2)      % {'3.5', 'x'}
%
%   Voir aussi MATLIBRE_IMPORTER, READCELL.
    genre = g.Genre(lignes, colonnes);
    nombre = g.Nombre(lignes, colonnes);
    t = repmat({''}, size(genre));
    m = genre == 2;
    t(m) = g.Textes(nombre(m));
    for k = reshape(find(genre == 1), 1, [])
        t{k} = sprintf('%.15g', nombre(k));
    end
    valeurs = {'false', 'true'};
    m = genre == 3;
    t(m) = valeurs(nombre(m) + 1);
    m = genre == 5;
    if any(m(:)), t(m) = cellstr(matlibre_depuis_excel(reshape(nombre(m), [], 1))); end
    m = genre == 6;
    if any(m(:))
        d = days(reshape(nombre(m), [], 1));
        d.Format = 'hh:mm:ss';
        t(m) = cellstr(d);
    end
end
