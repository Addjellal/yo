function format = matlibre_image_format(nomFichier)
%MATLIBRE_IMAGE_FORMAT Le format d'une image, d'après ses premiers octets.
%   F = MATLIBRE_IMAGE_FORMAT(FICHIER) vaut 'png', 'jpg', 'pgm', 'ppm', ou
%   '' si le contenu n'est celui d'aucun format que MatLibre lit.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      imwrite(uint8(magic(4)), 'essai.png');
%      matlibre_image_format('essai.png')      % 'png'
%
%   Voir aussi IMREAD, IMFINFO.
    format = '';
    fid = fopen(nomFichier, 'r');
    if fid < 0
        return
    end
    debut = fread(fid, 8, 'uint8')';
    fclose(fid);
    if isequal(debut, [137 80 78 71 13 10 26 10])
        format = 'png';
    elseif numel(debut) >= 3 && isequal(debut(1:3), [255 216 255])
        format = 'jpg';
    elseif numel(debut) >= 2 && isequal(debut(1:2), 'P2')
        format = 'pgm';
    elseif numel(debut) >= 2 && isequal(debut(1:2), 'P3')
        format = 'ppm';
    end
end
