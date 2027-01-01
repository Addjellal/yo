function [azimut, elevation, r] = cart2sph(x, y, z)
%CART2SPH Coordonnées cartésiennes vers sphériques.
%   [AZIMUT,ELEVATION,R] = CART2SPH(X,Y,Z). AZIMUT est l'angle dans le
%   plan xy, compté depuis l'axe des x ; ELEVATION l'angle au-dessus de ce
%   plan, et non depuis l'axe des z ; R la distance à l'origine. Les angles
%   sont en radians.
%   Les tailles de X, Y et Z doivent être égales ou compatibles.
%
%   Exemple :
%      [a, e, r] = cart2sph(1, 1, sqrt(2))      % pi/4, pi/4 et 2
%
%   Voir aussi SPH2CART, CART2POL, POL2CART.
    plan = hypot(x, y);
    r = hypot(plan, z);
    elevation = atan2(z, plan);
    azimut = atan2(y, x);
end
