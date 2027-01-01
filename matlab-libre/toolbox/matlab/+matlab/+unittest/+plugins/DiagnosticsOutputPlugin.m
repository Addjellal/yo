classdef DiagnosticsOutputPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%DIAGNOSTICSOUTPUTPLUGIN Écrit les diagnostics d'une exécution de tests.
%   P = matlab.unittest.plugins.DiagnosticsOutputPlugin écrit, comme
%   RUNTESTS, le diagnostic de chaque échec et des messages de LOG de
%   niveau 1, puis le résumé « Failure Summary » ;
%   DiagnosticsOutputPlugin(FLUX) les écrit dans FLUX. Options :
%   ExcludingFailureDiagnostics=true tait les échecs,
%   IncludingPassingDiagnostics=true écrit aussi les réussites,
%   LoggingLevel= est le niveau des messages de LOG (1), et OutputDetail=
%   le détail de chaque diagnostic (3) : une ligne au niveau 1.
%
%   Exemple :
%      p = matlab.unittest.plugins.DiagnosticsOutputPlugin('LoggingLevel', 4);
%      double(p.LoggingLevel)    % 4
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.PLUGINS.DIAGNOSTICSRECORDINGPLUGIN.
    properties (SetAccess = private)
        ExcludeFailureDiagnostics = false
        IncludePassingDiagnostics = false
        LoggingLevel = matlab.automation.Verbosity.Terse
        OutputDetail = matlab.automation.Verbosity.Detailed
    end
    properties (Access = private)
        Flux
    end
    methods
        function plugin = DiagnosticsOutputPlugin(varargin)
            plugin.Flux = matlab.automation.streams.ToStandardOutput;
            if mod(nargin, 2) == 1
                plugin.Flux = matlab.unittest.internal.exigerFlux(varargin{1});
                varargin(1) = [];
            end
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'ExcludingFailureDiagnostics', false, 'IncludingPassingDiagnostics', ...
                     false, 'LoggingLevel', 1, 'OutputDetail', 3});
            plugin.ExcludeFailureDiagnostics = logical(o.ExcludingFailureDiagnostics);
            plugin.IncludePassingDiagnostics = logical(o.IncludingPassingDiagnostics);
            plugin.LoggingLevel = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.LoggingLevel, 0));
            plugin.OutputDetail = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.OutputDetail, 0));
        end
    end
    methods (Access = protected)
        function runSession(plugin, pluginData)
            runSession@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            s = pluginData.CadreSession;
            if ~plugin.ExcludeFailureDiagnostics && plugin.OutputDetail > 1 && ...
                    any(s.Echoue | s.Incomplet)
                ecrire(s, plugin.Flux, '%s', matlab.unittest.internal.resumeEchecs(s));
            end
        end
    end
    methods (Hidden)
        function flux = cadreFlux(plugin)
            flux = plugin.Flux;
        end
        function cadrePreparer(plugin, session, ~)
            session.VeutReussites = session.VeutReussites || plugin.IncludePassingDiagnostics;
            session.NiveauJournal = max(session.NiveauJournal, double(plugin.LoggingLevel));
        end
        function cadreEnregistrer(plugin, entree, session)
            if ~matlab.unittest.internal.retenir(entree, ~plugin.ExcludeFailureDiagnostics, ...
                                                 plugin.IncludePassingDiagnostics, ...
                                                 plugin.LoggingLevel)
                return;
            end
            lignes = cadreLignes(entree, double(plugin.OutputDetail));
            if isempty(lignes)
                return;
            end
            if plugin.OutputDetail == 1
                ecrire(session, plugin.Flux, '%s\n', lignes{1});
            else
                bloc(session, plugin.Flux, lignes);
            end
        end
    end
end
