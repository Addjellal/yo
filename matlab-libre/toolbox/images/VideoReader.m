classdef VideoReader < handle
%VIDEOREADER Lit une vidéo AVI, image par image.
%   V = VIDEOREADER(FICHIER) ouvre une vidéo : un AVI non comprimé (8, 24
%   ou 32 bits par pixel) ou Motion JPEG, comme ceux qu'écrit VIDEOWRITER.
%   Les autres codecs et conteneurs (MPEG-4, H.264, MOV…) sont refusés.
%   VIDEOREADER(FICHIER,Nom,Valeur) règle CurrentTime, Tag ou UserData.
%
%   X = READ(V) rend toutes les images, H×L×3×F en uint8 ; READ(V,K)
%   celle de rang K ; READ(V,[A B]) de A à B, où Inf est la dernière.
%   READFRAME(V) rend l'image de l'instant V.CurrentTime et avance
%   celui-ci ; HASFRAME(V) dit s'il en reste une.
%
%   VideoFormat vaut 'RGB24', 'Grayscale' (les images sont H×L×1×F) ou
%   'Indexed' (elles sont converties en couleurs vraies). Avec 'native' en
%   dernier argument, READ et READFRAME rendent, pour ces deux derniers,
%   des vues de champs cdata, les indices, et colormap.
%
%   Se lisent aussi Duration, en secondes, FrameRate, NumFrames, Height,
%   Width, BitsPerPixel, Name et Path.
%
%   Exemple :
%      v = VideoWriter('gris.avi', 'Uncompressed AVI');
%      open(v);
%      writeVideo(v, rand(32, 48, 3, 5));
%      close(v);
%      v = VideoReader('gris.avi');
%      n = 0;
%      while hasFrame(v)
%          x = readFrame(v);
%          n = n + 1;
%      end
%      n                               % 5
%      size(read(v, [2 Inf]))          % 32 48 3 4
%
%   Voir aussi VIDEOWRITER, MOVIE, FRAME2IM, IMREAD.
    properties (SetAccess = private)
        Duration = 0
        FrameRate = 0
        Name = ''
        NumFrames = 0
        Path = ''
        BitsPerPixel = 0
        Height = 0
        VideoFormat = 'RGB24'
        Width = 0
    end
    properties
        CurrentTime = 0
        Tag = ''
        UserData = []
    end
    properties (Dependent, Hidden, SetAccess = private)
        NumberOfFrames
    end
    properties (Access = private)
        numero = 0
        jeton = []        % sa disparition referme le fichier
        table = []
    end
    methods
        function v = VideoReader(fichier, varargin)
            if nargin < 1
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            chemin = char(fichier);
            if ~isfile(chemin)
                chemin = which(chemin);
            end
            if isempty(chemin) || ~isfile(chemin)
                error('MATLAB:audiovideo:VideoReader:FileNotFound', ...
                      'The file ''%s'' was not found.', char(fichier));
            end
            [s, v.jeton] = matlibre_avi_ouvrir(chemin);
            v.numero = s.Id;
            d = dir(chemin);
            v.Name = d(1).name;
            v.Path = d(1).folder;
            v.FrameRate = s.FrameRate;
            v.NumFrames = s.NumFrames;
            v.Duration = s.NumFrames / s.FrameRate;
            v.Height = s.Height;
            v.Width = s.Width;
            v.BitsPerPixel = s.BitsPerPixel;
            if s.BitsPerPixel == 8
                v.table = s.Colormap;
                v.VideoFormat = 'Indexed';
                if isequal(round(255 * s.Colormap), repmat((0:255)', 1, 3))
                    v.VideoFormat = 'Grayscale';
                end
            end
            if mod(numel(varargin), 2) ~= 0
                error('MATLAB:audiovideo:VideoReader:invalidArguments', ...
                      'Names and values must come in pairs.');
            end
            for k = 1:2:numel(varargin)
                nom = validatestring(varargin{k}, {'CurrentTime', 'Tag', 'UserData'});
                v.(nom) = varargin{k + 1};
            end
        end

        function n = get.NumberOfFrames(v)
            n = v.NumFrames;
        end

        function set.CurrentTime(v, t)
            if ~(isnumeric(t) && isscalar(t) && isreal(t) && t >= 0 && t <= v.Duration + 1e-9)
                error('MATLAB:audiovideo:VideoReader:invalidCurrentTime', ...
                      'CurrentTime must be a number from 0 to the duration of the video.');
            end
            v.CurrentTime = double(t);
        end

        function set.Tag(v, x)
            if ~(ischar(x) || (isstring(x) && isscalar(x)))
                error('MATLAB:audiovideo:VideoReader:invalidTag', ...
                      'Tag must be a character vector or a string scalar.');
            end
            v.Tag = char(x);
        end

        function b = hasFrame(v)
            b = v.rang() <= v.NumFrames;
        end

        function x = readFrame(v, varargin)
            k = v.rang();
            if k > v.NumFrames
                error('MATLAB:audiovideo:VideoReader:EndOfFile', ...
                      'No more frames available to read from file.');
            end
            x = v.lire(k, k, v.estNatif(varargin));
        end

        function x = read(v, varargin)
            bornes = [1 Inf];
            if ~isempty(varargin) && isnumeric(varargin{1})
                bornes = double(varargin{1});
                varargin(1) = [];
            end
            natif = v.estNatif(varargin);
            if ~any(numel(bornes) == [1 2])
                error('MATLAB:audiovideo:VideoReader:invalidIndex', ...
                      'The index must be a frame number, or two: the first and the last.');
            end
            bornes(bornes == Inf) = v.NumFrames;
            a = bornes(1);
            b = bornes(end);
            if ~(a >= 1 && b >= a && b <= v.NumFrames && a == fix(a) && b == fix(b))
                error('MATLAB:audiovideo:VideoReader:invalidIndex', ...
                      'Frame numbers must be increasing integers from 1 to %d.', v.NumFrames);
            end
            x = v.lire(a, b, natif);
        end

        function delete(v)
            if v.numero > 0
                matlibre_avi_fermer(v.numero);
                v.jeton = [];
                v.numero = 0;
            end
        end

        function disp(v)
            groupes = {'General Properties', {'Name', 'Path', 'Duration', 'CurrentTime', ...
                                              'NumFrames'}; ...
                       'Video Properties', {'Width', 'Height', 'FrameRate', 'BitsPerPixel', ...
                                            'VideoFormat'}};
            fprintf('  VideoReader with properties:\n');
            for g = 1:2
                s = struct();
                for nom = groupes{g, 2}
                    s.(nom{1}) = v.(nom{1});
                end
                fprintf('\n   %s:\n', groupes{g, 1});
                disp(s);
            end
        end
    end
    methods (Access = private)
        % L'image que montre l'instant CurrentTime.
        function k = rang(v)
            k = floor(v.CurrentTime * v.FrameRate + 1e-6) + 1;
        end

        function b = estNatif(~, reste)
            b = false;
            if isempty(reste)
                return
            end
            if numel(reste) > 1 || ~strcmp(reste{1}, 'native')
                error('MATLAB:audiovideo:VideoReader:invalidArguments', ...
                      'The last argument can only be ''native''.');
            end
            b = true;
        end

        function x = lire(v, a, b, natif)
            x = matlibre_avi_lire(v.numero, a, b);
            % l'instant de l'image qui suit la dernière lue
            v.CurrentTime = min(b / v.FrameRate, v.Duration);
            if strcmp(v.VideoFormat, 'RGB24')
                return
            end
            if natif
                n = b - a + 1;
                vues = struct('cdata', cell(1, n), 'colormap', v.table);
                for k = 1:n
                    vues(k).cdata = x(:, :, 1, k);
                end
                x = vues;
            elseif strcmp(v.VideoFormat, 'Indexed')
                table = uint8(round(255 * v.table));
                table(end + 1:256, :) = 0;
                y = zeros(v.Height, v.Width, 3, b - a + 1, 'uint8');
                for c = 1:3
                    y(:, :, c, :) = reshape(table(double(x(:)) + 1, c), v.Height, v.Width, 1, []);
                end
                x = y;
            end
        end
    end
end
