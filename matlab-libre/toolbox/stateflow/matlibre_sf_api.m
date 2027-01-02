function varargout = matlibre_sf_api(action, varargin)
%MATLIBRE_SF_API Le diagramme d'un bloc Chart, que les objets Stateflow.* montrent.
%   Un bloc Chart posé par SFNEW ou par ADD_BLOCK('sflib/Chart',...) range
%   son diagramme dans son paramètre Diagramme, en texte JSON : ses états,
%   transitions, jonctions, données et événements, chacun avec son numéro
%   et celui de ce qui le contient. Les objets STATEFLOW.CHART,
%   STATEFLOW.STATE, STATEFLOW.TRANSITION, STATEFLOW.JUNCTION,
%   STATEFLOW.DATA et STATEFLOW.EVENT ne gardent que la poignée du bloc et
%   ce numéro : lire une propriété la lit dans le bloc, la poser l'y écrit.
%
%   Actions :
%     T = ('vide')                    le diagramme d'un bloc neuf
%     O = ('objet',H,N)               l'objet numéro N du bloc H, 0 : le Chart
%     N = ('creer',H,PARENT,CLASSE)   un élément neuf, et son numéro
%     V = ('lire',H,N,NOM), ('poser',H,N,NOM,V)   une propriété
%     ('supprimer',H,N)               retire un élément
%     O = ('trouver',OBJET,CRITERES)  ce que rend FIND ; OBJET [] : tout
%     O = ('enfants',H,N), ('parent',H,N)
%     O = ('transitions',H,N,GENRE)   'defaut', 'source', 'cible',
%                                     'interne' ou 'externe'
%     [NE,NS,EVT] = ('ports',TEXTE)   les ports que font ses données et
%                                     ses événements ; EVT : un port de
%                                     déclenchement ferme la marche
%     G = ('machine',TEXTE,CHEMIN)    ce que fait tourner le moteur : la
%                                     machine de SFCHART, ses données
%     ('verifier',TEXTE,CHEMIN)       refuse un texte qui n'en est pas un
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      sfnew apiEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'apiEssai/Chart');
%      s = Stateflow.State(ch);
%      s.Name = 'A';
%      texte = get_param('apiEssai/Chart', 'Diagramme');
%      g = matlibre_sf_api('machine', texte, 'apiEssai/Chart');   % refusé : sans transition
%
%   Voir aussi SFNEW, SFROOT, STATEFLOW.CHART, STATEFLOW.STATE.
    switch action
        case 'vide'
            varargout{1} = jsonencode(vide());
        case 'objet'
            varargout{1} = objet(varargin{1}, charger(varargin{1}), varargin{2});
        case 'creer'
            varargout{1} = creer(varargin{:});
        case 'lire'
            varargout{1} = lire(varargin{:});
        case 'poser'
            poser(varargin{:});
        case 'supprimer'
            supprimer(varargin{:});
        case 'trouver'
            varargout{1} = trouver(varargin{:});
        case 'enfants'
            [h, n] = varargin{1:2};
            D = charger(h);
            exister(D, h, n);
            varargout{1} = enTableau(h, D, enfantsDe(D, n));
        case 'parent'
            [h, n] = varargin{1:2};
            D = charger(h);
            varargout{1} = objet(h, D, D.elements{exister(D, h, n)}.Parent);
        case 'transitions'
            varargout{1} = transitionsDe(varargin{:});
        case 'proprietes'
            varargout{1} = fiche(varargin{1});
        case 'ports'
            [varargout{1:3}] = ports(varargin{1});
        case 'machine'
            varargout{1} = machine(varargin{:});
        case 'verifier'
            decoder(varargin{:});
        otherwise
            error('Stateflow:API:InvalidAction', 'Action inconnue : %s.', char(action));
    end
end

% --- le diagramme rangé dans le bloc --------------------------------------------

function D = vide()
    D = struct('prochain', 1, 'chart', neuf('Chart'), 'elements', {{}});
end

function D = charger(h)
    try
        texte = get_param(h, 'Diagramme');
    catch err
        if strcmp(err.identifier, 'Simulink:Commands:InvSimulinkObjectHandle')
            error('Stateflow:API:DeletedObject', 'The chart of this object no longer exists.');
        end
        rethrow(err);
    end
    D = decoder(texte, getfullname(h));
end

% Un texte qui n'est pas un diagramme — le paramètre se pose aussi par
% SET_PARAM — se refuse en nommant le bloc.
function D = decoder(texte, chemin)
    D = vide();
    if isempty(texte)
        return
    end
    try
        lu = jsondecode(char(texte));
        D.prochain = lu.prochain;
        D.chart = completer(D.chart, lu.chart);
        E = lu.elements;
        if isstruct(E)
            E = num2cell(E);
        end
        D.elements = cell(1, numel(E));
        for k = 1:numel(E)
            e = completer(neuf(E{k}.Classe), E{k});
            e.Id = E{k}.Id;
            e.Parent = E{k}.Parent;
            D.elements{k} = e;
        end
    catch
        error('Simulink:blocks:ChartInvalidDiagram', ...
              ['The Diagramme parameter of Chart block ''%s'' is not a chart: use the ' ...
               'Stateflow.* objects to edit it.'], chemin);
    end
end

% JSON rend une colonne pour une ligne : un vecteur reprend sa forme.
function e = completer(e, lu)
    for champ = fieldnames(lu).'
        v = lu.(champ{1});
        if isstruct(v) && isfield(e, champ{1}) && isstruct(e.(champ{1}))
            v = completer(e.(champ{1}), v);
        elseif isnumeric(v) && ~isscalar(v)
            v = reshape(v, 1, []);
        elseif isfield(e, champ{1}) && ischar(e.(champ{1})) && isempty(v)
            v = '';
        end
        e.(champ{1}) = v;
    end
end

function ranger(h, D)
    set_param(h, 'Diagramme', jsonencode(D));
end

function k = exister(D, h, n)
    k = find(numeros(D) == n, 1);
    if isempty(k) && n ~= 0
        error('Stateflow:API:DeletedObject', ...
              'Object %d of chart ''%s'' no longer exists.', n, getfullname(h));
    end
end

function n = numeros(D)
    n = cellfun(@(e) e.Id, D.elements);
end

function oui = estClasse(E, varargin)
    oui = reshape(cellfun(@(e) any(strcmp(e.Classe, varargin)), E), 1, []);
end

function v = valeurs(E, champ)
    v = reshape(cellfun(@(e) e.(champ), E), 1, []);
end

% --- les propriétés -------------------------------------------------------------

