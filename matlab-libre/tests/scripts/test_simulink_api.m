% L'API de Simulink par les noms et les poignées, comme l'emploient les
% scripts : bâtir, régler, lire et simuler un modèle de la session, les
% rappels de ses blocs, la fiche du modèle.
%
% Sources (mathworks.com, R2026b) : add_block, add_line, find_system,
% getfullname, gcb, gcbh, gcs, « Block Callbacks », « Model Callbacks »,
% « Save Models », « Manage Model Versions and Specify Model Properties ».

% --- les noms et les poignées ---------------------------------------------------
% Un modèle chargé — NEW_SYSTEM sans sortie, LOAD_SYSTEM, OPEN_SYSTEM — se
% bâtit, se règle, se lit et se simule par les chemins de ses blocs et par
% leurs poignées, comme dans Simulink.
bdclose('all');
new_system('api106');
hc106 = add_block('built-in/Constant', 'api106/c', 'Value', '3');
add_block('simulink/Math Operations/Gain', 'api106/g', 'Gain', '2');
add_block('built-in/Outport', 'api106/y');
hl106 = add_line('api106', 'c/1', 'g/1');
add_line('api106', 'g/1', 'y/1', 'autorouting', 'on');
set_param('api106', 'SaveFormat', 'Array', 'Solver', 'ode4', 'FixedStep', '0.5', 'StopTime', '1');
assert(isnumeric(hc106) && isscalar(hc106) && strcmp(get_param(hc106, 'Name'), 'c') && ...
       strcmp(getfullname(hc106), 'api106/c'), 'ADD_BLOCK rend la poignee du bloc pose');
assert(strcmp(get_param('api106/g', 'Gain'), '2') && strcmp(get_param('api106/g', 'BlockType'), ...
    'Gain') && ...
       strcmp(get_param('api106/g', 'Type'), 'block') && strcmp(get_param('api106', 'Type'), ...
           'block_diagram') && ...
       strcmp(get_param('api106/g', 'Parent'), 'api106') && isempty(get_param('api106', ...
           'Parent')) && ...
       strcmp(get_param('api106', 'Solver'), 'ode4'), 'GET_PARAM par le chemin');
r106 = sim('api106');
assert(r106.yout(end) == 6, 'SIM(''nom'') simule le modele charge');
assert(isequal(find_system('api106'), {'api106'; 'api106/c'; 'api106/g'; 'api106/y'}) && ...
       isequal(find_system('api106', 'BlockType', 'Gain'), {'api106/g'}) && ...
       isequal(find_system('api106', 'Type', 'block_diagram'), {'api106'}), ...
       'FIND_SYSTEM : le systeme, puis ses blocs, en chemins complets');
assert(isequal(get_param({'api106/c', 'api106/g'}, 'Name'), {'c', 'g'}) && ...
       isequal(getSimulinkBlockHandle({'api106/c', 'api106/absent'}), [hc106 -1]), ...
       'plusieurs objets a la fois ; -1 pour un chemin qui ne mene a rien');
assert(strcmp(bdroot('api106/g'), 'api106') && strcmp(bdroot(hc106), 'api106'), ...
       'BDROOT remonte au modele');
% La poignée suit le bloc renommé, ses ports aussi.
hg106 = getSimulinkBlockHandle('api106/g');
ph106 = get_param(hg106, 'PortHandles');
set_param(hg106, 'Name', 'k');
assert(strcmp(getfullname(hg106), 'api106/k') && strcmp(get_param(hg106, 'Gain'), '2'), ...
       'un bloc renomme garde sa poignee');
ph106b = get_param('api106/k', 'PortHandles');
assert(isequal(ph106b.Inport, ph106.Inport) && isequal(ph106b.Outport, ph106.Outport), ...
       'et ses ports gardent les leurs');
% Le signal : par la poignée de port, ou par celle de la ligne.
set_param(ph106.Outport(1), 'Name', 'sortie', 'DataLogging', 'on');
set_param(hl106, 'Name', 'consigne');
assert(strcmp(get_param(ph106.Outport(1), 'Name'), 'sortie') && ...
       strcmp(get_param(hl106, 'Name'), 'consigne') && ...
       get_param(hl106, 'SrcBlockHandle') == hc106 && get_param(hl106, ...
           'DstBlockHandle') == hg106 && ...
       get_param(hl106, 'DstPortHandle') == ph106.Inport(1) && strcmp(get_param(hl106, 'Type'), ...
           'line'), ...
       'la ligne : ses deux bouts, ses ports, son signal');
r106 = sim('api106');
journal106 = r106.logsout;
signal106 = journal106{1};
donnees106 = signal106.Values.Data;
assert(strcmp(signal106.Name, 'sortie') && donnees106(end) == 6, ...
       'le signal nomme par sa poignee se journalise');
lh106 = get_param('api106/k', 'LineHandles');
assert(lh106.Inport == hl106 && lh106.Outport > 0, 'LINEHANDLES : les lignes du bloc');
delete_line(hl106);
lh106 = get_param('api106/k', 'LineHandles');
assert(lh106.Inport == -1, 'DELETE_LINE(H) retire la ligne');
phc106 = get_param('api106/c', 'PortHandles');
add_line('api106', phc106.Outport(1), ph106.Inport(1));
lh106 = get_param('api106/k', 'LineHandles');
assert(lh106.Inport > 0, 'ADD_LINE par les poignees de ports');
% Nom unique, recopie.
h1 = add_block('built-in/Gain', 'api106/k', 'MakeNameUnique', 'on');
assert(strcmp(getfullname(h1), 'api106/k1'), 'MAKENAMEUNIQUE choisit un nom libre');
add_block('api106/k', 'api106/copie');
assert(strcmp(get_param('api106/copie', 'Gain'), '2'), 'un bloc d''un modele charge se recopie');
delete_block({'api106/k1'});
delete_block(getSimulinkBlockHandle('api106/copie'));
assert(numel(find_system('api106')) == 4, 'DELETE_BLOCK d''une cellule, d''une poignee');
% Sous-systèmes : le Subsystem de la bibliothèque garni, built-in/Subsystem vide.
add_block('simulink/Ports & Subsystems/Subsystem', 'api106/s');
assert(isequal(find_system('api106/s'), {'api106/s'; 'api106/s/In1'; 'api106/s/Out1'}), ...
       'le Subsystem de la bibliotheque : une entree reliee a une sortie');
add_block('built-in/Subsystem', 'api106/vide');
assert(isequal(find_system('api106/vide'), {'api106/vide'}), 'built-in/Subsystem est vide');
delete_line('api106/s', 'In1/1', 'Out1/1');
add_block('built-in/Gain', 'api106/s/g', 'Gain', '10');
add_line('api106/s', 'In1/1', 'g/1');
add_line('api106/s', 'g/1', 'Out1/1');
add_block('built-in/Outport', 'api106/z');
add_line('api106', 'c/1', 's/1');
add_line('api106', 's/1', 'z/1');
r106 = sim('api106');
assert(r106.yout(end, 2) == 30 && strcmp(get_param('api106/s/g', 'Parent'), 'api106/s'), ...
       'un sous-systeme se garnit par ses chemins');
assert(isequal(find_system('api106', 'SearchDepth', 1, 'BlockType', 'Gain'), {'api106/k'}) && ...
       isequal(find_system('api106', 'BlockType', 'Gain'), {'api106/k'; 'api106/s/g'}) && ...
       isequal(find_system('api106', 'RegExp', 'on', 'Name', '^[gk]$'), ...
           {'api106/k'; 'api106/s/g'}) && ...
       isequal(find_system('api106', 'CaseSensitive', 'off', 'BlockType', 'gain'), ...
               {'api106/k'; 'api106/s/g'}) && ...
       isequal(find_system('api106', 'Gain', '10'), {'api106/s/g'}), ...
       'FIND_SYSTEM : profondeur, expressions, casse, parametres');
h106 = find_system('api106', 'FindAll', 'on', 'Name', 'g');
assert(isnumeric(h106) && numel(h106) == 1 && strcmp(getfullname(h106), 'api106/s/g'), ...
       'FINDALL rend les poignees');
% Un sous-système masqué de paramètres ne s'ouvre qu'avec LookUnderMasks.
add_block('built-in/Subsystem', 'api106/m', 'Mask', 'on', 'MaskVariables', 'K=@1;', ...
          'MaskValueString', '2');
add_block('built-in/Gain', 'api106/m/cache');
assert(~any(strcmp(find_system('api106'), 'api106/m/cache')) && ...
       any(strcmp(find_system('api106', 'LookUnderMasks', 'all'), 'api106/m/cache')), ...
       'LOOKUNDERMASKS ouvre les masques');
remplaces106 = replace_block('api106', 'Gain', 'built-in/Abs', 'noprompt');
assert(isequal(sort(remplaces106), sort({'api106/k'; 'api106/m/cache'; 'api106/s/g'})) && ...
       strcmp(get_param('api106/s/g', 'BlockType'), 'Abs'), ...
       'REPLACE_BLOCK remplace dans tout le modele, et rend les chemins');
% Le modèle chargé s'écrit et se relit, et SIM le préfère à une variable
% qui n'est pas un modèle.
fichier106 = [tempname() '.m'];
save_system('api106', fichier106);
api106 = 5; %#ok<NASGU>
r106 = sim('api106');
assert(r106.yout(end, 1) == 3, ...
    'une variable qui n''est pas un modele ne masque pas le modele charge');
clear api106
relu106 = load_system(fichier106);
delete(fichier106);
assert(numel(relu106.blocs) == 7, 'SAVE_SYSTEM(''nom'') ecrit le modele charge');
bdclose('api106');
assert(getSimulinkBlockHandle('api106/c') == -1, 'un modele decharge n''a plus de blocs');

