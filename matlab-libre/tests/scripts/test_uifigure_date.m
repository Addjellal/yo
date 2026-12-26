% test_uifigure_date.m — « uidatepicker », sans fenêtre à l'écran. Les
% valeurs attendues viennent des pages DatePicker et uidatepicker de
% MathWorks.
disp('--- uidatepicker ---');
close all force
global traceApp                     %#ok<GVMIS>

d = uidatepicker;                   % sans parent : une fenetre neuve
f = d.Parent;
assert(isa(d, 'matlab.ui.control.DatePicker') && strcmp(d.Type, 'uidatepicker'));
assert(isequal(d.Position, [100 100 150 22]) && strcmp(d.Editable, 'on'));
assert(isa(d.Value, 'datetime') && isnat(d.Value) && isempty(d.Placeholder));
assert(isequal(d.Limits, [datetime(0,1,1) datetime(9999,12,31)]));
assert(isa(d.DisabledDates, 'datetime') && isempty(d.DisabledDates));
assert(isempty(d.DisabledDaysOfWeek) && isequal(d.BackgroundColor, [1 1 1]));

%% ---------------------------------------------------- la date et son format
d.DisplayFormat = "dd-MM-yyyy";
assert(ischar(d.DisplayFormat) && strcmp(d.DisplayFormat, 'dd-MM-yyyy'));
d.Value = datetime(2014, 4, 9, 15, 30, 0);
assert(isequal(d.Value, datetime(2014, 4, 9)), 'l''heure est oubliee');
assert(strcmp(char(d.Value), '09-04-2014'), 'elle s''ecrit selon DisplayFormat');
d.Value = NaT;
assert(isnat(d.Value));
refuse(@() set(d, 'Value', '09-04-2014'));
refuse(@() set(d, 'Value', 735000));
refuse(@() set(d, 'Value', [datetime(2014,4,9) datetime(2014,4,10)]));
refuse(@() set(d, 'DisplayFormat', ''));
assert(strcmp(d.DisplayFormat, 'dd-MM-yyyy'));
d.Limits = [datetime(2014,1,1) datetime(2014,12,31)];
refuse(@() set(d, 'Value', datetime(2015,1,1)));
refuse(@() set(d, 'Limits', [datetime(2014,5,1) datetime(2014,4,1)]));
refuse(@() set(d, 'Limits', datetime(2014,5,1)));
refuse(@() set(d, 'Limits', [NaT datetime(2014,4,1)]));
d.Value = datetime(2014,1,1);       % l'intervalle est fermé
d.Value = datetime(2014,12,31);
d.Limits = [datetime(2014,1,1) datetime(2014,6,30)];
assert(isnat(d.Value), 'une date hors des nouvelles bornes n''est plus choisie');

%% ------------------------------------------------------ taper, ou choisir
d.ValueChangedFcn = @noter;
traceApp = {};
geste(d, '09-04-2014');
e = traceApp{1};
assert(isa(e, 'matlab.ui.eventdata.ValueChangedData') && isequal(e.Source, d));
assert(strcmp(e.EventName, 'ValueChanged') && isequal(e.Value, datetime(2014,4,9)));
assert(isnat(e.PreviousValue) && strcmp(char(e.Value), '09-04-2014'));
geste(d, '09-04-2014');
geste(d, datetime(2014,4,9));
assert(numel(traceApp) == 1, 'la meme date ne lance rien');
geste(d, '10/4/2014');
assert(isequal(d.Value, datetime(2014,4,10)), 'des nombres separes, dans l''ordre du format');
geste(d, datetime(2014,4,11));
assert(numel(traceApp) == 3 && isequal(traceApp{3}.PreviousValue, datetime(2014,4,10)));
for refusee = {'bonjour', '31-04-2014', '12-13-2014', '01-07-2014', '9-4', '1-2-3-4'}
    geste(d, refusee{1});
