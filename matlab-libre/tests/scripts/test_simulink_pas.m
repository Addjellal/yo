% La boucle du solveur se fait en C++ (MATLIBRE_SL_NATIF, SimulinkPas.cpp)
% tant que tous les blocs du modèle y sont : des pas entiers, dont celui qui
% bute se refait dans le simulateur. Les deux chemins rendent les mêmes
% instants, les mêmes signaux et les mêmes états au bit près, et les mêmes
% messages : chaque modèle se simule par l'un, puis par l'autre.
fixes = {'ode1', 'ode2', 'ode3', 'ode4', 'ode5', 'ode8'};
variables = {'ode45', 'ode23'};

% --- des états continus : une boucle, des largeurs, une représentation d'état
m = new_system('continus');
m = add_block(m, 'sine', 's', 'Frequency', [3; 1; 2]);
m = add_block(m, 'sum', 'e', 'Signs', '+-');
m = add_block(m, 'gain', 'g', 'Gain', [0.5; -1; 2]);
m = add_block(m, 'integrator', 'x', 'InitialCondition', [0.1; 0; -3]);
m = add_block(m, 'statespace', 'ss', 'A', [-1 2; 0 -3], 'B', [1 0 1; 0 1 1], ...
              'C', [1 1; 2 0], 'D', zeros(2, 3));
m = add_block(m, 'outport', 'y');
m = brancher(m, {'s', 'e/1'; 'x', 'g'; 'g', 'e/2'; 'e', 'x'; 'x', 'ss'; 'ss', 'y'});
comparer(m, [fixes variables], 3, struct(), 0.8);

% --- un seul état : le produit des pentes y est celui de deux nombres
m = new_system('scalaire');
m = add_block(m, 'step', 'u', 'Time', 0.3);
m = add_block(m, 'transferfcn', 'g', 'Numerator', 2, 'Denominator', [0.4 1]);
m = add_block(m, 'outport', 'y');
m = brancher(m, {'u', 'g'; 'g', 'y'});
comparer(m, [fixes variables], 2, struct(), 0.8);

% --- des bornes que l'état atteint et quitte, et un état qui s'enroule
m = new_system('bornes');
m = add_block(m, 'sine', 's', 'Frequency', 4);
m = add_block(m, 'gain', 'g', 'Gain', [2; -3]);
m = add_block(m, 'integrator', 'x', 'LimitOutput', 'on', 'UpperSaturationLimit', 0.4, ...
              'LowerSaturationLimit', [-0.2; -0.5]);
m = add_block(m, 'constant', 'c', 'Value', 5);
m = add_block(m, 'integrator', 'tour', 'WrapState', 'on', 'WrappedStateUpperValue', pi, ...
              'WrappedStateLowerValue', -pi);
m = add_block(m, 'outport', 'y');
m = add_block(m, 'outport', 'a');
m = brancher(m, {'s', 'g'; 'g', 'x'; 'x', 'y'; 'c', 'tour'; 'tour', 'a'});
comparer(m, [fixes variables], 5, struct(), 0.5);

% --- des sources qui cassent, et des seuils de toutes les sortes
m = new_system('seuils');
m = add_block(m, 'sine', 's', 'Frequency', 5, 'Amplitude', 2);
m = add_block(m, 'integrator', 'x');
m = add_block(m, 'outport', 'o0');
m = brancher(m, {'s', 'x'; 'x', 'o0'});
seuils = {'relay', {}; 'saturation', {}; 'deadzone', {}; 'abs', {}; 'sign', {}; ...
          'hitcrossing', {'HitCrossingOffset', 0.3}; 'backlash', {'BacklashWidth', 0.2}; ...
          'comparetoconstant', {'const', 0.7}; 'comparetozero', {}; 'coulombfriction', {}};
for q = 1:size(seuils, 1)
    bloc = sprintf('b%d', q);
    sortie = sprintf('o%d', q);
    m = add_block(m, seuils{q, 1}, bloc, seuils{q, 2}{:});
    m = add_block(m, 'outport', sortie);
    m = brancher(m, {'s', bloc; bloc, sortie});
end
deux = {'relational', {}; 'minmax', {}; 'switch', {'Threshold', 0.2}};
for q = 1:size(deux, 1)
    bloc = sprintf('d%d', q);
    m = add_block(m, deux{q, 1}, bloc, deux{q, 2}{:});
    m = add_block(m, 'outport', ['p' bloc]);
    m = brancher(m, {'s', [bloc '/1']; 'x', [bloc '/2']; bloc, ['p' bloc]});
    if q == 3
        m = brancher(m, {'x', [bloc '/3']});
    end
