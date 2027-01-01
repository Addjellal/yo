function [B, fenetre] = smoothdata(A, varargin)
%SMOOTHDATA Lisse des données bruitées.
%   B = SMOOTHDATA(A) lisse par moyenne glissante, colonne par colonne ; la
%   largeur de la fenêtre se déduit des données.
%   B = SMOOTHDATA(A,DIM) lisse selon la dimension DIM.
%   B = SMOOTHDATA(...,METHODE) choisit la méthode :
%      'movmean'    moyenne de la fenêtre (par défaut)
%      'movmedian'  médiane de la fenêtre
%      'gaussian'   moyenne pondérée par une gaussienne
%      'lowess'     régression linéaire locale ; 'rlowess', robuste
%      'loess'      régression quadratique locale ; 'rloess', robuste
%      'sgolay'     filtre de Savitzky et Golay
%   B = SMOOTHDATA(...,METHODE,FENETRE) impose la largeur, ou [AVANT APRES].
%   B = SMOOTHDATA(...,'includenan') rend NaN dès que la fenêtre en contient
%   un ; par défaut, 'omitnan', les NaN sont ignorés.
%   B = SMOOTHDATA(...,Nom,Valeur) accepte :
%      'SamplePoints'     abscisses des données, éventuellement irrégulières
%      'SmoothingFactor'  de 0 à 1, 0.25 par défaut, règle la fenêtre déduite
%      'Degree'           degré de 'sgolay', 2 par défaut
%      'DataVariables', 'ReplaceValues'  pour une table
%   [B,FENETRE] = SMOOTHDATA(...) rend aussi la largeur employée.
%
%   La page de MATLAB ne dit pas comment la fenêtre se déduit, seulement
%   qu'elle retire environ 100*SmoothingFactor pour cent de l'énergie. Ici,
%   la moyenne glissante coupe à la fréquence au-delà de laquelle se trouve
%   cette part du spectre. La gaussienne a pour écart type un cinquième de la
%   fenêtre, ce que la page ne précise pas non plus.
%
%   Exemple :
%      smoothdata([1 2 9 4 5], 'movmedian', 3)      % 1.5  2  4  5  4.5
%
%   Voir aussi MOVMEAN, MOVMEDIAN, SMOOTH, SGOLAYFILT, FILLMISSING.
    [dim, o] = lireOptions(A, varargin);
    if istable(A) || istimetable(A)
        [B, fenetre] = lisserTable(A, o);
        return
    end
    if ~isnumeric(A) && ~islogical(A)
        error('MATLAB:smoothdata:BadArray', ...
              'Input data must be a numeric array, a table, or a timetable.');
    end
    if isempty(dim), dim = find(size(A) ~= 1, 1); end
    if isempty(dim), dim = 1; end
    if ~isa(A, 'single'), A = double(A); end
    if isempty(A)
        B = A;
        fenetre = o.fenetre;
        return
    end
    ordre = [dim, setdiff(1:max(ndims(A), dim), dim)];
    Y = permute(A, ordre);
    t = size(Y);
    Y = reshape(Y, t(1), []);
    n = t(1);
    if isempty(o.points)
        x = (1:n)';
    else
        x = o.points(:);
        if numel(x) ~= n
            error('MATLAB:smoothdata:SamplePointsInvalidSize', ...
                  'The number of sample points must match the size of the operating dimension.');
        end
    end
    [x, fenetre, duree] = enNombres(x, o.fenetre);
    if any(~isfinite(x)) || any(diff(x) <= 0)
        error('MATLAB:smoothdata:SamplePointsNotSorted', ...
              'Sample points must be finite, sorted, and unique.');
    end
    if isempty(fenetre)
        fenetre = deduire(Y, o.facteur);
        if strcmp(o.methode, 'sgolay'), fenetre = max(fenetre, o.degre + 1); end
        if n > 1, fenetre = fenetre * (x(end) - x(1)) / (n - 1); end
    end
    Y = lisser(Y, x, fenetre, o);
    B = ipermute(reshape(Y, t), ordre);
    if duree, fenetre = seconds(fenetre); end
end

