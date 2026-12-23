function tf = hasListener(src, nom)
%HASLISTENER Dit si un événement est écouté.
%   TF = event.hasListener(SRC, NOM) rend vrai pour chaque objet de SRC qui
%   a, pour son événement NOM, un écouteur en service : un écouteur dont
%   Enabled est faux ne compte pas. TF a les dimensions de SRC. Un objet
%   s'épargne ainsi le calcul des données d'un événement que nul n'attend.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      event.hasListener(tc, 'VerificationFailed')    % 0
%
%   Voir aussi ADDLISTENER, NOTIFY, EVENT.LISTENER.
    nom = char(nom);
    tf = false(size(src));
    for k = 1:numel(src)
        tf(k) = matlibre_ecouteur('ecoute', src(k), nom);
    end
end
