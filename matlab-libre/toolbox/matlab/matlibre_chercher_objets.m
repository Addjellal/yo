function h = matlibre_chercher_objets(caches, varargin)
%MATLIBRE_CHERCHER_OBJETS Le parcours de FINDOBJ et FINDALL (interne).
%   H = MATLIBRE_CHERCHER_OBJETS(CACHES,...) n'existe pas dans MATLAB :
%   c'est le corps commun de FINDOBJ (CACHES faux) et de FINDALL (CACHES
%   vrai), qui rendent aussi les objets à poignée cachée.
%
%   Exemple :
%      f = figure('Visible', 'off');
%      numel(matlibre_chercher_objets(false, f, 'Type', 'figure'))   % 1
%      close(f)
%
%   Voir aussi FINDOBJ, FINDALL.
    entrees = varargin;
    racines = 0;
    if ~isempty(entrees) && ~(ischar(entrees{1}) || isstring(entrees{1}) || ...
                              iscell(entrees{1}))
        racines = entrees{1};
        entrees(1) = [];
    end
    profondeur = Inf;
    if numel(entrees) >= 2 && (ischar(entrees{1}) || isstring(entrees{1})) && ...
            strcmpi(entrees{1}, '-depth')
        profondeur = entrees{2};
        entrees(1:2) = [];
    elseif ~isempty(entrees) && (ischar(entrees{1}) || isstring(entrees{1})) && ...
            strcmpi(entrees{1}, 'flat')
        profondeur = 0;
        entrees(1) = [];
    end
    h = [];
    if isempty(racines)
        return;
    end
    tous = matlibre_descendants(racines, profondeur);
    if isempty(tous)
        return;
    end
    garde = false(numel(tous), 1);
    for k = 1:numel(tous)
        o = tous(k);
        if ~caches && cache(o)
            continue;
        end
        garde(k) = satisfait(o, entrees);
    end
    h = matlibre_homogeneiser(tous(garde));
end

function c = cache(o)
%CACHE Vrai si l'objet, ou sa figure, cache sa poignée.
    c = false;
    for objet = {o, ancestor(o, 'figure')}
        p = objet{1};
        if isempty(p)
            continue;
        end
        try
            v = get(p, 'HandleVisibility');
        catch
            continue;
        end
        if strcmpi(v, 'off') || (strcmpi(v, 'callback') && isempty(gcbo()))
            c = true;
            return;
        end
    end
end

function t = satisfait(o, entrees)
%SATISFAIT Évalue une suite de critères reliés par -and, -or, -xor.
    t = true;
    operateur = '-and';
    k = 1;
    premier = true;
    while k <= numel(entrees)
        e = entrees{k};
        if (ischar(e) || isstring(e)) && any(strcmpi(e, {'-and', '-or', '-xor'}))
            operateur = lower(char(e));
            k = k + 1;
            continue;
        end
        nier = false;
        if (ischar(e) || isstring(e)) && strcmpi(e, '-not')
            nier = true;
            k = k + 1;
            e = entrees{k};
        end
        if iscell(e)
            r = satisfait(o, e);
            k = k + 1;
        elseif strcmpi(e, '-property')
            r = aPropriete(o, entrees{k + 1});
            k = k + 2;
        elseif strcmpi(e, '-regexp')
            r = false;
            try
                v = get(o, char(entrees{k + 1}));
                if ischar(v) || isstring(v)
                    r = ~isempty(regexp(char(v), char(entrees{k + 2}), 'once', ...
                                         'emptymatch'));
                end
            catch
            end
            k = k + 3;
        else
            if k + 1 > numel(entrees)
                error('MATLAB:findobj:IncorrectArgument', ...
                      'Property name and value pairs must be given in pairs.');
            end
            r = false;
            try
                r = memeValeur(get(o, char(e)), entrees{k + 1}, char(e));
            catch
            end
            k = k + 2;
        end
        if nier
            r = ~r;
        end
        if premier
            t = r;
            premier = false;
        elseif strcmp(operateur, '-and')
            t = t && r;
        elseif strcmp(operateur, '-or')
            t = t || r;
        else
            t = xor(t, r);
        end
        operateur = '-and';
    end
end

function r = aPropriete(o, nom)
    try
        get(o, char(nom));
        r = true;
    catch
        r = false;
    end
end

function pareil = memeValeur(a, b, nom)
%MEMEVALEUR Compare une propriété lue à la valeur cherchée.
    % Une couleur se relit en triplet ; « findobj correctly matches any
    % legal property value » (page findobj de MathWorks) : 'red', 'r',
    % '#FF0000' et [1 0 0] désignent la même. MatLibre range une couleur
    % sur 8 bits par composante : à un demi-niveau près, [0.85 0.55 0]
    % retrouve la courbe posée ainsi.
    if endsWith(lower(nom), 'color') && isnumeric(a) && numel(a) == 3
        if ischar(b) || isstring(b)
            b = tripletCouleur(char(b));
            if isempty(b)
                pareil = false;
                return;
            end
        end
        if isnumeric(b) && numel(b) == 3
            pareil = all(abs(a(:) - b(:)) <= 0.5 / 255 + 1e-12);
            return;
        end
    end
    pareil = matlibre_propriete_egale(a, b);
end

function t = tripletCouleur(texte)
%TRIPLETCOULEUR Le triplet d'une couleur écrite en lettre, en nom ou en
%   code hexadécimal ; vide pour un mot-clé ('none', 'flat'...).
    noms = {'r', 'red', [1 0 0]; 'g', 'green', [0 1 0]; 'b', 'blue', [0 0 1]; ...
            'c', 'cyan', [0 1 1]; 'm', 'magenta', [1 0 1]; 'y', 'yellow', [1 1 0]; ...
            'k', 'black', [0 0 0]; 'w', 'white', [1 1 1]};
    texte = lower(strtrim(texte));
    t = [];
    for k = 1:size(noms, 1)
        if strcmp(texte, noms{k, 1}) || strcmp(texte, noms{k, 2})
            t = noms{k, 3};
            return;
        end
    end
    if ~(numel(texte) == 7 || numel(texte) == 4) || texte(1) ~= '#' || ...
            ~all(isstrprop(texte(2:end), 'xdigit'))
        return;
    end
    if numel(texte) == 7
        t = [hex2dec(texte(2:3)), hex2dec(texte(4:5)), hex2dec(texte(6:7))] / 255;
    else
        t = [hex2dec(texte(2)), hex2dec(texte(3)), hex2dec(texte(4))] * 17 / 255;
    end
end
