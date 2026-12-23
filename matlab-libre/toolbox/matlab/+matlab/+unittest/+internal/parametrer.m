function variantes = parametrer(nomClasse, methode)
%PARAMETRER Les variantes d'un test à paramètres.
%   V = matlab.unittest.internal.parametrer(CLASSE, METHODE) rend un
%   tableau de structures, une par combinaison de valeurs des paramètres :
%   Nom (« [c=1]/[m=a]methode(p=x) », sans la classe), CleClasse
%   (« [c=1] ») et Parametres (des matlab.unittest.parameters.Parameter,
%   ceux de TestClassSetup d'abord, puis de TestMethodSetup, puis du test).
%   Une méthode sans paramètre a une variante ; un paramètre sans valeur
%   n'en laisse aucune.
%
%   Les combinaisons suivent l'attribut ParameterCombination du bloc :
%   toutes par défaut (« exhaustive »), les valeurs prises rang par rang
%   (« sequential ») ou assez pour couvrir chaque paire (« pairwise »).
%
%   Exemple :
%      v = matlab.unittest.internal.parametrer('matlab.unittest.FunctionTestCase', 'x');
%      v.Nom    % 'x'
%
%   Voir aussi MATLAB.UNITTEST.PARAMETERS.PARAMETER, TESTSUITE.
    info = matlibre_methodesTest(nomClasse);
    desc = matlibre_parametresTest(nomClasse);
    vide = matlab.unittest.parameters.Parameter.empty(1, 0);
    variantes = struct('Nom', {}, 'CleClasse', {}, 'Parametres', {});
    classes = etendre({vide}, info.TestClassSetup, desc, {'ClassSetupParameter'});
    for c = 1:numel(classes)
        methodes = etendre(classes(c), info.TestMethodSetup, desc, ...
                           {'ClassSetupParameter', 'MethodSetupParameter'});
        for m = 1:numel(methodes)
            tests = etendre(methodes(m), {methode}, desc, ...
                            {'ClassSetupParameter', 'MethodSetupParameter', 'TestParameter'});
            for t = 1:numel(tests)
                p = tests{t};
                nc = numel(classes{c});
                nm = numel(methodes{m});
                cle = crochets(p(1:nc), '[', ']');
                variantes(end + 1) = struct('Nom', ...
                    [cle '/' crochets(p(nc + 1:nm), '[', ']') methode ...
                     crochets(p(nm + 1:end), '(', ')')], ...
                    'CleClasse', cle, 'Parametres', p); %#ok<AGROW>
            end
        end
    end
    for k = 1:numel(variantes)
        if isempty(variantes(k).CleClasse)
            variantes(k).Nom = variantes(k).Nom(2:end);
        end
    end
end

function listes = etendre(listes, methodes, desc, admis)
% Chaque liste de paramètres de LISTES, prolongée par toutes les
% combinaisons des paramètres que METHODES reçoivent et qu'elle n'a pas.
    for k = 1:numel(methodes)
        nouvelles = {};
        for l = 1:numel(listes)
            manquants = {};
            for e = desc.Entrees.(methodes{k})
                if ~any(strcmp({listes{l}.Property}, e{1}))
                    manquants{end + 1} = e{1}; %#ok<AGROW>
                end
            end
            valeurs = cell(1, numel(manquants));
            for v = 1:numel(manquants)
                rang = find(strcmp(desc.Noms, manquants{v}), 1);
                if isempty(rang) || ~any(strcmp(desc.Genres{rang}, admis))
                    error('MatLibre:unittest:parametreInconnu', ...
                          ['The input ''%s'' of the method ''%s'' is not a parameterization ' ...
                           'property that the method can use.'], manquants{v}, methodes{k});
                end
                valeurs{v} = valeursDe(manquants{v}, desc.Valeurs{rang});
            end
            rangs = combiner(cellfun(@numel, valeurs), desc.Combinaisons.(methodes{k}), ...
                             methodes{k});
            for r = 1:size(rangs, 1)
                liste = listes{l};
                for v = 1:numel(manquants)
                    liste(end + 1) = valeurs{v}(rangs(r, v)); %#ok<AGROW>
                end
                nouvelles{end + 1} = liste; %#ok<AGROW>
            end
        end
        listes = nouvelles;
    end
end

function p = valeursDe(propriete, valeur)
% Les valeurs d'une propriété de paramètres : une cellule, dont chaque
% case prend un nom, ou une structure, dont les champs les nomment.
    p = matlab.unittest.parameters.Parameter.empty(1, 0);
    if isstruct(valeur) && isscalar(valeur)
        noms = fieldnames(valeur);
        valeurs = struct2cell(valeur);
    elseif iscell(valeur)
        valeurs = valeur(:);
        noms = cell(size(valeurs));
        for k = 1:numel(valeurs)
            noms{k} = nomDeValeur(valeurs{k});
        end
        noms = distincts(noms);
    else
        error('MatLibre:unittest:parametreInvalide', ...
              ['The value of the parameterization property ''%s'' must be a cell array or ' ...
               'a scalar structure.'], propriete);
    end
    for k = 1:numel(valeurs)
        p(end + 1) = matlab.unittest.parameters.Parameter(propriete, noms{k}, ...
                                                          valeurs{k}); %#ok<AGROW>
    end
end

function nom = nomDeValeur(v)
% « 'single' » vaut single, 0 vaut 0, int16(1) int16_1, magic(3)
% 3x3_double, @false @false et une fonction anonyme function_handle (page
% « Use Parameters in Class-Based Tests »).
    if (ischar(v) && isrow(v)) || (isstring(v) && isscalar(v) && ~ismissing(v))
        nom = char(v);
    elseif isa(v, 'function_handle')
        nom = func2str(v);
        if nom(1) == '@'
            nom = 'function_handle';
        else
            nom = ['@' nom];
        end
    elseif isnumeric(v) && isscalar(v) && isreal(v)
        nom = num2str(v);
        if ~isa(v, 'double')
            nom = [class(v) '_' nom];
        end
    elseif islogical(v) && isscalar(v)
        nom = mat2str(v);
    else
        nom = [strjoin(arrayfun(@num2str, size(v), 'UniformOutput', false), 'x') '_' class(v)];
    end
end

function noms = distincts(noms)
% Deux valeurs de même nom : « _1 », « _2 » suivent, à partir de la
% deuxième.
    for k = 2:numel(noms)
        base = noms{k};
        n = 0;
        while any(strcmp(noms(1:k - 1), noms{k}))
            n = n + 1;
            noms{k} = sprintf('%s_%d', base, n);
        end
    end
end

function rangs = combiner(tailles, mode, methode)
% Une ligne par combinaison ; le dernier paramètre varie le plus vite.
    n = numel(tailles);
    if n == 0
        rangs = zeros(1, 0);
        return;
    end
    if any(tailles == 0)
        rangs = zeros(0, n);
        return;
    end
    switch lower(mode)
        case 'sequential'
            if any(tailles ~= tailles(1))
                error('MatLibre:unittest:combinaison', ...
                      ['The parameters of the method ''%s'' must have the same number of ' ...
                       'values for the ''sequential'' combination.'], methode);
            end
            rangs = repmat((1:tailles(1))', 1, n);
        case {'', 'exhaustive', 'pairwise'}
            rangs = zeros(prod(tailles), n);
            repetitions = 1;
            for k = n:-1:1
                colonne = repelem((1:tailles(k))', repetitions, 1);
                rangs(:, k) = repmat(colonne, size(rangs, 1) / numel(colonne), 1);
                repetitions = repetitions * tailles(k);
            end
            if strcmpi(mode, 'pairwise') && n > 2
                rangs = parPaires(rangs, tailles);
            end
        otherwise
            error('MatLibre:unittest:combinaison', ...
                  'MatLibre does not support the parameter combination ''%s''.', mode);
    end
end

function choisis = parPaires(rangs, tailles)
% Assez de lignes de RANGS pour que deux valeurs de deux paramètres se
% rencontrent au moins une fois ; à chaque pas, celle qui apporte le plus
% de paires neuves, la première en cas d'égalité.
    n = numel(tailles);
    paires = nchoosek(1:n, 2);
    np = size(paires, 1);
    decalage = [0; cumsum(prod(reshape(tailles(paires), np, 2), 2))];
    numeros = zeros(size(rangs, 1), np);
    for q = 1:np
        a = paires(q, 1);
        b = paires(q, 2);
        numeros(:, q) = decalage(q) + (rangs(:, a) - 1) * tailles(b) + rangs(:, b);
    end
    vues = false(decalage(end), 1);
    pris = [];
    while ~all(vues)
        apport = sum(reshape(~vues(numeros), size(numeros)), 2);
        [~, k] = max(apport);
        pris(end + 1) = k; %#ok<AGROW>
        vues(numeros(k, :)) = true;
    end
    choisis = rangs(sort(pris), :);
end

function texte = crochets(p, ouvrant, fermant)
% « [a=1,b=2] », ou rien sans paramètre.
    if isempty(p)
        texte = '';
        return;
    end
    morceaux = arrayfun(@(x) [x.Property '=' x.Name], p, 'UniformOutput', false);
    texte = [ouvrant strjoin(morceaux, ',') fermant];
end
