function [textes, sontTextes] = matlibre_en_textes(v)
%MATLIBRE_EN_TEXTES Ce qu'un tableau devient dans un fichier délimité.
%   [T,S] = MATLIBRE_EN_TEXTES(V) rend une cellule de textes de la taille de
%   V, et où sont les cases qui étaient du texte, une date, une durée ou une
%   catégorie. Un nombre s'écrit avec quinze chiffres, un entier sans
%   décimales, un logique 1 ou 0.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_en_textes([1 2.5])       % {'1', '2.5'}
%
%   Voir aussi MATLIBRE_ECRIRE_TEXTE, WRITETABLE.
    if iscell(v)
        textes = cell(size(v));
        sontTextes = false(size(v));
        for k = 1:numel(v)
            x = v{k};
            if ischar(x) && (isrow(x) || isempty(x))
                textes{k} = reshape(x, 1, []);
                sontTextes(k) = true;
            elseif isempty(x) || isa(x, 'missing') || ~isscalar(x)
                textes{k} = '';
            else
                [t, s] = matlibre_en_textes(x);
                textes{k} = t{1};
                sontTextes(k) = s;
            end
        end
        return
    end
    sontTextes = true(size(v));
    if ischar(v)
        textes = cellstr(v);
        sontTextes = true(size(textes));
    elseif isnumeric(v) || islogical(v)
        sontTextes(:) = false;
        textes = cell(size(v));
        if isreal(v)
            for k = 1:numel(v)
                textes{k} = nombre(v(k));
            end
        else
            for k = 1:numel(v)
                textes{k} = num2str(v(k), 15);
            end
        end
    else
        s = string(v);
        s(ismissing(s)) = "";
        textes = cellstr(s);
    end
end

function t = nombre(x)
    if isinteger(x) || islogical(x)
        t = sprintf('%d', x);
    elseif isnan(x)
        t = 'NaN';
    elseif isinf(x)
        if x > 0, t = 'Inf'; else, t = '-Inf'; end
    elseif x == fix(x) && abs(x) < 1e15
        t = sprintf('%d', x);
    else
        t = sprintf('%.15g', x);
    end
end
