function c = clip(x, bas, haut, varargin)
%CLIP Ramène des valeurs dans un intervalle.
%   C = CLIP(X,BAS,HAUT) remplace par BAS ce qui est plus petit et par HAUT
%   ce qui est plus grand. C a la taille et la classe de X ; BAS et HAUT
%   sont des scalaires ou des tableaux de taille compatible.
%
%   Si X est une table, BAS et HAUT peuvent être des tables d'une ligne, ou
%   d'autant de lignes que X, qui donnent une borne par variable.
%   C = CLIP(...,'DataVariables',V) ne touche qu'aux variables V, et
%   'ReplaceValues' à false ajoute les résultats en nouvelles variables,
%   dont le nom finit par « _clipped ».
%
%   Exemple :
%      clip(1:7, 3, 6)      % [3 3 3 4 5 6 6]
%
%   Voir aussi MIN, MAX, BOUNDS, RESCALE.
    if istable(x) || istimetable(x)
        c = clipTable(x, bas, haut, varargin);
        return
    end
    if ~isempty(varargin)
        error('MATLAB:clip:NameValueNonTabular', ...
              'Name-value arguments are supported only for tabular input data.');
    end
    if isscalar(bas) && isscalar(haut) && bas > haut
        error('MATLAB:clip:InvalidBounds', ...
              'Lower bound must be less than or equal to the upper bound.');
    end
    bas = etendre(bas, size(x));
    haut = etendre(haut, size(x));
    c = x;
    m = x < bas;
    c(m) = bas(m);
    m = c > haut;
    c(m) = haut(m);
end

function b = etendre(b, taille)
% La borne à la taille des données, par répétition.
    n = max(ndims(b), numel(taille));
    actuelle = size(b, 1:n);
    taille(end+1:n) = 1;
    if any(actuelle ~= taille & actuelle ~= 1)
        error('MATLAB:clip:InvalidBoundsSize', ...
              'The bounds must have a size compatible with the input data.');
    end
    taille(actuelle ~= 1) = 1;
    rangs = repmat(reshape(1:numel(b), actuelle), taille);
    b = b(rangs);
end

function t = clipTable(t, bas, haut, options)
    noms = t.Properties.VariableNames;
    choisies = noms(cellfun(@(n) isnumeric(t.(n)) || isdatetime(t.(n)) || ...
                            isduration(t.(n)), noms));
    % Des bornes en table ne visent que les variables qu'elles nomment.
    for borne = {bas, haut}
        if istable(borne{1}) || istimetable(borne{1})
            choisies = intersect(choisies, borne{1}.Properties.VariableNames, 'stable');
        end
    end
    remplacer = true;
    for k = 1:2:numel(options)
        switch lower(char(options{k}))
            case 'datavariables'
                v = options{k+1};
                if isa(v, 'function_handle')
                    choisies = noms(cellfun(@(n) v(t.(n)), noms));
                elseif isnumeric(v) || islogical(v)
                    choisies = noms(v);
                else
                    choisies = cellstr(v);
                end
            case 'replacevalues'
                remplacer = logical(options{k+1});
            otherwise
                error('MATLAB:clip:InvalidOption', 'Unknown option ''%s''.', ...
                      char(options{k}));
        end
    end
    for k = 1:numel(choisies)
        sortie = choisies{k};
        if ~remplacer, sortie = [sortie '_clipped']; end
        t.(sortie) = clip(t.(choisies{k}), borneDe(bas, choisies{k}), ...
                          borneDe(haut, choisies{k}));
    end
end

function b = borneDe(b, nom)
    if istable(b) || istimetable(b), b = b.(nom); end
end