function [dim, o] = lireOptions(A, reste)
    o = struct('methode', 'movmean', 'fenetre', [], 'points', [], 'facteur', 0.25, ...
               'degre', 2, 'garderNaN', false, 'variables', [], 'remplacer', true);
    dim = [];
    k = 1;
    if ~isempty(reste) && isnumeric(reste{1})
        dim = reste{1};
        if ~isscalar(dim) || dim < 1 || dim ~= fix(dim)
            error('MATLAB:smoothdata:BadDimension', ...
                  'Dimension must be a positive integer scalar.');
        end
        k = 2;
    end
    methodes = {'movmean', 'movmedian', 'gaussian', 'lowess', 'loess', 'rlowess', 'rloess', ...
                'sgolay'};
    degreDonne = false;
    while k <= numel(reste)
        mot = reste{k};
        if ~ischar(mot) && ~(isstring(mot) && isscalar(mot))
            error('MATLAB:smoothdata:InvalidOption', 'Expected a method or an option name.');
        end
        mot = lower(char(mot));
        k = k + 1;
        if any(strcmp(mot, methodes))
            o.methode = mot;
            if k <= numel(reste) && (isnumeric(reste{k}) || isduration(reste{k}))
                o.fenetre = reste{k};
                k = k + 1;
            end
            continue
        end
        switch mot
            case {'omitnan', 'omitmissing'}, o.garderNaN = false; continue
            case {'includenan', 'includemissing'}, o.garderNaN = true; continue
        end
        if k > numel(reste)
            error('MATLAB:smoothdata:InvalidOption', ...
                  'Unknown method or option, or missing value: ''%s''.', mot);
        end
        valeur = reste{k};
        k = k + 1;
        switch mot
            case 'samplepoints', o.points = valeur;
            case 'smoothingfactor'
                if ~isscalar(valeur) || ~(valeur >= 0 && valeur <= 1)
                    error('MATLAB:smoothdata:SmoothingFactorInvalid', ...
                          'SmoothingFactor must be a scalar between 0 and 1.');
                end
                if ~isempty(o.fenetre)
                    error('MATLAB:smoothdata:SmoothingFactorWithWindow', ...
                          'SmoothingFactor cannot be specified with a window size.');
                end
                o.facteur = valeur;
            case 'degree'
                if ~isscalar(valeur) || valeur < 0 || valeur ~= fix(valeur)
                    error('MATLAB:smoothdata:DegreeInvalid', ...
                          'Degree must be a nonnegative integer.');
                end
                o.degre = valeur;
                degreDonne = true;
            case 'datavariables', o.variables = valeur;
            case 'replacevalues', o.remplacer = valeur;
            otherwise
                error('MATLAB:smoothdata:InvalidOption', 'Unknown option ''%s''.', mot);
        end
    end
    if degreDonne && ~strcmp(o.methode, 'sgolay')
        error('MATLAB:smoothdata:DegreeNoSgolay', ...
              'Degree applies only to the "sgolay" method.');
    end
    f = o.fenetre;
    if ~isempty(f)
        if isduration(f), f = seconds(f); end
        if numel(f) > 2 || any(~isfinite(f)) || any(f < 0) || (isscalar(f) && f == 0)
            error('MATLAB:smoothdata:WindowInvalid', ...
                  ['Window must be a positive scalar or a two-element vector of ' ...
                   'nonnegative values.']);
        end
    end
    if (istable(A) || istimetable(A)) && ~isempty(dim)
        error('MATLAB:smoothdata:DimensionTable', ...
              'Dimension is not supported for tables and timetables.');
    end
end

function [x, fenetre, duree] = enNombres(x, fenetre)
% Les dates et les durées en secondes ; la fenêtre suit.
    duree = isdatetime(x) || isduration(x);
    if duree ~= isduration(fenetre) && ~isempty(fenetre)
        error('MATLAB:smoothdata:WindowClass', ...
              ['Window must be a duration when the sample points are dates or durations, ' ...
               'and numeric otherwise.']);
    end
    if isdatetime(x)
        % Un écart de dates est juste à quelques microsecondes près : sans
        % l'arrondi, un point au bord d'une fenêtre serait dedans ou dehors
        % au hasard.
        x = seconds(round(seconds(x - x(1)), 4));
    end
    if duree, x = seconds(x); end
    if isduration(fenetre), fenetre = seconds(fenetre); end
    x = double(x);
    fenetre = double(fenetre);
end

function largeur = deduire(Y, facteur)
% La fenêtre dont la moyenne glissante coupe là où finit la part 1-FACTEUR de
% l'énergie. Une moyenne de N points coupe, à -3 dB, à la fréquence
% 0.442947/sqrt(N^2-1).
    n = size(Y, 1);
    Y = Y - mean(Y, 1, 'omitnan');
    Y(~isfinite(Y)) = 0;
    m = floor(n / 2);
    E = sum(abs(fft(double(Y))) .^ 2, 2);
    E = E(2:m+1);
    % La fréquence de Nyquist n'a pas de jumelle négative.
    if m > 0 && mod(n, 2) == 0, E(end) = E(end) / 2; end
    if m == 0 || sum(E) == 0
        largeur = 1;
        return
    end
    k = find(cumsum(E) >= (1 - facteur) * sum(E), 1);
    f = k / n;
    largeur = min(n, max(1, round(sqrt(0.196202 + f ^ 2) / f)));
