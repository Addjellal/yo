function movie(varargin)
%MOVIE Joue les vues d'une animation.
%   MOVIE(M) joue une fois les vues M, un tableau de structures de champs
%   cdata et colormap que rend GETFRAME ou IM2FRAME, au centre de l'axe
%   courant. MOVIE(M,N) les joue N fois ; si N est négatif, chaque tour va
%   puis revient. Si N est un vecteur, son premier élément est le nombre de
%   tours et les suivants, les rangs des vues à jouer.
%   MOVIE(M,N,FPS) joue FPS vues par seconde, 12 par défaut.
%   MOVIE(H,...) joue dans l'axe ou la figure H, et MOVIE(H,M,N,FPS,LOC)
%   place le coin inférieur gauche des vues à LOC(1:2) pixels de celui
%   de H.
%
%   L'appel rend la main à la fin ; Ctrl+C l'interrompt. Les vues passent
%   par-dessus la figure, qui reparaît ensuite.
%
%   Exemple :
%      for k = 1:10
%          plot(sin((1:100) / 10 + k));
%          M(k) = getframe;
%      end
%      movie(M, 1, 30);
%
%   Voir aussi GETFRAME, IM2FRAME, VIDEOWRITER, COMET, ANIMATEDLINE.
    if nargin < 1
        error('MATLAB:movie:NotEnoughInputs', 'Not enough input arguments.');
    end
    objet = [];
    if ~isstruct(varargin{1})
        objet = varargin{1};
        varargin(1) = [];
    end
    if isempty(varargin) || ~isstruct(varargin{1}) || ...
            ~all(isfield(varargin{1}, {'cdata', 'colormap'}))
        error('MATLAB:movie:invalidMovie', ...
              'M must be an array of frames, as GETFRAME returns them.');
    end
    M = varargin{1};
    varargin(1) = [];
    varargin(end + 1:3) = {[]};
    [n, fps, coin] = varargin{1:3};
    if isempty(n), n = 1; end
    if isempty(fps), fps = 12; end
    if ~(isnumeric(n) && isreal(n) && all(n(:) == fix(n(:))))
        error('MATLAB:movie:invalidRepeat', 'N must hold integers.');
    end
    if ~(isnumeric(fps) && isscalar(fps) && isreal(fps) && fps > 0)
        error('MATLAB:movie:invalidRate', 'FPS must be a positive number.');
    end
    rangs = 1:numel(M);
    if numel(n) > 1
        rangs = reshape(n(2:end), 1, []);
        if any(rangs < 1 | rangs > numel(M))
            error('MATLAB:movie:invalidFrame', 'Frame numbers must be between 1 and %d.', numel(M));
        end
    end
    if n(1) < 0
        rangs = [rangs flip(rangs)];
    end
    if isempty(rangs) || n(1) == 0
        return
    end
    for k = 1:numel(M)
        M(k).cdata = enCouleurs(M(k));
    end

    % L'objet, en pixels de la figure : [gauche bas largeur hauteur].
    if isempty(objet)
        objet = gca;
    end
    if isgraphics(objet, 'figure')
        fig = objet;
        if isnumeric(fig), fig = figure(fig); end
        avant = get(fig, 'CurrentAxes');
        taille = get(fig, 'Position');
        zone = [0 0 taille(3:4)];
    else
        fig = get(objet, 'Parent');
        avant = get(fig, 'CurrentAxes');
        taille = get(fig, 'Position');
        unites = get(objet, 'Units');
        set(objet, 'Units', 'normalized');
        zone = get(objet, 'Position') .* taille([3 4 3 4]);
        set(objet, 'Units', unites);
        % la boîte de l'axe est à l'intérieur de sa case
        [~, dedans] = caseAutour([0 0 0 0], zone(3:4));
        zone = [zone(1:2) + dedans(1:2), dedans(3:4)];
    end
    [h, l, ~] = size(M(1).cdata);
    if isempty(coin)
        place = [zone(1:2) + (zone(3:4) - [l h]) / 2, l, h];
    else
        place = [zone(1:2) + reshape(double(coin(1:2)), 1, 2), l, h];
    end
    ecran = axes('Parent', fig, 'Position', caseAutour(place) ./ taille([3 4 3 4]));
    remise = onCleanup(@() ranger(ecran, avant));
    debut = tic;
    joues = 0;
    for tour = 1:abs(n(1))
        for k = rangs
            % La vue suivante attend son heure ; en retard, elle part tout
            % de suite.
            pause(max(0, joues / fps - toc(debut)));
            image(ecran, M(k).cdata);
            axis(ecran, 'off');
            drawnow;
            joues = joues + 1;
        end
    end
    pause(max(0, joues / fps - toc(debut)));
end

function x = enCouleurs(vue)
    x = vue.cdata;
    if size(x, 3) == 1 && ~isempty(vue.colormap)
        if ~isfloat(x), x = double(x) + 1; end
        x = uint8(round(255 * ind2rgb(x, vue.colormap)));
    end
end

function ranger(ecran, avant)
    if isvalid(ecran)
        delete(ecran);
    end
    if ~isempty(avant) && isgraphics(avant)
        axes(avant);
    end
end

% La case d'un axe, en pixels, dont la boîte est PLACE ; et la boîte d'une
% case de taille TAILLE. Les marges sont celles de dessinerAxe (Dessin.cpp).
function [case_, boite] = caseAutour(place, taille)
    function b = interieur(t)
        g = min(70, 0.22 * t(1));
        d = min(30, 0.10 * t(1));
        haut = min(40, 0.16 * t(2));
        bas = min(50, 0.22 * t(2));
        b = [g, bas, t(1) - g - d, t(2) - haut - bas];
    end
    if nargin > 1
        boite = interieur(taille);
    end
    % la case croît avec sa boîte : quelques pas suffisent
    t = place(3:4) + [100 90];
    for k = 1:60
        b = interieur(t);
        t = max(1, t + place(3:4) - b(3:4));
    end
    b = interieur(t);
    case_ = [place(1:2) - b(1:2), t];
end