% Les refus, nommés.
new_system('refus106');
add_block('built-in/Constant', 'refus106/c');
add_block('built-in/Gain', 'refus106/g');
add_line('refus106', 'c/1', 'g/1');
add_block('built-in/Subsystem', 'refus106/s');
add_block('built-in/Gain', 'refus106/s/k');
phk106 = get_param('refus106/s/k', 'PortHandles');
phg106 = get_param('refus106/g', 'PortHandles');
refus106 = {
    @() add_block('built-in/Gain', 'absent106/g'), 'Simulink:Commands:InvSimulinkObjectName'
    @() add_block('built-in/Gain', 'refus106'), 'Simulink:Commands:AddBlockInvalidDest'
    @() add_block('built-in/Gain', 'refus106/g'), 'Simulink:Commands:AddBlockCantAdd'
    @() add_block('built-in/Gain', 'refus106/g/x'), 'Simulink:Commands:PasUnSousSysteme'
    @() add_block('built-in/Introuvable', 'refus106/x'), 'Simulink:Commands:InvalidBlockType'
    @() new_system('refus106'), 'Simulink:Commands:NewSysAlreadyExists'
    @() new_system('1abc'), 'Simulink:LoadSave:InvalidBlockDiagramName'
    @() get_param('refus106/absent', 'Gain'), 'Simulink:Commands:InvSimulinkObjectName'
    @() get_param('refus106/g', 'Absent'), 'Simulink:Commands:ParamUnknown'
    @() get_param('refus106/g'), 'Simulink:Commands:GetParamArguments'
    @() set_param('refus106/g', 'Absent', 1), 'Simulink:Commands:ParamUnknown'
    @() set_param('refus106/g', 'Gain'), 'Simulink:Commands:SetParamArguments'
    @() set_param('refus106/g', 'Name', 'c'), 'Simulink:Commands:SetParamNameExists'
    @() set_param(phg106.Inport(1), 'Name', 'x'), 'Simulink:Commands:ParamReadOnly'
    @() delete_block('refus106'), 'Simulink:Commands:InvSimulinkObjectName'
    @() delete_block('refus106/absent'), 'Simulink:Commands:InvSimulinkObjectName'
    @() add_line('refus106', 'c/1', 'g/1'), 'Simulink:Commands:AddLineDestConnected'
    @() add_line('refus106', 'c/1', 'g/1', 'autorouting', 'peutetre'), 'Simulink:Data:InvalidValue'
    @() add_line('refus106', phk106.Outport(1), phg106.Inport(1)), ...
        'Simulink:Commands:InvalidPortHandle'
    @() add_line('refus106', phg106.Inport(1), phg106.Inport(1)), ...
        'Simulink:Commands:InvalidPortHandle'
    @() delete_line('refus106', 'g/1', 'c/1'), 'Simulink:Commands:DeleteLineNoLine'
    @() get_param(123456.5, 'Name'), 'Simulink:Commands:InvSimulinkObjectHandle'
    @() find_system('refus106', 'SearchDepth', -1), 'Simulink:Commands:FindSystemInvalidOption'
    @() find_system('refus106', 'LookUnderMasks', 'parfois'), ...
        'Simulink:Commands:FindSystemInvalidOption'
    };
for k = 1:size(refus106, 1)
    vu106 = '';
    try
        refus106{k, 1}();
    catch err
        vu106 = err.identifier;
    end
    assert(strcmp(vu106, refus106{k, 2}), sprintf('refus %d : %s attendu, %s rendu', k, ...
                                                  refus106{k, 2}, vu106));
end
% Une poignée suit son bloc ; celle d'un bloc effacé ne vaut plus, et celui
% qui reprend son nom en a une autre.
hg106 = getSimulinkBlockHandle('refus106/g');
hk106 = getSimulinkBlockHandle('refus106/s/k');
set_param('refus106/s', 'Name', 't');
assert(strcmp(getfullname(hk106), 'refus106/t/k') && ...
       getSimulinkBlockHandle('refus106/s/k') == -1, 'les poignees du dedans suivent');
set_param('refus106', 'Name', 'neuf106');
assert(strcmp(getfullname(hk106), 'neuf106/t/k'), 'et celles du modele renomme');
delete_block(hg106);
vu106 = '';
try
    getfullname(hg106);
catch err
    vu106 = err.identifier;
end
add_block('built-in/Gain', 'neuf106/g');
assert(strcmp(vu106, 'Simulink:Commands:InvSimulinkObjectHandle') && ...
       getSimulinkBlockHandle('neuf106/g') ~= hg106, 'la poignee d''un bloc efface ne vaut plus');
bdclose('all');

% Batterie : chaque type de bloc du catalogue, posé seul entre des
% constantes et des sorties, bâti une fois par les valeurs et une fois par
% les noms — même schéma, même simulation, ou même refus.
catalogue106 = matlibre_sl_catalogue();
regle106 = {'SaveFormat', 'Array', 'Solver', 'ode4', 'FixedStep', 0.1, 'StopTime', 0.3};
dossier106 = tempname();
mkdir(dossier106);
avant106 = pwd();
cd(dossier106);
nCas106 = 0;
nRefus106 = 0;
echecs106 = {};
for kT = 1:numel(catalogue106)
    entree106 = catalogue106(kT);
    if strcmp(entree106.famille, 'Interne')
        continue
    end
    try
        [v106, ok106] = allerModele(entree106.type, {}, 0.5);
    catch
        continue
    end
    if ~ok106
        continue
    end
    % les deux formes n'ont pas le même défaut de période pour ces blocs (-1
    % quand on les désigne par leur nom, comme dans Simulink) : on la donne
    if any(strcmp(entree106.type, {'delay', 'discreteintegrator', 'discretetransferfcn', ...
                                   'discretefilter', 'discretestatespace', 'zoh'}))
        v106 = set_param(v106, 'b1', 'SampleTime', 0.1);
    end
    % la source : le type de Simulink s'il désigne ce bloc, sinon son chemin
    % dans la bibliothèque, sinon son nom MatLibre
    source106 = ['built-in/' entree106.simulink];
    try
        retour106 = matlibre_sl_catalogue('type', entree106.simulink);
        if ~strcmp(retour106.type, entree106.type)
            source106 = '';
        end
    catch
        source106 = '';
    end
    if isempty(source106)
        source106 = ['built-in/' entree106.type];
    end
    try
        new_system('nom106');
        for b = 1:numel(v106.blocs)
            bloc106 = v106.blocs{b};
            couples106 = [fieldnames(bloc106.parametres).'; struct2cell(bloc106.parametres).'];
            if b == 1
                add_block(source106, ['nom106/' bloc106.nom], couples106{:});
            else
                add_block(['built-in/' bloc106.type], ['nom106/' bloc106.nom], couples106{:});
            end
        end
        for l = 1:size(v106.liens, 1)
            lien106 = v106.liens(l, :);
            add_line('nom106', sprintf('%s/%d', v106.blocs{lien106(1)}.nom, lien106(4)), ...
                     sprintf('%s/%d', v106.blocs{lien106(2)}.nom, lien106(3)));
        end
    catch err
        echecs106{end + 1} = sprintf('%s : construction par les noms, %s : %s', ...
                                     entree106.type, err.identifier, err.message); %#ok<SAGROW>
        bdclose('nom106');
        continue
    end
    parValeur106 = '';
    parNom106 = '';
    yv106 = [];
    yn106 = [];
    try
        evalc('rv106 = sim(v106, regle106{:});');
        yv106 = rv106.yout;
    catch err
        parValeur106 = err.identifier;
    end
    try
        evalc('rn106 = sim(''nom106'', regle106{:});');
        yn106 = rn106.yout;
    catch err
        parNom106 = err.identifier;
    end
    bdclose('nom106');
    nCas106 = nCas106 + 1;
    if strcmp(entree106.type, 'subsystem')
        % un sous-système sans modèle est refusé ; 'built-in/Subsystem'
        % en porte un, vide, qui se simule
        if ~(strcmp(parValeur106, 'Simulink:Commands:SousSystemeVide') && isempty(parNom106))
            echecs106{end + 1} = 'subsystem : built-in/Subsystem vide doit se simuler'; %#ok<SAGROW>
        end
    elseif ~strcmp(parValeur106, parNom106)
        echecs106{end + 1} = sprintf('%s : par les valeurs ''%s'', par les noms ''%s''', ...
                                     entree106.type, parValeur106, parNom106); %#ok<SAGROW>
    elseif isempty(parValeur106)
        if ~isequaln(double(yv106), double(yn106))
            echecs106{end + 1} = sprintf('%s : les simulations different', ...
                entree106.type); %#ok<SAGROW>
        end
    else
        nRefus106 = nRefus106 + 1;
    end
end
cd(avant106);
rmdir(dossier106, 's');
assert(isempty(echecs106), sprintf('par les noms : %s', strjoin(echecs106, ' ; ')));
fprintf('API par les noms : %d types de blocs batis des deux facons, %d refus identiques\n', ...
        nCas106, nRefus106);

% --- les rappels des blocs ------------------------------------------------------
% Chaque bloc porte ses rappels — InitFcn, StartFcn, StopFcn, CopyFcn,
% DeleteFcn, NameChangeFcn, MoveFcn, LoadFcn, PreSaveFcn, PostSaveFcn,
% OpenFcn, ModelCloseFcn, DestroyFcn — ; pendant l'un d'eux, GCB, GCBH et
% GCS désignent le bloc et son système.
bdclose('all');
evalin('base', 'journal109 = {};');
note109 = @(t) ['journal109{end + 1} = ' t ';'];
new_system('rap109');
set_param('rap109', 'InitFcn', note109('''modele init'''), 'StartFcn', ...
    note109('''modele start'''), ...
          'StopFcn', note109('''modele stop'''));
