% test_point_fonctionnement.m — points de fonctionnement d'un modele :
% operpoint, operspec, findop, linearize autour d'un point, structures d'etat.
%
% Pages suivies : operpoint, operspec, findop, findopOptions, addoutputspec,
% initopspec, getxu, setxu, getstatestruct, getinputstruct, linearize,
% linearizeOptions de Simulink Control Design. Les modeles sont ceux de leurs
% exemples : la cuve (A = 20, a = 2, b = 5) et la bille magnetique (R = 2,
% L = 0.02, m = 0.1, g = 9.81).
disp('--- points de fonctionnement ---');
bdclose('all');
muet = findopOptions('DisplayReport', 'off');

%% ------------------------------------------------------------ la cuve
creerCuve();
op = operpoint('watertank');
assert(isa(op, 'opcond.OperatingPoint') && strcmp(op.Model, 'watertank') && op.Time == 0);
assert(isequal({op.States.Block}, {'watertank/PID Controller/Integrator', ...
                                   'watertank/Water-Tank System/H'}));
assert(isequal([op.States.x], [0 1]) && isequal(getxu(op), [0; 1]) && isempty(op.Inputs));
texte = evalc('op');
assert(contains(texte, 'Operating point for the Model watertank.') && ...
       contains(texte, '(2.) watertank/Water-Tank System/H'));
spec = operspec('watertank');
assert(isequal([spec.States.Known], [false false]) && ...
       isequal([spec.States.SteadyState], [true true]) && ...
       isequal([spec.States.Min], [-Inf 0]) && isequal([spec.States.dxMax], [Inf Inf]));

% L'equilibre au niveau 10 : b*V/A = a*sqrt(H)/A, V = 2*sqrt(10)/5.
spec.States(2).Known = 1;
spec.States(2).x = 10;
[op, rapport] = findop('watertank', spec, muet);
assert(abs(op.States(1).x - 2 * sqrt(10) / 5) < 1e-8 && op.States(2).x == 10);
assert(strcmp(rapport.TerminationString, ...
              'Operating point search completed successfully using optimization.'));
assert(all(abs([rapport.States.dx]) < 1e-8) && rapport.OptimizationOutput.constrviolation < 1e-8);
% Les autres algorithmes trouvent le meme point.
for genre = {'graddescent', 'graddescent-proj', 'lsqnonlin', 'lsqnonlin-proj', 'simplex'}
    un = findop('watertank', spec, findopOptions('OptimizerType', genre{1}, ...
                                                 'DisplayReport', 'off'));
    assert(norm(getxu(un) - [2 * sqrt(10) / 5; 10]) < 1e-3, genre{1});
end
% Le rapport s'affiche, meme avec un point-virgule.
texte = evalc('findop(''watertank'', spec);');
assert(contains(texte, 'Operating point search report') && ...
       contains(texte, 'completed successfully'));

