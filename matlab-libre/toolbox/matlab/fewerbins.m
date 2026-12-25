function n = fewerbins(h, direction)
%FEWERBINS Diminue le nombre de classes d'un histogramme.
%   N = FEWERBINS(H) diminue de dix pour cent, arrondis au-dessous, le nombre
%   de classes de H, un objet que rend HISTOGRAM ou HISTOGRAM2, et rend le
%   nouveau nombre : 23 classes, puis 20, puis 18.
%
%   FEWERBINS(H,DIRECTION), pour un HISTOGRAM2, ne change que 'x', que 'y',
%   ou les deux ('both', le défaut).
%
%   Exemple :
%      h = histogram(randn(1, 1000), 23);
%      fewerbins(h)                       % 20
%
%   Voir aussi MOREBINS, HISTOGRAM, HISTOGRAM2, HISTCOUNTS.
    plan = isa(h, 'matlab.graphics.chart.primitive.Histogram2');
    if ~plan && ~isa(h, 'matlab.graphics.chart.primitive.Histogram')
        error('MATLAB:fewerbins:InvalidInput', 'Input must be a histogram object.');
    end
    n = h.NumBins;
    sens = true(size(n));
    if nargin > 1
        direction = lower(char(direction));
        if ~plan || ~any(strcmp(direction, {'x', 'y', 'both'}))
            error('MATLAB:fewerbins:InvalidDirection', ...
                  'Direction must be ''x'', ''y'', or ''both'', with a Histogram2 object.');
        end
        sens = [~strcmp(direction, 'y'), ~strcmp(direction, 'x')];
    end
    n(sens) = max(floor(n(sens) * 0.9 + 1e-9), 1);
    h.NumBins = n;
end
