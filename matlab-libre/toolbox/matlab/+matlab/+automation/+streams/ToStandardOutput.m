classdef ToStandardOutput < matlab.automation.streams.OutputStream
%TOSTANDARDOUTPUT Écrit la sortie d'un greffon à l'écran.
%   FLUX = matlab.automation.streams.ToStandardOutput est la sortie qu'un
%   greffon prend si l'on ne lui en donne pas.
%
%   Exemple :
%      print(matlab.automation.streams.ToStandardOutput, 'fini\n')    % fini
%
%   Voir aussi MATLAB.AUTOMATION.STREAMS.TOFILE, FPRINTF.
    methods
        function print(~, format, varargin)
            fprintf(char(format), varargin{:});
        end
    end
end
