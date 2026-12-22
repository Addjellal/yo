function options = matlibre_simplexe_serre()
%MATLIBRE_SIMPLEXE_SERRE Les options d'une recherche FMINSEARCH poussée.
%   OPTIONS = MATLIBRE_SIMPLEXE_SERRE rend les options des fonctions de la
%   boîte à outils qui minimisent par FMINSEARCH : des tolérances de 1e-8,
%   plus serrées que ses défauts, pas de limite au nombre d'évaluations —
%   le nombre d'itérations garde la sienne —, et aucun message.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      x = fminsearch(@(x) (x - 2) ^ 4, 0, matlibre_simplexe_serre());
%      abs(x - 2) < 1e-1                 % 1
%
%   Voir aussi FMINSEARCH, OPTIMSET, LINPROG, QUADPROG.
    options = optimset('Display', 'off', 'TolX', 1e-8, 'TolFun', 1e-8, 'MaxFunEvals', Inf);
end
