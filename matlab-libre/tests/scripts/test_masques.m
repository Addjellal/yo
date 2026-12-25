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
assert(strcmp(refusDe(@() m.addParameter('Name', 'Position')), ...
              'Simulink:Masking:InvalidParameterName'));
assert(strcmp(refusDe(@() p.set('Name', 'Tag')), 'Simulink:Masking:InvalidParameterName'));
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
% Un type inconnu, une valeur refusee : le modele se charge, le defaut reste.
new_system('mk');
add_block('built-in/Subsystem', 'mk/S');
M = Simulink.Mask.create('mk/S');
M.addParameter('Name', 'K', 'Value', 'a||b');
M.addParameter('Name', 'n', 'Type', 'checkbox', 'Value', 'on');
save_system('mk', fichier);
bdclose('all');
dossier = tempname;
unzip(fichier, dossier);
schema = fullfile(dossier, 'simulink', 'blockdiagram.xml');
if ~contains(fileread(schema), 'checkbox')
    schema = fullfile(dossier, 'simulink', 'systems', 'system_root.xml');
end
texte = fileread(schema);
assert(contains(texte, 'checkbox'));
f = fopen(schema, 'w');
fwrite(f, strrep(texte, 'checkbox', 'cadranfutur'));
fclose(f);
delete(fichier);
contenu = {dir(dossier).name};
zip([fichier(1:end - 4) '.zip'], setdiff(contenu, {'.', '..'}), dossier);
movefile([fichier(1:end - 4) '.zip'], fichier);
avertir = warning('off', 'Simulink:slx:MaskSettingIgnored');
load_system(fichier);
warning(avertir);
assert(strcmp(get_param([nom '/S'], 'K'), 'a||b') && strcmp(get_param([nom '/S'], 'n'), 'on'));
M = Simulink.Mask.get([nom '/S']);
assert(strcmp(M.getParameter('n').Type, 'edit'));
bdclose('all');
delete(fichier);
rmdir(dossier, 's');
% Tous les parametres caches : la boite n'en montre aucun.
new_system('mk');
add_block('built-in/Subsystem', 'mk/S');
M = Simulink.Mask.create('mk/S');
M.addParameter('Name', 'K', 'Value', '3', 'Hidden', 'on');
G = matlibre_sl_geometrie(matlibre_sl_ouverts('lire', 'mk'));
assert(G.blocs(1).masque && isempty(G.blocs(1).parametres));
bdclose('all');
fprintf('boite de dialogue et fichier .slx : ok\n');

%% --------------------------------------- les masques dans la simulation
% Des boutons valent le rang du choix, comme un menu ; une valeur peut
% contenir la barre qui separe les valeurs.
gainMasque('m', '3');
set_param('m/S/g', 'Gain', 'mode');
M = Simulink.Mask.create('m/S');
M.addParameter('Type', 'radiobutton', 'Name', 'mode', ...
               'TypeOptions', {'Fast mode', 'Slow mode'}, 'Value', 'Slow mode');
assert(finale('m') == 6);
M.addParameter('Name', 'q', 'Value', '1|0');
assert(strcmp(M.getParameter('q').Value, '1|0') && ...
       isequal(get_param('m/S', 'MaskValues'), {'Slow mode'; '1|0'}));
% Les variables du masque s'evaluent la ou est le bloc.
assignin(get_param('m', 'ModelWorkspace'), 'Kw', 11);
set_param('m/S', 'q', 'Kw');
W = get_param('m/S', 'MaskWSVariables');
assert(isequal({W.Name}, {'mode', 'q'}) && W(1).Value == 2 && W(2).Value == 11);
W = M.getWorkspaceVariables();
assert(W(2).Value == 11);
bdclose('all');

