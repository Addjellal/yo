% test_taille_variable.m — les signaux de taille variable de Simulink.
%
% Chaque modèle est comparé au calcul direct, fait ici pas par pas sur des
% tableaux de MATLAB : les valeurs, la taille à chaque instant, et ce que
% sim en relève (des NaN jusqu'à la taille maximale, et valueDimensions).
disp('--- taille variable ---');

%% ------------------------------- 1. Les blocs qui font varier une taille
instants = 0:5;
% Switch à entrées de tailles différentes : la sortie a la taille de
% l'entrée qui passe. L'impulsion vaut 1 aux pas 0, 1, 4 et 5.
a = [1; 2; 3];
b = [10; 20; 30; 40; 50];
m = new_system('aiguille');
m = add_block(m, 'constant', 'a', 'Value', a);
m = add_block(m, 'constant', 'b', 'Value', b);
m = add_block(m, 'pulsegenerator', 'p', 'PulseType', 'Sample based', 'Amplitude', 1, ...
              'Period', 4, 'PulseWidth', 2, 'SampleTime', 1);
m = add_block(m, 'switch', 's', 'Criteria', 'u2 > Threshold', 'Threshold', 0.5, ...
              'AllowDiffInputSizes', 'on');
m = add_block(m, 'gain', 'g', 'Gain', 2);
m = add_block(m, 'sum', 'somme', 'Signs', '+');
m = add_block(m, 'width', 'w');
m = add_block(m, 'outport', 'y');
m = add_block(m, 'outport', 'yw', 'Port', 2);
m = add_block(m, 'outport', 'ys', 'Port', 3);
m = relier(m, {'a', 's/1'; 'p', 's/2'; 'b', 's/3'; 's', 'g'; 'g', 'y'; 's', 'w'; ...
               'w', 'yw'; 's', 'somme'; 'somme', 'ys'});
m = regler(m);
r = sim(m);
passe = {a, a, b, b, a, a};
verifier(r.yout.signals(1), cellfun(@(v) 2 * v, passe, 'UniformOutput', false), 5, 'switch');
assert(isequal(r.yout.signals(2).values.', [3 3 5 5 3 3]), 'Width suit la taille du moment');
assert(isequal(r.yout.signals(3).values.', [6 6 150 150 6 6]), ...
       'une somme à une entrée ne prend que les éléments du moment');
assert(~isfield(r.yout.signals, 'valueDimensions') || isempty(r.yout.signals(2).valueDimensions), ...
       'un signal de taille fixe n''a pas de valueDimensions');
% sans AllowDiffInputSizes, deux tailles différentes restent une erreur
refuse(@() sim(set_param(m, 's', 'AllowDiffInputSizes', 'off')), 'aiguille/s');

% Selector à indices de début et de fin lus sur un port
u = [10 20 30 40 50];
m = new_system('morceau');
m = add_block(m, 'constant', 'u', 'Value', u);
m = add_block(m, 'digitalclock', 't', 'SampleTime', 1);
m = add_block(m, 'matlabfunction', 'bornes', 'Script', ...
              sprintf('function i = f(t)\ni = [1 + mod(t, 2); 3 + mod(t, 3)];'));
m = add_block(m, 'selector', 's', 'NumberOfDimensions', 1, 'InputPortWidth', 5, ...
              'IndexOptionArray', {'Starting and ending indices (port)'});
m = add_block(m, 'math', 'carre', 'Operator', 'square');
m = add_block(m, 'sum', 'p', 'Signs', '++');
m = add_block(m, 'toworkspace', 'tw', 'VariableName', 'morceaux', ...
              'SaveFormat', 'Structure With Time');
m = add_block(m, 'outport', 'y');
m = relier(m, {'t', 'bornes'; 'u', 's/1'; 'bornes', 's/2'; 's', 'p/1'; 's', 'carre'; ...
               'carre', 'p/2'; 'p', 'tw'; 'p', 'y'});
m = regler(m);
r = sim(m);
attendu = cell(1, 6);
for t = instants
    v = u(1 + mod(t, 2):3 + mod(t, 3));
    attendu{t + 1} = (v + v.^2).';
end
verifier(r.yout.signals(1), attendu, 5, 'selector');
verifier(morceaux.signals, attendu, 5, 'To Workspace en structure');
assert(isequal(morceaux.time.', instants));
assert(isequal(get_param(m, 's', 'CompiledPortDimensionsMode').Outport, 1));
assert(isequal(get_param(m, 's', 'CompiledPortDimensionsMode').Inport, [0 0]));

% Multiport Switch et Manual Switch
base = source('function y = f(t)\ny = ((1:mod(t, 4) + 1)'').^2;', {'y', [5 1]});
carres = cell(1, 6);
for t = instants
    carres{t + 1} = ((1:mod(t, 4) + 1).').^2;
end
fixe = [7; 8; 9];
m = add_block(base, 'constant', 'k', 'Value', fixe);
m = add_block(m, 'matlabfunction', 'rang', 'Script', ...
              sprintf('function r = f(t)\nr = 1 + mod(t, 2);'));
m = add_block(m, 'multiportswitch', 'mp', 'Inputs', 2, 'AllowDiffInputSizes', 'on');
m = add_block(m, 'manualswitch', 'mn', 'varsize', 'on', 'sw', '0');
m = add_block(m, 'outport', 'y');
m = add_block(m, 'outport', 'yn', 'Port', 2);
m = relier(m, {'t', 'rang'; 'rang', 'mp/1'; 'src', 'mp/2'; 'k', 'mp/3'; 'mp', 'y'; ...
               'src', 'mn/1'; 'k', 'mn/2'; 'mn', 'yn'});
r = sim(m);
attendu = carres;
attendu(2:2:end) = {fixe};
verifier(r.yout.signals(1), attendu, 5, 'multiport switch');
verifier(r.yout.signals(2), repmat({fixe}, 1, 6), 5, 'manual switch, seconde entrée');
r = sim(set_param(m, 'mn', 'sw', '1'));
verifier(r.yout.signals(2), carres, 5, 'manual switch, première entrée');
% avec une seule entrée de données, « the block behaves as an index selector » :
% AllowDiffInputSizes n'y change rien
m = add_block(base, 'constant', 'k', 'Value', fixe);
m = add_block(m, 'constant', 'i', 'Value', 2);
m = add_block(m, 'multiportswitch', 'mp', 'Inputs', 1, 'AllowDiffInputSizes', 'on');
m = add_block(m, 'outport', 'y');
m = relier(m, {'i', 'mp/1'; 'k', 'mp/2'; 'mp', 'y'});
r = sim(m);
assert(isequal(r.yout.signals.values.', 8 * ones(1, 6)), 'un élément choisi par la commande');
% une ligne et une colonne, dans un ordre ou dans l'autre
m = add_block(base, 'matlabfunction', 'l', 'Script', sprintf('function y = f(t)\ny = [1 2 3];'));
m = add_block(m, 'constant', 'c', 'Value', [4; 5; 6; 7]);
m = add_block(m, 'switch', 's', 'Threshold', 2, 'AllowDiffInputSizes', 'on');
m = add_block(m, 'outport', 'y');
m = relier(m, {'t', 'l'; 't', 's/2'; 's', 'y'});
for ordre = {{'l', 'c'}, {'c', 'l'}}
    r = sim(relier(m, {ordre{1}{1}, 's/1'; ordre{1}{2}, 's/3'}));
    formes = {[1 3], [4 1]};
    if strcmp(ordre{1}{1}, 'c')
        formes = formes([2 1]);
    end
    assert(isequal(r.yout.signals.valueDimensions, ...
                   [repmat(formes{2}, 2, 1); repmat(formes{1}, 4, 1)]), 'ligne et colonne');
end
disp('blocs qui font varier une taille : ok');

%% ------------------------------- 2. Les blocs qui la suivent
m = add_block(base, 'reshape', 'ligne', 'OutputDimensionality', 'Row vector (2-D)');
m = add_block(m, 'product', 'scalaire', 'Inputs', '**', 'Multiplication', 'Matrix(*)');
m = add_block(m, 'product', 'externe', 'Inputs', '**', 'Multiplication', 'Matrix(*)');
m = add_block(m, 'concatenate', 'bout', 'NumInputs', 2, 'Mode', 'Vector');
m = add_block(m, 'minmax', 'plus', 'Function', 'max', 'Inputs', 1);
m = add_block(m, 'relational', 'egal', 'Operator', '==');
m = add_block(m, 'probe', 'sonde', 'ProbeWidth', 'on', 'ProbeSampleTime', 'off', ...
              'ProbeComplexSignal', 'off', 'ProbeSignalDimensions', 'off');
m = relier(m, {'src', 'ligne'; 'ligne', 'scalaire/1'; 'src', 'scalaire/2'; 'src', 'externe/1'; ...
               'ligne', 'externe/2'; 'src', 'bout/1'; 'src', 'bout/2'; 'src', 'plus'; ...
               'src', 'egal/1'; 'plus', 'egal/2'; 'src', 'sonde'});
noms = {'scalaire', 'externe', 'bout', 'plus', 'egal', 'sonde'};
for q = 1:numel(noms)
    m = add_block(m, 'outport', ['y' noms{q}], 'Port', q);
    m = add_line(m, noms{q}, ['y' noms{q}]);
end
r = sim(m);
s = r.yout.signals;
assert(isequal(s(1).values(:).', cellfun(@(v) v.' * v, carres)), 'ligne par colonne : un nombre');
for t = instants
    v = carres{t + 1};
    n = numel(v);
    page = NaN(5);
    page(1:n, 1:n) = v * v.';
    assert(isequaln(s(2).values(:, :, t + 1), page), 'colonne par ligne : une matrice n par n');
end
assert(isequal(s(2).valueDimensions, [1 1; 2 2; 3 3; 4 4; 1 1; 2 2]));
verifier(s(3), cellfun(@(v) [v; v], carres, 'UniformOutput', false), 10, 'concatenate');
assert(isequal(s(4).values(:).', cellfun(@max, carres)), 'MinMax à une entrée');
assert(islogical(s(5).values) && isequal(s(5).valueDimensions.', [1 2 3 4 1 2]));
for t = instants
    n = numel(carres{t + 1});
    assert(isequal(s(5).values(t + 1, :), (1:5) == n), ...
           'un booléen n''a pas de NaN : il se complète de false');
end
assert(isequal(s(6).values(:).', [1 2 3 4 1 2]), 'Probe mesure la taille du moment');

% un entier garde son type, et se complète de zéros
m = add_block(base, 'datatypeconversion', 'c', 'OutDataTypeStr', 'int8');
m = add_block(m, 'sum', 's', 'Signs', '++');
m = add_block(m, 'outport', 'y');
m = relier(m, {'src', 'c'; 'c', 's/1'; 'c', 's/2'; 's', 'y'});
r = sim(m);
assert(isa(r.yout.signals.values, 'int8'));
assert(isequal(r.yout.signals.values(3, :), int8([2 8 18 0 0])));
assert(isequal(r.yout.signals.valueDimensions.', [1 2 3 4 1 2]));

% un bus dont un élément change de taille
m = add_block(base, 'constant', 'k', 'Value', [7 8]);
m = add_block(m, 'buscreator', 'bc', 'Inputs', 'a,b');
m = add_block(m, 'busselector', 'bs', 'OutputSignals', 'b,a');
m = add_block(m, 'outport', 'y');
m = add_block(m, 'outport', 'y2', 'Port', 2);
m = relier(m, {'src', 'bc/1'; 'k', 'bc/2'; 'bc', 'bs'; 'bs/1', 'y'; 'bs/2', 'y2'});
r = sim(m);
assert(isequal(r.yout.signals(1).values, repmat([7 8], 6, 1)), 'l''élément de taille fixe');
verifier(r.yout.signals(2), carres, 5, 'l''élément de taille variable');

% ... qu'une fonction ne lit pas, garderait-elle un état
for persistante = {'', 'persistent n\nif isempty(n), n = 0; end\n'}
    m1 = add_block(m, 'matlabfunction', 'lit', 'Script', ...
                   sprintf(['function y = lit(u)\n' persistante{1} 'y = numel(u);']));
    refuse(@() sim(add_line(m1, 'bc', 'lit')), 'base/lit');
end

% une matrice carrée : son inverse, ou elle-même en « * » matriciel
m = source('function y = f(t)\ny = 2 * eye(1 + mod(t, 2));', {'y', [3 3]});
for signe = '/*'
    m1 = add_block(m, 'product', 'p', 'Inputs', signe, 'Multiplication', 'Matrix(*)');
    m1 = add_block(m1, 'outport', 'y');
    r = sim(relier(m1, {'src', 'p'; 'p', 'y'}));
    v = 2^(1 - 2 * (signe == '/'));
    assert(isequal(r.yout.signals.valueDimensions(1:2, :), [1 1; 2 2]) && ...
           isequal(r.yout.signals.values(1:2, 1:2, 2), v * eye(2)), signe);
end

% un signal vide : pas de plus grand élément, et le bloc le dit
m = source('function y = f(t)\ny = (1:mod(t, 2))'';', {'y', [3 1]});
m = add_block(m, 'minmax', 'plus', 'Function', 'max', 'Inputs', 1);
refuse(@() sim(add_line(m, 'src', 'plus')), 'base/plus.*empty');

% une énumération se complète de son membre par défaut
dossier = tempname();
mkdir(dossier);
fid = fopen(fullfile(dossier, 'FeuVariable.m'), 'w');
fprintf(fid, '%s\n', 'classdef FeuVariable < Simulink.IntEnumType', '    enumeration', ...
        '        Rouge(1)', '        Vert(2)', '    end', 'end');
fclose(fid);
addpath(dossier);
m = add_block(base, 'constant', 'a', 'Value', FeuVariable.Vert);
m = add_block(m, 'constant', 'b', 'Value', [FeuVariable.Vert; FeuVariable.Rouge]);
m = add_block(m, 'switch', 's', 'Threshold', 2, 'AllowDiffInputSizes', 'on');
m = add_block(m, 'outport', 'y');
m = relier(m, {'a', 's/1'; 't', 's/2'; 'b', 's/3'; 's', 'y'});
r = sim(m);
assert(isequal(r.yout.signals.values, repmat([FeuVariable.Vert, FeuVariable.Rouge], 6, 1)) && ...
       isequal(r.yout.signals.valueDimensions.', [2 2 1 1 1 1]), 'énumération');
r = sim(set_param(m, 'SaveFormat', 'Dataset'));
assert(isequal(r.yout.getElement(1).Values.Data{1}, [FeuVariable.Vert; FeuVariable.Rouge]));
rmpath(dossier);
rmdir(dossier, 's');

% un intégrateur après une somme : le signal intégré est de taille fixe
m = add_block(base, 'sum', 's', 'Signs', '+');
m = add_block(m, 'integrator', 'I');
m = add_block(m, 'outport', 'x');
m = relier(m, {'src', 's'; 's', 'I'; 'I', 'x'});
cumul = [0, cumsum(cellfun(@sum, carres(1:5)))];
r = sim(set_param(m, 'Solver', 'ode4', 'FixedStep', 0.25));
assert(max(abs(r.yout.signals.values(1:4:end).' - cumul)) < 1e-12, 'pas fixe');
r = sim(set_param(m, 'Solver', 'ode45', 'MaxStep', 0.5));
[trouve, ou] = ismember(instants, r.tout);
assert(all(trouve) && max(abs(r.yout.signals.values(ou).' - cumul)) < 1e-9, 'pas variable');
% un modèle sans signal de taille variable, dont une source range ses
% instants : les blocs qui la suivent, plus nombreux qu'eux, calculent
m = add_block(new_system('dents'), 'repeatingsequence', 's', 'rep_seq_t', [0 1 2], ...
              'rep_seq_y', [0 3 0]);
avant = 's';
for q = 1:4
    m = add_block(m, 'gain', sprintf('g%d', q), 'Gain', 2);
    m = add_line(m, avant, sprintf('g%d', q));
    avant = sprintf('g%d', q);
end
m = add_line(add_block(m, 'outport', 'y'), avant, 'y');
r = sim(set_param(m, 'Solver', 'ode1', 'FixedStep', 1, 'StopTime', 3));
assert(isequal(r.yout.', [0 48 0 48]), 'après un Repeating Sequence');
disp('blocs qui la suivent : ok');

%% ------------------------------- 3. Les sous-systèmes conditionnels
% Activé, tailles relues à l'activation seulement : le retard du dedans
% prend la taille de l'entrée, et repart de sa condition initiale.
s = new_system('dedans');
s = add_block(s, 'inport', 'u');
s = add_block(s, 'enableport', 'En');
s = add_block(s, 'sum', 'som', 'Signs', '++');
s = add_block(s, 'delay', 'z', 'DelayLength', 1, 'InitialCondition', 0, 'SampleTime', -1);
s = add_block(s, 'outport', 'y', 'InitialOutput', []);
s = relier(s, {'u', 'som/1'; 'z', 'som/2'; 'som', 'z'; 'som', 'y'});
code = ['function [y, e] = f(t)\nif t < %d\n y = [1; 2; 3];\nelse\n y = [10; 20];\nend\n' ...
        'e = double(mod(t, 4) ~= 0);'];
m = source(sprintf(code, 4), {'y', [5 1]});
m = add_block(m, 'subsystem', 'S', 'Model', s);
m = add_block(m, 'outport', 'y');
m = relier(m, {'src/1', 'S/1'; 'src/2', 'S/Enable'; 'S', 'y'});
r = sim(set_param(m, 'StopTime', 8));
trois = [1; 2; 3];
deux = [10; 20];
% avant la première activation : la masse, à la taille maximale
verifier(r.yout.signals, {zeros(5, 1), trois, 2 * trois, 3 * trois, 3 * trois, ...
                          deux, 2 * deux, 3 * deux, 3 * deux}, 5, 'sous-système activé');
% vide à l'activation : le retard n'a rien à rendre, puis il repart
vide = source(['function [y, e] = f(t)\ny = zeros(0, 1);\nif t > 2\n y = [1; 2];\nend\n' ...
               'e = double(t ~= 2);'], {'y', [5 1]});
vide = add_block(vide, 'subsystem', 'S', 'Model', s);
vide = add_block(vide, 'outport', 'y');
vide = relier(vide, {'src/1', 'S/1'; 'src/2', 'S/Enable'; 'S', 'y'});
r = sim(vide);
rien = zeros(0, 1);
verifier(r.yout.signals, {rien, rien, rien, [1; 2], [2; 4], [3; 6]}, 5, 'vide à l''activation');
% la taille change pendant que le sous-système est actif : une erreur
refuse(@() sim(set_param(m, 'src', 'Script', sprintf(sprintf('%s', code), 3))), 'cond|S/En');
% relues à chaque pas : le retard ne sait pas suivre
refuse(@() sim(set_param(m, 'S/En', 'PropagateVarSize', 'During execution')), 'S/z');

% Relues à chaque pas, sans état : la sortie suit, et ce que valent la
% sortie initiale et la remise.
s = new_system('dedans');
s = add_block(s, 'inport', 'u');
s = add_block(s, 'enableport', 'En', 'PropagateVarSize', 'During execution');
s = add_block(s, 'gain', 'g', 'Gain', 2);
s = add_block(s, 'outport', 'y');
s = relier(s, {'u', 'g'; 'g', 'y'});
m = source(['function [y, e] = f(t)\ny = (1:mod(t, 4) + 1)'';\n' ...
            'e = double(mod(t, 5) > 1);'], {'y', [5 1]});
m = add_block(m, 'subsystem', 'S', 'Model', s);
m = add_block(m, 'outport', 'y');
m = relier(m, {'src/1', 'S/1'; 'src/2', 'S/Enable'; 'S', 'y'});
m = set_param(m, 'StopTime', 7);
double_ = @(n) 2 * (1:n).';
for cas = {{7, 7}, {[7 8], [7; 8]}, {[], zeros(0, 1)}}
    debut = cas{1}{2};
    m1 = set_param(m, 'S/y', 'InitialOutput', cas{1}{1});
    r = sim(set_param(m1, 'S/y', 'OutputWhenDisabled', 'held'));
    verifier(r.yout.signals, {debut, debut, double_(3), double_(4), double_(1), ...
                              double_(1), double_(1), double_(4)}, 5, 'sortie tenue');
    r = sim(set_param(m1, 'S/y', 'OutputWhenDisabled', 'reset'));
    verifier(r.yout.signals, {debut, debut, double_(3), double_(4), double_(1), ...
                              debut, debut, double_(4)}, 5, 'sortie remise');
end

% Remettable : les tailles relues quand le port Reset agit. En « level », il
% agit au pas 4, où son signal vaut 1, et au pas 5, où il retombe à zéro.
s = new_system('dedans');
s = add_block(s, 'inport', 'u');
s = add_block(s, 'resetport', 'R', 'ResetTriggerType', 'level', ...
              'PropagateVarSize', 'Only when resetting');
s = add_block(s, 'sum', 'som', 'Signs', '++');
s = add_block(s, 'delay', 'z', 'DelayLength', 2, 'InitialCondition', 100, 'SampleTime', -1);
s = add_block(s, 'outport', 'y');
s = relier(s, {'u', 'som/1'; 'z', 'som/2'; 'som', 'z'; 'som', 'y'});
m = source(['function [y, e] = f(t)\nif t < 4\n y = [1; 2; 3];\nelse\n y = [10; 20];\nend\n' ...
            'e = double(t == 4);'], {'y', [5 1]});
m = add_block(m, 'subsystem', 'S', 'Model', s);
m = add_block(m, 'outport', 'y');
m = relier(m, {'src/1', 'S/1'; 'src/2', 'S/Reset'; 'S', 'y'});
r = sim(set_param(m, 'StopTime', 7));
verifier(r.yout.signals, {100 + trois, 100 + trois, 100 + 2 * trois, 100 + 2 * trois, ...
                          100 + deux, 100 + deux, 100 + deux, 100 + 2 * deux}, 5, ...
         'sous-système remettable');

% If Action, repris au pas 3 après une pause au pas 2
base2 = source('function y = f(t)\ny = (1:2 + (t >= 3))'' * (1 + t);', {'y', [5 1]});
entree = @(t) (1:2 + (t >= 3)).' * (1 + t);
s = new_system('dedans');
s = add_block(s, 'inport', 'u');
s = add_block(s, 'actionport', 'A');
s = add_block(s, 'delay', 'z', 'DelayLength', 1, 'InitialCondition', 5, 'SampleTime', -1);
s = add_block(s, 'outport', 'y', 'InitialOutput', []);
s = relier(s, {'u', 'z'; 'z', 'y'});
m = add_block(base2, 'if', 'si', 'NumInputs', 1, 'IfExpression', 'u1 ~= 2', 'ShowElse', 'off');
m = add_block(m, 'subsystem', 'S', 'Model', s);
m = add_block(m, 'outport', 'y');
m = relier(m, {'t', 'si'; 'si/1', 'S/Ifaction'; 'src', 'S/1'; 'S', 'y'});
r = sim(m);
verifier(r.yout.signals, {[5; 5], entree(0), entree(0), [5; 5; 5], entree(3), entree(4)}, 5, ...
         'If Action');

% Appelé par fonction, tous les deux pas
s = new_system('dedans');
s = add_block(s, 'inport', 'u');
s = add_block(s, 'triggerport', 'T', 'TriggerType', 'function-call');
s = add_block(s, 'gain', 'g', 'Gain', 3);
s = add_block(s, 'outport', 'y', 'InitialOutput', []);
s = relier(s, {'u', 'g'; 'g', 'y'});
m = add_block(base2, 'functioncallgenerator', 'G', 'sample_time', 2);
m = add_block(m, 'subsystem', 'S', 'Model', s);
m = add_block(m, 'outport', 'y');
m = relier(m, {'G', 'S/Trigger'; 'src', 'S/1'; 'S', 'y'});
r = sim(m);
verifier(r.yout.signals, {3 * entree(0), 3 * entree(0), 3 * entree(2), 3 * entree(2), ...
                          3 * entree(4), 3 * entree(4)}, 5, 'appel de fonction');
refuse(@() sim(set_param(m, 'S/T', 'PropagateVarSize', 'Only when enabling')), 'S/T');

% Dans un For Iterator : la somme des éléments 1 à k, au dernier tour
s = new_system('dedans');
s = add_block(s, 'inport', 'u');
s = add_block(s, 'foriterator', 'F', 'IterationLimit', 3);
s = add_block(s, 'selector', 's', 'NumberOfDimensions', 1, 'InputPortWidth', 4, ...
              'IndexOptionArray', {'Starting and ending indices (port)'});
s = add_block(s, 'constant', 'un', 'Value', 1);
s = add_block(s, 'mux', 'bornes', 'Inputs', 2);
s = add_block(s, 'sum', 'som', 'Signs', '+');
s = add_block(s, 'outport', 'y');
s = relier(s, {'u', 's/1'; 'un', 'bornes/1'; 'F', 'bornes/2'; 'bornes', 's/2'; 's', 'som'; ...
               'som', 'y'});
m = new_system('itere');
m = add_block(m, 'constant', 'k', 'Value', [1 10 100 1000]);
m = add_block(m, 'subsystem', 'S', 'Model', s);
m = add_block(m, 'outport', 'y');
m = relier(m, {'k', 'S'; 'S', 'y'});
r = sim(set_param(regler(m), 'StopTime', 1));
assert(isequal(r.yout.signals.values(:).', [111 111]));
disp('sous-systèmes conditionnels : ok');

%% ------------------------------- 4. Relire et relever
m = add_block(base, 'outport', 'y');
m = add_line(m, 'src', 'y');
r = sim(m);
donnees = r.yout;
% From Workspace relit ce que SIM a relevé
f = new_system('relit');
f = add_block(f, 'fromworkspace', 'f', 'VariableName', 'donnees', 'Interpolate', 'off', ...
              'OutputAfterFinalValue', 'Holding final value', 'SampleTime', 1);
f = add_block(f, 'gain', 'g', 'Gain', 10);
f = add_block(f, 'outport', 'y');
f = relier(f, {'f', 'g'; 'g', 'y'});
r = sim(set_param(regler(f), 'StopTime', 7));
verifier(r.yout.signals, cellfun(@(v) 10 * v, carres([1:6 6 6]), 'UniformOutput', false), 5, ...
         'From Workspace, tenu après la fin');
% de même une entrée du modèle
e = new_system('externe');
e = add_block(e, 'inport', 'u', 'PortDimensions', 5, 'VarSizeSig', 'Yes', 'SampleTime', 1);
e = add_block(e, 'bias', 'plus', 'Bias', 1);
e = add_block(e, 'outport', 'y');
e = relier(e, {'u', 'plus'; 'plus', 'y'});
e = set_param(regler(e), 'LoadExternalInput', 'on', 'ExternalInput', 'donnees');
r = sim(e);
verifier(r.yout.signals, cellfun(@(v) v + 1, carres, 'UniformOutput', false), 5, ...
         'entrée externe');
% en Dataset, une timetable dont chaque instant est une cellule
r = sim(set_param(m, 'SaveFormat', 'Dataset'));
v = r.yout.getElement(1).Values;
assert(isa(v, 'timetable') && isequal(v.Data(:).', carres));
assert(isequal(seconds(v.Time(:)).', instants));
assert(isequal(r.yout.getElement(1).Values.Data{3}, carres{3}) && ...
       isequal(r.yout{1}.Values.Data{4}, carres{4}), 'lu d''une seule traite');
% en matrice, demandée : un refus
refuse(@() sim(set_param(m, 'SaveFormat', 'Array')), 'Array');
% le Scope et la décimation
m = add_block(m, 'scope', 'sc', 'DataLogging', 'on', 'DataLoggingVariableName', 'vues', ...
              'DataLoggingSaveFormat', 'StructureWithTime', ...
              'DataLoggingDecimateData', 'on', 'DataLoggingDecimation', '2');
m = add_line(m, 'src', 'sc');
r = sim(set_param(m, 'Decimation', 2));
verifier(r.yout.signals, carres(1:2:end), 5, 'décimation');
verifier(vues.signals, carres(1:2:end), 5, 'Scope');
% l'état de fonctionnement reprend au milieu
m = add_block(base, 'outport', 'y');
m = add_line(m, 'src', 'y');
r = sim(set_param(m, 'StopTime', 3, 'SaveFinalState', 'on', 'SaveOperatingPoint', 'on'));
etatFinal = r.xFinal;
r = sim(set_param(m, 'LoadInitialState', 'on', 'InitialState', 'etatFinal'));
verifier(r.yout.signals, carres(numel(carres) - numel(r.tout) + 1:end), 5, 'reprise');
% un modèle rangé dans un fichier, .m ou .slx, y garde ses tailles
s = new_system('dedans');
s = add_block(s, 'inport', 'u');
s = add_block(s, 'enableport', 'En', 'PropagateVarSize', 'During execution');
s = add_block(s, 'outport', 'y');
s = add_line(s, 'u', 'y');
m = add_block(base, 'constant', 'k', 'Value', fixe);
m = add_block(m, 'switch', 's', 'Threshold', 3, 'AllowDiffInputSizes', 'on');
m = add_block(m, 'subsystem', 'S', 'Model', s);
m = add_block(m, 'outport', 'y', 'VarSizeSig', 'Yes');
m = relier(m, {'src', 's/1'; 't', 's/2'; 'k', 's/3'; 's', 'S/1'; 't', 'S/Enable'; 'S', 'y'});
r = sim(m);
fichiers = {[tempname() '.m'], [tempname() '.slx']};
for q = 1:2
    save_system(m, fichiers{q});
    relu = load_system(fichiers{q});
    delete(fichiers{q});
    r2 = sim(relu);
    assert(isequaln(r2.yout.signals.values, r.yout.signals.values) && ...
           isequal(r2.yout.signals.valueDimensions, r.yout.signals.valueDimensions), fichiers{q});
    assert(strcmp(get_param(relu, 'S/En', 'PropagateVarSize'), 'During execution'));
end
disp('relire et relever : ok');

%% ------------------------------- 5. Une S-fonction de niveau 2
dossier = tempname();
mkdir(dossier);
fid = fopen(fullfile(dossier, 'ecartsVariables.m'), 'w');
fprintf(fid, '%s\n', 'function ecartsVariables(block)', ...
    '    block.NumInputPorts = 1;', '    block.NumOutputPorts = 1;', ...
    '    block.SetPreCompInpPortInfoToDynamic;', ...
    '    block.SetPreCompOutPortInfoToDynamic;', ...
    '    block.InputPort(1).DirectFeedthrough = true;', '    block.SampleTimes = [-1 0];', ...
    '    block.AddOutputDimsDependencyRules(1, 1, @regle);', ...
    '    block.RegBlockMethod(''SetInputPortDimensionsMode'', @mode);', ...
    '    block.RegBlockMethod(''Outputs'', @sortie);', 'end', ...
    'function mode(block, port, dm)', '    block.InputPort(port).DimensionsMode = dm;', ...
    '    block.OutputPort(1).DimensionsMode = dm;', 'end', ...
    'function regle(block, sortie, entree)', ...
    '    n = block.InputPort(entree).CurrentDimensions;', ...
    '    block.OutputPort(sortie).CurrentDimensions = max(n - 1, 0);', 'end', ...
    'function sortie(block)', ...
    '    block.OutputPort(1).Data = diff(block.InputPort(1).Data);', 'end');
fclose(fid);
fid = fopen(fullfile(dossier, 'tailleFixe.m'), 'w');
fprintf(fid, '%s\n', 'function tailleFixe(block)', ...
    '    block.NumInputPorts = 1;', '    block.NumOutputPorts = 1;', ...
    '    block.SetPreCompInpPortInfoToDynamic;', ...
    '    block.SetPreCompOutPortInfoToDynamic;', ...
    '    block.InputPort(1).DirectFeedthrough = true;', '    block.SampleTimes = [-1 0];', ...
    '    block.RegBlockMethod(''Outputs'', @sortie);', 'end', ...
    'function sortie(block)', ...
    '    block.OutputPort(1).Data = block.InputPort(1).Data;', 'end');
fclose(fid);
addpath(dossier);
m = add_block(base, 'msfunction', 'ms', 'FunctionName', 'ecartsVariables');
m = add_block(m, 'outport', 'y');
m = relier(m, {'src', 'ms'; 'ms', 'y'});
r = sim(m);
verifier(r.yout.signals, cellfun(@(v) reshape(diff(v), [], 1), carres, 'UniformOutput', false), ...
         5, 'S-fonction de niveau 2');
refuse(@() sim(set_param(m, 'ms', 'FunctionName', 'tailleFixe')), 'SetInputPortDimensionsMode');
rmpath(dossier);
rmdir(dossier, 's');
disp('S-fonction de niveau 2 : ok');

%% ------------------------------- 6. Ce qui se refuse, en nommant le bloc
for cas = {{'sign'}, {'saturation'}, {'terminator'}, {'zoh'}, {'memory'}, {'integrator'}, ...
           {'mux', 'Inputs', 1}, {'delay'}, {'merge', 'Inputs', 1}}
    m = add_block(base, cas{1}{1}, 'bloc', cas{1}{2:end});
    m = add_line(m, 'src', 'bloc');
    refuse(@() sim(m), 'base/bloc');
end
% deux tailles qui ne vont pas ensemble, à la compilation puis en marche
for taille = [3 5]
    m = add_block(base, 'constant', 'k', 'Value', (1:taille).');
    m = add_block(m, 'sum', 'bloc', 'Signs', '++');
    m = relier(m, {'src', 'bloc/1'; 'k', 'bloc/2'});
    refuse(@() sim(m), 'base/bloc');
end
% une sortie déclarée de taille fixe, une taille au-delà de la plus grande
m = add_block(base, 'outport', 'y', 'VarSizeSig', 'No');
refuse(@() sim(add_line(m, 'src', 'y')), 'VarSizeSig');
refuse(@() sim(set_param(base, 'src', 'Script', ...
                         sprintf('function y = f(t)\ny = ones(2 * t + 1, 1);'))), 'base/src');
% un signal continu ne peut changer de taille
m = new_system('continu');
m = add_block(m, 'clock', 'h');
m = add_block(m, 'constant', 'a', 'Value', [1 2]);
m = add_block(m, 'constant', 'b', 'Value', [1 2 3]);
m = add_block(m, 'switch', 's', 'Threshold', 2, 'AllowDiffInputSizes', 'on');
m = relier(m, {'a', 's/1'; 'h', 's/2'; 'b', 's/3'});
refuse(@() sim(regler(m)), 'discrete sample time');
disp('refus : ok');

disp('taille variable : tout est bon');

%% ------------------------------- Aides
% Un modèle à horloge discrète et MATLAB Function dont CODE est le texte.
function m = source(code, variables)
    m = new_system('base');
    m = add_block(m, 'digitalclock', 't', 'SampleTime', 1);
    m = add_block(m, 'matlabfunction', 'src', 'Script', sprintf(code), ...
                  'VariableSizeOutputs', variables);
    m = add_line(m, 't', 'src');
    m = regler(m);
end

function m = regler(m)
    m = set_param(m, 'Solver', 'FixedStepDiscrete', 'FixedStep', 1, 'StopTime', 5, ...
                  'SaveFormat', 'StructureWithTime');
end

% Les liens {de, vers} l'un après l'autre.
function m = relier(m, liens)
    for q = 1:size(liens, 1)
        m = add_line(m, liens{q, 1}, liens{q, 2});
    end
end

% S, un signal relevé, vaut ATTENDU{k} au k-ième instant, complété de NaN.
function verifier(s, attendu, largeur, quoi)
    n = numel(attendu);
    tableau = NaN(n, largeur);
    tailles = zeros(n, 1);
    for q = 1:n
        v = attendu{q};
        tailles(q) = numel(v);
        tableau(q, 1:numel(v)) = v(:).';
    end
    assert(isequaln(s.values, tableau), [quoi ' : les valeurs']);
    assert(isequal(s.valueDimensions(:, 1), tailles), [quoi ' : les tailles']);
end

% ACTION échoue, par un message qui contient MOTIF.
function refuse(action, motif)
    try
        action();
    catch err
        assert(~isempty(regexp(err.message, motif, 'once')), ...
               sprintf('message inattendu : %s', err.message));
        return
    end
    error('refus attendu : %s', motif);
end
