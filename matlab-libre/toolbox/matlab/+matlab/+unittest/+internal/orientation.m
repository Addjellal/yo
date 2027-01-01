function sens = orientation(valeur)
%ORIENTATION L'orientation des pages d'un rapport (interne).
%   S = matlab.unittest.internal.orientation(VALEUR) rend 'portrait' ou
%   'landscape', et lève une erreur pour toute autre valeur.
%
%   Exemple :
%      matlab.unittest.internal.orientation("Landscape")    % 'landscape'
%
%   Voir aussi MATLAB.UNITTEST.INTERNAL.RAPPORTPDF, MATLAB.UNITTEST.PLUGINS.TESTREPORTPLUGIN.
    sens = '';
    if ischar(valeur) || (isstring(valeur) && isscalar(valeur))
        sens = lower(char(valeur));
    end
    if ~any(strcmp(sens, {'portrait', 'landscape'}))
        error('MatLibre:unittest:orientation', ...
              'PageOrientation must be "portrait" or "landscape".');
    end
end
