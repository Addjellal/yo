function e = mape(f, a, varargin)
%MAPE Erreur absolue moyenne, en pour cent de la mesure.
%   E = MAPE(F,A) compare la prévision F à la mesure A, le long de la
%   première dimension qui ne vaut pas 1. F et A ont la même taille, ou des
%   tailles compatibles.
%   E = MAPE(F,A,DIM), (F,A,VECDIM) ou (F,A,"all") choisissent sur quoi
%   la moyenne se fait.
%   E = MAPE(...,"omitnan") ignore les NaN.
%   E = MAPE(...,'Weights',W) pondère la moyenne ; W a autant d'éléments
%   que la dimension traitée, ou la taille de F-A.
%
%   Exemple :
%      mape([90 110], [100 100])      % 10
%
%   Voir aussi RMSE, MEAN, RMS.
    e = matlibre_moyenne_ponderee(abs((a - f) ./ a) * 100, varargin);
end
