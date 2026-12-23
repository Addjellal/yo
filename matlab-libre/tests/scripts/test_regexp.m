% Les expressions regulieres : chaque valeur attendue vient d'une page de
% MathWorks (regexp, regexprep, « Regular Expressions », « Lookahead
% Assertions », « Tokens », « Dynamic Regular Expressions ») quand elle en
% donne une.
egal = @(a, b) assert(isequal(a, b), 'attendu %s, obtenu %s', jsonencode(b), jsonencode(a));

% --- caracteres et classes
egal(regexp('rain pain .ain gain', '[rp.]ain', 'match'), {'rain', 'pain', '.ain'});
egal(regexp('gain rain *ain', '[^*rp]ain', 'match'), {'gain'});
egal(regexp('a b,c', '\o{40}|\x2C'), [2 4]);
egal(regexp('a b,c', '\x{2C}'), 4);
egal(regexp(['a' 8 'b'], '\b'), 2);           % « Backspace », pas une frontiere
egal(regexp('a.b*c', '[.*]'), [2 4]);
egal(regexp('a]b', '[]]'), 2);
egal(regexp('x-y', '[a\-]'), 2);
egal(regexp('a1_B', '[[:alpha:]_]+', 'match'), {'a', '_B'});
egal(regexp('a{2}aa', 'a{2}', 'match'), {'aa'});
egal(regexp('a{x}', 'a{x}', 'match'), {'a{x}'});

% --- quantificateurs
t = '<tr><td><p>text</p></td>';
egal(regexp(t, '</?t.*>', 'match'), {t});
egal(regexp(t, '</?t.*?>', 'match'), {'<tr>', '<td>', '</td>'});
egal(regexp(t, '</?t.*+>', 'match'), cell(1, 0));
egal(regexp('AtoZ', 'A(?>.*)Z', 'match'), cell(1, 0));
egal(regexp('AtoZ', 'A(?:.*)Z', 'match'), {'AtoZ'});
egal(regexp('anon', '(?:[aeiou][^aeiou]){2}', 'match'), {'anon'});
egal(regexp('aaaa', 'a{2,3}?', 'match'), {'aa', 'aa'});
egal(regexp('abab', '(?:a|b)*+b', 'match'), cell(1, 0));
egal(regexp('xaay', '(?:a*)*y', 'match'), {'aay'});
egal(regexp('aaa', 'a{1,99999999999}', 'match'), {'aaa'});

% --- ancres et assertions
egal(regexp('Flying, not falling.', '\w*(?=ing)', 'match'), {'Fly', 'fall'});
egal(regexp('renew, reuse, recycle', '(?<=re)\w*', 'match'), {'new', 'use', 'cycle'});
egal(regexp('1 23 4', '(?<!\d)(\d)(?!\d)', 'match'), {'1', '4'});
egal(regexpi('Locate several 6-char. phrases', '\S(?=\S{5})'), [1 8 9 16 17 24 25]);
egal(regexpi('Locate several 6-char. phrases', '\S{6}'), [1 8 16 24]);
egal(regexp('price: 12, cost: 7', '(?<=price: |cost: )\d+', 'match'), {'12', '7'});
egal(regexp('aab', '(?<=a+)b'), 3);           % longueur variable
egal(regexp('x', '(?!)'), []);
egal(regexprep('le mot', '\>', '|', 'emptymatch'), 'le| mot|');
egal(regexp('aaa', '^a', 'match'), {'a'});

% --- jetons
egal(regexp('andrew', 'and(y|rew)', 'tokens'), {{'rew'}});
egal(regexp('andrew', '(and(y|rew))', 'tokens'), {{'andrew'}});
egal(regexp('andy ted andrew', 'and(y|rew)|(t)e(d)', 'tokens'), {{'y'}, {'t', 'd'}, {'rew'}});
chemin = 'C:\WINNT\Profiles\bpascal\LOCALS~1\Temp\';
motif = '([A-Z]:)\\(WINNT)\\([a-z]+)?.*\\([a-z]+)\\([A-Z]+~\d)\\(Temp)\\';
[jetons, etendues] = regexp(chemin, motif, 'tokens', 'tokenExtents');
egal(jetons{1}, {'C:', 'WINNT', '', 'bpascal', 'LOCALS~1', 'Temp'});
egal(etendues{1}, [1 2; 4 8; 10 9; 19 25; 27 34; 36 39]);
[m, e] = regexp('While I nodded, nearly napping, suddenly there came a tapping,', ...
                '(\S)\1', 'match', 'tokenExtents');
