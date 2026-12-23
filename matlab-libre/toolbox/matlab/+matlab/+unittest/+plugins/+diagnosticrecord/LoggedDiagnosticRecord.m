classdef LoggedDiagnosticRecord < matlab.unittest.plugins.diagnosticrecord.DiagnosticRecord
%LOGGEDDIAGNOSTICRECORD Un message de LOG gardé avec le résultat d'un test.
%   Un élément de Details.DiagnosticRecord pour un appel de LOG :
%   Verbosity est son niveau, Timestamp sa date, LoggedDiagnosticResult une
%   cellule de son texte. Les autres propriétés sont celles de
%   DiagnosticRecord.
%
%   Exemple :
%      c = 'matlab.unittest.plugins.diagnosticrecord.LoggedDiagnosticRecord';
%      isempty(feval([c '.empty'], 1, 0))    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.DIAGNOSTICRECORD.DIAGNOSTICRECORD, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Verbosity = []
        Timestamp = []
        LoggedDiagnosticResult = {}
    end
    methods
        function entree = LoggedDiagnosticRecord(e)
            if nargin == 0
                return;
            end
            entree = poserCommun(entree, e);
            entree.Verbosity = matlab.automation.Verbosity(e.Niveau);
            entree.Timestamp = e.Date;
            entree.LoggedDiagnosticResult = {strjoin(e.Texte, newline)};
        end
    end
    methods (Hidden)
        function lignes = cadreLignes(entree, niveau)
            lignes = {};
            if niveau > 0
                lignes = {cadreLigneJournal(entree)};
            end
        end
        function champs = cadreChamps(entree)
            champs = {{'Logged Diagnostic', entree.LoggedDiagnosticResult}};
        end
        function ligne = cadreLigneJournal(entree)
            % « [Terse] Diagnostic logged (2024-08-16 17:11:33): ... ».
            date = entree.Timestamp;
            date.Format = 'yyyy-MM-dd HH:mm:ss';
            ligne = sprintf('[%s] Diagnostic logged (%s): %s', char(entree.Verbosity), ...
                            char(date), entree.LoggedDiagnosticResult{1});
        end
    end
end
