function y = cospi(x)
%COSPI Cosinus de X*pi, calculé sans former ce produit.
%   Y = COSPI(X) est plus juste que COS(X*pi), car le pi des nombres
%   flottants n'est qu'approché : COSPI(N/2) est exactement zéro pour N
%   impair, et COSPI(N) exactement 1 ou -1 pour N entier.
%
%   Exemple :
%      cospi([0 1/2 1 3/2 2])      % [1 0 -1 0 1]
%
%   Voir aussi SINPI, COS, COSD.
    if ~isreal(x)
        a = real(x);
        b = pi * imag(x);
        y = complex(cospi(a) .* cosh(b), -sinpi(a) .* sinh(b));
        return
    end
    r = abs(rem(x, 2));
    r(r > 1) = 2 - r(r > 1);
    % Autour de 1/2, le sinus de l'écart garde tous ses chiffres.
    y = cos(pi * r);
    m = r > 0.25 & r < 0.75;
    y(m) = sin(pi * (0.5 - r(m)));
end
