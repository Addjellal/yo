function [v, formats] = matlibre_vers_excel(t)
%MATLIBRE_VERS_EXCEL Les numéros de série d'Excel de dates ou de durées.
%   [V,F] = MATLIBRE_VERS_EXCEL(T) rend les numéros de série du calendrier
%   1900, et par case le format qui les montre : 1 pour un jour sans heure,
%   2 pour un jour et une heure, 3 pour une durée. NaT donne NaN. S'il y a
%   des dates d'avant 1900, V est une cellule où elles sont en texte.
%
%   Excel tient 1900 pour bissextile : ses numéros valent un de moins que le
%   compte des jours depuis le 30 décembre 1899, avant le 1er mars 1900.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_vers_excel(datetime(2024, 1, 1))     % 45292
%      matlibre_vers_excel(datetime(1900, 1, 1))     % 1
%
%   Voir aussi EXCELTIME, MATLIBRE_DEPUIS_EXCEL.
    if isduration(t)
        v = days(t);
        formats = 3 * ones(size(v));
        return
    end
    t.TimeZone = '';
    v = exceltime(t);
    v(v < 61) = v(v < 61) - 1;
    formats = ones(size(v));
    formats(v ~= floor(v)) = 2;
    anciennes = v < 0;
    if any(anciennes(:))
        textes = cellstr(t);
        nombres = num2cell(v);
        nombres(anciennes) = textes(anciennes);
        v = nombres;
        formats(anciennes) = 0;
    end
end
