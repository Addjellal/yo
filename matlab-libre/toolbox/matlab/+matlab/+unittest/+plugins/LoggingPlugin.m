classdef LoggingPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%LOGGINGPLUGIN Écrit les messages de LOG d'une exécution de tests.
%   P = matlab.unittest.plugins.LoggingPlugin.withVerbosity(NIVEAU) écrit
%   les messages de LOG de niveau NIVEAU (0 à 4, ou son nom) et au-dessous ;
%   withVerbosity(NIVEAU, FLUX) les écrit dans FLUX. Options : Description=
%   remplace « Diagnostic logged », HideLevel=true et HideTimestamp=true
%   ôtent le niveau et la date, NumStackFrames= écrit autant d'appels de la
%   pile, ExcludingLowerLevels=true ne garde que le niveau NIVEAU.
%
%   Exemple :
%      p = matlab.unittest.plugins.LoggingPlugin.withVerbosity("Verbose", HideLevel=true);
%      p.Description    % 'Diagnostic logged'
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.TESTCASE, MATLAB.AUTOMATION.VERBOSITY.
    properties (SetAccess = private)
        Verbosity
        Description = 'Diagnostic logged'
        HideLevel = false
        HideTimestamp = false
        NumStackFrames = 0
    end
    properties (Access = private)
        Flux
    end
    methods (Static)
        function plugin = withVerbosity(niveau, varargin)
            plugin = matlab.unittest.plugins.LoggingPlugin;
            plugin.Flux = matlab.automation.streams.ToStandardOutput;
            if mod(numel(varargin), 2) == 1
                plugin.Flux = matlab.unittest.internal.exigerFlux(varargin{1});
                varargin(1) = [];
            end
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'Description', plugin.Description, 'ExcludingLowerLevels', false, ...
                     'HideLevel', false, 'HideTimestamp', false, 'NumStackFrames', 0});
            n = matlab.unittest.internal.niveau(niveau, 0);
            niveaux = 1:n;
            if o.ExcludingLowerLevels
                niveaux = n;
            end
            plugin.Verbosity = matlab.automation.Verbosity(niveaux);
            plugin.Description = char(o.Description);
            plugin.HideLevel = logical(o.HideLevel);
            plugin.HideTimestamp = logical(o.HideTimestamp);
            plugin.NumStackFrames = double(o.NumStackFrames);
        end
    end
    methods (Hidden)
        function flux = cadreFlux(plugin)
            flux = plugin.Flux;
        end
        function cadrePreparer(plugin, session, ~)
            session.NiveauJournal = max([session.NiveauJournal, double(plugin.Verbosity)]);
        end
        function cadreEnregistrer(plugin, entree, session)
            if ~strcmp(entree.Event, 'DiagnosticLogged') || ...
                    ~any(double(entree.Verbosity) == double(plugin.Verbosity))
                return;
            end
            % « [Detailed] Diagnostic logged (2024-08-16T17:44:46): ... » : le
            % niveau, aligné à droite sur le plus long, puis la date.
            tete = {};
            if ~plugin.HideLevel
                tete{end + 1} = sprintf('%10s', ['[' char(entree.Verbosity) ']']);
            end
            if ~isempty(plugin.Description)
                tete{end + 1} = plugin.Description;
            end
            if ~plugin.HideTimestamp
                date = entree.Timestamp;
                date.Format = 'yyyy-MM-dd''T''HH:mm:ss';
                tete{end + 1} = ['(' char(date) ')'];
            end
            ligne = entree.LoggedDiagnosticResult{1};
            if ~isempty(tete)
                ligne = [strjoin(tete, ' ') ': ' ligne];
            end
            ecrire(session, plugin.Flux, '%s\n', ligne);
            pile = entree.CadrePile;
            for k = 1:min(numel(pile), plugin.NumStackFrames)
                imprimer(session, plugin.Flux, '    %s\n', pile{k});
            end
        end
    end
end
