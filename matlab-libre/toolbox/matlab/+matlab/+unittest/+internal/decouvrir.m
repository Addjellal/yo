function suite = decouvrir(genre, cible, varargin)
%DECOUVRIR Les tests d'une classe, d'un fichier, d'un dossier ou d'un nom.
%   SUITE = matlab.unittest.internal.decouvrir(GENRE, CIBLE, options...)
%   rend un tableau de matlab.unittest.Test. GENRE vaut 'classe' (un nom
%   ou une métaclasse), 'fichier', 'dossier', 'nom' (« Classe » ou
%   « Classe/methode ») ou 'auto' (ce que reçoit runtests : un dossier, un
%   fichier, un nom, ou une cellule de ceux-là). Les options Name=,
%   ProcedureName=, Tag= et BaseFolder= filtrent ; IncludeSubfolders=
%   (ou IncludingSubfolders=) descend dans les sous-dossiers ;
%   InvalidFileFoundAction= ('warn' ou 'error') dit ce que devient un
%   fichier de tests écrits en fonctions trouvé dans un dossier.
%
%   Une classe de test dérive de matlab.unittest.TestCase ; un script de
%   test, dans un dossier, a un nom qui commence ou finit par « test ».
%   Les tests écrits en fonctions (functiontests) ne sont pas lancés.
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
            case {'name', 'procedurename', 'tag', 'basefolder'}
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
    elseif contains(c, '/') && ~isempty(matlibre_methodesTest(strtok(c, '/')))
        suite = depuisNom(c);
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
        suite(end + 1) = matlab.unittest.Test([nom '/' info.Test{k}], info.Test{k}, nom, ...
                                              dossier, info.Tags{k}, info.Fichier); %#ok<AGROW>
    end
end

function suite = depuisNom(nom)
    morceaux = strsplit(nom, '/');
    suite = depuisClasse(morceaux{1}, true);
    if numel(morceaux) > 1
        garder = false(1, numel(suite));
        for k = 1:numel(suite)
            garder(k) = strcmp(suite(k).ProcedureName, morceaux{2});
        end
        if ~any(garder)
            error('MatLibre:unittest:testInconnu', 'Unable to find a test named ''%s''.', nom);
        end
        suite = suite(garder);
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
            suite = matlab.unittest.Test(base, base, '', dossier, {}, fullfile(dossier, ...
                                                                               [base '.m']));
        otherwise
            if exiger
                error('MatLibre:unittest:testsEnFonctions', ...
                      ['''%s'' is a function file: MatLibre runs class-based and ' ...
                       'script-based tests, not function-based tests.'], base);
            end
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
% ce que devient un fichier de test que MatLibre ne sait pas lancer :
% 'warn', un avertissement par fichier, 'error', une erreur.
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
        elseif strcmp(genre, 'function') && nommeTest(base) && ...
                ~isempty(regexp(fileread(chemin), '(^|\W)functiontests\s*\(', 'once'))
            % Un fichier de tests écrits en fonctions (« a main function
            % ... must return the test array ... using a call to the
            % functiontests function ») : MatLibre ne sait pas le lancer.
            % Il ne passe pas en silence : un « --test » ou une
            % intégration continue croirait sinon ses tests réussis.
            texte = sprintf(['''%s'' is a function-based test file: MatLibre runs ' ...
                             'class-based and script-based tests, not function-based ' ...
                             'tests.'], chemin);
            if strcmp(invalide, 'error')
                error('MatLibre:unittest:testsEnFonctions', '%s', texte);
            end
            warning('MatLibre:unittest:testsEnFonctions', '%s', texte);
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
