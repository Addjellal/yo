function ecarts = morceauxCommeSim(m, allure, variables)
% La simulation du modèle M menée par MATLIBRE_SL_PAS, d'une ALLURE — la
% liste des durées données tour à tour, la dernière répétée jusqu'au bout —,
% face à SIM(M) : la liste des champs du résultat, des VARIABLES de
% l'espace de travail et des rappels qui diffèrent d'un seul bit. Vide :
% les deux simulations sont la même.
    global rappelsVus %#ok<GVMIS>
    ecarts = {};
    if nargin < 3
        variables = {};
    end
    for champ = {'InitFcn', 'StartFcn', 'StopFcn'}
        m = set_param(m, champ{1}, ...
                      ['global rappelsVus; rappelsVus{end + 1} = ''' champ{1} ''';']);
    end
    attendus = {'InitFcn', 'StartFcn', 'StopFcn'};
    rappelsVus = {};
    entier = struct(sim(m));
    if ~isequal(rappelsVus, attendus)
        ecarts{end + 1} = 'rappels de sim';
    end
    poses = cell(1, numel(variables));
    for k = 1:numel(variables)
        poses{k} = evalin('base', variables{k});
        evalin('base', ['clear ' variables{k}]);
    end
    rappelsVus = {};
    assignin('base', 'modeleMorceaux', m);
    k = 1;
    n = 0;
    e = struct('termine', false);
    while ~e.termine
        e = matlibre_sl_pas('avancer', 'modeleMorceaux', allure{k});
        k = min(k + 1, numel(allure));
        n = n + 1;
        if n > 5000
            ecarts{end + 1} = 'ne finit pas'; %#ok<AGROW>
            break
        end
    end
    if n < 2
        ecarts{end + 1} = 'un seul morceau';
    end
    morcele = struct(evalin('base', 'resultatSimulink'));
    if ~isequal(rappelsVus, attendus)
        ecarts{end + 1} = ['rappels : ' strjoin(rappelsVus, ' ')];
    end
    for champ = union(fieldnames(entier), fieldnames(morcele)).'
        if strcmp(champ{1}, 'SimulationMetadata')
            % la durée mesurée, seule, diffère d'une simulation à l'autre
            entier.SimulationMetadata = rmfield(entier.SimulationMetadata, 'TimingInfo');
            morcele.SimulationMetadata = rmfield(morcele.SimulationMetadata, 'TimingInfo');
        end
        if ~isfield(entier, champ{1}) || ~isfield(morcele, champ{1}) || ...
           ~memeValeur(entier.(champ{1}), morcele.(champ{1}))
            ecarts{end + 1} = champ{1}; %#ok<AGROW>
        end
    end
    for k = 1:numel(variables)
        if evalin('base', ['exist(''' variables{k} ''', ''var'')']) ~= 1 || ...
           ~memeValeur(poses{k}, evalin('base', variables{k}))
            ecarts{end + 1} = ['variable ' variables{k}]; %#ok<AGROW>
        end
    end
    if e.t ~= entier.temps(end)
        ecarts{end + 1} = 'instant de la fin';
    end
    matlibre_sl_pas('arreter', 'modeleMorceaux');
end

% Même valeur, au bit près ; un Dataset et une timeseries, élément par
% élément.
function oui = memeValeur(a, b)
    oui = strcmp(class(a), class(b));
    if ~oui
        return
    end
    if isa(a, 'Simulink.SimulationData.Dataset')
        oui = a.numElements == b.numElements;
        for k = 1:a.numElements * oui
            u = a.getElement(k);
            v = b.getElement(k);
            oui = oui && strcmp(u.Name, v.Name) && memeValeur(u.Values, v.Values);
        end
    elseif isa(a, 'timeseries')
        oui = isequaln(a.Time, b.Time) && isequaln(a.Data, b.Data);
    elseif isa(a, 'Simulink.op.ModelOperatingPoint')
        oui = a.snapshotTime == b.snapshotTime && isequaln(a.Etat.x, b.Etat.x) && ...
              isequaln(a.Etat.Z, b.Etat.Z) && isequaln(a.Etat.V, b.Etat.V);
    else
        oui = isequaln(a, b);
    end
end
