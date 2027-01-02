function [x, y, z] = sph2cart(azimut, elevation, r)
%SPH2CART Coordonnées sphériques vers cartésiennes.
%   [X,Y,Z] = SPH2CART(AZIMUT,ELEVATION,R). AZIMUT est l'angle dans le plan
%   xy, compté depuis l'axe des x, ELEVATION l'angle au-dessus de ce plan,
%   tous deux en radians, et R la distance à l'origine.
%   Les tailles des trois doivent être égales ou compatibles.
%
%   Exemple :
%      [x, y, z] = sph2cart(pi/4, pi/4, 2)      % 1, 1 et sqrt(2)
%
%   Voir aussi CART2SPH, POL2CART, CART2POL.
    z = r .* sin(elevation);
    plan = r .* cos(elevation);
    x = plan .* cos(azimut);
    y = plan .* sin(azimut);
end