end

function B = lisser(Y, x, fenetre, o)
    n = numel(x);
    regression = any(strcmp(o.methode, {'lowess', 'loess', 'rlowess', 'rloess', 'sgolay'}));
    [premier, dernier] = bornes(x, fenetre, regression);
    largeur = max(dernier - premier) + 1;
    if strcmp(o.methode, 'sgolay') && o.degre >= largeur
        error('MATLAB:smoothdata:DegreeTooLarge', ...
              'Degree must be less than the window size.');
    end
    B = Y;
    bloc = max(1, floor(1e6 / largeur));
    for j = 1:size(Y, 2)
        y = Y(:, j);
        poids = [];
        if o.methode(1) == 'r', tours = 5; else, tours = 0; end
        for tour = 0:tours
            r = y;
            for debut = 1:bloc:n
                i = debut:min(n, debut + bloc - 1);
                r(i) = fenetres(y, x, i, premier(i), dernier(i), largeur, fenetre, poids, o);
            end
            if tour == tours, break, end
            % Poids bicarrés : un point loin de la courbe ne compte plus.
            ecart = abs(y - r);
            mad = median(ecart, 'omitnan');
            if ~(mad > 0), break, end
            poids = (1 - (ecart / (6 * mad)) .^ 2) .^ 2;
            poids(ecart >= 6 * mad) = 0;
        end
        B(:, j) = r;
    end
end

function r = fenetres(y, x, i, premier, dernier, largeur, fenetre, poids, o)
% Une colonne par point : sa fenêtre, complétée par des cases sans effet.
    ou = (0:largeur-1)' + premier(:)';
    hors = ou > dernier(:)';
    ou(hors) = 1;
    Y = reshape(y(ou), size(ou));
    vides = isnan(Y);
    gates = any(vides & ~hors, 1);
    exclus = hors | vides;
    nombre = sum(~exclus, 1);
    d = reshape(x(ou), size(ou)) - reshape(x(i), 1, []);
    switch o.methode
        case 'movmean'
            Y(exclus) = 0;
            r = sum(Y, 1) ./ nombre;
        case 'movmedian'
            Y(exclus) = NaN;
            r = median(Y, 1, 'omitnan');
        case 'gaussian'
            P = exp(-0.5 * (d / (sum(fenetre) / 5)) .^ 2);
            P(exclus) = 0;
            Y(exclus) = 0;
            r = sum(P .* Y, 1) ./ sum(P, 1);
        otherwise
            d(exclus) = 0;
            Y(exclus) = 0;
            echelle = max(abs(d), [], 1);
            echelle(echelle == 0) = 1;
            d = d ./ echelle;
            degre = o.degre;
            P = double(~exclus);
            if ~strcmp(o.methode, 'sgolay')
                degre = 1 + any(strcmp(o.methode, {'loess', 'rloess'}));
                P = P .* (1 - abs(d) .^ 3) .^ 3;
            end
            P(exclus) = 0;
            if ~isempty(poids)
                % Une fenêtre dont tous les points seraient écartés les garde.
                Q = P .* reshape(poids(ou), size(ou));
                restent = any(Q > 0, 1);
                P(:, restent) = Q(:, restent);
            end
            r = regression(d, Y, P, degre);
    end
    r(nombre == 0) = NaN;
    if o.garderNaN, r(gates) = NaN; end
    r = r(:);
end

