function [b, marque] = fillmissing(a, methode, varargin)
%FILLMISSING Comble les valeurs manquantes.
%   B = FILLMISSING(A,METHODE) remplace les valeurs manquantes de A,
%   celles que reconnaît ISMISSING. 'constant', 'previous', 'next' et
%   'nearest' valent pour tous les types ; les autres méthodes, pour les
%   nombres, les dates et les durées.
%
%   METHODE vaut :
%      'constant'   remplace par la valeur donnée en troisième argument
%      'previous'   reprend la dernière valeur connue
%      'next'       prend la prochaine valeur connue
%      'nearest'    prend la plus proche des deux
%      'linear'     interpole entre les deux voisines connues
%      'spline'     interpole par une spline cubique
%      'pchip'      interpole en préservant la monotonie
%      'movmean'    moyenne mobile de la fenêtre donnée
%      'movmedian'  médiane mobile de la fenêtre donnée
%
%   B = FILLMISSING(A,'constant',V) donne la constante ; V peut porter
%   une valeur par colonne.
%   B = FILLMISSING(A,'movmean',K) donne la largeur de fenêtre.
%   B = FILLMISSING(...,'EndValues',E) dit quoi faire des trous en bout,
%   là où l'interpolation n'a pas de voisin des deux côtés : 'extrap'
%   (défaut) les comble par la méthode elle-même ; 'previous', 'next',
%   'nearest', 'linear', 'spline' ou 'pchip' par cette autre méthode ;
%   'none' les laisse ; une constante les comble. 'previous' n'a rien à
%   mettre avant la première valeur connue, ni 'next' après la dernière :
%   ces trous-là restent.
%
%   [B,MARQUE] = FILLMISSING(...) rend aussi les positions comblées — non
%   celles restées manquantes.
%
%   Un trou en bout n'est pas un trou comme un autre : il n'est pas
%   encadré. C'est pourquoi il a son option à lui — et pourquoi la
%   prolongation qu'on en fait est toujours une extrapolation, c'est-à-dire
%   une hypothèse, non une mesure.
%
%   Exemple :
%      fillmissing([1 NaN 3], 'linear')        % [1 2 3]
%      fillmissing([1 NaN 3], 'constant', 0)   % [1 0 3]
%      fillmissing(["a" missing "c"], 'previous')   % ["a" "a" "c"]
%      fillmissing([NaN 2 3], 'previous')      % [NaN 2 3] : rien avant
%      fillmissing([NaN 2 3], 'linear')        % [1 2 3] : prolongée
%      fillmissing([NaN 2 3], 'previous', 'EndValues', 'nearest')   % [2 2 3]
%
%   Voir aussi ISMISSING, RMMISSING, STANDARDIZEMISSING, INTERP1.
    if nargin < 2
        error('MATLAB:fillmissing:Methode', 'FILLMISSING requires a fill method.');
    end
    methode = lower(char(methode));
    parametre = [];
    k = 1;
    if ~isempty(varargin) && ~(ischar(varargin{1}) || isstring(varargin{1}))
        parametre = varargin{1};
        k = 2;
    elseif ~isempty(varargin) && (ischar(varargin{1}) || isstring(varargin{1})) ...
            && ~any(strcmpi(char(varargin{1}), {'EndValues', 'DataVariables'}))
        parametre = varargin{1};
        k = 2;
    end
    bouts = 'extrap';
    variables = [];
    while k + 1 <= numel(varargin)
        switch lower(char(varargin{k}))
            case 'endvalues'
                bouts = varargin{k + 1};
            case 'datavariables'
                variables = varargin{k + 1};
            otherwise
                error('MATLAB:fillmissing:Option', 'Unrecognized option ''%s''.', ...
                      char(varargin{k}));
        end
        k = k + 2;
    end
    if isa(a, 'table') || isa(a, 'timetable')
        [b, marque] = comblerTable(a, methode, parametre, bouts, variables);
        return
    end
    [b, marque] = comblerTableau(a, methode, parametre, bouts);
end

function [b, marque] = comblerTable(a, methode, parametre, bouts, variables)
    b = a;
    noms = a.Properties.VariableNames;
    if isempty(variables)
        choisies = noms;
    else
        choisies = cellstr(variables);
    end
    marque = false(height(a), numel(noms));
    for k = 1:numel(noms)
        if ~any(strcmp(noms{k}, choisies))
            continue
        end
        colonne = a.(noms{k});
        constante = parametre;
        if strcmp(methode, 'constant') && iscell(parametre)
            constante = parametre{min(k, numel(parametre))};
        end
        if ~combleType(colonne, methode, constante)
            continue
        end
        [rempli, ou] = comblerTableau(colonne, methode, constante, bouts);
        b.(noms{k}) = rempli;
        marque(:, k) = ou(:);
    end
end

function tf = combleType(colonne, methode, constante)
% Une variable que la méthode ne sait pas combler reste telle quelle.
    if strcmp(methode, 'constant')
        texte = @(v) ischar(v) || isstring(v) || iscellstr(v) || iscategorical(v);
        tf = (isnumeric(colonne) && isnumeric(constante)) || ...
             (texte(colonne) && texte(constante)) || strcmp(class(colonne), class(constante));
    else
        tf = isnumeric(colonne) || isdatetime(colonne) || isduration(colonne) || ...
             any(strcmp(methode, {'previous', 'next', 'nearest'}));
    end
end

