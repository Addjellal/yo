% L'objet TIMER, TIMERFIND et TIMERFINDALL, comme les décrivent les pages de
% MathWorks : propriétés, rappels, modes d'exécution, conflits.
delete(timerfindall);
global journalMinuteries
journalMinuteries = {};

%% ------------------------------------------------------------ propriétés
t = timer;
s = get(t);
assert(strcmp(s.ExecutionMode, 'singleShot') && strcmp(s.BusyMode, 'drop'));
assert(s.Period == 1 && s.StartDelay == 0 && strcmp(s.Running, 'off'));
assert(strcmp(s.ObjectVisibility, 'on') && strcmp(s.Type, 'timer'));
assert(isnan(s.AveragePeriod) && isnan(s.InstantPeriod) && s.TasksExecuted == 0);
assert(~isempty(regexp(t.Name, '^timer-\d+$', 'once')));
u = timer('Name', "essai", 'Period', 2, ExecutionMode='FixedRate', TimerFcn="disp(1)");
assert(strcmp(u.Name, 'essai') && u.Period == 2 && strcmp(u.ExecutionMode, 'fixedRate'));
assert(ischar(u.TimerFcn) && strcmp(u.TimerFcn, 'disp(1)'));
v = timer;
assert(sscanf(v.Name, 'timer-%d') == sscanf(t.Name, 'timer-%d') + 2, 'le i-ieme cree');
refuse(@() set(t, 'Period', 0), 'Period');
refuse(@() set(t, 'StartDelay', -1), 'greater than or equal to 0');
refuse(@() set(t, 'TasksToExecute', 0), 'greater than 0');
refuse(@() set(t, 'ExecutionMode', 'vite'), '''fixedRate''');
refuse(@() set(t, 'TimerFcn', 3), 'function handle');
refuse(@() poser(t, 'Running', 'on'), 'Running');
refuse(@() poser(t, 'TasksExecuted', 1), 'TasksExecuted');
refuse(@() set(t, 'Running', 'on'), 'Running');
refuse(@() timer('TasksExecuted', 5), 'TasksExecuted');
assert(isequal(set(t, 'ExecutionMode'), ...
               {'singleShot'; 'fixedSpacing'; 'fixedDelay'; 'fixedRate'}));
assert(isequal(size(set(t, 'BusyMode')), [3 1]) && isequal(set(t, 'Tag'), {}));
% « A = get(t) » garde les réglages, « set(t,A) » les rétablit.
a = get(u);
u.Period = 5; u.Tag = 'autre';
set(u, a);
assert(u.Period == 2 && isempty(u.Tag));

%% ------------------------------------------------- timerfind, timerfindall
assert(isequal(timerfind, [t u v]) && isequal(timerfindall, [t u v]));
u.ObjectVisibility = 'off';
assert(isequal(timerfind, [t v]) && numel(timerfindall) == 3 && isvalid(u));
assert(isempty(timerfind('Name', 'essai')) && isequal(timerfindall('Name', 'essai'), u));
v.Tag = 'a'; v.UserData = [1 2 3];
assert(isequal(timerfind('Tag', 'a'), v) && isequal(timerfind('tag', "a", 'Period', 1), v));
assert(isequal(timerfind(struct('Tag', 'a', 'UserData', [1 2 3])), v));
assert(isequal(timerfind('Tag', ''), t), 'une valeur vide trouve les proprietes vides');
assert(isequal(timerfindall([t u], 'Period', 1), t));
assert(isequal(timerfind ~= t, [false true]));
nom = v.Name;
clear v
v = timerfind('Name', nom);
assert(strcmp(v.Tag, 'a'), 'effacer la variable ne supprime pas la minuterie');

%% ----------------------------------------------------------- l'affichage
t.Name = 'timer-2';
s = evalc('disp(t)');
attendu = sprintf(['   Timer Object: timer-2\n\n   Timer Settings\n' ...
                   '      ExecutionMode: singleShot\n             Period: 1\n' ...
                   '           BusyMode: drop\n            Running: off\n\n' ...
                   '   Callbacks\n           TimerFcn: ''''\n           ErrorFcn: ''''\n' ...
                   '           StartFcn: ''''\n            StopFcn: ''''\n']);
