function v = matlibre_normaliser2(n, bordsX, bordsY, total, mode)
%MATLIBRE_NORMALISER2 Les hauteurs d'un histogramme à deux dimensions.
%   V = MATLIBRE_NORMALISER2(N,BORDSX,BORDSY,TOTAL,MODE) rend, d'après les
%   effectifs N de TOTAL couples, ce que dit MODE : 'count', 'probability',
%   'percentage', 'countdensity', 'cumcount', 'pdf' ou 'cdf'. Les cumuls
%   comptent la case et toutes celles d'avant, en X et en Y.
%
%   Exemple :
%      matlibre_normaliser2([1 0; 1 2], 0:2, 0:2, 4, 'cdf')   % [0.25 0.25; 0.5 1]
%
%   Voir aussi HISTCOUNTS2, HISTOGRAM2.
    aires = diff(bordsX(:)) * diff(bordsY(:))';
    switch mode
        case 'count'
            v = n;
        case 'probability'
            v = n / total;
        case 'percentage'
            v = 100 * n / total;
        case 'countdensity'
            v = n ./ aires;
        case 'cumcount'
            v = cumsum(cumsum(n, 1), 2);
        case 'pdf'
            v = n ./ (total * aires);
        case 'cdf'
            v = cumsum(cumsum(n, 1), 2) / total;
        otherwise
            error('MATLAB:histcounts2:InvalidNormalization', ...
                  ['Normalization must be ''count'', ''probability'', ''percentage'', ' ...
                   '''countdensity'', ''cumcount'', ''pdf'', or ''cdf''.']);
    end
end
