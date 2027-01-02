function c = bsxfun(fonction, a, b)
%BSXFUN Applique une opération à deux tableaux de tailles compatibles.
%   C = BSXFUN(FONCTION,A,B) étend A et B l'un à l'autre, puis appelle
%   FONCTION(A,B), qui doit opérer élément par élément. Depuis R2016b les
%   opérateurs font cette extension eux-mêmes : A - MEAN(A) suffit.
%
%   Exemple :
%      bsxfun(@minus, [1 2; 3 6], [2 4])      % [-1 -2; 1 2]
%
%   Voir aussi ARRAYFUN, REPMAT, PLUS.
    if ischar(fonction) || isstring(fonction), fonction = str2func(char(fonction)); end
    n = max(ndims(a), ndims(b));
    ta = size(a, 1:n);
    tb = size(b, 1:n);
    if any(ta ~= tb & ta ~= 1 & tb ~= 1)
        error('MATLAB:bsxfun:arrayDimensionsMustMatch', ...
              'Non-singleton dimensions of the two input arrays must match each other.');
    end
    fa = ones(1, n);
    fb = fa;
    fa(ta == 1) = tb(ta == 1);
    fb(tb == 1) = ta(tb == 1);
    c = fonction(repmat(a, fa), repmat(b, fb));
end
