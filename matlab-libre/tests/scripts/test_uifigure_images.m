% test_uifigure_images.m — « uiimage » et « uihyperlink », sans fenêtre à
% l'écran. Les valeurs attendues viennent des pages uiimage, Image,
% uihyperlink et Hyperlink de MathWorks.
disp('--- uiimage et uihyperlink ---');
close all force
global traceApp                     %#ok<GVMIS>

%% ------------------------------------------------------------------ l'image
h = uiimage;                        % sans parent : une fenetre neuve
f = h.Parent;
assert(isa(h, 'matlab.ui.control.Image') && strcmp(h.Type, 'uiimage'));
assert(isequal(h.Position, [100 100 100 100]) && isequal(h.OuterPosition, h.Position));
assert(isempty(h.ImageSource) && strcmp(h.ScaleMethod, 'fit'));
assert(strcmp(h.HorizontalAlignment, 'center') && strcmp(h.VerticalAlignment, 'center'));
assert(strcmp(h.BackgroundColor, 'none') && isempty(h.URL) && isempty(h.AltText));
assert(isempty(h.ImageClickedFcn) && strcmp(h.Enable, 'on') && isempty(h.Tooltip));

for m = {'fit', 'fill', 'none', 'scaledown', 'scaleup', 'stretch'}
    h.ScaleMethod = m{1};
    assert(strcmp(h.ScaleMethod, m{1}));
end
refuse(@() set(h, 'ScaleMethod', 'grand'));
h.HorizontalAlignment = 'right';
h.VerticalAlignment = "top";
assert(strcmp(h.HorizontalAlignment, 'right') && strcmp(h.VerticalAlignment, 'top'));
h.BackgroundColor = 'black';
assert(isequal(h.BackgroundColor, [0 0 0]));
h.BackgroundColor = 'none';
assert(strcmp(h.BackgroundColor, 'none'));
h.URL = "https://www.mathworks.com/";
h.AltText = "Une rue";
assert(ischar(h.URL) && strcmp(h.URL, 'https://www.mathworks.com/'));
assert(ischar(h.AltText) && strcmp(h.AltText, 'Une rue'));

%% --------------------------------------------- un tableau, ou un fichier
couleurs = rand(4, 6, 3);
h.ImageSource = couleurs;
assert(isequal(h.ImageSource, couleurs), 'des reels entre 0 et 1');
h.ImageSource = uint8(255 * couleurs);
assert(isa(h.ImageSource, 'uint8'));
h.ImageSource = [0 0.5 1];          % en gris
h.ImageSource = [true false];
refuse(@() set(h, 'ImageSource', rand(4, 6, 2)));
refuse(@() set(h, 'ImageSource', {1}));
assert(isequal(h.ImageSource, [true false]), 'un refus ne change rien');
h.ImageSource = speye(20);                   % un creux est un m-par-n aussi
assert(isequal(h.ImageSource, eye(20)));
h.ImageSource = sparse([true false]);
dossier = tempname;
mkdir(dossier);
imwrite(couleurs, fullfile(dossier, 'rue_uiimage.png'));
h.ImageSource = fullfile(dossier, 'rue_uiimage.png');
assert(strcmp(h.ImageSource, fullfile(dossier, 'rue_uiimage.png')));
refuse(@() set(h, 'ImageSource', "rue_uiimage.png"));
addpath(dossier);
h.ImageSource = "rue_uiimage.png";  % trouvee sur le chemin de recherche
assert(ischar(h.ImageSource) && strcmp(h.ImageSource, 'rue_uiimage.png'));
rmpath(dossier);
rmdir(dossier, 's');
h.ImageSource = '';
assert(isempty(h.ImageSource));

%% ------------------------------------------------------------- le clic
h.ImageClickedFcn = @noter;
traceApp = {};
matlibre_declencher_controle(h);
e = traceApp{1};
assert(isa(e, 'matlab.ui.eventdata.ImageClickedData') && isequal(e.Source, h));
assert(strcmp(e.EventName, 'ImageClicked'));
h.Enable = 'off';
matlibre_declencher_controle(h);
assert(numel(traceApp) == 1, 'grisee, elle ne lance pas de rappel');
texte = evalc('h');
assert(contains(texte, 'Image with properties') && contains(texte, 'ImageSource'));
close(f);

%% ------------------------------------------------------------------ le lien
l = uihyperlink;
f = l.Parent;
assert(isa(l, 'matlab.ui.control.Hyperlink') && strcmp(l.Type, 'uihyperlink'));
assert(isequal(l.Position, [100 100 70 22]) && strcmp(l.Text, 'Hyperlink'));
assert(strcmp(l.HorizontalAlignment, 'left') && strcmp(l.VerticalAlignment, 'center'));
assert(strcmp(l.WordWrap, 'off') && strcmp(l.BackgroundColor, 'none'));
assert(isempty(l.URL) && isempty(l.Tooltip) && isempty(l.HyperlinkClickedFcn));
assert(l.VisitedColor(1) == l.VisitedColor(3) && l.VisitedColor(2) == 0, 'violet');
l.VisitedColor = 'red';
assert(isequal(l.VisitedColor, [1 0 0]));
l.VisitedColor = 'none';
assert(strcmp(l.VisitedColor, 'none'));
refuse(@() set(l, 'VisitedColor', 'violette'));
l.FontColor = '#008000';
assert(max(abs(l.FontColor - [0 128 0] / 255)) < 1e-12);
l.Text = ["Click" "Here"];
assert(isequal(l.Text, {'Click'; 'Here'}));
l.URL = "file:///" + "myfile.html";
assert(strcmp(l.URL, 'file:///myfile.html'));
refuse(@() set(l, 'URL', 3));
refuse(@() set(l, 'ImageSource', ''));

l.HyperlinkClickedFcn = {@noter2, 'plus'};
traceApp = {};
matlibre_declencher_controle(l);
e = traceApp{1};
assert(isa(e, 'matlab.ui.eventdata.HyperlinkClickedData') && isequal(e.Source, l));
assert(strcmp(e.EventName, 'HyperlinkClicked') && strcmp(traceApp{2}, 'plus'));
texte = evalc('l');
assert(contains(texte, 'Hyperlink') && contains(texte, 'URL'));
close(f);

%% ----------------------------------------------------- dans une grille
f = uifigure('Position', [100 100 300 200]);
g = uigridlayout(f, [2 1], 'RowHeight', {'fit', '1x'});
l = uihyperlink(g, 'Text', 'MathWorks', 'URL', 'https://www.mathworks.com/');
h = uiimage(g, 'ImageSource', zeros(5), 'ScaleMethod', 'stretch');
assert(l.Position(4) == 22 && isequal(h.Position, [10 10 280 148]));
refuse(@() uiimage(f, 'ImageSource', 'cette_image_n_existe_pas.png'));
assert(numel(f.Children) == 1, 'un refus ne laisse rien');
close(f);
disp('uiimage et uihyperlink : toutes les verifications passent');

function noter(~, e)
    global traceApp                 %#ok<GVMIS>
    traceApp{end + 1} = e;
end

function noter2(~, e, suite)
    global traceApp                 %#ok<GVMIS>
    traceApp = [traceApp, {e, suite}];
end

function refuse(f)
%REFUSE Vérifie que F lève une erreur.
    leve = false;
    try
        f();
    catch
        leve = true;
    end
    assert(leve, 'erreur attendue : %s', func2str(f));
end
