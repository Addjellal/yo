classdef ToUniqueFile < matlab.automation.streams.ToUniqueFile
%TOUNIQUEFILE Écrit la sortie d'un greffon dans un fichier au nom unique.
%   L'ancien nom de matlab.automation.streams.ToUniqueFile, gardé pour les
%   programmes qui s'en servent.
%
%   Exemple :
%      f = matlab.unittest.plugins.ToUniqueFile(tempdir);
%      isa(f, 'matlab.automation.streams.ToUniqueFile')    % 1
%
%   Voir aussi MATLAB.AUTOMATION.STREAMS.TOUNIQUEFILE, MATLAB.UNITTEST.PLUGINS.TOFILE.
    methods
        function flux = ToUniqueFile(varargin)
            flux@matlab.automation.streams.ToUniqueFile(varargin{:});
        end
    end
end
