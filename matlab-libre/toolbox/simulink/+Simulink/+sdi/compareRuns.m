function r = compareRuns(id1, id2, varargin)
%SIMULINK.SDI.COMPARERUNS Compare deux passages de l'inspecteur.
%   D = SIMULINK.SDI.COMPARERUNS(ID1,ID2) compare les signaux du passage ID2
%   à ceux du passage ID1, la référence, et rend un
%   SIMULINK.SDI.DIFFRUNRESULT.
%
%   Chaque signal de la référence cherche d'abord son pendant : celui de
%   même source de données, puis de même bloc et de même port, puis de même
%   nom. Les deux sont mis aux mêmes instants, là où ils se recouvrent, et
%   leur écart est tenu contre la tolérance
%      max(AbsTol, RelTol*abs(reference))
%   autour de la référence ; TimeTol élargit cette bande aux valeurs que la
%   référence prend à moins de TimeTol secondes.
%
%   Options
%      AbsTol, RelTol, TimeTol  tolérances de tous les signaux, 0 par
%                             défaut ; un signal de référence dont
%                             OverrideGlobalTol est vrai garde les siennes
%      Align                  ce qui apparie, dans l'ordre : un vecteur de
%                             SIMULINK.SDI.ALIGNTYPE
%      DataType="MustMatch", Time="MustMatch", StartStop="MustMatch",
%      Units="Ignore"         voir SIMULINK.SDI.COMPARESIGNALS
%      StopOnFirstMismatch    "Metadata" s'arrête au premier signal sans
%                             pendant ou dont le type, l'unité... diffère ;
%                             "Any" aussi au premier écart de valeur
%      ExpandChannels         vrai par défaut : un résultat par canal
%
%   Exemple :
%      t = (0:0.1:5).';
%      a = Simulink.sdi.createRun('A', 'vars', timeseries(sin(t), t, 'Name', 'onde'));
%      b = Simulink.sdi.createRun('B', 'vars', timeseries(1.05 * sin(t), t, 'Name', 'onde'));
%      d = Simulink.sdi.compareRuns(a, b);
%      d.Summary.OutOfTolerance      % 1
%      d = Simulink.sdi.compareRuns(a, b, RelTol=0.1);
%      d.Summary.WithinTolerance     % 1
%      Simulink.sdi.deleteRun(a);
%      Simulink.sdi.deleteRun(b);
%
%   Voir aussi SIMULINK.SDI.DIFFRUNRESULT, SIMULINK.SDI.COMPARESIGNALS,
%   SIMULINK.SDI.ALIGNTYPE, SIMULINK.SDI.GETCURRENTCOMPARISON.
    defauts = struct('Align', [], 'AbsTol', 0, 'RelTol', 0, 'TimeTol', 0, 'DataType', '', ...
                     'Time', '', 'StartStop', '', 'Units', '', 'StopOnFirstMismatch', '', ...
                     'ExpandChannels', true);
    options = matlibre_sdi_options(varargin, defauts);
    globales = struct();
    for nom = {'AbsTol', 'RelTol', 'TimeTol'}
        v = options.(nom{1});
        if ~(isnumeric(v) && isscalar(v) && isreal(v) && v >= 0 && isfinite(v))
            error('MatLibre:sdi:Valeur', 'The ''%s'' option must be a nonnegative scalar.', nom{1});
        end
        globales.(nom{1}) = double(v);
    end
    reference = Simulink.sdi.getRun(id1);
    compare = Simulink.sdi.getRun(id2);
    paires = apparier(reference, compare, options.Align);
    [resultats, arret] = matlibre_sdi_comparer(paires, options, globales);

    % les signaux sans pendant passent après les autres
    issues = cellfun(@(d) char(d.Status), resultats, 'UniformOutput', false);
    seuls = strcmp(issues, 'Unaligned');
    resume = struct();
    for nom = {'OutOfTolerance', 'WithinTolerance', 'Unaligned', 'UnitsMismatch', 'Empty', ...
               'Canceled', 'EmptySynced', 'DataTypeMismatch', 'TimeMismatch', ...
               'StartStopMismatch', 'Unsupported'}
        resume.(nom{1}) = sum(strcmp(issues, nom{1}));
    end
    d = struct();
    d.MatlabVersion = version;
    d.RunID1 = reference.ID;
    d.RunID2 = compare.ID;
    d.Count = int32(sum(~seuls));
    d.DateCreated = datetime('now');
    d.GlobalTolerance = globales;
    d.Summary = resume;
    d.Options = lignes(options);
    d.matlibre_resultats = [resultats(~seuls), resultats(seuls)];
    if ~isempty(arret)
        d.Status = Simulink.sdi.ComparisonRunStatus.Stopped;
        d.StopReason = arret;
    end
    r = Simulink.sdi.DiffRunResult(d);
    matlibre_sdi_depot('poser', 'comparaison', r);
end

function l = lignes(options)
    l = {'Units', 'MustMatch'};
    if ~isempty(options.Units)
        l{1, 2} = 'Ignore';
    end
    for nom = {'DataType', 'Time', 'StartStop', 'StopOnFirstMismatch'}
        if ~isempty(options.(nom{1}))
            l(end + 1, :) = {nom{1}, char(options.(nom{1}))}; %#ok<AGROW>
        end
    end
end

% Une paire par signal de la référence : Un, Deux ([] s'il n'a pas de
% pendant) et Par, ce qui les a rapprochés.
function paires = apparier(reference, compare, criteres)
    titres = {'DataSource', 'Data Source'; 'BlockPath', 'Path'; 'SID', 'SID'; ...
              'SignalName', 'Signal Name'};
    if isempty(criteres)
        choisis = titres(:, 1).';
    else
        choisis = cell(1, numel(criteres));
        for k = 1:numel(criteres)
            if ~isa(criteres(k), 'Simulink.sdi.AlignType')
                error('MatLibre:sdi:Valeur', ...
                      'The ''Align'' option must be a vector of Simulink.sdi.AlignType values.');
            end
            choisis{k} = char(criteres(k));
        end
    end
    uns = matlibre_sdi_arbre(reference.matlibre_signaux, true);
    deux = matlibre_sdi_arbre(compare.matlibre_signaux, true);
    paires = struct('Un', uns, 'Deux', [], 'Par', '');
    libres = true(1, numel(deux));
    for critere = choisis
        cles = cellfun(@(s) cle(s, critere{1}), deux, 'UniformOutput', false);
        for k = 1:numel(uns)
            if ~isempty(paires(k).Deux)
                continue
            end
            voulue = cle(uns{k}, critere{1});
            if isempty(voulue)
                continue
            end
            j = find(libres & strcmp(cles, voulue), 1);
            if ~isempty(j)
                paires(k).Deux = deux{j};
                paires(k).Par = titres{strcmp(titres(:, 1), critere{1}), 2};
                libres(j) = false;
            end
        end
    end
end

% Ce qui identifie un signal selon un critère ; '' quand il ne s'y prête pas.
function c = cle(s, critere)
    c = '';
    switch critere
        case 'DataSource'
            c = s.DataSource;
        case 'BlockPath'
            if ~isempty(s.BlockPath)
                c = sprintf('%s|%d|%s', s.BlockPath, s.PortIndex, s.matlibre_nomPropre);
            end
        case 'SignalName'
            c = s.Name;
            return
    end
    if ~isempty(c) && ~isempty(s.Channel)
        c = [c, '|', mat2str(s.Channel)];
    end
end
