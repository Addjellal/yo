% Les objets d'un modèle — bloc, modèle, ligne, port —, la connectivité des
% ports, l'égalité des jeux de configuration, et les sous-systèmes virtuels
% que l'ordre de calcul traverse.
%
% Sources (mathworks.com, R2026b) : « Block Parameters and Properties »
% (PortConnectivity), get_param (le paramètre Object d'une annotation),
% getActiveConfigSet, « Algebraic Loop Concepts » et « Types of
% Subsystems » : un sous-système virtuel n'est qu'un regroupement graphique.

% --- PortConnectivity -----------------------------------------------------------
bdclose('all');
new_system('obj');
add_block('built-in/Constant', 'obj/c', 'Value', '2');
add_block('built-in/Gain', 'obj/g', 'Gain', '3');
add_block('built-in/Outport', 'obj/y1');
add_block('built-in/Outport', 'obj/y2');
add_block('built-in/Sum', 'obj/s', 'Inputs', '++');
add_block('built-in/Terminator', 'obj/fin');
add_line('obj', 'c/1', 'g/1');
add_line('obj', 'g/1', 'y1/1');
add_line('obj', 'g/1', 'y2/1');
add_line('obj', 'c/1', 's/1');
add_line('obj', 's/1', 'fin/1');
hc = getSimulinkBlockHandle('obj/c');
hg = getSimulinkBlockHandle('obj/g');
set_param('obj/g', 'Position', [100 20 140 60]);
pc = get_param('obj/g', 'PortConnectivity');
assert(numel(pc) == 2 && isequal(fieldnames(pc).', ...
       {'Type', 'Position', 'SrcBlock', 'SrcPort', 'DstBlock', 'DstPort'}), ...
       'PortConnectivity : une structure par port');
assert(strcmp(pc(1).Type, '1') && pc(1).SrcBlock == hc && pc(1).SrcPort == 0 && ...
       isempty(pc(1).DstBlock) && isempty(pc(1).DstPort), 'l''entree et sa source');
assert(isequal(sort(pc(2).DstBlock), sort([getSimulinkBlockHandle('obj/y1'), ...
                                           getSimulinkBlockHandle('obj/y2')])) && ...
       isequal(pc(2).DstPort, [0 0]) && isempty(pc(2).SrcBlock) && isempty(pc(2).SrcPort), ...
       'la sortie et ses deux cibles');
% la place des ports : sur le bord que dit l'orientation
places = {'right', [100 40], [140 40]; 'left', [140 40], [100 40]; ...
          'down', [120 20], [120 60]; 'up', [120 60], [120 20]};
for k = 1:size(places, 1)
    set_param('obj/g', 'Orientation', places{k, 1});
    pc = get_param('obj/g', 'PortConnectivity');
    assert(isequal(pc(1).Position, places{k, 2}) && isequal(pc(2).Position, places{k, 3}), ...
           sprintf('la place des ports d''un bloc tourne : %s', places{k, 1}));
end
set_param('obj/g', 'Orientation', 'right');
pcs = get_param('obj/s', 'PortConnectivity');
assert(numel(pcs) == 3 && pcs(1).SrcBlock == hc && pcs(2).SrcBlock == -1 && ...
       isempty(pcs(2).SrcPort) && pcs(3).DstBlock == getSimulinkBlockHandle('obj/fin') && ...
       pcs(1).Position(2) < pcs(2).Position(2), 'une entree libre : SrcBlock vaut -1');
% les ports de contrôle, dans leur ordre, et le port d'état
add_block('simulink/Ports & Subsystems/Enabled Subsystem', 'obj/e');
add_block('simulink/Ports & Subsystems/Triggered Subsystem', 'obj/t');
add_block('simulink/Ports & Subsystems/Enabled and Triggered Subsystem', 'obj/et');
add_block('simulink/Ports & Subsystems/If Action Subsystem', 'obj/si');
add_block('built-in/Integrator', 'obj/i', 'ShowStatePort', 'on');
add_line('obj', 'c/1', 'e/Enable');
types = @(nom) {get_param(['obj/' nom], 'PortConnectivity').Type};
assert(isequal(types('e'), {'1', 'enable', '1'}) && ...
       isequal(types('t'), {'1', 'trigger', '1'}) && ...
       isequal(types('et'), {'1', 'enable', 'trigger', '1'}) && ...
       isequal(types('si'), {'1', 'ifaction', '1'}) && isequal(types('i'), {'1', '1', 'state'}), ...
       'les ports de controle et le port d''etat se nomment');
pce = get_param('obj/e', 'PortConnectivity');
cadre = get_param('obj/e', 'Position');
assert(pce(2).SrcBlock == hc && pce(2).Position(2) == cadre(2) && ...
       pce(1).Position(1) == cadre(1) && pce(3).Position(1) == cadre(3), ...
       'le port Enable, en haut du sous-systeme');

% --- les objets -----------------------------------------------------------------
o = get_param('obj/g', 'Object');
assert(isa(o, 'Simulink.Block') && o == get_param(hg, 'Object') && o.Handle == hg && ...
       strcmp(o.getFullName(), 'obj/g') && strcmp(o.BlockType, 'Gain') && strcmp(o.Gain, '3'), ...
       'Simulink.Block : le meme objet, ses parametres, son chemin');
o.Gain = '4';
set(o, 'SampleTime', '0.5');
assert(strcmp(get_param('obj/g', 'Gain'), '4') && strcmp(get(o, 'SampleTime'), '0.5') && ...
       strcmp(o.get('SampleTime'), '0.5'), 'un parametre pose par l''objet');
o.set('SampleTime', '-1');
assert(strcmp(get_param('obj/g', 'SampleTime'), '-1'), 'O.set, sans sortie');
o.Name = 'gain';
assert(strcmp(o.getFullName(), 'obj/gain') && o.Handle == hg, 'l''objet suit son bloc renomme');
assert(isstruct(get(o)) && isfield(get(o), 'Gain'), 'GET sans nom : les parametres de l''objet');
m = get_param('obj', 'Object');
assert(isa(m, 'Simulink.BlockDiagram') && o.getParent() == m && isempty(m.getParent()) && ...
       m ~= o && ~(m == 3), 'getParent et l''egalite');
fils = m.getChildren();
assert(isa(fils, 'Simulink.Block') && isequal(size(fils), [11 1]) && sum(fils == o) == 1, ...
       'getChildren : les blocs du modele');
assert(isequal(fils, m.getChildren()) && ~isequal(fils(1), fils(2)), 'ISEQUAL sur des objets');
assert(numel(get_param('obj/et', 'Object').getChildren()) == 4 && isempty(o.getChildren()), ...
       'getChildren : ce que contient un sous-systeme, rien pour un gain');
fils(1).Tag = 'premier';
assert(strcmp(get_param(fils(1).Handle, 'Tag'), 'premier'), 'O(K).Param = V');
m.Solver = 'ode45';
assert(strcmp(get_param('obj', 'Solver'), 'ode45'), 'un reglage du modele pose par son objet');
port = get_param(o.PortHandles.Outport, 'Object');
assert(isa(port, 'Simulink.Port') && strcmp(port.PortType, 'outport') && port.getParent() == o, ...
       'Simulink.Port');
ligne = get_param(o.LineHandles.Inport, 'Object');
ligne.Name = 'entree';
assert(isa(ligne, 'Simulink.Line') && ligne.SrcBlockHandle == hc && ligne.getParent() == m && ...
       strcmp(get_param(o.LineHandles.Inport, 'Name'), 'entree'), 'Simulink.Line');
assert(isequal(o.PortConnectivity, get_param(hg, 'PortConnectivity')), ...
       'les parametres calcules se lisent aussi par l''objet');
tous = get_param({'obj/c'; 'obj/s'}, 'Object');
assert(iscell(tous) && tous{1}.Handle == hc, 'une cellule d''objets pour plusieurs blocs');
assert(contains(evalc('disp(m)'), 'obj') && contains(evalc('disp(fils)'), 'obj/gain'), 'DISP');
note = Simulink.Annotation('obj', 'Une note');
assert(isa(get_param(note.Handle, 'Object'), 'Simulink.Annotation'), 'celui d''une annotation');
refus = {
    @() subsasgn(o, substruct('.', 'Handle'), 3), 'Simulink:Commands:SetParamReadOnly'
    @() o.ParametreInconnu, 'Simulink:Commands:ParamUnknown'
    @() fils.Name, 'Simulink:Commands:ObjectArrayIndexing'
    @() o{1}, 'MATLAB:cellRefFromNonCell'
    @() get_param(-42, 'Object'), 'Simulink:Commands:InvSimulinkObjectHandle'
    @() Simulink.BlockDiagram.inconnue('obj'), 'MATLAB:noSuchMethodOrField'
    };
for k = 1:size(refus, 1)
    vu = identifiant(refus{k, 1});
    assert(strcmp(vu, refus{k, 2}), ...
           sprintf('refus %d : ''%s'' attendu, ''%s'' rendu', k, refus{k, 2}, vu));
end
delete_block('obj/gain');
assert(strcmp(identifiant(@() o.Gain), 'Simulink:Commands:InvSimulinkObjectHandle') && ...
       contains(evalc('disp(o)'), 'deleted'), 'l''objet d''un bloc supprime ne se lit plus');
% la classe et le paquet de même nom vivent ensemble
Simulink.BlockDiagram.deleteContents('obj');
assert(isempty(m.getChildren()), 'Simulink.BlockDiagram.deleteContents, a cote de la classe');
bdclose('all');

% Chaque type de bloc : ses entrées reliées une sur deux à une constante, ses
% sorties à une terminaison ; la connectivité de chaque port, et son objet.
catalogue = matlibre_sl_catalogue();
nTypes = 0;
nPorts = 0;
for kT = 1:numel(catalogue)
    if strcmp(catalogue(kT).famille, 'Interne')
        continue
    end
    type = catalogue(kT).type;
    new_system('bat');
    add_block(type, 'bat/b');
    ports = get_param('bat/b', 'Ports');
    if any(isnan(ports(1:2)))
        bdclose('bat');
        continue
    end
    sources = -ones(1, ports(1));
    for k = 1:2:ports(1)
        add_block('built-in/Constant', sprintf('bat/c%d', k));
        add_line('bat', sprintf('c%d/1', k), sprintf('b/%d', k));
        sources(k) = getSimulinkBlockHandle(sprintf('bat/c%d', k));
    end
    cibles = repmat({zeros(1, 0)}, 1, ports(2));
    for q = 1:2:ports(2)
        add_block('built-in/Terminator', sprintf('bat/t%d', q));
        add_line('bat', sprintf('b/%d', q), sprintf('t%d/1', q));
        cibles{q} = getSimulinkBlockHandle(sprintf('bat/t%d', q));
    end
    pc = get_param('bat/b', 'PortConnectivity');
    contexte = sprintf('%s (%d entrees, %d sorties)', type, ports(1), ports(2));
    assert(numel(pc) == ports(1) + ports(2), [contexte ' : un element par port']);
    cadre = get_param('bat/b', 'Position');
    for k = 1:numel(pc)
        p = pc(k).Position;
        assert(p(1) >= cadre(1) && p(1) <= cadre(3) && p(2) >= cadre(2) && p(2) <= cadre(4), ...
               sprintf('%s : la place du port %d', contexte, k));
        if k <= ports(1)
            assert(isequal(pc(k).SrcBlock, sources(k)) && isempty(pc(k).DstBlock), ...
                   sprintf('%s : entree %d', contexte, k));
        else
            assert(isequal(pc(k).DstBlock, cibles{k - ports(1)}) && isempty(pc(k).SrcBlock), ...
                   sprintf('%s : sortie %d', contexte, k - ports(1)));
        end
    end
    objet = get_param('bat/b', 'Object');
    assert(isa(objet, 'Simulink.Block') && isequal(objet.Ports, ports) && ...
           strcmp(objet.BlockType, get_param('bat/b', 'BlockType')), [contexte ' : l''objet']);
    nTypes = nTypes + 1;
    nPorts = nPorts + numel(pc);
    bdclose('bat');
end
assert(nTypes > 100, 'la batterie a parcouru le catalogue');
fprintf('objets et connectivite : %d types, %d ports verifies\n', nTypes, nPorts);

% --- l'égalité des jeux de configuration ----------------------------------------
new_system('jeu1');
new_system('jeu2');
a = getActiveConfigSet('jeu1');
b = getActiveConfigSet('jeu1');
libre = copy(a);
assert(a == b && ~(a ~= b) && isequal(a, b), 'deux lectures du meme jeu actif');
assert(a ~= getActiveConfigSet('jeu2') && libre == libre && libre ~= a && ...
       Simulink.ConfigSet ~= Simulink.ConfigSet, 'deux jeux differents');
set_param(b, 'StopTime', '7');
assert(strcmp(get_param(a, 'StopTime'), '7'), 'regler l''un regle l''autre');
autre = copy(a);
autre.Name = 'Autre';
attachConfigSet('jeu1', autre);
assert(getConfigSet('jeu1', 'Autre') ~= a && getConfigSet('jeu1', 'Autre') == autre, ...
       'deux jeux du meme modele');
setActiveConfigSet('jeu1', 'Autre');
assert(getActiveConfigSet('jeu1') == autre && getActiveConfigSet('jeu1') ~= a, 'l''actif change');
bdclose('all');

% --- un sous-système virtuel ne fait pas de boucle algébrique ---------------------
% Deux chemins indépendants dans le même sous-système, le second nourri par
% le premier : c -> s/1 -> g -> s/2 -> y.
for cas = {'virtuel', 'imbrique', 'masque', 'atomique'}
    new_system('deux');
    add_block('built-in/Constant', 'deux/c', 'Value', '3');
    add_block('built-in/Gain', 'deux/g', 'Gain', '2');
    add_block('built-in/Outport', 'deux/y');
    add_block('simulink/Ports & Subsystems/Subsystem', 'deux/s');
    dedans = 'deux/s';
    if strcmp(cas{1}, 'imbrique')
        add_block('simulink/Ports & Subsystems/Subsystem', 'deux/s/n');
        dedans = 'deux/s/n';
    end
    for systeme = unique({'deux/s', dedans})
        if strcmp(systeme{1}, 'deux/s') && strcmp(cas{1}, 'imbrique')
            delete_line('deux/s', 'In1/1', 'Out1/1');
            continue
        end
        add_block('built-in/Inport', [systeme{1} '/In2']);
        add_block('built-in/Outport', [systeme{1} '/Out2']);
        add_line(systeme{1}, 'In2/1', 'Out2/1');
    end
    if strcmp(cas{1}, 'imbrique')
        add_block('built-in/Inport', 'deux/s/In2');
        add_block('built-in/Outport', 'deux/s/Out2');
        for q = 1:2
            add_line('deux/s', sprintf('In%d/1', q), sprintf('n/%d', q));
            add_line('deux/s', sprintf('n/%d', q), sprintf('Out%d/1', q));
        end
    elseif strcmp(cas{1}, 'masque')
        set_param('deux/s', 'Mask', 'on');
    elseif strcmp(cas{1}, 'atomique')
        set_param('deux/s', 'TreatAsAtomicUnit', 'on');
    end
    add_line('deux', 'c/1', 's/1');
    add_line('deux', 's/1', 'g/1');
    add_line('deux', 'g/1', 's/2');
    add_line('deux', 's/2', 'y/1');
    set_param('deux', 'SaveFormat', 'Array', 'StopTime', '1', 'AlgebraicLoopMsg', 'error', ...
              'Solver', 'FixedStepDiscrete', 'FixedStep', '1');
    if strcmp(cas{1}, 'atomique')
        assert(strcmp(identifiant(@() sim('deux')), 'Simulink:Engine:AlgebraicLoop'), ...
               'un sous-systeme atomique, lui, est une seule unite : la boucle est vraie');
    else
        assert(isequal(sim('deux').yout, [6; 6]), ...
               sprintf('sous-systeme %s : pas de boucle algebrique', cas{1}));
    end
    bdclose('deux');
end
% Une vraie boucle, à travers un sous-système virtuel, reste signalée.
new_system('vraie');
add_block('simulink/Ports & Subsystems/Subsystem', 'vraie/s');
add_block('built-in/Constant', 'vraie/c', 'Value', '1');
add_block('built-in/Sum', 'vraie/e', 'Inputs', '+-');
add_block('built-in/Outport', 'vraie/y');
add_line('vraie', 'c/1', 'e/1');
add_line('vraie', 'e/1', 's/1');
add_line('vraie', 's/1', 'e/2');
add_line('vraie', 's/1', 'y/1');
set_param('vraie', 'SaveFormat', 'Array', 'StopTime', '1', 'AlgebraicLoopMsg', 'error');
assert(strcmp(identifiant(@() sim('vraie')), 'Simulink:Engine:AlgebraicLoop'), ...
       'la vraie boucle se voit a travers le sous-systeme');
set_param('vraie', 'AlgebraicLoopMsg', 'none');
assert(max(abs(sim('vraie').yout - 0.5)) < 1e-9, 'et se resout');
bdclose('vraie');
% Une sortie libre d'un sous-système virtuel reste signalée, une sortie lue non.
new_system('libre');
add_block('simulink/Ports & Subsystems/Subsystem', 'libre/s');
add_block('built-in/Constant', 'libre/c');
add_line('libre', 'c/1', 's/1');
set_param('libre', 'UnconnectedOutputMsg', 'error', 'StopTime', '1');
assert(~isempty(identifiant(@() sim('libre'))), 'une sortie que rien ne lit');
add_block('built-in/Outport', 'libre/y');
add_line('libre', 's/1', 'y/1');
assert(isempty(identifiant(@() sim('libre'))), 'une sortie lue');
bdclose('libre');

% Chaque groupe d'un à trois blocs d'un modèle mixte — continu, discret,
% boucle, deux sorties —, réuni en un sous-système puis redéplié : la même
% simulation à chaque étape, sans boucle algébrique.
blocs = {'g', 'somme', 'x', 'd', 'sat', 'p'};
groupes = {};
for taille = 1:3
    choix = nchoosek(1:numel(blocs), taille);
    for r = 1:size(choix, 1)
        groupes{end + 1} = blocs(choix(r, :)); %#ok<SAGROW>
    end
end
for kG = 1:numel(groupes)
    modeleMixte();
    attendu = sim('mixte').yout;
    Simulink.BlockDiagram.createSubsystem(strcat('mixte/', groupes{kG}), 'Name', 'groupe');
    contexte = strjoin(groupes{kG}, '+');
    assert(max(abs(reshape(sim('mixte').yout - attendu, [], 1))) < 1e-12, ...
           [contexte ' : groupe, la meme simulation']);
    Simulink.BlockDiagram.expandSubsystem('mixte/groupe');
    assert(max(abs(reshape(sim('mixte').yout - attendu, [], 1))) < 1e-12 && ...
           numel(find_system('mixte', 'Type', 'block')) == 9, ...
           [contexte ' : redeplie, la meme simulation et les memes blocs']);
    bdclose('mixte');
end
fprintf('sous-systemes virtuels : %d groupes reunis puis deplies, sans ecart\n', numel(groupes));

disp('objets de simulink : toutes les verifications passent');

function modeleMixte()
    new_system('mixte');
    add_block('built-in/Clock', 'mixte/t');
    add_block('built-in/Gain', 'mixte/g', 'Gain', '0.5');
    add_block('built-in/Sum', 'mixte/somme', 'Inputs', '+-');
    add_block('built-in/Integrator', 'mixte/x');
    add_block('built-in/UnitDelay', 'mixte/d', 'SampleTime', '0.1');
    add_block('built-in/Saturate', 'mixte/sat', 'UpperLimit', '0.3', 'LowerLimit', '-0.3');
    add_block('built-in/Product', 'mixte/p');
    add_block('built-in/Outport', 'mixte/y1');
    add_block('built-in/Outport', 'mixte/y2');
    liens = {'t/1', 'g/1'; 'g/1', 'somme/1'; 'x/1', 'somme/2'; 'somme/1', 'x/1'; 'x/1', 'd/1'; ...
             'd/1', 'sat/1'; 'x/1', 'p/1'; 'sat/1', 'p/2'; 'p/1', 'y1/1'; 'd/1', 'y2/1'};
    for k = 1:size(liens, 1)
        add_line('mixte', liens{k, 1}, liens{k, 2});
    end
    set_param('mixte', 'Solver', 'ode4', 'FixedStep', '0.05', 'StopTime', '1', ...
              'SaveFormat', 'Array', 'AlgebraicLoopMsg', 'error');
end

function id = identifiant(f)
    id = '';
    try
        f();
    catch err
        id = err.identifier;
        if isempty(id)
            id = err.message;
        end
    end
end
