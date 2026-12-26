% compose : les exemples de sa page (string.compose), et les cas du bord.
disp('--- compose ---');

%% ----------------------------------- une ligne de données, une ligne de textes
s = compose("The value of pi is %.2e; the value of e is %.5f.", [pi exp(1)]);
assert(isequal(s, "The value of pi is 3.14e+00; the value of e is 2.71828."));
assert(isequal(compose("%.8f", pi), "3.14159265"));
X = [1 2 3 4 5]';
assert(isequal(compose("%d.^2 = %d", X, X.^2), ...
               ["1.^2 = 1"; "2.^2 = 4"; "3.^2 = 9"; "4.^2 = 16"; "5.^2 = 25"]));
c = compose('mot %d', (1:3)');
assert(iscell(c) && isequal(c, {'mot 1'; 'mot 2'; 'mot 3'}), 'un char donne une cellule');

%% -------------------------------------- colonnes en trop, operateurs en trop
assert(isequal(compose("The time is %d:%d", [8 15 9 30; 10 20 11 50]), ...
               ["The time is 8:15" "The time is 9:30"; ...
                "The time is 10:20" "The time is 11:50"]));
assert(isequal(compose("Check-in time %d:%d; Check-out time %d:%d", [12 27; 11 16]), ...
               ["Check-in time 12:27; Check-out time %d:%d"; ...
                "Check-in time 11:16; Check-out time %d:%d"]));
assert(isequal(compose("%d,%d", [1 2 3]), ["1,2" "3,%d"]));
assert(isequal(compose("%f %f %d %s", [1 2; 3 4], [5; 6], ["a"; "b"]), ...
               ["1.000000 2.000000 5 a"; "3.000000 4.000000 6 b"]));
assert(isequal(size(compose("%d", zeros(3, 0))), [3 0]));
assert(isequal(size(compose("%d", [])), [0 0]) && isstring(compose("%d", [])));

%% ------------------------------------------------------- les classes de valeurs
assert(isequal(compose("%s!", ["oui"; "non"]), ["oui!"; "non!"]));
assert(isequal(compose("%s!", {'oui'; 'non'}), ["oui!"; "non!"]));
assert(isequal(compose("%s!", 'oui'), "oui!"));
assert(isequal(compose("%d", intmax('int64')), "9223372036854775807"));
assert(isequal(compose("%d %5.1f%%", [true; false], [12.34; 5]), ["1  12.3%"; "0   5.0%"]));
assert(isequal(compose("%*d|", 5, 42), "   42|"));
assert(isequal(compose("le %s", datetime(2024, 5, 17)), "le 17-May-2024"));
assert(isequal(compose("%s=%s", "a", ''), "a=") && isequal(compose("%s", ''), strings(0, 0)));
assert(isequal(compose("[%s] %s", char(zeros(1, 0)), "b"), "[] b"));
% Les memes operateurs que sprintf : « %ld », « %2$s ».
assert(isequal(compose("%ld %hd", [1 2; 3 4]), ["1 2"; "3 4"]));
assert(isequal(compose("%2$s %1$s", ["a"; "b"], ["c"; "d"]), ["c a"; "d b"]));
assert(isequal(compose("%2$s %1$d %3$s", 1, "x"), "x 1 %3$s"));
refuse(@() compose("sans rien", 1), 'at least one formatting operator');
refuse(@() compose("%d %d", (1:3)', (1:2)'), 'same number of rows');
refuse(@() compose(["%d"; "%f"], 1), 'string scalar');

%% ------------------------------------------------------------------ compose(txt)
t = compose(["Name\tDate of Birth\tLocation"; "Jones\t10/20/2015\tUK"]);
assert(isequal(size(t), [2 1]) && isequal(t(2), "Jones" + char(9) + "10/20/2015" + char(9) + "UK"));
assert(isequal(compose("Don't escape the second\n\\n escaped-character sequence."), ...
               "Don't escape the second" + newline + "\n escaped-character sequence."));
assert(isequal(compose('\x5A'), {'Z'}) && isequal(compose("\132"), "Z"));
assert(isequal(compose({'a\tb'; 'c'}), {['a' char(9) 'b']; 'c'}));
% Avec un operateur, \\ et %% restent tels quels, et l'operateur aussi.
assert(isequal(compose("\\ %% %d\t"), "\\ %% %d" + char(9)));
assert(isequal(compose("\\ %%\t"), "\ %" + char(9)));
assert(isequal(compose("C:\query\xyz à 5 %"), "C:\query\xyz à 5 %"), 'sequence inconnue');
assert(isequal(compose("C:\%PATH% : %d", 3), "C:\%PATH% : 3"));
assert(isequal(compose("50\x25 atteint : %d", 3), "50% atteint : 3"));
assert(isequal(compose("\x1F600 = %d", 1), "\x1F600 = 1"));
assert(isequal(compose("%s%s", [55357 56832]), "😀"));

disp('compose : toutes les verifications passent');

function refuse(f, morceau)
    refus = '';
    try
        f();
    catch e
        refus = e.message;
    end
    assert(contains(refus, morceau), 'attendu « %s », obtenu « %s »', morceau, refus);
end
