function info = imfinfo(nomFichier, format)
%IMFINFO Ce que dit l'en-tête d'un fichier image, sans lire ses pixels.
%   INFO = IMFINFO(FICHIER) rend une structure : Filename, FileModDate,
%   FileSize en octets, Format ('png', 'jpg', 'pgm' ou 'ppm'),
%   FormatVersion, Width et Height en pixels, BitDepth en bits par pixel,
%   ColorType ('grayscale', 'truecolor' ou 'indexed'), et
%   AutoOrientedWidth et AutoOrientedHeight, la taille une fois l'image
%   tournée comme le dit son étiquette Exif Orientation.
%   IMFINFO(FICHIER,FORMAT) essaie aussi FICHIER.FORMAT.
%
%   Un JPEG porte de plus NumberOfSamples (1, 3 ou 4 composantes),
%   CodingMethod ('Huffman'), CodingProcess ('Sequential' ou
%   'Progressive'), Comment, une cellule de textes, et Orientation si le
%   fichier a cette étiquette avec une autre valeur que 1.
%
%   Exemple :
%      imwrite(zeros(30, 40, 3), 'essai.jpg', 'Comment', 'noir');
%      info = imfinfo('essai.jpg');
%      [info.Height info.Width info.BitDepth]    % 30 40 24
%      info.Comment{1}                           % 'noir'
%
%   Voir aussi IMREAD, IMWRITE.
    if nargin < 1
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    nomFichier = char(nomFichier);
    if ~isfile(nomFichier) && nargin > 1 && isfile([nomFichier '.' char(format)])
        nomFichier = [nomFichier '.' char(format)];
    end
    if ~isfile(nomFichier)
        error('MATLAB:imagesci:imfinfo:fileOpen', ...
              'Unable to open file "%s" for reading.', nomFichier);
    end
    genre = matlibre_image_format(nomFichier);
    if isempty(genre)
        error('MATLAB:imagesci:imfinfo:whatFormat', ...
              'Unable to determine the file format of ''%s''.', nomFichier);
    end
    d = dir(nomFichier);
    info = struct('Filename', nomFichier, 'FileModDate', d(1).date, 'FileSize', d(1).bytes, ...
                  'Format', genre, 'FormatVersion', '', 'Width', 0, 'Height', 0, ...
                  'BitDepth', 0, 'ColorType', '', 'FormatSignature', '');
    orientation = 1;
    switch genre
        case 'jpg'
            e = matlibre_jpeg_entete(nomFichier);
            info.Width = e.Width;
            info.Height = e.Height;
            info.BitDepth = e.Precision * e.NumberOfSamples;
            types = {'grayscale', '', 'truecolor', 'CMYK'};
            info.ColorType = types{e.NumberOfSamples};
            info.NumberOfSamples = e.NumberOfSamples;
            info.CodingMethod = 'Huffman';
            procedes = {'Sequential', 'Progressive'};
            info.CodingProcess = procedes{1 + e.Progressive};
            info.Comment = e.Comment;
            orientation = e.Orientation;
            if orientation ~= 1
                info.Orientation = orientation;
            end
        case 'png'
            fid = fopen(nomFichier, 'r');
            octets = fread(fid, 29, 'uint8')';
            fclose(fid);
            if numel(octets) < 29
                error('MATLAB:imagesci:png:invalidFile', ...
                      'Unable to read the PNG file ''%s'': it is truncated.', nomFichier);
            end
            info.FormatSignature = octets(1:8);
            info.Width = octets(17:20) * 256 .^ (3:-1:0)';
            info.Height = octets(21:24) * 256 .^ (3:-1:0)';
            canaux = [1 0 3 1 2 0 4];
            types = {'grayscale', '', 'truecolor', 'indexed', 'grayscale', '', 'truecolor'};
            info.BitDepth = octets(25) * canaux(octets(26) + 1);
            info.ColorType = types{octets(26) + 1};
        otherwise
            texte = regexprep(fileread(nomFichier), '#[^\n]*', ' ');
            v = sscanf(texte(3:end), '%d', 3);
            info.FormatSignature = texte(1:2);
            info.Width = v(1);
            info.Height = v(2);
            bits = 8 * (1 + (v(3) > 255));
            if strcmp(genre, 'ppm')
                info.BitDepth = 3 * bits;
                info.ColorType = 'truecolor';
            else
                info.BitDepth = bits;
                info.ColorType = 'grayscale';
            end
    end
    info.AutoOrientedWidth = info.Width;
    info.AutoOrientedHeight = info.Height;
    if orientation >= 5
        info.AutoOrientedWidth = info.Height;
        info.AutoOrientedHeight = info.Width;
    end
end
