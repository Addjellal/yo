classdef Verbosity
%VERBOSITY Niveaux de détail des diagnostics de matlab.unittest.
%   matlab.unittest.Verbosity.Terse (1), Concise (2), Detailed (3) et
%   Verbose (4) nomment le niveau d'un diagnostic de LOG. MatLibre les
%   rend en nombres, qui se comparent comme les niveaux.
%
%   Exemple :
%      matlab.unittest.Verbosity.Detailed    % 3
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE.
    properties (Constant)
        Terse = 1
        Concise = 2
        Detailed = 3
        Verbose = 4
    end
end