% Les propriétés d'une classe : nom, valeur d'un objet neuf, et ce qu'elle
% admet — 'texte', 'vrai', 'nombre', 'tout', 'lu' (qui se calcule et ne se
% pose pas), 'propre' (traitée à part), une taille de vecteur, ou ses
% choix. Les défauts sont ceux des pages de MathWorks.
function f = fiche(classe)
    bouts = {'Path', '', 'lu'; 'Chart', [], 'lu'; 'Description', '', 'texte'; ...
             'Document', '', 'texte'; 'Tag', [], 'tout'; 'SSIdNumber', 0, 'lu'; 'Id', 0, 'lu'};
    commente = {'IsExplicitlyCommented', false, 'vrai'; 'IsImplicitlyCommented', false, 'lu'; ...
                'IsCommented', false, 'lu'; 'CommentText', '', 'texte'};
    switch classe
        case 'Chart'
            f = [{'Name', 'Chart', 'propre'; 'ActionLanguage', 'MATLAB', {{'MATLAB', 'C'}}; ...
                  'StateMachineType', 'Classic', {{'Classic', 'Mealy', 'Moore'}}; ...
                  'Decomposition', 'EXCLUSIVE_OR', {{'EXCLUSIVE_OR', 'PARALLEL_AND'}}; ...
                  'ExecuteAtInitialization', false, 'vrai'; 'InitializeOutput', false, 'vrai'; ...
                  'ChartUpdate', 'INHERITED', {{'INHERITED', 'DISCRETE', 'CONTINUOUS'}}; ...
                  'SampleTime', '-1', 'propre'; 'EnableNonTerminalStates', false, 'vrai'; ...
                  'NonTerminalMaxCounts', 1000, 'nombre'}; ...
                 bouts(~ismember(bouts(:, 1), {'Chart', 'SSIdNumber'}), :)];
        case 'State'
            f = [{'Name', '', 'propre'; 'LabelString', '?', 'propre'; 'EntryAction', '', 'lu'; ...
                  'DuringAction', '', 'lu'; 'ExitAction', '', 'lu'; 'Position', [0 0 90 60], 4; ...
                  'BadIntersection', false, 'lu'; ...
                  'Decomposition', 'EXCLUSIVE_OR', {{'EXCLUSIVE_OR', 'PARALLEL_AND'}}; ...
                  'Type', '', 'lu'; 'ExecutionOrder', 0, 'propre'; 'ArrowSize', 8, 'nombre'; ...
                  'FontSize', 12, 'nombre'}; commente; bouts];
        case 'Transition'
            f = [{'LabelString', '', 'texte'; 'Trigger', '', 'lu'; 'Condition', '', 'lu'; ...
                  'ConditionAction', '', 'lu'; 'TransitionAction', '', 'lu'; ...
                  'ExecutionOrder', 0, 'propre'; 'Source', 0, 'propre'; ...
                  'SourceEndpoint', [2 2], 'propre'; 'SourceOClock', 0, 'propre'; ...
                  'Destination', 0, 'propre'; 'DestinationEndpoint', [40 40], 'propre'; ...
                  'DestinationOClock', 0, 'propre'; 'MidPoint', [], 'propre'; ...
                  'LabelPosition', [0 0 8 14], 4; 'ArrowSize', 8, 'nombre'; ...
                  'FontSize', 12, 'nombre'}; commente; bouts];
        case 'Junction'
            f = [{'Type', 'CONNECTIVE', {{'CONNECTIVE', 'HISTORY'}}; ...
                  'Position', struct('Center', [10 10], 'Radius', 7), 'propre'; ...
                  'ArrowSize', 8, 'nombre'}; commente; bouts];
        case 'Data'
            f = [{'Name', 'data', 'propre'; ...
                  'Scope', 'Local', {{'Local', 'Input', 'Output', 'Constant', 'Parameter', ...
                                      'Data Store Memory', 'Temporary', 'Imported', ...
                                      'Exported'}}; ...
                  'Port', 0, 'propre'; 'DataType', '', 'propre'; 'Props', proprietesDeDonnee(), ...
                  'propre'; 'UpdateMethod', 'Discrete', {{'Discrete', 'Continuous'}}; ...
                  'InitializeMethod', 'Expression', {{'Expression', 'Parameter', 'Not Needed'}}; ...
                  'Tunable', true, 'vrai'}; bouts(~strcmp(bouts(:, 1), 'Chart'), :)];
        case 'Event'
            f = [{'Name', 'event', 'propre'; 'Scope', 'Local', {{'Local', 'Input', 'Output'}}; ...
                  'Trigger', 'Function call', ...
                  {{'Function call', 'Rising', 'Falling', 'Either'}}; ...
                  'Port', 0, 'propre'}; bouts(~strcmp(bouts(:, 1), 'Chart'), :)];
    end
end

function p = proprietesDeDonnee()
    virgule = struct('ScalingMode', 'None', 'FractionLength', '0', 'Slope', '1', 'Bias', '0', ...
                     'Lock', false);
    p = struct('Type', struct('Method', 'Inherited', 'Primitive', 'double', 'BusObject', '', ...
                              'EnumType', '', 'Expression', '', 'Signed', true, ...
                              'WordLength', '16', 'Fixpt', virgule), ...
               'Array', struct('Size', '', 'IsDynamic', false, 'FirstIndex', '0'), ...
               'Complexity', 'Off', 'InitialValue', '', ...
               'Range', struct('Minimum', '', 'Maximum', ''), ...
               'ResolveToSignalObject', false, 'Unit', struct('Name', ''));
end

function e = neuf(classe)
    f = fiche(classe);
    e = struct('Classe', classe, 'Id', 0, 'Parent', 0);
    for k = 1:size(f, 1)
        if ~strcmp(f{k, 3}, 'lu')
            e.(f{k, 1}) = f{k, 2};
        end
    end
end

function [nom, admis] = propriete(classe, nom)
    if isstring(nom)
        nom = char(nom);
    end
    f = fiche(classe);
    k = find(strcmpi(f(:, 1), nom), 1);
    if isempty(k)
        error('Stateflow:API:UnknownProperty', ...
              'Stateflow.%s has no property ''%s'', or MatLibre does not support it.', ...
              classe, nom);
    end
    nom = f{k, 1};
    admis = f{k, 3};
end

function [e, k] = element(D, h, n)
    k = 0;
    e = D.chart;
    if n ~= 0
        k = exister(D, h, n);
        e = D.elements{k};
    end
end

