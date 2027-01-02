function [y, fs] = audioread(nomFichier)
%AUDIOREAD Lit un fichier WAV PCM 16 bits monophonique.
%   [Y,FS] = AUDIOREAD(FICHIER) rend les échantillons, ramenés entre -1 et
%   1, et la fréquence d'échantillonnage.
%
%   Seul le WAV PCM 16 bits mono est lu : ni compression, ni stéréo, ni
%   flottant. Les formats compressés — MP3, AAC, Ogg — demandent un codec,
%   et les intégrer signifierait une dépendance externe. Un fichier d'un
%   autre genre, FLAC compris, est refusé par une erreur : le lire comme du
%   WAV rendrait du bruit.
%
%   La normalisation entre -1 et 1 est la convention de MATLAB : elle rend
%   le traitement indépendant du nombre de bits, et c'est AUDIOWRITE qui
%   refait la conversion en sens inverse.
%
%   Exemple :
%      audiowrite('essai.wav', sin(2*pi*440*(0:8000)/8000), 8000);
%      [y, fs] = audioread('essai.wav');
%      max(abs(y))                     % proche de 1
%
%   Voir aussi AUDIOWRITE, DBFS, SPECTRALCENTROID.
    fid = fopen(nomFichier, 'r');
    if fid < 0
        error('audio:audioread:cannotOpen', 'Cannot open ''%s''.', nomFichier);
    end
    octets = fread(fid);
    fclose(fid);
    octets = octets(:);
    if numel(octets) < 12 || ~isequal(char(octets([1:4 9:12])'), 'RIFFWAVE')
        error('audio:audioread:unsupportedFormat', ...
              'Cannot read ''%s'': only WAVE files (.wav) are supported.', nomFichier);
    end
    [debutFormat, tailleFormat] = morceau(octets, 'fmt ', nomFichier);
    [debut, tailleDonnees] = morceau(octets, 'data', nomFichier);
    if tailleFormat < 16 || lireEntier(octets, debutFormat, 2) ~= 1 || ...
            lireEntier(octets, debutFormat + 2, 2) ~= 1 || ...
            lireEntier(octets, debutFormat + 14, 2) ~= 16
        error('audio:audioread:unsupportedFormat', ...
              'Cannot read ''%s'': only mono 16-bit PCM WAVE files are supported.', ...
              nomFichier);
    end
    fs = lireEntier(octets, debutFormat + 4, 4);
    n = floor(tailleDonnees / 2);
    y = zeros(n, 1);
    for k = 1:n
        v = lireEntier(octets, debut + 2*(k-1), 2);
        if v >= 32768
            v = v - 65536;
        end
        y(k) = v / 32767;
    end
end

function [debut, taille] = morceau(octets, nom, nomFichier)
% Un fichier WAV est une suite de morceaux : un nom, une taille, un contenu.
    position = 13;
    while position + 7 <= numel(octets)
        taille = lireEntier(octets, position + 4, 4);
        debut = position + 8;
        if isequal(char(octets(position:position+3)'), nom)
            if debut + taille - 1 > numel(octets), break, end
            return
        end
        position = debut + taille + mod(taille, 2);
    end
    error('audio:audioread:invalidFile', ...
          'Cannot read ''%s'': the file is damaged or truncated.', nomFichier);
end

function v = lireEntier(octets, debut, nombre)
    v = 0;
    for k = nombre:-1:1
        v = v * 256 + octets(debut + k - 1);
    end
end