% Une fonction de l'utilisateur, appelee par le code, change le bloc. Une
% variable encore absente ne se reclame qu'a la simulation.
dossier = tempname;
mkdir(dossier);
f = fopen(fullfile(dossier, 'reglerGainEssai.m'), 'w');
fprintf(f, 'function reglerGainEssai(bloc, K)\nset_param([bloc ''/g''], ''Gain'', num2str(K))\nend\n');
fclose(f);
addpath(dossier);
gainMasque('h', '3');
M = Simulink.Mask.create('h/S');
M.addParameter('Name', 'K', 'Value', '2');
M.Initialization = 'reglerGainEssai(gcb, K)';
assert(strcmp(get_param('h/S/g', 'Gain'), '2'));
clear gainEssai
set_param('h/S', 'K', 'gainEssai');
assert(~isempty(refusDe(@() sim('h', 'StopTime', '0'))));
gainEssai = 5;
assert(finale('h') == 15);
bdclose('all');
rmpath(dossier);
rmdir(dossier, 's');

% Un masque dans un modele reference : son code tourne aussi.
new_system('ref9');
add_block('built-in/Subsystem', 'ref9/S');
add_block('built-in/Outport', 'ref9/y');
add_block('built-in/Constant', 'ref9/S/g', 'Value', '1');
add_block('built-in/Outport', 'ref9/S/y');
add_line('ref9/S', 'g/1', 'y/1');
add_line('ref9', 'S/1', 'y/1');
M = Simulink.Mask.create('ref9/S');
M.addParameter('Name', 'K', 'Value', '4');
M.Initialization = 'set_param([gcb ''/g''], ''Value'', num2str(K))';
set_param('ref9/S/g', 'Value', '1');
new_system('top');
add_block('simulink/Ports & Subsystems/Model', 'top/ref', 'ModelName', 'ref9');
add_block('built-in/Outport', 'top/y');
add_line('top', 'ref/1', 'y/1');
assert(finale('top') == 4);
bdclose('all');

% La variante inactive ne s'evalue pas, meme si un autre code change son bloc.
gainMasque('v', '3');
M = Simulink.Mask.create('v/S');
M.addParameter('Name', 'K', 'Value', '2');
M.Initialization = 'set_param([gcb ''/g''], ''Gain'', num2str(K))';
add_block('simulink/Ports & Subsystems/Variant Subsystem', 'v/V');
set_param('v/V', 'VariantControlMode', 'expression');
set_param('v/V/Choix1', 'VariantControl', 'true');
set_param('v/V/Choix2', 'VariantControl', 'false');
M = Simulink.Mask.create('v/V/Choix2');
M.addParameter('Name', 'P', 'Value', 'absente');
M.Initialization = 'set_param(gcb, ''Tag'', ''x'')';
assert(finale('v') == 6);
bdclose('all');

% Un code qui echoue n'empeche pas d'ouvrir le bloc.
new_system('e');
add_block('built-in/Subsystem', 'e/S');
add_block('built-in/Subsystem', 'e/S/T');
M = Simulink.Mask.create('e/S');
M.addParameter('Name', 'K', 'Value', '7');
M.addParameter('Name', 'vide', 'Value', 'absente');
M.Initialization = 'tau = 1 / vide(1);';
M = Simulink.Mask.create('e/S/T');
M.addParameter('Name', 'L', 'Value', 'K');
M.Display = 'disp(num2str(L))';
racine = matlibre_sl_ouverts('lire', 'e');
G = matlibre_sl_geometrie(matlibre_sl_dedans(racine, 'S'), racine, 'S');
assert(isempty(G.blocs(1).icone.erreur) && strcmp(G.blocs(1).icone.elements(end).texte, '7'));
bdclose('all');

