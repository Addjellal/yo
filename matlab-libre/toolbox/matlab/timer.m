classdef timer < matlab.mixin.SetGet
%TIMER Minuterie : exécuter des commandes plus tard, ou à intervalles.
%   T = TIMER crée une minuterie. T = TIMER('Nom',VALEUR,...) règle ses
%   propriétés, qui se lisent et s'écrivent ensuite par T.Nom, GET et SET.
%   Il faut donner TimerFcn avant de la démarrer par START(T).
%
%   Ce qu'elle appelle — une fonction F(T,EVENEMENT), une cellule
%   {F,ARG,...} qui ajoute des arguments, ou un texte évalué dans l'espace
%   de base. EVENEMENT.Type est le nom du rappel, EVENEMENT.Data.time le
%   vecteur de date de son départ :
%      TimerFcn    à chaque échéance
%      StartFcn    au démarrage, avant le premier TimerFcn
%      StopFcn     à l'arrêt : STOP, la dernière exécution, une erreur
%      ErrorFcn    quand un rappel échoue, avant StopFcn
%
%   Quand elle l'appelle :
%      StartDelay     secondes entre START et le premier TimerFcn (0)
%      Period         secondes entre deux TimerFcn (1)
%      TasksToExecute nombre de TimerFcn (Inf)
%      ExecutionMode  'singleShot' (un seul), 'fixedRate' (Period compte
%                     de l'entrée dans la file), 'fixedDelay' (du début du
%                     rappel) ou 'fixedSpacing' (de sa fin)
%      BusyMode       en 'fixedRate', quand un rappel dure plus que Period :
%                     'drop' saute les tours manqués, 'queue' les rattrape,
%                     'error' appelle ErrorFcn et arrête
%   StartDelay, ExecutionMode et BusyMode ne changent pas en marche.
%
%   Ce qu'elle dit : Running ('on' ou 'off'), TasksExecuted, InstantPeriod
%   (secondes entre les deux derniers TimerFcn), AveragePeriod, Type. Et
%   Name, Tag, UserData, ObjectVisibility ('off' la cache à TIMERFIND).
%
%   Un rappel ne coupe pas une commande en cours : il part à l'invite, ou
%   dans PAUSE, DRAWNOW, UIWAIT et WAIT. Effacer la variable n'arrête pas la
%   minuterie : TIMERFIND la retrouve, DELETE(T) la supprime.
%
%   Méthodes : START, STARTAT, STOP, WAIT, DELETE, GET, SET, ISVALID.
%
%   Exemple :
%      t = timer('TimerFcn', @(t, e) fprintf('tour %d\n', t.TasksExecuted), ...
%                'ExecutionMode', 'fixedRate', 'Period', 0.05, 'TasksToExecute', 3);
%      start(t)
%      wait(t)                         % tour 1, tour 2, tour 3
%      t.TasksExecuted                 % 3
%      delete(t)
%
%   Voir aussi TIMERFIND, TIMERFINDALL, PAUSE, DRAWNOW, TIC.
    properties (SetAccess = private)
        AveragePeriod = NaN
    end
    properties
        BusyMode = 'drop'
        ErrorFcn = ''
        ExecutionMode = 'singleShot'
    end
    properties (SetAccess = private)
        InstantPeriod = NaN
    end
    properties
        Name = ''
        ObjectVisibility = 'on'
        Period = 1
    end
    properties (SetAccess = private)
        Running = 'off'
    end
    properties
        StartDelay = 0
        StartFcn = ''
        StopFcn = ''
        Tag = ''
    end
    properties (SetAccess = private)
        TasksExecuted = 0
    end
    properties
        TasksToExecute = Inf
        TimerFcn = ''
    end
    properties (SetAccess = private)
        Type = 'timer'
    end
    properties
        UserData = []
    end

    methods
        function t = timer(varargin)
            if nargin > 0
                set(t, varargin{:});
            end
            % « timer-i, where i is a number indicating the ith timer object
            % created this session ».
            rang = matlibre_minuterie('creer', t);
            if isempty(t.Name)
                t.Name = sprintf('timer-%d', rang);
            end
        end

        function start(t)
        %START Démarre la minuterie, ou chacune de celles du tableau.
            for k = 1:numel(t)
                matlibre_minuterie('lancer', t(k), t(k).StartDelay);
            end
        end

        function startat(t, varargin)
        %STARTAT Démarre, le premier TimerFcn à l'heure dite.
        %   STARTAT(T,HEURE) : un datetime, un numéro de jour, un vecteur de
        %   date ou un texte ; un tableau d'heures en donne une à chaque
        %   minuterie. STARTAT(T,A,M,J) et STARTAT(T,A,M,J,H,MN,S).
        %   StartFcn part tout de suite. L'heure est à 25 jours au plus.
            if nargin < 2
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            heures = enHeures(varargin);
            if numel(heures) ~= 1 && numel(heures) ~= numel(t)
                error('MATLAB:timer:startat', ...
                      'firingTime must be a scalar or have one element per timer object.');
            end
            delais = seconds(heures - datetime('now'));
            if any(~(abs(delais) <= 25 * 86400))
                error('MATLAB:timer:startat', ...
                      'firingTime must be within 25 days of the current time.');
            end
            for k = 1:numel(t)
                % le délai se compte au lancement : le StartFcn d'une minuterie
                % ne retarde pas l'heure des suivantes
                delai = seconds(heures(min(k, end)) - datetime('now'));
                matlibre_minuterie('lancer', t(k), max(0, delai));
            end
        end

        function stop(t)
        %STOP Arrête la minuterie, ou chacune de celles du tableau.
            for k = 1:numel(t)
                matlibre_minuterie('arreter', t(k));
            end
        end

        function wait(t)
        %WAIT Attend que la minuterie, ou toutes celles du tableau, s'arrête.
            matlibre_minuterie('attendre', t);
        end

        function varargout = set(t, varargin)
        %SET Règle des propriétés, ou rend les valeurs possibles.
            if nargin == 1
                possibles = set@matlab.mixin.SetGet(t);
                for nom = {'BusyMode', 'ExecutionMode', 'ObjectVisibility'}
                    possibles.(nom{1}) = valeursPermises(nom{1});
                end
                if nargout > 0
                    varargout{1} = possibles;
                else
                    disp(possibles);
                end
                return
            end
            if nargin == 2 && (ischar(varargin{1}) || isstring(varargin{1}))
                varargout{1} = set@matlab.mixin.SetGet(t, varargin{1});
                for nom = {'BusyMode', 'ExecutionMode', 'ObjectVisibility'}
                    if strncmpi(nom{1}, varargin{1}, strlength(varargin{1}))
                        varargout{1} = valeursPermises(nom{1});
                    end
                end
                return
            end
            % « A = get(t) » puis « set(t,A) » rétablit les propriétés : celles
            % qui ne se règlent pas n'y comptent pas.
            k = 1;
            while k <= numel(varargin)
                if isstruct(varargin{k})
                    lues = intersect(fieldnames(varargin{k}), {'AveragePeriod', ...
                                     'InstantPeriod', 'Running', 'TasksExecuted', 'Type'});
                    varargin{k} = rmfield(varargin{k}, lues);
                    k = k + 1;
                else
                    k = k + 2;
                end
            end
            set@matlab.mixin.SetGet(t, varargin{:});
        end

        function disp(t)
            if isscalar(t)
                montrerUne(t);
            elseif isempty(t)
                fprintf('  %s empty timer array\n', strjoin(string(size(t)), 'x'));
            else
                montrerTableau(t);
            end
        end

        function set.BusyMode(t, v)
            exigerArret(t, 'BusyMode');
            t.BusyMode = valeurPermise('BusyMode', v);
        end
        function set.ExecutionMode(t, v)
            exigerArret(t, 'ExecutionMode');
            t.ExecutionMode = valeurPermise('ExecutionMode', v);
        end
        function set.ObjectVisibility(t, v)
            t.ObjectVisibility = valeurPermise('ObjectVisibility', v);
        end
        function set.StartDelay(t, v)
            exigerArret(t, 'StartDelay');
            t.StartDelay = nombre('StartDelay', v, v >= 0 & v < Inf, ...
                                  'a number greater than or equal to 0');
        end
        function set.Period(t, v)
            t.Period = nombre('Period', v, v >= 0.001 & v < Inf, ...
                              'a number of seconds, 0.001 at least');
        end
        function set.TasksToExecute(t, v)
            t.TasksToExecute = nombre('TasksToExecute', v, v > 0, 'a number greater than 0');
        end
        function set.Name(t, v)
            t.Name = unTexte('Name', v);
        end
        function set.Tag(t, v)
            t.Tag = unTexte('Tag', v);
        end
        function set.TimerFcn(t, v)
            t.TimerFcn = unRappel('TimerFcn', v);
        end
        function set.StartFcn(t, v)
            t.StartFcn = unRappel('StartFcn', v);
        end
        function set.StopFcn(t, v)
            t.StopFcn = unRappel('StopFcn', v);
        end
        function set.ErrorFcn(t, v)
            t.ErrorFcn = unRappel('ErrorFcn', v);
        end
    end