assert(startsWith(s, attendu), s);
t.TimerFcn = @(~,~)logStack();
s = evalc('disp([t u])');
assert(contains(s, sprintf(['Timer Object Array\n\n   Index:  ExecutionMode:  Period:  ' ...
                            'TimerFcn:               Name:\n   1       singleShot      1        ' ...
                            '@(~,~)logStack()        timer-2\n'])), s);

%% ------------------------------------------------------------- supprimer
delete([t u v]);
assert(isequal(isvalid([t u v]), [false false false]) && isequal(timerfindall, []));
refuse(@() start(t), 'deleted');
assert(contains(evalc('t'), 'deleted timer'));
delete(t);

%% ------------------------------------- l'ordre des rappels et l'événement
t = timer('StartFcn', @noter, 'TimerFcn', {@noter, 'un', 2}, 'StopFcn', @noter, ...
          'StartDelay', 0.02, 'ExecutionMode', 'fixedRate', 'Period', 0.02, ...
          'TasksToExecute', 3);
start(t);
assert(strcmp(t.Running, 'on') && isequal(noms(), {'StartFcn'}), 'StartFcn part dans start');
refuse(@() start(t), 'Cannot start timer because it is already running.');
refuse(@() set(t, 'StartDelay', 1), 'read-only');
refuse(@() set(t, 'BusyMode', 'queue'), 'read-only');
refuse(@() set(t, 'ExecutionMode', 'fixedDelay'), 'read-only');
wait(t);
assert(isequal(noms(), {'StartFcn', 'TimerFcn', 'TimerFcn', 'TimerFcn', 'StopFcn'}));
assert(strcmp(t.Running, 'off') && t.TasksExecuted == 3);
% Après un rappel en retard, « fixedRate » donne un intervalle plus court que
% Period : la valeur se vérifie plus bas, avec « fixedSpacing ».
assert(t.InstantPeriod > 0 && t.AveragePeriod > 0 && t.AveragePeriod < 5);
e = journalMinuteries{2};
assert(isequal(e{1}, t) && isequal(e(3:4), {'un', 2}));
assert(isequal(fieldnames(e{2}), {'Type'; 'Data'}));
assert(abs(datetime('now') - datetime(e{2}.Data.time)) < minutes(5));
wait(t);                                    % arrêtée : rend la main aussitôt
stop(t);                                    % et ne rappelle pas StopFcn
assert(numel(journalMinuteries) == 5);
% Repartir : TasksExecuted recompte.
journalMinuteries = {};
start(t); wait(t);
assert(t.TasksExecuted == 3 && numel(journalMinuteries) == 5);
delete(t);
refuse(@() start(timer), 'TimerFcn');
delete(timerfindall);

%% ------------------------------- pause et drawnow laissent partir les rappels
n = 0;
t = timer('TimerFcn', 'nMinuterie = nMinuterie + 1;', 'ExecutionMode', 'fixedSpacing', ...
          'Period', 0.01);
assignin('base', 'nMinuterie', 0);
start(t);
x = 0; for k = 1:1000, x = x + k; end      % le calcul n'est pas interrompu
assert(evalin('base', 'nMinuterie') == 0);
drawnow nocallbacks
assert(evalin('base', 'nMinuterie') == 0);
drawnow
assert(evalin('base', 'nMinuterie') == 1, 'un texte s''evalue dans l''espace de base');
pause(0.2);
assert(evalin('base', 'nMinuterie') >= 3);
stop(t);
n = evalin('base', 'nMinuterie');
pause(0.05);
assert(evalin('base', 'nMinuterie') == n);
evalin('base', 'clear nMinuterie');
delete(t);

%% -------------------------------- les modes, un rappel plus long que Period
% Période 0,05 s, rappel de 0,08 s, cinq fois (l'exemple de la page
% « Handling Timer Queuing Conflicts », vingt fois plus court).
for mode = {'drop', 'queue'}
    [debuts, t] = mesurer('fixedRate', mode{1}, 0.05, 0.08, 5);
    assert(numel(debuts) == 5 && all(diff(debuts) >= 0.079), mode{1});
    assert(t == 5);
