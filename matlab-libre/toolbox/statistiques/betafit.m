function phat = betafit(x)
%BETAFIT Estimation des paramètres d'une loi bêta.
%   Le maximum de vraisemblance est cherché par NELDER-MEAD sur
%   BETALIKE, en partant de l'estimation par les moments.
%
%   Exemple :
%      rng(1);
%      p = betafit(betarnd(2, 5, 2000, 1));
%      max(abs(p - [2 5])) < 0.4
%
%   Voir aussi BETAPDF, BETACDF, BETAINV, BETARND, PDF, CDF.
    x = double(x(:));
    if any(x <= 0) || any(x >= 1)
        error('stats:betafit:BadData', 'Data must be in (0,1).');
    end
    m = mean(x);
    v = var(x);
    facteur = m * (1 - m) / v - 1;
    depart = [m * facteur, (1 - m) * facteur];
    if any(depart <= 0), depart = [1 1]; end
    % On optimise le logarithme des paramètres : ils restent positifs.
    but = @(t) betalike(exp(t), x);
    phat = exp(fminsearch(but, log(depart), matlibre_simplexe_serre()));
    phat = phat(:)';
end
