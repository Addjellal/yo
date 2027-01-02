% L'API de Stateflow : un diagramme se construit par des commandes, se lit, se
% cherche, s'enregistre et se simule dans son bloc Chart.
%
% Sources (mathworks.com, R2026b) : « Create Charts by Using the Stateflow
% API », « Create and Delete Stateflow Objects », « Access Objects in Your
% Stateflow Chart », « Represent Operating Modes by Using States », sfnew,
% sfroot, sfsave, et les pages de Stateflow.Chart, State, Transition,
% Junction, Data, Event, find, getChildren et defaultTransitions.

% --- l'exemple de la page « Create Charts by Using the Stateflow API » ------------
bdclose('all');
sfnew rectify
ch = find(sfroot, "-isa", "Stateflow.Chart", Path="rectify/Chart");
assert(isa(ch, 'Stateflow.Chart') && isscalar(ch) && strcmp(ch.Name, 'Chart') && ...
       strcmp(ch.Path, 'rectify/Chart') && strcmp(ch.ActionLanguage, 'MATLAB') && ...
       isequal(get_param('rectify/Chart', 'Ports'), zeros(1, 8)), 'un diagramme neuf');
view(ch);
ch.ActionLanguage = "C";
s1 = Stateflow.State(ch);
assert(strcmp(s1.LabelString, '?') && isempty(s1.Name) && isequal(s1.Position, [0 0 90 60]), ...
       'un etat neuf');
s1.Position = [30 30 90 60];
s1.LabelString = "On" + newline + "y = x;";
s2 = Stateflow.State(ch);
s2.Position = [230 30 90 60];
s2.LabelString = "Off" + newline + "y = 0;";
t1 = Stateflow.Transition(ch);
assert(isempty(t1.Source) && isequal(t1.SourceEndpoint, [2 2]) && ...
       isequal(t1.DestinationEndpoint, [40 40]) && isequal(t1.MidPoint, [21 21]), ...
       'une transition neuve');
t1.Source = s1;
t1.Destination = s2;
t1.SourceOClock = 2.1;
t1.LabelString = "[x<t0]";
t1.LabelPosition = [159 23 31 16];
t2 = Stateflow.Transition(ch);
t2.Source = s2;
t2.Destination = s1;
t2.SourceOClock = 8.1;
t2.LabelString = "[x>=t0]";
t0 = Stateflow.Transition(ch);
t0.Destination = s1;
t0.DestinationOClock = 0;
assert(isequal(t0.DestinationEndpoint, [75 30]), 'midi : le milieu du bord du haut');
t0.SourceEndpoint = t0.DestinationEndpoint - [0 30];
t0.Midpoint = t0.DestinationEndpoint - [0 15];
assert(isequal(t0.SourceEndpoint, [75 0]) && isequal(t0.MidPoint, [75 15]), 'une verticale');
x = Stateflow.Data(ch);
assert(strcmp(x.Name, 'data') && strcmp(x.Scope, 'Local') && ...
       strcmp(x.DataType, 'Inherit: From definition in chart'), 'une donnee neuve');