% Des instants : la simulation s'y arrete.
instants = findop('watertank', [0 10 20]);
assert(isequal(size(instants), [3 1]) && isequal([instants.Time], [0 10 20]));
assert(isequal(getxu(instants(1)), [0; 1]));
r = sim('watertank', 'StopTime', '10', 'SaveState', 'on', 'SaveFormat', 'Array');
assert(norm(sort(getxu(instants(2))) - sort(r.xout(end, :).')) < 1e-6);
depart = initopspec(operspec('watertank'), instants(3));
assert(isequal([depart.States.x], [instants(3).States.x]));

% La cuve seule, autour de H : A = -a/(2*A*sqrt(H)), B = b/A.
points(1) = linio('watertank/PID Controller', 1, 'openinput');
points(2) = linio('watertank/Water-Tank System', 1, 'openoutput');
[s, ou] = linearize('watertank', points, op);
assert(abs(s.A + 0.05 / sqrt(10)) < 1e-7 && abs(s.B * s.C - 0.25) < 1e-7 && s.D == 0);
assert(isequal(getxu(ou), getxu(op)) && isequal(s.StateName, {'H'}));
% Les arguments dans un autre ordre ; discretisee a 0.1 s ; a un instant.
z = linearize('watertank', op, points, linearizeOptions('SampleTime', 0.1));
assert(z.Ts == 0.1 && abs(z.A - exp(0.1 * s.A)) < 1e-8);
[s, ou, infos] = linearize('watertank', points, 5, linearizeOptions('StoreOffsets', 'struct'));
assert(ou.Time == 5 && abs(s.A + 0.05 / sqrt(ou.States(2).x)) < 1e-6);
assert(abs(infos.Offsets.x - ou.States(2).x) < 1e-12);
% Tous les etats, meme ceux qui ne servent pas ; un bloc isole.
s = linearize('watertank', points, linearizeOptions('BlockReduction', 'off'));
assert(isequal(size(s.A), [2 2]));
s = linearize('watertank', 'watertank/Water-Tank System/a', op);
assert(abs(s.D - 0.05 / sqrt(10)) < 1e-6 && isempty(s.A));
assert(strcmp(refus(@() linearize('watertank', points, [1 2])), ...
              'Simulink:Linearize:ModelArrayUnsupported'));
assert(strcmp(refus(@() linearize('watertank', 'watertank/absent')), ...
              'Simulink:Commands:InvSimulinkObjectName'));
clear points
bdclose('all');
fprintf('cuve : ok\n');

%% ------------------------------------------------------ la bille magnetique
creerBille();
spec = operspec('magball');
k = find(contains({spec.States.Block}, 'height'));
spec.States(k).Known = true;
spec.States(k).x = 0.05;
op = findop('magball', spec, muet);
courant = op.States(contains({op.States.Block}, 'Current')).x;
integrale = op.States(contains({op.States.Block}, 'Controller/Integrator')).x;
assert(abs(courant - sqrt(9.81 * 0.1 * 0.05 / 1e-3)) < 1e-6 && abs(integrale - 2 * courant) < 1e-6);
P = linearize('magball', 'magball/Magnetic Ball Plant', op);
% i' = (V - R*i)/L, h'' = 9.81 - i^2/(100*h) : gain et poles.
assert(abs(dcgain(P) - (2 * courant / 5 / 2) / (courant ^ 2 / (100 * 0.05 ^ 2)) ) < 1e-4);
poles = sort(real(eig(P.A)));
assert(norm(poles - sort([-100; sqrt(9.81 / 0.05); -sqrt(9.81 / 0.05)])) < 1e-3);
% Un seul etat nomme passe devant, les deux autres suivent.
autre = linearize('magball', 'magball/Magnetic Ball Plant', op, 'StateOrder', {'height'});
assert(strcmp(autre.StateName{1}, 'height') && numel(autre.StateName) == 3 && ...
       norm(sort(real(eig(autre.A))) - poles) < 1e-6);
C = linearize('magball', 'magball/Controller', op);
assert(abs(C.D + 200) < 1e-8 && abs(C.B * C.C + 50) < 1e-8 && C.A == 0);
bdclose('all');
fprintf('bille magnetique : ok\n');

%% ------------------------------------------- parametres, bornes, criteres
creerRetour();
gain107 = 3;
s = linearize('par', struct('Name', 'gain107', 'Value', 7));
assert(abs(s.A + 7) < 1e-8 && gain107 == 3, 'le parametre varie, puis reprend sa valeur');
spec = operspec('par');
spec.Inputs(1).Known = 1;
spec.Inputs(1).u = 6;
grille = struct('Name', 'gain107', 'Value', [1 2 3; 4 5 6]);
op = findop('par', spec, grille, muet);
assert(isequal(size(op), [2 3]) && gain107 == 3);
assert(norm(reshape(arrayfun(@(o) o.States(1).x, op), 2, 3) - 6 ./ grille.Value) < 1e-8);
assert(strcmp(refus(@() findop('par', spec, struct('Name', 'absente', 'Value', 1), muet)), ...
              'Simulink:Linearize:InvalidParameterVariation'));
% Une sortie imposee ; une borne qui l'empeche.
spec = operspec('par');
spec.Outputs(1).Known = 1;
spec.Outputs(1).y = 2;
op = findop('par', spec, muet);
assert(abs(op.Inputs(1).u - 6) < 1e-8);
spec.Inputs(1).Max = 3;
[op, rapport] = findop('par', spec, muet);
assert(op.Inputs(1).u <= 3 && startsWith(rapport.TerminationString, 'Could not find a solution'));
% La tolerance demandee, meme quand une structure de reglages porte aussi TolFun.
large = findopOptions('DisplayReport', 'off', 'OptimizationOptions', ...
                      optimoptions('fmincon', 'ConstraintTolerance', 10));
[~, rapport] = findop('par', spec, large);
assert(endsWith(rapport.TerminationString, 'optimization.') && ...
       ~startsWith(rapport.TerminationString, 'Could not'));
% Un nom mal forme ne laisse pas les autres parametres changes.
essais = [struct('Name', 'gain107', 'Value', 7), struct('Name', 'gain107(', 'Value', 2)];
assert(~isempty(refus(@() linearize('par', essais))) && gain107 == 3);
% Un cout, une contrainte, la sortie d'un bloc du dedans.
spec = operspec('par');
spec.CustomObjFcn = @(x, u, y) (u - 5) ^ 2;
[op, rapport] = findop('par', spec, muet);
assert(norm([getxu(op); op.Inputs(1).u] - [5 / 3; 5]) < 1e-5 && rapport.CustomObj < 1e-9);
spec = operspec('par');
spec.CustomConstrFcn = @(x, u, y) deal([], x - 4);
[op, rapport] = findop('par', spec, muet);
assert(norm([getxu(op); op.Inputs(1).u] - [4; 12]) < 1e-7 && ...
       abs(rapport.CustomEqualityConstr) < 1e-8);
% La premiere recherche cale (derivee nulle en 0) ; le cout en sort, meme si
% la solution coute plus que ce point-la.
spec = operspec('par');
spec.CustomObjFcn = @(x, u, y) (x + 0.1) ^ 2;
spec.CustomConstrFcn = @(x, u, y) deal([], x ^ 2 - 4);
[op, rapport] = findop('par', spec, muet);
assert(abs(getxu(op) + 2) < 1e-6 && startsWith(rapport.TerminationString, 'Operating point'));
spec = addoutputspec(operspec('par'), 'par/k', 1);
assert(numel(spec.Outputs) == 2 && strcmp(spec.Outputs(2).Block, 'par/k'));
spec.Outputs(2).Known = true;
spec.Outputs(2).y = 9;
op = findop('par', spec, muet);
assert(norm([getxu(op); op.Inputs(1).u] - [3; 9]) < 1e-8);
% Le modele change : le point ne lui va plus, UPDATE le met a jour.
ancien = operpoint('par');
add_block('built-in/Integrator', 'par/z');
add_line('par', 'u/1', 'z/1');
assert(~isempty(refus(@() linearize('par', ancien))));
update(ancien);
assert(numel(ancien.States) == 2);
% L'etat neuf vient a la fin du point, a sa place dans la specification : les
% valeurs se retrouvent par le nom.
add_block('built-in/Integrator', 'par/a');
add_line('par', 'u/1', 'a/1');
update(ancien);
ancien.States(strcmp({ancien.States.Block}, 'par/x')).x = 5;
depart = initopspec(operspec('par'), ancien);
assert(depart.States(strcmp({depart.States.Block}, 'par/x')).x == 5 && ...
       depart.States(strcmp({depart.States.Block}, 'par/a')).x == 0);
s = linearize('par', linearizeOptions('BlockReduction', 'off'), 'StateOrder', {'x'});
assert(strcmp(s.StateName{1}, 'x') && isequal(sort(s.StateName), {'a'; 'x'; 'z'}));
delete_line('par', 'u/1', 'a/1');
delete_block('par/a');
delete_line('par', 'u/1', 'z/1');
delete_block('par/z');

% Les structures d'etat et d'entree, que SIM reprend.
[x, u, xs] = getxu(op);
assert(x == op.States(1).x && u == op.Inputs(1).u && isstruct(xs));
etats = getstatestruct(op);
entrees = getinputstruct(op);
assert(isequal(fieldnames(etats).', {'time', 'signals'}) && ...
       strcmp(etats.signals(1).blockName, 'par/x') && etats.signals(1).values == x);
set_param('par', 'LoadInitialState', 'on', 'InitialState', 'etats', ...
          'LoadExternalInput', 'on', 'ExternalInput', 'entrees', 'StopTime', '1');
r = sim('par');
y = r.yout{1}.Values.Data;
assert(all(abs(y - 3) < 1e-9), 'parti de l''equilibre, il y reste');
neuf = setxu(operpoint('par'), [8], 2);
assert(neuf.States(1).x == 8 && neuf.Inputs(1).u == 2);
bdclose('all');
fprintf('parametres, bornes et criteres : ok\n');

%% ------------------------------------------- noms d'etats, ordre, discret
new_system('pend');
add_block('built-in/Constant', 'pend/tau', 'Value', '0');
add_block('built-in/Mux', 'pend/m', 'Inputs', '3');
add_block('simulink/User-Defined Functions/Fcn', 'pend/f', 'Expr', 'u(1)-0.1*u(2)-sin(u(3))');
add_block('built-in/Integrator', 'pend/omega', 'InitialCondition', '0');
add_block('built-in/Integrator', 'pend/theta', 'InitialCondition', 'pi/4');
add_line('pend', {'tau/1', 'omega/1', 'theta/1', 'm/1', 'f/1', 'omega/1'}, ...
         {'m/1', 'm/2', 'm/3', 'f/1', 'omega/1', 'theta/1'});
points = [linio('pend/tau', 1, 'input'); linio('pend/theta', 1, 'output')];
s = linearize('pend', points, 'StateOrder', {'theta', 'omega'});
assert(isequal(s.StateName, {'theta'; 'omega'}));
assert(norm(s.A - [0 1; -cos(pi / 4) -0.1]) < 1e-7 && norm(s.B - [0; 1]) < 1e-8);
% Un etat nomme, l'autre non : la structure d'etat les distingue.
new_system('deux');
add_block('simulink/Continuous/Integrator, Second-Order', 'deux/i', 'ICX', '2', 'ICDXDT', '0', ...
          'StateNameX', 'pos');
add_block('built-in/Constant', 'deux/zero', 'Value', '0');
add_block('built-in/Outport', 'deux/y');
add_line('deux', {'zero/1', 'i/1'}, {'i/1', 'y/1'});
etats = getstatestruct(operpoint('deux'));
r = sim('deux', 'LoadInitialState', 'on', 'InitialState', 'etats', 'StopTime', '1');
assert(all(abs(r.yout{1}.Values.Data - 2) < 1e-9));
bdclose('all');
new_system('dis');
add_block('built-in/Inport', 'dis/u');
add_block('simulink/Discrete/Unit Delay', 'dis/r', 'SampleTime', '0.5', 'StateName', 'memoire');
add_block('built-in/Outport', 'dis/y');
add_line('dis', {'u/1', 'r/1'}, {'r/1', 'y/1'});
op = operpoint('dis');
assert(strcmp(op.States(1).StateName, 'memoire'));
s = linearize('dis');
assert(s.Ts == 0.5 && s.A == 0 && abs(s.B * s.C - 1) < 1e-12);
bdclose('all');
fprintf('noms et ordre des etats : ok\n');

disp('points de fonctionnement : toutes les verifications passent');

function identifiant = refus(f)
    identifiant = '';
    try
        f();
    catch err
        identifiant = err.identifier;
    end
end

function creerCuve()
    new_system('watertank');
    add_block('built-in/Constant', 'watertank/Desired', 'Value', '10');
    add_block('built-in/Sum', 'watertank/Sum', 'Inputs', '+-');
    p = 'watertank/PID Controller';
    add_block('built-in/Subsystem', p);
    add_block('built-in/Inport', [p '/e']);
    add_block('built-in/Outport', [p '/v']);
    add_block('built-in/Gain', [p '/Kp'], 'Gain', '1.6');
    add_block('built-in/Gain', [p '/Ki'], 'Gain', '0.3');
    add_block('built-in/Integrator', [p '/Integrator']);
    add_block('built-in/Sum', [p '/s'], 'Inputs', '++');
    add_line(p, {'e/1', 'Kp/1', 'e/1', 'Ki/1', 'Integrator/1', 's/1'}, ...
             {'Kp/1', 's/1', 'Ki/1', 'Integrator/1', 's/2', 'v/1'});
    w = 'watertank/Water-Tank System';
    add_block('built-in/Subsystem', w);
    add_block('built-in/Inport', [w '/V']);
    add_block('built-in/Outport', [w '/h']);
    add_block('built-in/Gain', [w '/b'], 'Gain', '5/20');
    add_block('built-in/Integrator', [w '/H'], 'InitialCondition', '1', ...
              'LimitOutput', 'on', 'LowerSaturationLimit', '0');
    add_block('simulink/User-Defined Functions/Fcn', [w '/a'], 'Expr', '2/20*sqrt(u)');
    add_block('built-in/Sum', [w '/s'], 'Inputs', '+-');
    add_line(w, {'V/1', 'b/1', 'H/1', 'a/1', 's/1', 'H/1'}, ...
             {'b/1', 's/1', 'a/1', 's/2', 'H/1', 'h/1'});
    add_line('watertank', {'Desired/1', 'Sum/1', 'PID Controller/1', 'Water-Tank System/1'}, ...
             {'Sum/1', 'PID Controller/1', 'Water-Tank System/1', 'Sum/2'});
end

function creerBille()
    new_system('magball');
    add_block('built-in/Constant', 'magball/Desired Height', 'Value', '0.05');
    add_block('built-in/Sum', 'magball/Sum', 'Inputs', '+-');
    c = 'magball/Controller';
    add_block('built-in/Subsystem', c);
    add_block('built-in/Inport', [c '/e']);
    add_block('built-in/Outport', [c '/v']);
    add_block('built-in/Gain', [c '/Ki'], 'Gain', '-50');
    add_block('built-in/Gain', [c '/Kp'], 'Gain', '-200');
    add_block('built-in/Integrator', [c '/Integrator'], 'InitialCondition', '14');
    add_block('built-in/Sum', [c '/s'], 'Inputs', '++');
    add_line(c, {'e/1', 'Ki/1', 'Integrator/1', 'e/1', 'Kp/1', 's/1'}, ...
             {'Ki/1', 'Integrator/1', 's/1', 'Kp/1', 's/2', 'v/1'});
    p = 'magball/Magnetic Ball Plant';
    fonction = 'simulink/User-Defined Functions/Fcn';
    add_block('built-in/Subsystem', p);
    add_block('built-in/Inport', [p '/V']);
    add_block('built-in/Outport', [p '/h']);
    add_block('built-in/Integrator', [p '/Current'], 'InitialCondition', '7');
    add_block('built-in/Integrator', [p '/dhdt']);
    add_block('built-in/Integrator', [p '/height'], 'InitialCondition', '0.05');
    add_block('built-in/Mux', [p '/m'], 'Inputs', '2');
    add_block(fonction, [p '/a'], 'Expr', '9.81 - 0.001*u(1)^2/(0.1*u(2))');
    add_block('built-in/Mux', [p '/n'], 'Inputs', '2');
    add_block(fonction, [p '/di'], 'Expr', '(u(1)-2*u(2))/0.02');
    add_line(p, {'V/1', 'Current/1', 'n/1', 'di/1', 'Current/1', 'height/1', 'm/1', 'a/1', ...
                 'dhdt/1', 'height/1'}, ...
             {'n/1', 'n/2', 'di/1', 'Current/1', 'm/1', 'm/2', 'a/1', 'dhdt/1', 'height/1', 'h/1'});
    add_line('magball', {'Desired Height/1', 'Sum/1', 'Controller/1', 'Magnetic Ball Plant/1'}, ...
             {'Sum/1', 'Controller/1', 'Magnetic Ball Plant/1', 'Sum/2'});
end

% x' = u - gain107*x, y = x
function creerRetour()
    new_system('par');
    add_block('built-in/Inport', 'par/u');
    add_block('built-in/Gain', 'par/k', 'Gain', 'gain107');
    add_block('built-in/Integrator', 'par/x');
    add_block('built-in/Sum', 'par/s', 'Inputs', '+-');
    add_block('built-in/Outport', 'par/y');
    add_line('par', {'u/1', 's/1', 'x/1', 'k/1', 'x/1'}, {'s/1', 'x/1', 'k/1', 's/2', 'y/1'});
end
