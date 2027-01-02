function y = fftn(x, taille)
%FFTN Transformée de Fourier sur toutes les dimensions.
%   Y = FFTN(X) applique FFT le long de chaque dimension de X.
%   Y = FFTN(X,TAILLE) coupe X, ou le complète de zéros, pour que chaque
%   dimension ait la longueur que donne TAILLE, un vecteur d'au moins
%   NDIMS(X) éléments.
%
%   Exemple :
%      y = fftn(ones(2, 2, 2)); y(1)      % 8
%
%   Voir aussi IFFTN, FFT, FFT2, FFTSHIFT.
    if nargin < 2 || isempty(taille), taille = size(x); end
    if numel(taille) < ndims(x)
        error('MATLAB:fftn:InvalidSize', ...
              'The size vector must have at least ndims(X) elements.');
    end
    y = x;
    for d = 1:numel(taille)
        y = fft(y, taille(d), d);
    end
    if isa(x, 'single'), y = single(y); end
end