end
% « queue » rattrape un retard, « drop » non : un premier rappel très long.
% Une machine chargée peut retarder ce rattrapage : trois essais.
for essai = 1:3
    debuts = retarder('queue');
    if debuts(3) - debuts(2) < 0.09, break, end
end
assert(debuts(3) - debuts(2) < 0.09, 'queue rattrape : %g', debuts(3) - debuts(2));
debuts = retarder('drop');
assert(debuts(3) - debuts(2) >= 0.099, 'drop ne rattrape pas : %g', debuts(3) - debuts(2));
% « error » finit le rappel en cours, puis ErrorFcn et StopFcn.
journalMinuteries = {};
t = timer('TimerFcn', @(~, ~) pause(0.05), 'ErrorFcn', @noter, 'StopFcn', @noter, ...
          'ExecutionMode', 'fixedRate', 'BusyMode', 'error', 'Period', 0.02);
start(t); wait(t);
assert(t.TasksExecuted == 1 && isequal(noms(), {'ErrorFcn', 'StopFcn'}));
delete(t);
% fixedSpacing : la période part de la fin ; fixedDelay, du début.
[debuts, ~, periodes] = mesurer('fixedSpacing', 'drop', 0.05, 0.05, 3);
assert(all(diff(debuts) >= 0.099) && all(periodes >= 0.099 & periodes < 5));
debuts = mesurer('fixedDelay', 'drop', 0.1, 0.03, 3);
assert(all(diff(debuts) >= 0.099));

%% --------------------------------------------------- une erreur, et stop
journalMinuteries = {};
t = timer('Name', 'timer-1', 'TimerFcn', @(~, ~) error('essai:oups', 'oups'), ...
          'ErrorFcn', @noter, 'StopFcn', @noter, 'ExecutionMode', 'fixedRate', 'Period', 0.01);
s = evalc('start(t); wait(t);');
assert(contains(s, sprintf('Error while evaluating TimerFcn for timer ''timer-1''\noups\n')), s);
assert(isequal(noms(), {'ErrorFcn', 'StopFcn'}) && strcmp(t.Running, 'off'));
delete(t);
% StartFcn qui démarre sa propre minuterie (MATLAB Answers 89108).
t = timer('Name', 'timer-2', 'StartFcn', @(t, ~) start(t), 'TimerFcn', @noter);
s = evalc('start(t)');
assert(contains(s, sprintf(['Error while evaluating StartFcn for timer ''timer-2''\n' ...
                            'Cannot start timer because it is already running.\n'])), s);
delete(t);
% Une minuterie qui s'arrête, puis se supprime, dans ses propres rappels.
journalMinuteries = {};
t = timer('TimerFcn', @(t, ~) stop(t), 'StopFcn', @(t, ~) delete(t), ...
          'ExecutionMode', 'fixedRate', 'Period', 0.01);
start(t); pause(0.05);
assert(~isvalid(t) && isempty(timerfindall));

%% ------------------------------------------- supprimer en marche, startat
journalMinuteries = {};
t = timer('TimerFcn', @noter, 'StopFcn', @noter, 'StartDelay', 10);
start(t);
s = evalc('delete(t)');
assert(contains(s, ['You are deleting one or more running timer objects. MATLAB has ' ...
                    'automatically stopped them before deletion.']), s);