function v = lire(h, n, nom)
    D = charger(h);
    e = element(D, h, n);
    nom = propriete(e.Classe, nom);
    switch nom
        case 'Id'
            % un numéro par objet de la session : la poignée du bloc, et le rang
            v = floor(h) * 1e5 + n;
        case 'SSIdNumber'
            v = n;
        case 'Chart'
            v = objet(h, D, 0);
        case 'Path'
            v = getfullname(h);
            if n ~= 0
                v = cheminDe(D, e.Parent, v);
            end
        case 'IsImplicitlyCommented'
            v = ~isempty(quiCommente(D, e));
        case 'IsCommented'
            v = e.IsExplicitlyCommented || ~isempty(quiCommente(D, e));
        case {'Source', 'Destination'}
            v = [];
            if e.(nom) ~= 0
                v = objet(h, D, e.(nom));
            end
        case {'SourceEndpoint', 'DestinationEndpoint', 'MidPoint'}
            v = pointDe(D, e, nom);
        case {'Trigger', 'Condition', 'ConditionAction', 'TransitionAction'}
            if strcmp(e.Classe, 'Event')
                v = e.Trigger;
            else
                [evenement, condition, action, aTransition] = etiquette(e.LabelString);
                parties = struct('Trigger', evenement, 'Condition', condition, ...
                                 'ConditionAction', action, 'TransitionAction', aTransition);
                v = parties.(nom);
            end
        case {'EntryAction', 'DuringAction', 'ExitAction'}
            a = actionsDe(e.LabelString);
            v = a.(nom);
        case 'BadIntersection'
            v = chevauche(D, e);
        case 'Type'
            if strcmp(e.Classe, 'State')
                v = 'OR';
                if strcmp(decompositionDe(D, e.Parent), 'PARALLEL_AND')
                    v = 'AND';
                end
            else
                v = e.Type;
            end
        case {'ExecutionOrder', 'Port'}
            v = find(valeurs(freres(D, e), 'Id') == n, 1);
            if isempty(v)
                v = 0;
            end
        case 'DataType'
            v = typeDe(e);
        case 'Name'
            v = e.Name;
            if n == 0
                v = get_param(h, 'Name');
            end
        otherwise
            v = e.(nom);
    end
end

function poser(h, n, nom, v)
    D = charger(h);
    [e, k] = element(D, h, n);
    [nom, admis] = propriete(e.Classe, nom);
    if isstring(v) && isscalar(v)
        v = char(v);
    end
    if strcmp(admis, 'lu')
        error('Stateflow:API:ReadOnlyProperty', ...
              'Property ''%s'' of Stateflow.%s is read-only.', nom, e.Classe);
    elseif iscell(admis)
        e.(nom) = choix(nom, v, admis{1});
    elseif isnumeric(admis)
        e.(nom) = vecteur(nom, v, admis);
    elseif strcmp(admis, 'texte')
        e.(nom) = texte(nom, v);
    elseif strcmp(admis, 'vrai')
        if ~(islogical(v) || isnumeric(v)) || ~isscalar(v)
            invalide(nom, 'true or false');
        end
        e.(nom) = logical(v);
    elseif strcmp(admis, 'nombre')
        e.(nom) = vecteur(nom, v, 1);
    elseif strcmp(admis, 'tout')
        e.(nom) = v;
    else
        [D, e] = poserPropre(D, h, e, nom, v);
        if isempty(e)
            return
        end
    end
    if n == 0
        D.chart = e;
        if strcmp(nom, 'ChartUpdate') && ~strcmp(e.ChartUpdate, 'DISCRETE')
            D.chart.SampleTime = '-1';
        end
    else
        D.elements{k} = e;
        if strcmp(nom, 'Position') && ~strcmp(e.Classe, 'Transition')
            D.elements{k}.Parent = contenant(D, e);
        end
        D = rattacher(D);
    end
    ranger(h, D);
    if n == 0 && any(strcmp(nom, {'ChartUpdate', 'SampleTime'}))
        set_param(h, 'SampleTime', D.chart.SampleTime);
    end
end

% Les propriétés qui en changent d'autres, ou se vérifient à part.
function [D, e] = poserPropre(D, h, e, nom, v)
    switch nom
        case 'Name'
            v = texte(nom, v);
            if strcmp(e.Classe, 'Chart')
                set_param(h, 'Name', v);
                e = [];
                return
            end
            if ~isvarname(v)
                error('Stateflow:API:InvalidName', ...
                      '''%s'' is not a valid name for a Stateflow.%s object.', v, e.Classe);
            end
            if strcmp(e.Classe, 'State')
                [~, suite] = nomEtSuite(e.LabelString);
                e.LabelString = [v suite];
            end
            e.Name = v;
        case 'LabelString'
            e.LabelString = texte(nom, v);
            e.Name = nomEtSuite(e.LabelString);
            if strcmp(e.Name, '?')
                e.Name = '';
            end
        case 'SampleTime'
            if isnumeric(v)
                v = mat2str(v);
            end
            if ~strcmp(e.ChartUpdate, 'DISCRETE') && ~strcmp(v, '-1')
                error('Stateflow:API:InvalidValue', ...
                      'SampleTime applies only when ChartUpdate is ''DISCRETE''.');
            end
            e.SampleTime = texte(nom, v);
        case {'Source', 'Destination'}
            e.(nom) = extremite(D, h, nom, v);
        case {'SourceOClock', 'DestinationOClock'}
            v = vecteur(nom, v, 1);
            if v < 0 || v > 12
                invalide(nom, 'a number between 0 and 12');
            end
            e.(nom) = v;
        case {'SourceEndpoint', 'DestinationEndpoint'}
            v = vecteur(nom, v, 2);
            bout = strrep(nom, 'Endpoint', '');
            e.(nom) = v;
            if e.(bout) ~= 0
                % sur un objet, l'extrémité suit son bord, à l'heure la plus proche
                centre = cadreDe(D, e.(bout)) * [1 0 .5 0; 0 1 0 .5].';
                e.([bout 'OClock']) = mod(atan2(v(1) - centre(1), centre(2) - v(2)) * 6 / pi, 12);
            end
        case 'MidPoint'
            e.MidPoint = vecteur(nom, v, 2);
        case 'Position'   % d'une jonction
            if ~isstruct(v) || ~isfield(v, 'Center') || ~isfield(v, 'Radius')
                invalide(nom, 'a structure with Center and Radius');
            end
            e.Position = struct('Center', vecteur('Position.Center', v.Center, 2), ...
                                'Radius', vecteur('Position.Radius', v.Radius, 1));
        case 'Props'
            modele = proprietesDeDonnee();
            if ~isstruct(v) || ~isequal(sort(fieldnames(v)), sort(fieldnames(modele)))
                invalide(nom, 'changed one field at a time: D.Props.InitialValue = ''0''');
            end
            v.Type.Method = choix('Props.Type.Method', v.Type.Method, ...
                {'Inherited', 'Built-in', 'Bus Object', 'Enumerated', 'Expression', 'Fixed point'});
            v.Type.Fixpt.ScalingMode = choix('Props.Type.Fixpt.ScalingMode', ...
                v.Type.Fixpt.ScalingMode, {'Binary point', 'Slope and bias', 'None'});
            v.InitialValue = enTexte(v.InitialValue);
            v.Array.Size = enTexte(v.Array.Size);
            v.Type.WordLength = enTexte(v.Type.WordLength);
            for champ = {'FractionLength', 'Slope', 'Bias'}
                v.Type.Fixpt.(champ{1}) = enTexte(v.Type.Fixpt.(champ{1}));
            end
            e.Props = v;
        case 'DataType'
            e.Props.Type = typePose(e.Props.Type, texte(nom, v));
        case {'ExecutionOrder', 'Port'}
            % L'élément prend ce rang parmi les siens, les autres se décalent.
            E = freres(D, e);
            rang = vecteur(nom, v, 1);
            if isempty(E) || ~any(rang == 1:numel(E))
                invalide(nom, sprintf('an integer between 1 and %d here', numel(E)));
            end
            ids = valeurs(E, 'Id');
            ids(ids == e.Id) = [];
            ids = [ids(1:rang - 1), e.Id, ids(rang:end)];
            for q = 1:numel(ids)
                D.elements{numeros(D) == ids(q)}.(nom) = q;
            end
            e.(nom) = rang;
    end