function [b, marque] = comblerTableau(a, methode, parametre, bouts)
    b = a;
    marque = ismissing(a);
    if ~any(marque(:))
        return
    end
    if ~any(strcmp(methode, {'constant', 'previous', 'next', 'nearest'})) && ~isnumeric(a)
        % Une date ou une durée s'interpole en secondes.
        if isdatetime(a)
            origine = a(find(~marque, 1));
            if isempty(origine)
                return
            end
            [x, marque] = comblerTableau(seconds(a - origine), methode, ...
                                         enSecondes(parametre), bouts);
            b = origine + seconds(x);
            b.Format = a.Format;
            return
        elseif isduration(a)
            [x, marque] = comblerTableau(seconds(a), methode, enSecondes(parametre), bouts);
            b = seconds(x);
            b.Format = a.Format;
            return
        end
        error('MATLAB:fillmissing:InterpolationInvalidTypeForMethod', ...
              'Method ''%s'' requires numeric, datetime, or duration data.', methode);
    end
    marqueAvant = marque;
    % Une matrice se comble colonne par colonne : c'est la première
    % dimension non singleton, comme pour toutes les réductions.
    if isvector(b)
        b = comblerVecteur(b, methode, parametre, bouts);
    else
        for c = 1:size(b, 2)
            b(:, c) = comblerVecteur(b(:, c), methode, ...
                                     valeurColonne(parametre, c), bouts);
        end
    end
    % Seules les positions effectivement comblées sont marquées.
    marque = marqueAvant & ~ismissing(b);
end

function x = enSecondes(x)
    if isduration(x)
        x = seconds(x);
    end
end

function v = valeurColonne(parametre, c)
    if ~ischar(parametre) && ~isscalar(parametre) && numel(parametre) >= c
        v = parametre(c);
    else
        v = parametre;
    end
end

function v = comblerVecteur(v, methode, parametre, bouts)
    forme = size(v);
    v = v(:);
    manquants = ismissing(v);
    if ~any(manquants)
        v = reshape(v, forme);
        return
    end
    connus = find(~manquants);
    if isempty(connus) && ~strcmp(methode, 'constant')
        v = reshape(v, forme);
        return
    end
    indices = (1:numel(v))';
    switch methode
        case 'constant'
            if isempty(parametre)
                error('MATLAB:fillmissing:Constante', ...
                      'The ''constant'' method requires a fill value.');
            end
            if iscell(v) && ~iscell(parametre)
                parametre = {char(parametre)};
            end
            v(manquants) = parametre;
            v = reshape(v, forme);
            return
        case {'previous', 'next', 'nearest'}
            % Le rang de la valeur à reprendre, quel qu'en soit le type.
            trous = find(manquants);
            if isscalar(connus)
                source = repmat(connus, size(trous));
                source((strcmp(methode, 'previous') & trous < connus) | ...
                       (strcmp(methode, 'next') & trous > connus)) = NaN;
            else
                source = interp1(connus, connus, trous, methode, NaN);
            end
            v(trous(~isnan(source))) = v(source(~isnan(source)));
        case {'linear', 'spline', 'pchip'}
            if isscalar(connus)
                % Une seule valeur connue : aucune pente n'est définie, on
                % la répète plutôt que de rendre des NaN.
                v(manquants) = v(connus);
                v = reshape(v, forme);
                return
            end
            v(manquants) = interp1(connus, v(connus), indices(manquants), methode, NaN);
        case {'movmean', 'movmedian'}
            if isempty(parametre)
                error('MATLAB:fillmissing:Fenetre', ...
                      'Moving methods require a window length.');
            end
            largeur = round(double(parametre));
            demi = floor(largeur / 2);
            for k = find(manquants)'
                debut = max(1, k - demi);
                fin = min(numel(v), k + demi);
                voisinage = v(debut:fin);
                voisinage = voisinage(~isnan(voisinage));
                if isempty(voisinage)
                    continue
                end
                if strcmp(methode, 'movmean')
                    v(k) = mean(voisinage);
                else
                    v(k) = median(voisinage);
                end
            end
            v = reshape(v, forme);
            return
        otherwise
            error('MATLAB:fillmissing:Methode', 'Unknown method: %s.', methode);
    end
    % Les bouts : ce que l'interpolation n'a pas pu encadrer. Par défaut
    % ('extrap'), la méthode elle-même les comble, comme dans MATLAB.
    restants = ismissing(v);
    if any(restants)
        if ischar(bouts) || isstring(bouts)
            bout = lower(char(bouts));
            if strcmp(bout, 'extrap')
                bout = methode;
            end
            switch bout
                case 'none'
                    % Laissés tels quels : c'est ce qu'on demande.
                case {'previous', 'next', 'nearest', 'linear', 'spline', 'pchip'}
                    v = prolonger(v, connus, indices, restants, bout);
                otherwise
                    error('MATLAB:fillmissing:Bouts', ...
                          ['EndValues must be ''extrap'', ''previous'', ''next'', ' ...
                           '''nearest'', ''linear'', ''spline'', ''pchip'', ''none'', ' ...
                           'or a scalar.']);
            end
        else
            v(restants) = bouts;
        end
    end
    v = reshape(v, forme);
end

% Comble les trous de bout, avant la première valeur connue et après la
% dernière, par METHODE : 'previous' ne prolonge que vers la fin, 'next'
% que vers le début ; les interpolations extrapolent.
function v = prolonger(v, connus, indices, restants, methode)
    premier = connus(1);
    dernier = connus(end);
    avant = restants & indices < premier;
    apres = restants & indices > dernier;
    if numel(connus) < 2 && any(strcmp(methode, {'linear', 'spline', 'pchip'}))
        methode = 'nearest';     % une seule valeur : aucune pente
    end
    switch methode
        case 'previous'
            v(apres) = v(dernier);
        case 'next'
            v(avant) = v(premier);
        case 'nearest'
            v(avant) = v(premier);
            v(apres) = v(dernier);
        otherwise
            bouts = avant | apres;
            v(bouts) = interp1(connus, v(connus), indices(bouts), methode, 'extrap');
    end
end
