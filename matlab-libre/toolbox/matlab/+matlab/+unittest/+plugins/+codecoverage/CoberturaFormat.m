classdef CoberturaFormat < matlab.unittest.plugins.codecoverage.CoverageFormat
%COBERTURAFORMAT Écrit la couverture au format XML de Cobertura.
%   FORMAT = matlab.unittest.plugins.codecoverage.CoberturaFormat(FICHIER)
%   se donne à CodeCoveragePlugin par Producing=FORMAT : à la fin des tests,
%   FICHIER dit, pour les serveurs d'intégration continue, combien de fois
%   chaque ligne a tourné. Il est remplacé s'il existe.
%
%   Une ligne porte les passages de l'instruction qui y commence, de la plus
%   parcourue s'il y en a plusieurs.
%
%   Exemple :
%      nom = [tempname '.xml'];
%      format = matlab.unittest.plugins.codecoverage.CoberturaFormat(nom);
%      lanceur = testrunner("minimal");
%      addPlugin(lanceur, matlab.unittest.plugins.CodeCoveragePlugin.forFile( ...
%                             which('deal'), Producing=format))
%      run(lanceur, testsuite('matlab.unittest.TestCase'));
%      contains(fileread(nom), '<coverage')    % 1
%      delete(nom)
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.CODECOVERAGEPLUGIN, MATLAB.COVERAGE.RESULT.
    properties (Access = private)
        Fichier = ''
    end
    methods
        function format = CoberturaFormat(fichier)
            if nargin < 1 || isempty(char(fichier)) || ...
                    ~(ischar(fichier) || (isstring(fichier) && isscalar(fichier)))
                error('MatLibre:unittest:fichier', 'The file name must be nonempty text.');
            end
            format.Fichier = matlab.unittest.internal.absolu(fichier);
        end
    end
    methods (Hidden)
        function cadreProduire(format, resultats)
            matlab.unittest.internal.creerDossier(fileparts(format.Fichier));
            matlab.unittest.internal.ecrireTexte(format.Fichier, ...
                                                 matlab.unittest.internal.cobertura(resultats));
        end
    end
end
