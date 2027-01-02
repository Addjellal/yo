function y = ifftn(x, taille, symetrie)
%IFFTN Transformée de Fourier inverse sur toutes les dimensions.
%   Y = IFFTN(X) applique IFFT le long de chaque dimension de X.
%   Y = IFFTN(X,TAILLE) coupe X, ou le complète de zéros, pour que chaque
%   dimension ait la longueur que donne TAILLE, un vecteur d'au moins
%   NDIMS(X) éléments.
%   Y = IFFTN(...,'symmetric') traite X comme conjugué symétrique et rend un
%   résultat réel ; 'nonsymmetric' est le défaut.
%
%   Exemple :
%      x = rand(3, 4, 2); max(abs(ifftn(fftn(x)) - x), [], "all") < 1e-14      % true
%
%   Voir aussi FFTN, IFFT, IFFT2, FFTSHIFT.
    if nargin < 3, symetrie = 'nonsymmetric'; end
    if nargin < 2, taille = []; end
    if ischar(taille) || isstring(taille)
        symetrie = taille;
        taille = [];
    end
    if ~any(strcmpi(symetrie, {'symmetric', 'nonsymmetric'}))
        error('MATLAB:ifftn:InvalidSymmetry', ...
              'The symmetry flag must be ''symmetric'' or ''nonsymmetric''.');
    end
    if isempty(taille), taille = size(x); end
    if numel(taille) < ndims(x)
        error('MATLAB:ifftn:InvalidSize', ...
              'The size vector must have at least ndims(X) elements.');
    end
    y = x;
    for d = 1:numel(taille)
        y = ifft(y, taille(d), d);
    end
    if isa(x, 'single'), y = single(y); end
    if strcmpi(symetrie, 'symmetric'), y = real(y); end
end
