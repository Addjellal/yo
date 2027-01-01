classdef DiagnosticsRecordingPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%DIAGNOSTICSRECORDINGPLUGIN Garde les diagnostics dans les résultats.
%   P = matlab.unittest.plugins.DiagnosticsRecordingPlugin, que RUNTESTS
%   ajoute de lui-même, range dans RESULTATS(k).Details.DiagnosticRecord un
%   matlab.unittest.plugins.diagnosticrecord.DiagnosticRecord par échec, par
%   erreur et par message de LOG de niveau 1. Options :
%   IncludingPassingDiagnostics=true garde aussi les réussites,
%   LoggingLevel= est le niveau des messages de LOG (1), OutputDetail= le
%   détail de la propriété Report (3).
%
%   Exemple :
%      p = matlab.unittest.plugins.DiagnosticsRecordingPlugin;
%      p.IncludePassingDiagnostics    % 0
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.PLUGINS.DIAGNOSTICSOUTPUTPLUGIN.
    properties (SetAccess = private)
        IncludePassingDiagnostics = false
        LoggingLevel = matlab.automation.Verbosity.Terse
        OutputDetail = matlab.automation.Verbosity.Detailed
    end
    methods
        function plugin = DiagnosticsRecordingPlugin(varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'IncludingPassingDiagnostics', false, 'LoggingLevel', 1, 'OutputDetail', 3});
            plugin.IncludePassingDiagnostics = logical(o.IncludingPassingDiagnostics);
            plugin.LoggingLevel = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.LoggingLevel, 0));
            plugin.OutputDetail = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.OutputDetail, 0));
        end
    end
    methods (Hidden)
        function cadrePreparer(plugin, session, ~)
            session.VeutReussites = session.VeutReussites || plugin.IncludePassingDiagnostics;
            session.NiveauJournal = max(session.NiveauJournal, double(plugin.LoggingLevel));
            vide = matlab.unittest.plugins.diagnosticrecord.DiagnosticRecord.empty(1, 0);
            ajouterDetail(session, 1:numel(session.Suite), 'DiagnosticRecord', vide);
        end
        function cadreEnregistrer(plugin, entree, session)
            if matlab.unittest.internal.retenir(entree, true, plugin.IncludePassingDiagnostics, ...
                                                plugin.LoggingLevel)
                entree.CadreDetail = double(plugin.OutputDetail);
                ajouterDetail(session, session.Indices, 'DiagnosticRecord', entree);
            end
        end
    end
end