end
comparer(m, [{'ode4'} variables], 2, struct(), 0.5);

m = new_system('sources');
m = add_block(m, 'pulsegenerator', 'p', 'Period', [0.5; 0.3], 'PulseWidth', 30, ...
              'PhaseDelay', 0.1);
m = add_block(m, 'signalgenerator', 'c', 'WaveForm', 'square', 'Frequency', 7);
m = add_block(m, 'signalgenerator', 'd', 'WaveForm', 'sawtooth', 'Frequency', 9);
m = add_block(m, 'ramp', 'r', 'Start', 0.45);
m = add_block(m, 'sum', 'e', 'Signs', '++++');
m = add_block(m, 'integrator', 'x');
m = add_block(m, 'outport', 'y');
m = brancher(m, {'p', 'e/1'; 'c', 'e/2'; 'd', 'e/3'; 'r', 'e/4'; 'e', 'x'; 'x', 'y'});
comparer(m, [{'ode4'} variables], 2, struct(), 0.5);

% --- des cadences mêlées, des sous-systèmes validés dont la sortie se tient
% ou revient, des tirages, un retard
m = new_system('hybride');
m = add_block(m, 'sine', 's', 'Frequency', 4);
for cas = {'held', 'reset'}
    d = new_system('dedans');
    d = add_block(d, 'inport', 'u');
    d = add_block(d, 'enableport', 'Enable');
    d = add_block(d, 'integrator', 'x');
    d = add_block(d, 'delay', 'd', 'SampleTime', 0.2);
    d = add_block(d, 'sum', 'somme', 'Signs', '++');
    d = add_block(d, 'outport', 'y', 'OutputWhenDisabled', cas{1}, 'InitialOutput', 7);
    d = brancher(d, {'u', 'x'; 'u', 'd'; 'x', 'somme/1'; 'd', 'somme/2'; 'somme', 'y'});
    m = add_block(m, 'subsystem', cas{1}, 'Model', d);
    m = add_block(m, 'outport', ['y' cas{1}]);
    m = brancher(m, {'s', [cas{1} '/1']; 's', [cas{1} '/Enable']; cas{1}, ['y' cas{1}]});
end
m = add_block(m, 'zoh', 'z', 'SampleTime', 0.3);
m = add_block(m, 'randomnumber', 'bruit', 'Seed', 3, 'SampleTime', 0.1);
m = add_block(m, 'sum', 'fin', 'Signs', '+-');
m = add_block(m, 'outport', 'y');
m = brancher(m, {'s', 'z'; 'z', 'fin/1'; 'bruit', 'fin/2'; 'fin', 'y'});
comparer(m, [fixes variables], 4, struct(), 0.5);

% --- des boucles algébriques : deux inconnues liées, et un sinus dans la boucle
m = set_param(new_system('algebrique'), 'AlgebraicLoopMsg', 'none');
m = add_block(m, 'sine', 's', 'Frequency', [3; 2]);
m = add_block(m, 'sum', 'e', 'Signs', '+-');
m = add_block(m, 'gain', 'g', 'Gain', [0.5 0.3; -0.2 0.8], 'Multiplication', 'Matrix(K*u)');
m = add_block(m, 'integrator', 'x');
m = add_block(m, 'sum', 'f', 'Signs', '++');
m = add_block(m, 'trigonometry', 'sinus', 'Operator', 'sin');
m = add_block(m, 'gain', 'h', 'Gain', 0.4);
m = add_block(m, 'outport', 'y');
m = add_block(m, 'outport', 'z');
m = brancher(m, {'s', 'e/1'; 'g', 'e/2'; 'e', 'g'; 'e', 'x'; 'x', 'y'; ...
                 'x', 'f/1'; 'h', 'f/2'; 'f', 'sinus'; 'sinus', 'h'; 'f', 'z'});
comparer(m, [{'ode1', 'ode4'} variables], 2, struct(), 0.8);
r = sim(m, 'StopTime', 1, 'Solver', 'ode4', 'FixedStep', 0.05);
assert(max(max(abs(r.yout(:, 3:4) - 0.4 * sin(r.yout(:, 3:4)) - r.yout(:, 1:2)))) < 1e-9, ...
       'z = x + 0,4 sin z');
