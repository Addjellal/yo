function suite = decouvrir(genre, cible, varargin)
%DECOUVRIR Les tests d'une classe, d'un fichier, d'un dossier ou d'un nom.
%   SUITE = matlab.unittest.internal.decouvrir(GENRE, CIBLE, options...)
%   rend un tableau de matlab.unittest.Test. GENRE vaut 'classe' (un nom
%   ou une métaclasse), 'fichier', 'dossier', 'nom' (« Classe » ou
%   « Classe/methode ») ou 'auto' (ce que reçoit runtests : un dossier, un
%   fichier, un nom, ou une cellule de ceux-là). Les options Name=,
%   ProcedureName=, Tag=, BaseFolder=, ParameterProperty= et
%   ParameterName= filtrent ; IncludeSubfolders= (ou IncludingSubfolders=)
%   descend dans les sous-dossiers ; InvalidFileFoundAction= ('warn' ou
%   'error') dit ce que devient un fichier de tests écrits en fonctions,
%   trouvé dans un dossier, dont la fonction principale échoue.
%
%   Une classe de test dérive de matlab.unittest.TestCase ; un script de
%   test, dans un dossier, a un nom qui commence ou finit par « test », et
%   compte un test par section « %% ». Un fichier de tests écrits en
%   fonctions appelle functiontests.
%
%   Exemple :
%      s = matlab.unittest.internal.decouvrir('classe', 'matlab.unittest.TestCase');
%      isempty(s)    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTSUITE, RUNTESTS, TESTSUITE.
    [sousDossiers, filtres, invalide] = lireOptions(varargin);
    % Les dossiers ajoutés au chemin pour trouver les classes en sont ôtés
    % à la fin : le lanceur les y remet le temps de lancer leurs tests.
    global matlibreDossiersAjoutes
    ajoutesAvant = matlibreDossiersAjoutes;
    matlibreDossiersAjoutes = {};
    retablir = onCleanup(@() oterDossiers(ajoutesAvant)); %#ok<NASGU>
    switch genre
        case 'classe'
            if isstruct(cible) && isfield(cible, 'Name')
                cible = cible.Name;
            end
            suite = depuisClasse(char(cible), true);
        case 'fichier'
            suite = depuisFichier(char(cible), true);
        case 'dossier'
            suite = depuisDossier(char(cible), sousDossiers, invalide);
        case 'nom'
            suite = depuisNom(char(cible));
        otherwise
            if ischar(cible)
                cible = {cible};
            end
            cible = cellstr(cible);
            suite = matlab.unittest.Test.empty(1, 0);
            for k = 1:numel(cible)
                suite = [suite, depuisCible(cible{k}, sousDossiers, invalide)]; %#ok<AGROW>
            end
    end
    suite = matlab.unittest.internal.filtrer(suite, filtres);
end

function oterDossiers(ajoutesAvant)
    global matlibreDossiersAjoutes
    for k = 1:numel(matlibreDossiersAjoutes)
        rmpath(matlibreDossiersAjoutes{k});
    end
    matlibreDossiersAjoutes = ajoutesAvant;
end