x.Name = "x";
x.Scope = "Input";
assert(strcmp(x.DataType, 'Inherit: Same as Simulink'), 'le type herite d''une entree');
x.Props.Type.Method = "Built-in";
assert(strcmp(x.DataType, 'double'), 'le type par defaut');
y = Stateflow.Data(ch);
y.Name = "y";
y.Scope = "Output";
y.Props.Type.Method = "Built-in";
y.DataType = "single";
assert(strcmp(y.DataType, 'single'), 'un type pose');
t0 = Stateflow.Data(ch);   % la transition par defaut n'est plus tenue, mais reste
t0.Name = "t0";
t0.Scope = "Constant";
t0.Props.InitialValue = "0";
t0.Props.Type.Method = "Fixed point";
t0.Props.Type.Signed = true;
t0.Props.Type.WordLength = "5";
t0.Props.Type.Fixpt.ScalingMode = "Binary point";
t0.Props.Type.Fixpt.FractionLength = "2";
assert(strcmp(t0.DataType, 'fixdt(1,5,2)'), 'un type a virgule fixe');
assert(isscalar(defaultTransitions(ch)), 'la transition par defaut');
add_block("simulink/Sources/Sine Wave", "rectify/Sine Wave");
set_param('rectify/Sine Wave', 'SampleTime', '0.2');
add_block('built-in/Outport', 'rectify/y');
add_block('built-in/Outport', 'rectify/u');
add_line('rectify', 'Sine Wave/1', 'Chart/1');
add_line('rectify', 'Chart/1', 'y/1');
add_line('rectify', 'Sine Wave/1', 'u/1');
set_param('rectify', 'SaveFormat', 'Array');
r = sim('rectify');
assert(size(r.yout, 1) > 40 && isequal(r.yout(:, 1), double(single(max(r.yout(:, 2), 0)))), ...
       'le redresseur : l''action sans prefixe vaut pour l''entree et le sejour');

% enregistré, rechargé, il simule pareil
dossier = tempname();
mkdir(dossier);
ici = cd(dossier);
retour = onCleanup(@() cd(ici));
sfsave rectify
sfsave rectify rectify2
close_system('rectify2', 0);
load_system('rectify2');
r2 = sim('rectify2');
relu = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'rectify2/Chart');
assert(isequal(r2.yout, r.yout) && strcmp(relu.ActionLanguage, 'C') && ...
       isequal(defaultTransitions(relu).MidPoint, [75 15]), 'le diagramme s''enregistre');
bdclose('all');
clear retour

% --- la hiérarchie, FIND, GETCHILDREN ---------------------------------------------
% Le diagramme des pages : A contient A1 et A2.
sfnew hier
ch = find(sfroot, '-isa', 'Stateflow.Chart');
A = etat(ch, 'A', [20 20 300 200]);
A1 = etat(ch, 'A1', [40 60 90 60]);
A2 = etat(ch, 'A2', [200 60 90 60]);
d0 = transition(ch, [], A, '');
d1 = transition(ch, [], A1, '');
t12 = transition(ch, A1, A2, 'E[x > 1]{n = 1;}/m = 2;');
classes = @(o) arrayfun(@class, o, 'UniformOutput', false);
assert(isequal(classes(getChildren(ch)), {'Stateflow.State'; 'Stateflow.Transition'}), ...
       'les enfants du diagramme : la place dit le parent');
assert(isequal(classes(getChildren(A)), {'Stateflow.State'; 'Stateflow.State'; ...
                                         'Stateflow.Transition'; 'Stateflow.Transition'}), ...
       'les enfants de A');
fils = getChildren(A);
assert(isequal({fils(1:2).Name}, {'A1', 'A2'}) && isempty(fils(3).Source) && ...
       fils(4).Source == A1 && strcmp(fils(4).Destination.Name, 'A2'), 'chaque enfant');
assert(defaultTransitions(ch) == d0 && defaultTransitions(A) == d1, 'DEFAULTTRANSITIONS');
etats = find(ch, '-isa', 'Stateflow.State');
assert(isequal(get(etats, 'Name'), {'A'; 'A1'; 'A2'}), 'FIND a toute profondeur, GET en cellule');
sA = find(ch, '-isa', 'Stateflow.State', '-depth', 1);
assert(sA == A && numel(find(sA, '-isa', 'Stateflow.State', '-depth', 1)) == 3, ...
       '-depth : l''objet lui-meme est au niveau 0');
assert(isequal(get(setdiff(etats, sA), 'Name'), {'A1'; 'A2'}), 'SETDIFF');
assert(A1.getParent() == A && getParent(A) == ch && t12.getParent() == A && ...
       strcmp(A1.Path, 'hier/Chart/A') && A1.Chart == ch && A1 ~= A2, 'GETPARENT, Path, Chart');