assert(isequal(noms(), {'StopFcn'}) && isempty(journalMinuteries{1}{1}));
assert(isa(journalMinuteries{1}{1}, 'timer') && ~isvalid(t));
journalMinuteries = {};
t = [timer('TimerFcn', @noter, 'Name', 'a') timer('TimerFcn', @noter, 'Name', 'b')];
startat(t, datetime('now') + seconds([1 0.3]));
assert(isempty(journalMinuteries));
wait(t);
assert(strcmp(journalMinuteries{1}{1}.Name, 'b') && numel(journalMinuteries) == 2);
% Le StartFcn d'une minuterie ne retarde pas l'heure des suivantes : sans
% cela, 'b' partirait à 2,2 s, après le témoin.
journalMinuteries = {};
temoin = timer('TimerFcn', @noter, 'Name', 'temoin', 'StartDelay', 2);
lente = timer('TimerFcn', @(~, ~) [], 'StartFcn', @(~, ~) pause(1));
start(temoin);
startat([lente t(2)], datetime('now') + seconds([0 1.2]));
wait([temoin lente t(2)]);
assert(strcmp(journalMinuteries{1}{1}.Name, 'b') && numel(journalMinuteries) == 2);
delete([temoin lente]);
journalMinuteries = cell(1, 2);
startat(t(1), now); wait(t(1));
v = clock;
startat(t(1), v); wait(t(1));
startat(t(1), v(1), v(2), v(3)); wait(t(1));   % minuit passé : tout de suite
assert(numel(journalMinuteries) == 5);
refuse(@() startat(t(1), datetime('now') + days(26)), 'within 25 days');
refuse(@() startat(t(1), 2020, 1, 1), 'within 25 days');
startat(t(1), datestr(now + 1, 1)); stop(t(1));
start(t); assert(isequal({t.Running}, {'on', 'on'})); stop(t);
delete(t);

%% ---------------------------------------- une classe dérivée de timer
m = MinuterieEssai;
set(m, 'TimerFcn', @(t, ~) set(t, 'Suivis', t.Suivis + 1), 'Period', 0.02, ...
    'ExecutionMode', 'fixedRate');
start(m); pause(0.1);
assert(m.Suivis >= 2 && numel(timerfindall) == 1);
avant = warning('off', 'MATLAB:timer:deleterunning');
delete(m);
warning(avant);
assert(~isvalid(m) && isempty(timerfindall), 'delete arrête aussi la classe dérivée');

%% ---------------------- un rappel en texte qui attend, un autre qui écrit
% Les deux travaillent dans l'espace de base : le premier n'en garde pas de
% copie, qui effacerait à sa fin ce que le second y a mis.
assignin('base', 'toursEssai', 0);
b = timer('TimerFcn', 'toursEssai = toursEssai + 1; neuveEssai = 7;', 'Period', 0.02, ...
          'ExecutionMode', 'fixedRate');
a = timer('TimerFcn', 'pause(0.2), finEssai = toursEssai;');
start(b); start(a); wait(a); stop(b);
assert(evalin('base', 'finEssai') >= 3, 'le rappel qui attend voit les tours');
assert(evalin('base', 'toursEssai') >= evalin('base', 'finEssai'));
assert(evalin('base', 'neuveEssai') == 7);
delete([a b]);
evalin('base', 'clear toursEssai neuveEssai finEssai');
assert(evalin('base', 'exist(''toursEssai'', ''var'')') == 0);
clear global journalMinuteries

function noter(varargin)
    global journalMinuteries
    journalMinuteries{end + 1} = varargin;
end

function c = noms()
    global journalMinuteries
    c = cellfun(@(e) e{2}.Type, journalMinuteries, 'UniformOutput', false);
end

function poser(t, nom, v)
    t.(nom) = v;
end

% Les départs, en secondes, de N rappels qui durent DUREE.
function [debuts, executees, periodes] = mesurer(mode, conflit, periode, duree, n)
    depart = tic;
    debuts = [];
    t = timer('ExecutionMode', mode, 'BusyMode', conflit, 'Period', periode, ...
              'TasksToExecute', n, 'TimerFcn', @tour);
    start(t); wait(t);
    executees = t.TasksExecuted;
    periodes = [t.InstantPeriod, t.AveragePeriod];
    delete(t);
    function tour(~, ~)
        debuts(end + 1) = toc(depart);
        pause(duree);
    end
end

% Quatre rappels de période 0,1 s ; le premier dure 0,25 s.
function debuts = retarder(conflit)
    depart = tic;
    debuts = [];
    t = timer('ExecutionMode', 'fixedRate', 'BusyMode', conflit, 'Period', 0.1, ...
              'TasksToExecute', 4, 'TimerFcn', @tour);
    start(t); wait(t); delete(t);
    function tour(~, ~)
        debuts(end + 1) = toc(depart);
        if isscalar(debuts), pause(0.25); end
    end
end

function refuse(f, morceau)
    refus = '';
    try
        f();
    catch e
        refus = e.message;
    end
    assert(contains(refus, morceau), 'attendu « %s », obtenu « %s »', morceau, refus);
end