% Un lien de bibliotheque dans un sous-systeme ordinaire : son code tourne sur
% le bloc que la bibliotheque porte aujourd'hui.
new_system('bib', 'Library');
add_block('built-in/Subsystem', 'bib/L');
add_block('built-in/Constant', 'bib/L/c', 'Value', '1');
add_block('built-in/Outport', 'bib/L/y');
add_line('bib/L', 'c/1', 'y/1');
M = Simulink.Mask.create('bib/L');
M.SelfModifiable = 'on';
M.addParameter('Name', 'K', 'Value', '2');
M.Initialization = 'set_param([gcb ''/c''], ''Value'', num2str(K))';
new_system('u');
add_block('built-in/Subsystem', 'u/S');
add_block('bib/L', 'u/S/L');
add_block('built-in/Outport', 'u/S/y');
add_line('u/S', 'L/1', 'y/1');
add_block('built-in/Outport', 'u/y');
add_line('u', 'S/1', 'y/1');
assert(finale('u') == 2);
M.Initialization = 'set_param([gcb ''/c''], ''Value'', num2str(10 * K))';
assert(finale('u') == 20);
bdclose('all');
fprintf('masques dans la simulation : ok\n');

%% ---------------------------------------- ce que lit et range l'editeur
bdclose('all');
m = add_block(new_system('edite'), 'gain', 'g', 'Gain', '2*K');
F = matlibre_sl_editeur_masque('lire', m, 'g');
assert(~F.masque && isempty(F.parametres) && isequal(F.reglages(:, 2), F.reglages(:, 3)));
choix = sprintf('lent\nvite');
liste = {{'Name', 'K', 'Prompt', 'Gain du bloc', 'Value', '3'}, ...
         {'Name', 'mode', 'Type', 'popup', 'TypeOptions', choix, 'Value', 'vite', ...
          'Evaluate', 'off'}};
m = matlibre_sl_editeur_masque('poser', m, 'g', {'MaskType', 'Double', ...
                               'MaskInitialization', 'a = 2*K;'}, liste);