m = set_param(m, 'g', 'Gain', -eye(2));   % un gain de boucle de un
id = comparer(m, {'ode4', 'ode45'}, 2, struct(), 0);
assert(all(strcmp(id, 'Simulink:Engine:AlgLoopSingular')), id{1});

% --- rien que des états discrets
m = new_system('discret');
m = add_block(m, 'discretetransferfcn', 'g', 'Numerator', [1 0.5], ...
              'Denominator', [1 -0.4 0.1], 'SampleTime', 0.1);
m = add_block(m, 'pulsegenerator', 'u', 'Period', 0.7, 'PulseWidth', 50);
m = add_block(m, 'discreteintegrator', 'x', 'SampleTime', 0.2);
m = add_block(m, 'outport', 'y');
m = brancher(m, {'u', 'g'; 'g', 'x'; 'x', 'y'});
comparer(m, {'fixedstepdiscrete', 'variablestepdiscrete'}, 6, struct(), 0.5);

% --- les instants relevés : Refine, et des instants imposés, seuls ou avec les pas
m = new_system('affine');
m = add_block(m, 'sine', 's', 'Frequency', 3);
m = add_block(m, 'saturation', 'b', 'UpperLimit', 0.6);
m = add_block(m, 'integrator', 'x', 'LimitOutput', 'on', 'UpperSaturationLimit', 0.3, ...
              'LowerSaturationLimit', -1);
m = add_block(m, 'outport', 'y');
m = brancher(m, {'s', 'b'; 'b', 'x'; 'x', 'y'});
for reglages = {struct('Refine', 4), ...
                struct('OutputOption', 'SpecifiedOutputTimes', 'OutputTimes', 0:0.37:3), ...
                struct('OutputOption', 'AdditionalOutputTimes', 'OutputTimes', 0:0.37:3)}
    comparer(m, variables, 3, reglages{1}, 0.1);
end
% les réglages du pas et de la tolérance
comparer(m, variables, 3, struct('RelTol', 1e-7, 'AbsTol', 1e-9, 'MaxStep', 0.05, ...
                                 'InitialStep', 1e-3), 0.1);
avant = warning('off', 'Simulink:Engine:SolverMinStepViolation');
comparer(m, variables, 3, struct('MinStep', 0.02, 'RelTol', 1e-5), 0);
warning(avant);
comparer(m, variables, 3, struct('ZeroCrossAlgorithm', 'Adaptive', 'ZcThreshold', 1e-3), 0.1);

% --- un bloc qui arrête : le même instant
m = new_system('arret');
m = add_block(m, 'clock', 't');
m = add_block(m, 'integrator', 'x');
m = add_block(m, 'comparetoconstant', 'c', 'relop', '>=', 'const', 1);
m = add_block(m, 'stopsimulation', 'stop');
m = add_block(m, 'outport', 'y');
m = brancher(m, {'t', 'x'; 'x', 'c'; 'c', 'stop'; 'x', 'y'});
comparer(m, [fixes variables], 30, struct(), 0.1);
r = sim(m, 'StopTime', 30, 'Solver', 'ode4', 'FixedStep', 0.1);
assert(abs(r.tout(end) - sqrt(2)) <= 0.1, 'arrêté quand l''intégrale de t atteint 1');

% --- ce qui finit par un message : le même, par les deux chemins
m = new_system('explose');
m = add_block(m, 'integrator', 'x', 'InitialCondition', 1);
m = add_block(m, 'product', 'p');
m = add_block(m, 'outport', 'y');
m = brancher(m, {'x', 'p/1'; 'x', 'p/2'; 'p', 'x'; 'x', 'y'});
id = comparer(m, [fixes variables], 30, struct(), 0);
assert(all(strncmp(id, 'Simulink:Engine:', 16)), 'x'' = x^2 explose à t = 1');
id = comparer(m, {'ode4'}, 30, struct('SignalInfNanChecking', 'error'), 0);
assert(strcmp(id{1}, 'Simulink:Engine:BlockOutputInfNaN'), id{1});
m = new_system('zenon');   % x' = -signe(x) bascule sans fin à zéro
m = add_block(m, 'integrator', 'x', 'InitialCondition', 1);
m = add_block(m, 'relay', 'r', 'OnSwitch', 0, 'OffSwitch', 0, 'OnOutput', -1, 'OffOutput', 1);
m = add_block(m, 'outport', 'y');
m = brancher(m, {'x', 'r'; 'r', 'x'; 'x', 'y'});
for message = {'error', 'none'}
    for algorithme = {'Nonadaptive', 'Adaptive'}
        id = comparer(m, variables, 1.2, struct('MaxConsecutiveZCs', 20, ...
                      'MaxConsecutiveZCsMsg', message{1}, ...
                      'ZeroCrossAlgorithm', algorithme{1}), 0);
        if strcmp(message{1}, 'error') && strcmp(algorithme{1}, 'Nonadaptive')
            assert(all(strcmp(id, 'Simulink:Engine:SolverConsecutiveZCNum')), id{1});
        end
    end