function r = regression(d, Y, P, degre)
% La valeur en 0 du polynôme ajusté à chaque colonne.
    m = size(d, 2);
    r = zeros(1, m, 'like', Y);
    faits = false(1, m);
    if degre == 0
        r = sum(P .* Y, 1) ./ sum(P, 1);
        faits = sum(P, 1) > 0;
    elseif degre <= 2
        s0 = sum(P, 1);
        s1 = sum(P .* d, 1);
        s2 = sum(P .* d .^ 2, 1);
        t0 = sum(P .* Y, 1);
        t1 = sum(P .* d .* Y, 1);
        if degre == 1
            det = s0 .* s2 - s1 .^ 2;
            r = (s2 .* t0 - s1 .* t1) ./ det;
            faits = det > 1e-8 * s0 .^ 2;
        else
            s3 = sum(P .* d .^ 3, 1);
            s4 = sum(P .* d .^ 4, 1);
            t2 = sum(P .* d .^ 2 .* Y, 1);
            a = s2 .* s4 - s3 .^ 2;
            b = s2 .* s3 - s1 .* s4;
            c = s1 .* s3 - s2 .^ 2;
            det = s0 .* a + s1 .* b + s2 .* c;
            r = (a .* t0 + b .* t1 + c .* t2) ./ det;
            faits = det > 1e-6 * s0 .^ 3;
        end
    end
    for k = find(~faits)
        % Trop peu de points pour ce degré, ou un degré élevé : moindres
        % carrés directs, en baissant le degré s'il le faut.
        utiles = P(:, k) > 0;
        if ~any(utiles), r(k) = NaN; continue, end
        racine = sqrt(P(utiles, k));
        V = d(utiles, k) .^ (0:min(degre, sum(utiles) - 1));
        c = (racine .* V) \ (racine .* Y(utiles, k));
        r(k) = c(1);
    end
end

function [premier, dernier] = bornes(x, fenetre, decaler)
% Les points de chaque fenêtre. Une largeur seule se centre, le bord de
% gauche compris, celui de droite exclu ; [AVANT APRES] compte ses deux
% bords. Pour une régression, la fenêtre se décale aux extrémités.
    n = numel(x);
    centree = isscalar(fenetre);
    if centree, fenetre = [fenetre fenetre] / 2; end
    bas = x - fenetre(1);
    haut = x + fenetre(2);
    ouvertDroite = repmat(centree, n, 1);
    ouvertGauche = false(n, 1);
    if decaler
        gauche = bas < x(1);
        bas(gauche) = x(1);
        haut(gauche) = x(1) + sum(fenetre);
        droite = haut > x(n) & ~gauche;
        haut(droite) = x(n);
        bas(droite) = x(n) - sum(fenetre);
        ouvertDroite(droite) = false;
        ouvertGauche(droite) = centree;
    end
    premier = zeros(n, 1);
    dernier = zeros(n, 1);
    a = 1;
    b = 1;
    for k = 1:n
        while a < n && (x(a) < bas(k) || (ouvertGauche(k) && x(a) <= bas(k))), a = a + 1; end
        while b < n && (x(b+1) < haut(k) || (~ouvertDroite(k) && x(b+1) <= haut(k)))
            b = b + 1;
        end
        premier(k) = min(a, k);
        dernier(k) = max(b, k);
    end
end

function [T, fenetre] = lisserTable(T, o)
    noms = T.Properties.VariableNames;
    if istimetable(T) && isempty(o.points), o.points = T.Properties.RowTimes; end
    if ischar(o.points) || isstring(o.points)
        abscisse = char(o.points);
        o.points = T.(abscisse);
    else
        abscisse = '';
    end
    if isempty(o.variables)
        choix = setdiff(noms, {abscisse}, 'stable');
    elseif isa(o.variables, 'function_handle')
        choix = noms(cellfun(@(c) o.variables(T.(c)), noms));
    elseif isnumeric(o.variables) || islogical(o.variables)
        choix = noms(o.variables);
    else
        choix = cellstr(o.variables);
    end
    options = {o.methode};
    if ~isempty(o.fenetre)
        options{end+1} = o.fenetre;
    else
        % Une seule fenêtre, déduite de toutes les variables.
        donnees = cellfun(@(c) double(T.(c)), choix, 'UniformOutput', false);
        donnees = [donnees{:}];
        supplement = {};
        if ~isempty(o.points), supplement = {'SamplePoints', o.points}; end
        if strcmp(o.methode, 'sgolay'), supplement(end+1:end+2) = {'Degree', o.degre}; end
        [~, options{2}] = smoothdata(donnees, 1, o.methode, supplement{:}, ...
                                     'SmoothingFactor', o.facteur);
    end
    fenetre = options{2};
    if ~isempty(o.points), options(end+1:end+2) = {'SamplePoints', o.points}; end
    if strcmp(o.methode, 'sgolay'), options(end+1:end+2) = {'Degree', o.degre}; end
    if o.garderNaN, options{end+1} = 'includenan'; end
    for k = 1:numel(choix)
        v = T.(choix{k});
        if ~isnumeric(v) && ~islogical(v)
            error('MATLAB:smoothdata:NonNumericTableVar', ...
                  'Table variable ''%s'' is not numeric. Use ''DataVariables''.', choix{k});
        end
        v = smoothdata(v, 1, options{:});
        if o.remplacer
            T.(choix{k}) = v;
        else
            T.([choix{k} '_smoothed']) = v;
        end
    end
end
