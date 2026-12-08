function h = findobj(varargin)
%FINDOBJ Cherche des objets graphiques par leurs propriétés.
%   H = FINDOBJ rend toutes les courbes de l'axe courant.
%
%   H = FINDOBJ('Type','line') ne rend que les courbes ; 'text' ne rend
%   que les textes.
%
%   H = FINDOBJ('Nom',VALEUR) ne garde que les objets dont la propriété
%   nommée vaut VALEUR — par exemple FINDOBJ('Color','r') ou
%   FINDOBJ('LineWidth',2). Une couleur se cherche sous toutes ses
%   formes : 'r', 'red', '#FF0000' et [1 0 0] trouvent la même courbe.
%
%   H = FINDOBJ(AX,...) cherche dans l'axe AX plutôt que dans l'axe
%   courant.
%
%   MATLAB cherche dans tout l'arbre des objets graphiques, figures
%   comprises ; MatLibre s'en tient au contenu d'un axe, qui est ce que
%   son modèle porte.
%
%   Exemples :
%      plot(1:10, 'r'); hold on; plot((1:10).^2, 'b'); hold off
%      rouges = findobj('Color', 'r');
%      set(rouges, 'LineWidth', 3);
%
%      textes = findobj('Type', 'text');
%
%   Voir aussi GCA, GCF, GET, SET, GCO, ALLCHILD.
    entrees = varargin;
    cible = [];
    if ~isempty(entrees) && ~(ischar(entrees{1}) || isstring(entrees{1}))
        cible = entrees{1};
        entrees = entrees(2:end);
    end
    if isempty(cible)
        cible = gca();
    end
    enfants = get(cible, 'Children');
    garde = true(numel(enfants), 1);
    k = 1;
    while k + 1 <= numel(entrees)
        nom = char(entrees{k});
        attendue = entrees{k + 1};
        for i = 1:numel(enfants)
            if ~garde(i)
                continue;
            end
            valeur = get(enfants(i), nom);
            garde(i) = memeValeur(valeur, attendue, nom);
        end
        k = k + 2;
    end
    h = enfants(garde);
end

function pareil = memeValeur(a, b, nom)
%MEMEVALEUR Compare une propriété lue à la valeur cherchée.
    % Une couleur se relit en triplet ; « findobj correctly matches any
    % legal property value » (page findobj de MathWorks) : 'red', 'r',
    % '#FF0000' et [1 0 0] désignent la même.
    if isnumeric(a) && numel(a) == 3 && (ischar(b) || isstring(b)) && ...
            endsWith(lower(nom), 'color')
        b = tripletCouleur(char(b));
        if isempty(b)
            pareil = false;
            return;
        end
    end
    if isnumeric(a) && numel(a) == 3 && isnumeric(b) && numel(b) == 3 && ...
            endsWith(lower(nom), 'color')
        % MatLibre range une couleur sur 8 bits par composante : à un
        % demi-niveau près, [0.85 0.55 0] retrouve la courbe posée ainsi.
        pareil = all(abs(a(:) - b(:)) <= 0.5 / 255 + 1e-12);
        return;
    end
    if (ischar(a) || isstring(a)) && (ischar(b) || isstring(b))
        pareil = strcmpi(char(a), char(b));
    elseif isnumeric(a) && isnumeric(b)
        pareil = isequal(size(a), size(b)) && all(abs(a(:) - b(:)) < 1e-12);
    else
        pareil = isequal(a, b);
    end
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
