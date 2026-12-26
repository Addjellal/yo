% Lire des dates écrites : page « datetime » (InputFormat, Format, TimeZone),
% page « NaT », et les réponses 1926905, 2149894, 2158715, 771388 et 775402 de
% MATLAB Answers pour les messages et pour NaT dans un tableau.
disp('--- datetime, lecture de texte ---');

% --- une date qui n'existe pas ne se reporte pas au mois suivant -------------
refuse('Unable to convert ''31-04-2014'' to datetime using the format ''dd-MM-yyyy''.', ...
       '31-04-2014', 'InputFormat', 'dd-MM-yyyy');
refuse('Unable to convert', '2014-13-01', 'InputFormat', 'yyyy-MM-dd');
refuse('Unable to convert', '2014-00-01', 'InputFormat', 'yyyy-MM-dd');
refuse('Unable to convert', '2014-01-00', 'InputFormat', 'yyyy-MM-dd');
refuse('Unable to convert', '2023-02-29', 'InputFormat', 'yyyy-MM-dd');
refuse('Unable to convert', '25:45', 'InputFormat', 'HH:mm');
refuse('Unable to convert', '10:60', 'InputFormat', 'HH:mm');
refuse('Could not recognize the format', '2014-02-30');
refuse('Could not recognize the format', '31-Apr-2014');
assert(datetime('2024-02-29', 'InputFormat', 'yyyy-MM-dd') == datetime(2024, 2, 29));
% Les nombres, eux, se reportent : la page le dit.
assert(datetime(2014, 4, 31) == datetime(2014, 5, 1));

% --- dans un tableau, NaT ; aucun lisible, une erreur --------------------------
d = datetime({'2014-01-01', '2014-02-30', '2016-02-29'}, 'InputFormat', 'yyyy-MM-dd');
assert(isequal(isnat(d), [false true false]) && isequal(size(d), [1 3]));
assert(strcmp(char(d(1)), '01-Jan-2014'), 'sans heure, la date seule, meme avec un NaT');
d = datetime(["10/07/2024 02:52:00.000000"; "10/09/2024 16:58:09.066666"], ...
             'InputFormat', 'MM/dd/yyyy hh:mm:ss.SSSSSS');
assert(isequal(isnat(d), [false; true]) && d(1) == datetime(2024, 10, 7, 2, 52, 0));
refuse('Unable to convert ''10/09/2024 16:58:09.066666''', '10/09/2024 16:58:09.066666', ...
       'InputFormat', 'MM/dd/yyyy hh:mm:ss.SSSSSS');
refuse('Unable to convert the text', {'mardi', 'jeudi'}, 'InputFormat', 'yyyy-MM-dd');
d = datetime(string([4072016 2072016 12072016]), 'InputFormat', 'dMMyyyy');
assert(isequal(isnat(d), [false false true]) && d(1) == datetime(2016, 7, 4));
refuse('Unable to convert ''4072016''', '4072016', 'InputFormat', 'ddMMyyyy');
assert(all(isnat(datetime({'', 'NaT'}, 'InputFormat', 'yyyy-MM-dd'))));

% --- le texte suit tout le format, et rien de plus ------------------------------
refuse('Unable to convert', '2014/01/02', 'InputFormat', 'yyyy-MM-dd');
refuse('Unable to convert', '2014-01-02 suite', 'InputFormat', 'yyyy-MM-dd');
refuse('Unable to convert', '2014-01', 'InputFormat', 'yyyy-MM-dd');
refuse('Unable to convert', '23max2023', 'InputFormat', 'ddMMMyyyy');
assert(isequal(datetime({'15May2023', '5May2023'}, 'InputFormat', 'dMMMyyyy'), ...
               datetime(2023, 5, [15 5])));
assert(datetime('Mon, 05 Feb 2024', 'InputFormat', 'EEE, dd MMM yyyy') == datetime(2024, 2, 5));
assert(datetime('2024-05-17 ', 'InputFormat', 'yyyy-MM-dd ') == datetime(2024, 5, 17));
refuse('Unable to convert', '2024051', 'InputFormat', 'yyyyMMdd');
assert(datetime('20240517T101112', 'InputFormat', 'yyyyMMdd''T''HHmmss') == ...
       datetime(2024, 5, 17, 10, 11, 12));
