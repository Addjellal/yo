function g = matlibre_grille_options(fichier, o, arguments)
%MATLIBRE_GRILLE_OPTIONS Les cases d'un fichier, lu avec des options d'import.
%   G = MATLIBRE_GRILLE_OPTIONS(FICHIER,O,ARGUMENTS) lit FICHIER comme les
%   options O le disent. Avec des options, seuls 'Sheet' et 'UseExcel' pour
%   un classeur, 'Encoding' et 'DateLocale' pour un texte, peuvent encore
%   se donner en couples nom-valeur.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writematrix([1 2], f);
%      g = matlibre_grille_options(f, detectImportOptions(f), {});
%      g.Nombre       % [1 2]
%      delete(f);
%
%   Voir aussi MATLIBRE_IMPORTER, READTABLE, READMATRIX.
    fichier = char(fichier);
    if ~isfile(fichier)
        error('MATLAB:textio:textio:FileNotFound', ...
              ['Unable to find or open ''%s''. Check the path and filename ' ...
               'or file permissions.'], fichier);
    end
    if isa(o, 'matlab.io.spreadsheet.SpreadsheetImportOptions')
        s = matlibre_lire_options(arguments, struct('Sheet', o.Sheet, 'UseExcel', false));
        matlibre_est_classeur(fichier, 'spreadsheet');
        feuille = s.Sheet;
        if isstring(feuille), feuille = char(feuille); end
        plage = '';
        if (ischar(o.DataRange) || isstring(o.DataRange)) && ...
                isempty(regexp(char(o.DataRange), '^\$?[A-Za-z]{0,3}\$?\d*(:.*)?$', 'once'))
            plage = char(o.DataRange);   % un nom défini dans le classeur
        end
        g = matlibre_classeur_lire(fichier, feuille, plage);
        if g.Date1904
            m = g.Genre == 5;
            g.Nombre(m) = g.Nombre(m) + 1462;
        end
    else
        s = matlibre_lire_options(arguments, struct('Encoding', o.Encoding, 'DateLocale', ''));
        g = matlibre_grille_texte(fichier, o.Delimiter, char(s.Encoding), o.CommentStyle);
    end
end
