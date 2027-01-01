function [theta, rho, z] = cart2pol(x, y, z)
%CART2POL Coordonnées cartésiennes vers polaires ou cylindriques.
%   [THETA,RHO] = CART2POL(X,Y) rend l'angle, en radians entre -pi et pi,
%   et la distance à l'origine.
%   [THETA,RHO,Z] = CART2POL(X,Y,Z) fait de même en coordonnées
%   cylindriques, où Z ne change pas.
%   Les tailles de X, Y et Z doivent être égales ou compatibles.
%
%   Exemple :
%      [theta, rho] = cart2pol(1, 1)      % pi/4 et sqrt(2)
%
%   Voir aussi POL2CART, CART2SPH, SPH2CART.
    theta = atan2(y, x);
    rho = hypot(x, y);
end
