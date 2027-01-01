classdef CoverageResult < matlab.unittest.plugins.codecoverage.CoverageFormat
%COVERAGERESULT Garde la couverture en mémoire, pour un programme.
%   FORMAT = matlab.unittest.plugins.codecoverage.CoverageResult se donne à
%   CodeCoveragePlugin par Producing=FORMAT ; après l'exécution des tests,
%   FORMAT.Result est un tableau de matlab.coverage.Result, un par fichier,
%   que coverageSummary résume.
%
%   Exemple :
%      format = matlab.unittest.plugins.codecoverage.CoverageResult;
%      isempty(format.Result)    % 1
%
%   Voir aussi MATLAB.COVERAGE.RESULT, MATLAB.UNITTEST.PLUGINS.CODECOVERAGEPLUGIN.
    properties (SetAccess = private)
        Result = matlab.coverage.Result.empty(1, 0)
    end
    methods (Hidden)
        function cadreProduire(format, resultats)
            format.Result = resultats;
        end
    end
end
