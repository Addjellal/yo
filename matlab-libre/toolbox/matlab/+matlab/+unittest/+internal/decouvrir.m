function suite = decouvrir(genre, cible, varargin)
%DECOUVRIR Les tests d'une classe, d'un fichier, d'un dossier ou d'un nom.
%   SUITE = matlab.unittest.internal.decouvrir(GENRE, CIBLE, options...)
%   rend un tableau de matlab.unittest.Test. GENRE vaut 'classe' (un nom
%   ou une métaclasse), 'fichier', 'dossier', 'nom' (« Classe » ou
%   « Classe/methode ») ou 'auto' (ce que reçoit runtests : un dossier, un
%   fichier, un nom, ou une cellule de ceux-là). Les options Name=,
%   ProcedureName=, Tag= et BaseFolder= filtrent ; IncludeSubfolders=
%   (ou IncludingSubfolders=) descend dans les sous-dossiers.
%
%   Une classe de test dérive de matlab.unittest.TestCase ; un script de
%   test, dans un dossier, a un nom qui commence ou finit par « test ».
%   Les tests écrits en fonctions (functiontests) ne sont pas pris.
%
%   Exemple :
%      s = matlab.unittest.internal.decouvrir('classe', 'matlab.unittest.TestCase');
%      isempty(s)    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTSUITE, RUNTESTS, TESTSUITE.
    [sousDossiers, filtres] = lireOptions(varargin);
    switch genre
        case 'classe'
            if isstruct(cible) && isfield(cible, 'Name')
                cible = cible.Name;
            end
            suite = depuisClasse(char(cible), true);
        case 'fichier'
            suite = depuisFichier(char(cible), true);
        case 'dossier'
            suite = depuisDossier(char(cible), sousDossiers);
        case 'nom'
            suite = depuisNom(char(cible));
        otherwise
            if ischar(cible)
                cible = {cible};
            end
            cible = cellstr(cible);
            suite = matlab.unittest.Test.empty(1, 0);
            for k = 1:numel(cible)
                suite = [suite, depuisCible(cible{k}, sousDossiers)]; %#ok<AGROW>
            end
    end
    suite = matlab.unittest.internal.filtrer(suite, filtres);
end

function [sousDossiers, filtres] = lireOptions(options)
    sousDossiers = false;
    filtres = {};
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
            otherwise
                error('MatLibre:unittest:optionNonPrise', ...
                      'MatLibre does not support the ''%s'' option of the test framework.', nom);
        end
    end
end

function suite = depuisCible(c, sousDossiers)
% Ce que reçoit runtests : un dossier, un fichier, « Classe/methode », un
% nom de classe ou de script.
    if isfolder(c)
        suite = depuisDossier(c, sousDossiers);
    elseif numel(c) > 2 && strcmpi(c(end - 1:end), '.m') && isfile(c)
        suite = depuisFichier(c, true);
    elseif contains(c, '/')
        suite = depuisNom(c);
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
    dossier = fileparts(info.Fichier);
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
    if isempty(dossier)
        dossier = pwd;
    end
    addpath(dossier);
    switch genreDeFichier(chemin)
        case 'classdef'
            suite = depuisClasse(base, exiger);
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

function suite = depuisDossier(dossier, sousDossiers)
    suite = matlab.unittest.Test.empty(1, 0);
    fichiers = dir(fullfile(dossier, '*.m'));
    noms = sort({fichiers.name});
    for k = 1:numel(noms)
        [~, base] = fileparts(noms{k});
        chemin = fullfile(dossier, noms{k});
        genre = genreDeFichier(chemin);
        if strcmp(genre, 'classdef')
            addpath(dossier);
            info = matlibre_methodesTest(base);
            if ~isempty(info) && info.EstTestCase
                suite = [suite, depuisClasse(base, false)]; %#ok<AGROW>
            end
        elseif strcmp(genre, 'script') && (strncmpi(base, 'test', 4) || ...
                                           (numel(base) >= 4 && strcmpi(base(end - 3:end), 'test')))
            suite = [suite, depuisFichier(chemin, false)]; %#ok<AGROW>
        end
    end
    if sousDossiers
        entrees = dir(dossier);
        for k = 1:numel(entrees)
            nom = entrees(k).name;
            if entrees(k).isdir && ~any(strcmp(nom, {'.', '..', 'private'})) && ...
                    ~any(nom(1) == '+@.')
                suite = [suite, depuisDossier(fullfile(dossier, nom), true)]; %#ok<AGROW>
            end
        end
    end
end

function genre = genreDeFichier(chemin)
% « classdef », « function » ou « script » : le premier mot hors
% commentaires.
    lignes = strsplit(fileread(chemin), newline);
    genre = 'script';
    for k = 1:numel(lignes)
        l = strtrim(lignes{k});
        if isempty(l) || l(1) == '%'
            continue;
        end
        mot = regexp(l, '^[A-Za-z]+', 'match', 'once');
        if any(strcmp(mot, {'classdef', 'function'}))
            genre = mot;
        end
        return;
    end
end
