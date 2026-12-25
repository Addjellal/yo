function alpha(varargin)
%ALPHA Transparence des surfaces, des polygones et des images d'un axe.
%   ALPHA(V) règle l'opacité des objets de l'axe courant qui en ont une :
%   V va de 0, transparent, à 1, opaque. ALPHA('clear') vaut ALPHA(0),
%   ALPHA('opaque') vaut ALPHA(1).
%
%   ALPHA(AXE,V) règle ceux d'un autre axe, ALPHA(OBJETS,V) les seuls
%   objets donnés.
%
%   Les formes qui font varier la transparence d'un point à l'autre
%   ('flat', 'interp', 'x', 'color', une matrice...) sont acceptées sans
%   effet : MatLibre peint chaque objet d'une seule opacité.
%
%   Exemples :
%      s = surf(peaks(30));
%      alpha(0.5);
%      s.FaceAlpha                   % 0.5000
%      alpha(s, 'opaque');
%
%   Voir aussi SHADING, COLORMAP, LIGHTING, PATCH, FILL.
    objets = [];
    if ~isempty(varargin) && ~isnumeric(varargin{1}) && ~ischar(varargin{1}) && ...
       ~isstring(varargin{1}) && all(isgraphics(varargin{1}))
        objets = varargin{1};
        varargin(1) = [];
    else
        % L'axe courant, que gca crée s'il manque (E67). ALPHA(AXE,...) l'a
        % rendu courant le temps de l'appel.
        axe = gca;
        objets = axe.Children;
    end
    if isempty(varargin)
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    valeur = varargin{1};
    if ischar(valeur) || isstring(valeur)
        nombre = str2double(valeur);          % « alpha 0.5 », en commande
        if strcmpi(valeur, 'clear')
            valeur = 0;
        elseif strcmpi(valeur, 'opaque')
            valeur = 1;
        elseif ~isnan(nombre)
            valeur = nombre;
        elseif any(strcmpi(valeur, {'x', 'y', 'z', 'color', 'rand', 'flat', 'interp', ...
                                    'texture', 'none', 'direct', 'scaled'}))
            return;
        else
            error('MATLAB:alpha:BadValue', 'Unrecognized transparency option ''%s''.', valeur);
        end
    end
    if ~isscalar(valeur)
        return;
    end
    if ~(valeur >= 0 && valeur <= 1)
        error('MATLAB:alpha:BadValue', 'The transparency must lie between 0 and 1.');
    end
    for k = 1:numel(objets)
        for nom = {'FaceAlpha', 'MarkerFaceAlpha', 'MarkerEdgeAlpha'}
            if isprop(objets(k), nom{1})
                set(objets(k), nom{1}, double(valeur));
            end
        end
    end
end
