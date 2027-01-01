classdef XMLPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%XMLPLUGIN Écrit les résultats des tests dans un fichier XML.
%   P = matlab.unittest.plugins.XMLPlugin.producingJUnitFormat(FICHIER)
%   écrit à la fin de l'exécution, au format JUnit que lisent les serveurs
%   d'intégration continue, un élément « testsuite » par classe ou par
%   fichier de tests et un « testcase » par test, avec le diagnostic de ses
%   échecs. FICHIER est remplacé s'il existe. OutputDetail=, de 0 à 4,
%   règle le détail des diagnostics (3).
%
%   Exemple :
%      nom = [tempname '.xml'];
%      lanceur = testrunner("minimal");
%      addPlugin(lanceur, matlab.unittest.plugins.XMLPlugin.producingJUnitFormat(nom))
%      r = run(lanceur, testsuite('matlab.unittest.TestCase'));
%      contains(fileread(nom), '<testsuites')    % 1
%      delete(nom)
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TAPPLUGIN, MATLAB.UNITTEST.PLUGINS.TESTREPORTPLUGIN.
    properties (SetAccess = private)
        OutputDetail = matlab.automation.Verbosity.Detailed
    end
    properties (Access = private)
        Fichier = ''
        % Pour chaque test, ses diagnostics.
        Entrees = {}
    end
    methods (Static)
        function plugin = producingJUnitFormat(fichier, varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, {'OutputDetail', 3});
            if ~(ischar(fichier) || (isstring(fichier) && isscalar(fichier))) || ...
                    isempty(char(fichier))
                error('MatLibre:unittest:fichier', 'The file name must be nonempty text.');
            end
            plugin = matlab.unittest.plugins.XMLPlugin;
            plugin.Fichier = matlab.unittest.internal.absolu(fichier);
            plugin.OutputDetail = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.OutputDetail, 0));
        end
    end
    methods (Access = protected)
        function runSession(plugin, pluginData)
            s = pluginData.CadreSession;
            try
                runSession@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            catch err
                % Une assertion fatale : le fichier dit ce qui a tourné.
                ecrire(plugin, s);
                rethrow(err);
            end
            ecrire(plugin, s);
        end
    end
    methods (Hidden)
        function donnees = cadreRapporter(plugin)
            donnees = plugin.Entrees;
        end
        function cadreReprendre(plugin, rangs, donnees)
            plugin.Entrees(rangs) = donnees;
        end
        function cadrePreparer(plugin, session, ~)
            plugin.Entrees = repmat({{}}, 1, numel(session.Suite));
        end
        function cadreEnregistrer(plugin, entree, session)
            if strcmp(entree.Event, 'DiagnosticLogged') || endsWith(entree.Event, 'Passed')
                return;
            end
            for i = session.Indices
                plugin.Entrees{i}{end + 1} = entree;
            end
        end
    end
    methods (Access = private)
        function ecrire(plugin, s)
            n = numel(s.Suite);
            resultats = s.resultats(1:n);
            erreurs = false(1, n);
            groupes = cell(1, n);
            for i = 1:n
                erreurs(i) = any(cellfun(@(e) strcmp(e.Event, 'ExceptionThrown'), ...
                                         plugin.Entrees{i}));
                groupes{i} = matlab.unittest.internal.groupe(s.Suite(i));
            end
            lignes = {'<?xml version="1.0" encoding="UTF-8" standalone="no" ?>', '<testsuites>'};
            for groupe = unique(groupes, 'stable')
                rangs = find(strcmp(groupes, groupe{1}));
                echecs = s.Echoue(rangs) & ~erreurs(rangs);
                passes = arrayfun(@(r) r.Passed, resultats(rangs));
                sautes = ~passes & ~s.Echoue(rangs);
                nom = matlab.unittest.internal.echapper(groupe{1});
                lignes{end + 1} = sprintf(['  <testsuite errors="%d" failures="%d" name="%s" ' ...
                                           'skipped="%d" tests="%d" time="%.5g">'], ...
                                          sum(erreurs(rangs)), sum(echecs), nom, sum(sautes), ...
                                          numel(rangs), sum(s.Duree(rangs))); %#ok<AGROW>
                for k = 1:numel(rangs)
                    i = rangs(k);
                    debut = sprintf('    <testcase classname="%s" name="%s" time="%.5g"', nom, ...
                                    matlab.unittest.internal.echapper( ...
                                        nomCourt(s.Suite(i).Name, groupe{1})), s.Duree(i));
                    corps = elements(plugin, plugin.Entrees{i}, sautes(k), s.Raisons{i});
                    if isempty(corps) && s.Echoue(i)
                        % L'échec est celui d'une fixation partagée, que
                        % disent les tests d'une classe d'avant.
                        texte = matlab.unittest.internal.echapper(strjoin(s.Raisons{i}, ' '));
                        corps = {sprintf('      <failure>%s</failure>', texte)};
                    end
                    if isempty(corps)
                        lignes{end + 1} = [debut '/>']; %#ok<AGROW>
                    else
                        lignes = [lignes, {[debut '>']}, corps, {'    </testcase>'}]; %#ok<AGROW>
                    end
                end
                lignes{end + 1} = '  </testsuite>'; %#ok<AGROW>
            end
            lignes{end + 1} = '</testsuites>';
            matlab.unittest.internal.ecrireTexte(plugin.Fichier, sprintf('%s\n', lignes{:}));
        end
        function corps = elements(plugin, entrees, saute, raisons)
            % Un « failure », « error » ou « skipped » par diagnostic.
            corps = {};
            for e = entrees
                lignes = cadreLignes(e{1}, double(plugin.OutputDetail));
                lignes = lignes(~cellfun(@(l) numel(l) > 40 && all(l == '='), lignes));
                texte = matlab.unittest.internal.echapper(strjoin(lignes, newline));
                switch e{1}.Event
                    case 'ExceptionThrown'
                        genre = matlab.unittest.internal.echapper(e{1}.Exception.identifier);
                        corps{end + 1} = sprintf('      <error type="%s">%s</error>', genre, ...
                                                 texte); %#ok<AGROW>
                    case 'AssumptionFailed'
                        if saute && isempty(corps)
                            corps{end + 1} = sprintf('      <skipped>%s</skipped>', ...
                                                     texte); %#ok<AGROW>
                        end
                    otherwise
                        corps{end + 1} = sprintf('      <failure type="%s">%s</failure>', ...
                                                 regexprep(e{1}.Event, 'Failed$', 'Failure'), ...
                                                 texte); %#ok<AGROW>
                end
            end
            if saute && isempty(corps)
                texte = matlab.unittest.internal.echapper(strjoin(raisons, ' '));
                corps = {sprintf('      <skipped>%s</skipped>', texte)};
            end
        end
    end
end

function nom = nomCourt(nom, groupe)
% Le nom du test sans celui de sa classe ou de son fichier.
    if strncmp(nom, [groupe '/'], numel(groupe) + 1)
        nom = nom(numel(groupe) + 2:end);
    elseif strncmp(nom, [groupe '['], numel(groupe) + 1)
        nom = nom(numel(groupe) + 1:end);
    end
end
