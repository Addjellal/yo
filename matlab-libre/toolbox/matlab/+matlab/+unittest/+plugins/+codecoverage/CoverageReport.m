classdef CoverageReport < matlab.unittest.plugins.codecoverage.CoverageFormat
%COVERAGEREPORT Écrit la couverture dans un rapport HTML.
%   FORMAT = matlab.unittest.plugins.codecoverage.CoverageReport se donne à
%   CodeCoveragePlugin par Producing=FORMAT : à la fin des tests, un rapport
%   s'écrit dans un dossier temporaire, dont le nom s'affiche ;
%   CoverageReport(DOSSIER) l'écrit dans DOSSIER, créé au besoin.
%   MainFile="index.html" en est la page principale : le taux de chaque
%   fichier, puis, sur une page par fichier, son texte, où se voit ce qui n'a
%   pas tourné.
%
%   Exemple :
%      dossier = tempname;
%      format = matlab.unittest.plugins.codecoverage.CoverageReport(dossier);
%      lanceur = testrunner("minimal");
%      addPlugin(lanceur, matlab.unittest.plugins.CodeCoveragePlugin.forFile( ...
%                             which('deal'), Producing=format))
%      run(lanceur, testsuite('matlab.unittest.TestCase'));
%      isfile(fullfile(dossier, 'index.html'))    % 1
%      rmdir(dossier, 's')
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.CODECOVERAGEPLUGIN, MATLAB.COVERAGE.RESULT.
    properties (Access = private)
        Dossier = ''
        MainFile = 'index.html'
    end
    methods
        function format = CoverageReport(varargin)
            if mod(nargin, 2) == 1
                dossier = varargin{1};
                varargin(1) = [];
                if ~ischar(dossier) && ~(isstring(dossier) && isscalar(dossier))
                    error('MatLibre:unittest:fichier', 'The folder name must be text.');
                end
                if ~isempty(char(dossier))
                    % Le dossier courant peut changer pendant les tests.
                    format.Dossier = matlab.unittest.internal.absolu(dossier);
                end
            end
            o = matlab.unittest.internal.optionsNommees(varargin, {'MainFile', 'index.html'});
            format.MainFile = char(o.MainFile);
        end
    end
    methods (Hidden)
        function cadreProduire(format, resultats)
            dossier = format.Dossier;
            if isempty(dossier)
                dossier = tempname;
            end
            matlab.unittest.internal.rapportCouverture(resultats, dossier, format.MainFile);
        end
    end
end