add_block('built-in/Constant', 'rap109/c', 'Value', '1', 'InitFcn', note109('[''init '' gcb]'), ...
          'StartFcn', note109('[''start '' gcs]'), 'StopFcn', note109('''stop c'''));
add_block('built-in/Gain', 'rap109/g', 'Gain', '1', ...
          'InitFcn', ['set_param(gcb, ''Gain'', ''5''); ' note109('''init g''')]);
add_block('simulink/Ports & Subsystems/Subsystem', 'rap109/s');
set_param('rap109/s/In1', 'InitFcn', note109('[''init '' gcb '' dans '' gcs]'));
add_block('built-in/Outport', 'rap109/y');
add_line('rap109', 'c/1', 'g/1');
add_line('rap109', 'g/1', 's/1');
add_line('rap109', 's/1', 'y/1');
set_param('rap109', 'SaveFormat', 'Array', 'Solver', 'ode4', 'FixedStep', '1', 'StopTime', '1');
r109 = sim('rap109');
assert(isequal(evalin('base', 'journal109'), {'modele init', 'init rap109/c', 'init g', ...
                                              'init rap109/s/In1 dans rap109/s', 'modele start', ...
                                              'start rap109', 'stop c', 'modele stop'}), ...
       'InitFcn du modele puis des blocs, StartFcn, puis StopFcn des blocs puis du modele');
assert(all(r109.yout == 5) && strcmp(get_param('rap109/g', 'Gain'), '5'), ...
       'un InitFcn qui regle son bloc vaut pour la simulation');
assert(isempty(gcb()) && gcbh() == -1 && strcmp(gcs(), 'rap109') && ...
       isempty(get_param('rap109/y', 'InitFcn')), ...
       'hors de tout rappel, aucun bloc n''est courant ; un rappel non pose est vide');
% Les rappels de l'édition.
evalin('base', 'journal109 = {};');
add_block('built-in/Gain', 'rap109/k', 'CopyFcn', note109('[''copie '' gcb]'), ...
          'PreCopyFcn', note109('[''avant copie '' gcb]'), ...
          'NameChangeFcn', note109('[''nom '' get_param(gcbh, ''Name'')]'), ...
          'MoveFcn', note109('''deplace'''), 'DeleteFcn', note109('[''efface '' gcb]'), ...
          'PreDeleteFcn', note109('''avant effacement'''), ...
          'OpenFcn', note109('[''ouvert '' gcb]'));
add_block('rap109/k', 'rap109/k2');
set_param('rap109/k2', 'Name', 'k3');
set_param('rap109/k3', 'Position', [10 10 40 40]);
open_system('rap109/k3');
delete_block('rap109/k3');
assert(isequal(evalin('base', 'journal109'), {'avant copie rap109/k', 'copie rap109/k2', ...
                                              'nom k3', 'deplace', 'ouvert rap109/k3', ...
                                              'avant effacement', 'efface rap109/k3'}), ...
       'PreCopyFcn, CopyFcn, NameChangeFcn, MoveFcn, OpenFcn, PreDeleteFcn, DeleteFcn');
% Enregistrer, charger, fermer.
evalin('base', 'journal109 = {};');
set_param('rap109/c', 'PreSaveFcn', note109('''avant sauvegarde'''), ...
          'PostSaveFcn', note109('''apres sauvegarde'''), 'LoadFcn', ...
              note109('[''charge '' gcb]'), ...
          'ModelCloseFcn', note109('''fermeture'''), 'DestroyFcn', note109('''detruit'''));
fichier109 = [tempname() '.slx'];
save_system('rap109', fichier109);
[~, base109] = fileparts(fichier109);
bdclose(base109);   % le modèle a pris le nom de son fichier
relu109 = load_system(fichier109);
bdclose(relu109.nom);
delete(fichier109);
fin109 = {'fermeture', ['efface ' base109 '/k'], 'detruit'};
assert(isequal(evalin('base', 'journal109'), [{'avant sauvegarde', 'apres sauvegarde'}, fin109, ...
                                              {['charge ' base109 '/c']}, fin109]), ...
       'PreSaveFcn, PostSaveFcn, LoadFcn ; ModelCloseFcn, puis DeleteFcn, puis DestroyFcn');

% Ce que dit la page « Block Callbacks » : un bloc en commentaire n'exécute
% pas ses rappels de simulation, une variante inactive non plus ;
% NameChangeFcn passe par les blocs du dedans, puis par le sous-système ;
% les PreCopyFcn précèdent tous les CopyFcn ; DeleteChildFcn suit
% l'effacement ; la poignée vaut encore pendant DeleteFcn, plus pendant
% DestroyFcn ; CloseFcn répond à CLOSE_SYSTEM du bloc.
new_system('regles109');
evalin('base', 'journal109 = {};');
add_block('built-in/Subsystem', 'regles109/s', 'NameChangeFcn', note109('[''nom '' gcb]'), ...
          'DeleteChildFcn', note109('[''enfant '' gcb]'));
add_block('built-in/Gain', 'regles109/s/g', 'NameChangeFcn', note109('[''nom '' gcb]'), ...
          'PreCopyFcn', note109('''avant'''), 'CopyFcn', note109('[''copie '' gcb]'), ...
          'DeleteFcn', note109('gcbh > 0'), 'DestroyFcn', note109('gcbh'), ...
          'CloseFcn', note109('gcs'), 'InitFcn', note109('''init'''));
set_param('regles109/s', 'PreCopyFcn', note109('''avant s'''), 'CopyFcn', note109('''copie s'''));
add_block('regles109/s', 'regles109/t');
set_param('regles109/t', 'Name', 'u');
close_system('regles109/u/g');
set_param('regles109/u', 'Commented', 'on');
set_param('regles109/s/g', 'Commented', 'on');
set_param('regles109', 'InitFcn', note109('[gcs '' '' bdroot]'), 'Solver', 'ode4');
sim('regles109', 1);
delete_block('regles109/u/g');
assert(isequal(evalin('base', 'journal109'), ...
               {'avant s', 'avant', 'copie s', 'copie regles109/t/g', 'nom regles109/u/g', ...
                'nom regles109/u', 'regles109/u', 'regles109 regles109', true, -1, ...
                'enfant regles109/u'}), 'les regles de la page Block Callbacks');
% GCB(SYSTEME) : le bloc de ce système qui contient le bloc courant
set_param('regles109/s/g', 'OpenFcn', ...
    'vu109 = {gcb(''regles109''), gcb(''regles109/s''), gcb(bdroot)};');
open_system('regles109/s/g');
assert(isequal(evalin('base', 'vu109'), {'regles109/s', 'regles109/s/g', 'regles109/s'}), ...
       'GCB(SYSTEME)');
evalin('base', 'clear vu109');
% Deux variantes : seule l'active exécute son InitFcn.
evalin('base', 'journal109 = {}; V109 = 2;');
add_block('simulink/Ports & Subsystems/Variant Subsystem', 'regles109/v');
for k = find_system('regles109/v', 'SearchDepth', 1, 'BlockType', 'SubSystem').'
    if ~strcmp(k{1}, 'regles109/v')
        set_param(k{1}, 'InitFcn', note109('gcb'));
    end
end
actives109 = find_system('regles109/v', 'SearchDepth', 1, 'BlockType', 'SubSystem');
set_param(actives109{2}, 'VariantControl', 'V109 == 1');
set_param(actives109{3}, 'VariantControl', 'V109 == 2');
sim('regles109', 1);
assert(isequal(evalin('base', 'journal109'), {'regles109 regles109', actives109{3}}), ...
       'la variante inactive n''execute pas son InitFcn');
evalin('base', 'clear V109');

% Les refus : une erreur dans un rappel nomme le rappel et le bloc ; la
% simulation qui échoue exécute encore les StopFcn.
new_system('err109');
add_block('built-in/Constant', 'err109/c', 'InitFcn', 'error(''non'')');
vu109 = '';
try
    sim('err109');
catch err
    vu109 = err;
end
assert(strcmp(vu109.identifier, 'Simulink:Engine:CallbackEvalErr') && ...
       ~isempty(strfind(vu109.message, 'InitFcn')) && ~isempty(strfind(vu109.message, ...
           'err109/c')), ...
       'un rappel en erreur se nomme, avec son bloc');
assert(isempty(gcb()), 'apres l''erreur, aucun bloc ne reste courant');
evalin('base', 'journal109 = {};');
set_param('err109/c', 'InitFcn', '', 'StopFcn', note109('''arret'''));
add_block('built-in/Assertion', 'err109/a');
add_line('err109', 'c/1', 'a/1');
set_param('err109/c', 'Value', '0');
try
    sim('err109');
catch
end
assert(isequal(evalin('base', 'journal109'), {'arret'}), ...
    'StopFcn s''execute quand la simulation echoue');
vu109 = '';
try
    add_block('built-in/Gain', 'err109/g', 'CopyFcn', 'error(''x'')');
    add_block('err109/g', 'err109/g2');
catch err
    vu109 = err.identifier;
end
assert(strcmp(vu109, 'Simulink:Engine:CallbackEvalErr'), 'un CopyFcn en erreur se nomme');
bdclose('all');
evalin('base', 'clear journal109');

% Batterie : chaque rappel de la simulation sur chaque genre de bloc —
% source, calcul, sortie, sous-système et l'intérieur de celui-ci —, pour
% trois solveurs : chacun s'exécute une fois, à son tour, son bloc courant.
genres109 = {'built-in/Constant', 'built-in/Gain', 'built-in/Outport', ...
             'simulink/Ports & Subsystems/Subsystem'};
