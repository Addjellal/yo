function n = morebins(h, direction)
%MOREBINS Augmente le nombre de classes d'un histogramme.
%   N = MOREBINS(H) augmente de dix pour cent, arrondis au-dessus, le nombre
%   de classes de H, un objet que rend HISTOGRAM ou HISTOGRAM2, et rend le
%   nouveau nombre : 23 classes, puis 26, puis 29.
%
%   MOREBINS(H,DIRECTION), pour un HISTOGRAM2, ne change que 'x', que 'y',
%   ou les deux ('both', le défaut).
%
%   Exemple :
%      h = histogram(randn(1, 1000), 23);
%      morebins(h)                       % 26
%
%   Voir aussi FEWERBINS, HISTOGRAM, HISTOGRAM2, HISTCOUNTS.
    plan = isa(h, 'matlab.graphics.chart.primitive.Histogram2');
    if ~plan && ~isa(h, 'matlab.graphics.chart.primitive.Histogram')
        error('MATLAB:morebins:InvalidInput', 'Input must be a histogram object.');
    end
    n = h.NumBins;
    sens = true(size(n));
    if nargin > 1
        direction = lower(char(direction));
        if ~plan || ~any(strcmp(direction, {'x', 'y', 'both'}))
            error('MATLAB:morebins:InvalidDirection', ...
                  'Direction must be ''x'', ''y'', or ''both'', with a Histogram2 object.');
        end
        sens = [~strcmp(direction, 'y'), ~strcmp(direction, 'x')];
    end
    n(sens) = ceil(n(sens) * 1.1 - 1e-9);
    h.NumBins = n;
end
