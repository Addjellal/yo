% test_video.m — le JPEG, GETFRAME en pixels, les vidéos AVI, et de petites
% fonctions (E11) : XREGION, MOVEGUI, CLIPBOARD, NARGCHK.
%
% Les images JPEG de référence ont été écrites et décodées par une autre
% implémentation (Pillow, sur libjpeg-turbo) : les pixels attendus sont les
% siens, à trois unités près, la transformée en cosinus n'y étant pas
% calculée de la même façon. Les comportements suivent les pages imwrite,
% imread, imfinfo, getframe, VideoWriter, VideoReader, read, readFrame,
% movie, xregion, axes, movegui et nargchk de MathWorks.

dossier = tempname();
mkdir(dossier);
nettoyage = onCleanup(@() rmdir(dossier, 's'));
dans = @(nom) fullfile(dossier, nom);

%% ------------------------------------------- JPEG : LECTURE
base = ['/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAoHBwgHBgoICAgLCgoLDhgQDg0NDh0VFhEYIx8lJCIfIiEmKzcv' ...
    'Jik0KSEiMEExNDk7Pj4+JS5ESUM8SDc9Pjv/2wBDAQoLCw4NDhwQEBw7KCIoOzs7Ozs7Ozs7Ozs7Ozs7Ozs7' ...
    'Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozv/wAARCAATABUDASIAAhEBAxEB/8QAHwAAAQUBAQEB' ...
    'AQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKB' ...
    'kaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1' ...
    'dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl' ...
    '5ufo6erx8vP09fb3+Pn6/8QAHwEAAwEBAQEBAQEBAQAAAAAAAAECAwQFBgcICQoL/8QAtREAAgECBAQDBAcF' ...
    'BAQAAQJ3AAECAxEEBSExBhJBUQdhcRMiMoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5' ...
    'OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOEhYaHiImKkpOUlZaXmJmaoqOkpaanqKmqsrO0' ...
    'tba3uLm6wsPExcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADAMBAAIRAxEAPwDzy00np8tb' ...
    'dppPT5a2rTSeny1t2mk9PlqYVCMtzTbUw4NJ+T7tFdrBpPyfdorpVQ+1hmnurUqWkScfKK27SJOPlFFFeXA/' ...
    'Gctb0NmCJNn3RRRRXSj7WDfKj//Z'];
progressif = ['/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAA0JCgsKCA0LCgsODg0PEyAVExISEyccHhcgLikxMC4pLSwzOko+' ...
    'MzZGNywtQFdBRkxOUlNSMj5aYVpQYEpRUk//2wBDAQ4ODhMREyYVFSZPNS01T09PT09PT09PT09PT09PT09P' ...
    'T09PT09PT09PT09PT09PT09PT09PT09PT09PT09PT0//wgARCAATABUDASEAAhEBAxEB/8QAFwABAQEBAAAA' ...
    'AAAAAAAAAAAABAADBf/EABgBAAMBAQAAAAAAAAAAAAAAAAIDBQEE/90ABAAC/9oADAMBAAIQAxAAAAHiq1yo' ...
    '6X//0MVjzpjp/wD/0VLVNTMpf//EABYQAQEBAAAAAAAAAAAAAAAAAAIAAf/aAAgBAQABBQIiIv/QwRF//9Ei' ...
    'wX//0jG//9PL/8QAFxEAAwEAAAAAAAAAAAAAAAAAAAEDIf/aAAgBAwEBPwGFBUw//9CFBUw//9GDE8P/xAAX' ...
    'EQEBAQEAAAAAAAAAAAAAAAABABEQ/9oACAECAQE/ARtv/9Abb//ROf/EABUQAQEAAAAAAAAAAAAAAAAAABAA' ...
    '/9oACAEBAAY/Aj//0D//0T//0j//07//xAAaEAACAwEBAAAAAAAAAAAAAAAAARAhUREx/9oACAEBAAE/IYX/' ...
    '0KYf/9EaT//SRYIsP//TRc8P/9oADAMBAAIAAwAAABBB/9Cc/9Gt/8QAGBEBAAMBAAAAAAAAAAAAAAAAAAEh' ...
    'MRH/2gAIAQMBAT8QwVH/0MFR/9GSk3D/xAAUEQEAAAAAAAAAAAAAAAAAAAAQ/9oACAECAQE/ECf/0Cf/0T//' ...
    'xAAYEAEBAQEBAAAAAAAAAAAAAAAAITFRQf/aAAgBAQABPxDOM4//0OZnH//Rzjmf/9KaE0P/0/MP/9k='];
