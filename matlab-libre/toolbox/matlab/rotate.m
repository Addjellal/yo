function rotate(poignees, direction, angle, origine)
%ROTATE Fait tourner des objets graphiques.
%   ROTATE(H,DIRECTION,ANGLE) fait tourner les objets désignés par H de
%   ANGLE degrés autour de l'axe DIRECTION, qui est donné soit par
%   [THETA PHI] en degrés — THETA se compte dans le plan XY depuis l'axe
%   des X, PHI est l'élévation —, soit par un vecteur [X Y Z]. L'axe passe
%   par le centre de la boîte du tracé : le milieu des bornes des axes.
%
%   ROTATE(H,DIRECTION,ANGLE,ORIGINE) le fait passer par le point ORIGINE,
%   [X Y Z].
%
%   Ce sont les données qui changent, XData, YData et ZData, et la Position
%   d'un texte, dont les lettres restent droites. VIEW et ROTATE3D ne
%   changent, eux, que le point de vue.
%
%   Exemples :
%      h = plot([0 1], [0.5 0.5], 'LineWidth', 2);
%      xlim([0 1]); ylim([0 1]);
%      rotate(h, [0 0 1], 90);        % la ligne se dresse
%      round(h.XData, 4)              % 0.5  0.5
%
%      s = surf(peaks(20));
%      rotate(s, [1 0 0], 25);        % elle bascule autour de X
%
%   Voir aussi ROTATE3D, VIEW, SET, GET.
    if nargin < 3
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    direction = double(direction(:)');
    if numel(direction) == 2
        t = direction(1) * pi / 180;
        p = direction(2) * pi / 180;
        direction = [cos(p) * cos(t), cos(p) * sin(t), sin(p)];
    elseif numel(direction) ~= 3
        error('MATLAB:rotate:InvalidDirection', ...
              'Direction must be a two-element or three-element vector.');
    end
    if norm(direction) == 0
        return;
    end
    if nargin < 4 || isempty(origine)
        ax = ancestor(poignees(1), 'axes');
        origine = [mean(xlim(ax)), mean(ylim(ax)), mean(zlim(ax))];
    elseif numel(origine) ~= 3
        error('MATLAB:rotate:InvalidOrigin', 'Origin must be a three-element vector.');
    end
    % La rotation autour d'un axe, dans le sens de la main droite
    % (formule de Rodrigues).
    u = direction / norm(direction);
    c = cosd(angle);
    s = sind(angle);
    K = [0, -u(3), u(2); u(3), 0, -u(1); -u(2), u(1), 0];
    R = c * eye(3) + s * K + (1 - c) * (u' * u);
    for k = 1:numel(poignees)
        h = poignees(k);
        if strcmp(get(h, 'Type'), 'text')
            set(h, 'Position', tourner(get(h, 'Position'), R, origine));
            continue;
        end
        x = get(h, 'XData');
        y = get(h, 'YData');
        z = [];
        if isprop(h, 'ZData')
            z = get(h, 'ZData');
        end
        if isempty(x) || isempty(y)
            continue;
        end
        if ~isempty(z) && ~isequal(size(x), size(z)) && isvector(x) && isvector(y)
            [x, y] = meshgrid(x, y);       % une surface donnée par ses axes
        end
        plat = isempty(z);
        if plat
            z = zeros(size(x));
        end
        P = tourner([x(:), y(:), z(:)], R, origine);
        set(h, 'XData', reshape(P(:, 1), size(x)), 'YData', reshape(P(:, 2), size(x)));
        % Un tracé plan le reste tant que la rotation l'y laisse.
        if ~plat || max(abs(P(:, 3))) > 1e-12 * max([1; abs(P(:))])
            set(h, 'ZData', reshape(P(:, 3), size(x)));
        end
    end
end

function Q = tourner(P, R, origine)
    centre = double(origine(:)');
    Q = (P - centre) * R' + centre;
end
