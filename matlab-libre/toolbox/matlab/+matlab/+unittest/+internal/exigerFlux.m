function flux = exigerFlux(flux)
%EXIGERFLUX Vérifie qu'une sortie de greffon en est une (interne).
%   FLUX = matlab.unittest.internal.exigerFlux(FLUX) rend FLUX, ou lève une
%   erreur si ce n'est pas un matlab.automation.streams.OutputStream.
%
%   Exemple :
%      f = matlab.automation.streams.ToStandardOutput;
%      f == matlab.unittest.internal.exigerFlux(f)    % 1
%
%   Voir aussi MATLAB.AUTOMATION.STREAMS.OUTPUTSTREAM.
    if ~isa(flux, 'matlab.automation.streams.OutputStream') || ~isscalar(flux)
        error('MatLibre:unittest:flux', ...
              'The stream must be a scalar matlab.automation.streams.OutputStream object.');
    end
end
