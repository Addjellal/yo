% test_masques.m — les masques de Simulink : parametres, code
% d'initialisation, icone, classe Simulink.Mask, fichiers .slx.
%
% Pages suivies : simulink.mask-class, simulink.maskparameter-class,
% mask-parameters, initialize-mask, create-mask-icon, mask-editor-overview,
% et celles des commandes de dessin (simulinkmask.drawingcommand.*).
disp('--- masques ---');
bdclose('all');

%% ---------------------------------------- parametres et initialisation
new_system('mq');
add_block('simulink/Sources/Constant', 'mq/un', 'Value', '3');
add_block('built-in/Subsystem', 'mq/B');
add_block('simulink/Commonly Used Blocks/In1', 'mq/B/In1');
add_block('simulink/Commonly Used Blocks/Out1', 'mq/B/Out1');
add_block('simulink/Math Operations/Gain', 'mq/B/G', 'Gain', 'g2');
add_line('mq/B', 'In1/1', 'G/1');
add_line('mq/B', 'G/1', 'Out1/1');
add_block('simulink/Sinks/To Workspace', 'mq/w', 'VariableName', 'sor');
add_line('mq', 'un/1', 'B/1');
add_line('mq', 'B/1', 'w/1');
set_param('mq/B', 'Mask', 'on', 'MaskVariables', 'K=@1;mode=@2;', 'MaskStyles', ...
          {'edit', 'popup(simple|double)'}, 'MaskValueString', '5|double', ...
          'MaskInitialization', 'g2 = K*mode;');
assert(isequal(get_param('mq/B', 'MaskValues'), {'5'; 'double'}));
assert(strcmp(get_param('mq/B', 'MaskStyleString'), 'edit,popup(simple|double)'));
o = sim('mq');
assert(o.sor.Data(end) == 30, 'un menu vaut le rang de son choix');
set_param('mq/B', 'mode', 'simple');
o = sim('mq');
assert(o.sor.Data(end) == 15);
assert(~isempty(refusDe(@() set_param('mq/B', 'mode', 'triple'))), 'un choix absent se refuse');
W = get_param('mq/B', 'MaskWSVariables');
assert(isequal({W.Name}, {'K', 'mode', 'g2'}) && isequal({W.Value}, {5, 1, 5}));

% Un bloc simple se masque aussi, et lit les variables de son masque.
add_block('simulink/Math Operations/Gain', 'mq/G2', 'Gain', 'a+1', 'Mask', 'on', ...
          'MaskVariables', 'a=@1;', 'MaskValueString', '4');
add_block('simulink/Sinks/To Workspace', 'mq/w2', 'VariableName', 'sor2');
add_line('mq', 'un/1', 'G2/1');
add_line('mq', 'G2/1', 'w2/1');
o = sim('mq');
assert(o.sor2.Data(end) == 15);

% Un code qui change son bloc tourne quand il change, et quand un parametre
% du masque change.
set_param('mq/B', 'MaskInitialization', ...
          'g2 = K*mode; set_param([gcb ''/G''], ''Gain'', num2str(100*K));');
assert(strcmp(get_param('mq/B/G', 'Gain'), '500'));
set_param('mq/B', 'K', '7');
assert(strcmp(get_param('mq/B/G', 'Gain'), '700'));
o = sim('mq');
assert(o.sor.Data(end) == 2100);
set_param('mq/B', 'MaskInitialization', 'g2 = inconnue_xx;');
assert(strcmp(refusDe(@() sim('mq')), 'Simulink:Masking:Bad_Init_Commands'));
% Le code ne voit pas l'espace de travail, seulement celui du masque.
assignin('base', 'valeurDeBase', 4);
set_param('mq/B', 'MaskInitialization', 'g2 = valeurDeBase;');
assert(strcmp(refusDe(@() sim('mq')), 'Simulink:Masking:Bad_Init_Commands'));
evalin('base', 'clear valeurDeBase');
bdclose('all');
fprintf('parametres et initialisation : ok\n');

%% ------------------------------------------------------ Simulink.Mask
new_system('mq');
add_block('built-in/Subsystem', 'mq/B');
add_block('simulink/Math Operations/Gain', 'mq/B/G', 'Gain', '4');
m = Simulink.Mask.create('mq/B');
assert(strcmp(get_param('mq/B', 'Mask'), 'on') && m.numParameters == 0);
m.addParameter;
m.addParameter(Type="popup", TypeOptions={'Red' 'Blue' 'Green'}, Evaluate='off');
assert(m.numParameters == 2 && strcmp(m.Parameters(2).Type, 'popup') && ...
       isequal(m.Parameters(2).TypeOptions, {'Red', 'Blue', 'Green'}));
