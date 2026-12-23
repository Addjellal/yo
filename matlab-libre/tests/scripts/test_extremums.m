% max, min, cummax, cummin, cumsum, cumprod et bounds : leurs options.
% Pages « max », « min », « cummax », « cummin », « cumsum », « cumprod » et
% « bounds ».
A = [1.77 -0.005 NaN -2.95; NaN 0.34 NaN 0.19];
egal(max(A, [], "includemissing"), [NaN 0.34 NaN 0.19])
egal(max(A, [], 'omitnan'), [1.77 0.34 NaN 0.19])
egal(max(A, [], 2, 'includenan'), [NaN; NaN])
[M, I] = max([1 2 3; 4 5 6], [], 2, "linear");
egal(M, [3; 6]), egal(I, [5; 6])
egal(max([-1 2 -9], [], "ComparisonMethod", "abs"), -9)
egal(min([-1 2 -9], [], 'ComparisonMethod', 'abs'), -1)
egal(max([1 -5], [-3 3], 'ComparisonMethod', 'abs'), [-3 -5])
egal(max([1 NaN], [2 3], 'includenan'), [2 NaN]), egal(max([1 NaN], [2 3]), [2 3])

% plusieurs dimensions, « all »
B = reshape(1:24, 2, 3, 4);
egal(squeeze(max(B, [], [1 3]))', [20 22 24]')
[m, i] = min(B, [], [1 2], 'linear');
egal(m(:)', [1 7 13 19]), egal(i(:)', [1 7 13 19]), egal(size(m), [1 1 4])
[m, i] = max(B, [], 'all'); egal([m i], [24 24])
C = randn(4, 3, 2, 5); C(7) = NaN;
P = reshape(permute(C, [2 4 1 3]), 15, 4, 2);
egal(permute(max(C, [], [2 4]), [1 3 2]), permute(max(P), [2 3 1]))
egal(max(NaN(2, 2), [], [1 2]), NaN)
r = max(int8([1 2; 3 4]), [], [1 2]); egal(r, int8(4))
grand = intmax('int64');
r = max([grand - 1, grand], [], [1 2]); assert(r == grand)
egal(size(max(zeros(0, 3), [], [1 2])), [0 1])

% les complexes : le module, puis l'argument
assert(max([3+4i 5 -5]) == -5 && min([3+4i 5 -5]) == 5)
egal(max(1+2i, [1 3i]), [1+2i 3i])
egal(max([3+4i 5 -5], [], 'ComparisonMethod', 'real'), complex(5))

refuse(@() max([1 2], [], 'zut')), refuse(@() max([1 2], [], 0)), refuse(@() max([1 2], [], [1 1]))
refuse(@() max([1 2], [3 4], 1)), refuse(@() cummax([1 2], 'zut')), refuse(@() cumsum([1 2], 'zut'))

% les cumuls
A = [3 5 NaN 4; 2 6 2 9; 1 3 0 NaN];
egal(cummax(A, "includenan"), [3 5 NaN 4; 3 6 NaN 9; 3 6 NaN NaN])
egal(cummin(A, "includenan"), [3 5 NaN 4; 2 5 NaN 4; 1 3 NaN NaN])
egal(cummax(A), [3 5 NaN 4; 3 6 2 9; 3 6 2 9])
D = cat(3, [1 2; 3 4], [9 10; 11 12], [5 6; 7 8]);
egal(cummin(D, 3, "reverse"), cat(3, [1 2; 3 4], [5 6; 7 8], [5 6; 7 8]))
egal(cummax(D, 3, "reverse"), cat(3, [9 10; 11 12], [9 10; 11 12], [5 6; 7 8]))
egal(cummax(D, 4), D)
r = cummax([1 grand 3], 'reverse'); assert(isequal(r, [grand grand 3]) && isa(r, 'int64'))
A = [9 10 3; 10 7 6; 2 1 10];
egal(cumsum(A, 2, "reverse"), [22 13 3; 23 13 6; 13 11 10])
egal(cumprod(A, "reverse"), [180 70 180; 20 7 60; 2 1 10])
egal(cumsum(int8([100 100; 1 2]), "reverse"), int8([101 102; 1 2]))
A = [3 5 NaN 4; 2 6 NaN 9; 1 3 5 NaN];
egal(cumsum(A, "omitnan"), [3 5 0 4; 5 11 0 13; 6 14 5 13])
egal(cumsum(A), [3 5 NaN 4; 5 11 NaN 13; 6 14 NaN NaN])
A(3, 3) = 0;
egal(cumprod(A, "omitnan"), [3 5 1 4; 6 30 1 36; 6 90 0 36])

% bounds
[b, h] = bounds([1 2; 3 0]); egal([b; h], [1 0; 3 2])
[b, h] = bounds([1 2; 3 0], "all"); egal([b h], [0 3])
[b, h] = bounds([1 NaN 3], "omitnan"); egal([b h], [1 3])
[b, h] = bounds([1 NaN 3], "includenan"); egal([b h], [NaN NaN])
[b, h] = bounds(B, [1 3]); egal([b; h], [1 3 5; 20 22 24])
disp('extremums : ok')

function egal(obtenu, attendu)
    assert(isequaln(obtenu, attendu) && strcmp(class(obtenu), class(attendu)), ...
           'Obtenu : %s', mat2str(obtenu))
end
function refuse(f)
    leve = false;
    try, f(); catch, leve = true; end
    assert(leve, 'Une erreur etait attendue : %s', func2str(f))
end
