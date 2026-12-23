function h = matlibre_filtrer_poignees(objets, varargin)
%MATLIBRE_FILTRER_POIGNEES FINDOBJ sur des objets « handle » (interne).
%   H = MATLIBRE_FILTRER_POIGNEES(OBJETS,...) n'existe pas dans MATLAB :
%   c'est ce que fait FINDOBJ quand on lui donne des objets d'une classe
%   « handle », qui n'ont pas de descendants.
%
%   Exemple :
%      l = event.listener.empty;
%      isempty(matlibre_filtrer_poignees(l))   % 1
%
%   Voir aussi FINDOBJ, ISPROP, ISMETHOD.
    if numel(varargin) >= 2 && estMot(varargin{1}, '-depth')
        varargin(1:2) = [];
    end
    garde = false(numel(objets), 1);
    for k = 1:numel(objets)
        garde(k) = isvalid(objets(k)) && satisfait(objets(k), varargin);
    end
    h = objets(garde);
    if ~isempty(h)
        h = reshape(h, [], 1);
    end
end

function r = estMot(e, mot)
    r = (ischar(e) || isstring(e)) && strcmpi(e, mot);
end

function r = satisfait(o, criteres)
%SATISFAIT Les critères : « -and » lie plus fort que « -or » et « -xor ».
    r = true;
    groupe = true;         % le « et » en cours
    attente = '';          % l'opérateur qui le relie à R
    k = 1;
    while k <= numel(criteres)
        if estMot(criteres{k}, '-and')
            k = k + 1;
            continue;
        elseif estMot(criteres{k}, '-or') || estMot(criteres{k}, '-xor')
            r = relier(r, attente, groupe);
            attente = lower(char(criteres{k}));
            groupe = true;
            k = k + 1;
            continue;
        end
        nier = estMot(criteres{k}, '-not');
        k = k + nier;
        [t, k] = critere(o, criteres, k);
        groupe = groupe && xor(t, nier);
    end
    r = relier(r, attente, groupe);
end

function r = relier(r, operateur, t)
    if isempty(operateur)
        r = t;
    elseif strcmp(operateur, '-or')
        r = r || t;
    else
        r = xor(r, t);
    end
end

function [t, k] = critere(o, c, k)
    e = c{k};
    besoin = 1;
    if iscell(e)
        t = satisfait(o, e);
        k = k + 1;
        return;
    elseif estMot(e, '-regexp')
        besoin = 2;
    elseif estMot(e, '-function')
        besoin = 1 + (k < numel(c) && ~isa(c{k + 1}, 'function_handle'));
    end
    if ~(ischar(e) || isstring(e)) || k + besoin > numel(c)
        error('MATLAB:findobj:IncorrectArgument', ...
              'Property name and value pairs must be given in pairs.');
    end
    v = c{k + 1};
    switch lower(char(e))
        case '-regexp'
            [x, t] = lire(o, v);
            t = t && (ischar(x) || isstring(x)) && ...
                ~isempty(regexp(char(x), char(c{k + 2}), 'once', 'emptymatch'));
        case '-function'
            if besoin == 1
                t = logical(v(o));
            else
                [x, t] = lire(o, v);
                f = c{k + 2};
                t = t && logical(f(x));
            end
        case '-class'
            t = strcmp(class(o), char(v));
        case '-isa'
            t = isa(o, char(v));
        case '-property'
            [~, t] = lire(o, v);
        case '-method'
            t = any(strcmp(methods(o), char(v)));
        case '-event'
            t = any(strcmp(events(o), char(v)));
        otherwise
            [x, t] = lire(o, e);
            t = t && isequal(x, v);
    end
    k = k + 1 + besoin;
end

function [x, t] = lire(o, nom)
%LIRE La valeur d'une propriété publique ; T est faux s'il n'y en a pas.
    x = [];
    t = any(strcmp(properties(o), char(nom)));
    if t
        x = o.(char(nom));
    end
end