donnee = Stateflow.Data(A);
donnee.Name = 'Abc';
assert(isequal(get(find(ch, '-regexp', 'Name', '^A'), 'Name'), {'A'; 'A1'; 'A2'; 'Abc'}) && ...
       find(ch, '-regexp', 'Name', '^A', '-and', '-not', '-isa', 'Stateflow.State') == donnee, ...
       '-regexp');
trouver = @(varargin) numel(find(ch, varargin{:}));
assert(trouver(Name="A") == 1 && trouver('Name', 'A1', '-or', 'Name', 'A2') == 2 && ...
       trouver('Name', 'A1', '-xor', '-isa', 'Stateflow.State') == 2 && ...
       trouver('-isa', 'Stateflow.State', '-and', '-regexp', Name="^A\d") == 2 && ...
       trouver('-property', 'Name', '-not', '-isa', 'Stateflow.Chart') == 4 && ...
       trouver('-method', 'getParent') == 7 && trouver('-function', @(h) h.ArrowSize == 8) == 6, ...
       'les criteres de FIND');
assert(trouver() == 8 && isempty(find(ch, 'Name', 'absent')), 'sans critere ; sans resultat');
add_block('built-in/Gain', 'hier/Chart2');
b = find(sfroot, 'Name', 'Chart2');
assert(isa(b, 'Simulink.Block') && strcmp(b.BlockType, 'Gain') && ...
       find(get_param('hier', 'Object'), '-isa', 'Stateflow.Chart') == ch, ...
       'FIND sur la racine et sur un modele');
assert(strcmp(t12.Trigger, 'E') && strcmp(t12.Condition, 'x > 1') && ...
       strcmp(t12.ConditionAction, 'n = 1;') && strcmp(t12.TransitionAction, 'm = 2;'), ...
       'les parties d''une etiquette de transition');
% les transitions d'un état
ti = transition(ch, A, A1, '');
te = transition(ch, A1, A1, '');
assert(ti.getParent() == A && innerTransitions(A) == ti && isempty(outerTransitions(A)) && ...
       isequal(sourcedTransitions(A1), [t12; te]) && numel(sinkedTransitions(A1)) == 3 && ...
       numel(outerTransitions(A1)) == 2, 'INNER, OUTER, SOURCED et SINKED');
te.ExecutionOrder = 1;
assert(te.ExecutionOrder == 1 && t12.ExecutionOrder == 2, 'un rang pose decale les autres');
% les actions d'un état
A1.LabelString = sprintf('A1/a = 1;\nen, du: b = 2;\nexit: c = 3;\nduring: d = 4;');
assert(strcmp(A1.EntryAction, sprintf('a = 1;\nb = 2;')) && strcmp(A1.ExitAction, 'c = 3;') && ...
       strcmp(A1.DuringAction, sprintf('a = 1;\nb = 2;\nd = 4;')), 'les actions d''un etat');
A1.Name = 'Autre';
assert(strncmp(A1.LabelString, 'Autre/a = 1;', 12), 'renommer garde les actions');
% la place
assert(~A1.BadIntersection, 'un etat dans un autre');
A2.Position = [250 60 90 60];
assert(A2.BadIntersection && A2.getParent() == ch && t12.getParent() == ch, ...
       'un etat a cheval sur le bord de A en sort, avec sa transition');
A2.Position = [200 60 90 60];
j = Stateflow.Junction(ch);
j.Position.Center = [170 150];
j.Position.Radius = 10;
t = transition(ch, A1, j, '');
t.DestinationOClock = 9;
assert(j.getParent() == A && isequal(t.DestinationEndpoint, [160 150]), 'une jonction');
t.SourceEndpoint = [130 90];
assert(abs(t.SourceOClock - 3) < 1e-12, 'une extremite posee rend son heure');
% mettre en commentaire
A.IsExplicitlyCommented = true;
assert(A.IsCommented && A1.IsImplicitlyCommented && t12.IsCommented && ...
       ~A1.IsExplicitlyCommented, 'en commentaire avec ce qui le contient');
