function movegui(varargin)
%MOVEGUI Place une figure à l'écran.
%   MOVEGUI(H,LIEU) place la figure H, ou celle qui contient l'objet H,
%   sans changer sa taille. LIEU vaut 'north', 'south', 'east', 'west',
%   'northeast', 'northwest', 'southeast', 'southwest', 'center' ou
%   'onscreen' : ramenée dans l'écran si elle en sort.
%   MOVEGUI(H,[X Y]) la place à X pixels du bord gauche et Y du bord bas ;
%   négatifs, ils comptent depuis le bord droit et le bord haut.
%
%   MOVEGUI(LIEU) agit sur la figure courante, et MOVEGUI(H) vaut
%   MOVEGUI(H,'onscreen'). L'écran est celui de get(groot,'ScreenSize').
%
%   Exemple :
%      f = figure('Position', [0 0 400 300]);
%      movegui(f, [10 20]);
%      f.Position                      % 10 20 400 300
%
%   Voir aussi FIGURE, UIFIGURE, GROOT.
    narginchk(0, 2);
    lieu = 'onscreen';
    h = [];
    for k = 1:nargin
        a = varargin{k};
        if ischar(a) || isstring(a) || (isnumeric(a) && numel(a) == 2)
            lieu = a;
        else
            h = a;
        end
    end
    if isempty(h)
        h = gcf;
    elseif isnumeric(h)
        h = figure(h);
    end
    while ~isgraphics(h, 'figure')
        h = get(h, 'Parent');
        if isempty(h)
            error('MATLAB:movegui:InvalidHandle', 'H must be a figure or an object in a figure.');
        end
    end
    ecran = get(groot, 'ScreenSize');
    p = get(h, 'Position');
    reste = ecran(3:4) - p(3:4);        % la place libre, à droite et en haut
    if isnumeric(lieu)
        xy = reshape(double(lieu), 1, 2);
        negatif = xy < 0;
        xy(negatif) = reste(negatif) + xy(negatif);
    else
        noms = {'north', 'south', 'east', 'west', 'northeast', 'northwest', 'southeast', ...
                'southwest', 'center', 'onscreen'};
        lieu = validatestring(lieu, noms, 'movegui');
        if strcmp(lieu, 'onscreen')
            xy = max(0, min(p(1:2), reste));
        else
            xy = reste / 2;
            if contains(lieu, 'west'), xy(1) = 0; end
            if contains(lieu, 'east'), xy(1) = reste(1); end
            if startsWith(lieu, 'north'), xy(2) = reste(2); end
            if startsWith(lieu, 'south'), xy(2) = 0; end
        end
    end
    set(h, 'Position', [round(xy) p(3:4)]);
end
