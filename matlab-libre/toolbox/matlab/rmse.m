function e = rmse(f, a, varargin)
%RMSE Racine de l'erreur quadratique moyenne.
%   E = RMSE(F,A) compare la prévision F à la mesure A, le long de la
%   première dimension qui ne vaut pas 1. F et A ont la même taille, ou des
%   tailles compatibles.
%   E = RMSE(F,A,DIM), (F,A,VECDIM) ou (F,A,"all") choisissent sur quoi
%   la moyenne se fait.
%   E = RMSE(...,"omitnan") ignore les NaN.
%   E = RMSE(...,'Weights',W) pondère la moyenne ; W a autant d'éléments
%   que la dimension traitée, ou la taille de F-A.
%
%   Exemple :
%      rmse([1; 10; 9], [1; 9; 10])      % 0.8165
%
%   Voir aussi MAPE, MEAN, RMS.
    e = sqrt(matlibre_moyenne_ponderee(abs(f - a) .^ 2, varargin));
end
