function [x, map, alpha] = imread(nomFichier, varargin)
%IMREAD Lit une image : PNG, JPEG, et PGM ou PPM en texte (P2 et P3).
%   X = IMREAD(FICHIER) lit l'image. Le format se reconnaît au contenu du
%   fichier, non à son nom. IMREAD(FICHIER,FORMAT) donne le format ; si
%   FICHIER n'existe pas tel quel, IMREAD essaie FICHIER.FORMAT, comme
%   MATLAB.
%
%   [X,MAP] = IMREAD(...) rend aussi la palette d'une image indexée, en
%   doubles de 0 à 1 ; X porte alors les indices, partant de zéro.
%   [X,MAP,ALPHA] = IMREAD(...) rend aussi la transparence d'un PNG qui en
%   porte une, de la classe de X ; vide sinon.
%
%   X = IMREAD(...,'AutoOrient',TF) applique, si TF est vrai, l'orientation
%   qu'un appareil photo a notée dans un JPEG (l'étiquette Exif
%   Orientation) : l'image est tournée ou retournée comme elle doit être
%   vue. Par défaut, false : les pixels tels qu'ils sont rangés.
%
%   La classe rendue suit la profondeur du fichier, comme dans MATLAB : un
%   PNG de 1 bit en gris donne un tableau logique, de 2 à 8 bits un uint8,
%   de 16 bits un uint16 ; un PGM ou un PPM uint8 jusqu'à 255, uint16
%   au-delà. Une image entière et une image flottante ne se traitent pas
%   de la même façon, et IM2DOUBLE existe pour passer de l'une à l'autre.
%
%   Le PNG se lit entier — gris, couleur, palette, alpha, de 1 à 16 bits,
%   entrelacé ou non —, et le JPEG à 8 bits par échantillon, de base ou
%   progressif, en gris, en couleurs vraies ou en CMJN (M×N×4), sans
%   bibliothèque externe. TIFF et BMP ne se lisent pas encore.
%
%   Exemple :
%      imwrite(uint8(magic(8) * 4), 'essai.png');
%      x = imread('essai.png');
%      class(x)                        % uint8
%      isequal(x, uint8(magic(8) * 4)) % true
%
%   Voir aussi IMWRITE, IMFINFO, IM2DOUBLE, IMSHOW.
    map = [];
    alpha = [];
    format = '';
    orienter = false;
    if mod(numel(varargin), 2) == 1
        format = char(varargin{1});
        varargin = varargin(2:end);
    end
    for k = 1:2:numel(varargin)
        nom = char(varargin{k});
        if ~strcmpi(nom, 'AutoOrient')
            error('MATLAB:imagesci:imread:unrecognizedParameter', ...
                  'MatLibre does not support the ''%s'' argument of imread.', nom);
        end
        orienter = varargin{k + 1};
        if ~(isscalar(orienter) && (islogical(orienter) || isnumeric(orienter)))
            error('MATLAB:imagesci:imread:AutoOrient', 'AutoOrient must be true or false.');
        end
    end
    nomFichier = char(nomFichier);
    if ~isfile(nomFichier)
        if ~isempty(format) && isfile([nomFichier '.' format])
            nomFichier = [nomFichier '.' format];
        else
            error('MATLAB:imagesci:imread:fileDoesNotExist', 'File "%s" does not exist.', ...
                  nomFichier);
        end
    end
    % Le format se reconnaît au contenu, non au nom ni à FORMAT.
    switch matlibre_image_format(nomFichier)
        case 'png'
            [x, map, alpha] = matlibre_png_lire(nomFichier);
            return
        case 'jpg'
            [x, tronque, orientation] = matlibre_jpeg_lire(nomFichier);
            if tronque
                warning('MATLAB:imagesci:jpg:truncated', ...
                        ['The JPEG file ''%s'' ends before its image does: the missing ' ...
                         'part is gray.'], nomFichier);
            end
            if orienter
                x = tourner(x, orientation);
            end
            return
    end
    texte = fileread(nomFichier);
    jetons = strsplit(strtrim(regexprep(texte, '#[^\n]*', ' ')));
    if isempty(jetons)
        error('images:imread:vide', 'File ''%s'' is empty.', nomFichier);
    end
    entete = strtrim(jetons{1});
    if ~any(strcmp(entete, {'P2', 'P3'}))
        error('MATLAB:imagesci:imread:fileFormat', ...
              ['Unable to determine the file format of ''%s'': MatLibre reads PNG, ' ...
               'JPEG, and the plain-text PGM and PPM formats (P2 and P3).'], nomFichier);
    end
    nombres = str2double(jetons(2:end));
    nombres = nombres(~isnan(nombres));
    if numel(nombres) < 3
        error('images:imread:entete', ...
              'The header of ''%s'' is incomplete.', nomFichier);
    end
    l = nombres(1);
    h = nombres(2);
    maxi = nombres(3);
    donnees = nombres(4:end);
    if strcmp(entete, 'P3')
        attendu = h * l * 3;
    else
        attendu = h * l;
    end
    if numel(donnees) < attendu
        error('images:imread:tronque', ...
              'File ''%s'' declares %d values but holds only %d.', ...
              nomFichier, attendu, numel(donnees));
    end
    donnees = donnees(1:attendu);
    if strcmp(entete, 'P3')
        % Les valeurs sont rangées par pixel, canal par canal, ligne par
        % ligne : c'est l'ordre du fichier, non celui de MATLAB.
        cube = reshape(donnees, 3, l, h);
        x = permute(cube, [3 2 1]);
    else
        x = reshape(donnees, l, h).';
    end
    if maxi <= 255
        x = uint8(x * 255 / maxi);
    else
        x = uint16(x * 65535 / maxi);
    end
end

% L'orientation Exif, selon la table de la page d'IMREAD : un
% retournement gauche-droite pour 2, 4, 5 et 7, puis une rotation.
function x = tourner(x, orientation)
    if any(orientation == [2 4 5 7])
        x = flip(x, 2);
    end
    switch orientation
        case {3, 4}
            x = rot90(x, 2);
        case {5, 8}
            x = rot90(x);
        case {6, 7}
            x = rot90(x, -1);
    end
end