A.IsExplicitlyCommented = false;
% supprimer : les sous-états remontent, les données et les transitions partent
delete(A);
assert(~isvalid(A) && ~isempty(identifiant(@() A.Name)) && ...
       strcmp(identifiant(@() donnee.Name), 'Stateflow:API:DeletedObject'), 'un objet supprime');
assert(A1.getParent() == ch && trouver('-isa', 'Stateflow.Data') == 0 && ...
       trouver('-isa', 'Stateflow.Transition') == 4, 'DELETE d''un etat');
set([A1; A2], 'Description', 'deux', 'FontSize', 10);
assert(isequal(get([A1; A2], 'FontSize'), {10; 10}) && strcmp(A2.Description, 'deux'), 'SET');
g = get(j);
assert(strcmp(g.Type, 'CONNECTIVE') && contains(evalc('disp(ch)'), 'hier/Chart'), 'GET et DISP');
ids = [ch.Id, A1.Id, A2.Id, j.Id];
assert(numel(unique(ids)) == 4, 'un numero par objet');
set_param('hier/Chart', 'Name', 'Logique');
assert(strcmp(ch.Name, 'Logique') && strcmp(ch.Path, 'hier/Logique'), 'l''objet suit son bloc');
bdclose('all');

% --- les ports ------------------------------------------------------------------
sfnew -C ports
ch = find(sfroot, '-isa', 'Stateflow.Chart');
a = donnee2(ch, 'a', 'Input');
b = donnee2(ch, 'b', 'Input');
donnee2(ch, 's', 'Output');
e = Stateflow.Event(ch);
assert(strcmp(e.Name, 'event') && strcmp(e.Scope, 'Local') && ...
       strcmp(e.Trigger, 'Function call'), 'un evenement neuf');
e.Scope = 'Input';
f = Stateflow.Event(ch);
f.Scope = 'Output';
assert(strcmp(f.Name, 'event1') && ...
       isequal(get_param('ports/Chart', 'Ports'), [3 2 0 0 0 0 0 0]), ...
       'les donnees et les evenements font les ports');
b.Port = 1;
assert(a.Port == 2 && b.Port == 1, 'un port pose decale l''autre');
assert(isequal({get_param('ports/Chart', 'PortConnectivity').Type}, ...
               {'1', '2', 'trigger', '1', '2'}), 'le port de declenchement');
bdclose('all');

% --- SFNEW ----------------------------------------------------------------------
sfnew
assert(bdIsLoaded('untitled'), 'SFNEW sans nom');
sfnew('-Moore', "mo");
assert(strcmp(find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'mo/Chart').StateMachineType, ...
              'Moore'), 'SFNEW -Moore');
bdclose('all');

% --- simuler, contre une référence écrite à la main --------------------------------
% Des anneaux de deux à quatre états, plats ou dans un super-état, gardés
% par le temps, par l'entrée ou les deux, avec ou sans départ à
% l'initialisation.
nCas = 0;
for n = 2:4
    for garde = {'after(2, tick)', '[u > 0.3]', 'after(2, tick) && u > 0.3'}
        for dansA = [false true]
            for depart = [false true]
                [vu, u] = anneau(n, garde{1}, dansA, depart);
                k = 0;
                attendu = zeros(numel(u), 2);
                total = 0;
                if depart
                    k = 1;
                    depuis = 0;
                end
                for p = 1:numel(u)
                    if k == 0
                        k = 1;
                        depuis = 0;
                    else
                        depuis = depuis + 1;
                        oui = (~contains(garde{1}, 'after') || depuis >= 2) && ...
                              (~contains(garde{1}, 'u') || u(p) > 0.3);
                        if oui
                            k = mod(k, n) + 1;
                            depuis = 0;
                        else
                            total = total + u(p);
                        end
                    end
                    attendu(p, :) = [k, total];
                end
                assert(max(max(abs(vu - attendu))) < 1e-12, ...
                       sprintf('anneau de %d etats, %s, super-etat %d, depart %d', n, garde{1}, ...
                               dansA, depart));
                nCas = nCas + 1;
            end
        end
    end
