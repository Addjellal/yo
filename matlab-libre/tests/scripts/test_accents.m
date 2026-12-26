function test_accents
%TEST_ACCENTS Le texte accentué se compte en caractères, non en octets.
%   Ce que doivent rendre les fonctions de texte sur « été », sur le signe
%   de l'euro et sur un caractère hors du plan de base, d'après les pages de
%   MathWorks :
%     char       « MATLAB stores all characters as Unicode characters using
%                the UTF-16 encoding » ; les codes vont de 0 à 65535 ;
%     strlength  « strlength counts the number of code units » ;
%     upper      Latin-1 pour un char, Unicode pour une chaîne ;
%     isspace    « recognizes all Unicode whitespace characters » ;
%     strtrim    n'ôte pas char(160), un blanc « significant » ;
%     fopen      UTF-8 si l'on ne dit pas l'encodage ;
%     fprintf    nbytes compte les octets de l'encodage du fichier.
%
%   Exemple :
%      test_accents
%
%   Voir aussi CHAR, STRLENGTH, UPPER, REGEXP, FOPEN.
    global ACCENTS_ECARTS
    ACCENTS_ECARTS = {};
    nettoyer = onCleanup(@() clear('-global', 'ACCENTS_ECARTS'));
    parties = {@codes, @casse, @renverser, @positions, @motifs, @decouper, @largeurs, ...
               @comparer, @tables, @caracteres, @matrices, @fichiers, @encodages, ...
               @accolades, @moities, @noms, @anciens};
    for k = 1:numel(parties)
        try
            parties{k}();
        catch e
            ACCENTS_ECARTS{end + 1} = sprintf('  %s : %s', func2str(parties{k}), e.message);
        end
    end
    if ~isempty(ACCENTS_ECARTS)
        error('MatLibre:test:Accents', '%d ecarts :\n%s', numel(ACCENTS_ECARTS), ...
              strjoin(ACCENTS_ECARTS, newline));
    end
    disp('test_accents : tout est juste');
end

function vaut(nom, obtenu, attendu)
    global ACCENTS_ECARTS
    try
        o = obtenu();
        juste = strcmp(class(o), class(attendu)) && isequal(o, attendu);
        if ~juste
            ACCENTS_ECARTS{end + 1} = sprintf('  %s : %s au lieu de %s', nom, ...
                                              montrer(o), montrer(attendu));
        end
    catch e
        ACCENTS_ECARTS{end + 1} = sprintf('  %s : %s', nom, e.message);
    end
end