assert(datetime('5.10.2024', 'InputFormat', 'dd.MM.uuuu') == datetime(2024, 10, 5));
assert(datetime('23may2023', 'InputFormat', 'ddMMMyyyy') == datetime(2023, 5, 23));
assert(datetime('Saturday, April 19, 2014 9:41 PM', ...
                'InputFormat', 'eeee, MMMM d, yyyy h:mm a') == datetime(2014, 4, 19, 21, 41, 0));
d = datetime('2018-06-25 11:23:37.712', 'InputFormat', 'yyyy-MM-dd HH:mm:ss.SSS');
assert(strcmp(char(d), '25-Jun-2018 11:23:37') && abs(second(d) - 37.712) < 1e-4);

% --- ce que le texte ne dit pas ---------------------------------------------------
avant = datetime('today');
d = datetime('15:45', 'InputFormat', 'HH:mm');      % « during the current day »
assert(any(d == [avant datetime('today')] + hours(15) + minutes(45)));
assert(any(year(datetime('01/02', 'InputFormat', 'dd/MM')) == ...
           [year(avant) year(datetime('today'))]));
siecle = year(datetime('01/02/60', 'InputFormat', 'dd/MM/yy'));   % PivotYear
assert(mod(siecle, 100) == 60 && siecle >= year(avant) - 50 && siecle < year(avant) + 51);

% --- un décalage écrit dans le texte : l'exemple de la page -------------------------
textes = {'2014-05-26T13:30-05:00'; '2014-08-26T13:30-04:00'; '2014-09-26T13:30Z'};
format_ = 'uuuu-MM-dd''T''HH:mmXXX';
d = datetime(textes, 'InputFormat', format_, 'TimeZone', 'UTC');
attendu = datetime([2014 5 26 18 30 0; 2014 8 26 17 30 0; 2014 9 26 13 30 0], ...
                   'TimeZone', 'UTC');
assert(isequal(d, attendu));
d = datetime(textes{1}, 'InputFormat', format_, 'TimeZone', 'Europe/Paris');
assert(hour(d) == 20 && minute(d) == 30, 'l''heure d''ete de Paris');
d = datetime('2014-05-26 13:30 -0430', 'InputFormat', 'uuuu-MM-dd HH:mm Z', 'TimeZone', 'UTC');
assert(d == datetime(2014, 5, 26, 18, 0, 0, 'TimeZone', 'UTC'));
refuse('time zone', textes{1}, 'InputFormat', format_);

% Autour des deux bascules de New York, en 2020 : 7 h et 6 h en temps universel.
textes = {'2020-03-08T06:30Z', '2020-03-08T07:00Z', '2020-11-01T05:30Z', '2020-11-01T06:00Z'};
d = datetime(textes, 'InputFormat', format_, 'TimeZone', 'America/New_York');
assert(isequal(hour(d), [1 3 1 1]) && isequal(minute(d), [30 0 30 0]));
textes = {'2020-03-29T00:30Z', '2020-03-29T01:00Z', '2020-10-25T00:30Z', '2020-10-25T01:00Z'};
d = datetime(textes, 'InputFormat', format_, 'TimeZone', 'Europe/Paris');
assert(isequal(hour(d), [1 3 2 2]) && isequal(minute(d), [30 0 30 0]));
d = datetime({'2020-04-04T15:30Z', '2020-04-04T16:00Z', '2020-10-03T15:30Z', ...
              '2020-10-03T16:00Z'}, 'InputFormat', format_, 'TimeZone', 'Australia/Sydney');
assert(isequal(hour(d), [2 2 1 3]) && isequal(minute(d), [30 0 30 0]));
% « local », le fuseau de la machine, et « now » a l'heure du fuseau demande.
d = datetime('now', 'TimeZone', 'local');
assert(abs(seconds(datetime('now') - datetime(d.Year, d.Month, d.Day, d.Hour, d.Minute, ...
                                              d.Second))) < 5);
