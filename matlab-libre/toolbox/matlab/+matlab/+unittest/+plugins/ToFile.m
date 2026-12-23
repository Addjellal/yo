classdef ToFile < matlab.automation.streams.ToFile
%TOFILE Écrit la sortie d'un greffon à la fin d'un fichier.
%   L'ancien nom de matlab.automation.streams.ToFile, gardé pour les
%   programmes qui s'en servent.
%
%   Exemple :
%      f = matlab.unittest.plugins.ToFile(fullfile(tempdir, 'sortie.txt'));
%      isa(f, 'matlab.automation.streams.ToFile')    % 1
%
%   Voir aussi MATLAB.AUTOMATION.STREAMS.TOFILE, MATLAB.UNITTEST.PLUGINS.TOUNIQUEFILE.
    methods
        function flux = ToFile(varargin)
            flux@matlab.automation.streams.ToFile(varargin{:});
        end
    end
end