end
assert(isequal(d.Value, datetime(2014,4,11)) && numel(traceApp) == 3);
d.DisplayFormat = 'MMMM d, yyyy';
assert(strcmp(char(d.Value), 'April 11, 2014'));
geste(d, 'May 2, 2014');
assert(isequal(d.Value, datetime(2014,5,2)));
geste(d, '05 03 2014');
assert(isequal(d.Value, datetime(2014,5,3)), 'un mois en nombre, meme si le format l''ecrit');
geste(d, 'June 31, 2014');
assert(isequal(d.Value, datetime(2014,5,3)), 'le 31 juin n''est pas le 1er juillet');
d.DisplayFormat = 'dd/MM/yy';
geste(d, '4/5/14');
assert(isequal(d.Value, datetime(2014,5,4)), 'l''annee sur deux chiffres');
geste(d, '');
assert(isnat(d.Value) && isnat(traceApp{end}.Value));
d.Editable = 'off';
geste(d, '05/03/14');
assert(isnat(d.Value), 'on ne tape plus');
geste(d, datetime(2014,5,5));
assert(isequal(d.Value, datetime(2014,5,5)), 'mais le calendrier reste');
d.Editable = 'on';

%% ------------------------------------------------------ les jours refusés
d = uidatepicker(f, 'Value', datetime(2018,1,3), 'DisplayFormat', 'yyyy-MM-dd');
d.DisabledDaysOfWeek = 1;
d.DisabledDates = datetime(2018,1,1);
geste(d, '2018-01-01');             % un lundi, mais férié
geste(d, '2018-01-07');             % un dimanche
assert(isequal(d.Value, datetime(2018,1,3)));
geste(d, '2018-01-08');
assert(isequal(d.Value, datetime(2018,1,8)));
d.DisabledDaysOfWeek = {'F', 'Sa'};
for jour = 12:14                    % vendredi, samedi, dimanche
    geste(d, datetime(2018,1,jour));
end
assert(isequal(d.Value, datetime(2018,1,14)));
refuse(@() set(d, 'DisabledDaysOfWeek', {'S'}));        % dimanche ou samedi ?
refuse(@() set(d, 'DisabledDaysOfWeek', {'lundi'}));
refuse(@() set(d, 'DisabledDaysOfWeek', [0 1]));
refuse(@() set(d, 'DisabledDaysOfWeek', 1.5));
d.DisabledDaysOfWeek = ["mon" "Tuesday"];
geste(d, datetime(2018,1,16));
assert(isequal(d.Value, datetime(2018,1,14)));
d.DisabledDaysOfWeek = [];
d.DisabledDates = [datetime(2018,1,16) datetime(2018,1,17)];
assert(isequal(size(d.DisabledDates), [2 1]), 'une colonne');
geste(d, datetime(2018,1,17));
assert(isequal(d.Value, datetime(2018,1,14)));
refuse(@() set(d, 'DisabledDates', [datetime(2018,1,17) datetime(2018,1,16)]));
refuse(@() set(d, 'DisabledDates', NaT));
d.DisabledDates = NaT(0);
assert(isempty(d.DisabledDates));
geste(d, datetime(2018,1,17));
assert(isequal(d.Value, datetime(2018,1,17)));

%% -------------------------------------------------- création et disposition
refuse(@() uidatepicker(f, 'Value', 3));
g = uigridlayout(f, [1 2], 'RowHeight', {'fit'});
d = uidatepicker(g, 'Value', datetime(2020,2,29), ...
                 'Limits', [datetime(2020,1,1) datetime(2020,12,31)]);
assert(d.Position(4) == 22 && isequal(d.Value, datetime(2020,2,29)));
texte = evalc('d');
assert(contains(texte, 'DatePicker (2020-02-29) with properties'));
close(f);
disp('uidatepicker : toutes les verifications passent');

function geste(h, varargin)
%GESTE Ce que l'utilisateur ferait dans la fenêtre.
    matlibre_declencher_controle(h, varargin{:});
end

function noter(~, e)
    global traceApp                 %#ok<GVMIS>
    traceApp{end + 1} = e;
end

function refuse(f)
%REFUSE Vérifie que F lève une erreur.
    leve = false;
    try
        f();
    catch
        leve = true;
    end
    assert(leve, 'erreur attendue : %s', func2str(f));
end
