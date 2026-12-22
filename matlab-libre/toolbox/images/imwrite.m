function imwrite(x, varargin)
%IMWRITE Écrit une image : PNG, JPEG, ou PGM et PPM en texte.
%   IMWRITE(A,FICHIER) écrit l'image A au format que dit l'extension du
%   fichier. A est en gris (M×N) ou en couleurs vraies (M×N×3) ; sa classe
%   fixe la profondeur, comme dans MATLAB : logique en 1 bit, uint8 en 8,
%   uint16 en 16 ; un double ou un single va de 0 à 1 et s'écrit en 8 bits.
%   IMWRITE(X,MAP,FICHIER) écrit une image indexée et sa palette MAP
%   (N×3, de 0 à 1) ; X en double porte des indices partant de 1, en
%   uint8 partant de 0.
%   IMWRITE(...,FORMAT) donne le format : 'png', 'jpg' ou
%   'jpeg', 'pgm', 'ppm', 'pnm'.
%
%   Options, en paires nom-valeur, pour le PNG :
%     'Alpha'     la transparence, M×N, de la classe de A ou de 0 à 1 ;
%     'BitDepth'  8 ou 16, pour une image en double ou en single.
%
%   Options, pour le JPEG, qui perd un peu de l'image :
%     'Quality'   de 0 à 100, 75 par défaut : plus haut, plus fidèle et
%                 plus gros ;
%     'Comment'   un commentaire, ou plusieurs en cellule de textes ou en
%                 tableau de chaînes.
%   Une image indexée s'y écrit en couleurs vraies. Seuls les 8 bits par
%   échantillon avec perte s'écrivent : une image uint16, 'BitDepth' 12 ou
%   16 et 'Mode','lossless' sont refusés.
%
%   Le PNG et le JPEG s'écrivent sans bibliothèque externe. TIFF et BMP
%   sont refusés en le disant, plutôt que d'écrire un autre format sous
%   un nom qui annonce celui-là.
%
%   Exemple :
%      imwrite(uint8(magic(8) * 3), 'essai.png');
%      max(max(abs(double(imread('essai.png')) - magic(8) * 3)))   % 0 : rien ne se perd
%
%   Voir aussi IMREAD, IMSHOW, PRINT.
    if nargin < 2
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    map = [];
    reste = varargin;
    if isnumeric(reste{1}) && numel(reste) >= 2
        map = double(reste{1});
        reste = reste(2:end);
    end
    nomFichier = char(reste{1});
    reste = reste(2:end);
    [~, ~, extension] = fileparts(nomFichier);
    format = lower(strrep(extension, '.', ''));
    if mod(numel(reste), 2) == 1
        % Le format donné l'emporte sur l'extension, et le nom reste tel
        % quel, comme dans MATLAB.
        format = lower(char(reste{1}));
        reste = reste(2:end);
    end
    alpha = [];
    profondeur = [];
    qualite = 75;
    mode = 'lossy';
    commentaires = {};
    for k = 1:2:numel(reste)
        switch lower(char(reste{k}))
            case 'alpha'
                alpha = reste{k + 1};
            case 'bitdepth'
                profondeur = double(reste{k + 1});
            case 'quality'
                qualite = reste{k + 1};
            case 'mode'
                mode = lower(char(reste{k + 1}));
            case 'comment'
                commentaires = cellstr(reste{k + 1});
            otherwise
                % Les autres options de MATLAB (Author, Software...) ne
                % changent pas les pixels : on les accepte sans les écrire.
        end
    end
    switch format
        case 'png'
            ecrirePng(x, map, nomFichier, alpha, profondeur);
        case {'jpg', 'jpeg'}
            ecrireJpeg(x, map, nomFichier, qualite, mode, profondeur, commentaires);
        case {'pgm', 'ppm', 'pnm', ''}
            ecrireTexte(x, nomFichier);
        otherwise
            error('MATLAB:imagesci:imwrite:fileFormat', ...
                  ['IMWRITE writes PNG, JPEG and the PGM and PPM text formats; the ''%s'' ' ...
                   'format is not supported in MatLibre.'], format);
    end