function d = absolu(d)
% Un dossier absolu, sans séparateur final ni composant « . » : le
% lanceur change de dossier courant, et les dossiers « + » se lisent sur
% le dernier composant — « t/+p/ », comme l'écrit la complétion du
% terminal, ou « t/+p/. » valent « t/+p ».
    if isempty(d) || strcmp(d, '.')
        d = pwd;
    elseif ~(d(1) == '/' || d(1) == '\' || (numel(d) > 1 && d(2) == ':'))
        d = fullfile(pwd, d);
    end
    precedent = '';
    while ~strcmp(precedent, d)
        precedent = d;
        d = strrep(strrep(d, '/./', '/'), '\.\', '\');
        if numel(d) >= 2 && d(end) == '.' && any(d(end - 1) == '/\')
            d = d(1:end - 1);
        end
        % Le séparateur final, sauf celui d'une racine (« / », « C:\ »).
        while numel(d) > 1 && any(d(end) == '/\') && ~(numel(d) == 3 && d(2) == ':')
            d = d(1:end - 1);
        end
    end
end

function ajouterDossier(dossier)
% Ajoute DOSSIER au chemin s'il n'y est pas, et le note pour l'en ôter.
    global matlibreDossiersAjoutes
    if ~any(strcmp(strsplit(path, pathsep), dossier))
        addpath(dossier);
        matlibreDossiersAjoutes{end + 1} = dossier;
    end
end

function [sousDossiers, filtres, invalide] = lireOptions(options)
    sousDossiers = false;
    filtres = {};
    invalide = 'warn';
    if mod(numel(options), 2) ~= 0
        error('MATLAB:InputParser:ParamMissingValue', 'Name-value arguments must come in pairs.');
    end
    for k = 1:2:numel(options)
        nom = char(options{k});
        switch lower(nom)
            case {'includesubfolders', 'includingsubfolders'}
                sousDossiers = logical(options{k + 1});
            case {'name', 'procedurename', 'tag', 'basefolder', 'parameterproperty', ...
                  'parametername'}
                filtres = [filtres, options(k:k + 1)]; %#ok<AGROW>
            case 'invalidfilefoundaction'
                % « "warn" (default) | "error" » : ce que devient un
                % fichier de test que le cadre ne sait pas lancer, dans un
                % dossier.
                invalide = lower(char(options{k + 1}));
                if ~any(strcmp(invalide, {'warn', 'error'}))
                    error('MatLibre:unittest:actionInvalide', ...
                          'InvalidFileFoundAction must be "warn" or "error".');
                end
            otherwise
                error('MatLibre:unittest:optionNonPrise', ...
                      'MatLibre does not support the ''%s'' option of the test framework.', nom);
        end
    end
end

function suite = depuisCible(c, sousDossiers, invalide)
% Ce que reçoit runtests : un dossier, un fichier, « Classe/methode », un
% nom de classe ou de script.
    if isfolder(c)
        suite = depuisDossier(c, sousDossiers, invalide);
    elseif numel(c) > 2 && strcmpi(c(end - 1:end), '.m') && isfile(c)
        suite = depuisFichier(c, true);
    elseif contains(c, '/') && ~isempty(strtok(c, '/[')) && ...
            ~isempty(matlibre_methodesTest(strtok(c, '/[')))
        suite = depuisNom(c);
    elseif contains(c, '/') && isvarname(strtok(c, '/')) && isfile(which(strtok(c, '/')))
        % « monTest/testUn » : un test d'un fichier de fonctions, ou la
        % section d'un script.
        suite = nommes(depuisFichier(which(strtok(c, '/')), true), c);
    elseif contains(c, '/') || contains(c, filesep)
        error('MatLibre:unittest:testInconnu', ...
              'Unable to find a test named ''%s'': it is not a folder, a file or a class.', c);
    else
        info = matlibre_methodesTest(c);
        if ~isempty(info)
            suite = depuisClasse(c, true);
            return;
        end
        chemin = which(c);
        if isempty(chemin) || ~isfile(chemin)
            error('MatLibre:unittest:testInconnu', ...
                  'Unable to find a test named ''%s'': it is not a folder, a file or a class.', c);
        end
        suite = depuisFichier(chemin, true);
    end
end

function suite = depuisClasse(nom, exiger)
    suite = matlab.unittest.Test.empty(1, 0);
    info = matlibre_methodesTest(nom);
    if isempty(info) || ~info.EstTestCase
        if exiger && ~strcmp(nom, 'matlab.unittest.TestCase')
            error('MatLibre:unittest:pasUneClasseDeTest', ...
                  'The class ''%s'' is not a matlab.unittest.TestCase.', nom);
        end
        return;
    end
    if info.Abstraite
        return;
    end
    % Pour une classe d'espace de noms, le dossier de base est le parent du
    % premier dossier « + » (page TestSuite.fromFile).
    dossier = absolu(fileparts(info.Fichier));
    [parent, feuille] = fileparts(dossier);
    while ~isempty(feuille) && any(feuille(1) == '+@')
        dossier = parent;
        [parent, feuille] = fileparts(dossier);
    end
    for k = 1:numel(info.Test)
        variantes = matlab.unittest.internal.parametrer(nom, info.Test{k});
        for v = 1:numel(variantes)
            separateur = '/';
            if ~isempty(variantes(v).CleClasse)
                separateur = '';
            end
            complement = struct('CleClasse', variantes(v).CleClasse);
            complement.Parameterization = variantes(v).Parametres;
            suite(end + 1) = matlab.unittest.Test([nom separateur variantes(v).Nom], ...
                                                  info.Test{k}, nom, dossier, info.Tags{k}, ...
                                                  info.Fichier, complement); %#ok<AGROW>
        end
    end
    suite = parClasse(suite);
end

function suite = parClasse(suite)
% Les tests d'un même jeu de ClassSetupParameter se suivent, puis ceux du
% suivant : TestClassSetup n'a lieu qu'une fois pour chacun.
    cles = unique(arrayfun(@(t) t.CleClasse, suite, 'UniformOutput', false), 'stable');
    if numel(cles) < 2
        return;
    end
    rangee = matlab.unittest.Test.empty(1, 0);
    for c = 1:numel(cles)
        rangee = [rangee, suite(arrayfun(@(t) strcmp(t.CleClasse, cles{c}), ...
                                         suite))]; %#ok<AGROW>
    end
    suite = rangee;
end

function suite = nommes(suite, nom)
% Les tests de SUITE que NOM désigne : le nom entier, ou « fichier/test »
% pour toutes les variantes d'un test à paramètres.
    garder = false(1, numel(suite));
    base = strtok(nom, '/[');
    for k = 1:numel(suite)
        garder(k) = strcmp(suite(k).Name, nom) || ...
                    strcmp([base '/' suite(k).ProcedureName], nom);
    end
    if ~any(garder)
        error('MatLibre:unittest:testInconnu', 'Unable to find a test named ''%s''.', nom);
    end
    suite = suite(garder);
end

function suite = depuisNom(nom)
    classe = strtok(nom, '/[');
    if isempty(matlibre_methodesTest(classe)) && isvarname(classe) && isfile(which(classe))
        suite = depuisFichier(which(classe), true);
    else
        suite = depuisClasse(classe, true);
    end
    if ~strcmp(classe, nom)
        suite = nommes(suite, nom);
    end
end

function suite = depuisFichier(chemin, exiger)
    suite = matlab.unittest.Test.empty(1, 0);
    [dossier, base] = fileparts(chemin);
    dossier = absolu(dossier);
    [racine, prefixe] = espaceDeNoms(dossier);
    ajouterDossier(racine);
    switch genreDeFichier(chemin, [prefixe base])
        case 'classdef'
            suite = depuisClasse([prefixe base], exiger);
        case 'script'
            suite = depuisScript(fullfile(dossier, [base '.m']), dossier, base);
        otherwise
            if appelleFunctiontests(chemin)
                suite = depuisFonctions([prefixe base], chemin);
            elseif exiger
                error('MatLibre:unittest:pasUnFichierDeTests', ...
                      ['''%s'' is a function file that does not return tests from ' ...
                       'functiontests.'], base);
            end
    end
end

function oui = appelleFunctiontests(chemin)
    oui = ~isempty(regexp(fileread(chemin), '(^|\W)functiontests\s*\(', 'once'));
end

function suite = depuisFonctions(nom, chemin)
% « a main function ... must return the test array ... using a call to the
% functiontests function » : on l'appelle.
    suite = feval(nom);
    if ~isa(suite, 'matlab.unittest.Test')
        error('MatLibre:unittest:testsEnFonctions', ...
              'The main function of ''%s'' must return the output of functiontests.', chemin);
    end
    suite = reshape(suite, 1, []);
end

function suite = depuisScript(chemin, dossier, base)
% « If the test file has explicitly defined code sections », un test par
% section, au nom tiré de son titre ; le code d'avant la première est
% celui des variables partagées. Sans section, le script est un test (page
% « Write Script-Based Unit Tests »).
    s = matlibre_sectionsScript(chemin);
    if isempty(s.Titres)
        suite = matlab.unittest.Test(base, base, '', dossier, {}, chemin);
        return;
    end
    suite = matlab.unittest.Test.empty(1, 0);
    noms = cell(1, numel(s.Titres));
    for k = 1:numel(noms)
        if isempty(s.Titres{k})
            % « MATLAB assigns a name to the test », que la page ne dit pas.
            noms{k} = sprintf('Section%d', k);
        else
            noms{k} = matlab.lang.makeValidName(s.Titres{k});
        end
    end
    noms = matlab.lang.makeUniqueStrings(noms);
    fins = [s.Debuts(2:end) - 1, s.Fonctions - 1];
    for k = 1:numel(noms)
        complement = struct('Section', [s.Debuts(1) - 1, s.Debuts(k), fins(k), s.Fonctions]);
        suite(end + 1) = matlab.unittest.Test([base '/' noms{k}], noms{k}, '', dossier, {}, ...
                                              chemin, complement); %#ok<AGROW>
    end
end

function [racine, prefixe] = espaceDeNoms(dossier)
% Un dossier d'espace de noms (« t/+p/+q ») : ses classes se nomment
% « p.q.Classe » (PREFIXE « p.q. »), et c'est le dossier au-dessus du
% premier « + » (RACINE, « t ») qui va sur le chemin (« For test files
% defined in namespaces, the base folder is the parent of the top-level
% namespace folder »). Un dossier « @Classe » se traite de même.
    racine = dossier;
    prefixe = '';
    [parent, feuille] = fileparts(racine);
    while ~isempty(feuille) && any(feuille(1) == '+@')
        if feuille(1) == '+'
            prefixe = [feuille(2:end) '.' prefixe]; %#ok<AGROW>
        end
        racine = parent;
        [parent, feuille] = fileparts(racine);
    end
end

function suite = depuisDossier(dossier, sousDossiers, invalide, paquet)
% Les tests d'un dossier ; PAQUET est le préfixe « p.q. » d'un dossier
% d'espace de noms, que IncludeSubfolders parcourt aussi. INVALIDE dit
% ce que devient un fichier de tests écrits en fonctions qui ne rend pas
% ses tests : 'warn', un avertissement par fichier, 'error', une erreur.
    if nargin < 4
        dossier = absolu(dossier);
        [racine, paquet] = espaceDeNoms(dossier);
        ajouterDossier(racine);
    end
    suite = matlab.unittest.Test.empty(1, 0);
    fichiers = dir(fullfile(dossier, '*.m'));
    noms = {};
    if ~isempty(fichiers)
        noms = sort({fichiers.name});
    end
    for k = 1:numel(noms)
        [~, base] = fileparts(noms{k});
        chemin = fullfile(dossier, noms{k});
        genre = genreDeFichier(chemin, [paquet base]);
        if strcmp(genre, 'classdef')
            info = matlibre_methodesTest([paquet base]);
            if ~isempty(info) && info.EstTestCase
                suite = [suite, depuisClasse([paquet base], false)]; %#ok<AGROW>
            end
        elseif isempty(paquet) && strcmp(genre, 'script') && nommeTest(base)
            suite = [suite, depuisFichier(chemin, false)]; %#ok<AGROW>
        elseif strcmp(genre, 'function') && nommeTest(base) && appelleFunctiontests(chemin)
            % Un fichier dont la fonction principale échoue ne passe pas en
            % silence : une intégration continue croirait ses tests réussis.
            try
                suite = [suite, depuisFonctions([paquet base], chemin)]; %#ok<AGROW>
            catch err
                texte = sprintf('Unable to get the tests of the file ''%s'': %s', chemin, ...
                                err.message);
                if strcmp(invalide, 'error')
                    error('MatLibre:unittest:testsEnFonctions', '%s', texte);
                end
                warning('MatLibre:unittest:testsEnFonctions', '%s', texte);
            end
        end
    end
    if sousDossiers
        entrees = dir(dossier);
        for k = 1:numel(entrees)
            nom = entrees(k).name;
            if ~entrees(k).isdir || any(strcmp(nom, {'.', '..', 'private'})) || ...
                    any(nom(1) == '@.')
                continue;
            end
            if nom(1) == '+'
                suite = [suite, depuisDossier(fullfile(dossier, nom), true, invalide, ...
                                              [paquet nom(2:end) '.'])]; %#ok<AGROW>
            elseif isempty(paquet)
                suite = [suite, depuisDossier(fullfile(dossier, nom), true, ...
                                              invalide)]; %#ok<AGROW>
            end
        end
    end
end

function oui = nommeTest(base)
% Un nom qui commence ou finit par « test », sans égard à la casse.
    oui = strncmpi(base, 'test', 4) || ...
          (numel(base) >= 4 && strcmpi(base(end - 3:end), 'test'));
end

function genre = genreDeFichier(chemin, nomClasse)
% « classdef », « function » ou « script ». Une classe se reconnaît par le
% cœur ; sinon, le premier mot hors commentaires (« % » et blocs « %{ %} »)
% dit une fonction.
    try
        if ~isempty(matlibre_methodesTest(nomClasse))
            genre = 'classdef';
            return;
        end
    catch
        % un fichier qui ne s'analyse pas : on le lit comme du texte
    end
    lignes = strsplit(fileread(chemin), newline);
    genre = 'script';
    blocCommentaire = 0;
    for k = 1:numel(lignes)
        l = strtrim(lignes{k});
        if strcmp(l, '%{')
            blocCommentaire = blocCommentaire + 1;
            continue;
        end
        if strcmp(l, '%}') && blocCommentaire > 0
            blocCommentaire = blocCommentaire - 1;
            continue;
        end
        if blocCommentaire > 0 || isempty(l) || l(1) == '%'
            continue;
        end
        mot = regexp(l, '^[A-Za-z]\w*', 'match', 'once');
        if any(strcmp(mot, {'classdef', 'function'}))
            genre = mot;
        end
        return;
    end
end
