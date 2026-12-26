% Les operateurs de sprintf : exemples des pages « sprintf » (string.sprintf)
% et « Formatting Text » (matlab_prog/formatting-strings).
disp('--- sprintf ---');

%% ---------------------------------------------------- les caracteres speciaux
assert(strcmp(sprintf('\x5A'), 'Z') && strcmp(sprintf('\132'), 'Z'));
assert(isequal(sprintf('\x1b[1mgras'), [char(27) '[1mgras']));
assert(isequal(double(sprintf('a\0b')), [97 0 98]));
assert(strcmp(sprintf('\xe9'), 'é') && strcmp(sprintf('%d\x25 atteint', 50), '50% atteint'));
assert(strcmp(sprintf('\xD83D\xDE00'), '😀') && strcmp(sprintf('%s', [55357 56832]), '😀'));
assert(isequal(double(sprintf('a\xD83D!')), [97 55357 33]), 'une moitie seule se garde');
% « prints all text up to the invalid operator or character »
assert(strcmp(strtrim(sprintf('character \x99999 = %s', 'a')), 'character'));
assert(strcmp(strtrim(sprintf('value = %z', 3)), 'value ='));
assert(strcmp(sprintf('%d\q', 1, 2, 3), '1'), 'rien ne se repete apres la coupure');
assert(strcmp(sprintf('abc %f def'), 'abc ') && strcmp(sprintf('abc %s def'), 'abc '));

%% ------------------------------------------------------ un nombre lu en texte
assert(strcmp(sprintf('%s', [65 66 67]), 'ABC') && strcmp(sprintf('%c', 90), 'Z'));
assert(strcmp(sprintf('%s', pi), '3.141593e+00') && strcmp(sprintf('%s', int8(66)), 'B'));
assert(strcmp(sprintf('%3s|%-3s|%3c|', 65, 66, 'C'), '  A|B  |  C|'));
assert(strcmp(sprintf('%s', NaN), 'NaN') && strcmp(sprintf('%s', -12), '-12'));
assert(isequal(sprintf('%s', 233), char(233)));

%% ------------------------------------------------------------- « %2$s », « * »
assert(strcmp(sprintf('%3$s %2$s %1$s %2$s', 'A', 'B', 'C'), 'C B A B'));
assert(strcmp(sprintf('%d %3$d %d %d', 1, 2, 3, 4), '1 '), 'coupe au premier melange');
assert(strcmp(sprintf('%1$d', 1, 2, 3, 4), '1'), 'le format ne se repete pas');
assert(isempty(sprintf('%3$.4f %1$.4f %2$.4f', [1.4 2.7 3.1])), 'pas dans un tableau');
assert(strcmp(sprintf('%1$*4$f   %2$.*5$f   %3$*6$.*7$f', ...
                      123.45678, 16.42837, pi, 15, 3, 6, 4), ...
              '     123.456780   16.428   3.1416'));
assert(strcmp(sprintf('%*.*f', 6, 4, pi, 9, 6, exp(1)), '3.1416 2.718282'));
assert(strcmp(sprintf('%*d', 12, intmax), sprintf('%12d', intmax)));

%% --------------------------------------------------------- « %bx » et « %tx »
assert(strcmp(sprintf('%bx', pi), '400921fb54442d18'));
assert(strcmp(sprintf('%tx %tX', pi, pi), '40490fdb 40490FDB'));
assert(strcmp(sprintf('%bu', 1), '4607182418800017408'));
assert(strcmp(sprintf('%to', single(1)), dec2base(hex2dec('3f800000'), 8)));

%% ------------------------------------------------- les messages, qui restent entiers
% « You must specify more than one input argument with warning if you want
% MATLAB to convert special characters ».
warning('off', 'all');
warning('Fichier C:\donnees\mesures.csv lu a 50 %');
assert(strcmp(lastwarn, 'Fichier C:\donnees\mesures.csv lu a 50 %'));
warning('a:b', 'Fichier C:\donnees\%s', 'x.csv');
assert(strcmp(lastwarn, 'Fichier C:\donnees\x.csv'));
warning('on', 'all');
try
    assert(false, 'voir C:\docs\guide');
catch e
    assert(strcmp(e.message, 'voir C:\docs\guide'));
end
e = MException('a:b', 'C:\docs\%s', 'guide');
assert(strcmp(e.message, 'C:\docs\guide'));

disp('sprintf : toutes les verifications passent');
