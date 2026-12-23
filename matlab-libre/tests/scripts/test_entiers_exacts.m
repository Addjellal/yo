% Les entiers de 64 bits exacts là où un double les arrondissait, les
% littéraux 0x et 0b, dec2bin et ses voisines, et le nombre écrit dans un
% texte.
disp('--- entiers exacts ---');
M = intmax('int64');
a = [M - int64(1), M; intmin('int64') + int64(1), int64(5)];
u = intmax('uint64') - uint64(3);
texte = @(x) mat2str(x);   % tous les chiffres, sans la classe

% === déplacer, répéter, choisir ===========================================
assert(strcmp(texte(fliplr(a)), ...
    '[9223372036854775807 9223372036854775806;5 -9223372036854775807]'));
assert(isequal(flipud(flipud(a)), a) && isequal(circshift(circshift(a, 1), -1), a));
assert(isequal(rot90(rot90(a, 1), 3), a) && isequal(permute(permute(a, [2 1]), [2 1]), a));
assert(strcmp(texte(repmat(u, 1, 2)), '[18446744073709551612 18446744073709551612]'));
assert(isequal(repmat(a, 2, 1), [a; a]));
assert(isequal(triu(a), [a(1, :); int64(0) a(2, 2)]));
assert(isequal(tril(a), [a(1, 1) int64(0); a(2, :)]));
assert(isequal(diag(a), [a(1, 1); a(2, 2)]) && isequal(diag(diag(a)), [a(1, 1) 0; 0 a(2, 2)]));
[l, c, v] = find(a);
assert(isequal([l c], [1 1; 2 1; 1 2; 2 2]) && isequal(v, a(:)));
assert(isequal(nonzeros(a), a(:)));
blocs = mat2cell(a, [1 1], 2);
assert(isequal(blocs{1}, a(1, :)) && isequal(blocs{2}, a(2, :)));
assert(isequal(mat2cell('abcd', 1, [1 3]), {'a', 'bcd'}));
assert(isequal(mat2cell({1 2; 3 4}, 2, [1 1]), {{1; 3}, {2; 4}}));

% la classe suit les éléments
assert(isa(diag(int8([1 2])), 'int8') && isa(diag([true false]), 'logical'));
assert(isequal(diag('ab'), ['a' char(0); char(0) 'b']));
assert(isa(kron(int8([100 2]), [2 1]), 'int8'));
assert(isequal(kron(int8([100 2]), [2 1]), int8([127 100 4 2])));
assert(isequal(kron(a, int64([1; 0])), [a(1, :); 0 0; a(2, :); 0 0]));
assert(isa(kron(single(1), 2), 'single') && isequal(kron([1 2], [1; 1i]), [1 2; 1i 2i]));

% === arrondir =============================================================
assert(isequal(floor(a), a) && isequal(ceil(a), a) && isequal(fix(a), a) && isequal(round(a), a));
assert(isequal(round(int8([125 -14 15]), -1), int8([127 -10 20])));
assert(strcmp(texte(round(int64(2)^60 + int64(3), -2)), '1152921504606847000'));
assert(isequal(floor([-1.5 1.5]), [-2 1]) && isequal(fix([-1.5 1.5]), [-1 1]));

% === médiane, mode, moyenne ===============================================
% « median(int8(1:4)) » vaut int8 3 dans la page
assert(isa(median(int8(1:4)), 'int8') && median(int8(1:4)) == 3);
assert(isequal(median(a), [int64(-1) int64(2)^62 + int64(2)]));
assert(isequal(median(a, 2), [M; int64(3) - int64(2)^62]));
assert(isa(median(single([1 2])), 'single') && median(single([1 2])) == 1.5);
[m, f, c] = mode([M, M - int64(1), M - int64(1), M]);
assert(m == M - int64(1) && f == 2 && isequal(c{1}, [M - int64(1); M]));
assert(isa(mode(uint16([3 3 5])), 'uint16') && mode([1 2 2 NaN]) == 2);
assert(isa(mean(int8([1 2])), 'double') && mean(int8([1 2])) == 1.5);
assert(isa(mean(single([1 2])), 'single') && isa(mean(single([1 2]), 'double'), 'double'));
assert(isequal(mean(int8([1 2; 4 6]), 2, 'native'), int8([2; 5])));
assert(isa(mean([true false], 'native'), 'double'));

% === switch, sprintf ======================================================
switch M
    case M - int64(1), choix = 1;
    case {int64(5), M}, choix = 2;
    otherwise, choix = 3;
end
assert(choix == 2);
assert(strcmp(sprintf('%x %X %o %u %s', M - int64(1), intmax('uint64'), u, u, u), ...
    ['7ffffffffffffffe FFFFFFFFFFFFFFFF 1777777777777777777774 ' ...
     '18446744073709551612 18446744073709551612']));