function t = montrer(v)
    try
        if ischar(v)
            t = ['''' v ''' = ' mat2str(double(v))];
        else
            t = [class(v) ' ' char(jsonencode(v))];
        end
    catch
        t = class(v);
    end
end

% Les codes, la taille et l'indexation.
function codes()
    s = 'été';
    vaut('numel', @() numel(s), 3);
    vaut('size', @() size(s), [1 3]);
    vaut('length', @() length(s), 3);
    vaut('double', @() double(s), [233 116 233]);
    vaut('uint8', @() uint8(s), uint8([233 116 233]));
    vaut('uint16', @() uint16('€'), uint16(8364));
    vaut('char(233)', @() char(233), 'é');
    vaut('char d''un vecteur', @() char([233 116 233]), 'été');
    vaut('char(8364)', @() char(8364), '€');
    vaut('char(8451)', @() char(8451), '℃');
    vaut('char hors bornes', @() double(char([-3 70000 65.9])), [0 65535 65]);
    vaut('s(1)', @() s(1), 'é');
    vaut('s(2:3)', @() s(2:3), 'té');
    vaut('s(end)', @() s(end), 'é');
    vaut('s'' colonne', @() size(s'), [3 1]);
    vaut('s'' double', @() double(s'), [233; 116; 233]);
    vaut('affecter', @() remplacer(s, 1, 'à'), 'àté');
    vaut('retirer', @() retirer(s, 1), 'té');
    vaut('concatener', @() [s ' €'], 'été €');
    vaut('concatener un nombre', @() [s 233], 'étéé');
    vaut('s + 0', @() s + 0, [233 116 233]);
    vaut('intervalle', @() 'à':'ä', 'àáâãä');
    c = 'a😀b';
    vaut('emoji numel', @() numel(c), 4);
    vaut('emoji double', @() double(c), [97 55357 56832 98]);
    vaut('emoji char', @() char([55357 56832]), '😀');
    vaut('emoji moitie', @() double(c(2)), 55357);
    vaut('emoji recolle', @() [c(1:2) c(3:4)], c);
    vaut('emoji chaine recolle', @() string(c(1:2)) + string(c(3:4)), string(c));
    vaut('string d''un char', @() string(s), "été");
    vaut('char d''une chaine', @() char("été"), s);
    vaut('indexer une chaine', @() indexer("été", 3), 'é');
    vaut('chaine vers double', @() double(char("€")), 8364);
end

function s = remplacer(s, k, c)
    s(k) = c;
end

function s = retirer(s, k)
    s(k) = [];
end

function c = indexer(s, k)
    c = s{1}(k);
end

% « For character arrays, … Latin-1 » ; « the upper function supports Unicode »
% pour les chaînes.
function casse()
    vaut('upper', @() upper('été à la mer'), 'ÉTÉ À LA MER');
    vaut('lower', @() lower('ÉTÉ À LA MER'), 'été à la mer');
    vaut('upper sans majuscule Latin-1', @() upper('ß÷'), 'ß÷');
    vaut('upper chaine', @() upper("été œuf ÿ žar"), "ÉTÉ ŒUF Ÿ ŽAR");
    vaut('lower chaine', @() lower("ÉTÉ ŒUF Ÿ ΩΣ ЖЯ"), "été œuf ÿ ωσ жя");
    vaut('upper cellule', @() upper({'é', 'ça'}), {'É', 'ÇA'});
    vaut('upper d''une matrice', @() upper(['é'; 'a']), ['É'; 'A']);
end

function renverser()
    vaut('fliplr', @() fliplr('été!'), '!été');
    vaut('flip', @() flip('aé'), 'éa');
    vaut('reverse', @() reverse('abcé'), 'écba');
    vaut('reverse chaine', @() reverse("œuf"), "fuœ");
    vaut('s(end:-1:1)', @() renverse('déjà'), 'àjéd');
    vaut('circshift', @() circshift('éab', 1), 'béa');
    vaut('sort', @() sort('éaz'), 'azé');
    vaut('unique', @() unique('éaéa'), 'aé');
end

function s = renverse(s)
    s = s(end:-1:1);
end

% Les positions et les longueurs.
function positions()
    vaut('strlength', @() strlength('été'), 3);
    vaut('strlength chaine', @() strlength(["été", "a", "€uro"]), [3 1 4]);
    vaut('strlength emoji', @() strlength("😀"), 2);
    vaut('strlength cellule', @() strlength({'été', 'ab'}), [3 2]);
    vaut('strfind', @() strfind('été à été', 'été'), [1 7]);
    vaut('strfind apres', @() strfind('éa', 'a'), 2);
    vaut('strfind chaine', @() strfind("éa", "a"), 2);
    vaut('strfind double', @() strfind([233 1 233], 233), [1 3]);
    vaut('index', @() find('déjà' == 'j'), 3);
    vaut('strrep', @() strrep('été', 'é', 'e'), 'ete');
    vaut('strrep inverse', @() strrep('ete', 'e', 'é'), 'été');
    vaut('replace', @() replace("été", "t", "€"), "é€é");
    vaut('extractBefore position', @() extractBefore('été', 3), 'ét');
    vaut('extractBefore texte', @() extractBefore('déjà vu', ' vu'), 'déjà');
    vaut('extractBefore chaine', @() extractBefore("été", 2), "é");
    vaut('extractAfter position', @() extractAfter('été', 1), 'té');
    vaut('extractBetween', @() extractBetween("éàüb", 2, 3), "àü");
    vaut('insertAfter', @() insertAfter("éa", 1, "-"), "é-a");
    vaut('insertBefore', @() insertBefore('éa', 2, '-'), 'é-a');
    vaut('eraseBetween', @() eraseBetween("éàüb", 2, 3), "éb");
    vaut('replaceBetween', @() replaceBetween("éàüb", 2, 3, "-"), "é-b");
    vaut('count', @() count('été', 'é'), 2);
    vaut('contains', @() contains('déjà', 'à'), true);
    vaut('contains sans casse', @() contains("DÉJÀ", "déjà", 'IgnoreCase', true), true);
    vaut('startsWith', @() startsWith("été", "é"), true);
    vaut('strncmp', @() strncmp('été', 'étang', 2), true);
    vaut('strncmp 1', @() strncmp('été', 'èté', 1), false);
end

% Les expressions régulières : positions en caractères, « \w » prend toute
% lettre (« any alphabetic, numeric, or underscore character »).
function motifs()
    [d, f, j, m, t, n, p] = regexp('à été', '(t)é');
    vaut('regexp debut', @() d, 4);
    vaut('regexp fin', @() f, 5);
    vaut('regexp bornes des jetons', @() j, {[4 4]});
    vaut('regexp match', @() m, {'té'});
    vaut('regexp tokens', @() t, {{'t'}});
    vaut('regexp noms', @() isstruct(n), true);
    vaut('regexp split', @() p, {'à é', ''});
    vaut('regexp jeton accentue', @() regexp('clé=été', '(\S+)=(\S+)', 'tokens'), ...
         {{'clé', 'été'}});
    vaut('regexp nom', @() regexp('clé=été', '(?<a>.*)=(?<b>.*)', 'names'), ...
         struct('a', 'clé', 'b', 'été'));
    vaut('regexp point', @() regexp('éàü', '.', 'match'), {'é', 'à', 'ü'});
    vaut('regexp point positions', @() regexp('é€a', '.'), [1 2 3]);
    vaut('regexp mot', @() regexp('déjà vu', '\w+', 'match'), {'déjà', 'vu'});
    vaut('regexp ensemble', @() regexp('aéàb€', '[éà€]'), [2 3 5]);
    vaut('regexp ensemble nie', @() regexp('éa€', '[^é€]'), 2);
    vaut('regexp intervalle', @() regexp('aéz', '[à-ü]'), 2);
    vaut('regexp intervalle grec', @() regexp('aβz', '[α-ω]'), 2);
    vaut('regexp quantifie', @() regexp('ééé', 'é+', 'match'), {'ééé'});
    vaut('regexp quantifie 2', @() regexp('€€€', '€{2}', 'match'), {'€€'});
    vaut('regexp code', @() regexp('aéb', '\xE9'), 2);
    vaut('regexp code long', @() regexp('aé€b', '\x{20AC}'), 3);
    vaut('regexp vide', @() numel(regexp('été', 'x*', 'emptymatch')), 4);
    vaut('regexpi', @() regexpi('ÉTÉ', 'été', 'match'), {'ÉTÉ'});
    vaut('regexprep', @() regexprep('été', 'é', 'e'), 'ete');
    vaut('regexprep jeton', @() regexprep('été à', '(\w)(\w)', '$2$1'), 'téé à');
    vaut('regexprep casse', @() regexprep('l''été', '(\w)$', '-$1'), 'l''ét-é');
    vaut('regexp emoji', @() regexp('a😀b', 'b'), 4);
    vaut('regexp emoji match', @() regexp('a😀b', '😀', 'match'), {'😀'});
    vaut('regexp chaine', @() regexp("é1", '\d'), 2);
    vaut('regexp cellule', @() regexp({'é1', '1'}, '\d'), {2, 1});
end

function decouper()
    vaut('strsplit', @() strsplit('été,à', ','), {'été', 'à'});
    vaut('strsplit accent', @() strsplit('aébéc', 'é'), {'a', 'b', 'c'});
    vaut('split', @() split("aéb", "é"), ["a"; "b"]);
    vaut('strjoin', @() strjoin({'é', 'à'}, '€'), 'é€à');
    vaut('strtok', @() strtok('été ici'), 'été');
    vaut('strtok accent', @() strtok('aéb', 'é'), 'a');
    vaut('strtrim', @() strtrim('  é  '), 'é');
    vaut('strtrim insecable', @() strtrim([char(160) 'é ']), [char(160) 'é']);
    vaut('deblank', @() deblank('é  '), 'é');
    vaut('strip', @() strip("ééaé", "é"), "a");
    vaut('strcat', @() strcat('é', 'à'), 'éà');
    vaut('num2cell', @() num2cell('éa'), {'é', 'a'});
    vaut('strsplit fin', @() double(strtok('à,b', ',')), 224);
end

% « Minimum number of characters to print ».
function largeurs()
    vaut('sprintf %5s', @() sprintf('%5s|', 'été'), '  été|');
    vaut('sprintf %-5s', @() sprintf('%-5s|', 'été'), 'été  |');
    vaut('sprintf %.2s', @() sprintf('%.2s|', 'été'), 'ét|');
    vaut('sprintf %5s chaine', @() char(sprintf("%5s|", "été")), '  été|');
    vaut('sprintf %c', @() sprintf('%c.', 'été'), 'é.t.é.');
    vaut('sprintf %c code', @() sprintf('%c', 233), 'é');
    vaut('sprintf %s code', @() sprintf('%s', 8364), '€');
    vaut('sprintf \x', @() sprintf('\xE9'), 'é');
    vaut('sprintf \x long', @() double(sprintf('\x20AC')), 8364);
    vaut('sprintf %d d''un texte', @() sprintf('%d ', 'été'), '233 116 233 ');
    vaut('sprintf format accentue', @() sprintf('é%dà', 3), 'é3à');
    vaut('sprintf emoji', @() sprintf('%s', [55357 56832]), '😀');
    vaut('sprintf moitie', @() double(sprintf('%s', 55357)), 55357);
    vaut('compose', @() compose("%4s", "é"), "   é");
    vaut('pad', @() pad('é', 4), 'é   ');
    vaut('pad chaine', @() pad(["é", "abc"]), ["é  ", "abc"]);
    vaut('pad gauche', @() pad("é", 3, 'left', 'à'), "ààé");
    vaut('blanks', @() ['é' blanks(2)], 'é  ');
    vaut('strjust', @() strjust('é  ', 'right'), '  é');
    vaut('num2str d''un texte', @() num2str('été'), 'été');
    vaut('mat2str', @() mat2str('été'), '"été"');
end

function comparer()
    vaut('==', @() 'été' == 'éta', [true true false]);
    vaut('== lettre', @() 'été' == 'é', [true false true]);
    vaut('== chaine', @() "été" == 'été', true);
    vaut('strcmp', @() strcmp('été', "été"), true);
    vaut('strcmp faux', @() strcmp('été', 'ete'), false);
    vaut('strcmpi', @() strcmpi('ÉTÉ', 'été'), true);
    vaut('strcmpi chaine', @() strcmpi("ŒUF", "œuf"), true);
    vaut('isequal', @() isequal('é', char(233)), true);
    vaut('ismember', @() ismember('é', 'aéb'), true);
    vaut('ismember place', @() place('é', 'aéb'), 2);
    vaut('ismember cellule', @() ismember('é', {'a', 'é'}), true);
    vaut('switch', @() choisir('été'), 1);
    vaut('sort cellule', @() sort({'é', 'z', 'a'}), {'a', 'z', 'é'});
    vaut('validatestring', @() validatestring('ét', {'été', 'hiver'}), 'été');
    vaut('issorted', @() issorted('azé'), true);
end

function k = place(c, t)
    [~, k] = ismember(c, t);
end

function r = choisir(t)
    switch t
        case 'été'
            r = 1;
        otherwise
            r = 0;
    end
end

function tables()
    m = containers.Map({'été', 'hiver'}, {1, 2});
    vaut('Map', @() m('été'), 1);
    vaut('Map par codes', @() m(char([233 116 233])), 1);
    vaut('Map cles', @() m.keys(), {'hiver', 'été'});
    vaut('Map isKey', @() isKey(m, 'ete'), false);
    s = struct('nom', 'Élodie');
    vaut('champ', @() s.nom(1), 'É');
    vaut('struct2cell', @() struct2cell(s), {'Élodie'});
    t = table([1; 2], 'VariableNames', {'été'});
    vaut('nom de variable d''une table', @() t.Properties.VariableNames, {'été'});
    vaut('variable d''une table', @() t.('été'), [1; 2]);
    vaut('isvarname', @() isvarname('été'), false);
    vaut('func2str', @() func2str(@() 'été'), '@()''été''');
    vaut('eval', @() eval('numel(''été'')'), 3);
    vaut('jsondecode', @() jsondecode('"été"'), 'été');
    vaut('jsondecode code', @() jsondecode('"\u00e9"'), 'é');
    vaut('jsonencode', @() jsonencode('été'), '"été"');
    vaut('jsonencode tableau', @() jsonencode({'é', 'à'}), '["é","à"]');
end

function caracteres()
    vaut('isletter', @() isletter('é1€œ'), [true false false true]);
    vaut('isspace', @() isspace(['é ' char(160) char(8195)]), [false true true true]);
    vaut('isstrprop alpha', @() isstrprop('é1', 'alpha'), [true false]);
    vaut('isstrprop upper', @() isstrprop('Éé', 'upper'), [true false]);
    vaut('isstrprop lower', @() isstrprop('Éé', 'lower'), [false true]);
    vaut('isstrprop chaine', @() isstrprop("éa", 'alpha'), [true true]);
    vaut('ischar', @() ischar('é'), true);
    vaut('str2double', @() isnan(str2double('é')), true);
    vaut('sscanf %s', @() sscanf('été 3', '%s', 1), 'été');
    vaut('sscanf %c', @() sscanf('été', '%2c'), 'ét');
    vaut('textscan', @() textscan('été 3', '%s %d'), {{'été'}, int32(3)});
    vaut('strread de position', @() numel(char(textscan('é', '%s'))), 1);
end

function matrices()
    m = char('été', 'a');
    vaut('char matrice', @() size(m), [2 3]);
    vaut('char matrice ligne', @() m(1, :), 'été');
    vaut('char matrice blancs', @() m(2, :), 'a  ');
    vaut('cellstr', @() cellstr(m), {'été'; 'a'});
    vaut('string d''une matrice', @() string(m), ["été"; "a  "]);
    vaut('char d''une cellule', @() char({'é', 'abc'}), ['é  '; 'abc']);
    vaut('char de chaines', @() char(["é", "abc"]), ['é  '; 'abc']);
    vaut('[;]', @() ['été'; 'abc'], char('été', 'abc'));
    vaut('strvcat', @() strvcat('é', 'ab'), ['é '; 'ab']);
    vaut('repmat', @() repmat('é', 1, 3), 'ééé');
    vaut('reshape', @() reshape('éàüa', 2, 2), ['éü'; 'àa']);
    vaut('cellfun', @() cellfun(@numel, {'été', 'à'}), [3 1]);
    vaut('cellfun length', @() cellfun('length', {'été', 'à'}), [3 1]);
    vaut('arrayfun', @() arrayfun(@(c) double(c), 'éa'), [233 97]);
    vaut('evalc', @() evalc('fprintf(''été'')'), 'été');
    vaut('disp', @() evalc('disp(''été'')'), ['été' newline]);
end

function fichiers()
    nom = [tempname '.txt'];
    menage = onCleanup(@() delete(nom));
    fid = fopen(nom, 'w');
    n = fprintf(fid, '%s\n', 'été €');
    fclose(fid);
    vaut('fprintf octets', @() n, 10);
    fid = fopen(nom, 'r');
    octets = fread(fid)';
    vaut('fread octets', @() octets, [195 169 116 195 169 32 226 130 172 10]);
    frewind(fid);
    vaut('fread *char', @() fread(fid, [1 5], '*char'), 'été €');
    frewind(fid);
    vaut('fgetl', @() fgetl(fid), 'été €');
    vaut('ftell', @() ftell(fid), 10);
    frewind(fid);
    vaut('fgets', @() fgets(fid), ['été €' newline]);
    frewind(fid);
    vaut('fscanf', @() fscanf(fid, '%s', 1), 'été');
    fclose(fid);
    vaut('fileread', @() fileread(nom), ['été €' newline]);
    vaut('readlines', @() readlines(nom, 'EmptyLineRule', 'skip'), "été €");
    fid = fopen(nom, 'w');
    fwrite(fid, 'é');
    fwrite(fid, 'é', 'char');
    fclose(fid);
    fid = fopen(nom, 'r');
    octets = fread(fid)';
    fclose(fid);
    vaut('fwrite', @() octets, [233 195 169]);
    fid = fopen(nom, 'w', 'n', 'ISO-8859-1');
    fprintf(fid, 'été');
    fclose(fid);
    fid = fopen(nom, 'r', 'n', 'ISO-8859-1');
    octets = fread(fid)';
    frewind(fid);
    vaut('fopen Latin-1 lu', @() fgetl(fid), 'été');
    fclose(fid);
    vaut('fopen Latin-1 ecrit', @() octets, [233 116 233]);
    donnees = [tempname '.mat'];
    menageMat = onCleanup(@() delete(donnees));
    a = 'été €';
    b = "déjà";
    c = {'é'; 'à'};
    save(donnees, 'a', 'b', 'c');
    r = load(donnees);
    vaut('mat char', @() r.a, a);
    vaut('mat string', @() string(r.b), b);
    vaut('mat cell', @() r.c, c);
    dossier = [tempname '_été'];
    mkdir(dossier);
    menageDossier = onCleanup(@() rmdir(dossier, 's'));
    vaut('dossier accentue', @() isfolder(dossier), true);
    d = dir(fileparts(dossier));
    [~, court] = fileparts(dossier);
    vaut('dir', @() any(strcmp({d.name}, court)), true);
end

function encodages()
    vaut('unicode2native', @() unicode2native('été'), uint8([195 169 116 195 169]));
    vaut('unicode2native latin1', @() unicode2native('é', 'latin1'), uint8(233));
    vaut('native2unicode', @() native2unicode(uint8([195 169])), 'é');
    vaut('native2unicode latin1', @() native2unicode(uint8(233), 'latin1'), 'é');
    vaut('native2unicode emoji', ...
         @() double(native2unicode(uint8([240 159 152 128]), 'UTF-8')), [55357 56832]);
    vaut('base64encode', @() char(matlab.net.base64encode(unicode2native('é'))), 'w6k=');
end

% « Curly braces are used to access and modify characters within a string
% element » (page Create String Arrays).
function accolades()
    t = ["été" "ab"; "cé" missing];
    vaut('s{k}', @() t{1}, 'été');
    vaut('s{i,j}(n)', @() t{2, 1}(2), 'é');
    t{1, 2}(1) = 'É';
    vaut('s{k}(n) = c', @() t(1, 2), "Éb");
    t{1}(end) = [];
    vaut('s{k}(n) = []', @() t(1), "ét");
    id = '';
    try
        t{4};
    catch e
        id = e.identifier;
    end
    vaut('s{k} manquante', @() id, 'MATLAB:string:CannotConvertMissingElementToChar');
end

% Une moitie seule d'un caractere se garde, et ne s'ecrit que par U+FFFD.
function moities()
    h = char(55357);
    remplace = char(65533);
    vaut('moitie gardee', @() double(sprintf('a%s', h)), [97 55357]);
    vaut('moitie recollee', @() char(string(h) + char(56832)), char([55357 56832]));
    c = char([55357 56832]);
    vaut('strjoin de moities', @() strjoin([string(c(1)) string(c(2))], ''), string(c));
    vaut('replace en moities', ...
         @() replace("ab", ["a" "b"], [string(c(1)) string(c(2))]), string(c));
    vaut('sprintf de moities', @() string(sprintf('%s%s', c(1), c(2))), string(c));
    vaut('compose de moities', @() compose("%s%s", string(c(1)), string(c(2))), string(c));
    vaut('moitie a l''ecran', @() evalc('disp(char(55357))'), [remplace newline]);
    vaut('moitie dans une valeur', @() contains(evalc('c = {char(55357)}'), ...
                                                ['''' remplace '''']), true);
    nom = tempname;
    menage = onCleanup(@() delete(nom));
    fid = fopen(nom, 'w');
    fprintf(fid, '%s', ['a' c 'é' c]);
    fclose(fid);
    fid = fopen(nom);
    lus = {};
    while ~feof(fid) && numel(lus) < 20
        lus{end + 1} = fread(fid, 1, '*char'); %#ok<AGROW>
    end
    frewind(fid);
    deux = fread(fid, [1 2], '*char');
    suite = fread(fid, [1 Inf], '*char');
    fclose(fid);
    vaut('fread un par un', @() [lus{:}], ['a' c 'é' c]);
    vaut('fread jamais plus', @() max(cellfun(@numel, lus)), 1);
    vaut('fread coupe et reprend', @() {deux, suite}, {['a' c(1)], [c(2) 'é' c]});
    vaut('sscanf largeur', @() sscanf('étéé ab', '%2s'), 'étééab');
    fid = fopen(nom, 'w');
    n = fprintf(fid, '%s', h);
    fclose(fid);
    vaut('moitie dans un fichier', @() {n, fileread(nom)}, {3, remplace});
end

% Une adresse porte les octets UTF-8 ; un nom n'a que des lettres sans accent.
function noms()
    vaut('adresse accentuee', @() matlibre_url_encoder('été'), '%C3%A9t%C3%A9');
    vaut('adresse euro', @() matlibre_url_encoder('5 €'), '5%20%E2%82%AC');
    vaut('adresse vide', @() matlibre_url_encoder(''), '');
    vaut('genvarname', @() isvarname(genvarname('été')), true);
    vaut('genvarname du milieu', @() genvarname('aé'), 'a_0xE9_');
    vaut('nom valide', @() matlibre_nom_valide('été'), 'x_t_');
    vaut('nom valide du milieu', @() matlibre_nom_valide('aéb'), 'a_b');
end

% Un .mat d'un MatLibre d'avant rangeait les octets UTF-8 des textes : son
% en-tete dit « Platform: MATLIBRE, » la ou le nouveau dit « MATLIBRE-UTF16, ».
function anciens()
    nom = [tempname '.mat'];
    menage = onCleanup(@() delete(nom));
    a = char([195 169 116 195 169]);
    b = {char([226 130 172])};
    m = char([195 169 32; 97 98 99]);
    n = 'abc';
    save(nom, 'a', 'b', 'm', 'n');
    r = load(nom);
    vaut('mat nouveau', @() double(r.a), [195 169 116 195 169]);
    fid = fopen(nom);
    octets = fread(fid, '*uint8')';
    fclose(fid);
    entete = strrep(char(octets(1:116)), 'MATLIBRE-UTF16', 'MATLIBRE');
    octets(1:116) = uint8([entete blanks(116 - numel(entete))]);
    fid = fopen(nom, 'w');
    fwrite(fid, octets);
    fclose(fid);
    r = load(nom);
    vaut('mat ancien', @() r.a, 'été');
    vaut('mat ancien, cellule', @() r.b, {'€'});
    vaut('mat ancien, matrice', @() r.m, ['é  '; 'abc']);
    vaut('mat ancien, ascii', @() r.n, 'abc');
end