end

function v = valeursPermises(nom)
    switch nom
        case 'BusyMode'
            v = {'drop'; 'error'; 'queue'};
        case 'ExecutionMode'
            v = {'singleShot'; 'fixedSpacing'; 'fixedDelay'; 'fixedRate'};
        otherwise
            v = {'on'; 'off'};
    end
end

function v = valeurPermise(nom, v)
    permises = valeursPermises(nom);
    rang = [];
    if ischar(v) || (isstring(v) && isscalar(v))
        rang = find(strcmpi(char(v), permises));
    end
    if isempty(rang)
        error(['MATLAB:timer:bad' nom], ...
              'Invalid value for the %s property. Valid values are: %s.', ...
              nom, strjoin(strcat('''', permises', ''''), ', '));
    end
    v = permises{rang};
end

% BusyMode, ExecutionMode et StartDelay : « When Running is on, this property
% is read-only. »
function exigerArret(t, nom)
    if strcmp(t.Running, 'on')
        error('MATLAB:timer:readonly', ...
              'The %s property is read-only while the timer object is running.', nom);
    end
end

function v = nombre(nom, v, permis, attendu)
    if ~((isnumeric(v) || islogical(v)) && isscalar(v) && isreal(v) && all(permis))
        error(['MATLAB:timer:bad' nom], 'The %s property must be %s.', nom, attendu);
    end
    v = double(v);
end

function v = unTexte(nom, v)
    if isstring(v) && isscalar(v)
        v = char(v);
    elseif ~ischar(v)
        error(['MATLAB:timer:bad' nom], ...
              'The %s property must be a character vector or a string scalar.', nom);
    end
end

% « character vector | string scalar | function handle | cell array »
function v = unRappel(nom, v)
    if isstring(v) && isscalar(v)
        v = char(v);
    end
    if isempty(v)
        v = '';
    elseif iscell(v)
        bon = ischar(v{1}) || isa(v{1}, 'function_handle') || isstring(v{1});
        if ~bon
            v = [];
        end
    elseif ~(ischar(v) || (isa(v, 'function_handle') && isscalar(v)))
        v = [];
    end
    if isnumeric(v)
        error(['MATLAB:timer:bad' nom], ['The %s property must be a character vector, ' ...
              'a string scalar, a function handle or a cell array that starts with one.'], nom);
    end
end

% Les heures de STARTAT, en datetime.
function h = enHeures(args)
    if numel(args) > 1
        if ~any(numel(args) == [3 6])
            error('MATLAB:timer:startat', ...
                  'Specify the year, month and day, or the year to the second.');
        end
        n = cellfun(@double, args);
        % « Month values less than 1 are set to 1. Other arguments can wrap. »
        n(2) = max(1, n(2));
        n(end + 1:6) = 0;
        h = datetime(n(1), n(2), n(3), n(4), n(5), n(6));
        return
    end
    h = args{1};
    if isdatetime(h)
        return
    elseif isnumeric(h)
        if any(size(h, 2) == [3 6]) && all(h(:, 2) <= 12)   % des vecteurs de date
            h = datetime(double(h));
        else
            h = datetime(double(h), 'ConvertFrom', 'datenum');
        end
        return
    end
    textes = cellstr(h);
    h = datetime(zeros(1, numel(textes)), 0, 0);
    for k = 1:numel(textes)
        % Une heure sans date (« 15:45:17 ») est celle d'aujourd'hui.
        if ~isempty(regexp(textes{k}, '^\s*\d{1,2}:\d', 'once'))
            v = datevec(textes{k});
            h(k) = datetime('today') + hours(v(4)) + minutes(v(5)) + seconds(v(6));
        else
            h(k) = datetime(datevec(textes{k}));
        end
    end
end

function montrerUne(t)
    if ~isvalid(t)
        fprintf('  handle to deleted timer\n');
        return
    end
    fprintf('   Timer Object: %s\n\n   Timer Settings\n', t.Name);
    fprintf('%19s: %s\n', 'ExecutionMode', t.ExecutionMode, 'Period', num2str(t.Period), ...
            'BusyMode', t.BusyMode, 'Running', t.Running);
    fprintf('\n   Callbacks\n');
    fprintf('%19s: %s\n', 'TimerFcn', texteRappel(t.TimerFcn), 'ErrorFcn', ...
            texteRappel(t.ErrorFcn), 'StartFcn', texteRappel(t.StartFcn), 'StopFcn', ...
            texteRappel(t.StopFcn));
end

function montrerTableau(t)
    ligne = '   %-8s%-16s%-9s%-24s%s\n';
    fprintf(['Timer Object Array\n\n' ligne], 'Index:', 'ExecutionMode:', 'Period:', ...
            'TimerFcn:', 'Name:');
    for k = 1:numel(t)
        if isvalid(t(k))
            fprintf(ligne, num2str(k), t(k).ExecutionMode, num2str(t(k).Period), ...
                    texteRappel(t(k).TimerFcn), t(k).Name);
        else
            fprintf('   %-8shandle to deleted timer\n', num2str(k));
        end
    end
end

function s = texteRappel(f)
    if isa(f, 'function_handle')
        s = func2str(f);
        if s(1) ~= '@'
            s = ['@' s];
        end
    elseif iscell(f)
        s = sprintf('%dx%d cell array', size(f, 1), size(f, 2));
    else
        s = ['''' f ''''];
    end
end
