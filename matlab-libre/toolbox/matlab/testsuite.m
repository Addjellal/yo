function suite = testsuite(varargin)
%TESTSUITE Suite de tests, sans les lancer.
%   SUITE = TESTSUITE(TESTS) rend les matlab.unittest.Test que lancerait
%   RUNTESTS(TESTS) : un dossier, un fichier, une classe de test,
%   « Classe/methode », ou une cellule de ceux-là ; sans argument, le
%   dossier courant. Les options Name=, ProcedureName=, Tag=, BaseFolder=,
%   ParameterProperty=, ParameterName=, Superclass=, IncludeSubfolders= et
%   InvalidFileFoundAction= sont celles de RUNTESTS.
%   RUN(SUITE) les lance.
%
%   Exemple :
%      s = testsuite('matlab.unittest.TestCase');
%      isempty(s)    % 1
%
%   Voir aussi RUNTESTS, MATLAB.UNITTEST.TESTSUITE.
    if isempty(varargin)
        varargin = {pwd};
    elseif mod(numel(varargin), 2) == 0 && (ischar(varargin{1}) || isstring(varargin{1}))
        varargin = [{pwd}, varargin];
    end
    suite = matlab.unittest.internal.decouvrir('auto', varargin{1}, varargin{2:end});
end
