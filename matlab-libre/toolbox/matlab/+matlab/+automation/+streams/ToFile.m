classdef ToFile < matlab.automation.streams.OutputStream
%TOFILE Écrit la sortie d'un greffon à la fin d'un fichier.
%   FLUX = matlab.automation.streams.ToFile(FICHIER) : PRINT ajoute à
%   FICHIER, en UTF-8, et le crée s'il n'existe pas. FLUX.Filename en est
%   le chemin complet.
%
%   Exemple :
%      nom = [tempname '.txt'];
%      print(matlab.automation.streams.ToFile(nom), 'fini\n');
%      strtrim(fileread(nom))    % 'fini'
%      delete(nom)
%
%   Voir aussi MATLAB.AUTOMATION.STREAMS.TOSTANDARDOUTPUT, MATLAB.AUTOMATION.STREAMS.TOUNIQUEFILE.
    properties (SetAccess = private)
        Filename = ''
    end
    methods
        function flux = ToFile(fichier)
            if ~(ischar(fichier) || (isstring(fichier) && isscalar(fichier))) || ...
                    isempty(char(fichier))
                error('MatLibre:streams:fichier', 'The file name must be nonempty text.');
            end
            flux.Filename = matlab.unittest.internal.absolu(fichier);
        end
        function print(flux, format, varargin)
            [f, message] = fopen(flux.Filename, 'a');
            if f < 0
                error('MatLibre:streams:ouverture', 'Unable to open the file ''%s'': %s', ...
                      flux.Filename, message);
            end
            fermer = onCleanup(@() fclose(f)); %#ok<NASGU>
            fprintf(f, char(format), varargin{:});
        end
    end
end