egal(m, {'dd', 'pp', 'dd', 'pp'});
egal(e, {[11 11], [26 26], [35 35], [57 57]});
egal(regexp('Mrs. Clark went to see her son', 'Mr(s?)\..*?(?(1)her|his) \w*', 'match'), ...
     {'Mrs. Clark went to see her son'});
egal(regexp('Mr. Clark went to see his son', 'Mr(?<sex>s?)\..*?(?(sex)her|his) \w*', 'match'), ...
     {'Mr. Clark went to see his son'});
n = regexp('01/11/2000  20-02-2020', ['(?<month>\d+)/(?<day>\d+)/(?<year>\d+)|' ...
           '(?<day>\d+)-(?<month>\d+)-(?<year>\d+)'], 'names');
egal({n.month}, {'01', '02'});
egal({n.day}, {'11', '20'});
egal(regexp('<b>x</b>', '<(?<tag>\w+).*>.*</\k<tag>>', 'match'), {'<b>x</b>'});
[s, f, x] = regexp('She sells', '[Ss]h.', 'match', 'split');
egal(s, {'She'});
egal(f, {'', ' sells'});
egal(x, 1);

% --- options
texte = sprintf('abc\n de');
egal(regexp(texte, '.*', 'match'), {texte});
egal(regexp(texte, '.*', 'match', 'dotexceptnewline'), {'abc', ' de'});
egal(regexp(texte, '(?-s).*', 'match'), {'abc', ' de'});
egal(regexp(texte, '.$', 'match', 'lineanchors'), {'c', 'e'});
egal(regexp(texte, '(?m).$', 'match'), {'c', 'e'});
egal(regexp('ab c', 'a b # la suite', 'match', 'freespacing'), {'ab'});
egal(regexp('ab c', '(?x)b\ c', 'match'), {'b c'});
egal(regexp('Ab aB', '(?i:a)b', 'match'), {'Ab'});
egal(regexp('A character vector with UPPERCASE and lowercase text.', '\w*case', 'match', ...
            'ignorecase'), {'UPPERCASE', 'lowercase'});
str = 'bat cat can car coat court CUT ct CAT-scan';
egal(regexp(str, 'c[aeiou]+t', 'forceCellOutput'), {[5 17]});
[m, s] = regexp(str, 'c[aeiou]+t', 'match', 'split', 'forceCellOutput');
egal([size(m), size(s), size(m{1}), size(s{1})], [1 1 1 1 1 2 1 3]);
egal(regexp({'ab', 'cd'}, 'a', 'match', "forceCellOutput"), ...
     regexp({'ab', 'cd'}, 'a', 'match'));
egal(regexp('un(?#rien)', '(?# debut)un', 'match'), {'un'});

% --- un scalaire string donne des chaines
egal(regexp("a1b22", '\d+', 'match'), ["1" "22"]);
egal(class(regexp("a1", '\d', 'match', 'once')), 'string');
j = regexp("k=v", '(\w)=(\w)', 'tokens');
egal(j{1}, ["k" "v"]);

% --- expressions dynamiques
egal(regexp('5XXXXX', '^(\d+)((??\\w{$1}))', 'tokens'), {{'5', 'XXXXX'}});
egal(regexp({'5XXXXX', '8XXXXXXXX', '1X'}, '^(\d+)(??X{$1})$', 'match', 'once'), ...
     {'5XXXXX', '8XXXXXXXX', '1X'});
egal(regexp('findthepalindromeneveroddoreveninthisstring', '(.{3,}).?(??@fliplr($1))', ...
            'match'), {'neveroddoreven'});
