% Les blocs arithmétiques d'un schéma-bloc se calculent en C++
% (MATLIBRE_SL_NATIF), les autres dans le simulateur, écrit en langage
% MATLAB. Les deux calculs rendent les mêmes signaux au bit près : c'est ce
% que vérifie ce test, en coupant le premier.
assert(matlibre_sl_executer('natif'), 'la passe en C++ sert d''office');

% --- chaque bloc du catalogue, à chaque valeur de ses réglages à choix, sur
% des signaux qui passent par les valeurs qui comptent : zéros des deux
% signes, infinis, NaN, demis à arrondir, bornes
catalogue = matlibre_sl_catalogue();
nCompares = 0;
nRefus = 0;
ecarts = {};
for kT = 1:numel(catalogue)
    fiche = catalogue(kT);
    if any(strcmp(fiche.famille, {'Interne', 'Simscape'}))   % sans passe à eux
        continue
    end
    variantes = {{}, {}};       % tel quel : à pas variable, puis à pas fixe
    for q = 1:size(fiche.params, 1)
        if iscell(fiche.params{q, 3})
            % la première valeur est celle d'office, ou peu s'en faut
            for valeur = reshape(fiche.params{q, 3}(2:end), 1, [])
                variantes{end + 1} = {fiche.params{q, 1}, valeur{1}}; %#ok<SAGROW>
            end
        end
    end
    for kV = 1:numel(variantes)
        largeur = 1 + 2 * mod(kT + kV, 2);
        for fini = [false true]    % un état refuse souvent les infinis
            try
                m = varier(fiche.type, variantes{kV}, largeur, fini);
            catch                  % un réglage qui n'est pas admis seul
                identiques = true;
                simule = false;
                break
            end
            if kV == 1   % le pas variable et ses passages par zero, une fois par bloc
                [identiques, simule] = deuxCalculs(m, 'ode23');
            else
                [identiques, simule] = deuxPassages(m);
            end
            if simule || ~identiques
                break
            end
        end
        nCompares = nCompares + simule;
        nRefus = nRefus + ~simule;
        if ~identiques
            ecarts{end + 1} = sprintf('%s %s', fiche.type, strjoin(variantes{kV}, '=')); %#ok<SAGROW>
        end
    end
end
assert(isempty(ecarts), sprintf('les deux calculs different : %s', strjoin(ecarts, ', ')));
fprintf('catalogue : %d simulations comparees, %d refus\n', nCompares, nRefus);
assert(nCompares > 300, 'le catalogue se simule');

% --- des réglages de formes que le catalogue ne donne pas d'office ; une
% largeur négative donne un vecteur sans orientation
cas = {'gain', {'Gain', [1 2 3; 4 5 6], 'Multiplication', 'Matrix(K*u)'}, 3
       'gain', {'Gain', [1 -2 3], 'Multiplication', 'Element-wise(K.*u)'}, -3
       'gain', {'Gain', [1 2; 3 4; 5 6], 'Multiplication', 'Matrix(u*K)'}, 3
       'sum', {'Signs', '-+-'}, 3
       'sum', {'Signs', '-'}, 3
       'product', {'Inputs', '/*/'}, 3
       'product', {'Inputs', '/'}, 3
       'transferfcn', {'Numerator', [1 2], 'Denominator', [1 3 5 7]}, 1
       'statespace', {'A', [-1 2; 0 -3], 'B', [1 0 1; 0 1 1], 'C', [1 1; 2 0], ...
                      'D', [0 1 0; 1 0 0]}, 3
       'discretetransferfcn', {'Numerator', [1 0.5 0.2], 'Denominator', [1 -0.4 0.1], ...
                               'SampleTime', 0.1}, 3
       'discretefilter', {'Numerator', [0.2 0.3], 'Denominator', [1 -0.4], 'SampleTime', 0.1}, 1
       'discretestatespace', {'A', [0.5 0.1; 0 0.3], 'B', [1; 1], 'C', [1 2], 'D', 0.5, ...
                              'SampleTime', 0.2}, 1
       'delay', {'DelayLength', 3, 'SampleTime', 0.1}, 3
       'transportdelay', {'DelayTime', 0.25}, 3
       'tappeddelay', {'NumDelays', 4, 'SampleTime', 0.1}, 1
       'saturation', {'UpperLimit', [1; 2; 3], 'LowerLimit', [-1; -2; -3]}, -3
       'deadzone', {'UpperValue', [1; 2; 3], 'LowerValue', [-1; -2; -3]}, -3
       'integrator', {'LimitOutput', 'on', 'UpperSaturationLimit', 0.3, ...
                      'LowerSaturationLimit', -0.2}, 3
       'relay', {'OnSwitchValue', 1, 'OffSwitchValue', -1}, 3
       'lookup', {'BreakpointsForDimension1', [-2 0 1 4], 'Table', [3 1 4 1]}, 3
       'switch', {'Threshold', 0.5}, 3
       'dotproduct', {}, 3};
