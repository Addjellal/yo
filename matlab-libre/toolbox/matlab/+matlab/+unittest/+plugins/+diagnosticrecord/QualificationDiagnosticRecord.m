classdef QualificationDiagnosticRecord < matlab.unittest.plugins.diagnosticrecord.DiagnosticRecord
%QUALIFICATIONDIAGNOSTICRECORD Le diagnostic d'une qualification.
%   Un élément de Details.DiagnosticRecord pour un verifyX, assertX,
%   assumeX ou fatalAssertX : TestDiagnosticResults et
%   FrameworkDiagnosticResults, des cellules de textes, sont le diagnostic
%   donné par le test et celui du cadre ; AdditionalDiagnosticResults,
%   ceux d'onFailure (matlab.automation.diagnostics.DiagnosticResult). Les
%   autres propriétés sont celles de DiagnosticRecord.
%
%   Exemple :
%      c = 'matlab.unittest.plugins.diagnosticrecord.QualificationDiagnosticRecord';
%      isempty(feval([c '.empty'], 1, 0))    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.DIAGNOSTICRECORD.DIAGNOSTICRECORD.
    properties (SetAccess = private)
        TestDiagnosticResults = {}
        FrameworkDiagnosticResults = {}
        AdditionalDiagnosticResults = matlab.automation.diagnostics.DiagnosticResult.empty(1, 0)
    end
    properties (Hidden, SetAccess = private)
        CadreQualification = ''
        CadreLignesDuCadre = {}
        CadreTextes = {}
        CadreAjouts = {}
    end
    methods
        function entree = QualificationDiagnosticRecord(e)
            if nargin == 0
                return;
            end
            entree = poserCommun(entree, e);
            entree.CadreQualification = e.Qualification;
            entree.CadreTextes = e.Test;
            entree.CadreAjouts = e.Ajouts;
            % Une contrainte écrit elle-même « IsEqualTo failed. ».
            entree.CadreLignesDuCadre = e.Cadre;
            if ~endsWith(e.Qualification, 'That')
                if endsWith(e.Evenement, 'Passed')
                    entree.CadreLignesDuCadre = [{[e.Qualification ' passed.']}, e.Cadre];
                elseif ~isempty(e.Cadre)
                    entree.CadreLignesDuCadre = [{[e.Qualification ' failed.']}, e.Cadre];
                end
            end
            for t = e.Test
                entree.TestDiagnosticResults{end + 1} = strjoin(t{1}, newline);
            end
            if ~isempty(entree.CadreLignesDuCadre)
                entree.FrameworkDiagnosticResults = {strjoin(entree.CadreLignesDuCadre, newline)};
            end
            for a = e.Ajouts
                entree.AdditionalDiagnosticResults(end + 1) = ...
                    matlab.automation.diagnostics.DiagnosticResult(strjoin(a{1}, newline));
            end
        end
    end
    methods (Hidden)
        function lignes = cadreLignes(entree, niveau)
            lignes = {};
            if niveau == 0
                return;
            end
            reussie = endsWith(entree.Event, 'Passed');
            filtre = strcmp(entree.Event, 'AssumptionFailed');
            if niveau == 1
                etat = {'PASS', 'FAIL', 'FILTERED'};
                lieu = '';
                if ~isempty(entree.Stack)
                    lieu = sprintf(' in %s at %d', entree.Stack(1).name, entree.Stack(1).line);
                end
                fin = {'failed', 'passed'};
                lignes = {sprintf('%s: %s%s :: %s %s.', etat{2 - reussie + filtre}, ...
                                  entree.EventLocation, lieu, entree.CadreQualification, ...
                                  fin{1 + reussie})};
                return;
            end
            barre = repmat('=', 1, 80);
            if filtre && niveau < 4
                % « SampleTest/test was filtered. » : la page d'onFailure et
                % celle d'Assumable n'écrivent que le diagnostic du test.
                if entree.EventScope == matlab.unittest.Scope.TestClass
                    lignes = {sprintf('All tests in %s were filtered.', entree.EventLocation)};
                else
                    lignes = {sprintf('%s was filtered.', entree.EventLocation)};
                end
                for t = entree.CadreTextes
                    lignes = [lignes, {['    Test Diagnostic: ' t{1}{1}]}, ...
                              matlab.unittest.internal.marge(t{1}(2:end), 8)]; %#ok<AGROW>
                end
                lignes = [{barre}, lignes, ...
                          matlab.unittest.internal.blocs('Additional Diagnostic:', ...
                                                         entree.CadreAjouts), {barre}];
                return;
            end
            mot = regexprep(entree.Event, '(Passed|Failed)$', '');
            if strcmp(mot, 'FatalAssertion')
                mot = 'Fatal assertion';
            end
            fin = {'failed', 'passed'};
            lignes = [{barre, sprintf('%s %s in %s.', mot, fin{1 + reussie}, ...
                                      entree.EventLocation)}, cadreDetails(entree), {barre}];
        end
        function champs = cadreChamps(entree)
            champs = {};
            for t = entree.CadreTextes
                champs{end + 1} = {'Test Diagnostic', t{1}}; %#ok<AGROW>
            end
            champs{end + 1} = {'Framework Diagnostic', entree.CadreLignesDuCadre};
            for t = entree.CadreAjouts
                champs{end + 1} = {'Additional Diagnostic', t{1}}; %#ok<AGROW>
            end
            champs{end + 1} = {'Stack', entree.CadrePile};
        end
        function lignes = cadreDetails(entree)
            % Les blocs « Test Diagnostic », « Framework Diagnostic »,
            % « Additional Diagnostic » et « Stack Information ».
            b = @matlab.unittest.internal.blocs;
            lignes = [b('Test Diagnostic:', entree.CadreTextes), ...
                      b('Framework Diagnostic:', {entree.CadreLignesDuCadre}), ...
                      b('Additional Diagnostic:', entree.CadreAjouts), ...
                      b('Stack Information:', {entree.CadrePile})];
        end
    end
end