nCas109 = 0;
for solveur109 = {'ode4', 'ode45', 'FixedStepDiscrete'}
    for kG = 1:numel(genres109)
        for rappel109 = {'InitFcn', 'StartFcn', 'StopFcn'}
            evalin('base', 'journal109 = {};');
            new_system('bat109');
            add_block('built-in/Constant', 'bat109/u', 'Value', '2');
            add_block(genres109{kG}, 'bat109/b', rappel109{1}, note109('gcb'));
            if kG ~= 1
                add_line('bat109', 'u/1', 'b/1');
            end
            if kG ~= 3
                add_block('built-in/Outport', 'bat109/y');
                add_line('bat109', 'b/1', 'y/1');
            end
            if kG == 4
                set_param('bat109/b/In1', rappel109{1}, note109('gcs'));
            end
            set_param('bat109', 'Solver', solveur109{1}, 'FixedStep', '0.5', 'StopTime', '1');
            sim('bat109');
            attendu109 = {'bat109/b'};
            if kG == 4
                attendu109{2} = 'bat109/b';
            end
            assert(isequal(evalin('base', 'journal109'), attendu109), ...
                   sprintf('%s, %s, %s : le rappel une fois, son bloc courant', solveur109{1}, ...
                           genres109{kG}, rappel109{1}));
            bdclose('bat109');
            nCas109 = nCas109 + 1;
        end
    end
end
evalin('base', 'clear journal109');
fprintf('rappels des blocs : %d cas croises\n', nCas109);

% --- la fiche du modèle -----------------------------------------------------------
% Created, Creator, LastModifiedDate, LastModifiedBy, ModelVersion,
% FileName, Dirty... : la fiche d'un modèle se lit et se règle, avance à
% chaque enregistrement, et voyage dans les .slx et les .m.
bdclose('all');
new_system('fiche110');
cree110 = get_param('fiche110', 'Created');
assert(numel(regexp(cree110, '^[A-Z][a-z]{2} [A-Z][a-z]{2} \d\d \d\d:\d\d:\d\d \d{4}$')) == 1 && ...
       strcmp(get_param('fiche110', 'ModelVersion'), '1.0') && ...
       strcmp(get_param('fiche110', 'SavedSinceLoaded'), 'off') && ...
       isempty(get_param('fiche110', 'LastModifiedDate')) && ...
       isempty(get_param('fiche110', 'FileName')) && strcmp(get_param('fiche110', 'Dirty'), ...
           'off'), ...
       'NEW_SYSTEM : la fiche neuve, un modele qui n''a pas change');
add_block('built-in/Gain', 'fiche110/g');
assert(strcmp(get_param('fiche110', 'Dirty'), 'on'), 'un bloc pose, le modele a change');
dossier110 = tempname();
mkdir(dossier110);
fichier110 = fullfile(dossier110, 'fiche110.slx');
save_system('fiche110', fichier110);
assert(strcmp(get_param('fiche110', 'Dirty'), 'off') && ...
       strcmp(get_param('fiche110', 'ModelVersion'), '1.1') && ...
       strcmp(get_param('fiche110', 'FileName'), fichier110) && ...
       strcmp(get_param('fiche110', 'ModelVersionFormat'), '%<AutoIncrement:1.1>'), ...
       'SAVE_SYSTEM : la version avance, le fichier est celui du modele');
assert(strcmp(get_param('fiche110', 'SavedSinceLoaded'), 'on') && ...
       isequal(numel(get_param('fiche110', 'LastModifiedDate')), 24), 'et la date se pose');
set_param('fiche110/g', 'Gain', '3');
set_param('fiche110', 'Creator', 'Ada');
save_system('fiche110');
assert(strcmp(get_param('fiche110', 'ModelVersion'), '1.2'), ...
       'SAVE_SYSTEM(NOM) ecrit dans le fichier du modele');
bdclose('fiche110');
relu110 = load_system(fichier110);
assert(strcmp(get_param('fiche110', 'ModelVersion'), '1.2') && ...
       strcmp(get_param('fiche110', 'Creator'), 'Ada') && strcmp(get_param('fiche110', ...
           'Created'), cree110) && ...
       strcmp(get_param('fiche110', 'Dirty'), 'off') && strcmp(get_param('fiche110', ...
           'FileName'), fichier110) && ...
       strcmp(get_param(relu110, 'ModelVersion'), '1.2'), ...
       'la fiche se relit du .slx ; FileName est le fichier lu');
set_param('fiche110', 'Dirty', 'on');
assert(strcmp(get_param('fiche110', 'Dirty'), 'on'), 'Dirty se pose a on');
set_param('fiche110', 'Dirty', 'off');
assert(strcmp(get_param('fiche110', 'Dirty'), 'off'), 'et a off');
programme110 = fullfile(dossier110, 'fiche110prog.m');
save_system('fiche110', programme110);
bdclose('fiche110');
relu110 = load_system(programme110);
assert(strcmp(get_param(relu110, 'ModelVersion'), '1.3') && ...
       strcmp(get_param(relu110, 'Creator'), 'Ada') && ...
       strcmp(get_param('fiche110', 'FileName'), programme110), 'la fiche se relit du .m');
bdclose('all');
rmdir(dossier110, 's');

% Les refus.
new_system('refus110');
refus110 = {
    @() set_param('refus110', 'FileName', 'x.slx'), 'Simulink:Commands:SetParamReadOnly'
    @() set_param('refus110', 'Dirty', 'parfois'), 'Simulink:Data:InvalidValue'
    @() set_param('refus110', 'ModelVersion', 3), 'Simulink:Commands:SetParamInvalidArgumentType'
    @() set_param('refus110', 'Created'), 'Simulink:Commands:SetParamArguments'
    @() set_param('refus110', 'SavedSinceLoaded', 'on'), 'Simulink:Commands:SetParamReadOnly'
    };
for k = 1:size(refus110, 1)
    vu110 = '';
    try
        refus110{k, 1}();
    catch err
        vu110 = err.identifier;
    end
    assert(strcmp(vu110, refus110{k, 2}), sprintf('refus %d : %s attendu, %s rendu', k, ...
                                                  refus110{k, 2}, vu110));
end
bdclose('all');

% Batterie : chaque réglage de la fiche qui se règle, posé, écrit dans un
% .slx et dans un .m, puis relu ; et dix enregistrements de suite, la
% version avançant d'un cran à chacun.
reglables110 = matlibre_sl_fiche('noms');
dossier110 = tempname();
mkdir(dossier110);
nCas110 = 0;
for k = 1:numel(reglables110)
    for extension110 = {'.slx', '.m'}
        new_system('bat110');
        valeur110 = sprintf('valeur %d de %s', k, reglables110{k});
        set_param('bat110', reglables110{k}, valeur110);
        fichier110 = fullfile(dossier110, ['bat110' extension110{1}]);
        save_system('bat110', fichier110);
        bdclose('bat110');
        relu110 = load_system(fichier110);
        lu110 = get_param(relu110, reglables110{k});
        if any(strcmp(reglables110{k}, {'ModelVersion', 'ModelVersionFormat'}))
            attendu110 = lu110;   % l'enregistrement l'avance : voir plus bas
        elseif any(strcmp(reglables110{k}, {'LastModifiedDate', 'LastModifiedBy'}))
            attendu110 = lu110;   % l'enregistrement les pose, l'auteur s'il le connaît
            assert(~strcmp(lu110, valeur110) || strcmp(reglables110{k}, 'LastModifiedBy'));
        else
            attendu110 = valeur110;
        end
        assert(strcmp(lu110, attendu110), sprintf('%s, %s : relu', reglables110{k}, ...
            extension110{1}));
        bdclose('all');
        nCas110 = nCas110 + 1;
    end
end
new_system('suite110');
fichier110 = fullfile(dossier110, 'suite110.slx');
for k = 1:10
    set_param('suite110', 'Description', sprintf('tour %d', k));
    assert(strcmp(get_param('suite110', 'Dirty'), 'on'), 'le modele a change');
    save_system('suite110', fichier110);
    assert(strcmp(get_param('suite110', 'ModelVersion'), sprintf('1.%d', k)) && ...
           strcmp(get_param('suite110', 'Dirty'), 'off'), sprintf('enregistrement %d', k));
end
% La version se règle, et son format ; sans étiquette, elle ne bouge plus.
versions110 = {'ModelVersion', '3.7', '3.8'; 'ModelVersionFormat', '1.%<AutoIncrement:5>', ...
    '1.6'; ...
               'ModelVersionFormat', '%<AutoIncrement:2.9>', '2.10'; ...
               'ModelVersionFormat', 'figee', 'figee'; 'ModelVersion', 'rc', 'rc'};
for k = 1:size(versions110, 1)
    set_param('suite110', versions110{k, 1}, versions110{k, 2});
    save_system('suite110');
    assert(strcmp(get_param('suite110', 'ModelVersion'), versions110{k, 3}), versions110{k, 2});
end
set_param('suite110', 'ModifiedByFormat', 'equipe', 'ModifiedDateFormat', 'le %<Auto>');
% Pendant les rappels de l'enregistrement, FileName est le nouveau fichier,
% PreviousFileName l'ancien ; un modèle enregistré ailleurs y retourne.
set_param('suite110', 'PostSaveFcn', ['vu110 = {get_param(gcs, ''PreviousFileName''), ' ...
                                      'get_param(gcs, ''FileName'')};']);