end

function n = extremite(D, h, nom, v)
    n = 0;
    if isempty(v)
        return
    end
    if ~(isa(v, 'Stateflow.State') || isa(v, 'Stateflow.Junction')) || numel(v) ~= 1
        invalide(nom, 'a Stateflow.State or Stateflow.Junction object, or []');
    end
    if v.Bloc ~= h
        invalide(nom, 'an object of the same chart');
    end
    n = v.Numero;
    exister(D, h, n);
end

function v = vecteur(nom, v, n)
    if ~isnumeric(v) || numel(v) ~= n || ~all(isfinite(v))
        invalide(nom, sprintf('a vector of %d number(s)', n));
    end
    v = reshape(double(v), 1, []);
end

function v = texte(nom, v)
    if ~ischar(v) || size(v, 1) > 1
        invalide(nom, 'text');
    end
end

function v = enTexte(v)
    if isstring(v)
        v = char(v);
    elseif isnumeric(v) || islogical(v)
        v = mat2str(double(v));
    end
    v = texte('Props', v);
end

function v = choix(nom, v, admis)
    k = [];
    if isstring(v) && isscalar(v)
        v = char(v);
    end
    if ischar(v)
        k = find(strcmpi(regexprep(v, '-', ' '), regexprep(admis, '-', ' ')), 1);
    end
    if isempty(k)
        invalide(nom, ['''' strjoin(admis, ''', ''') '''']);
    end
    v = admis{k};
end

function invalide(nom, attendu)
    error('Stateflow:API:InvalidValue', 'Property ''%s'' must be %s.', nom, attendu);
end

% --- le type d'une donnée -------------------------------------------------------

function t = typeDe(e)
    T = e.Props.Type;
    switch T.Method
        case 'Inherited'
            t = 'Inherit: Same as Simulink';
            if strcmp(e.Scope, 'Constant')
                t = 'double';
            elseif ~any(strcmp(e.Scope, {'Input', 'Output', 'Parameter'}))
                t = 'Inherit: From definition in chart';
            end
        case 'Built-in'
            t = T.Primitive;
        case 'Bus Object'
            t = ['Bus: ' T.BusObject];
        case 'Enumerated'
            t = ['Enum: ' T.EnumType];
        case 'Expression'
            t = T.Expression;
        otherwise
            t = sprintf('fixdt(%d,%s', T.Signed, T.WordLength);
            switch T.Fixpt.ScalingMode
                case 'Binary point'
                    t = [t ',' T.Fixpt.FractionLength];
                case 'Slope and bias'
                    t = [t ',' T.Fixpt.Slope ',' T.Fixpt.Bias];
            end
            t = [t ')'];
    end
end

function T = typePose(T, t)
    if any(strcmp(t, {'double', 'single', 'int8', 'int16', 'int32', 'int64', 'uint8', ...
                      'uint16', 'uint32', 'uint64', 'boolean', 'string'}))
        T.Method = 'Built-in';
        T.Primitive = t;
    elseif strncmp(t, 'Inherit', 7)
        T.Method = 'Inherited';
    elseif strncmp(t, 'Enum:', 5)
        T.Method = 'Enumerated';
        T.EnumType = strtrim(t(6:end));
    elseif strncmp(t, 'Bus:', 4)
        T.Method = 'Bus Object';
        T.BusObject = strtrim(t(5:end));
    else
        T.Method = 'Expression';
        T.Expression = t;
    end
end

% --- les étiquettes -------------------------------------------------------------

% « Nom », puis une barre ou une fin de ligne, puis les actions.
function [nom, suite] = nomEtSuite(t)
    fin = find(t == newline | t == '/', 1);
    if isempty(fin)
        fin = numel(t) + 1;
    end
    nom = strtrim(t(1:fin - 1));
    suite = t(fin:end);
end

% Les actions d'un état. Un préfixe en réunit plusieurs — « en, du: » —, et
% ce qui suit le nom sans préfixe vaut pour l'entrée et le séjour (page
% « Represent Operating Modes by Using States »).
function a = actionsDe(t)
    a = struct('EntryAction', '', 'DuringAction', '', 'ExitAction', '', 'Autre', '');
    [~, t] = nomEtSuite(t);
    if ~isempty(t)
        t = t(2:end);
    end
    mot = '(?:entry|en|during|du|exit|ex)';
    motif = ['(?<=^|[\s;,])(' mot '(?:\s*,\s*' mot ')*|on\s+[^:;\n]+|bind)\s*:'];
    [debuts, fins, tetes] = regexp(t, motif, 'start', 'end', 'tokens');
    debuts(end + 1) = numel(t) + 1;
    a = ajouterAction(a, {'en', 'du'}, t(1:debuts(1) - 1));
    for k = 1:numel(fins)
        a = ajouterAction(a, regexp(tetes{k}{1}, '\s*,\s*', 'split'), ...
                          t(fins(k) + 1:debuts(k + 1) - 1));
    end
end

function a = ajouterAction(a, quand, corps)
    corps = strtrim(corps);
    if isempty(corps)
        return
    end
    for q = quand
        switch q{1}(1:2)
            case 'en'
                champ = 'EntryAction';
            case 'du'
                champ = 'DuringAction';
            case 'ex'
                champ = 'ExitAction';
            otherwise
                champ = 'Autre';
        end
        a.(champ) = strtrim([a.(champ) newline corps]);
    end
end

function [evenement, condition, action, aTransition] = etiquette(t)
    [evenement, condition, action, aTransition] = matlibre_sf_etiquette(t);
end

% --- la place des choses ----------------------------------------------------------

function r = cadreDe(D, n)
    e = D.elements{numeros(D) == n};
    if strcmp(e.Classe, 'State')
        r = e.Position;
    else
        r = [e.Position.Center - e.Position.Radius, 2 * e.Position.Radius * [1 1]];
    end
end

% L'extrémité d'une transition : sur le bord de ce qu'elle touche, à l'heure
% que dit son OClock — midi en haut, trois heures à droite.
function p = pointDe(D, e, nom)
    if strcmp(nom, 'MidPoint')
        p = e.MidPoint;
        if isempty(p)
            p = (pointDe(D, e, 'SourceEndpoint') + pointDe(D, e, 'DestinationEndpoint')) / 2;
        end
        return
    end
    bout = strrep(nom, 'Endpoint', '');
    p = e.(nom);
    if e.(bout) == 0
        return
    end
    cadre = cadreDe(D, e.(bout));
    angle = e.([bout 'OClock']) * pi / 6;
    vers = [sin(angle), -cos(angle)];
    vers(abs(vers) < 1e-12) = 0;
    demi = cadre(3:4) / 2;
    if strcmp(D.elements{numeros(D) == e.(bout)}.Classe, 'Junction')
        p = cadre(1:2) + demi + vers .* demi;
    else
        p = cadre(1:2) + demi + vers * min(demi ./ abs(vers));
    end
end

% L'état qui contient E à sa place : le plus petit qui l'entoure, 0 si
% c'est le diagramme. Un état ne va pas dans ce qu'il contient.
function n = contenant(D, e)
    n = 0;
    r = cadreDe(D, e.Id);
    aire = Inf;
    for k = find(estClasse(D.elements, 'State'))
        s = D.elements{k};
        if s.Id == e.Id || any(ancetres(D, s.Id) == e.Id)
            continue
        end
        q = s.Position;
        if all(r(1:2) >= q(1:2)) && all(r(1:2) + r(3:4) <= q(1:2) + q(3:4)) && ...
           prod(q(3:4)) < aire && ~isequal(r, q)
            n = s.Id;
            aire = prod(q(3:4));
        end
    end
end

function oui = chevauche(D, e)
    oui = false;
    r = e.Position;
    for s = D.elements(estClasse(D.elements, 'State'))
        q = s{1}.Position;
        if s{1}.Id == e.Id || any(r(1:2) + r(3:4) <= q(1:2)) || any(q(1:2) + q(3:4) <= r(1:2))
            continue
        end
        dedans = all(r(1:2) > q(1:2)) && all(r(1:2) + r(3:4) < q(1:2) + q(3:4));
        autour = all(q(1:2) > r(1:2)) && all(q(1:2) + q(3:4) < r(1:2) + r(3:4));
        oui = oui || ~(dedans || autour);
    end
end

% --- l'arbre ---------------------------------------------------------------------

% N, puis ce qui le contient, jusqu'au diagramme, 0.
function c = ancetres(D, n)
    c = n;
    while c(end) ~= 0
        c(end + 1) = D.elements{numeros(D) == c(end)}.Parent; %#ok<AGROW>
    end
end

function c = cheminDe(D, n, racine)
    noms = {};
    for a = ancetres(D, n)
        if a ~= 0
            noms = [{D.elements{numeros(D) == a}.Name}, noms]; %#ok<AGROW>
        end
    end
    c = strjoin([{racine}, noms], '/');
end

function d = decompositionDe(D, n)
    d = D.chart.Decomposition;
    if n ~= 0
        d = D.elements{numeros(D) == n}.Decomposition;
    end
end

% Ce qui contient une transition est ce qui contient ses deux extrémités.
function D = rattacher(D)
    for k = find(estClasse(D.elements, 'Transition'))
        e = D.elements{k};
        if e.Destination == 0
            continue
        end
        c = ancetres(D, e.Destination);
        c = c(2:end);
        if e.Source ~= 0
            s = ancetres(D, e.Source);
            if ~any(c == e.Source)
                s = s(2:end);   % sinon une transition interne : la source la contient
            end
            c = c(ismember(c, s));
        end
        D.elements{k}.Parent = c(1);
    end
end

% Les éléments parmi lesquels E a un rang, dans l'ordre : les transitions
% de même source, les états d'un même parent parallèle, les données ou les
% événements d'une même portée. Un rang posé passe d'abord, puis l'ordre de
% création.
function F = freres(D, e)
    E = D.elements;
    F = {};
    switch e.Classe
        case 'Transition'
            F = E(estClasse(E, 'Transition'));
            F = F(valeurs(F, 'Source') == e.Source);
            if e.Source == 0
                F = F(valeurs(F, 'Parent') == e.Parent);
            end
            champ = 'ExecutionOrder';
        case 'State'
            if strcmp(decompositionDe(D, e.Parent), 'PARALLEL_AND')
                F = E(estClasse(E, 'State'));
                F = F(valeurs(F, 'Parent') == e.Parent);
            end
            champ = 'ExecutionOrder';
        case {'Data', 'Event'}
            if any(strcmp(e.Scope, {'Input', 'Output'}))
                F = E(estClasse(E, e.Classe));
                F = F(cellfun(@(x) strcmp(x.Scope, e.Scope), F));
            end
            champ = 'Port';
    end
    if numel(F) > 1
        rangs = valeurs(F, champ);
        rangs(rangs == 0) = Inf;
        [~, ordre] = sortrows([rangs; valeurs(F, 'Id')].');
        F = F(ordre);
    end
end

% Ce qui met E en commentaire sans qu'on l'ait demandé : ce qui le contient,
% ou, pour une transition, ses extrémités.
function ids = quiCommente(D, e)
    ids = [];
    regarder = ancetres(D, e.Parent);
    if strcmp(e.Classe, 'Transition')
        for bout = [e.Source, e.Destination]
            regarder = [regarder, ancetres(D, bout)]; %#ok<AGROW>
        end
    end
    for n = unique(regarder(regarder ~= 0))
        if D.elements{numeros(D) == n}.IsExplicitlyCommented
            ids(end + 1) = n; %#ok<AGROW>
        end
    end
end

% --- créer, supprimer, naviguer -----------------------------------------------------

function n = creer(h, parent, classe)
    D = charger(h);
    exister(D, h, parent);
    n = D.prochain;
    D.prochain = n + 1;
    e = neuf(classe);
    e.Id = n;
    e.Parent = parent;
    if any(strcmp(classe, {'Data', 'Event'}))
        % data, data1, data2... : le premier nom libre
        memes = D.elements(estClasse(D.elements, 'Data', 'Event'));
        pris = cellfun(@(x) x.Name, memes, 'UniformOutput', false);
        base = e.Name;
        k = 0;
        while any(strcmp(pris, e.Name))
            k = k + 1;
            e.Name = sprintf('%s%d', base, k);
        end
    elseif parent ~= 0 && ~strcmp(classe, 'Transition')
        coin = D.elements{numeros(D) == parent}.Position(1:2);   % dans le coin de son parent
        if strcmp(classe, 'State')
            e.Position(1:2) = coin;
        else
            e.Position.Center = coin + e.Position.Center;
        end
    end
    D.elements{end + 1} = e;
    ranger(h, D);
end

% Ce que contient un état supprimé passe à ce qui le contenait — sauf ses
% données et ses événements, qui partent avec lui (page « Create and Delete
% Stateflow Objects »). Ses transitions partent aussi : rien ne les tient.
function supprimer(h, n)
    if n == 0
        error('Stateflow:API:InvalidDelete', ...
              'A chart cannot be deleted by DELETE: delete its block with DELETE_BLOCK.');
    end
    D = charger(h);
    e = D.elements{exister(D, h, n)};
    garde = true(1, numel(D.elements));
    for k = 1:numel(D.elements)
        x = D.elements{k};
        touche = strcmp(x.Classe, 'Transition') && (x.Source == n || x.Destination == n);
        enfant = x.Parent == n;
        garde(k) = ~(x.Id == n || touche || (enfant && any(strcmp(x.Classe, {'Data', 'Event'}))));
        if enfant
            D.elements{k}.Parent = e.Parent;
        end
    end
    D.elements = D.elements(garde);
    ranger(h, rattacher(D));
end

function o = objet(h, D, n)
    if n == 0
        o = Stateflow.Chart(h, 0);
        return
    end
    classe = D.elements{exister(D, h, n)}.Classe;
    o = feval(['Stateflow.' classe], h, n);
end

% Les enfants d'un élément : états, transitions, jonctions, données,
% événements.
function ids = enfantsDe(D, n)
    ids = [];
    for classe = {'State', 'Transition', 'Junction', 'Data', 'Event'}
        E = D.elements(estClasse(D.elements, classe{1}));
        ids = [ids, valeurs(E(valeurs(E, 'Parent') == n), 'Id')]; %#ok<AGROW>
    end
end

function t = enTableau(h, D, ids)
    t = [];
    for n = ids
        t = [t; objet(h, D, n)]; %#ok<AGROW>
    end
end

function t = transitionsDe(h, n, genre)
    D = charger(h);
    exister(D, h, n);
    E = D.elements(estClasse(D.elements, 'Transition'));
    E = E(cellfun(@(e) retenir(D, e, n, genre), E));
    t = enTableau(h, D, valeurs(E, 'Id'));
end

function oui = retenir(D, e, n, genre)
    interne = e.Destination ~= 0 && any(ancetres(D, e.Destination) == n) && e.Destination ~= n;
    switch genre
        case 'defaut'
            oui = e.Source == 0 && e.Parent == n;
        case 'cible'
            oui = e.Destination == n;
        case 'interne'
            oui = e.Source == n && interne;
        case 'externe'
            oui = e.Source == n && ~interne;
        otherwise
            oui = e.Source == n;
    end
end

% --- chercher --------------------------------------------------------------------

function trouves = trouver(ou_, criteres)
    for k = 1:numel(criteres)
        if isstring(criteres{k}) && isscalar(criteres{k})
            criteres{k} = char(criteres{k});
        end
    end
    profondeur = Inf;
    k = find(cellfun(@(c) ischar(c) && strcmpi(c, '-depth'), criteres), 1);
    if ~isempty(k)
        if k == numel(criteres) || ~isnumeric(criteres{k + 1})
            refuser('-depth takes a number');
        end
        profondeur = criteres{k + 1};
        criteres(k:k + 1) = [];
        if k > 1 && k <= numel(criteres) + 1 && strcmp(criteres{k - 1}, '-and')
            criteres(k - 1) = [];
        end
    end
    liste = {};
    for c = candidats(ou_, profondeur)
        if isempty(criteres) || ou(c{1}, criteres, false)
            liste{end + 1, 1} = c{1}; %#ok<AGROW>
        end
    end
    trouves = [];
    if isempty(liste)
        return
    end
    flux = cellfun(@(x) isa(x, 'matlibre_sf_vue'), liste);
    if any(flux) && ~all(flux)
        trouves = liste;   % des blocs et des objets de Stateflow : une cellule
    else
        for k = 1:numel(liste)
            trouves = [trouves; liste{k}]; %#ok<AGROW>
        end
    end
end

% L'objet lui-même, niveau 0, puis ce qu'il contient.
function liste = candidats(o, profondeur)
    if isa(o, 'matlibre_sf_vue')
        D = charger(o.Bloc);
        exister(D, o.Bloc, o.Numero);
        liste = descendre(o.Bloc, D, o.Numero, profondeur);
        return
    end
    liste = {};
    if isempty(o)
        for nom = reshape(matlibre_sl_ouverts('noms'), 1, [])
            if profondeur >= 1
                liste = [liste, candidats(get_param(nom{1}, 'Object'), profondeur - 1)]; %#ok<AGROW>
            end
        end
        return
    end
    liste = {o};
    if profondeur < 1
        return
    end
    if isa(o, 'Simulink.Block') && strcmp(o.BlockType, 'Chart')
        if ~isempty(o.Diagramme)
            liste = [liste, descendre(o.Handle, charger(o.Handle), 0, profondeur - 1)];
        end
        return
    end
    for fils = reshape(o.getChildren(), 1, [])
        liste = [liste, candidats(fils, profondeur - 1)]; %#ok<AGROW>
    end
end

function liste = descendre(h, D, n, profondeur)
    liste = {objet(h, D, n)};
    if profondeur >= 1
        for e = enfantsDe(D, n)
            liste = [liste, descendre(h, D, e, profondeur - 1)]; %#ok<AGROW>
        end
    end
end

% '-and' lie plus fort que '-or' et '-xor', qui s'associent à droite.
function [vrai, motif] = ou(o, c, motif)
    k = 1;
    while k <= numel(c) && ~(ischar(c{k}) && any(strcmpi(c{k}, {'-or', '-xor'})))
        k = k + taille(c, k);
    end
    [vrai, motif] = et(o, c(1:min(k, numel(c) + 1) - 1), motif);
    if k <= numel(c)
        droite = ou(o, c(k + 1:end), motif);
        if strcmpi(c{k}, '-or')
            vrai = vrai || droite;
        else
            vrai = xor(vrai, droite);
        end
    end
end

function [vrai, motif] = et(o, c, motif)
    if isempty(c)
        refuser('a logical operator has nothing on one side');
    end
    vrai = true;
    k = 1;
    while k <= numel(c)
        nier = false;
        while k <= numel(c) && any(strcmpi(char(c{k}), {'-and', '-not', '-regexp'}))
            nier = xor(nier, strcmpi(c{k}, '-not'));
            motif = motif || strcmpi(c{k}, '-regexp');
            k = k + 1;
        end
        if k >= numel(c)
            refuser('a search criterion is missing');
        end
        vrai = xor(critere(o, c{k}, c{k + 1}, motif), nier) && vrai;
        k = k + 2;
    end
end

function n = taille(c, k)
    if ~ischar(c{k})
        refuser('search criteria are name-value pairs');
    end
    n = 2;
    if any(strcmpi(c{k}, {'-and', '-not', '-regexp'}))
        n = 1;
    elseif k == numel(c)
        refuser(sprintf('''%s'' has no value', c{k}));
    end
end

function oui = critere(o, nom, v, motif)
    switch lower(nom)
        case '-isa'
            if isa(v, 'meta.class')
                v = v.Name;
            end
            oui = isa(o, char(v));
        case '-property'
            oui = aPropriete(o, char(v));
        case '-method'
            oui = any(strcmp(methods(o), char(v)));
        case '-function'
            oui = false;
            try
                oui = logical(v(o));
            catch
                % l'objet n'a pas ce que la fonction lit
            end
        otherwise
            if nom(1) == '-'
                refuser(sprintf('unknown option ''%s''', nom));
            end
            oui = aPropriete(o, nom);
            if oui
                lue = o.(nom);
                if motif
                    oui = ischar(lue) && ~isempty(regexp(lue, char(v), 'once'));
                else
                    oui = isequal(lue, v);
                end
            end
    end
end

function oui = aPropriete(o, nom)
    if isa(o, 'matlibre_sf_vue')
        f = fiche(strrep(class(o), 'Stateflow.', ''));
        oui = any(strcmpi(f(:, 1), nom));
        return
    end
    oui = true;
    try
        get_param(o.Handle, nom);
    catch
        oui = false;
    end
end

function refuser(pourquoi)
    error('Stateflow:API:InvalidFindArguments', 'FIND(LOCATION,CRITERIA): %s.', pourquoi);
end

% --- les ports, et la machine du moteur ----------------------------------------------

function [ne, ns, declencheur] = ports(texte)
    ne = 0;
    ns = 0;
    declencheur = false;
    try
        D = decoder(texte, '');
    catch
        return   % la compilation le refusera en nommant le bloc
    end
    for e = D.elements
        if any(strcmp(e{1}.Classe, {'Data', 'Event'}))
            ns = ns + strcmp(e{1}.Scope, 'Output');
            if strcmp(e{1}.Scope, 'Input')
                ne = ne + strcmp(e{1}.Classe, 'Data');
                declencheur = declencheur || strcmp(e{1}.Classe, 'Event');
            end
        end
    end
    ne = ne + declencheur;
end

function pasPris(chemin, quoi)
    error('Simulink:blocks:ChartUnsupported', ...
          'The chart of block ''%s'' uses %s, which MatLibre does not simulate.', chemin, quoi);
end

function fautif(chemin, quoi, varargin)
    error('Simulink:blocks:ChartError', 'The chart of block ''%s'' %s.', chemin, ...
          sprintf(quoi, varargin{:}));
end

function G = machine(texte, chemin)
    D = decoder(texte, chemin);
    c = D.chart;
    if c.EnableNonTerminalStates
        pasPris(chemin, 'super step semantics');
    elseif strcmp(c.ChartUpdate, 'CONTINUOUS')
        pasPris(chemin, 'continuous-time updates');
    elseif ~strcmp(c.StateMachineType, 'Classic')
        pasPris(chemin, [c.StateMachineType ' semantics']);
    end
    D = sansCommentaires(D);
    E = D.elements;
    m = sfchart(chemin);
    [G, m] = donnees(D, m, chemin);
    G.depart = c.ExecuteAtInitialization;
    G.reinitialiser = c.InitializeOutput;
    etats = E(estClasse(E, 'State'));
    if isempty(etats)
        error('Simulink:blocks:ChartNoState', 'The chart of block ''%s'' has no state.', chemin);
    end
    [m, noms] = ajouterEtats(m, D, 0, '', containers.Map('KeyType', 'double', ...
                                                         'ValueType', 'any'), chemin);
    if strcmp(c.Decomposition, 'PARALLEL_AND')
        m = sfdecomposition(m, '', 'parallel');
    end
    for J = E(estClasse(E, 'Junction'))
        J = J{1}; %#ok<FXSET>
        if strcmp(J.Type, 'CONNECTIVE')
            noms(J.Id) = sprintf('jonction%d', J.Id);
            m = sfjunction(m, noms(J.Id));
        elseif J.Parent == 0
            fautif(chemin, 'has a history junction outside any state');
        else
            m = sfhistory(m, noms(J.Parent));
        end
    end
    G.machine = transitions(m, D, noms, chemin);
end

% Sans ce qui est en commentaire, seul ou avec ce qui le contient.
function D = sansCommentaires(D)
    garde = true(1, numel(D.elements));
    for k = 1:numel(D.elements)
        e = D.elements{k};
        seul = isfield(e, 'IsExplicitlyCommented') && e.IsExplicitlyCommented;
        garde(k) = ~seul && isempty(quiCommente(D, e));
    end
    D.elements = D.elements(garde);
end

% Les données et les événements : les entrées et les sorties dans l'ordre
% de leurs ports, et la valeur de départ de chaque nom.
function [G, m] = donnees(D, m, chemin)
    E = D.elements;
    G = struct('entrees', {{}}, 'sorties', {{}}, 'contexte', struct(), 'types', struct());
    liste = E(estClasse(E, 'Data', 'Event'));
    noms = cellfun(@(e) e.Name, liste, 'UniformOutput', false);
    for e = liste
        e = e{1}; %#ok<FXSET>
        if sum(strcmp(noms, e.Name)) > 1
            fautif(chemin, 'has two symbols named ''%s''', e.Name);
        end
    end
    for portee = {'Input', 'Output'}
        for classe = {'Data', 'Event'}
            F = E(estClasse(E, classe{1}));
            F = F(cellfun(@(x) strcmp(x.Scope, portee{1}), F));
            if isempty(F)
                continue
            end
            for e = freres(D, F{1})
                if strcmp(classe{1}, 'Event')
                    m = sfevent(m, e{1}.Name, portee{1}, e{1}.Trigger);
                elseif strcmp(portee{1}, 'Input')
                    G.entrees{end + 1} = e{1}.Name;
                else
                    G.sorties{end + 1} = e{1}.Name;
                end
            end
        end
    end
    for e = liste
        e = e{1}; %#ok<FXSET>
        if strcmp(e.Classe, 'Event')
            if strcmp(e.Scope, 'Local')
                pasPris(chemin, sprintf('local event ''%s''', e.Name));
            end
            continue
        end
        if ~any(strcmp(e.Scope, {'Local', 'Input', 'Output', 'Constant', 'Parameter'}))
            pasPris(chemin, sprintf('data ''%s'' of scope ''%s''', e.Name, e.Scope));
        end
        [G.contexte.(e.Name), type] = valeurDeDepart(e, chemin);
        if ~isempty(type) && ~strcmp(e.Scope, 'Input')
            G.types.(e.Name) = type;
        end
    end
end

function [v, type] = valeurDeDepart(e, chemin)
    v = 0;
    if strcmp(e.Scope, 'Parameter') || strcmp(e.InitializeMethod, 'Parameter')
        [trouve, v] = matlibre_sl_espace('valeur', chemin, e.Name);
        if ~trouve
            fautif(chemin, ['reads parameter ''%s'', which no variable of the model, of its ' ...
                            'data dictionary or of the base workspace defines'], e.Name);
        end
        if isa(v, 'Simulink.Parameter')
            v = v.Value;
        end
    elseif ~isempty(strtrim(e.Props.InitialValue)) && ~strcmp(e.Scope, 'Input')
        v = evaluer(e, e.Props.InitialValue, 'initial value', chemin);
    end
    if ~isempty(strtrim(e.Props.Array.Size)) && ~strcmp(strtrim(e.Props.Array.Size), '-1')
        d = evaluer(e, e.Props.Array.Size, 'size', chemin);
        if isscalar(d)
            d = [d 1];
        end
        if isscalar(v)
            v = repmat(v, d);
        elseif ~isequal(size(v), reshape(d, 1, []))
            fautif(chemin, 'gives data ''%s'' an initial value of another size', e.Name);
        end
    end
    type = '';
    T = e.Props.Type;
    switch T.Method
        case 'Inherited'
            return
        case 'Built-in'
            type = strrep(T.Primitive, 'boolean', 'logical');
            if strcmp(type, 'string')
                pasPris(chemin, sprintf('string data ''%s''', e.Name));
            end
        case {'Fixed point', 'Expression'}
            type = evaluer(e, typeDe(e), 'type', chemin);
            if ischar(type) || isstring(type)
                type = strrep(char(type), 'boolean', 'logical');
            end
        otherwise
            pasPris(chemin, sprintf('data ''%s'' of type ''%s''', e.Name, typeDe(e)));
    end
    v = matlibre_sf_typer(v, type);
end

function v = evaluer(e, texte, quoi, chemin)
    try
        v = evalin('base', texte);
    catch err
        fautif(chemin, 'cannot evaluate the %s of data ''%s'', ''%s'': %s', quoi, e.Name, ...
               texte, err.message);
    end
end

function [m, noms] = ajouterEtats(m, D, parent, prefixe, noms, chemin)
    F = D.elements(estClasse(D.elements, 'State'));
    F = F(valeurs(F, 'Parent') == parent);
    if ~isempty(F) && strcmp(decompositionDe(D, parent), 'PARALLEL_AND')
        F = freres(D, F{1});
    end
    tous = cellfun(@(e) e.Name, F, 'UniformOutput', false);
    for e = F
        e = e{1}; %#ok<FXSET>
        if ~isvarname(e.Name)
            fautif(chemin, 'has a state without a valid name: ''%s''', e.LabelString);
        elseif sum(strcmp(tous, e.Name)) > 1
            fautif(chemin, 'has two states named ''%s'' at the same level', e.Name);
        end
        nom = [prefixe e.Name];
        noms(e.Id) = nom;
        a = actionsDe(e.LabelString);
        if ~isempty(a.Autre)
            pasPris(chemin, sprintf('an ''on'' or ''bind'' action in state ''%s''', nom));
        end
        m = sfstate(m, nom, a.EntryAction, a.DuringAction, a.ExitAction);
        [m, noms] = ajouterEtats(m, D, e.Id, [nom '.'], noms, chemin);
        if strcmp(e.Decomposition, 'PARALLEL_AND')
            m = sfdecomposition(m, nom, 'parallel');
        end
    end
end

function m = transitions(m, D, noms, chemin)
    E = D.elements;
    T = E(estClasse(E, 'Transition'));
    evenements = E(estClasse(E, 'Event'));
    connus = cellfun(@(e) e.Name, evenements, 'UniformOutput', false);
    for t = T
        t = t{1}; %#ok<FXSET>
        if t.Destination == 0
            fautif(chemin, 'has a transition without destination, ''%s''', t.LabelString);
        elseif t.Source ~= 0 && t.Source ~= t.Destination && ...
               (any(ancetres(D, t.Destination) == t.Source) || ...
                any(ancetres(D, t.Source) == t.Destination))
            pasPris(chemin, 'a transition between a state and one that contains it');
        end
        declencheur = etiquette(t.LabelString);
        if ~isempty(declencheur) && ~any(strcmp(connus, declencheur))
            fautif(chemin, ['has a transition triggered by ''%s'', which is not one of its ' ...
                            'events'], declencheur);
        end
    end
    etats = E(estClasse(E, 'State'));
    for p = unique([0, valeurs(etats, 'Id')])
        fils = etats(valeurs(etats, 'Parent') == p);
        if isempty(fils) || strcmp(decompositionDe(D, p), 'PARALLEL_AND')
            continue
        end
        d = T(valeurs(T, 'Source') == 0 & valeurs(T, 'Parent') == p);
        ou_ = 'the chart';
        if p ~= 0
            ou_ = ['state ''' noms(p) ''''];
        end
        if isempty(d)
            fautif(chemin, 'has no default transition in %s', ou_);
        elseif numel(d) > 1 || ~isempty(strtrim(d{1}.LabelString)) || ...
               ~any(valeurs(fils, 'Id') == d{1}.Destination)
            pasPris(chemin, ['a default transition with a label, a junction or an ' ...
                             'alternative in ' ou_]);
        end
        m = sfdefault(m, noms(d{1}.Destination));
    end
    T = T(valeurs(T, 'Source') ~= 0);
    for s = unique(valeurs(T, 'Source'))
        F = T(valeurs(T, 'Source') == s);
        for t = freres(D, F{1})
            m = sftransition(m, noms(s), noms(t{1}.Destination), t{1}.LabelString);
        end
    end
end
