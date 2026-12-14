function lighting(mode)
%LIGHTING Modèle d'éclairage (accepté, sans effet).
%   LIGHTING FLAT, LIGHTING GOURAUD et LIGHTING NONE choisissent, dans
%   MATLAB, comment la lumière est répartie sur une surface.
%
%   MatLibre ne calcule pas d'éclairage :
%   l'appel est accepté pour qu'un programme tourne sans retouche, et
%   ne change rien à l'image.
%
%   Exemple :
%      surf(peaks(30)); lighting('gouraud');
%
%   Voir aussi LIGHT, MATERIAL, SHADING, SURFL.
    % Elle vise l'axe courant, que gca cree s'il manque (E67).
    if nargin == 0 || ~isgraphics(mode, 'axes')
        gca;
    end
    if nargin >= 1 && ~any(strcmpi(char(mode), {'flat', 'gouraud', 'phong', 'none'}))
        error('MATLAB:lighting:BadMode', ...
              'The lighting must be ''flat'', ''gouraud'' or ''none''.');
    end
end
