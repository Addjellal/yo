classdef TestResult
%TESTRESULT Résultat d'un test de matlab.unittest.
%   runtests et run rendent un tableau de TestResult, un par test : Name
%   (le nom du test), Passed (passé sans échec), Failed (une
%   vérification, une assertion ou une erreur a échoué), Incomplete (le
%   test ne s'est pas déroulé jusqu'au bout : assertion, hypothèse,
%   erreur), Duration (secondes, mise en place comprise) et Details (une
%   structure : DiagnosticRecord y garde les diagnostics, et les greffons
%   du lanceur peuvent y ajouter des champs). L'affichage finit par les
%   totaux ; TABLE(R) en fait une table, ASSERTSUCCESS(R) lève une erreur si
%   un test a échoué, generateHTMLReport(R) écrit un rapport HTML dans un
%   dossier temporaire ; generateHTMLReport(R, DOSSIER) l'écrit dans
%   DOSSIER, generateHTMLReport(R, "rapport.html") en un seul fichier ;
%   MainFile= et Title= en règlent la page principale et le titre.
%   generatePDFReport(R, "rapport.pdf") et generateDOCXReport(R,
%   "rapport.docx") l'écrivent en PDF ou pour Word, ou dans un fichier
%   temporaire sans nom donné ; options Title= et PageOrientation=
%   ("portrait" ou "landscape").
%
%   Exemple :
%      r = matlab.unittest.TestResult('Essai/test', false, false, 0.5);
%      r.Passed    % 1
%
%   Voir aussi RUNTESTS, MATLAB.UNITTEST.TESTCASE, TABLE.
    properties (SetAccess = private)
        Name = ''
        Passed = false
        Failed = false
        Incomplete = false
        Duration = 0
        Details = struct()
    end
    methods
        function r = TestResult(nom, echoue, incomplet, duree, details, fait)
            % FAIT est faux pour un test que l'exécution n'a pas atteint :
            % ni passé, ni en échec.
            if nargin == 0
                return;
            end
            r.Name = char(nom);
            r.Failed = logical(echoue);
            r.Incomplete = logical(incomplet);
            r.Passed = ~r.Failed && ~r.Incomplete && (nargin < 6 || fait);
            r.Duration = double(duree);
            if nargin > 4
                r.Details = details;
            end
        end
        function disp(r)
            if isscalar(r)
                fprintf('  TestResult with properties:\n\n');
                disp(struct('Name', r.Name, 'Passed', r.Passed, 'Failed', r.Failed, ...
                            'Incomplete', r.Incomplete, 'Duration', r.Duration, ...
                            'Details', r.Details));
            else
                taille = size(r);
                fprintf('  %d×%d TestResult array with properties:\n\n', taille(1), taille(2));
                fprintf('    Name\n    Passed\n    Failed\n    Incomplete\n    Duration\n');
                fprintf('    Details\n');
            end
            passes = 0;
            echecs = 0;
            incomplets = 0;
            duree = 0;
            for k = 1:numel(r)
                passes = passes + r(k).Passed;
                echecs = echecs + r(k).Failed;
                incomplets = incomplets + r(k).Incomplete;
                duree = duree + r(k).Duration;
            end
            fprintf('\nTotals:\n   %d Passed, %d Failed, %d Incomplete.\n', passes, echecs, ...
                    incomplets);
            fprintf('   %s seconds testing time.\n', sprintf('%.5g', duree));
        end
        function t = table(r)
            n = numel(r);
            noms = cell(n, 1);
            details = cell(n, 1);
            passes = false(n, 1);
            echecs = false(n, 1);
            incomplets = false(n, 1);
            durees = zeros(n, 1);
            for k = 1:n
                noms{k} = r(k).Name;
                passes(k) = r(k).Passed;
                echecs(k) = r(k).Failed;
                incomplets(k) = r(k).Incomplete;
                durees(k) = r(k).Duration;
                details{k} = r(k).Details;
            end
            t = table(noms, passes, echecs, incomplets, durees, details, 'VariableNames', ...
                      {'Name', 'Passed', 'Failed', 'Incomplete', 'Duration', 'Details'});
        end
        function generateHTMLReport(r, varargin)
            [o, groupes, textes] = preparerRapport(r, varargin, {'MainFile', 'index.html'});
            matlab.unittest.internal.rapportHTML(r, groupes, textes, o);
        end
        function generatePDFReport(r, varargin)
            [o, groupes, textes] = preparerRapport(r, varargin, {'PageOrientation', 'portrait'});
            o.PageOrientation = matlab.unittest.internal.orientation(o.PageOrientation);
            matlab.unittest.internal.rapportPDF(r, groupes, textes, o);
        end
        function generateDOCXReport(r, varargin)
            [o, groupes, textes] = preparerRapport(r, varargin, {'PageOrientation', 'portrait'});
            o.PageOrientation = matlab.unittest.internal.orientation(o.PageOrientation);
            matlab.unittest.internal.rapportDOCX(r, groupes, textes, o);
        end
        function r = assertSuccess(r)
            for k = 1:numel(r)
                if r(k).Failed
                    error('MatLibre:unittest:echec', ...
                          'At least one test failed in the test session.');
                end
            end
        end
    end
end

function [o, groupes, textes] = preparerRapport(r, arguments, propres)
% Les options d'un rapport, le fichier de chaque test et ses diagnostics.
    destination = '';
    if mod(numel(arguments), 2) == 1
        destination = arguments{1};
        arguments(1) = [];
        if ~ischar(destination) && ~(isstring(destination) && isscalar(destination))
            error('MatLibre:unittest:fichier', 'The file or folder name must be text.');
        end
    end
    o = matlab.unittest.internal.optionsNommees(arguments, ...
                                                [propres, {'Title', 'MATLAB® Test Report'}]);
    o.Destination = destination;
    o.Commandes = '';
    n = numel(r);
    groupes = cell(1, n);
    textes = repmat({{}}, 1, n);
    for i = 1:n
        groupes{i} = regexprep(r(i).Name, '[/\[].*$', '');
        if isfield(r(i).Details, 'DiagnosticRecord')
            entrees = r(i).Details.DiagnosticRecord;
            for k = 1:numel(entrees)
                textes{i}{end + 1} = entrees(k).Report;
            end
        end
    end
end