gris = ['/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDABALDA4MChAODQ4SERATGCgaGBYWGDEjJR0oOjM9PDkzODdASFxO' ...
    'QERXRTc4UG1RV19iZ2hnPk1xeXBkeFxlZ2P/wAALCAATABUBAREA/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAEC' ...
    'AwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAk' ...
    'M2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJ' ...
    'ipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3' ...
    '+Pn6/9oACAEBAAA/AOVgsunFaMFl04rQjsvl6UQWXTitGCy6cVoR2Xy9KggRfStGBF44q/Gi7elf/9k='];
tournee = ['/9j/4AAQSkZJRgABAQAAAQABAAD/4QAiRXhpZgAATU0AKgAAAAgAAQESAAMAAAABAAYAAAAAAAD/2wBDAAMC' ...
    'AgMCAgMDAwMEAwMEBQgFBQQEBQoHBwYIDAoMDAsKCwsNDhIQDQ4RDgsLEBYQERMUFRUVDA8XGBYUGBIUFRT/' ...
    'wAALCAAIABABAREA/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQA' ...
    'AAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RF' ...
    'RkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5' ...
    'usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/9oACAEBAAA/AP1Fr+XKv//Z'];
ecrireOctets(dans('base.jpg'), base);
ecrireOctets(dans('prog.jpg'), progressif);
ecrireOctets(dans('gris.jpg'), gris);
ecrireOctets(dans('tournee.jpg'), tournee);