assert(strcmp(get_param(m, 'g', 'K'), '3') && strcmp(get_param(m, 'g', 'mode'), 'vite'));
assert(isequal(get_param(m, 'g', 'MaskPrompts'), {'Gain du bloc'; ''}));
F = matlibre_sl_editeur_masque('lire', m, 'g');
assert(F.masque && isequal(F.reglages(1, :), {'MaskType', 'Double', ''}));
P = struct(F.parametres{2}{:});
assert(strcmp(P.TypeOptions, choix) && strcmp(P.Evaluate, 'off') && strcmp(P.Type, 'popup'));
% relire puis reposer ne change rien
R = reshape(F.reglages(:, 1:2).', 1, []);
G = matlibre_sl_editeur_masque('lire', ...
        matlibre_sl_editeur_masque('poser', m, 'g', R, F.parametres), 'g');
assert(isequal(G, F));
% l'essai : un code qui echoue n'empeche pas de poser, un nom invalide si
[t, refus] = matlibre_sl_editeur_masque('verifier', m, '', 'g', R, F.parametres);
assert(isempty(t) && ~refus);
[t, refus] = matlibre_sl_editeur_masque('verifier', m, '', 'g', ...
                                        {'MaskInitialization', 'a = inconnue + K;'}, liste);
assert(contains(t, 'inconnue') && ~refus);
[t, refus] = matlibre_sl_editeur_masque('verifier', m, '', 'g', {}, {{'Name', '1a'}});
assert(contains(t, '1a') && refus);
[~, refus] = matlibre_sl_editeur_masque('verifier', m, '', 'g', {}, liste([1 1]));
assert(refus, 'un nom ne se prend pas deux fois');
[~, refus] = matlibre_sl_editeur_masque('verifier', m, '', 'g', {}, ...
    {{'Name', 'p', 'Type', 'popup', 'TypeOptions', 'a', 'Value', 'b'}});
assert(refus, 'un menu ne prend que ses choix');
% un nom que le bloc porte deja, et un parametre promu qu'il n'a pas
for nom = {'Position', 'Gain', 'Name', 'MaskType'}
    [t, refus] = matlibre_sl_editeur_masque('verifier', m, '', 'g', {}, {{'Name', nom{1}}});
    assert(refus && contains(t, nom{1}), nom{1});
end
[t, refus] = matlibre_sl_editeur_masque('verifier', m, '', 'g', {}, ...
    {{'Name', 'G', 'Type', 'promote', 'TypeOptions', 'Gian', 'Value', '7'}});
assert(refus && contains(t, 'Gian'));
assert(strcmp(refusDe(@() matlibre_sl_editeur_masque('poser', m, 'g', {}, ...
    {{'Name', 'G', 'Type', 'promote', 'TypeOptions', ['Gain' newline 'Gian'], ...
      'Value', '7'}})), 'Simulink:Masking:InvalidPromotion'));
assert(strcmp(refusDe(@() matlibre_sl_editeur_masque('poser', m, 'g', {}, ...
    {{'Name', 'G', 'Type', 'promote', 'TypeOptions', 'dedans/Gain', 'Value', '7'}})), ...
    'Simulink:Masking:InvalidPromotion'), 'un gain n''a pas de bloc dedans');
% un code qui change le modele n'est pas joue : les valeurs le sont, et on le dit
code = {'MaskInitialization', 'set_param(gcb, ''Gain'', ''4'');'};
[t, refus, joue] = matlibre_sl_editeur_masque('verifier', m, '', 'g', code, ...
                                              {{'Name', 'K', 'Value', 'absente_ici'}});
assert(contains(t, 'absente_ici') && ~refus && ~joue);
un = {{'Name', 'K', 'Value', '1'}};
[t, ~, joue] = matlibre_sl_editeur_masque('verifier', m, '', 'g', code, un);
assert(isempty(t) && ~joue);
code{2} = 'a = K;';
[t, ~, joue] = matlibre_sl_editeur_masque('verifier', m, '', 'g', code, un);
assert(isempty(t) && joue);
% dans un sous-systeme, GCB dit tout le chemin
dehors = add_block(new_system('dehors'), 'subsystem', 'boite', 'Model', m);
t = matlibre_sl_editeur_masque('verifier', dehors, 'boite', 'g', ...
                               {'MaskInitialization', 'error(gcb);'}, {});
assert(contains(t, 'dehors/boite/g'));
% ce qu'on ne dit plus reprend son defaut ; un parametre promu prend la
% valeur de son bloc, et la lui rend
m = matlibre_sl_editeur_masque('poser', m, 'g', {}, ...
    {{'Name', 'G', 'Type', 'promote', 'TypeOptions', 'Gain'}});
assert(isempty(get_param(m, 'g', 'MaskType')) && strcmp(get_param(m, 'g', 'G'), '2*K'));
m = matlibre_sl_editeur_masque('poser', m, 'g', {}, ...
    {{'Name', 'G', 'Type', 'promote', 'TypeOptions', 'Gain', 'Value', '7'}});
assert(strcmp(get_param(m, 'g', 'Gain'), '7'));
m = matlibre_sl_editeur_masque('demasquer', m, 'g');
F = matlibre_sl_editeur_masque('lire', m, 'g');
assert(~F.masque && strcmp(get_param(m, 'g', 'Gain'), '7'));

disp('masques : toutes les verifications passent');

% Une constante, un sous-systeme S qui porte un gain g, une sortie.
function gainMasque(nom, valeur)
    new_system(nom);
    add_block('built-in/Constant', [nom '/c'], 'Value', valeur);
    add_block('built-in/Subsystem', [nom '/S']);
    add_block('built-in/Outport', [nom '/y']);
    add_block('built-in/Inport', [nom '/S/u']);
    add_block('built-in/Gain', [nom '/S/g']);
    add_block('built-in/Outport', [nom '/S/y']);
    add_line([nom '/S'], {'u/1', 'g/1'}, {'g/1', 'y/1'});
    add_line(nom, {'c/1', 'S/1'}, {'S/1', 'y/1'});
end

% La sortie du modele a l'instant zero.
function v = finale(nom)
    r = sim(nom, 'StopTime', '0');
    v = r.yout{1}.Values.Data(end);
end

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