p = m.addParameter('Name', 'K', 'Prompt', 'Le gain', 'Value', '3');
m.Parameters(1).set('Name', 'choix', 'Type', 'checkbox', 'Value', 'off');
p.Value = '7';
assert(strcmp(get_param('mq/B', 'K'), '7'), 'un parametre est une poignee sur le bloc');
m.Parameters(2).Name = 'couleur';
assert(strcmp(get_param('mq/B', 'MaskVariables'), 'choix=@1;couleur=&2;K=@3;'));
S = m.getWorkspaceVariables;
assert(isequal(S(1).Value, 0) && strcmp(S(2).Value, 'Red') && S(3).Value == 7, ...
       'une case vaut 0 ou 1, un menu non evalue son texte');
m.removeParameter('couleur');
assert(m.numParameters == 2 && isempty(m.getParameter('couleur')));
m.set('Type', 'Essai', 'Description', 'Une description');
assert(strcmp(get_param('mq/B', 'MaskType'), 'Essai'));
assert(~isempty(refusDe(@() Simulink.Mask.create('mq/B'))), 'un bloc deja masque');
add_block('built-in/Gain', 'mq/g');
d = Simulink.Mask.create('mq/g');
d.copy(m);
assert(strcmp(get_param('mq/g', 'MaskValueString'), get_param('mq/B', 'MaskValueString')));
d.delete;
assert(strcmp(get_param('mq/g', 'Mask'), 'off') && isempty(Simulink.Mask.get('mq/g')));
q = m.addParameter('Type', 'promote', 'Name', 'gg', 'TypeOptions', {'G/Gain'});
assert(strcmp(q.Value, '4'), 'un parametre promu prend la valeur de celui du dedans');
q.Value = '12';
assert(strcmp(get_param('mq/B/G', 'Gain'), '12'));
assert(m.isMaskWithDialog);
m.removeAllParameters;
assert(m.numParameters == 0);
bdclose('all');
fprintf('Simulink.Mask : ok\n');

%% ---------------------------------------------------------------- icone
% « For X=[0 2 3 4 9], Y=[4 6 3 5 8] » : le coin bas gauche est (0,3), le
% coin haut droit (9,8).
I = icone('plot([0 2 3 4 9], [4 6 3 5 8]); text(0, 3, ''coin'')', 'autoscale');
assert(max(abs(I.elements(1).x - [0 2 3 4 9] / 9)) < 1e-12);
assert(max(abs(I.elements(1).y - ([4 6 3 5 8] - 3) / 5)) < 1e-12);
assert(I.elements(2).x == 0 && I.elements(2).y == 0 && ...
       strcmp(I.elements(2).horizontal, 'left') && strcmp(I.elements(2).vertical, 'base'));
% Les variables du masque, le controle de flux, la couleur, un texte sur
% deux lignes.
I = icone('if K > 2, color(''red''), end, patch([0 .5 1], [0 1 0]); disp(''Card\nSwapper'')', ...
          'normalized');
assert(isequal(I.elements(1).couleur, [1 0 0]) && isequal(I.elements(1).x, [0 0.5 1]));
assert(strcmp(I.elements(2).texte, sprintf('Card\nSwapper')) && I.elements(2).x == 0.5);
I = icone('patch([0 40 40], [0 0 20], [1 0 .5])', 'pixels');
assert(isequal(I.elements(1).x, [0 1 1]) && isequal(I.elements(1).couleur, [1 0 0.5]));
% « NaN or inf breaks the line. »
I = icone('plot([1 2 NaN 4 5])', 'autoscale');
assert(numel(I.elements) == 2 && isequal(I.elements(2).x, [0.75 1]));
I = icone('plot([1 2; 3 4])', 'autoscale');
assert(numel(I.elements) == 2, 'une courbe par colonne');
% Les fractions : s decroissant, z, puis 1/z croissant.
assert(isequal(textes('dpoly([1 0 -2], [1 -2 3.5])'), {'s^{2}-2', 's^{2}-2s+3.5'}));
assert(isequal(textes('dpoly(1, [2 1], ''z'')'), {'1', '2z+1'}));
assert(isequal(textes('dpoly([0 0 1], [1 2 1], ''z-'')'), {'z^{-2}', '1+2z^{-1}+z^{-2}'}));
assert(isequal(textes('droots([1], [-1 0], 3, ''z'')'), {'3(z-1)', '(z+1)z'}));
assert(isequal(textes('fprintf(''K=%d'', K)'), {'K=3'}));
% Le nom d'un port se pose devant lui, et un port absent se refuse.
I = icone('port_label(''output'', 2, ''y2''); port_label(''input'', 1, ''\alpha'', ''texmode'', ''on'')', ...
          'autoscale');
