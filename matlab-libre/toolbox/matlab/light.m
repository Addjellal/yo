function h = light(varargin)
%LIGHT Source de lumière (acceptée, sans effet).
%   LIGHT crée une source de lumière dans l'axe courant.
%   LIGHT('Position',[X Y Z]) la place ; 'Color' et 'Style' règlent sa
%   couleur et son genre — 'infinite' pour une source à l'infini, 'local'
%   pour une source ponctuelle.
%
%   MatLibre ne calcule pas d'éclairage : les surfaces gardent les couleurs
%   de leur palette. LIGHT est acceptée pour qu'un programme écrit pour
%   MATLAB tourne sans retouche ; elle ne change rien à l'image. LIGHTING et
%   MATERIAL sont dans le même cas.
%
%   Ce qui manque est documenté dans documentation/manques.md, au
%   chapitre du rendu tridimensionnel.
%
%   Exemple :
%      surf(peaks(30));
%      light('Position', [1 1 1]);       % accepte, sans effet
%
%   Voir aussi LIGHTING, MATERIAL, SURFL, SURF, SHADING.
    % Elle vise l'axe courant, que gca cree s'il manque (E67), sauf quand
    % un axe est donne : en tete, ou par la paire 'Parent'.
    viseUnAxe = nargin > 0 && isgraphics(varargin{1}, 'axes');
    for k = 1:numel(varargin) - 1
        if (ischar(varargin{k}) || isstring(varargin{k})) && ...
           strcmpi(varargin{k}, 'Parent') && isgraphics(varargin{k + 1}, 'axes')
            viseUnAxe = true;
        end
    end
    if ~viseUnAxe
        gca;
    end
    h = [];
    if nargout == 0
        clear h;
    end
end