autre110 = fullfile(dossier110, 'suite110b.slx');
save_system('suite110', autre110);
assert(isequal(evalin('base', 'vu110'), {fichier110, autre110}) && ...
       isempty(get_param('suite110b', 'PreviousFileName')) && ...
       strncmp(get_param('suite110b', 'LastModifiedDate'), 'le ', 3), 'PreviousFileName');
set_param('suite110b', 'ModelVersion', '5.1');
vu110 = '';
try
    save_system('suite110b', fullfile(dossier110, 'absent', 'suite110b.m'));
catch err
    vu110 = err.identifier;
end
assert(~isempty(vu110) && strcmp(get_param('suite110b', 'ModelVersion'), '5.1') && ...
       strcmp(get_param('suite110b', 'FileName'), autre110) && ...
       strcmp(get_param('suite110b', 'Dirty'), 'on'), 'une ecriture qui echoue ne change rien');
bdclose('all');
evalin('base', 'clear vu110');
rmdir(dossier110, 's');
fprintf('fiche du modele : %d reglages relus, 10 enregistrements de suite\n', nCas110);

%% ---------------------------------------- Le journal des mémoires partagées
% Un Data Store Memory dont DataLogging est à 'on' journalise ses écritures
% dans dsmout (DSMLogging, DSMLoggingName) : un Dataset de
% Simulink.SimulationData.DataStoreMemory — nom, chemin, portée, écrivains,
% et chaque écriture avec son instant, sa valeur et son écrivain.
bdclose('all');
m105 = new_system('dsm105');
m105 = add_block(m105, 'datastorememory', 'mem', 'DataStoreName', 'A', 'DataLogging', 'on');
m105 = add_block(m105, 'clock', 't');
m105 = add_block(m105, 'gain', 'g', 'Gain', 10);
m105 = add_block(m105, 'constant', 'deux', 'Value', 20);
m105 = add_block(m105, 'datastorewrite', 'w1', 'DataStoreName', 'A', 'SampleTime', [1 0]);
m105 = add_block(m105, 'datastorewrite', 'w2', 'DataStoreName', 'A', 'SampleTime', [1 0.5]);
m105 = add_block(m105, 'datastoreread', 'r', 'DataStoreName', 'A');
m105 = add_block(m105, 'outport', 'y');
m105 = add_line(m105, 't', 'g');
m105 = add_line(m105, 'g', 'w1');
m105 = add_line(m105, 'deux', 'w2');
m105 = add_line(m105, 'r', 'y');
m105 = set_param(m105, 'Solver', 'ode4', 'FixedStep', '0.25', 'StopTime', '2');
out105 = sim(m105);
ds105 = out105.dsmout;
assert(isa(ds105, 'Simulink.SimulationData.Dataset') && strcmp(ds105.Name, 'dsmout') && ...
       ds105.numElements == 1, 'DSMOUT : un Dataset, un element par memoire journalisee');
e105 = ds105{1};
assert(isa(e105, 'Simulink.SimulationData.DataStoreMemory') && strcmp(e105.Name, 'A') && ...
       strcmp(e105.BlockPath, 'dsm105/mem') && strcmp(e105.Scope, 'local'), ...
       'l''element : le nom de la memoire, le chemin de son bloc, sa portee');
assert(isequal(e105.DSMWriterBlockPaths, {'dsm105/w1', 'dsm105/w2'}), ...
       'DSMWRITERBLOCKPATHS : les ecrivains, dans l''ordre du modele');
