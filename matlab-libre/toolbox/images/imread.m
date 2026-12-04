function [x, map, alpha] = imread(nomFichier, format)
%IMREAD Lit une image : PNG, et PGM ou PPM en texte (P2 et P3).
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
%   La classe rendue suit la profondeur du fichier, comme dans MATLAB : un
%   PNG de 1 bit en gris donne un tableau logique, de 2 à 8 bits un uint8,
%   de 16 bits un uint16 ; un PGM ou un PPM uint8 jusqu'à 255, uint16
%   au-delà. Une image entière et une image flottante ne se traitent pas
%   de la même façon, et IM2DOUBLE existe pour passer de l'une à l'autre.
%
%   Le PNG se lit entier — gris, couleur, palette, alpha, de 1 à 16 bits,
%   entrelacé ou non — sans bibliothèque externe. JPEG, TIFF et BMP ne se
%   lisent pas encore.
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
    nomFichier = char(nomFichier);
    if ~isfile(nomFichier) && ~(nargin > 1 && ~isempty(format) && ...
                                isfile([nomFichier '.' char(format)]))
        error('MATLAB:imagesci:imread:fileDoesNotExist', 'File "%s" does not exist.', ...
              nomFichier);
    end
    if nargin > 1 && ~isempty(format) && ~isfile(nomFichier) && ...
            isfile([nomFichier '.' char(format)])
        nomFichier = [nomFichier '.' char(format)];
    end
    if estPng(nomFichier)
        [x, map, alpha] = matlibre_png_lire(nomFichier);
        return
    end
    if nargin > 1 && ~isempty(format)
        % Le format se déduit du contenu ; l'argument est accepté pour la
        % compatibilité, et seuls le PGM et le PPM se lisent de toute façon.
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
               'and the plain-text PGM and PPM formats (P2 and P3).'], nomFichier);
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

% Un PNG commence par sa signature de huit octets.
function oui = estPng(nomFichier)
    oui = false;
    fid = fopen(nomFichier, 'r');
    if fid < 0
        return
    end
    signature = fread(fid, 8, 'uint8');
    fclose(fid);
    oui = numel(signature) == 8 && isequal(signature(:)', [137 80 78 71 13 10 26 10]);
end