end

% des états parallèles dans leur ordre, une jonction, un paramètre, un type
sfnew para
ch = find(sfroot, '-isa', 'Stateflow.Chart');
ch.Decomposition = 'PARALLEL_AND';
P = etat(ch, sprintf('P\ndu: y = y + 1;'), [10 10 90 60]);
Q = etat(ch, sprintf('Q\ndu: y = y * facteur;'), [10 100 90 60]);
d = donnee2(ch, 'y', 'Output');
d.Props.InitialValue = 1;
donnee2(ch, 'facteur', 'Parameter');
assert(strcmp(P.Type, 'AND') && P.ExecutionOrder == 1, 'des etats paralleles');
set_param('para', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', 'FixedStep', '1', ...
          'StopTime', '3');
add_block('built-in/Outport', 'para/y');
add_line('para', 'Chart/1', 'y/1');
assert(strcmp(identifiant(@() sim('para')), 'Simulink:blocks:ChartError'), 'sans le parametre');
assignin('base', 'facteur', 2);
assert(isequal(sim('para').yout, [1; 4; 10; 22]), 'P puis Q');
Q.ExecutionOrder = 1;
assert(isequal(sim('para').yout, [1; 3; 7; 15]), 'Q puis P');
d.DataType = 'uint8';
set_param('para', 'StopTime', '10');
assert(sim('para').yout(end) == 255, 'un entier sature');
ch.InitializeOutput = true;
assert(isequal(unique(sim('para').yout), [1; 3]), 'la sortie reinitialisee a chaque reveil');
bdclose('all');

% un événement d'entrée réveille le diagramme aux fronts montants — à 1, 3,
% 5 et 7 s ; ses transitions passent par une jonction
sfnew evenements
ch = find(sfroot, '-isa', 'Stateflow.Chart');
A = etat(ch, 'A', [10 10 90 60]);
B = etat(ch, 'B', [200 10 90 60]);
j = Stateflow.Junction(ch);
j.Position.Center = [150 120];
transition(ch, [], A, '');
transition(ch, A, j, 'top');
transition(ch, j, B, '{n = 10;}');
t = transition(ch, j, A, '[n < 2]{n = n + 1;}');
t.ExecutionOrder = 1;
donnee2(ch, 'n', 'Output');
e = Stateflow.Event(ch);
e.Name = 'top';
e.Scope = 'Input';
e.Trigger = 'Rising';
add_block('built-in/DiscretePulseGenerator', 'evenements/h', 'PulseType', 'Time based', ...
          'Period', '2', 'PulseWidth', '50', 'PhaseDelay', '1');
add_block('built-in/Outport', 'evenements/n');
add_line('evenements', 'h/1', 'Chart/1');
add_line('evenements', 'Chart/1', 'n/1');
set_param('evenements', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', ...
          'FixedStep', '1', 'StopTime', '8');
