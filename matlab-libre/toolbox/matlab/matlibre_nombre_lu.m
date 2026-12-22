function x = matlibre_nombre_lu(texte)
%MATLIBRE_NOMBRE_LU Le nombre d'une case de fichier, NaN si elle n'en est pas un.
%   Comme STR2DOUBLE, sauf qu'une case à virgule n'est pas un nombre :
%   READTABLE et READMATRIX n'ont pas de séparateur de milliers sans
%   'ThousandsSeparator', et « 3,14 » d'un tableur français vaudrait 314.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_nombre_lu('3.14')      % 3.1400
%      matlibre_nombre_lu('3,14')      % NaN
%
%   Voir aussi STR2DOUBLE, READTABLE, READMATRIX, READCELL.
    if any(texte == ',')
        x = NaN;
    else
        x = str2double(texte);
    end
end