d.TimeZone = 'UTC';
assert(abs(seconds(d - datetime('now', 'TimeZone', 'UTC'))) < 5);
d = datetime(textes{1}, 'InputFormat', format_, 'TimeZone', 'local');
d.TimeZone = 'UTC';
assert(d == datetime(2020, 3, 29, 0, 30, 0, 'TimeZone', 'UTC'));

% --- sans InputFormat ----------------------------------------------------------------
lus = {'2014-05-26', [2014 5 26 0 0 0]; '2018-06-25 11:23:37', [2018 6 25 11 23 37]
       '2021-09-15T09:12:34', [2021 9 15 9 12 34]; '2024-01-01 0012:30:00', [2024 1 1 12 30 0]
       '17-May-2024 10:20:30', [2024 5 17 10 20 30]; '05/17/2024', [2024 5 17 0 0 0]
       '13/1/2025 16:58:09', [2025 1 13 16 58 9]; '19.04.2014', [2014 4 19 0 0 0]
       'April 19, 2014 9:41 PM', [2014 4 19 21 41 0]};
for k = 1:size(lus, 1)
    assert(datetime(lus{k, 1}) == datetime(lus{k, 2}), '%s', lus{k, 1});
end
refuse('Could not recognize the format', '2021-09-15T091234');
refuse('Could not recognize the format', ...
       ["10/07/2024 02:52:00", "10/29/2024 16:58:09", "13/1/2025 16:58:09"]);
lastwarn('');
ancien = warning('off', 'MATLAB:datetime:AmbiguousDateString');
d = datetime(["10/07/2024", "10/09/2024"]);
warning(ancien);
assert(isequal(month(d), [10 10]) && contains(lastwarn(), 'the format is ambiguous'));
assert(isequal(size(datetime({'2014-01-01'; ''; '2014-03-02'})), [3 1]));

% --- Format sert aussi a lire, et ses noms ---------------------------------------------
d = datetime('31/12/2024', 'Format', 'dd/MM/yyyy');
assert(d == datetime(2024, 12, 31) && strcmp(char(d), '31/12/2024'));
assert(strcmp(char(datetime('2024-12-31', 'Format', 'dd/MM/yyyy')), '31/12/2024'));
d = datetime({'2024-12-31'; ''}, 'Format', 'dd/MM/yyyy');
assert(isequal(isnat(d), [false; true]) && strcmp(char(d(1)), '31/12/2024'));
refuse('Unable to convert ''T.Dates'' to datetime using the format ''yyyyMMdd', ...
       'T.Dates', 'Format', 'yyyyMMdd');
d = datetime('31-12-2024', 'InputFormat', 'dd-MM-yyyy', 'Format', 'preserveinput');
assert(strcmp(char(d), '31-12-2024'));
d.Format = 'default';
assert(strcmp(char(d), '31-Dec-2024 00:00:00'));
d.Format = 'defaultdate';
assert(strcmp(char(d), '31-Dec-2024'));

% Un tableau de NaT garde l'heure de ce qu'on y range.
d = datetime({'', ''});
d(1) = datetime(2024, 5, 17, 10, 30, 0);
assert(strcmp(char(d(1)), '17-May-2024 10:30:00'));

% --- textscan : une date illisible ne perd pas les autres colonnes ------------------------
c = textscan('31/04/2014 5', '%{dd/MM/yyyy}D %f');
assert(isnat(c{1}) && c{2} == 5);
c = textscan('2014-05-26T13:30-05:00 5', '%{uuuu-MM-dd''T''HH:mmXXX}D %f');
assert(c{1} == datetime(2014, 5, 26, 18, 30, 0, 'TimeZone', 'UTC') && c{2} == 5);

disp('datetime, lecture de texte : toutes les verifications passent');

function refuse(debut, varargin)
    try
        datetime(varargin{:});
    catch e
        assert(contains(e.message, debut), 'message inattendu : %s', e.message);
        return
    end
    error('test:pasRefuse', 'aucune erreur, attendu : %s', debut);
end
