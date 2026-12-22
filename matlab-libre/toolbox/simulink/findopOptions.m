function o = findopOptions(varargin)
%FINDOPOPTIONS Les réglages de la recherche d'un point de fonctionnement.
%   O = FINDOPOPTIONS rend les réglages par défaut de FINDOP, et
%   FINDOPOPTIONS(NOM,VALEUR,...) les donne :
%      OptimizerType       'graddescent-elim' (défaut), 'graddescent',
%                          'graddescent-proj', 'lsqnonlin',
%                          'lsqnonlin-proj' ou 'simplex'
%      OptimizationOptions une structure d'OPTIMSET : MaxIter, TolCon ou
%                          TolFun, TolX
%      DisplayReport       'on' (défaut), 'off', ou 'iter' pour suivre la
%                          recherche
%      AreParamsTunable    true (défaut) ; sans effet ici, le modèle se
%                          recompilant à chaque valeur d'un paramètre
%      ConstraintType      une structure à champs dx, x et y, 'hard' ou
%                          'soft' ; gardée sans effet
%
%   'graddescent-elim' fixe ce qui est connu et cherche le reste depuis les
%   valeurs de départ. 'graddescent' cherche tout, au plus près des valeurs
%   connues — ou de départ, si rien n'est connu. 'lsqnonlin' réduit la somme
%   des carrés des écarts, 'simplex' de même avec FMINSEARCH.
%
%   Exemple :
%      o = findopOptions('OptimizerType', 'graddescent', 'DisplayReport', 'off');
%      o.OptimizerType                   % 'graddescent'
%
%   Voir aussi FINDOP, OPERSPEC, OPTIMSET.
    o = opcond.TrimOptions();
    o = opcond.matlibre_reglages(o, varargin{:});
end