end

% --- un modèle dont un bloc n'est pas natif : tout se fait dans le simulateur
m = new_system('mixte');
m = add_block(m, 'clock', 't');
m = add_block(m, 'matlabfunction', 'f', 'Script', ...
              sprintf('function y = f(t, x)\ny = sin(t) - x;\n'));
m = add_block(m, 'integrator', 'x');
m = add_block(m, 'outport', 'y');
m = brancher(m, {'t', 'f/1'; 'x', 'f/2'; 'f', 'x'; 'x', 'y'});
comparer(m, {'ode4', 'ode45'}, 2, struct(), 0);
assert(pasNatifs(m, 'ode4', 2) == 0, 'un bloc MATLAB Function ne se calcule pas en C++');

% --- une simulation sans fin, et une simulation suspendue puis reprise
m = new_system('suspendue');
m = add_block(m, 'sine', 's', 'Frequency', 5);
m = add_block(m, 'relay', 'r', 'OnSwitch', 0.5, 'OffSwitch', -0.5);
m = add_block(m, 'integrator', 'x');
m = add_block(m, 'delay', 'd', 'SampleTime', 0.1, 'DelayLength', 2);
m = add_block(m, 'outport', 'y');
m = brancher(m, {'s', 'r'; 'r', 'x'; 'x', 'd'; 'd', 'y'});
for solveur = {'ode4', 'ode45'}
    attendu = sim(m, 'StopTime', 3, 'Solver', solveur{1}, 'FixedStep', 0.05);
    s = sim(struct('suspendue', []), 'ouvrir', m, ...
            {'StopTime', 3, 'Solver', solveur{1}, 'FixedStep', 0.05});
    for cible = [0.4 0.41 1.3 Inf]
        s = sim(s, 'avancer', cible, 7);   % sept pas au plus
    end
    while ~s.finie
        s = sim(s, 'avancer', Inf, 20);
    end
    vu = sim(s, 'achever');
    memes(vu.tout, attendu.tout, ['suspendue, tout, ' solveur{1}]);
    memes(vu.yout, attendu.yout, ['suspendue, yout, ' solveur{1}]);
end
% --- le pas que le C++ ne finit pas : tout revient au début de ce pas. Des
% mémoires de toutes sortes changent à chaque pas ; trois façons de buter
m = new_system('rendu');
m = add_block(m, 'sine', 's', 'Frequency', 9);
m = add_block(m, 'randomnumber', 'bruit', 'Seed', 5, 'SampleTime', 0.05);
m = add_block(m, 'uniformrandomnumber', 'bruit2', 'Seed', 8, 'SampleTime', 0.05);
m = add_block(m, 'sum', 'e', 'Signs', '+++');
m = add_block(m, 'outport', 'ye');
m = brancher(m, {'s', 'e/1'; 'bruit', 'e/2'; 'bruit2', 'e/3'; 'e', 'ye'});
memoires = {'delay', {'SampleTime', 0.05, 'DelayLength', 3}; 'zoh', {'SampleTime', 0.05}; ...
            'discreteintegrator', {'SampleTime', 0.05}; 'memory', {}; 'relay', {}; ...
            'discretetransferfcn', {'Numerator', [1 0.5], 'Denominator', [1 -0.4 0.1], ...
                                    'SampleTime', 0.05}; ...
            'backlash', {'BacklashWidth', 0.1}; 'ratelimiter', {}; 'integrator', {}};
for q = 1:size(memoires, 1)
    bloc = sprintf('m%d', q);
    m = add_block(m, memoires{q, 1}, bloc, memoires{q, 2}{:});
    m = add_block(m, 'outport', ['y' bloc]);
    m = brancher(m, {'e', bloc; bloc, ['y' bloc]});
