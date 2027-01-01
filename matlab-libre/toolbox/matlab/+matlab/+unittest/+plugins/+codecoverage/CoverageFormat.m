classdef (Abstract) CoverageFormat < handle & matlab.mixin.Heterogeneous
%COVERAGEFORMAT Classe de base des formats de couverture.
%   Un format dit à matlab.unittest.plugins.CodeCoveragePlugin ce qu'il fait
%   de sa mesure : CoverageReport écrit un rapport HTML, CoberturaFormat un
%   fichier XML, CoverageResult la garde en mémoire. Un tableau de formats
%   les produit tous.
%
%   Exemple :
%      f = matlab.unittest.plugins.codecoverage.CoverageResult;
%      isa(f, 'matlab.unittest.plugins.codecoverage.CoverageFormat')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.CODECOVERAGEPLUGIN.
    methods (Abstract, Hidden)
        % RESULTATS est le tableau de matlab.coverage.Result de la mesure.
        cadreProduire(format, resultats)
    end
end
