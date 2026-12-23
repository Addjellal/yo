classdef ToUniqueFile < matlab.automation.streams.ToFile
%TOUNIQUEFILE Écrit la sortie d'un greffon dans un fichier au nom unique.
%   FLUX = matlab.automation.streams.ToUniqueFile(DOSSIER) choisit dans
%   DOSSIER, qui doit exister, un nom de fichier qui ne sert pas encore.
%   WithPrefix=TEXTE le fait commencer par TEXTE ; WithExtension=TEXTE,
%   finir par TEXTE au lieu de ".txt". FLUX.Filename est son chemin.
%
%   Exemple :
%      f = matlab.automation.streams.ToUniqueFile(tempdir, WithPrefix="essai_");
%      contains(f.Filename, 'essai_')    % 1
%
%   Voir aussi MATLAB.AUTOMATION.STREAMS.TOFILE, TEMPNAME.
    methods
        function flux = ToUniqueFile(dossier, varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'WithPrefix', '', 'WithExtension', '.txt'});
            if ~isfolder(dossier)
                error('MatLibre:streams:dossier', 'The folder ''%s'' does not exist.', ...
                      char(dossier));
            end
            [~, unique] = fileparts(tempname);
            flux@matlab.automation.streams.ToFile( ...
                fullfile(char(dossier), [char(o.WithPrefix) unique char(o.WithExtension)]));
        end
    end
end