assert(strcmp(sprintf('%x', 'ab'), '6162') && strcmp(sprintf('%x', 3.5), '3.500000e+00'));
assert(strcmp(sprintf('%d %f %e %X', 46 * ones(1, 4)), '46 46.000000 4.600000e+01 2E'));

% === littéraux 0x et 0b : les exemples de la page =========================
A = 0x2A;
assert(isa(A, 'uint8') && A == 42 && isequal(0b101010, uint8(42)));
assert(isequal(0x2As32, int32(42)) && isa(0x2As32, 'int32') && isa(0xFFs8, 'int8'));
assert(0xFFs8 == -1 && 0XfF == 255 && 0B11 == 3);
C = [0xFF000000001F123As64 0x1234FFFFFFFFFFFs64];
assert(strcmp(texte(C), '[-72057594035891654 81997179153022975]'));
assert(isa(0x100, 'uint16') && isa(0x12345, 'uint32') && isa(0x123456789, 'uint64'));
assert(0xFFFFFFFFFFFFFFFF == intmax('uint64') && 0x8000000000000000s64 == intmin('int64'));
registre = 0b10010110;
assert(bitshift(bitand(registre, 0b10000), -4) == 1 && bitset(registre, 5, 0) == 134);
masque = @(x) bitand(x, 0x0F);
assert(strcmp(func2str(masque), '@(x)bitand(x,0x0F)') && masque(uint8(255)) == 15);
assertError(@() eval('0x1FFu8;'), 'MatLibre:litteral:depassement');
assertError(@() eval('0x1FFFFFFFFFFFFFFFF;'), 'MatLibre:litteral:depassement');

% === dec2bin, dec2hex, bin2dec, hex2dec : les exemples des pages ==========
assert(strcmp(dec2bin(23), '10111') && strcmp(dec2bin(23, 8), '00010111'));
assert(strcmp(dec2bin(23, 1), '10111') && strcmp(dec2bin(12.5), '1100'));
assert(strcmp(dec2bin(-1), '11111111') && strcmp(dec2bin(-16), '11110000'));
assert(strcmp(dec2bin(-3, 12), '111111111101') && strcmp(dec2bin(-129), '1111111101111111'));
assert(strcmp(dec2bin(0, 0), '0') && isequal(dec2bin([1 5; 2 3]), ['001'; '010'; '101'; '011']));
assert(isequal(dec2bin([-1 300]), ['111111111'; '100101100']));
assert(strcmp(dec2bin(0x8F), '10001111') && strcmp(dec2bin(M), repmat('1', 1, 63)));
assert(strcmp(dec2hex(1023, 6), '0003FF') && strcmp(dec2hex(1023, 1), '3FF'));
assert(strcmp(dec2hex(-1), 'FF') && strcmp(dec2hex(-16), 'F0') && strcmp(dec2hex(-1, 4), 'FFFF'));
assert(strcmp(dec2hex(intmax('uint64')), 'FFFFFFFFFFFFFFFF'));
assert(strcmp(dec2hex(intmin('int64')), '8000000000000000'));
assertError(@() dec2hex(10.5), 'MatLibre:dec2hex:fraction');
assertError(@() dec2bin(2^64), 'MatLibre:dec2bin:bornes');
assertError(@() dec2bin(NaN), 'MatLibre:dec2bin:bornes');
assert(bin2dec('0b11111111s8') == -1 && hex2dec('0xFFs8') == -1 && hex2dec('0xFFu8') == 255);
assert(isequal(hex2dec({'FF'; '10'}), [255; 16]) && isequal(bin2dec(["101" "11"]), [5 3]));
assert(isequal(bin2dec(['101'; '011']), [5; 3]) && bin2dec('1 0 1') == 5);
assertError(@() bin2dec('102'), 'MatLibre:bin2dec:chiffres');
assertError(@() hex2dec('G'), 'MatLibre:hex2dec:chiffres');
lastwarn('');
assert(hex2dec('FFFFFFFFFFFFFFFF') == 2^64);
[~, averti] = lastwarn();
assert(strcmp(averti, 'MatLibre:hex2dec:flintmax'));

% === un nombre dans un texte ==============================================
% « Rounds nonintegers toward zero. »
q = 'abc';
q(2) = 65.7;
assert(strcmp(q, 'aAc') && isequal(double(q), [97 65 99]));
q(5) = 66.6;
assert(isequal(double(q), [97 65 99 0 66]));
q = 'abcd';
q([1 3]) = [65.9 -4];
assert(isequal(double(q), [65 98 0 100]));
assert(strcmp(['a' 66.6], 'aB') && isequal(double(char([65.9 -3 70000])), [65 0 65535]));
disp('entiers exacts : tout est bon');

function assertError(f, id)
    try
        f();
    catch e
        assert(strcmp(e.identifier, id), 'erreur %s au lieu de %s', e.identifier, id);
        return
    end
    error('aucune erreur %s', id);
end
