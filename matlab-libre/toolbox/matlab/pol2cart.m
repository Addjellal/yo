function [x, y, z] = pol2cart(theta, rho, z)
%POL2CART Coordonnées polaires ou cylindriques vers cartésiennes.
%   [X,Y] = POL2CART(THETA,RHO) ; THETA est en radians.
%   [X,Y,Z] = POL2CART(THETA,RHO,Z) part de coordonnées cylindriques, où Z
%   ne change pas.
%   Les tailles de THETA, RHO et Z doivent être égales ou compatibles.
%
%   Exemple :
%      [x, y] = pol2cart(pi/4, sqrt(2))      % 1 et 1
%
%   Voir aussi CART2POL, SPH2CART, CART2SPH.
    x = rho .* cos(theta);
    y = rho .* sin(theta);
end