x = imread(dans('base.jpg'));
assert(isa(x, 'uint8') && isequal(size(x), [19 21 3]));
proche(x(1, 1, :), [0 0 0]);
proche(x(11, 8, :), [85 130 101]);
proche(x(19, 21, :), [241 232 223]);
assert(all(abs(squeeze(sum(sum(double(x))))' - [47475 46798 45153]) < 200));
x = imread(dans('prog.jpg'));
proche(x(11, 8, :), [91 126 104]);
proche(x(19, 21, :), [242 232 230]);
assert(all(abs(squeeze(sum(sum(double(x))))' - [47787 46495 45834]) < 200));
x = imread(dans('gris.jpg'));
assert(isequal(size(x), [19 21]));
proche(x(11, 8), 113);
assert(abs(sum(double(x(:))) - 46806) < 200);

% L'orientation Exif ne s'applique qu'avec AutoOrient ; 6 tourne d'un quart
% de tour dans le sens horaire.
x = imread(dans('tournee.jpg'));
assert(isequal(size(x), [8 16]) && x(1, 1) > 200 && x(1, 16) < 50);
y = imread(dans('tournee.jpg'), 'AutoOrient', true);
assert(isequal(y, rot90(x, -1)));
info = imfinfo(dans('tournee.jpg'));
assert(info.Orientation == 6 && info.Width == 16 && info.AutoOrientedWidth == 8);

info = imfinfo(dans('prog.jpg'));
assert(strcmp(info.Format, 'jpg') && strcmp(info.CodingProcess, 'Progressive'));
assert(isequal([info.Height info.Width info.NumberOfSamples info.BitDepth], [19 21 3 24]));
assert(strcmp(info.ColorType, 'truecolor') && strcmp(info.CodingMethod, 'Huffman'));
info = imfinfo(dans('gris.jpg'));
assert(strcmp(info.ColorType, 'grayscale') && info.BitDepth == 8);

% Le format se reconnaît au contenu, non au nom.
copyfile(dans('gris.jpg'), dans('menteur.png'));
assert(isequal(imread(dans('menteur.png')), imread(dans('gris.jpg'))));

% Coupé, le fichier se lit jusqu'où il va, avec un avertissement ; abîmé,
% il est refusé.
octets = matlab.net.base64decode(base);
f = fopen(dans('coupe.jpg'), 'w');
fwrite(f, octets(1:end - 60), 'uint8');
fclose(f);
etat = warning('off', 'MATLAB:imagesci:jpg:truncated');
x = imread(dans('coupe.jpg'));
[~, id] = lastwarn;
warning(etat);
assert(isequal(size(x), [19 21 3]) && strcmp(id, 'MATLAB:imagesci:jpg:truncated'));
f = fopen(dans('abime.jpg'), 'w');
fwrite(f, octets(1:40), 'uint8');
fclose(f);
refuse(@() imread(dans('abime.jpg')), 'MATLAB:imagesci:jpg:invalidFile');

%% ------------------------------------------- JPEG : ECRITURE
% L'exemple de la page d'imwrite : une image 49 par 49 et son commentaire.
rng(0);
[a, b] = meshgrid(linspace(0, 1, 49));
A = cat(3, a, b, (a + b) / 2);
imwrite(A, dans('page.jpg'), 'Comment', 'My JPEG file');
info = imfinfo(dans('page.jpg'));
assert(isequal([info.Height info.Width info.NumberOfSamples info.BitDepth], [49 49 3 24]));
assert(isequal(info.Comment, {'My JPEG file'}));
x = imread(dans('page.jpg'));
assert(max(abs(double(x(:)) - 255 * A(:))) < 12);
imwrite(A, dans('trois.jpg'), 'Comment', ["un"; "deux"; "trois"]);
info = imfinfo(dans('trois.jpg'));
assert(isequal(info.Comment, {'un'; 'deux'; 'trois'}));

% La qualité : plus haute, plus fidèle et plus gros.
bruit = uint8(randi([0 255], 40, 56));
imwrite(bruit, dans('q10.jpg'), 'Quality', 10);
imwrite(bruit, dans('q100.jpeg'), 'Quality', 100);
q10 = dir(dans('q10.jpg'));
q100 = dir(dans('q100.jpeg'));
assert(q100.bytes > 3 * q10.bytes);
assert(max(max(abs(double(imread(dans('q100.jpeg'))) - double(bruit)))) <= 2);
refuse(@() imwrite(bruit, dans('q.jpg'), 'Quality', 101), 'MATLAB:imagesci:writejpg:badQualityValue');
refuse(@() imwrite(uint16(bruit), dans('q.jpg')), 'MATLAB:imagesci:writejpg:unsupportedBitDepth');
assert(~isfile(dans('q.jpg')));

% Une image indexée s'y écrit en couleurs vraies ; une logique, en 0 et 255.
imwrite(repmat(uint8([0 1]), 16, 8), [1 0 0; 0 0 1], dans('indices.jpg'), 'Quality', 100);
assert(size(imread(dans('indices.jpg')), 3) == 3);
imwrite(true(9), dans('blanc.jpg'));
assert(all(all(imread(dans('blanc.jpg')) == 255)));

%% ------------------------------------------- FIGURES EN JPEG
f = figure('Visible', 'off');
plot(1:10);
print(dans('impr'), '-djpeg', '-r96');
info = imfinfo(dans('impr.jpg'));
assert(isequal([info.Width info.Height], [800 600]));
saveas(f, dans('sauve.jpg'));
info = imfinfo(dans('sauve.jpg'));
assert(isequal([info.Width info.Height], [1250 938]));
exportgraphics(gca, dans('axe.JPEG'), 'Resolution', 96);
assert(strcmp(imfinfo(dans('axe.JPEG')).Format, 'jpg'));

%% ------------------------------------------- GETFRAME
F = getframe(f);
assert(isa(F.cdata, 'uint8') && isequal(size(F.cdata), [600 800 3]) && isempty(F.colormap));
assert(isequal(F.cdata, print('-RGBImage', '-r96')));
G = getframe(gca);
assert(isequal(G, getframe));
[h, l, ~] = size(G.cdata);
assert(h > 400 && h < 600 && l > 500 && l < 800);
% Le contour de l'axe est compris : il fait les quatre bords, et rien
% n'est au-delà.
assert(max(max(G.cdata([1 h], 2:l - 1, 1))) < 200 && max(max(G.cdata(2:h - 1, [1 l], 1))) < 200);
% Un rectangle se compte depuis le coin inférieur gauche ; il peut sortir
% de l'axe, non de la figure.
R = getframe(f, [0 0 100 50]);
assert(isequal(R.cdata, F.cdata(551:600, 1:100, :)));
R = getframe(gca, [-20 -10 60 30]);
assert(isequal(size(R.cdata), [30 60 3]));
refuse(@() getframe(f, [0 0 900 50]), '');

[x, map] = frame2im(F);
assert(isequal(x, F.cdata) && isempty(map));
[x, map] = frame2im(im2frame([1 2; 2 1], gray(2)));
assert(isa(x, 'uint8') && isequal(x, [0 1; 1 0]) && isequal(map, gray(2)));
refuse(@() im2frame(ones(2, 2, 3), gray(2)), '');

%% ------------------------------------------- AXES QUI SE RECOUVRENT
% La page d'AXES pose un petit axe sur un grand ; seul SUBPLOT supprime
% ceux qu'il recouvre.
figure('Visible', 'off');
ax1 = axes('Position', [0.1 0.1 0.7 0.7]);
ax2 = axes('Position', [0.35 0.35 0.6 0.6], 'XLim', [0 5]);
assert(isgraphics(ax1) && isgraphics(ax2) && numel(get(gcf, 'Children')) == 2);
assert(isequal(get(ax2, 'XLim'), [0 5]));
axes(ax1);
c = get(gcf, 'Children');
assert(isequal(gca, ax1) && isequal(c(1), ax1));
subplot(1, 1, 1);
assert(numel(get(gcf, 'Children')) == 1);
ici = gcf;
autre = figure('Visible', 'off');
a = axes('Parent', ici, 'Units', 'pixels', 'Position', [80 60 400 300]);
assert(isequal(gcf, ici) && max(abs(get(a, 'Position') - [80 60 400 300])) < 1e-9);
set(a, 'Units', 'normalized');
assert(max(abs(get(a, 'Position') - [0.1 0.1 0.5 0.5])) < 1e-12);
refuse(@() axes('Pos1tion', [0 0 1 1]), 'MATLAB:hg:InvalidProperty');

%% ------------------------------------------- MOVIE
figure('Visible', 'off');
for k = 1:3
    bar(1:k);
    M(k) = getframe(gcf);
end
avant = getframe(gcf);
courant = gca;
debut = tic;
movie(gcf, M, [-2 1 3], 40);        % deux fois : 1, 3, 3, 1
assert(toc(debut) >= 0.19);
movie(M(2), 1, 100);
apres = getframe(gcf);
assert(isequal(avant, apres) && isequal(gca, courant), 'la figure reparait intacte');
refuse(@() movie(gcf), 'MATLAB:movie:invalidMovie');

%% ------------------------------------------- VIDEOWRITER, VIDEOREADER
[a, b] = meshgrid(1:21, 1:13);
film = zeros(13, 21, 3, 7);
for k = 1:7
    film(:, :, 1, k) = 0.5 + 0.5 * sin(a / 8 + k);
    film(:, :, 2, k) = 0.5 + 0.5 * cos(b / 9 - k);
    film(:, :, 3, k) = k / 7;
end
attendu = uint8(round(255 * film));
v = VideoWriter(dans('brut'), 'Uncompressed AVI');
assert(strcmp(v.Filename, 'brut.avi') && v.FrameRate == 30 && v.FrameCount == 0);
v.FrameRate = 12.5;
refuse(@() writeVideo(v, film), 'MATLAB:audiovideo:VideoWriter:notOpen');
open(v);
writeVideo(v, film(:, :, :, 1:4));
writeVideo(v, attendu(:, :, :, 5));
writeVideo(v, struct('cdata', {attendu(:, :, :, 6), attendu(:, :, :, 7)}, 'colormap', []));
refuse(@() writeVideo(v, zeros(4, 4, 3)), 'MATLAB:audiovideo:VideoWriter:invalidDimensions');
refuse(@() writeVideo(v, 2 * ones(13, 21, 3)), 'MATLAB:audiovideo:VideoWriter:invalidDoubleData');
refuse(@() regler(v, 'FrameRate', 5), 'MATLAB:audiovideo:VideoWriter:readOnlyAfterOpen');
close(v);
assert(v.FrameCount == 7 && v.Height == 13 && v.Width == 21 && abs(v.Duration - 0.56) < 1e-12);

r = VideoReader(dans('brut.avi'));
assert(r.NumFrames == 7 && r.FrameRate == 12.5 && abs(r.Duration - 0.56) < 1e-12);
assert(isequal([r.Height r.Width r.BitsPerPixel], [13 21 24]) && strcmp(r.VideoFormat, 'RGB24'));
assert(strcmp(r.Name, 'brut.avi'));
n = 0;
while hasFrame(r)
    n = n + 1;
    assert(isequal(readFrame(r), attendu(:, :, :, n)));
    assert(abs(r.CurrentTime - n / 12.5) < 1e-12);
end
assert(n == 7);
refuse(@() readFrame(r), 'MATLAB:audiovideo:VideoReader:EndOfFile');
assert(isequal(read(r), attendu));
assert(isequal(read(r, 3), attendu(:, :, :, 3)));
assert(isequal(readFrame(r), attendu(:, :, :, 4)), 'READ avance CurrentTime');
assert(isequal(read(r, [6 Inf]), attendu(:, :, :, 6:7)));
assert(isequal(read(r, Inf), attendu(:, :, :, 7)));
refuse(@() read(r, 8), 'MATLAB:audiovideo:VideoReader:invalidIndex');
r.CurrentTime = 0.17;
assert(isequal(readFrame(r), attendu(:, :, :, 3)));

% Motion JPEG, le profil par défaut.
v = VideoWriter(dans('mj.avi'));
assert(v.Quality == 75 && strcmp(v.VideoCompressionMethod, 'Motion JPEG'));
v.Quality = 95;
open(v);
writeVideo(v, film);
clear v                             % la destruction referme le fichier
r = VideoReader(dans('mj.avi'), 'Tag', 'essai');
assert(r.NumFrames == 7 && strcmp(r.Tag, 'essai') && r.FrameRate == 30);
x = read(r);
ecart = abs(double(x) - double(attendu));
assert(mean(ecart(:)) < 4);

% Une palette, et des niveaux de gris.
v = VideoWriter(dans('indices.avi'), 'Indexed AVI');
open(v);
refuse(@() writeVideo(v, uint8(ones(4, 6))), 'MATLAB:audiovideo:VideoWriter:noColormap');
writeVideo(v, im2frame(uint8([0 1 2; 2 1 0]), [1 0 0; 0 1 0; 0 0 1]));
writeVideo(v, [3 3 3; 1 1 1]);      % en double, les indices partent de 1
close(v);
r = VideoReader(dans('indices.avi'));
assert(strcmp(r.VideoFormat, 'Indexed') && r.BitsPerPixel == 8);
x = read(r, 1);
assert(isequal(squeeze(x(1, 2, :))', uint8([0 255 0])) && isequal(size(x), [2 3 3]));
x = read(r, 'native');
assert(isequal(size(x), [1 2]) && isequal(x(2).cdata, uint8([2 2 2; 0 0 0])));
assert(isequal(x(1).colormap(1:3, :), eye(3)));
v = VideoWriter(dans('gris.avi'), 'Grayscale AVI');
open(v);
writeVideo(v, uint8(magic(6)));
refuse(@() writeVideo(v, zeros(6, 6, 3)), 'MATLAB:audiovideo:VideoWriter:invalidDimensions');
close(v);
r = VideoReader(dans('gris.avi'));
assert(strcmp(r.VideoFormat, 'Grayscale') && isequal(read(r, 1), uint8(magic(6))));

refuse(@() VideoWriter(dans('a.mp4'), 'MPEG-4'), 'MatLibre:VideoWriter:unsupportedProfile');
refuse(@() VideoReader(dans('page.jpg')), 'MATLAB:audiovideo:VideoReader:InitializationFailed');
refuse(@() VideoReader('absent.avi'), 'MATLAB:audiovideo:VideoReader:FileNotFound');

% Au-delà d'une taille, un AVI continue en segments (« RIFF AVIX »).
[id, jeton] = matlibre_avi_creer(dans('long.avi'), 'couleur', 25, 75, zeros(0, 3), 30000);
for k = 1:25
    matlibre_avi_ajouter(id, uint8(mod(reshape(1:32 * 24 * 3, 24, 32, 3) + k, 256)));
end
clear jeton                         % le perdre referme le fichier
r = VideoReader(dans('long.avi'));
assert(r.NumFrames == 25);
assert(isequal(read(r, 25), uint8(mod(reshape(1:32 * 24 * 3, 24, 32, 3) + 25, 256))));
% Un enregistrement interrompu : ce qui est entier se lit.
octets = lireOctets(dans('brut.avi'));
f = fopen(dans('interrompu.avi'), 'w');
fwrite(f, octets(1:end - 3000), 'uint8');
fclose(f);
r = VideoReader(dans('interrompu.avi'));
assert(r.NumFrames >= 3 && r.NumFrames < 7 && isequal(read(r, 2), attendu(:, :, :, 2)));

%% ------------------------------------------- XREGION, YREGION
figure('Visible', 'off');
plot(0:10, zeros(1, 11));
bornes = xlim;
r = xregion(2, 4, 'FaceColor', [1 0 0]);
assert(isequal(r.Value, [2 4]) && r.FaceAlpha == 0.3 && strcmp(r.EdgeColor, 'none'));
assert(strcmp(get(r, 'Type'), 'constantregion') && strcmp(r.InterceptAxis, 'x'));
assert(isequal(xlim, bornes));
G = getframe;
[h, l, ~] = size(G.cdata);
assert(isequal(squeeze(G.cdata(5, round(0.3 * l), :))', uint8([255 179 179])));
assert(isequal(squeeze(G.cdata(5, round(0.5 * l), :))', uint8([255 255 255])));
r = xregion([1 3; 2 4]);            % une bande par colonne
assert(numel(r) == 2 && isequal(r(1).Value, [1 2]) && isequal(r(2).Value, [3 4]));
r = yregion(-Inf, 0.5, 'DisplayName', 'bas');
assert(strcmp(r.InterceptAxis, 'y') && strcmp(r.DisplayName, 'bas'));
refuse(@() xregion([1 2 3]), 'MATLAB:xregion:invalidLimits');

%% ------------------------------------------- MOVEGUI, CLIPBOARD, NARGCHK
f = figure('Visible', 'off', 'Position', [0 0 400 300]);
ecran = get(groot, 'ScreenSize');
movegui(f, [10 20]);
assert(isequal(f.Position, [10 20 400 300]));
movegui(f, [-10 -20]);
assert(isequal(f.Position(1:2), ecran(3:4) - [410 320]));
movegui('northwest');
assert(isequal(f.Position(1:2), [0 ecran(4) - 300]));
f.Position = [ecran(3) -50 400 300];
movegui(f);
assert(isequal(f.Position(1:2), [ecran(3) - 400, 0]));

clipboard('copy', [1 2; 3 4.5]);
assert(strcmp(clipboard('paste'), '[1 2;3 4.5]'));
clipboard('copy', 'du texte');
assert(strcmp(clipboard('paste'), 'du texte'));

assert(strcmp(nargchk(1, 2, 0), 'Not enough input arguments.'));
assert(isempty(nargchk(1, 2, 2)));
s = nargchk(1, 2, 3, 'struct');
assert(strcmp(s.identifier, 'MATLAB:nargchk:tooManyInputs'));

% Le dossier d'un fichier du dossier courant, sans barre finale.
d = dir('.');
assert(strcmp(d(1).folder, pwd));

% Les axes : ce qu'un refus laisse, les parents, les pixels.
close all;
figure;
refus = '';
try
    axes('Truc', 1);
catch err
    refus = err.message;
end
assert(contains(refus, 'Truc'));
plot(1:3);                              % plantait
f = gcf;
assert(isscalar(f.Children));
a = axes('DataAspectRatio', [1 1 1], 'XTickMode', 'auto', 'SortMethod', 'depth');
assert(isequal(gca, a));
panneau = uipanel(f);
b = axes('Parent', panneau);
assert(isequal(gcf, f) && isequal(gca, b));
fenetre = uifigure;
c = axes('Parent', fenetre);
assert(isequal(gca, c));
close all;
f = figure;
a = axes('Units', 'pixels', 'Position', [100 100 300 200]);
f.Position(3:4) = [500 400];
assert(max(abs(a.Position - [100 100 300 200])) < 1e-9);
place = f.Position;                     % non placee, elle etait au centre
assert(isequal(place(1:2), [560 240]));
b = axes('Position', [0.7 0.7 0.2 0.2]);
movie(a, im2frame(zeros(20, 20, 3, 'uint8')), 1, 100);
assert(isequal(gca, b) && strcmp(a.Units, 'pixels') && numel(f.Children) == 2);

% Un diagramme de Bode remplace l'axe, sans le laisser dessous.
close all;
bode(tf(1, [1 1]));
assert(numel(get(gcf, 'Children')) == 2);
close all;

% Un en-tete demesure ne reserve pas la memoire qu'il annonce.
fid = fopen('demesure.jpg', 'w');
fwrite(fid, [255 216 255 219 0 67 0 ones(1, 64) 255 192 0 17 8 255 220 255 220 3 ...
             1 17 0 2 17 0 3 17 0 255 218 0 12 3 1 0 2 0 3 0 0 63 0 zeros(1, 50)]);
fclose(fid);
refus = '';
try
    imread('demesure.jpg');
catch err
    refus = err.message;
end
delete('demesure.jpg');
assert(contains(refus, 'too short'));

% Base 64 : les exemples de la RFC 4648, section 10.
clair = {'', 'f', 'fo', 'foo', 'foob', 'fooba', 'foobar'};
code = {'', 'Zg==', 'Zm8=', 'Zm9v', 'Zm9vYg==', 'Zm9vYmE=', 'Zm9vYmFy'};
for k = 1:numel(clair)
    assert(strcmp(matlab.net.base64encode(clair{k}), code{k}));
    assert(isequal(char(matlab.net.base64decode(code{k})), reshape(clair{k}, 1, [])));
end
tous = uint8(0:255);
assert(isequal(matlab.net.base64decode(matlab.net.base64encode(tous)), tous));
assert(isequal(matlab.net.base64decode(sprintf('AQ\nID ')), uint8([1 2 3])));

close all;
disp('test_video : tout est bon');

function ecrireOctets(fichier, base64)
    f = fopen(fichier, 'w');
    fwrite(f, matlab.net.base64decode(base64), 'uint8');
    fclose(f);
end

function o = lireOctets(fichier)
    f = fopen(fichier, 'r');
    o = fread(f, Inf, 'uint8');
    fclose(f);
end

function proche(pixel, attendu)
    assert(max(abs(double(squeeze(pixel(:)))' - attendu)) <= 3);
end

function regler(objet, nom, valeur)
    objet.(nom) = valeur;
end

function refuse(f, identifiant)
    try
        f();
    catch e
        assert(isempty(identifiant) || strcmp(e.identifier, identifiant), ...
               '%s : %s', e.identifier, e.message);
        return
    end
    error('test:refus', 'accepte a tort : %s', func2str(f));
end