assert(isequal(sim('evenements').yout, [0 0 0 1 1 2 2 10 10].'), ...
       'un evenement d''entree et une jonction');
bdclose('all');

% une jonction d'historique : S retrouve B, qu'il avait quitté
sfnew historique
ch = find(sfroot, '-isa', 'Stateflow.Chart');
S = etat(ch, 'S', [10 10 400 200]);
A = etat(ch, sprintf('A\nen: y = 1;'), [30 40 90 60]);
B = etat(ch, sprintf('B\nen: y = 2;'), [200 40 90 60]);
P = etat(ch, sprintf('P\nen: y = 3;'), [500 40 90 60]);
transition(ch, [], S, '');
transition(ch, [], A, '');
transition(ch, A, B, 'after(1, tick)');
transition(ch, S, P, 'after(3, tick)');
transition(ch, P, S, 'after(1, tick)');
donnee2(ch, 'y', 'Output');
add_block('built-in/Outport', 'historique/y');
add_line('historique', 'Chart/1', 'y/1');
set_param('historique', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', ...
          'FixedStep', '1', 'StopTime', '4');
assert(isequal(sim('historique').yout, [1 2 2 3 1].'), 'sans historique');
h = Stateflow.Junction(S);
h.Type = 'HISTORY';
assert(h.getParent() == S && isequal(sim('historique').yout, [1 2 2 3 2].'), ...
       'une jonction d''historique');
bdclose('all');

% --- les refus ------------------------------------------------------------------
sfnew refus
ch = find(sfroot, '-isa', 'Stateflow.Chart');
s = etat(ch, 'S', [10 10 90 60]);
t = transition(ch, [], s, '');
d = Stateflow.Data(ch);
sfnew autre
loin = Stateflow.State(find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'autre/Chart'));
refus = {
    @() Stateflow.State(3), 'Stateflow:API:InvalidParent'
    @() Stateflow.Chart(ch), 'Stateflow:API:InvalidParent'
    @() s.Inconnue, 'Stateflow:API:UnknownProperty'
    @() regler(s, 'Id', 3), 'Stateflow:API:ReadOnlyProperty'
    @() regler(s, 'Name', '3a'), 'Stateflow:API:InvalidName'
    @() regler(s, 'Position', [1 2 3]), 'Stateflow:API:InvalidValue'
    @() regler(s, 'Decomposition', 'AND'), 'Stateflow:API:InvalidValue'
    @() regler(t, 'Source', d), 'Stateflow:API:InvalidValue'
    @() regler(t, 'Source', loin), 'Stateflow:API:InvalidValue'
    @() regler(t, 'SourceOClock', 13), 'Stateflow:API:InvalidValue'
    @() regler(t, 'ExecutionOrder', 7), 'Stateflow:API:InvalidValue'
    @() regler(ch, 'SampleTime', '0.1'), 'Stateflow:API:InvalidValue'
    @() subsasgn(d, substruct('.', 'Props', '.', 'Initial'), '0'), 'Stateflow:API:UnknownProperty'
    @() find(ch, '-isa'), 'Stateflow:API:InvalidFindArguments'
    @() find(ch, '-inconnue', 3), 'Stateflow:API:InvalidFindArguments'
    @() delete(find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'refus/Chart')), ...
        'Stateflow:API:InvalidDelete'
    @() sfnew('-TT'), 'Stateflow:sfnew:UnsupportedChartType'
    @() sfnew('-XX'), 'Stateflow:sfnew:InvalidChartType'
    };
for q = 1:size(refus, 1)
    vu = identifiant(refus{q, 1});
    assert(strcmp(vu, refus{q, 2}), ...
           sprintf('refus %d : ''%s'' attendu, ''%s'' rendu', q, refus{q, 2}, vu));
end
bdclose('autre');
% ce que la simulation refuse en nommant le bloc, chacun seul
simuler = @() sim('refus', 'StopTime', '1');
assert(isempty(identifiant(simuler)), 'le diagramme de depart se simule');
% objet, propriété, valeur refusée, valeur admise
prives = {ch, 'StateMachineType', 'Moore', 'Classic'
          ch, 'ChartUpdate', 'CONTINUOUS', 'INHERITED'
          ch, 'EnableNonTerminalStates', 1, 0
          d, 'Scope', 'Temporary', 'Local'
          d, 'DataType', 'Enum: Couleur', 'double'
          t, 'LabelString', '[x > 1]', ''
          s, 'LabelString', sprintf('S\non E: x = 1;'), 'S'};
fautes = {t, 'Destination', [], s
          s, 'LabelString', '?', 'S'
          t, 'Source', s, []
          t, 'IsExplicitlyCommented', 1, 0
          d, 'Props', initiale(d, 'absente + 1'), initiale(d, '0')};
for genre = {prives, 'Simulink:blocks:ChartUnsupported'; fautes, 'Simulink:blocks:ChartError'}.'
    cas = genre{1};
    for q = 1:size(cas, 1)
        regler(cas{q, 1:3});
        [vu, message] = identifiant(simuler);
        assert(strcmp(vu, genre{2}) && contains(message, 'refus/Chart'), ...
               sprintf('%s, cas %d : ''%s''', genre{2}, q, [vu ' ' message]));
        regler(cas{q, [1 2 4]});
        assert(isempty(identifiant(simuler)), sprintf('cas %d : remis comme avant', q));
    end
end
delete(s);
assert(strcmp(identifiant(simuler), 'Simulink:blocks:ChartNoState'), 'sans etat');
% un paramètre Diagramme qui n'est pas un diagramme : une erreur de
% Simulink qui nomme le bloc, aussi bien à la simulation qu'à la lecture
for texte = {'nimporte', '{', '[1,2]', '{"prochain":1}', '{"prochain":1,"chart":{},"elements":[3]}'}
    set_param('refus/Chart', 'Diagramme', texte{1});
    for action = {simuler, @() ch.Decomposition, @() find(ch, '-isa', 'Stateflow.State')}
        [vu, message] = identifiant(action{1});
        assert(strcmp(vu, 'Simulink:blocks:ChartInvalidDiagram') && ...
               contains(message, 'refus/Chart'), sprintf('Diagramme illisible, %s : %s', ...
                                                         texte{1}, vu));
    end
    assert(isequal(get_param('refus/Chart', 'Ports'), zeros(1, 8)), 'illisible : sans port');
end
delete_block('refus/Chart');
assert(strcmp(identifiant(@() ch.Name), 'Stateflow:API:DeletedObject'), 'un bloc supprime');
bdclose('all');

fprintf('API de Stateflow : %d machines comparees a une reference\n', nCas);
disp('API de stateflow : toutes les verifications passent');

function s = etat(parent, etiquette, place)
    s = Stateflow.State(parent);
    s.LabelString = etiquette;
    s.Position = place;
end

function t = transition(parent, source, cible, etiquette)
    t = Stateflow.Transition(parent);
    t.Source = source;
    t.Destination = cible;
    t.LabelString = etiquette;
end

function d = donnee2(parent, nom, portee)
    d = Stateflow.Data(parent);
    d.Name = nom;
    d.Scope = portee;
end

function p = initiale(d, v)
    p = d.Props;
    p.InitialValue = v;
end

function regler(o, nom, v)
    o.(nom) = v;
end

function [vu, u] = anneau(n, garde, dansA, depart)
    sfnew anneau
    ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'anneau/Chart');
    ch.ExecuteAtInitialization = depart;
    if dansA
        transition(ch, [], etat(ch, 'Super', [0 0 2000 500]), '');
    end
    etats = cell(1, n);
    for k = 1:n
        etats{k} = etat(ch, sprintf('E%d\nen: y = %d;\ndu: n = n + u;', k, k), ...
                        [100 * k, 50, 90, 60]);
    end
    transition(ch, [], etats{1}, '');
    for k = 1:n
        transition(ch, etats{k}, etats{mod(k, n) + 1}, garde);
    end
    donnee2(ch, 'u', 'Input');
    donnee2(ch, 'y', 'Output');
    donnee2(ch, 'n', 'Output');
    add_block('built-in/Sin', 'anneau/u', 'Frequency', '1.7');
    add_line('anneau', 'u/1', 'Chart/1');
    for k = 1:2
        add_block('built-in/Outport', sprintf('anneau/y%d', k));
        add_line('anneau', sprintf('Chart/%d', k), sprintf('y%d/1', k));
    end
    add_block('built-in/Outport', 'anneau/y3');
    add_line('anneau', 'u/1', 'y3/1');
    set_param('anneau', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', ...
              'FixedStep', '0.25', 'StopTime', '8');
    y = sim('anneau').yout;
    vu = y(:, 1:2);
    u = y(:, 3);
    bdclose('anneau');
end

function [id, message] = identifiant(f)
    id = '';
    message = '';
    try
        f();
    catch err
        id = err.identifier;
        message = err.message;
        if isempty(id)
            id = message;
        end
    end
end