end

function ecrirePng(x, map, nomFichier, alpha, profondeur)
    if ~isempty(map)
        if isfloat(x)
            x = uint8(x - 1);   % indices de MATLAB, partant de 1
        else
            x = uint8(x);
        end
        matlibre_png_ecrire(x, nomFichier, map, []);
        return
    end
    if isfloat(x)
        x = min(max(double(x), 0), 1);
        if isequal(profondeur, 16)
            x = uint16(round(x * 65535));
        else
            x = uint8(round(x * 255));
        end
    elseif ~(islogical(x) || isa(x, 'uint8') || isa(x, 'uint16'))
        error('MATLAB:imagesci:writepng:invalidClass', ...
              'PNG images must be logical, uint8, uint16, single or double; not %s.', class(x));
    end
    if ~isempty(alpha)
        if isfloat(alpha) || islogical(alpha)
            alpha = min(max(double(alpha), 0), 1);
            if isa(x, 'uint16')
                alpha = uint16(round(alpha * 65535));
            else
                alpha = uint8(round(alpha * 255));
            end
        end
        if islogical(x)
            x = uint8(x) * 255;
        end
    end
    matlibre_png_ecrire(x, nomFichier, [], alpha);
end

function ecrireJpeg(x, map, nomFichier, qualite, mode, profondeur, commentaires)
    if ~(isnumeric(qualite) && isscalar(qualite) && isreal(qualite) && qualite >= 0 && ...
         qualite <= 100)
        error('MATLAB:imagesci:writejpg:badQualityValue', ...
              'Quality must be a number from 0 to 100.');
    end
    if ~strcmp(mode, 'lossy') || ~(isempty(profondeur) || isequal(profondeur, 8)) || ...
            (isa(x, 'uint16') && isempty(map))
        error('MATLAB:imagesci:writejpg:unsupportedBitDepth', ...
              ['MatLibre writes lossy JPEG images with 8 bits per sample only; convert the ' ...
               'image with IM2UINT8, or write it as PNG.']);
    end
    if ~(islogical(x) || isfloat(x) || isinteger(x))
        error('MATLAB:imagesci:writejpg:unsupportedDataType', ...
              'JPEG images must be logical, uint8, single or double; not %s.', class(x));
    end
    if ~isempty(map)
        % le JPEG n'a pas de palette : « imwrite converts indexed images to
        % RGB before writing data to JPEG files »
        x = double(x) + ~isfloat(x);
        x = reshape(map(min(max(x(:), 1), size(map, 1)), :), [size(x, 1), size(x, 2), 3]);
    end
    if isfloat(x) || islogical(x)
        x = uint8(round(min(max(double(x), 0), 1) * 255));
    elseif ~isa(x, 'uint8')
        error('MATLAB:imagesci:writejpg:unsupportedDataType', ...
              'JPEG images must be logical, uint8, single or double; not %s.', class(x));
    end
    matlibre_jpeg_ecrire(x, nomFichier, double(qualite), commentaires);
end

function ecrireTexte(x, nomFichier)
    x = im2double(x);
    fid = fopen(nomFichier, 'w');
    if fid < 0
        error('MATLAB:imagesci:imwrite:fileOpen', 'Cannot open ''%s''.', nomFichier);
    end
    [h, l, c] = size(x);
    if c == 3
        fprintf(fid, 'P3\n%d %d\n255\n', l, h);
        for i = 1:h
            for j = 1:l
                fprintf(fid, '%d %d %d ', round(255*x(i,j,1)), ...
                        round(255*x(i,j,2)), round(255*x(i,j,3)));
            end
            fprintf(fid, '\n');
        end
    else
        fprintf(fid, 'P2\n%d %d\n255\n', l, h);
        for i = 1:h
            for j = 1:l
                fprintf(fid, '%d ', round(255 * x(i, j)));
            end
            fprintf(fid, '\n');
        end
    end
    fclose(fid);
end