egal(strsplit(strtrim(evalc('regexp(''mississippi'', ''\w*(\w)(?@disp($1))\1\w*'', ''match'');'))), ...
     {'i', 'p', 'p'});
egal(strsplit(strtrim(evalc('regexp(''mississippi'', ''\w*?(\w)(?@disp($1))\1\w*'', ''match'');'))), ...
     {'m', 'i', 's'});
matches = {};
regexp('Euler Cauchy Boole', ...
    '(Euler\s)?(Cauchy\s)?(Boole)?(?@if(~isempty($&)),matches{end+1}=$&;end)(?!)');
egal(matches, {'Euler Cauchy Boole', 'Euler Cauchy ', 'Euler ', 'Cauchy Boole', 'Cauchy ', ...
     'Boole'});
egal(regexp('C:\', '(?(?@false)[A-Z]:\\|C)', 'match'), {'C'});

% --- regexprep
egal(regexprep('My flowers may bloom in May', 'M(\w+)y', 'April'), ...
     'My flowers may bloom in April');
egal(regexprep('My flowers may bloom in May', 'M(\w+)y', 'April', 'preservecase'), ...
     'My flowers april bloom in April');
egal(regexprep('un DEUX Trois', '(un|deux|trois)', 'quatre', 'preservecase'), ...
     'quatre QUATRE Quatre');
egal(regexprep('I walk up, they walked up, we are walking up.', 'walk(\w*) up', 'ascend$1'), ...
     'I ascend, they ascended, we are ascending.');
egal(regexprep('here are two sentences. neither is capitalized.', '(^|\.)\s*.', ...
     '${upper($0)}'), 'Here are two sentences. Neither is capitalized.');
egal(regexprep('abc', '^', '__', 'emptymatch'), '__abc');
egal(regexprep('Norma Jean Baker', '(\w+\s\w+)\s(\w+)', '$2, $1'), 'Baker, Norma Jean');
egal(regexprep('Whose woods these are I think I know.', '(.)\1', '--'), ...
     'Whose w--ds these are I think I know.');
egal(regexprep('globalization', '(^\w)(\w*)(\w$)', '$1${num2str(length($2))}$3'), 'g11n');
egal(regexprep('internationalization', '(^\w)(\w*)(\w$)', '$118$3'), 'i18n');
egal(regexprep('a,b', ',', '\n'), sprintf('a\nb'));
egal(regexprep('5', '5', '\$$0\\'), '$5\');
egal(regexprep('aaaa', 'a', 'b', 2), 'abaa');
egal(regexprep('aaaa', 'a', 'b', 'once'), 'baaa');
egal(regexprep('k=v', '(?<cle>\w)=(?<val>\w)', '$<val>=$<cle>'), 'v=k');
egal(regexprep('un deux', 'deux', '[$`|$'']'), 'un [un |]');
egal(regexprep("a b", ' ', ''), "ab");

% --- un long texte n'epuise pas la pile
long = repmat('ab', 1, 200000);
egal(numel(regexp(long, '(?:a|b)*', 'match', 'once')), 400000);
egal(numel(regexp(long, '(a)(b)', 'tokens')), 200000);

% --- motifs fautifs
for motif = {'(a', 'a)', '[a', '*a', 'a\', '(?<1x', '\2', '(?(3)a)', '[z-a]', 'a{3,2}'}
    try
        regexp('a', motif{1});
        error('test:accepte', 'le motif %s est accepte', motif{1});
    catch e
        assert(strcmp(e.identifier, 'MATLAB:regexp:badPattern'), '%s', e.message);
    end
end
% trop de quantificateurs, une expression qui s'insere elle-meme : une erreur,
% non un plantage
sansFin = '(??@sansFin)a';
for motif = {['a' repmat('*', 1, 100000)], sansFin}
    try
        regexp('aaa', motif{1});
        error('test:accepte', 'motif accepte');
    catch e
        assert(strcmp(e.identifier, 'MATLAB:regexp:badPattern'), '%s', e.message);
    end
end
disp('expressions regulieres : tout passe');
