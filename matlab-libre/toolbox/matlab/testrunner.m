function lanceur = testrunner(varargin)
%TESTRUNNER Lanceur de tests.
%   LANCEUR = TESTRUNNER est celui de RUNTESTS : il écrit l'avancement et
%   les diagnostics, et garde ceux-ci dans les résultats.
%   TESTRUNNER("textoutput") écrit de même, sans les garder ;
%   TESTRUNNER("minimal") n'écrit rien. OutputDetail=N règle le détail de
%   l'affichage et LoggingLevel=N le niveau des messages de LOG, de 0 à 4 ou
%   par leur nom ("None", "Terse", "Concise", "Detailed", "Verbose").
%
%   addPlugin(LANCEUR, GREFFON) lui ajoute un greffon de
%   matlab.unittest.plugins, et run(LANCEUR, SUITE) lance une suite de
%   TESTSUITE.
%
%   Exemple :
%      lanceur = testrunner("minimal");
%      r = run(lanceur, testsuite('matlab.unittest.TestCase'));
%      isempty(r)    % 1
%
%   Voir aussi RUNTESTS, TESTSUITE, MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN.
    genre = '';
    if mod(nargin, 2) == 1
        genre = lower(char(varargin{1}));
        varargin(1) = [];
    end
    switch genre
        case ''
            lanceur = matlab.unittest.TestRunner.withDefaultPlugins(varargin{:});
        case 'textoutput'
            lanceur = matlab.unittest.TestRunner.withTextOutput(varargin{:});
        case 'minimal'
            if ~isempty(varargin)
                error('MatLibre:testrunner:options', ...
                      'A minimal test runner takes no name-value arguments.');
            end
            lanceur = matlab.unittest.TestRunner.withNoPlugins;
        otherwise
            error('MatLibre:testrunner:genre', ...
                  'The type of the test runner must be "minimal" or "textoutput".');
    end
end