end
% des sous-systèmes déclenchés, dont la garde retient le front d'avant
for type = {'rising', 'falling', 'either'}
    d = new_system('dedans');
    d = add_block(d, 'inport', 'u');
    d = add_block(d, 'triggerport', 'Trigger', 'TriggerType', type{1});
    d = add_block(d, 'delay', 'd', 'DelayLength', 1, 'SampleTime', -1);
    d = add_block(d, 'outport', 'y');
    d = brancher(d, {'u', 'd'; 'd', 'y'});
    m = add_block(m, 'subsystem', type{1}, 'Model', d);
    m = add_block(m, 'outport', ['y' type{1}]);
    m = brancher(m, {'e', [type{1} '/1']; 'e', [type{1} '/Trigger']; type{1}, ['y' type{1}]});
end
% z = x + exp(z)/2 n'a plus de solution quand x passe ln(2) - 1, au milieu d'un pas
plie = set_param(m, 'AlgebraicLoopMsg', 'none');
plie = add_block(plie, 'constant', 'un', 'Value', 1);
plie = add_block(plie, 'integrator', 'x', 'InitialCondition', log(2) - 2.01);
plie = add_block(plie, 'sum', 'z', 'Signs', '++');
plie = add_block(plie, 'math', 'exp', 'Operator', 'exp');
plie = add_block(plie, 'gain', 'demi', 'Gain', 0.5);
plie = add_block(plie, 'outport', 'yz');
plie = brancher(plie, {'un', 'x'; 'x', 'z/1'; 'z', 'exp'; 'exp', 'demi'; ...
                       'demi', 'z/2'; 'z', 'yz'});
for solveur = [fixes variables]
    assert(retourAuDebut(plie, solveur{1}, struct(), 1.5) > 0, solveur{1});
end
% un sous-système dont le bloc MATLAB Function ne s'éveille qu'à t = 1
d = new_system('dedans');
d = add_block(d, 'inport', 'u');
d = add_block(d, 'enableport', 'Enable');
d = add_block(d, 'matlabfunction', 'f', 'Script', sprintf('function y = f(u)\ny = 2 * u;\n'));
d = add_block(d, 'outport', 'y');
d = brancher(d, {'u', 'f'; 'f', 'y'});
eveil = add_block(m, 'step', 'u', 'Time', 1);
eveil = add_block(eveil, 'subsystem', 'd', 'Model', d);
eveil = add_block(eveil, 'outport', 'yd');
eveil = brancher(eveil, {'s', 'd/1'; 'u', 'd/Enable'; 'd', 'yd'});
for solveur = [fixes variables]
    assert(retourAuDebut(eveil, solveur{1}, struct(), 1.5) > 0, solveur{1});
end
comparer(eveil, [fixes variables], 1.5, struct(), 0);
% un bloc qui arrête, et le pas que MinStep retient : l'erreur s'estime à la
% fin des étages, quand tout a déjà bougé
fin = add_block(add_block(m, 'step', 'u', 'Time', 1), 'stopsimulation', 'stop');
fin = brancher(fin, {'u', 'stop'});
for solveur = [fixes variables]
    assert(retourAuDebut(fin, solveur{1}, struct(), 1.5) > 0, solveur{1});
end
avant = warning('off', 'Simulink:Engine:SolverMinStepViolation');
for solveur = variables
    retourAuDebut(m, solveur{1}, struct('MinStep', 0.04, 'RelTol', 1e-10), 1.5);
end
comparer(m, variables, 1.5, struct('MinStep', 0.04, 'RelTol', 1e-10), 0);
warning(avant);

% --- l'éditeur avance par morceaux, et montre l'instant atteint entre deux :
% les mêmes morceaux par les deux chemins, StopTime changé en route
for solveur = {'ode4', 'ode45'}
    chemins = cell(1, 2);
    for q = 1:2
        m = set_param(m, 'Solver', solveur{1}, 'FixedStep', 0.05, 'StopTime', 2);
        matlibre_sl_executer('natif', q == 1);
        s = sim(struct('suspendue', []), 'ouvrir', m, {});
        vus = [];
        while ~s.finie
            s = sim(s, 'avancer', s.t + 0.1, 1000);
            vus(end + 1) = s.t;
            if numel(vus) == 5
                s = sim(s, 'fin', 3);
            end
        end
        matlibre_sl_executer('natif', true);
        r = sim(s, 'achever');
        chemins{q} = {vus, r.tout, r.yout};
    end
    assert(numel(vus) >= 15 && all(diff(vus) > 0), 'l''instant montré avance');
    assert(abs(vus(end) - 3) < 1e-9, 'StopTime changé en route');
    for q = 1:3
        memes(chemins{1}{q}, chemins{2}{q}, ['par morceaux, ' solveur{1}]);
    end
