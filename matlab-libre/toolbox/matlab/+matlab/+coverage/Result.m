classdef Result
%RESULT Couverture d'un fichier .m par des tests.
%   Un matlab.coverage.Result dit ce qui a tourné d'un fichier : Filename,
%   son chemin, et CreationDate. On ne le construit pas : RUNTESTS avec
%   ReportCoverageFor le rend en second résultat, et la propriété Result
%   d'un matlab.unittest.plugins.codecoverage.CoverageResult le porte. Il y
%   en a un par fichier, dans un tableau.
%
%   S = coverageSummary(R, TYPE), où TYPE est "statement" ou "function",
%   rend une ligne par fichier : ce qui a tourné, et ce qui pouvait tourner.
%   [S, D] = coverageSummary(R, TYPE) rend aussi une structure par fichier,
%   dont le champ statement, ou function, décrit chaque instruction : sa
%   place (StartLine, StartColumn, EndLine, EndColumn) et ExecutionCount,
%   combien de fois elle a tourné.
%
%   Une instruction finit par une virgule, un point-virgule ou un retour à la
%   ligne ; un mot clé suivi d'une expression (if, elseif, for, while,
%   switch, case) compte pour une, de même que break, catch, continue, return
%   et try. Else, end, otherwise et les en-têtes de fonctions et de classes ne
%   comptent pas.
%
%   generateHTMLReport(R) écrit un rapport HTML dans un dossier temporaire,
%   generateHTMLReport(R, DOSSIER) dans DOSSIER, MainFile="index.html" en
%   étant la page principale ; generateCoberturaReport(R, FICHIER) écrit un
%   fichier XML au format Cobertura. R1 + R2 réunit deux mesures : les
%   passages dans un même fichier s'ajoutent.
%
%   Exemple :
%      format = matlab.unittest.plugins.codecoverage.CoverageResult;
%      fichier = which('deal');
%      p = matlab.unittest.plugins.CodeCoveragePlugin.forFile(fichier, Producing=format);
%      lanceur = testrunner("minimal");
%      addPlugin(lanceur, p)
%      run(lanceur, testsuite('matlab.unittest.TestCase'));
%      s = coverageSummary(format.Result, "function");
%      s(1)    % 0
%
%   Voir aussi RUNTESTS, MATLAB.UNITTEST.PLUGINS.CODECOVERAGEPLUGIN.
    properties (SetAccess = private)
        Filename = ""
        CreationDate = NaT
    end
    properties (Hidden, SetAccess = private)
        % Ce que rend matlibre_couverture, une ligne par unité.
        Statements = zeros(0, 5)
        Functions = zeros(0, 5)
        Names = {}
        Ends = zeros(0, 1)
    end
    methods (Hidden)
        function r = Result(mesure)
            if nargin == 0
                return;
            end
            r.Filename = string(mesure.Fichier);
            r.CreationDate = datetime('now');
            r.Statements = mesure.Statements;
            r.Functions = mesure.Functions;
            r.Names = mesure.Names;
            r.Ends = mesure.Ends;
        end
    end
    methods
        function [resume, description] = coverageSummary(r, type)
            type = lireType(type);
            resume = zeros(numel(r), 2);
            description = repmat(struct(type, []), 1, numel(r));
            for k = 1:numel(r)
                if strcmp(type, 'statement')
                    table = r(k).Statements;
                else
                    table = r(k).Functions;
                end
                resume(k, :) = [sum(table(:, 5) > 0), size(table, 1)];
                if nargout > 1
                    champs = {'StartLine', num2cell(table(:, 1)'), ...
                              'StartColumn', num2cell(table(:, 2)'), ...
                              'EndLine', num2cell(table(:, 3)'), ...
                              'EndColumn', num2cell(table(:, 4)'), ...
                              'ExecutionCount', num2cell(table(:, 5)')};
                    if strcmp(type, 'function')
                        champs = [champs, {'Name', reshape(r(k).Names, 1, [])}]; %#ok<AGROW>
                    end
                    description(k).(type) = struct(champs{:});
                end
            end
        end
        function generateHTMLReport(r, varargin)
            dossier = '';
            if mod(numel(varargin), 2) == 1
                dossier = varargin{1};
                varargin(1) = [];
            end
            format = matlab.unittest.plugins.codecoverage.CoverageReport(dossier, varargin{:});
            cadreProduire(format, r);
        end
        function generateCoberturaReport(r, fichier)
            format = matlab.unittest.plugins.codecoverage.CoberturaFormat(fichier);
            cadreProduire(format, r);
        end
        function r = plus(a, b)
            r = reshape(a, 1, []);
            for k = 1:numel(b)
                rang = find(arrayfun(@(x) x.Filename == b(k).Filename, r), 1);
                if isempty(rang)
                    r = [r, b(k)]; %#ok<AGROW>
                    continue;
                end
                if ~isequal(r(rang).Statements(:, 1:4), b(k).Statements(:, 1:4)) || ...
                        ~isequal(r(rang).Functions(:, 1:4), b(k).Functions(:, 1:4))
                    error('MatLibre:coverage:fichierChange', ...
                          ['Unable to combine the coverage results because the file ''%s'' ' ...
                           'has changed.'], char(b(k).Filename));
                end
                r(rang).Statements(:, 5) = r(rang).Statements(:, 5) + b(k).Statements(:, 5);
                r(rang).Functions(:, 5) = r(rang).Functions(:, 5) + b(k).Functions(:, 5);
                r(rang).CreationDate = datetime('now');
            end
        end
        function disp(r)
            if isscalar(r)
                fprintf('  Result with properties:\n\n');
                fprintf('        Filename: "%s"\n', char(r.Filename));
                fprintf('    CreationDate: %s\n', char(r.CreationDate));
            else
                fprintf('  %d×%d Result array with properties:\n\n', size(r, 1), size(r, 2));
                fprintf('    Filename\n    CreationDate\n');
            end
            fprintf(['\n  Coverage summary (use generateHTMLReport to generate an HTML ' ...
                     'report):\n']);
            for type = {'Function', 'Statement'}
                s = sum(coverageSummary(r, type{1}), 1);
                fprintf('    %9s: %s\n', type{1}, matlab.unittest.internal.taux(s, true));
            end
        end
    end
end

function type = lireType(type)
    if ~(ischar(type) || (isstring(type) && isscalar(type)))
        error('MatLibre:coverage:type', 'The coverage type must be text.');
    end
    type = lower(char(type));
    if any(strcmp(type, {'decision', 'condition', 'mcdc'}))
        error('MatLibre:coverage:type', ...
              'MatLibre does not measure ''%s'' coverage, only "statement" and "function".', type);
    elseif ~any(strcmp(type, {'statement', 'function'}))
        error('MatLibre:coverage:type', ...
              'The coverage type must be "statement" or "function".');
    end
end
