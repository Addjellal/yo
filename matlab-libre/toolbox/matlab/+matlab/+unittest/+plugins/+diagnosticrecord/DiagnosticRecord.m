classdef (Abstract) DiagnosticRecord < handle & matlab.mixin.Heterogeneous
%DIAGNOSTICRECORD Un diagnostic gardé avec le résultat d'un test.
%   Le lanceur de RUNTESTS en range un tableau dans
%   RESULTATS(k).Details.DiagnosticRecord : un par échec, erreur ou message
%   de LOG. Event est le nom de l'événement ('VerificationFailed',
%   'ExceptionThrown', 'DiagnosticLogged'...), EventLocation ce qui
%   tournait, EventScope sa portée (matlab.unittest.Scope), Stack la pile
%   des appels et Report tout le diagnostic, tel qu'il s'écrit.
%   selectFailed, selectPassed, selectIncomplete et selectLogged gardent,
%   d'un tableau, les échecs, les réussites, les tests arrêtés ou filtrés,
%   et les messages.
%
%   Exemple :
%      r = runtests('matlab.unittest.TestCase');
%      isempty(r)    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.DIAGNOSTICSRECORDINGPLUGIN, RUNTESTS.
    properties (SetAccess = protected)
        Event = ''
        EventScope = matlab.unittest.Scope.TestMethod
        EventLocation = ''
        Stack = struct('file', {}, 'name', {}, 'line', {})
    end
    properties (Dependent, SetAccess = private)
        Report
    end
    properties (Hidden)
        % Le niveau de détail de Report.
        CadreDetail = 3
        CadrePile = {}
    end
    methods
        function r = get.Report(entree)
            r = strjoin(cadreLignes(entree, entree.CadreDetail), newline);
        end
    end
    methods (Sealed)
        function entrees = selectFailed(entrees)
            entrees = garder(entrees, {'VerificationFailed', 'AssertionFailed', ...
                                       'FatalAssertionFailed', 'ExceptionThrown'});
        end
        function entrees = selectPassed(entrees)
            entrees = garder(entrees, {'VerificationPassed', 'AssertionPassed', ...
                                       'FatalAssertionPassed', 'AssumptionPassed'});
        end
        function entrees = selectIncomplete(entrees)
            entrees = garder(entrees, {'AssertionFailed', 'FatalAssertionFailed', ...
                                       'AssumptionFailed', 'ExceptionThrown'});
        end
        function entrees = selectLogged(entrees)
            entrees = garder(entrees, {'DiagnosticLogged'});
        end
    end
    methods (Abstract, Hidden)
        % Le diagnostic tel qu'il s'écrit, et ses parties : une cellule de
        % {titre, lignes}.
        lignes = cadreLignes(entree, niveau)
        champs = cadreChamps(entree)
    end
    methods (Access = protected)
        function entree = poserCommun(entree, e)
            entree.Event = e.Evenement;
            entree.EventScope = matlab.unittest.Scope(e.Portee);
            entree.EventLocation = e.Lieu;
            if isfield(e, 'Pile')
                entree.Stack = e.Pile{1};
                entree.CadrePile = e.Pile{2};
            end
        end
    end
end

function entrees = garder(entrees, evenements)
    choix = false(1, numel(entrees));
    for k = 1:numel(entrees)
        choix(k) = any(strcmp(entrees(k).Event, evenements));
    end
    entrees = entrees(choix);
end
