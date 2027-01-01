function y = sgolayfilt(x, ordre, longueur, poids, dim)
%SGOLAYFILT Lissage polynomial de Savitzky-Golay.
%   Y = SGOLAYFILT(X,ORDRE,LONGUEUR) ajuste, sur chaque fenêtre de
%   LONGUEUR points, un nombre impair, un polynôme de degré ORDRE au sens
%   des moindres carrés, et garde la valeur ajustée au centre. Aux deux
%   extrémités, c'est le polynôme de la première ou de la dernière fenêtre
%   entière qui sert. Une matrice se traite colonne par colonne.
%   Y = SGOLAYFILT(X,ORDRE,LONGUEUR,POIDS) pondère les points de la fenêtre.
%   Y = SGOLAYFILT(X,ORDRE,LONGUEUR,POIDS,DIM) travaille selon DIM ; POIDS
%   peut être vide.
%
%   Exemple :
%      rng(1);
%      x = sin(2 * pi * 0.01 * (1:200)') + 0.1 * randn(200, 1);
%      y = sgolayfilt(x, 3, 21);
%      std(diff(y, 2)) < std(diff(x, 2))       % 1 : le lissage reduit la courbure
%
%   Voir aussi SGOLAY, MEDFILT1, SMOOTHDATA.
    if longueur ~= fix(longueur) || mod(longueur, 2) == 0
        error('signal:sgolayfilt:MustBeOdd', 'Frame length must be an odd integer.');
    end
    if ordre >= longueur
        error('signal:sgolayfilt:InvalidRange', ...
              'The polynomial order must be less than the frame length.');
    end
    if nargin < 4 || isempty(poids), poids = ones(longueur, 1); end
    if numel(poids) ~= longueur || any(poids(:) <= 0)
        error('signal:sgolayfilt:InvalidWeights', ...
              'The weights must be a positive vector of the frame length.');
    end
    if nargin < 5, dim = find(size(x) ~= 1, 1); end
    if isempty(dim), dim = 1; end
    if size(x, dim) < longueur
        error('signal:sgolayfilt:InvalidDimensions', ...
              'The length of X must be greater than or equal to the frame length.');
    end
    autres = [dim, setdiff(1:max(ndims(x), dim), dim)];
    x = permute(x, autres);
    taille = size(x);
    x = reshape(x, taille(1), []);
    m = (longueur - 1) / 2;
    V = ((-m:m)' / max(m, 1)) .^ (0:ordre);
    r = sqrt(poids(:));
    % La ligne K de B donne la valeur ajustée au K-ième point de la fenêtre.
    B = V * ((r .* V) \ diag(r));
    y = zeros(taille(1), size(x, 2), 'like', x);
    for k = 1:size(x, 2)
        y(m+1:end-m, k) = conv(x(:, k), B(m+1, end:-1:1).', 'valid');
    end
    y(1:m, :) = B(1:m, :) * x(1:longueur, :);
    y(end-m+1:end, :) = B(m+2:end, :) * x(end-longueur+1:end, :);
    y = ipermute(reshape(y, taille), autres);
end
