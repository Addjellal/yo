function oui = retenir(entree, echecs, reussites, niveau)
%RETENIR Dit si un greffon garde un diagnostic (interne).
%   OUI = matlab.unittest.internal.retenir(ENTREE, ECHECS, REUSSITES,
%   NIVEAU) : ENTREE est un DiagnosticRecord ; un message de LOG passe si
%   son niveau ne dépasse pas NIVEAU, une qualification qui passe si
%   REUSSITES, un échec, une hypothèse ou une erreur si ECHECS.
%
%   Exemple :
%      nargin('matlab.unittest.internal.retenir')    % 4
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.DIAGNOSTICSOUTPUTPLUGIN.
    if strcmp(entree.Event, 'DiagnosticLogged')
        oui = double(entree.Verbosity) <= double(niveau);
    elseif endsWith(entree.Event, 'Passed')
        oui = reussites;
    else
        oui = echecs;
    end
end
