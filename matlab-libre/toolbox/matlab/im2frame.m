function F = im2frame(x, map)
%IM2FRAME Fait une vue d'une image.
%   F = IM2FRAME(RGB) range une image en couleurs vraies, H×L×3, dans une
%   structure de champs cdata et colormap, comme celles de GETFRAME.
%   F = IM2FRAME(X,MAP) y range une image indexée et sa palette ;
%   F = IM2FRAME(X) prend la palette de la figure courante.
%
%   Les images de classe double restent de valeurs 0 à 1 en couleurs, et
%   leurs indices, qui partent de 1, deviennent des uint8 partant de 0.
%
%   Exemple :
%      f = im2frame(zeros(4, 6, 3, 'uint8'));
%      size(f.cdata)                   % 4 6 3
%      isempty(f.colormap)             % 1
%
%   Voir aussi FRAME2IM, GETFRAME, MOVIE, VIDEOWRITER.
    if nargin < 1
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if ~(isnumeric(x) || islogical(x)) || ndims(x) > 3 || ~any(size(x, 3) == [1 3])
        error('MATLAB:im2frame:invalidImage', 'X must be an indexed or a truecolor image.');
    end
    if size(x, 3) == 3
        if nargin > 1 && ~isempty(map)
            error('MATLAB:im2frame:invalidArguments', 'A truecolor image has no colormap.');
        end
        map = [];
        if isfloat(x)
            x = uint8(round(min(max(x, 0), 1) * 255));
        end
    else
        if nargin < 2
            map = colormap;
        end
        if isfloat(x)
            x = uint8(x - 1);
        end
    end
    F = struct('cdata', x, 'colormap', map);
end
