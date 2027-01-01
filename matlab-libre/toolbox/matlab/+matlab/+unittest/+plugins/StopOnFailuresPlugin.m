classdef StopOnFailuresPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%STOPONFAILURESPLUGIN Met en pause au premier échec d'un test.
%   P = matlab.unittest.plugins.StopOnFailuresPlugin rend la main à
%   l'invite « K>> », dans l'espace de travail du test, à chaque
%   vérification ou assertion qui échoue et à chaque erreur que le test
%   n'attrape pas : on y lit et change ses variables. DBCONT continue,
%   DBQUIT abandonne l'exécution. IncludingAssumptionFailures=true s'arrête
%   aussi quand une hypothèse filtre un test. RUNTESTS(..., Debug=true)
%   l'ajoute. Il ne marche pas en parallèle.
%
%   Exemple :
%      p = matlab.unittest.plugins.StopOnFailuresPlugin;
%      p.IncludeAssumptionFailures    % 0
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, RUNTESTS, DBCONT, DBQUIT, DBSTOP.
    properties (SetAccess = private)
        IncludeAssumptionFailures = false
    end
    methods
        function plugin = StopOnFailuresPlugin(varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'IncludingAssumptionFailures', false});
            plugin.IncludeAssumptionFailures = logical(o.IncludingAssumptionFailures);
        end
    end
    methods
        function oui = supportsParallel(plugin) %#ok<MANU>
            % « some plugins, such as StopOnFailuresPlugin, are not well
            % suited for parallelization » : l'invite est chez l'appelant.
            oui = false;
        end
    end
    methods (Hidden)
        function cadrePreparer(plugin, session, ~) %#ok<INUSL>
            % Une erreur s'arrête à sa source, avant que le lanceur ne
            % l'attrape.
            session.ArretErreurs = true;
        end
        function cadreEnregistrer(plugin, entree, session)
            if ~endsWith(entree.Event, 'Failed') || isempty(entree.Stack) || ...
                    (strcmp(entree.Event, 'AssumptionFailed') && ...
                     ~plugin.IncludeAssumptionFailures)
                return;
            end
            finirTout(session);
            fprintf(['Test execution paused due to failure. To terminate the test run, use ' ...
                     'dbquit. To continue, use dbcont.\n']);
            matlibre_arretTest('chez', entree.CadreQualification);
        end
    end
end
