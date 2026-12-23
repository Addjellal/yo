classdef ExceptionDiagnosticRecord < matlab.unittest.plugins.diagnosticrecord.DiagnosticRecord
%EXCEPTIONDIAGNOSTICRECORD Le diagnostic d'une erreur de test.
%   Un élément de Details.DiagnosticRecord pour une erreur que le test n'a
%   pas attrapée : Exception est le MException ;
%   AdditionalDiagnosticResults, les diagnostics d'onFailure. Les autres
%   propriétés sont celles de DiagnosticRecord.
%
%   Exemple :
%      c = 'matlab.unittest.plugins.diagnosticrecord.ExceptionDiagnosticRecord';
%      isempty(feval([c '.empty'], 1, 0))    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.DIAGNOSTICRECORD.DIAGNOSTICRECORD, MEXCEPTION.
    properties (SetAccess = private)
        Exception = []
        AdditionalDiagnosticResults = matlab.automation.diagnostics.DiagnosticResult.empty(1, 0)
    end
    properties (Hidden, SetAccess = private)
        CadreAjouts = {}
        CadreLieu = ''
    end
    methods
        function entree = ExceptionDiagnosticRecord(e)
            if nargin == 0
                return;
            end
            entree = poserCommun(entree, e);
            err = e.Exception{1};
            entree.Exception = err;
            entree.Stack = err.stack;
            entree.CadreAjouts = e.Ajouts;
            for a = e.Ajouts
                entree.AdditionalDiagnosticResults(end + 1) = ...
                    matlab.automation.diagnostics.DiagnosticResult(strjoin(a{1}, newline));
            end
            if ~isempty(err.stack)
                % Une méthode, sans fichier dans la pile, se nomme
                % « Classe/methode » d'après la classe qui la définit.
                entree.CadreLieu = err.stack(1).name;
                if isempty(err.stack(1).file)
                    for classe = e.Classes
                        trouve = matlibre_lieuMethode(classe{1}, entree.CadreLieu);
                        if ~isempty(trouve{1})
                            entree.CadreLieu = regexprep(trouve{2}, '\.(\w+)$', '/$1');
                            break;
                        end
                    end
                end
            end
        end
    end
    methods (Hidden)
        function lignes = cadreLignes(entree, niveau)
            lignes = {};
            err = entree.Exception;
            if niveau == 0
                return;
            end
            if niveau == 1
                lieu = '';
                if ~isempty(err.stack)
                    lieu = sprintf(' in %s at %d', strrep(entree.CadreLieu, '/', '.'), ...
                                   err.stack(1).line);
                end
                lignes = {sprintf('ERROR: %s%s :: %s', entree.EventLocation, lieu, ...
                                  strtok(err.message, newline))};
                return;
            end
            b = @matlab.unittest.internal.blocs;
            barre = repmat('=', 1, 80);
            lignes = [{barre, sprintf('Error occurred in %s and it did not run to completion.', ...
                                      entree.EventLocation)}, ...
                      b('Error ID:', {{['''' err.identifier '''']}}, 9), ...
                      b('Error Details:', {cadreMessage(entree)}, 14), ...
                      b('Additional Diagnostic:', entree.CadreAjouts), {barre}];
        end
        function champs = cadreChamps(entree)
            champs = {{'Error ID', {entree.Exception.identifier}}, ...
                      {'Error Details', cadreMessage(entree)}};
            for t = entree.CadreAjouts
                champs{end + 1} = {'Additional Diagnostic', t{1}}; %#ok<AGROW>
            end
        end
        function details = cadreMessage(entree)
            err = entree.Exception;
            details = {};
            if ~isempty(err.stack)
                details = {sprintf('Error using %s (line %d)', entree.CadreLieu, ...
                                   err.stack(1).line)};
            end
            details = [details, strsplit(err.message, newline, 'CollapseDelimiters', false)];
        end
    end
end