for kC = 1:size(cas, 1)
    for solveur = {'ode4', 'ode45'}
        for fini = [false true]
            m = varier(cas{kC, 1}, cas{kC, 2}, cas{kC, 3}, fini);
            [identiques, simule] = deuxCalculs(m, solveur{1});
            assert(identiques, sprintf('%s %d, %s', cas{kC, 1}, kC, solveur{1}));
            if simule
                break
            end
        end
        assert(simule, sprintf('%s %d ne se simule pas, %s', cas{kC, 1}, kC, solveur{1}));
        nCompares = nCompares + 1;
    end
end

% --- le gain matriciel d'une matrice : « For an m-by-n gain matrix, the input
% can propagate to an n-by-q matrix, and the output becomes an m-by-q matrix »
K = [1 -2 3; 0.5 4 -1];
for cote = {'Matrix(K*u)', 'Matrix(u*K)'}
    droite = strcmp(cote{1}, 'Matrix(u*K)');
    matricielle = new_system('matricielle');
    matricielle = add_block(matricielle, 'clock', 't');
    texte = 'function y = f(t)\ny = [t 1; 2 -t; t^2 3 + t]%s;\n';
    matricielle = add_block(matricielle, 'matlabfunction', 'u', 'Script', ...
                            sprintf(texte, choisir(droite, '.''', '')));
    matricielle = add_block(matricielle, 'gain', 'g', 'Multiplication', cote{1}, ...
                            'Gain', choisir(droite, K.', K));
    matricielle = add_block(matricielle, 'integrator', 'x');
    matricielle = add_block(matricielle, 'outport', 'y');
    matricielle = brancher(matricielle, {'t', 'u'; 'u', 'g'; 'g', 'x'; 'x', 'y'});
    [identiques, simule] = deuxCalculs(matricielle, 'ode4');
    assert(identiques && simule, cote{1});
    % l'intégrale de K*u de 0 à 1, calculée à part
    r = sim(matricielle, 1);
    attendue = K * [1/2 1; 2 -1/2; 1/3 7/2];
    if droite, attendue = attendue.'; end
    vue = r.yout;
    assert(max(abs(vue(end, :).' - attendue(:))) < 1e-9, cote{1});
    refuse = '';
    try
        sim(set_param(matricielle, 'g', 'Gain', eye(4)), 1);
    catch e
        refuse = e.identifier;
    end
    assert(strcmp(refuse, 'Simulink:Engine:DimensionMismatch'), refuse);
end
refuse = '';
try   % ce mode-là ne prend qu'un vecteur
    sim(set_param(set_param(matricielle, 'u', 'Script', sprintf(texte, '')), 'g', ...
                  'Gain', K, 'Multiplication', 'Matrix(K*u) (u vector)'), 1);
catch e
    refuse = e.identifier;
end
assert(strcmp(refuse, 'Simulink:Engine:DimensionMismatch'), refuse);

% --- les types : entiers, simple, virgule fixe, à chaque arrondi, replié ou saturé
types = {'int8', 'uint8', 'int16', 'uint32', 'single', 'boolean', 'fixdt(1,8,3)', 'fixdt(0,6,2)', ...
         'fixdt(1,16,0.25,1)'};
arrondis = {'Zero', 'Nearest', 'Round', 'Floor', 'Ceiling', 'Convergent'};
for type = types
    for kA = 1:numel(arrondis)
        m = varier('gain', {'Gain', 37.5, 'OutDataTypeStr', type{1}, 'RndMeth', arrondis{kA}, ...
                            'SaturateOnIntegerOverflow', choisir(mod(kA, 2), 'on', 'off')}, ...
                   3, false);
        [identiques, simule] = deuxCalculs(set_param(m, 'IntegerOverflowMsg', 'none', ...
                                                     'IntegerSaturationMsg', 'none'), 'ode4');
        assert(identiques && simule, sprintf('%s, %s', type{1}, arrondis{kA}));
    end
end
disp('formes et types : ok');

% --- des modèles entiers : boucle algébrique, sous-système activé,
% échantillonnages mêlés, états bornés
boucle = new_system('boucle');
boucle = add_block(boucle, 'sine', 's', 'Frequency', 3);
boucle = add_block(boucle, 'sum', 'e', 'Signs', '+-');
boucle = add_block(boucle, 'gain', 'g', 'Gain', 0.5);
boucle = add_block(boucle, 'integrator', 'x');
boucle = add_block(boucle, 'outport', 'y');
boucle = brancher(boucle, {'s', 'e/1'; 'g', 'e/2'; 'e', 'g'; 'e', 'x'; 'x', 'y'});
dedans = new_system('dedans');
dedans = add_block(dedans, 'inport', 'u');
dedans = add_block(dedans, 'enableport', 'Enable');
dedans = add_block(dedans, 'integrator', 'x');
dedans = add_block(dedans, 'delay', 'd', 'SampleTime', 0.2);
dedans = add_block(dedans, 'sum', 'somme', 'Signs', '++');
dedans = add_block(dedans, 'outport', 'y');
dedans = brancher(dedans, {'u', 'x'; 'u', 'd'; 'x', 'somme/1'; 'd', 'somme/2'; 'somme', 'y'});
active = new_system('active');
active = add_block(active, 'sine', 's', 'Frequency', 4);
active = add_block(active, 'gain', 'g', 'Gain', [1; -2]);
active = add_block(active, 'subsystem', 'S', 'Model', dedans);
active = add_block(active, 'saturation', 'borne', 'UpperLimit', 0.1, 'LowerLimit', -0.05);
active = add_block(active, 'zoh', 'z', 'SampleTime', 0.3);
active = add_block(active, 'randomnumber', 'bruit', 'Seed', 3, 'SampleTime', 0.2);
active = add_block(active, 'sum', 'fin', 'Signs', '++-');
active = add_block(active, 'outport', 'y');
active = brancher(active, {'s', 'g'; 'g', 'S/1'; 's', 'S/Enable'; 'S', 'borne'; 'S', 'z'; ...
                           'borne', 'fin/1'; 'z', 'fin/2'; 'bruit', 'fin/3'; 'fin', 'y'});
for modele = {boucle, active}
    for solveur = {'ode1', 'ode4', 'ode14x', 'ode45', 'ode15s', 'ode23t', 'ode113'}
        [identiques, simule] = deuxCalculs(modele{1}, solveur{1});
        assert(identiques && simule, sprintf('%s, %s', modele{1}.nom, solveur{1}));
    end
end
assert(matlibre_sl_executer('natif'), 'la passe en C++ sert de nouveau');
fprintf('Simulink, passe en C++ : %d simulations au bit pres\n', nCompares);

% Le bloc TYPE, réglé, chacune de ses entrées nourrie d'une suite de valeurs
% de largeur W, ses sorties relevées ; un intégrateur à côté, pour que le
% solveur fasse ses pas mineurs. Les infinis et les NaN n'arrivent qu'à la
% moitié — un état discret qui en reçoit ne compare plus rien ensuite —, et
% jamais si FINI. W négatif : un vecteur sans orientation.
function m = varier(type, reglages, w, fini)
    toutes = '0 1 -1 0.5 -0.5 2.5 -2.5 1.5 NaN Inf 3 -Inf -0 1e-3 7.25 -3.75 100.3';
    finies = strrep(strrep(toutes, 'NaN', '6.5'), 'Inf', '4');
    ensuite = choisir(fini, finies, toutes);
    m = new_system('v');
    m = add_block(m, 'clock', 't');
    m = add_block(m, 'integrator', 'etat');
    m = add_line(m, 't', 'etat');
    m = add_block(m, type, 'b', reglages{:});
    [ne, ns] = matlibre_sl_ports(m.blocs{end});
    if isnan(ne), ne = 1; end
    if isnan(ns), ns = 1; end
    for i = 1:ne
        source = sprintf('u%d', i);
        texte = sprintf(['function y = f(t)\nv = [%s];\nif t > 0.85\nv = [%s];\nend\n' ...
                         'y = v(mod(floor(t * 20 + 1e-9) * %d + %d + (1:%d)'' * 5, 17) + 1);'], ...
                        finies, ensuite, i, 3 * i, abs(w));
        m = add_block(m, 'matlabfunction', source, 'Script', texte);
        m = add_line(m, 't', source);
        if w < 0
            plat = sprintf('plat%d', i);
            m = add_line(add_block(m, 'reshape', plat), source, plat);   % à une dimension
            source = plat;
        end
        m = add_line(m, source, sprintf('b/%d', i));
    end
    for j = 1:ns
        m = add_block(m, 'outport', sprintf('o%d', j));
        m = add_line(m, sprintf('b/%d', j), sprintf('o%d', j));
    end
    if ns == 0
        m = add_line(add_block(m, 'outport', 'o'), 'etat', 'o');
    end
end

% Le modèle, compilé, que le simulateur parcourt avec la passe en C++, puis
% sans : tous ses signaux et tous ses états, à la fin, et ce qu'il relève à
% chaque pas. Il ne se compile qu'une fois, sauf quand les deux parcours
% diffèrent : quelques blocs gardent leur mémoire dans le modèle compilé, et
% le second parcours repart alors d'où le premier s'est arrêté.
function [identiques, simule] = deuxPassages(m)
    [identiques, simule] = parcourir(m, false);
    if ~identiques
        [identiques, simule] = parcourir(m, true);
    end
end

function [identiques, simule] = parcourir(m, aNeuf)
    identiques = true;
    simule = false;
    reglages = struct('pas', 0.1, 'silencieux', true);
    try
        c = matlibre_sl_compiler(m, reglages);
    catch
        return   % refusé avant tout calcul
    end
    J = cell(1, 2);
    erreurs = {'', ''};
    for q = 1:2
        if aNeuf
            c = matlibre_sl_compiler(m, reglages);
        end
        try
            T = matlibre_sl_executer('preparer', c);
            T.natif = T.natif && q == 1;
            evalc('J{q} = matlibre_sl_executer(''simuler'', T, 0:0.1:1.7, ''ode4'');');
        catch err
            erreurs{q} = [err.identifier ' ' err.message];
        end
    end
    identiques = strcmp(erreurs{1}, erreurs{2});
    simule = isempty(erreurs{1});
    if ~identiques || ~simule
        return
    end
    for champ = {'V', 'Z', 'x', 'releve', 'etats'}
        a = J{1}.(champ{1});
        b = J{2}.(champ{1});
        identiques = identiques && isequaln(a, b) && isequaln(1 ./ a, 1 ./ b);
    end
end

% Le modèle simulé avec la passe en C++, puis sans : les mêmes signaux, ou le
% même refus.
function [identiques, simule] = deuxCalculs(m, solveur)
    fin = 1.7;       % de quoi voir passer toutes les valeurs, au pas de 0.1
    if any(strcmp(solveur, {'ode23', 'ode45', 'ode15s', 'ode23t', 'ode113'}))
        fin = 0.6;
    end
    resultats = cell(1, 2);
    erreurs = {'', ''};
    for q = 1:2
        avant = matlibre_sl_executer('natif', q == 1);
        try
            evalc(['resultats{q} = sim(m, ''Solver'', solveur, ''FixedStep'', 0.1, ' ...
                   '''StopTime'', fin, ''SaveFormat'', ''Structure'', ''MaxStep'', ''0.1'');']);
        catch err
            erreurs{q} = [err.identifier ' ' err.message];
        end
        matlibre_sl_executer('natif', avant);
    end
    simule = isempty(erreurs{1});
    identiques = strcmp(erreurs{1}, erreurs{2});
    if ~identiques || ~simule
        return
    end
    for q = 1:numel(resultats{1}.yout.signals)
        a = resultats{1}.yout.signals(q).values;
        b = resultats{2}.yout.signals(q).values;
        identiques = identiques && isequal(class(a), class(b)) && isequaln(a, b) && ...
                     isequaln(1 ./ double(a), 1 ./ double(b));
    end
    identiques = identiques && isequal(resultats{1}.tout, resultats{2}.tout);
end

function m = brancher(m, lignes)
    for q = 1:size(lignes, 1)
        m = add_line(m, lignes{q, 1}, lignes{q, 2});
    end
end

function v = choisir(oui, a, b)
    if oui, v = a; else, v = b; end
end