end

% --- MATLIBRE_SL_BOUCLE, à 0, coupe la boucle en C++ : les mêmes nombres
avant = getenv('MATLIBRE_SL_BOUCLE');
setenv('MATLIBRE_SL_BOUCLE', '');
assert(pasNatifs(m, 'ode4', 1) > 0, 'sans la variable, la boucle se fait en C++');
avec = sim(m, 'StopTime', 1);
setenv('MATLIBRE_SL_BOUCLE', '0');
assert(pasNatifs(m, 'ode4', 1) == 0, 'MATLIBRE_SL_BOUCLE=0 coupe la boucle');
sans = sim(m, 'StopTime', 1);
setenv('MATLIBRE_SL_BOUCLE', avant);
memes(avec.yout, sans.yout, 'MATLIBRE_SL_BOUCLE');
disp('Simulink, boucle du solveur en C++ : ok');

% Le modèle M par les deux chemins, sous chaque solveur, jusqu'à FIN : les
% mêmes résultats, ou la même erreur, dont l'identifiant est rendu. PART est
% la part des instants relevés que le C++ doit avoir faits, comptée aux réglages
% d'office du pas — un affinage ou une tolérance plus fine en relèvent plus.
function ids = comparer(m, solveurs, fin, reglages, part)
    ids = cell(1, numel(solveurs));
    for q = 1:numel(solveurs)
        ou = sprintf('%s, %s', m.nom, solveurs{q});
        options = reglages;
        options.Solver = solveurs{q};
        options.StopTime = fin;
        if any(strcmp(solveurs{q}, {'fixedstepdiscrete', 'ode1', 'ode2', 'ode3', 'ode4', ...
                                    'ode5', 'ode8'}))
            options.FixedStep = 0.05;
        end
        [r1, e1] = simuler(m, options);
        avant = matlibre_sl_executer('natif', false);
        [r2, e2] = simuler(m, options);
        matlibre_sl_executer('natif', avant);
        assert(isequal(e1, e2), sprintf('%s : %s %s / %s %s', ou, e1{:}, e2{:}));
        ids{q} = e1{1};
        if ~isempty(e1{1})
            assert(nargout > 0, sprintf('%s : %s', ou, e1{2}));   % une erreur s'attend
            continue
        end
        memes(r1.tout, r2.tout, [ou ', tout']);
        memes(r1.xout, r2.xout, [ou ', xout']);
        for k = 1:numel(r1.yout.signals)
            memes(r1.yout.signals(k).values, r2.yout.signals(k).values, [ou ', yout']);
        end
        if part == 0
            continue
        end
        faits = pasNatifs(m, solveurs{q}, fin);
        assert(faits >= part * numel(r1.tout), ...
               sprintf('%s : %d pas en C++ sur %d', ou, faits, numel(r1.tout)));
    end
end

function [r, erreur] = simuler(m, options)
    r = [];
    erreur = {'', ''};
    options.SaveFormat = 'Structure';
    options.SaveState = 'on';
    paires = [fieldnames(options), struct2cell(options)].';
    try
        r = sim(m, paires{:});
    catch e
        erreur = {e.identifier, e.message};
    end
end

