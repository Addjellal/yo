function y = sinpi(x)
%SINPI Sinus de X*pi, calculé sans former ce produit.
%   Y = SINPI(X) est plus juste que SIN(X*pi), car le pi des nombres
%   flottants n'est qu'approché : SINPI(N) est exactement zéro pour N
%   entier, et SINPI(N/2) exactement 1 ou -1 pour N impair.
%
%   Exemple :
%      sinpi([0 1/2 1 3/2 2])      % [0 1 0 -1 0]
%
%   Voir aussi COSPI, SIN, SIND.
    if ~isreal(x)
        a = real(x);
        b = pi * imag(x);
        y = complex(sinpi(a) .* cosh(b), cospi(a) .* sinh(b));
        return
    end
    % Le reste est exact ; il est ensuite replié entre -1/2 et 1/2.
    r = rem(x, 2);
    r(r > 1) = r(r > 1) - 2;
    r(r < -1) = r(r < -1) + 2;
    r(r > 0.5) = 1 - r(r > 0.5);
    r(r < -0.5) = -1 - r(r < -0.5);
    y = sin(pi * r);
end