assert(I.elements(1).port && I.elements(1).x > 0.9 && I.elements(1).y < 0.5);
assert(I.elements(2).x < 0.1 && I.elements(2).y == 0.5 && ...
       strcmp(I.elements(2).interprete, 'tex'));
% « If any command fails, the icon shows question marks. »
for mauvais = {'disp(zzz)', 'port_label(''input'', 4, ''u'')', 'plot(1:3, 1:2)', ...
               'patch([0 1], [0 1], [2 0 0])', 'text(0, 0, 12)', 'image(ones(3))'}
    I = icone(mauvais{1}, 'autoscale');
    assert(numel(I.elements) == 1 && strcmp(I.elements(1).texte, '? ? ?') && ...
           ~isempty(I.erreur), mauvais{1});
end
% Une couleur inconnue avertit, et ne compte pas.
lastwarn('');
etat = warning('off', 'Simulink:Masking:Color');
I = icone('color(''violet''); disp(''a'')', 'autoscale');
[~, vu] = lastwarn();
warning(etat);
assert(strcmp(vu, 'Simulink:Masking:Color') && isequal(I.elements(1).couleur, [0 0 0]));
% Une image : au centre, ou a la place donnee (en pour cent), sa taille aux
% unites de l'icone.
I = icone('image(uint8(zeros(10, 20, 3)))', 'autoscale');
assert(isequal(I.elements.x, [0.25 0.75]) && isequal(I.elements.y, [0.25 0.75]));
I = icone('image(uint8(zeros(10, 20, 3)), [10 20 20 10])', 'pixels');
assert(max(abs([I.elements.x I.elements.y] - [0.1 0.6 0.2 0.7])) < 1e-12);
I = icone('image(uint8(zeros(10, 20, 3)), ''top-left'')', 'pixels');
assert(isequal(I.elements.x, [0 0.5]) && isequal(I.elements.y, [0.5 1]));
fprintf('commandes de dessin : ok\n');

% Dans un modele : le cadre, le fond, GCB, les masques emboites.
new_system('mi');
add_block('built-in/Gain', 'mi/G');
m = Simulink.Mask.create('mi/G');
m.IconUnits = 'pixels';
m.Display = ['p = get_param(gcb, ''Position''); w = p(3) - p(1); h = p(4) - p(2); ' ...
             'patch([0 w w 0], [0 0 h h])'];
G = matlibre_sl_geometrie(matlibre_sl_ouverts('lire', 'mi'));
assert(isempty(G.blocs(1).icone.erreur) && isequal(G.blocs(1).icone.elements.x, [0 1 1 0]));
m.IconFrame = 'off';
G = matlibre_sl_geometrie(matlibre_sl_ouverts('lire', 'mi'));
assert(~G.blocs(1).icone.cadre && G.blocs(1).icone.opaque);
m.IconOpaque = 'transparent';
G = matlibre_sl_geometrie(matlibre_sl_ouverts('lire', 'mi'));
assert(G.blocs(1).icone.cadre && ~G.blocs(1).icone.opaque, ...
       'transparente, une icone garde son cadre');
