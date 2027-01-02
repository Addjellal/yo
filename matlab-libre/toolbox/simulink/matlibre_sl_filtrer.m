function trouvees = matlibre_sl_filtrer(entrees, criteres)
%MATLIBRE_SL_FILTRER Les entrées de dictionnaire que retiennent des critères.
%   T = MATLIBRE_SL_FILTRER(ENTREES,CRITERES) rend celles du tableau de
%   SIMULINK.DATA.DICTIONARY.ENTRY que retiennent CRITERES, les arguments
%   de FIND dans une cellule : des paires 'Propriete',VALEUR ;
%   '-property',NOM ; '-class',CLASSE et '-isa',CLASSE ; '-regexp', qui
%   fait des motifs des valeurs qui suivent ; '-and', '-or', '-xor' et
%   '-not' entre eux, '-and' d'office. '-value', en tête, applique les
%   critères aux valeurs des entrées et non aux entrées.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname() '.sldd'];
%      dd = Simulink.data.dictionary.create(f);
%      s = getSection(dd, 'Design Data');
%      addEntry(s, 'K', 3);
%      numel(matlibre_sl_filtrer(find(s), {'-value', '-class', 'double'}))   % 1
%      Simulink.data.dictionary.closeAll('-discard');
%      delete(f);
%
%   Voir aussi SIMULINK.DATA.DICTIONARY.SECTION, SIMULINK.DATA.DICTIONARY.ENTRY.
    surValeur = ~isempty(criteres) && estTexte(criteres{1}) && strcmp(criteres{1}, '-value');
    if surValeur
        criteres(1) = [];
    end
    trouvees = Simulink.data.dictionary.Entry.empty(1, 0);
    for k = 1:numel(entrees)
        e = entrees(k);
        x = e;
        if surValeur
            x = getValue(e);
        end
        if ou(x, criteres, surValeur)
            trouvees(end + 1) = e; %#ok<AGROW>
        end
    end
end

% '-not' passe avant '-and', qui passe avant '-or' et '-xor' : on coupe
% d'abord la liste à ces deux-là.
function vrai = ou(x, c, surValeur)
    vrai = false;
    motif = false;
    operation = '-or';
    debut = 1;
    k = 1;
    while k <= numel(c) + 1
        fin = k > numel(c);
        if fin || (estTexte(c{k}) && any(strcmp(c{k}, {'-or', '-xor'})))
            if k == debut && ~(fin && k == 1)
                refuser('un operateur n''a rien a sa gauche ou a sa droite');
            end
            [v, motif] = et(x, c(debut:k - 1), motif, surValeur);
            if strcmp(operation, '-or')
                vrai = vrai || v;
            else
                vrai = xor(vrai, v);
            end
            if ~fin
                operation = char(c{k});
            end
            debut = k + 1;
            k = k + 1;
        else
            k = k + taille(c, k);
        end
    end
end

function [vrai, motif] = et(x, c, motif, surValeur)
    vrai = true;
    k = 1;
    while k <= numel(c)
        nier = false;
        while k <= numel(c) && any(strcmp(char(c{k}), {'-and', '-not', '-regexp'}))
            switch char(c{k})
                case '-not'
                    nier = ~nier;
                case '-regexp'
                    motif = true;
            end
            k = k + 1;
        end
        if k > numel(c)
            refuser('un critere manque a la fin');
        end
        vrai = xor(critere(x, char(c{k}), c{k + 1}, motif, surValeur), nier) && vrai;
        k = k + 2;
    end
end

function n = taille(c, k)
    if ~estTexte(c{k})
        refuser('les criteres vont par paires, un nom puis une valeur');
    end
    n = 2;
    if any(strcmp(char(c{k}), {'-and', '-not', '-regexp'}))
        n = 1;
    elseif k == numel(c)
        refuser(sprintf('''%s'' n''a pas de valeur', char(c{k})));
    end
end

function oui = critere(x, nom, v, motif, surValeur)
    switch nom
        case '-property'
            oui = porte(x, char(v));
        case '-class'
            oui = strcmp(class(x), char(v));
        case '-isa'
            oui = isa(x, char(v));
        otherwise
            if nom(1) == '-'
                refuser(sprintf('l''option ''%s'' est inconnue', nom));
            end
            oui = porte(x, nom);
            if ~oui && ~surValeur
                refuser(sprintf('une entree n''a pas de propriete ''%s''', nom));
            end
            if oui
                lue = x.(nom);
                if motif && estTexte(lue)
                    oui = ~isempty(regexp(char(lue), char(v), 'once'));
                else
                    oui = isequal(lue, v);
                end
            end
    end
end

function oui = porte(x, nom)
    oui = (isstruct(x) && isfield(x, nom)) || ...
          (isobject(x) && any(strcmp(properties(x), nom)));
end

function oui = estTexte(x)
    oui = ischar(x) || (isstring(x) && isscalar(x));
end

function refuser(pourquoi)
    error('SLDD:sldd:InvalidArguments', 'FIND(...,CRITERES) : %s.', pourquoi);
end
