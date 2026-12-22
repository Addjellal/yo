classdef VideoWriter < handle
%VIDEOWRITER Écrit une vidéo AVI, image par image.
%   V = VIDEOWRITER(FICHIER) prépare une vidéo « Motion JPEG AVI », où
%   chaque image est un JPEG. V = VIDEOWRITER(FICHIER,PROFIL) choisit :
%     'Motion JPEG AVI'   comprimé avec perte, 75 de qualité ;
%     'Uncompressed AVI'  en couleurs vraies, sans perte ;
%     'Indexed AVI'       des indices et une palette de 256 couleurs ;
%     'Grayscale AVI'     en niveaux de gris, sans perte.
%   L'extension .avi s'ajoute à un nom qui ne l'a pas. Les profils
%   'MPEG-4', 'Motion JPEG 2000' et 'Archival' de MATLAB sont refusés :
%   leurs codecs manquent à MatLibre.
%
%   OPEN(V) crée le fichier, ou efface son contenu ; WRITEVIDEO(V,IMAGE)
%   ajoute une image ou plusieurs ; CLOSE(V) finit le fichier.
%
%   Avant OPEN se règlent FrameRate (30 images par seconde), Quality (de 0
%   à 100, pour Motion JPEG) et Colormap (P×3, pour 'Indexed AVI', à moins
%   que la première vue écrite n'ait la sienne). Duration, FrameCount,
%   Height, Width, ColorChannels, VideoBitsPerPixel, VideoFormat,
%   VideoCompressionMethod, FileFormat, Filename et Path se lisent.
%
%   IMAGE est H×L (gris ou indices), H×L×3, ou une suite H×L×1×F ou
%   H×L×3×F, en uint8, ou en single ou double de 0 à 1 ; ou les vues que
%   rend GETFRAME. Toutes les images d'une vidéo ont la même taille.
%
%   Exemple :
%      v = VideoWriter('onde.avi');
%      v.FrameRate = 10;
%      open(v);
%      for k = 1:20
%          plot(sin((1:100) / 10 + k / 5));
%          writeVideo(v, getframe(gcf));
%      end
%      close(v);
%      v.Duration                      % 2
%
%   Voir aussi VIDEOREADER, GETFRAME, IM2FRAME, MOVIE, IMWRITE.
    properties (SetAccess = private)
        Duration = 0
        FileFormat = 'avi'
        Filename = ''
        Path = ''
        FrameCount = 0
        Height = []
        Width = []
        ColorChannels = 3
        VideoBitsPerPixel = 24
        VideoCompressionMethod = 'None'
        VideoFormat = 'RGB24'
    end
    properties
        Colormap = []
        FrameRate = 30
        Quality = 75
    end
    properties (Access = private)
        genre = 'couleur'
        numero = 0        % 0 : pas ouvert
        jeton = []        % sa disparition referme le fichier
        fige = false
    end
    methods
        function v = VideoWriter(fichier, profil)
            if nargin < 1
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            if ~((ischar(fichier) || (isstring(fichier) && isscalar(fichier))) && strlength(fichier) > 0)
                error('MATLAB:audiovideo:VideoWriter:invalidFilename', ...
                      'The file name must be a nonempty character vector or string scalar.');
            end
            if nargin < 2
                profil = 'Motion JPEG AVI';
            end
            switch lower(char(profil))
                case 'motion jpeg avi'
                    v.genre = 'jpeg';
                    v.VideoCompressionMethod = 'Motion JPEG';
                case 'uncompressed avi'
                case {'indexed avi', 'grayscale avi'}
                    v.genre = 'palette';
                    v.ColorChannels = 1;
                    v.VideoBitsPerPixel = 8;
                    v.VideoFormat = 'Indexed';
                    if strcmpi(profil, 'grayscale avi')
                        v.VideoFormat = 'Grayscale';
                    end
                case {'mpeg-4', 'motion jpeg 2000', 'archival'}
                    error('MatLibre:VideoWriter:unsupportedProfile', ...
                          ['MatLibre does not write ''%s'' videos; use ''Motion JPEG AVI'', ' ...
                           '''Uncompressed AVI'', ''Indexed AVI'' or ''Grayscale AVI''.'], profil);
                otherwise
                    error('MATLAB:audiovideo:VideoWriter:invalidProfile', ...
                          'The profile ''%s'' is not valid.', profil);
            end
            [dossier, nom, extension] = fileparts(char(fichier));
            if ~strcmpi(extension, '.avi')
                extension = [extension '.avi'];
            end
            if isempty(dossier)
                dossier = pwd;
            elseif ~isfolder(dossier)
                error('MATLAB:audiovideo:VideoWriter:folderNotFound', ...
                      'The folder ''%s'' does not exist.', dossier);
            else
                ici = dir(dossier);
                dossier = ici(1).folder;
            end
            v.Filename = [nom extension];
            v.Path = dossier;
        end

        function set.FrameRate(v, x)
            v.modifiable('FrameRate');
            if ~(isnumeric(x) && isscalar(x) && isreal(x) && x > 0 && isfinite(x))
                error('MATLAB:audiovideo:VideoWriter:invalidFrameRate', ...
                      'FrameRate must be a positive number.');
            end
            v.FrameRate = double(x);
        end

        function set.Quality(v, x)
            v.modifiable('Quality');
            if ~strcmp(v.VideoCompressionMethod, 'Motion JPEG')
                error('MATLAB:audiovideo:VideoWriter:noQuality', ...
                      'Only the ''Motion JPEG AVI'' profile has a Quality.');
            end
            if ~(isnumeric(x) && isscalar(x) && isreal(x) && x >= 0 && x <= 100 && x == fix(x))
                error('MATLAB:audiovideo:VideoWriter:invalidQuality', ...
                      'Quality must be an integer from 0 to 100.');
            end
            v.Quality = double(x);
        end

        function set.Colormap(v, x)
            v.modifiable('Colormap');
            if ~strcmp(v.VideoFormat, 'Indexed')
                error('MATLAB:audiovideo:VideoWriter:noColormap', ...
                      'Only the ''Indexed AVI'' profile has a Colormap.');
            end
            v.Colormap = VideoWriter.palette(x);
        end

        function open(v)
            if v.numero > 0
                return
            end
            [v.numero, v.jeton] = matlibre_avi_creer(fullfile(v.Path, v.Filename), v.genre, ...
                                                     v.FrameRate, v.Quality, ...
                                                     v.tablePalette(), 2^30);
            v.fige = true;
            v.FrameCount = 0;
            v.Duration = 0;
            v.Height = [];
            v.Width = [];
        end

        function writeVideo(v, image)
            if nargin < 2
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            if v.numero == 0
                error('MATLAB:audiovideo:VideoWriter:notOpen', ...
                      'OPEN must be called before writing video data.');
            end
            if isstruct(image)
                if ~all(isfield(image, {'cdata', 'colormap'}))
                    error('MATLAB:audiovideo:VideoWriter:invalidFrame', ...
                          'A frame must be a structure with the fields cdata and colormap.');
                end
                for k = 1:numel(image)
                    v.ajouterVue(image(k));
                end
                return
            end
            if ndims(image) > 4 || ~any(size(image, 3) == [1 3])
                error('MATLAB:audiovideo:VideoWriter:invalidDimensions', ...
                      'IMG must be an array of size H-by-W, H-by-W-by-3, H-by-W-by-1-by-F or H-by-W-by-3-by-F.');
            end
            image = v.enOctets(image);
            for k = 1:size(image, 4)
                v.ajouter(image(:, :, :, k));
            end
        end

        function close(v)
            if v.numero > 0
                n = v.numero;
                v.numero = 0;
                matlibre_avi_fermer(n);
                v.jeton = [];
            end
        end

        function delete(v)
            v.close();
        end

        function disp(v)
            noms = {'Duration', 'ColorChannels', 'Colormap', 'FileFormat', 'Filename', ...
                    'FrameCount', 'FrameRate', 'Height', 'Path', 'Quality', ...
                    'VideoBitsPerPixel', 'VideoCompressionMethod', 'VideoFormat', 'Width'};
            if ~strcmp(v.VideoFormat, 'Indexed')
                noms(strcmp(noms, 'Colormap')) = [];
            end
            if ~strcmp(v.VideoCompressionMethod, 'Motion JPEG')
                noms(strcmp(noms, 'Quality')) = [];
            end
            s = struct();
            for k = 1:numel(noms)
                s.(noms{k}) = v.(noms{k});
            end
            fprintf('  VideoWriter\n\n');
            disp(s);
        end
    end
    methods (Access = private)
        function modifiable(v, nom)
            if v.fige
                error('MATLAB:audiovideo:VideoWriter:readOnlyAfterOpen', ...
                      '%s cannot be changed after OPEN is called.', nom);
            end
        end

        % La table de couleurs que porte le fichier.
        function p = tablePalette(v)
            p = zeros(0, 3);
            if strcmp(v.VideoFormat, 'Grayscale')
                p = repmat((0:255)' / 255, 1, 3);
            elseif strcmp(v.VideoFormat, 'Indexed')
                p = v.Colormap;
            end
        end

        function ajouterVue(v, vue)
            if isempty(vue.colormap) || size(vue.cdata, 3) == 3
                % « colormap is ignored » pour une image H×L×3
                v.writeVideo(vue.cdata);
                return
            end
            if ~ismatrix(vue.cdata)
                error('MATLAB:audiovideo:VideoWriter:invalidFrame', ...
                      'cdata must be two-dimensional when colormap is not empty.');
            end
            switch v.VideoFormat
                case 'Indexed'
                    if isempty(v.Colormap)
                        % la palette de la première vue est celle du fichier
                        v.fige = false;
                        v.Colormap = vue.colormap;
                        matlibre_avi_fermer(v.numero);
                        v.numero = 0;
                        v.open();
                    end
                    v.writeVideo(vue.cdata);
                case 'Grayscale'
                    v.writeVideo(vue.cdata);
                otherwise
                    indices = vue.cdata;
                    if ~isfloat(indices)
                        indices = double(indices) + 1;
                    end
                    v.writeVideo(ind2rgb(indices, VideoWriter.palette(vue.colormap)));
            end
        end

        function x = enOctets(v, x)
            if ~(isa(x, 'uint8') || isfloat(x)) || ~isreal(x)
                error('MATLAB:audiovideo:VideoWriter:invalidDataType', ...
                      'IMG must be of class uint8, single or double.');
            end
            if isempty(x)
                error('MATLAB:audiovideo:VideoWriter:invalidDimensions', ...
                      'IMG must not be empty.');
            end
            if v.ColorChannels == 1 && size(x, 3) ~= 1
                error('MATLAB:audiovideo:VideoWriter:invalidDimensions', ...
                      'This profile needs images with one color channel.');
            end
            if isa(x, 'uint8')
                return
            end
            if strcmp(v.VideoFormat, 'Indexed')
                % des indices : le premier est 1 en flottant, 0 en uint8
                if any(x(:) < 1 | x(:) > 256 | x(:) ~= fix(x(:)))
                    error('MATLAB:audiovideo:VideoWriter:invalidIndices', ...
                          'Indices of class single or double must be integers from 1 to 256.');
                end
                x = uint8(x - 1);
                return
            end
            if ~all(x(:) >= 0 & x(:) <= 1)
                error('MATLAB:audiovideo:VideoWriter:invalidDoubleData', ...
                      'IMG of class single or double must be in the range [0,1].');
            end
            x = uint8(round(double(x) * 255));
        end

        function ajouter(v, x)
            if strcmp(v.VideoFormat, 'Indexed') && isempty(v.Colormap)
                error('MATLAB:audiovideo:VideoWriter:noColormap', ...
                      'Set the Colormap property before writing indexed images.');
            end
            if v.FrameCount > 0 && ~isequal([size(x, 1) size(x, 2)], [v.Height v.Width])
                error('MATLAB:audiovideo:VideoWriter:invalidDimensions', ...
                      'Frame must be %d by %d.', v.Width, v.Height);
            end
            if v.ColorChannels == 3 && size(x, 3) == 1
                x = repmat(x, 1, 1, 3);
            end
            matlibre_avi_ajouter(v.numero, x);
            v.Height = size(x, 1);
            v.Width = size(x, 2);
            v.FrameCount = v.FrameCount + 1;
            v.Duration = v.FrameCount / v.FrameRate;
        end
    end
    methods (Static, Hidden)
        function p = palette(x)
            if isa(x, 'uint8')
                x = double(x) / 255;
            end
            if ~(isfloat(x) && isreal(x) && ismatrix(x) && size(x, 2) == 3 && ...
                 size(x, 1) >= 1 && size(x, 1) <= 256 && all(x(:) >= 0 & x(:) <= 1))
                error('MATLAB:audiovideo:VideoWriter:invalidColormap', ...
                      'A colormap must be a P-by-3 matrix of values from 0 to 1, with 256 rows at most.');
            end
            p = double(x);
        end
    end
end