add_block('built-in/Subsystem', 'mi/S');
add_block('built-in/Gain', 'mi/S/g');
M = Simulink.Mask.create('mi/S');
M.addParameter('Name', 'L', 'Value', '7');
n = Simulink.Mask.create('mi/S/g');
n.addParameter('Name', 'k', 'Value', '2*L');
n.Display = 'disp(num2str(k))';
R = matlibre_sl_ouverts('lire', 'mi');
G = matlibre_sl_geometrie(matlibre_sl_dedans(R, 'S'), R, 'S');
assert(strcmp(G.blocs(1).icone.elements.texte, '14'), 'le masque du dehors compte');
M.IconUnits = 'normalized';
M.Initialization = 'mot = ''init'';';
M.Display = 'text(.5, .5, mot); block_icon(''g'')';
G = matlibre_sl_geometrie(matlibre_sl_ouverts('lire', 'mi'));
assert(isequal({G.blocs(2).icone.elements.texte}, {'init', '14'}));
h = open_system(matlibre_sl_ouverts('lire', 'mi'));
dessin = matlibre_svg();
assert(contains(dessin, '>init<') && contains(dessin, '>14<'));
close(h);
bdclose('all');
fprintf('icone dans le schema : ok\n');

%% --------------------------------------------- la boite et le fichier
new_system('mk');
add_block('built-in/Subsystem', 'mk/S');
add_block('built-in/Gain', 'mk/S/g', 'Gain', 'K*mode');
M = Simulink.Mask.create('mk/S');
M.Type = 'Essai & co';
M.Description = sprintf('deux\nlignes');
M.Help = 'aide';
M.Display = 'disp(''<K>'')';
M.IconUnits = 'normalized';
M.IconFrame = 'off';
M.IconOpaque = 'transparent';
M.RunInitForIconRedraw = 'on';
M.Initialization = sprintf('z = K+1;\nw = z*2;');
M.addParameter('Name', 'K', 'Prompt', 'Gain "K"', 'Value', '3', 'Callback', 'disp(1)');
M.addParameter('Name', 'mode', 'Type', 'popup', 'TypeOptions', {'lent', 'vite & fort'}, ...
               'Value', 'vite & fort', 'Tunable', 'off');
M.addParameter('Name', 'txt', 'Evaluate', 'off', 'Value', 'a<b', 'Hidden', 'on');
M.addParameter('Name', 'c', 'Type', 'checkbox', 'Value', 'on');
G = matlibre_sl_geometrie(matlibre_sl_ouverts('lire', 'mk'));
assert(isequal(G.blocs(1).parametres, {'K', 'mode', 'c'}), 'un parametre cache ne se montre pas');
assert(isequal(G.blocs(1).choix, {'', 'lent|vite & fort', 'on|off'}) && ...
       isequal(G.blocs(1).libelles{1}, 'Gain "K"') && ...
       strcmp(G.blocs(1).typeMasque, 'Essai & co'));
avant = matlibre_sl_ouverts('lire', 'mk').blocs{1}.parametres;
fichier = [tempname '.slx'];
save_system('mk', fichier);
bdclose('all');
load_system(fichier);
[~, nom] = fileparts(fichier);
apres = matlibre_sl_ouverts('lire', nom).blocs{1}.parametres;
assert(isequal(orderfields(rmfield(avant, 'Model')), orderfields(rmfield(apres, 'Model'))), ...
       'le masque relu est celui qu''on a ecrit');
bdclose('all');
delete(fichier);
% Un masque sans parametre garde son icone et son code.
new_system('mk');
add_block('built-in/Subsystem', 'mk/S', 'Mask', 'on', 'MaskDisplay', 'disp(''nu'')');
save_system('mk', fichier);
bdclose('all');
load_system(fichier);
assert(strcmp(get_param([nom '/S'], 'MaskDisplay'), 'disp(''nu'')') && ...
       strcmp(get_param([nom '/S'], 'Mask'), 'on'));
bdclose('all');
delete(fichier);
fprintf('boite de dialogue et fichier .slx : ok\n');

disp('masques : toutes les verifications passent');

function identifiant = refusDe(f)
    identifiant = '';
    try
        f();
    catch err
        identifiant = err.identifier;
    end
end

% L'icone d'un gain masque de 40 x 20 pixels, a une entree et deux sorties,
% dont le masque porte K = 3.
function I = icone(code, unites)
    b = struct('type', 'gain', 'nom', 'g', 'parametres', ...
               struct('Mask', 'on', 'MaskVariables', 'K=@1;', 'MaskValueString', '3', ...
                      'MaskDisplay', code, 'MaskIconUnits', unites));
    I = matlibre_sl_icone(b, struct(), 'm/g', [40 20], [1 2]);
end

function t = textes(code)
    I = icone(code, 'autoscale');
    assert(isempty(I.erreur), I.erreur);
    t = {I.elements(strcmp({I.elements.genre}, 'texte')).texte};
end
