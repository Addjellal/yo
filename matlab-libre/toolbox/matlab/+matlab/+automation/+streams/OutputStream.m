classdef (Abstract) OutputStream < handle
%OUTPUTSTREAM Classe de base des sorties d'un greffon de test.
%   Un greffon écrit par PRINT(FLUX, FORMAT, A, B...), comme FPRINTF.
%   Celles de MatLibre sont ToStandardOutput, l'écran, ToFile, un fichier,
%   et ToUniqueFile, un fichier au nom unique. La sienne dérive de cette
%   classe et définit PRINT.
%
%   Exemple :
%      f = matlab.automation.streams.ToStandardOutput;
%      print(f, '%d tests\n', 3)    % 3 tests
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNPROGRESSPLUGIN, FPRINTF.
    methods (Abstract)
        print(stream, format, varargin)
    end
end