assert(max(abs(e105.Values.Time(:).' - (0:0.5:2))) < 1e-12 && ...
       isequal(e105.Values.Data(:).', [0 20 10 20 20]), ...
       'VALUES : chaque ecriture, son instant et sa valeur');
assert(isa(e105.DSMWriters, 'uint32') && isequal(e105.DSMWriters(:).', [1 2 1 2 1]), ...
       'DSMWRITERS : le rang de l''ecrivain de chaque ecriture');
assert(strcmp(e105.Values.Name, 'A'), 'la timeseries porte le nom de la memoire');
texte105 = evalc('disp(ds105)');
assert(~isempty(strfind(texte105, '[1x1 DataStoreMemory]')) && ~isempty(strfind(texte105, 'A')), ...
       'le Dataset s''affiche avec la classe de ses elements');

% Nom personnalisé, décimation, limite, nom du journal, extinction.
m105 = set_param(m105, 'DSMLoggingName', 'ecrits');
s105 = sim(m105);
assert(isfield(s105, 'ecrits') && ~isfield(s105, 'dsmout'), ...
    'DSMLOGGINGNAME : le champ du resultat');
m105 = set_param(m105, 'DSMLoggingName', 'dsmout', 'DSMLogging', 'off');
s105 = sim(m105);
assert(~isfield(s105, 'dsmout'), 'DSMLOGGING a off : pas de journal des memoires');
m105 = set_param(m105, 'DSMLogging', 'on');
m105 = set_param(m105, 'dsm105/mem', 'DataLoggingNameMode', 'Custom', 'DataLoggingName', 'reserve');
s105 = sim(m105);
assert(strcmp(s105.dsmout{1}.Name, 'reserve') && strcmp(s105.dsmout{1}.Values.Name, 'A'), ...
       'DATALOGGINGNAMEMODE Custom : l''element prend DataLoggingName');
m105 = set_param(m105, 'dsm105/mem', 'DataLoggingDecimateData', 'on', 'DataLoggingDecimation', 2);
s105 = sim(m105);
assert(isequal(s105.dsmout{1}.Values.Data(:).', [0 10 20]) && ...
       isequal(s105.dsmout{1}.DSMWriters(:).', [1 1 1]), ...
       'DATALOGGINGDECIMATION : une ecriture sur deux');
m105 = set_param(m105, 'dsm105/mem', 'DataLoggingDecimateData', 'off', ...
                 'DataLoggingLimitDataPoints', 'on', 'DataLoggingMaxPoints', 2);
s105 = sim(m105);
assert(isequal(s105.dsmout{1}.Values.Data(:).', [20 20]) && ...
       max(abs(s105.dsmout{1}.Values.Time(:).' - [1.5 2])) < 1e-12, ...
       'DATALOGGINGMAXPOINTS : les dernieres ecritures');
m105 = set_param(m105, 'dsm105/mem', 'DataLogging', 'off');
s105 = sim(m105);
assert(~isfield(s105, 'dsmout'), 'sans memoire journalisee, pas de dsmout');

% Sans sortie et ReturnWorkspaceOutputs à 'off', dsmout va dans l'espace
% de travail de base.
m105 = set_param(m105, 'dsm105/mem', 'DataLogging', 'on', 'DataLoggingLimitDataPoints', 'off', ...
                 'DataLoggingNameMode', 'SignalName');
m105 = set_param(m105, 'ReturnWorkspaceOutputs', 'off');
evalin('base', 'clear dsmout');
sim(m105);
assert(evalin('base', 'exist(''dsmout'', ''var'')') == 1 && ...
       isequal(evalin('base', 'dsmout{1}.Values.Data(:).'''), [0 20 10 20 20]), ...
       'sans sortie, dsmout va dans l''espace de travail');
evalin('base', 'clear dsmout');

% Une mémoire dans un sous-système, écrite de l'intérieur : son chemin.
m105 = new_system('dsmsous105');
m105 = add_block(m105, 'clock', 't');
m105 = add_block(m105, 'subsystem', 'sous');
interieur105 = new_system('i');
interieur105 = add_block(interieur105, 'inport', 'u');
interieur105 = add_block(interieur105, 'datastorememory', 'mem', 'DataStoreName', 'B', ...
                         'DataLogging', 'on', 'InitialValue', 0);
interieur105 = add_block(interieur105, 'datastorewrite', 'w', 'DataStoreName', 'B', ...
                         'SampleTime', 0.5);
interieur105 = add_line(interieur105, 'u', 'w');
m105 = set_param(m105, 'sous', 'Model', interieur105);
m105 = add_line(m105, 't', 'sous');
m105 = set_param(m105, 'Solver', 'ode4', 'FixedStep', '0.5', 'StopTime', '1');
lastwarn('');
s105 = sim(m105);
assert(isempty(lastwarn()), 'un sous-systeme sans sortie n''a pas d''entree non reliee');
assert(strcmp(s105.dsmout{1}.BlockPath, 'dsmsous105/sous/mem') && ...
       isequal(s105.dsmout{1}.DSMWriterBlockPaths, {'dsmsous105/sous/w'}) && ...
       isequal(s105.dsmout{1}.Values.Data(:).', [0 0.5 1]), ...
       'une memoire d''un sous-systeme : son chemin complet');

% Une mémoire globale : le LoggingInfo de son Simulink.Signal.
A105 = Simulink.Signal;
A105.DataType = 'boolean';
A105.InitialValue = '0';
A105.LoggingInfo.DataLogging = true;
A105.LoggingInfo.NameMode = true;
A105.LoggingInfo.LoggingName = 'drapeau';
assignin('base', 'G105', A105);
m105 = new_system('dsmglob105');
m105 = add_block(m105, 'clock', 't');
m105 = add_block(m105, 'comparetoconstant', 'c', 'relop', '>=', 'const', 1);
m105 = add_block(m105, 'datastorewrite', 'w', 'DataStoreName', 'G105', 'SampleTime', 0.5);
m105 = add_line(m105, 't', 'c');
m105 = add_line(m105, 'c', 'w');
m105 = set_param(m105, 'Solver', 'ode4', 'FixedStep', '0.5', 'StopTime', '2');
s105 = sim(m105);
g105 = s105.dsmout{1};
assert(strcmp(g105.Scope, 'global') && isempty(g105.BlockPath) && ...
       strcmp(g105.Name, 'drapeau') && ...
       isequal(g105.DSMWriterBlockPaths, {'dsmglob105/w'}), ...
       'une memoire globale : portee globale, sans bloc, sous LoggingName');
assert(islogical(g105.Values.Data) && isequal(g105.Values.Data(:).', ...
    [false false true true true]), ...
       'ses valeurs dans son type, booleen');
A105.LoggingInfo.DataLogging = false;
s105 = sim(m105);
assert(~isfield(s105, 'dsmout'), 'LoggingInfo.DataLogging a false : rien');
evalin('base', 'clear G105');

% Les refus.
info105 = Simulink.SimulationData.LoggingInfo;
refus105 = {
    @() setfield(info105, 'Decimation', 0), 'Simulink:Logging:InvalidLoggingInfo'
    @() setfield(info105, 'MaxPoints', 2.5), 'Simulink:Logging:InvalidLoggingInfo'
    @() setfield(info105, 'DataLogging', 'oui'), 'Simulink:Logging:InvalidLoggingInfo'
    @() setfield(info105, 'LoggingName', 3), 'Simulink:Logging:InvalidLoggingInfo'
    @() set_param(new_system('r105'), 'DSMLoggingName', '1abc'), 'Simulink:Config:InvalidValue'
    @() sim(set_param(add_block(new_system('r105'), 'datastorememory', 'mem', ...
                                'DataLogging', 'on', 'DataLoggingDecimation', 0), ...
                      'StopTime', '1')), 'Simulink:Parameters:InvalidValue'
    };
for k = 1:size(refus105, 1)
    vu105 = '';
    try
        refus105{k, 1}();
    catch err
        vu105 = err.identifier;
    end
    assert(strcmp(vu105, refus105{k, 2}), sprintf('refus %d : %s attendu, %s rendu', k, ...
                                                  refus105{k, 2}, vu105));
end
signal105 = Simulink.Signal;
vu105 = '';
try
    signal105.LoggingInfo = 3;
catch err
    vu105 = err.identifier;
end
assert(strcmp(vu105, 'Simulink:Data:InvalidLoggingInfo'), ...
    'le LoggingInfo d''un signal est un LoggingInfo');
copie105 = copy(A105);
assert(copie105.LoggingInfo.NameMode && strcmp(copie105.LoggingInfo.LoggingName, 'drapeau'), ...
       'COPY garde le LoggingInfo');

% Batterie croisée : solveur (pas fixe, pas variable, discret) x portée
% (locale, globale) x type (double, booléen, int8) x origine du type (la
% valeur initiale, l'écrivain) — chaque fois les instants d'écriture, les
% valeurs dans leur type, l'écrivain.
solveurs105 = {'ode4', 'ode45', 'FixedStepDiscrete'};
types105 = {'double', 'boolean', 'int8'};
attendus105 = {[0 1 2 3 4], [false true true true true], int8([0 1 2 3 4])};
nCas105 = 0;
for kS = 1:numel(solveurs105)
    for portee = {'locale', 'globale'}
        for kT = 1:numel(types105)
            for origine = {'initiale', 'ecrivain'}
                if strcmp(portee{1}, 'globale') && strcmp(origine{1}, 'ecrivain')
                    continue   % une mémoire globale dit son type
                end
                contexte105 = sprintf('%s, %s, %s, %s', solveurs105{kS}, portee{1}, ...
                                      types105{kT}, origine{1});
                b105 = new_system('bat105');
                if strcmp(solveurs105{kS}, 'FixedStepDiscrete')
                    b105 = add_block(b105, 'counterfreerunning', 't', 'SampleTime', 0.5);
                    b105 = add_block(b105, 'gain', 'g', 'Gain', 1);
                else
                    b105 = add_block(b105, 'clock', 't');
                    b105 = add_block(b105, 'gain', 'g', 'Gain', 2);
                end
                b105 = add_block(b105, 'datatypeconversion', 'conv', 'OutDataTypeStr', ...
                    types105{kT});
                b105 = add_block(b105, 'datastorewrite', 'w', 'DataStoreName', 'M105', ...
                                 'SampleTime', 0.5);
                b105 = add_line(b105, 't', 'g');
                b105 = add_line(b105, 'g', 'conv');
                b105 = add_line(b105, 'conv', 'w');
                if strcmp(portee{1}, 'locale')
                    initiale = 0;
                    if strcmp(origine{1}, 'initiale')
                        initiale = cast(0, strrep(types105{kT}, 'boolean', 'logical'));
                    end
                    b105 = add_block(b105, 'datastorememory', 'mem', 'DataStoreName', 'M105', ...
                                     'InitialValue', initiale, 'DataLogging', 'on');
                else
                    sig105 = Simulink.Signal;
                    sig105.DataType = types105{kT};
                    sig105.LoggingInfo.DataLogging = true;
                    assignin('base', 'M105', sig105);
                end
                if strcmp(solveurs105{kS}, 'ode45')
                    b105 = add_block(b105, 'integrator', 'x');
                    b105 = add_block(b105, 'outport', 'y');
                    b105 = add_line(b105, 't', 'x');
                    b105 = add_line(b105, 'x', 'y');
                    b105 = set_param(b105, 'Solver', 'ode45', 'StopTime', '2');
                else
                    b105 = set_param(b105, 'Solver', solveurs105{kS}, 'FixedStep', '0.25', ...
                                     'StopTime', '2');
                end
                r105 = sim(b105);
                d105 = r105.dsmout{1};
                assert(max(abs(d105.Values.Time(:).' - (0:0.5:2))) < 1e-9, ...
                       [contexte105 ' : les instants d''ecriture']);
                assert(isequal(class(d105.Values.Data), class(attendus105{kT})) && ...
                       isequal(d105.Values.Data(:).', attendus105{kT}), ...
                       [contexte105 ' : les valeurs dans leur type']);
                assert(isequal(d105.DSMWriters(:).', uint32([1 1 1 1 1])), ...
                       [contexte105 ' : l''ecrivain']);
                assert(strcmp(d105.Scope, strrep(strrep(portee{1}, 'locale', 'local'), ...
                                                 'globale', 'global')), ...
                                                     [contexte105 ' : la portee']);
                evalin('base', 'clear M105');
                nCas105 = nCas105 + 1;
            end
        end
    end
end
fprintf('journal des memoires partagees : %d cas croises\n', nCas105);

% Les chemins du moteur donnent le même journal : la boucle en C++
% coupée ou non, et la simulation suspendue de l'éditeur, qui recolle ses
% tranches.
avant105 = getenv('MATLIBRE_SL_BOUCLE');
for solveur = {'ode4', 'ode45'}
    p105 = new_system('chemins105');
    p105 = add_block(p105, 'clock', 't');
    p105 = add_block(p105, 'integrator', 'x');
    p105 = add_block(p105, 'outport', 'y');
    p105 = add_block(p105, 'datastorememory', 'mem', 'DataStoreName', 'A', 'DataLogging', 'on', ...
                     'InitialValue', [0 0]);
    p105 = add_block(p105, 'gain', 'g', 'Gain', [1 2]);
    p105 = add_block(p105, 'datastorewrite', 'w', 'DataStoreName', 'A', 'SampleTime', 0.5);
    p105 = add_line(p105, 't', 'x');
    p105 = add_line(p105, 'x', 'y');
    p105 = add_line(p105, 't', 'g');
    p105 = add_line(p105, 'g', 'w');
    p105 = set_param(p105, 'Solver', solveur{1}, 'StopTime', '3', 'SaveFormat', 'Array');
    if strcmp(solveur{1}, 'ode4')
        p105 = set_param(p105, 'FixedStep', '0.1');
    end
    journaux105 = cell(1, 3);
    reglages105 = {'', '0'};
    for k = 1:2
        setenv('MATLIBRE_SL_BOUCLE', reglages105{k});
        s105 = sim(p105);
        journaux105{k} = s105.dsmout{1};
    end
    setenv('MATLIBRE_SL_BOUCLE', avant105);
    suspendue105 = sim(struct('suspendue', []), 'ouvrir', p105, {});
    while ~suspendue105.finie
        suspendue105 = sim(suspendue105, 'avancer', Inf, 4);
    end
    s105 = sim(suspendue105, 'achever');
    journaux105{3} = s105.dsmout{1};
    temps105 = 0:0.5:3;
    for k = 1:3
        j105 = journaux105{k};
        assert(max(abs(j105.Values.Time(:).' - temps105)) < 1e-9 && ...
               max(max(abs(j105.Values.Data - [temps105; 2 * temps105].'))) < 1e-9 && ...
               isequal(j105.DSMWriters(:).', ones(1, 7, 'uint32')), ...
               sprintf('%s, chemin %d : le meme journal', solveur{1}, k));
        assert(isequal(j105.Values.Data, journaux105{1}.Values.Data), ...
               sprintf('%s, chemin %d : au bit pres', solveur{1}, k));
    end
end

%% ------------------------------------------------ Les fonctions d'événement
% Une Initialize Function calcule une fois avant le premier pas, une
% Terminate Function une fois après le dernier : un Event Listener le dit.
% State Writer y écrit l'état d'un bloc, State Reader le lit — partout.
bdclose('all');
new_system('ev107');
add_block('built-in/Constant', 'ev107/un', 'Value', '1');
add_block('built-in/UnitDelay', 'ev107/d', 'SampleTime', '0.5');
add_block('built-in/Outport', 'ev107/y');
add_line('ev107', 'un/1', 'd/1');
add_line('ev107', 'd/1', 'y/1');
add_block('simulink/User-Defined Functions/Initialize Function', 'ev107/init');
add_block('built-in/Constant', 'ev107/init/cinq', 'Value', '5');
add_block('built-in/StateWriter', 'ev107/init/w', 'StateOwnerBlock', 'ev107/d');
add_line('ev107/init', 'cinq/1', 'w/1');
add_block('simulink/User-Defined Functions/Terminate Function', 'ev107/fin');
add_block('built-in/StateReader', 'ev107/fin/r', 'StateOwnerBlock', 'ev107/d');
add_block('built-in/ToWorkspace', 'ev107/fin/tw', 'VariableName', 'etat107', ...
          'SaveFormat', 'Timeseries');
add_line('ev107/fin', 'r/1', 'tw/1');
assert(strcmp(get_param('ev107/init/Event Listener', 'EventType'), 'Initialize') && ...
       strcmp(get_param('ev107/fin/Event Listener', 'EventType'), 'Terminate'), ...
       'les fonctions de la bibliotheque portent leur Event Listener');
for solveur107 = {'FixedStepDiscrete', 'ode4', 'ode45'}
    set_param('ev107', 'Solver', solveur107{1}, 'FixedStep', '0.5', 'StopTime', '2');
    r107 = sim('ev107', 'SaveFormat', 'Array');
    y107 = r107.yout;
    assert(y107(1) == 5 && all(y107(r107.tout >= 0.5) == 1), ...
           [solveur107{1} ' : la fonction Initialize ecrit l''etat avant le premier pas']);
    e107 = r107.etat107;
    assert(isa(e107, 'timeseries') && e107.Length == 1 && e107.Time == 2 && e107.Data == 1, ...
           [solveur107{1} ' : la fonction Terminate lit l''etat au dernier instant']);
end

% Les mêmes nombres avec la boucle du solveur en C++ coupée, et par la
% simulation suspendue de l'éditeur : Initialize à l'ouverture, Terminate
% à la fin seulement.
avant107 = getenv('MATLIBRE_SL_BOUCLE');
modele107 = matlibre_sl_nomme('modele', 'ev107');
for solveur107 = {'FixedStepDiscrete', 'ode4', 'ode45'}
    reglages107 = {'Solver', solveur107{1}, 'SaveFormat', 'Array'};
    setenv('MATLIBRE_SL_BOUCLE', '');
    r107 = sim('ev107', reglages107{:});
    setenv('MATLIBRE_SL_BOUCLE', '0');
    sans107 = sim('ev107', reglages107{:});
    setenv('MATLIBRE_SL_BOUCLE', avant107);
    assert(isequal(r107.yout, sans107.yout) && isequal(r107.etat107.Data, sans107.etat107.Data), ...
           [solveur107{1} ' : sans la boucle en C++, les memes nombres']);
    suspendue107 = sim(struct('suspendue', []), 'ouvrir', modele107, reglages107);
    suspendue107 = sim(suspendue107, 'avancer', Inf, 2);
    pause107 = sim(suspendue107, 'relever');
    assert(isempty(pause107.etat107.Data), 'a une pause, la fonction Terminate n''a pas calcule');
    while ~suspendue107.finie
        suspendue107 = sim(suspendue107, 'avancer', Inf, 2);
    end
    s107 = sim(suspendue107, 'achever');
    assert(isequal(r107.yout, s107.yout) && isequal(r107.etat107.Data, s107.etat107.Data) && ...
           isequal(r107.etat107.Time, s107.etat107.Time), ...
           [solveur107{1} ' : la simulation suspendue donne les memes nombres']);
end

% Un intégrateur, un retard de trois pas : l'état continu, le tampon dans
% l'ordre où il sortira, et State Reader hors de toute fonction.
new_system('etats107');
add_block('built-in/Constant', 'etats107/un', 'Value', '1');
add_block('built-in/Integrator', 'etats107/x');
add_block('built-in/Outport', 'etats107/yx');
add_line('etats107', 'un/1', 'x/1');
add_line('etats107', 'x/1', 'yx/1');
add_block('built-in/Delay', 'etats107/d', 'DelayLength', '3', 'SampleTime', '0.5');
add_block('built-in/Outport', 'etats107/yd');
add_line('etats107', 'un/1', 'd/1');
add_line('etats107', 'd/1', 'yd/1');
add_block('built-in/Subsystem', 'etats107/vue');
add_block('built-in/StateReader', 'etats107/vue/lit', 'StateOwnerBlock', 'etats107/d');
add_block('built-in/Outport', 'etats107/vue/s');
add_line('etats107/vue', 'lit/1', 's/1');
add_block('built-in/Outport', 'etats107/tampon');
add_line('etats107', 'vue/1', 'tampon/1');
add_block('simulink/User-Defined Functions/Initialize Function', 'etats107/init');
add_block('built-in/Constant', 'etats107/init/c', 'Value', '7');
add_block('built-in/StateWriter', 'etats107/init/wx', 'StateOwnerBlock', 'etats107/x');
add_line('etats107/init', 'c/1', 'wx/1');
add_block('built-in/Constant', 'etats107/init/cd', 'Value', '[10 20 30]');
add_block('built-in/StateWriter', 'etats107/init/wd', 'StateOwnerBlock', 'etats107/d');
add_line('etats107/init', 'cd/1', 'wd/1');
set_param('etats107', 'Solver', 'ode4', 'FixedStep', '0.5', 'StopTime', '2');
r107 = sim('etats107', 'SaveFormat', 'Array');
y107 = r107.yout;
assert(max(abs(y107(:, 1) - (7 + r107.tout))) < 1e-12, 'l''integrateur part de l''etat ecrit');
assert(isequal(y107(:, 2).', [10 20 30 1 1]), 'le retard sort son tampon ecrit, dans l''ordre');
assert(isequal(y107(1, 3:5), [10 20 30]) && isequal(y107(2, 3:5), [20 30 1]), ...
       'STATE READER lit le tampon, depuis la prochaine sortie');

% Une mémoire partagée écrite au début et à la fin, et journalisée.
new_system('mem107');
add_block('built-in/DataStoreMemory', 'mem107/m', 'DataStoreName', 'A', 'DataLogging', 'on');
add_block('built-in/DataStoreRead', 'mem107/lu', 'DataStoreName', 'A');
add_block('built-in/Outport', 'mem107/y');
add_line('mem107', 'lu/1', 'y/1');
add_block('simulink/User-Defined Functions/Initialize Function', 'mem107/init');
add_block('built-in/Constant', 'mem107/init/c', 'Value', '4');
add_block('built-in/DataStoreWrite', 'mem107/init/w', 'DataStoreName', 'A');
add_line('mem107/init', 'c/1', 'w/1');
add_block('simulink/User-Defined Functions/Terminate Function', 'mem107/fin');
add_block('built-in/Constant', 'mem107/fin/c', 'Value', '9');
add_block('built-in/DataStoreWrite', 'mem107/fin/w', 'DataStoreName', 'A');
add_line('mem107/fin', 'c/1', 'w/1');
add_block('simulink/User-Defined Functions/Reset Function', 'mem107/remise');
add_block('built-in/Constant', 'mem107/remise/c', 'Value', '-1');
add_block('built-in/DataStoreWrite', 'mem107/remise/w', 'DataStoreName', 'A');
add_line('mem107/remise', 'c/1', 'w/1');
set_param('mem107', 'Solver', 'FixedStepDiscrete', 'FixedStep', '1', 'StopTime', '2');
r107 = sim('mem107', 'SaveFormat', 'Array');
assert(isequal(r107.yout.', [4 4 4]), 'la memoire ecrite au debut se lit des le premier pas');
journal107 = r107.dsmout;
d107 = journal107{1};
assert(isequal(d107.Values.Data(:).', [4 9]) && isequal(d107.Values.Time(:).', [0 2]) && ...
       isequal(d107.DSMWriterBlockPaths(d107.DSMWriters), {'mem107/init/w', 'mem107/fin/w'}), ...
       'ses ecritures au debut et a la fin se journalisent ; la Reset Function ne calcule pas');

% Les refus.
refus107 = {};
m = new_system('r1');
m = add_block(m, 'subsystem', 's', 'Model', add_block(add_block(new_system('i'), ...
    'eventlistener', 'e1'), 'eventlistener', 'e2'));
refus107(end + 1, :) = {m, 'Simulink:blocks:EventListenerMultiple'};
i107 = add_block(add_block(new_system('i'), 'eventlistener', 'e'), 'inport', 'u');
m = add_block(add_block(new_system('r2'), 'subsystem', 's', 'Model', i107), 'constant', 'c');
m = add_line(m, 'c', 's');
refus107(end + 1, :) = {m, 'Simulink:blocks:EventFunctionPorts'};
interieur107 = add_block(new_system('i'), 'subsystem', 'f', 'Model', ...
                         add_block(new_system('j'), 'eventlistener', 'e'));
interieur107 = add_block(interieur107, 'enableport', 'Enable');
m = add_block(add_block(new_system('r3'), 'subsystem', 's', 'Model', interieur107), ...
              'constant', 'c');
m = add_line(m, 'c', 's/Enable');
refus107(end + 1, :) = {m, 'Simulink:blocks:EventFunctionNested'};
m = add_block(add_block(add_block(new_system('r4'), 'constant', 'c'), 'unitdelay', 'd'), ...
              'statewriter', 'w', 'StateOwnerBlock', 'r4/d');
m = add_line(m, 'c', 'w');
refus107(end + 1, :) = {m, 'Simulink:blocks:StateWriterOutsideEvent'};
refus107(end + 1, :) = {add_block(new_system('r5'), 'statereader', 'r'), ...
                        'Simulink:blocks:StateAccessorOwnerUnspecified'};
refus107(end + 1, :) = {add_block(new_system('r6'), 'statereader', 'r', 'StateOwnerBlock', ...
                                  'r6/absent'), 'Simulink:blocks:StateAccessorOwnerNotFound'};
m = add_block(add_block(new_system('r7'), 'gain', 'g'), 'statereader', 'r', ...
              'StateOwnerBlock', 'r7/g');
refus107(end + 1, :) = {m, 'Simulink:blocks:StateAccessorOwnerNoState'};
fonction107 = add_block(add_block(add_block(new_system('i'), 'eventlistener', 'e'), ...
                                  'constant', 'c', 'Value', [1 2]), 'statewriter', 'w', ...
                        'StateOwnerBlock', 'r8/d');
fonction107 = add_line(fonction107, 'c', 'w');
m = add_block(add_block(new_system('r8'), 'unitdelay', 'd'), 'subsystem', 'init', ...
              'Model', fonction107);
refus107(end + 1, :) = {m, 'Simulink:blocks:StateAccessorWidthMismatch'};
fonction107 = add_block(add_block(new_system('i'), 'eventlistener', 'e'), 'integrator', 'x');
refus107(end + 1, :) = {add_block(new_system('r9'), 'subsystem', 'init', 'Model', fonction107), ...
                        'Simulink:blocks:EventFunctionContinuousStates'};
fonction107 = add_block(add_block(new_system('i'), 'eventlistener', 'e'), 'unitdelay', 'd');
m = add_block(add_block(new_system('r10'), 'subsystem', 'init', 'Model', fonction107), ...
              'statereader', 'r', 'StateOwnerBlock', 'r10/init/d');
refus107(end + 1, :) = {m, 'Simulink:blocks:StateAccessorOwnerInEvent'};
fonction107 = add_block(new_system('i'), 'eventlistener', 'e', 'EventType', 'Parfois');
refus107(end + 1, :) = {add_block(new_system('r11'), 'subsystem', 'f', 'Model', fonction107), ...
                        'Simulink:Parameters:InvalidValue'};
m = add_block(add_block(new_system('r12'), 'delay', 'd', 'DelayLength', 0), 'subsystem', 's', ...
              'Model', add_block(new_system('i'), 'statereader', 'r', 'StateOwnerBlock', 'r12/d'));
refus107(end + 1, :) = {m, 'Simulink:blocks:StateAccessorOwnerNoState'};
m = add_block(add_block(new_system('r13'), 'unitdelay', 'd'), 'statereader', 'r', ...
              'StateOwnerBlock', 'r13/d');
refus107(end + 1, :) = {m, 'Simulink:blocks:StateAccessorSameSystem'};
m = add_block(add_block(new_system('r14'), 'memory', 'd'), 'statereader', 'r', ...
              'StateOwnerBlock', 'r14/d');
refus107(end + 1, :) = {m, 'Simulink:blocks:StateAccessorOwnerNoState'};
for k = 1:size(refus107, 1)
    vu107 = '';
    try
        evalc('sim(refus107{k, 1}, ''StopTime'', ''1'');');
    catch err
        vu107 = err.identifier;
    end
    assert(strcmp(vu107, refus107{k, 2}), sprintf('refus %d : %s attendu, %s rendu', k, ...
                                                  refus107{k, 2}, vu107));
end

% Batterie : pour chaque bloc à état, chaque solveur et deux entrées,
% l'état écrit par State Writer au début donne la même simulation — et le
% même état final, relu par une Terminate Function — que la condition
% initiale posée sur le bloc.
proprietaires107 = {
    'unitdelay', {'SampleTime', 0.5}, 'InitialCondition', 3, true
    'delay', {'DelayLength', 2, 'SampleTime', 0.5}, 'InitialCondition', 3, true
    'integrator', {}, 'InitialCondition', 3, false
    };
solveurs107 = {'ode4', 'ode45', 'FixedStepDiscrete'};
nCas107 = 0;
for kP = 1:size(proprietaires107, 1)
    [type107, reglages107, nomCI107, ci107, discret107] = proprietaires107{kP, :};
    for kS = 1:numel(solveurs107)
        if ~discret107 && strcmp(solveurs107{kS}, 'FixedStepDiscrete')
            continue
        end
        for entreeRampe = [false true]
            resultats107 = cell(1, 2);
            for variante = 1:2
                b107 = new_system('bat107');
                if entreeRampe
                    b107 = add_block(b107, 'digitalclock', 'u', 'SampleTime', 0.5);
                else
                    b107 = add_block(b107, 'constant', 'u', 'Value', 1);
                end
                if variante == 1
                    b107 = add_block(b107, type107, 'p', reglages107{:}, nomCI107, ci107);
                else
                    b107 = add_block(b107, type107, 'p', reglages107{:});
                    f107 = add_block(new_system('init'), 'eventlistener', 'e');
                    f107 = add_block(f107, 'constant', 'c', 'Value', ci107(:));
                    f107 = add_block(f107, 'statewriter', 'w', 'StateOwnerBlock', 'bat107/p');
                    f107 = add_line(f107, 'c', 'w');
                    b107 = add_block(b107, 'subsystem', 'init', 'Model', f107);
                end
                t107 = add_block(new_system('fin'), 'eventlistener', 'e', 'EventType', 'Terminate');
                t107 = add_block(t107, 'statereader', 'r', 'StateOwnerBlock', 'bat107/p');
                t107 = add_block(t107, 'toworkspace', 'tw', 'VariableName', 'final107', ...
                                 'SaveFormat', 'Array');
                t107 = add_line(t107, 'r', 'tw');
                b107 = add_block(b107, 'subsystem', 'fin', 'Model', t107);
                b107 = add_block(b107, 'outport', 'y');
                b107 = add_line(b107, 'u', 'p');
                b107 = add_line(b107, 'p', 'y');
                b107 = set_param(b107, 'Solver', solveurs107{kS}, 'FixedStep', '0.5', ...
                                 'StopTime', '2');
                r107 = sim(b107);
                resultats107{variante} = {r107.yout, r107.final107};
            end
            contexte107 = sprintf('%s, %s, entree %d', type107, solveurs107{kS}, entreeRampe);
            assert(max(abs(resultats107{1}{1}(:) - resultats107{2}{1}(:))) < 1e-9, ...
                   [contexte107 ' : la meme simulation']);
            assert(max(abs(resultats107{1}{2}(:) - resultats107{2}{2}(:))) < 1e-9, ...
                   [contexte107 ' : le meme etat final']);
            nCas107 = nCas107 + 1;
        end
    end
end
fprintf('fonctions d''evenement : %d cas croises\n', nCas107);

% Les filtres discrets, sans condition initiale : l'état lu à la fin d'une
% simulation, écrit au début d'une autre, la prolonge.
filtres107 = {
    'discretetransferfcn', {'Numerator', [1 0.5], 'Denominator', [1 -0.5 0.06]}
    'discretefilter', {'Numerator', [1 0.5], 'Denominator', [1 -0.5]}
    'discretefirfilter', {'Coefficients', [1 0.5 0.25]}
    };
for kP = 1:size(filtres107, 1)
    b107 = add_block(new_system('fil107'), 'constant', 'u');
    b107 = add_block(b107, filtres107{kP, 1}, 'p', filtres107{kP, 2}{:}, 'SampleTime', 1);
    b107 = add_block(b107, 'outport', 'y');
    b107 = add_line(b107, 'u', 'p');
    b107 = add_line(b107, 'p', 'y');
    t107 = add_block(new_system('fin'), 'eventlistener', 'e', 'EventType', 'Terminate');
    t107 = add_block(t107, 'statereader', 'r', 'StateOwnerBlock', 'fil107/p');
    t107 = add_block(t107, 'toworkspace', 'tw', 'VariableName', 'final107', ...
                     'SaveFormat', 'Array');
    t107 = add_line(t107, 'r', 'tw');
    b107 = add_block(b107, 'subsystem', 'fin', 'Model', t107);
    b107 = set_param(b107, 'Solver', 'FixedStepDiscrete', 'FixedStep', '1');
    long107 = sim(b107, 'StopTime', '5', 'SaveFormat', 'Array');
    debut107 = sim(b107, 'StopTime', '2', 'SaveFormat', 'Array');
    f107 = add_block(new_system('init'), 'eventlistener', 'e');
    f107 = add_block(f107, 'constant', 'c', 'Value', debut107.final107(:));
    f107 = add_block(f107, 'statewriter', 'w', 'StateOwnerBlock', 'fil107/p');
    f107 = add_line(f107, 'c', 'w');
    b107 = add_block(b107, 'subsystem', 'init', 'Model', f107);
    suite107 = sim(b107, 'StopTime', '3', 'SaveFormat', 'Array');
    assert(any(debut107.final107(:) ~= 0) && ...
           max(abs(suite107.yout - long107.yout(3:6))) < 1e-12, ...
           [filtres107{kP, 1} ' : l''etat relu puis ecrit prolonge la simulation']);
end

disp('API de Simulink : toutes les verifications passent');

% Le bloc entre des constantes et des sorties ; OK est faux si ses ports ne se
% connaissent pas.
function [s, ok] = allerModele(type, reglage, valeur)
    s = add_block(new_system('aller94'), type, 'b1', reglage{:});
    ok = false;
    [ne, ns] = matlibre_sl_ports(s.blocs{1});
    if isnan(ne) || isnan(ns)
        return
    end
    for i = 1:ne
        source = sprintf('c%d', i);
        s = add_block(s, 'constant', source, 'Value', valeur);
        s = add_line(s, [source '/1'], sprintf('b1/%d', i));
    end
    for j = 1:ns
        puits = sprintf('o%d', j);
        s = add_block(s, 'outport', puits);
        s = add_line(s, sprintf('b1/%d', j), [puits '/1']);
    end
    ok = true;
end