% La boucle en C++, lancée après quelques instants, jusqu'au pas où elle bute :
% ce qu'elle rend est, au bit près, ce qu'elle rend quand on lui demande de
% s'arrêter juste avant — V, Z, x, et ce que le solveur porte d'un pas à
% l'autre. Rend le nombre des pas faits.
function faits = retourAuDebut(m, solveur, reglages, fin)
    variable = any(strcmp(solveur, {'ode45', 'ode23'}));
    c = matlibre_sl_compiler(m, struct('pas', 0.05 * ~variable, 'silencieux', true, ...
                                       'variable', variable));
    T = matlibre_sl_executer('preparer', c);
    ou = sprintf('%s, %s : le pas rendu', m.nom, solveur);
    if ~variable
        t = 0:0.05:fin;
        J = matlibre_sl_executer('simuler', T, t(1:3), solveur);
        [A, b, c] = matlibre_sl_executer('tableau', solveur);
        lancer = @(n) matlibre_sl_natif('pasfixes', T.tables, T.P, J.V, J.Z, J.x, t, 4, 3, ...
                                        A, b, c, [0.05, 0, n]);
        r = cell(1, 7);
        [r{:}] = lancer(numel(t));
        faits = r{4};
        assert(r{5} && faits < numel(t) - 3, [ou ', elle devait buter']);
        q = cell(1, 7);
        [q{:}] = lancer(faits);
        assert(q{4} == faits && ~q{5}, ou);
        if faits == 0
            q(1:3) = {J.V, J.Z, J.x};
        end
        garder = [1 2 3 6 7];
    else
        defaut = struct('RelTol', 1e-3, 'AbsTol', 'auto', 'MaxStep', 'auto', ...
                        'MinStep', 'auto', 'InitialStep', 'auto');
        for champ = fieldnames(reglages).'
            defaut.(champ{1}) = reglages.(champ{1});
        end
        sortie = struct('imposes', [], 'tous', true, 'affiner', 1, 'suspension', ...
                        struct('cible', Inf, 'pas', 2, 'etat', []));
        J = matlibre_sl_executer('simulerVariable', T, 0, fin, solveur, defaut, sortie);
        E = J.suspendu;
        pasMin = 0;
        if isnumeric(defaut.MinStep)
            pasMin = defaut.MinStep;
        end
        lancer = @(n) matlibre_sl_natif('pasvariables', T.tables, T.P, E.V, E.Z, E.x, ...
            [fin, E.pasMax, pasMin, defaut.RelTol, true, E.M.ordre, false, 1, true, ...
             false, false, 0, 0, 1000, 1e5, n, Inf, 0], ...
            [E.t, E.hPropose, NaN(1, isempty(E.hPropose)), E.hForce, ...
             NaN(1, isempty(E.hForce)), E.consecutifs, E.sansZC, E.desactive, E.iImpose], ...
            E.touche, E.rangs, E.prochain, E.avant, E.maxAbs, E.atol, E.T.satures, [], ...
            E.M.A, E.M.b, E.M.bE, E.M.c);
        r = cell(1, 14);
        [r{:}] = lancer(Inf);
        faits = r{4}(8);
        assert(r{4}(9) == 1 && r{4}(1) < fin, [ou ', elle devait buter']);
        q = cell(1, 14);
        [q{:}] = lancer(faits);
        assert(q{4}(8) == faits && q{4}(9) == 0, ou);
        if faits == 0
            q([1 2 3 5 6 7 8 9 10 11]) = {E.V, E.Z, E.x, E.touche, E.rangs, E.prochain, ...
                                          E.avant, E.maxAbs, E.atol, E.T.satures};
        end
        r{4}(9) = 0;
        garder = 1:14;
    end
    for k = garder
        memes(r{k}, q{k}, sprintf('%s, sortie %d', ou, k));
    end
end

% Combien de pas le C++ fait de ce modèle, aux réglages d'office.
function n = pasNatifs(m, solveur, fin)
    variable = any(strcmp(solveur, {'ode45', 'ode23', 'variablestepdiscrete'}));
    c = matlibre_sl_compiler(m, struct('pas', 0.05 * ~variable, 'silencieux', true, ...
                                       'variable', variable));
    T = matlibre_sl_executer('preparer', c);
    if variable
        reglages = struct('RelTol', 1e-3, 'AbsTol', 'auto', 'MaxStep', 'auto', ...
                          'MinStep', 'auto', 'InitialStep', 'auto');
        J = matlibre_sl_executer('simulerVariable', T, 0, fin, solveur, reglages);
    else
        J = matlibre_sl_executer('simuler', T, 0:0.05:fin, solveur);
    end
    n = J.natifs;
end

% Les mêmes nombres, au bit près : 1/x distingue les deux zéros.
function memes(a, b, ou)
    if isstruct(a) && isfield(a, 'signals')
        a = [a.signals.values];
        b = [b.signals.values];
    end
    assert(isequal(size(a), size(b)) && isequaln(a, b) && ...
           isequaln(1 ./ double(a), 1 ./ double(b)), ou);
end

function m = brancher(m, lignes)
    for q = 1:size(lignes, 1)
        m = add_line(m, lignes{q, 1}, lignes{q, 2});
    end
end
