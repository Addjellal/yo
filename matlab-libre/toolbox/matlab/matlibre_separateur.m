function d = matlibre_separateur(d)
%MATLIBRE_SEPARATEUR Un séparateur, par son caractère ou par son nom.
%   D = MATLIBRE_SEPARATEUR(D) rend le caractère que nomment 'comma',
%   'semi', 'tab', 'space' et 'bar', et laisse les autres tels quels.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_separateur('semi')      % ';'
%
%   Voir aussi READMATRIX, READCELL, READTABLE.
    d = char(d);
    switch lower(d)
        case 'comma',       d = ',';
        case 'semi',        d = ';';
        case {'tab', '\t'}, d = sprintf('\t');
        case 'space',       d = ' ';
        case 'bar',         d = '|';
    end
end
