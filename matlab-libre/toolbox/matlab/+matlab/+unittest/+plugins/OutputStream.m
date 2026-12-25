classdef (Abstract) OutputStream < matlab.automation.streams.OutputStream
%OUTPUTSTREAM Classe de base des sorties d'un greffon.
%   L'ancien nom de matlab.automation.streams.OutputStream, gardé pour les
%   classes qui en dérivent.
%
%   Exemple :
%      f = matlab.unittest.plugins.OutputStream.empty(1, 0);
%      isempty(f)    % 1
%
%   Voir aussi MATLAB.AUTOMATION.STREAMS.OUTPUTSTREAM, MATLAB.UNITTEST.PLUGINS.TOFILE.
end
