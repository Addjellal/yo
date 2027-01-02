% test_fonctions_courantes.m — fonctions de MATLAB ajoutées par familles.
% Les valeurs attendues viennent des exemples des pages de MathWorks, ou de
% numpy, scipy et mpmath quand un commentaire le dit.
disp('--- fonctions courantes ---');
pres = @(a, b, t) isequal(size(a), size(b)) && all(abs(a(:) - b(:)) <= t);

%% Coordonnées
[t, r] = cart2pol([5 3.5355 0 -10], [0 3.5355 10 0]);
assert(pres(t, [0 pi/4 pi/2 pi], 1e-12) && pres(r, [5 5 10 10], 1e-4));
[t, r, z] = cart2pol([1; -5], [0; 0], [7; 10]);
assert(isequal(t, [0; pi]) && isequal(r, [1; 5]) && isequal(z, [7; 10]));
[x, y, z] = pol2cart([0 pi/2], [3; 2], 1);
assert(pres(x, [3 0; 2 0], 1e-15) && pres(y, [0 3; 0 2], 1e-15) && z == 1);
[a, e, r] = cart2sph([1 1 -1 -1], [1 -1 1 -1], [1 1 -1 -1]);
assert(pres(a, [1 -1 3 -3] * pi / 4, 1e-15));
assert(pres(e, [1 1 -1 -1] * atan(1 / sqrt(2)), 1e-15) && pres(r, sqrt(3) * ones(1, 4), 1e-15));
[x, y, z] = sph2cart(a, e, r);
assert(pres([x; y; z], [1 1 -1 -1; 1 -1 1 -1; 1 1 -1 -1], 1e-14));

%% Trigonométrie
assert(isequal(sinpi([0 1/2 1 3/2 2 -1/2 -1 1e15]), [0 1 0 -1 0 -1 0 0]));
assert(isequal(cospi([0 1/2 1 3/2 2 -1/2 -1 1e15]), [1 0 -1 0 1 0 -1 1]));
% mpmath : sinpi(0.3+0.2i), cospi(0.3+0.2i), cospi(0.49999).
assert(abs(sinpi(0.3+0.2i) - (0.974033881027733 + 0.394100606067748i)) < 1e-14);
assert(abs(cospi(0.3+0.2i) - (0.707677038284762 - 0.542432949038381i)) < 1e-14);
assert(abs(cospi(0.49999) - 3.14159265307616e-05) < 1e-17);
assert(isnan(sinpi(Inf)) && isnan(cospi(-Inf)));
assert(pres(asec([0.5i 1+3i -2.2+1i]), [1.5708+1.4436i 1.4749+0.2970i 1.9503+0.1833i], 1e-4));
assert(pres(acot([0.5i 1+3i -2.2+1i]), [1.5708-0.5493i 0.1093-0.3059i -0.3689-0.1506i], 1e-4));
assert(pres(acotd([0 20 Inf]), [90 2.8624 0], 1e-4));
assert(pres(acotd(1+1i), 31.7175-23.0535i, 1e-4));
assert(pres([asecd(2) acscd(2)], [60 30], 1e-12) && pres(acsc(2), pi / 6, 1e-15));
assert(pres([asech(0.5) acsch(2) acoth(2)], [acosh(2) asinh(0.5) atanh(0.5)], 1e-15));
assert(acsch(0) == Inf);

%% Résultats réels seulement
assert(isequal(realpow(-2 * ones(3), pascal(3)), [-2 -2 -2; -2 4 -8; -2 -8 64]));
assert(isequal(realsqrt([4 0]), [2 0]) && isequal(reallog([1 0]), [0 -Inf]));
refus(@() realpow(-1, 0.5), 'MATLAB:realpow:complexResult');
refus(@() realsqrt(-1), 'MATLAB:realsqrt:complexResult');
refus(@() reallog([1 -1]), 'MATLAB:reallog:complexResult');

%% bsxfun, flipdim, clip, allfinite, anynan
A = [1 2 10; 3 4 20; 9 6 15];
D = bsxfun(@rdivide, bsxfun(@minus, A, mean(A)), std(A));
assert(pres(D, [-0.8006 -1 -1; -0.3203 0 1; 1.1209 1 0], 1e-4));
assert(isequal(bsxfun(@gt, [8; 17; 20; 24], [0 10 21]), logical([1 0 0; 1 1 0; 1 1 0; 1 1 1])));
assert(isequal(size(bsxfun(@plus, ones(2, 1, 3), ones(1, 4))), [2 4 3]));
refus(@() bsxfun(@plus, [1 2], [1 2 3]), 'MATLAB:bsxfun:arrayDimensionsMustMatch');
assert(isequal(flipdim([1 4; 2 5; 3 6], 1), [3 6; 2 5; 1 4]));
assert(isequal(clip(1:7, 3, 6), [3 3 3 4 5 6 6]));
assert(isequal(clip(repmat((1:7)', 1, 4), 1:4, 6), ...
               [1 2 3 4; 2 2 3 4; 3 3 3 4; 4 4 4 4; 5 5 5 5; 6 6 6 6; 6 6 6 6]));
assert(isequaln(clip([NaN -5 5], 0, 1), [NaN 0 1]) && isa(clip(int8(5), 0, 3), 'int8'));
T = table([0.1; 0.95], datetime([2016; 2021], 1, 1), 'VariableNames', {'num', 'dt'});
bas = table(0.2, datetime(2018, 1, 1), 'VariableNames', {'num', 'dt'});
haut = table(0.9, datetime(2020, 1, 1), 'VariableNames', {'num', 'dt'});
C = clip(T, bas, haut, 'DataVariables', {'num', 'dt'}, 'ReplaceValues', false);
assert(isequal(C.Properties.VariableNames, {'num', 'dt', 'num_clipped', 'dt_clipped'}));
assert(isequal(C.num_clipped, [0.2; 0.9]) && isequal(C.dt_clipped, datetime([2018; 2020], 1, 1)));
assert(allfinite([1 2]) && ~allfinite([1 2+Inf * 1i]) && allfinite([]));
assert(anynan([1 NaN]) && ~anynan([1 Inf]) && ~anynan([]));

%% rmse et mape
F = [1 2; 10 5; 9 10];
A = [1; 9; 10];
assert(pres(rmse(F, A), [0.8165 2.3805], 1e-4) && pres(rmse(F(:, 1), A), 0.8165, 1e-4));
assert(pres(rmse(F, A, 'all'), sqrt(mean((F - A) .^ 2, 'all')), 1e-15));
assert(pres(rmse(F, A, [1 2]), rmse(F, A, 'all'), 1e-15));
assert(pres(rmse([1 NaN 3], [1 1 1], 'omitnan'), sqrt(2), 1e-15));
assert(isnan(rmse([1 NaN 3], [1 1 1])));
assert(pres(rmse(F, A, 'Weights', [2 1 1]), [sqrt(2 / 4) sqrt(18 / 4)], 1e-15));
assert(pres(mape([90 120], [100 100]), 15, 1e-12));

%% zeros, ones, eye, rand d'apres un modele : 'like'
assert(isequal(size(zeros(2, 3, 'like', 0.3)), [2 3]) && isa(ones(2, 'like', single(1)), 'single'));
assert(isa(zeros('like', int8([1 2])), 'int8') && isscalar(zeros('like', int8([1 2]))));
assert(~isreal(zeros(1, 2, 'like', 1i)) && isequal(eye(2, 'like', uint8(3)), uint8(eye(2))));
Z = zeros(2, 3, 'like', sparse(1));
assert(issparse(Z) && isequal(size(Z), [2 3]) && issparse(eye(2, 'like', sparse(1))));
assert(isa(rand(1, 2, 'like', single(3)), 'single'));
refus(@() zeros(2, 'like', {1}), 'MATLAB:like:UnsupportedClass');

%% Bessel, Hankel, Airy : mpmath, à 30 chiffres
relatif = @(a, b) all(abs(a - b) <= 1e-13 * abs(b));
assert(relatif(besselj([0 1 2.5 30], [50 29 1000 12]), [0.055812327669251815 ...
                        0.0069342045592652512 -0.020905772723406794 2.5522590430344171e-10]));
assert(relatif(bessely([0 7 0.5], [50 2 -3]), [-0.098064995470077079 -271.54802536799367 ...
                        0.0-0.45604882079463318i]));
assert(relatif(besseli([0 2.5 1], [20 3 3+4i]), [43558282.559553533 1.5153394466819651 ...
                        -3.0683095812730114-1.5310157285037969i]));
assert(relatif(besselk([0 2.5 1 0], [0.1 3 3+4i -2]), [2.4270690247020166 0.084060631974117383 ...
                        -0.0056734204013233075+0.028666936579007819i ...
                        0.11389387274953344-7.1615284390502567i]));
assert(relatif([besselh(1, 2-1i) besselh(1, 2, 2-1i)], [1.3900302343202819+0.06361725634730355i ...
                        0.19121655078657474+0.096248131988248558i]));
assert(relatif([airy(-5) airy(1, 2) airy(2, -5) airy(3, 1+1i)], [0.35076100902411432 ...
                        -0.053090384433653632 -0.13836913490160058 ...
                        0.075662844174965993+0.78370099878545528i]));
assert(besseli(0, 0) == 1 && besselk(0, 0) == Inf && bessely(1, 0) == -Inf && besselj(2, 0) == 0);
assert(isreal(besselj(2, -3)) && ~isreal(besselj(0.5, -3)) && ~isreal(besselk(0, -1)));
assert(besseli(0, 1000) == Inf && relatif(besseli(0, 1000, 1), 0.012617240455891257));
assert(isequal(size(besselj((0:2)', 1:4)), [3 4]));
refus(@() besselj(0, 1, 2), 'MATLAB:besselj:InvalidScale');

%% expint, erfcx, gammaincinv, betaincinv
assert(relatif(expint([1 1+2i -1 30]), [0.21938393439552027 ...
                        -0.12678428559155967-0.035081582928187016i ...
                        -1.8951178163559368-3.1415926535897932i 3.0215520106888125e-15]));
assert(relatif(erfcx([-3 0.5 1.5 3.25 35]), [16205.988853999587 0.61569034419292587 ...
                        0.3215854164543175 0.16633534842682188 0.016113130956815979]));
assert(relatif(gammaincinv([0.5 0.99], [2 10]), [1.6783469900166607 18.783117393312524]));
assert(relatif(gammaincinv(1e-20, 2, 'upper'), 49.983197987090745));
assert(relatif(betaincinv([0.2 0.5], [1 2.5], [2 0.5]), [0.10557280900008413 0.9044741819621789]));
assert(expint(0) == Inf && expint(Inf) == 0);
assert(isequal(erfcx([-Inf 0 Inf]), [Inf 1 0]));
assert(isequal(gammaincinv([0 1], 2), [0 Inf]) && isequal(betaincinv([0 1], 2, 3), [0 1]));
assert(isnan(gammaincinv(1.1, 2)));

%% legendre
P = legendre(2, 0:0.1:0.2);
assert(pres(P, [-0.5 -0.485 -0.44; 0 -0.2985 -0.5879; 3 2.97 2.88], 1e-4));
x = 0:0.2:1;
assert(pres(legendre(1, x, 'sch'), [x; sqrt(1 - x .^ 2)], 1e-15));
assert(pres(legendre(1, x, 'norm'), [sqrt(1.5) * x; sqrt(0.75) * sqrt(1 - x .^ 2)], 1e-15));
assert(isequal(size(legendre(3, rand(2, 4))), [4 2 4]) && isequal(legendre(0, [0.1 0.2]), [1 1]));
% mpmath : degre 5 en 0.3, puis degre 60 normalise.
P = legendre(5, 0.3);
assert(relatif(P', [0.34538625 0.1607983766388439 -10.462725 8.6591446160619699 ...
                    234.76635 -746.50941479523719]));
P = legendre(60, 0.3, 'norm');
assert(relatif(P([1 8 61])', [0.74756288775296439 -0.42350784717512871 0.12383453888696287]));
refus(@() legendre(2, 1.5), 'MATLAB:legendre:XOutOfRange');

%% fftn, ifftn
X = reshape(mod((1:24) * 7, 11), 2, 3, 4);
Y = fftn(X);
assert(abs(Y(1) - sum(X(:))) < 1e-12 && pres(Y(:, :, 1), fft2(sum(X, 3)), 1e-12));
assert(pres(ifftn(Y), X, 1e-14) && isreal(ifftn(Y, 'symmetric')));
assert(isequal(size(fftn(X, [4 4 8])), [4 4 8]) && pres(fftn([1 2; 3 4]), [10 -2; -4 0], 1e-15));
assert(isa(fftn(single(X)), 'single'));

%% hankel, rosser, cplxpair
assert(isequal(hankel(1:4), [1 2 3 4; 2 3 4 0; 3 4 0 0; 4 0 0 0]));
assert(isequal(hankel([2 4 6], 6:-1:1), [2 4 6 5 4 3; 4 6 5 4 3 2; 6 5 4 3 2 1]));
ancien = warning('off', 'MATLAB:hankel:AntiDiagonalConflict');
assert(isequal(hankel([1 2 3], [4 5 7 9]), [1 2 3 5; 2 3 5 7; 3 5 7 9]));
warning(ancien);
assert(issymmetric(rosser) && pres(eig(rosser), ...
       [-10 * sqrt(10405); 0; 510 - 100 * sqrt(26); 1000; 1000; 510 + 100 * sqrt(26); ...
        1020; 10 * sqrt(10405)], 1e-9));
assert(isequal(cplxpair([3 1+2i -1i 1-2i 1i]), [-1i 1i 1-2i 1+2i 3]));
assert(isequal(size(cplxpair([1+1i 2; 1-1i 1])), [2 2]));
refus(@() cplxpair([1+1i 2]), 'MATLAB:cplxpair:ComplexNumbersPaired');

%% motifs de texte
% Les exemples des pages de MathWorks.
txt = ["String was introduced in R2016b."; "Pattern was added in R2020b."];
assert(isequal(extract(txt, "R" + digitsPattern(4) + ("a" | "b")), ["R2016b"; "R2020b"]));
txt = ["This" "is a" "1x6" "string" "array" "."];
assert(isequal(contains(txt, lettersPattern), logical([1 1 1 1 1 0])));
assert(isequal(startsWith(txt, lettersPattern), logical([1 1 0 1 1 0])));
assert(isequal(matches(txt, lettersPattern), logical([1 0 0 1 1 0])));
assert(isequal(count(txt, lettersPattern), [1 2 1 1 1 0]));
assert(isequal(endsWith(["a1" "1a"], digitsPattern), [true false]));
txt = ["1 fish" "[1,0,0] fish"];
assert(isequal(replace(txt, digitsPattern, "#"), ["# fish" "[#,#,#] fish"]));
assert(isequal(insertAfter(txt, digitsPattern, "!"), ["1! fish" "[1!,0!,0!] fish"]));
assert(isequal(insertBefore(txt(1), lettersPattern, "a "), "1 a fish"));
assert(isequal(erase(txt, "," | "]" | "["), ["1 fish" "100 fish"]));
assert(isequal(extract("lazy", wildcardPattern), repmat("", 5, 1)));
assert(isequal(extract("aa aba abaa a a123a a!?.a", "a" + wildcardPattern + "a"), ...
               ["aa"; "aba"; "aba"; "a a"; "a123a"; "a!?.a"]));
assert(isequal(extract("a,b;c", wildcardPattern(1, Inf, 'Except', "," | ";") + ...
                       ("," | ";" | textBoundary("end"))), ["a,"; "b;"; "c"]));
txt = "bb bab babab babaaabab";
ab = "a" | "b";
assert(replace(txt, "b" + asFewOfPattern(ab) + "b", "*") == "* * *ab *aaa*");
assert(replace(txt, "b" + asFewOfPattern(ab, 3) + "b", "*") == "bb bab * *ab");
assert(replace(txt, "b" + asFewOfPattern(ab, 3, 4) + "b", "*") == "bb bab * ba*ab");
assert(replace(txt, "b" + asManyOfPattern(ab) + "b", "*") == "* * * *");
assert(replace(txt, "b" + asManyOfPattern(ab, 3) + "b", "*") == "bb bab * *");
assert(replace(txt, "b" + asManyOfPattern(ab, 3, 4) + "b", "*") == "bb bab * ba*ab");
assert(contains("abc123", alphanumericsPattern + digitsPattern));
assert(~contains("abc123", possessivePattern(alphanumericsPattern) + digitsPattern));
assert(contains("abc", caseInsensitivePattern("ABC"), 'IgnoreCase', false));
assert(~contains("ABC", caseSensitivePattern("abc"), 'IgnoreCase', true));
assert(isequal(extract("foo foobar", "foo" + optionalPattern("bar")), ["foo"; "foobar"]));

%% bornes des motifs
txt = "123 abc .?! def 456";
assert(replace(txt, digitBoundary, "|") == "|123| abc .?! def |456|");
assert(isequal(extract(txt, digitBoundary("start") + wildcardPattern(1, inf) + ...
                       digitBoundary("end")), ["123"; "456"]));
assert(replace("123 abc .?!", ~digitBoundary, "|") == "1|2|3 |a|b|c| |.|?|!|");
txt = "This is line one" + newline + "Here is line two";
assert(isequal(extract(txt, lineBoundary + lettersPattern), ["This"; "Here"]));
assert(isequal(extract(txt, ~lineBoundary + lettersPattern + ~lineBoundary), ...
               ["his"; "is"; "line"; "on"; "ere"; "is"; "line"; "tw"]));
txt = ["This text is first"; "Here is the second"];
assert(isequal(extract(txt, ~textBoundary + lettersPattern + ~textBoundary), ...
               ["his" "text" "is" "firs"; "ere" "is" "the" "secon"]));
assert(replace("abc 123", lookAheadBoundary("b" | "2"), "|") == "a|bc 1|23");
assert(replace("abc 123", ~lookAheadBoundary("b" | "2"), "|") == "|ab|c| |12|3|");
assert(replace("abc 123", lookBehindBoundary("b" | "2"), "|") == "ab|c 12|3");
assert(replace("un deux", whitespaceBoundary, "|") == "un| |deux");
assert(replace("un 2", alphanumericBoundary("end"), "|") == "un| 2|");
assert(isequal(strfind('Find the letters.', lettersPattern), [1:4 6:8 10:16]));
assert(isequal(strfind('Find the letters.', letterBoundary + lettersPattern), [1 6 10]));

%% motifs : expressions, noms, decoupage
txt = "bat cat can car coat court CUT ct CAT-scan";
e = 'c[aeiou]+t';
assert(isequal(extract(txt, regexpPattern(e)), ["cat"; "coat"]));
assert(isequal(extract(txt, regexpPattern(e) + whitespacePattern + lettersPattern), ...
               ["cat can"; "coat court"]));
assert(isequal(extract(txt, regexpPattern(e, 'IgnoreCase', true)), ["cat"; "coat"; "CUT"; "CAT"]));
txt = "First Line" + newline + "Second Line";
assert(count(txt, regexpPattern('.+')) == 1);
assert(count(txt, regexpPattern('.+', DotExceptNewline=true)) == 2);
assert(isequal(extract("Hello World", regexpPattern('. *', FreeSpacing=true)), "Hello World"));
calcul = asManyOfPattern(digitsPattern | characterListPattern("+-*/="), 1);
calcul = namedPattern(calcul);
long = asManyOfPattern(calcul + whitespacePattern) + calcul;
assert(isequal(extract("What is the answer to 1 + 1? Oh, I know! 1 + 1 = 2!", long), ...
               ["1 + 1"; "1 + 1 = 2"]));
vu = evalc('disp(long)');
assert(contains(vu, 'asManyOfPattern(calcul + whitespacePattern) + calcul') && ...
       contains(vu, 'calcul: asManyOfPattern(digitsPattern | characterListPattern("+-*/="),1)'));
assert(contains(evalc('disp(maskedPattern(digitsPattern, "an") + "-")'), 'an + "-"'));
assert(isequal(extract("a-b]c^", characterListPattern("-]^")), ["-"; "]"; "^"]));
assert(isequal(extract("été 12" + char([1633 1634]), digitsPattern), "12" + char([1633 1634])));
[morceaux, entre] = split("a1b22c", digitsPattern);
assert(isequal(morceaux, ["a"; "b"; "c"]) && isequal(entre, ["1"; "22"]));
assert(extractBefore("ab12c", digitsPattern) == "ab" && ...
       strcmp(extractAfter('ab12c', digitsPattern), 'c'));
assert(ismissing(extractBefore("ab", digitsPattern)));
assert(isequal(extractBetween("a[1]b[22]", "[", characterListPattern("]")), ["1"; "22"]));
assert(strcmp(eraseBetween('a<b>c', "<", pattern(">"), 'Boundaries', 'inclusive'), 'ac'));
assert(replaceBetween("a<b>c", pattern("<"), ">", "x") == "a<x>c");
assert(extract("All's well", 1) == "A");
assert(isequal(extract({'a1'; 'b2'}, digitsPattern), {'1'; '2'}));
assert(contains("a.c", pattern(".")) && ~contains("abc", pattern(["." "*"])));
refus(@() ~digitsPattern, 'MATLAB:pattern:NegateNonBoundary');
refus(@() digitsPattern(3, 2), 'MATLAB:pattern:InvalidRange');
refus(@() extract(["a1"; "b"], digitsPattern), 'MATLAB:string:MustHaveSameNumberOfMatches');
refus(@() [digitsPattern, "a"], 'MATLAB:pattern:Concatenation');

%% versions et conversions de texte
assert(~verLessThan('matlab', '8.4') && verLessThan('matlab', '99.1'));
refus(@() verLessThan('inconnue', '1.0'), 'MATLAB:verLessThan:missingToolbox');
ici = matlabRelease;
assert(~isMATLABReleaseOlderThan("R2020a") && ~isMATLABReleaseOlderThan(ici.Release));
assert(isMATLABReleaseOlderThan(ici.Release, "release", 1) && isMATLABReleaseOlderThan("R2099a"));
refus(@() isMATLABReleaseOlderThan("20b"), 'MATLAB:isMATLABReleaseOlderThan:InvalidReleaseInput');
assert(isStringScalar("Mercure") && ~isStringScalar('Mercure') && ~isStringScalar(["a" "b"]));
[a, b, c] = convertCharsToStrings('volts', 3, {'x' 'y'});
assert(isequal(a, "volts") && b == 3 && isequal(c, ["x" "y"]) && isstring(c));
assert(isequal(convertCharsToStrings(['ab'; 'cd']), "acbd"));
[a, b] = convertStringsToChars(["Venus" "Terre"], "Mars");
assert(isequal(a, {'Venus', 'Terre'}) && strcmp(b, 'Mars') && ischar(b));

%% smoothdata
% La page rend une fenetre de 4 pour ce signal.
rng(0, "twister");
x = 1:100;
A = cos(2*pi*0.05*x + 2*pi*rand) + 0.5*randn(1, 100);
[B, fenetre] = smoothdata(A, "gaussian");
assert(fenetre == 4 && pres(B, smoothdata(A, "gaussian", 4), 0));
[B, fenetre] = smoothdata(A);
assert(pres(B, movmean(A, fenetre), 1e-14) && ~isequal(B, A));
N = A;
N([1 50 51 52 100]) = NaN;
assert(pres(smoothdata(N, 'movmedian', [2 3]), movmedian(N, [2 3], 'omitnan'), 1e-14));
B = smoothdata(N, 'movmean', 3);
assert(isnan(B(51)) && ~any(isnan(B([1:50 52:100]))));
assert(isequal(find(isnan(smoothdata(N, 'movmean', 3, 'includenan'))), [1 2 49:53 99 100]));
assert(pres(smoothdata(A, 'sgolay', 9, 'Degree', 3), sgolayfilt(A, 3, 9), 1e-13));
t = datetime(2017, 1, 1) + hours(0:99);
[B, fenetre] = smoothdata(A, 'loess', hours(7), 'SamplePoints', t);
assert(pres(B, smoothdata(A, 'loess', 7), 1e-12) && fenetre == hours(7));
% Regressions locales : references numpy, selon les formules de la page
% « Filtering and Smoothing Data » (tricube, puis cinq tours bicarres).
t = 1:20;
y = cos(t .^ 1.5) + 8 * (t == 9);
k = [1 5 10 19];
B = smoothdata(y, 'lowess', 7);
assert(pres(B(k), [0.0430744646167775 0.020520374062481 2.1910634038543266 ...
                   0.3380546174913042], 1e-13));
B = smoothdata(y, 'loess', 7);
assert(pres(B(k), [0.1890553092909799 -0.2199928252995338 3.1364680108609098 ...
                   0.4153230754845647], 1e-13));
B = smoothdata(y, 'rlowess', 7);
C = [0.5687190996235527 0.2959182907461183 1.008313910891704 0.3400777929307952];
assert(pres(B(k), C, 1e-12) && ~any(isnan(smoothdata(y, 'rloess', 7))));
B = smooth(y, 7, 'rlowess');
assert(pres(B(k)', C, 1e-12));
assert(pres(smoothdata(magic(4), 2, 'movmean', 2), ...
            [16 9 2.5 8; 5 8 10.5 9; 9 8 6.5 9; 4 9 14.5 8], 1e-14));
% Abscisses irregulieres : la fenetre se compte en abscisse.
assert(pres(smoothdata([1 2 6], 'movmean', 2, 'SamplePoints', [0 1 5]), [1 1.5 6], 0));
T = table((1:5)', [1; 2; 9; 4; 5], 'VariableNames', {'t', 'y'});
U = smoothdata(T, 'movmedian', 3, 'DataVariables', 'y', 'ReplaceValues', false);
assert(isequal(U.y, T.y) && isequal(U.y_smoothed, [1.5; 2; 4; 5; 4.5]));
assert(isa(smoothdata(single(A)), 'single') && isequal(size(smoothdata(ones(2, 3, 4))), [2 3 4]));
refus(@() smoothdata(A, 'sgolay', 3, 'Degree', 3), 'MATLAB:smoothdata:DegreeTooLarge');
refus(@() smoothdata(A, 'movmean', 3, 'SmoothingFactor', 0.5), ...
      'MATLAB:smoothdata:SmoothingFactorWithWindow');

%% sgolayfilt
x = cos((1:20)' .^ 1.5);
y = sgolayfilt(x, 3, 7);
% scipy.signal.savgol_filter.
assert(pres(y([1 3 10 19])', [0.19880082 -0.16319476 0.12257039 0.41193693], 1e-8));
assert(isequal(size(y), [20 1]) && pres(sgolayfilt([x 2*x]', 3, 7, [], 2), [y 2*y]', 1e-14));
assert(pres(sgolayfilt(x, 3, 7, 5 * ones(7, 1)), y, 1e-14));
refus(@() sgolayfilt(x, 3, 6), 'signal:sgolayfilt:MustBeOdd');

%% RandStream
rng(1, 'twister');
attendu = [rand(1, 3), randn(1, 2), randi(10, 1, 2), randperm(5)];
rng(7);
apres = rand(1, 4);
rng(7);
s = RandStream('mt19937ar', 'Seed', 1);
assert(rand == apres(1) && s.Seed == 1);
obtenu = [rand(s, 1, 3), randn(s, 1, 2), randi(s, 10, 1, 2), randperm(s, 5)];
assert(isequal(obtenu, attendu) && rand == apres(2));
etat = s.State;
a = rand(s, 2);
s.State = etat;
assert(isequal(rand(s, 2), a) && isequal(size(etat), [625 1]));
c = RandStream(s);
assert(rand(c) == rand(s) && c ~= s);
reset(s);
assert(isequal(rand(s, 1, 3), attendu(1:3)));
reset(s, 7);
assert(isequal(rand(s, 1, 4), apres) && s.Seed == 7);
% Le flux global : rand en tire, et l'ancien reprend ou il en etait.
ancien = RandStream.setGlobalStream(s);
reset(s, 7);
assert(isequal([rand, rand(s)], apres(1:2)) && RandStream.getGlobalStream == s);
RandStream.setGlobalStream(ancien);
assert(rand == apres(3) && rand(s) == apres(3));
assert(contains(evalc('disp(ancien)'), '(current global stream)'));
s = RandStream('twister', 'Seed', 7, 'NormalTransform', 'Inversion');
assert(pres(randn(s, 1, 4), -sqrt(2) * erfcinv(2 * apres), 1e-15));
assert(strcmp(s.Type, 'mt19937ar') && isa(rand(s, 2, 'single'), 'single'));
refus(@() RandStream('mrg32k3a'), 'MatLibre:RandStream:Generateur');
refus(@() RandStream('inconnu'), 'MATLAB:RandStream:UnknownRNGType');
refus(@() RandStream.create('mt19937ar', 'NumStreams', 3), ...
      'MATLAB:RandStream:create:MultipleStreamsNotSupported');

%% daspect, pbaspect
f = figure('Visible', 'off');
[x, y] = meshgrid(-2:0.2:2);
surf(x, y, x .* exp(-x .^ 2 - y .^ 2));
zlim([-0.5 0.5]);
assert(pres(daspect, [4 4 1], 1e-14) && strcmp(daspect('mode'), 'auto'));
daspect([1 2 2]);
assert(isequal(get(gca, 'DataAspectRatio'), [1 2 2]) && strcmp(daspect('mode'), 'manual'));
% Les longueurs des axes suivent : 4/1, 4/2 et 1/2.
assert(pres(pbaspect, [1 0.5 0.125], 1e-14) && strcmp(pbaspect('mode'), 'auto'));
daspect auto
pbaspect([2 1 1]);
assert(isequal(pbaspect, [2 1 1]) && pres(daspect, [2 4 1], 1e-14));
plot(1:10);
axis equal
assert(isequal(daspect, [1 1 1]) && strcmp(get(gca, 'DataAspectRatioMode'), 'manual'));
axis square
assert(strcmp(daspect('mode'), 'auto') && strcmp(pbaspect('mode'), 'manual'));
axis normal
assert(strcmp(pbaspect('mode'), 'auto'));
pbaspect(gca, 'manual');
assert(strcmp(get(gca, 'PlotBoxAspectRatioMode'), 'manual') && isequal(pbaspect, [1 1 1]));
refus(@() daspect([1 0 1]), 'MATLAB:daspect:InvalidAspectRatio');
refus(@() pbaspect('large'), 'MATLAB:pbaspect:InvalidMode');
close(f);

%% polarhistogram
f = figure('Visible', 'off');
theta = [0.1 1.1 5.4 3.4 2.3 4.5 3.2 3.4 5.6 2.3 2.1 3.5 0.6 6.1];
h = polarhistogram([theta NaN Inf], 6);
assert(isequal(h.Values, [2 1 3 4 1 3]) && pres(h.BinEdges, (0:6) * pi / 3, 1e-14));
assert(numel(findobj(gca, 'Type', 'patch')) == 6);
h.Normalization = 'pdf';
assert(abs(sum(h.Values .* diff(h.BinEdges)) - 1) < 1e-14);
h.DisplayStyle = 'stairs';
assert(isempty(findobj(gca, 'Type', 'patch')));
% L'exemple de la page : memes tirages, memes effectifs.
rng(0);
theta = atan2(rand(100000, 1) - 0.5, 2 * (rand(100000, 1) - 0.5));
h = polarhistogram(theta, 25, 'FaceColor', 'red', 'FaceAlpha', 0.3);
assert(isequal(h.Values([1:5 25]), [6232 7236 4699 2717 1908 6363]));
assert(isequal(h.BinLimits, [-pi pi]) && abs(h.BinWidth - 2 * pi / 25) < 1e-14);
assert(isequal(get(findobj(gca, 'Type', 'patch', 'Tag', ''), 'FaceAlpha'), repmat({0.3}, 24, 1)));
h = polarhistogram([-0.1 0.2 7], [0 0.5 1 1.5 2] * pi);
assert(isequal(h.Values, [2 0 0 1]));
h = polarhistogram('BinEdges', [0 pi/3 pi 3*pi/2 2*pi], 'BinCounts', [5 3 4 6]);
assert(isequal(h.Values, [5 3 4 6]) && strcmp(h.BinWidth, 'nonuniform'));
refus(@() polarhistogram(1, [0 7]), 'MATLAB:polarhistogram:InvalidEdges');
close(f);

%% gradient a trois dimensions
[x, y, z] = meshgrid(0:0.5:2, 0:3, [0 1 3 4]);
[gx, gy, gz] = gradient(2 * x + 3 * y .* z, 0:0.5:2, 0:3, [0 1 3 4]);
assert(pres(gx, 2 * ones(4, 5, 4), 1e-13) && pres(gy, 3 * z, 1e-13) && pres(gz, 3 * y, 1e-13));
assert(isequal(size(gradient(rand(3, 4, 5))), [3 4 5]));
[gx, gy] = gradient([1 2 4; 3 6 12], 2);
assert(isequal(gx, [0.5 0.75 1; 1.5 2.25 3]) && isequal(gy, [1 2 4; 1 2 4]));

%% isosurface, isocaps, isonormals
% L'exemple de la page : 1693 sommets, 3348 faces, et ses premiers sommets.
[x, y, z] = meshgrid(-3:0.25:3);
V = x .* exp(-x .^ 2 - y .^ 2 - z .^ 2);
[F, S] = isosurface(x, y, z, V, 1e-4);
assert(isequal(size(S), [1693 3]) && isequal(size(F), [3348 3]));
page = [0.25 -0.25 -2.7918; 0.2181 -0.25 -2.75; 0.25 -0.4366 -2.75; 0.5 -0.5 -2.8698];
for k = 1:size(page, 1)
    assert(min(max(abs(S - page(k, :)), [], 2)) < 6e-5);
end
% Ses faces tournent comme celles de la page, et le gradient leur est normal.
n = cross(S(F(:, 2), :) - S(F(:, 1), :), S(F(:, 3), :) - S(F(:, 1), :), 2);
assert(all(sum(n .* isonormals(x, y, z, V, S(F(:, 1), :)), 2) > 0));
% Une sphere : l'aire et le volume.
[x, y, z] = meshgrid(-1.2:0.1:1.2);
[F, S, C] = isosurface(x, y, z, -(x .^ 2 + y .^ 2 + z .^ 2), -1, z);
n = cross(S(F(:, 2), :) - S(F(:, 1), :), S(F(:, 3), :) - S(F(:, 1), :), 2);
assert(abs(sum(vecnorm(n, 2, 2)) / 2 - 4 * pi) < 0.01 * 4 * pi && pres(C, S(:, 3), 1e-14));
assert(abs(abs(sum(sum(n .* S(F(:, 1), :), 2))) / 6 - 4 * pi / 3) < 0.01 * 4 * pi / 3);
% Du bruit, plein de faces ambigues : la surface et ses bouchons se referment.
rng(1);
R = rand(9, 10, 11);
S = isosurface(R, 0.5);
for cote = ["above" "below"]
    T = isocaps(R, 0.5, cote);
    points = [S.vertices; T.vertices];
    faces = [S.faces; T.faces + size(S.vertices, 1)];
    [~, ~, memes] = unique(round(points * 1e9), 'rows');
    faces = reshape(memes(faces), [], 3);
    aretes = sort([faces(:, [1 2]); faces(:, [2 3]); faces(:, [3 1])], 2);
    [~, ~, rang] = unique(aretes, 'rows');
    assert(~any(mod(accumarray(rang, 1), 2)));
end
assert(all(T.facevertexcdata <= 0.5 + 1e-12));
T = isosurface(R, 0.5, 'noshare');
assert(size(T.vertices, 1) == 3 * size(S.faces, 1));
T = isocaps(1:2, 1:2, 1:2, cat(3, [0 1; 0 1], [0 1; 0 1]), 0.5, 'xmax');
assert(isequal(size(T.faces), [2 3]) && all(T.vertices(:, 1) == 2));
assert(pres(isonormals(2 * x + y, [3 3 3; 4 5 6], 'negate'), -[0.2 0.1 0; 0.2 0.1 0], 1e-13));
f = figure('Visible', 'off');
p = patch(S, 'FaceColor', 'red');
assert(isequal(get(p, 'Faces'), S.faces) && pres(get(p, 'Vertices'), S.vertices, 0));
isonormals(R, p);
assert(pres(get(p, 'VertexNormals'), isonormals(R, S.vertices), 1e-14));
p = patch([0 1 1], [0 0 1], 'r');
assert(isequal(p.Faces, 1:3) && isequal(p.Vertices, [0 0; 1 0; 1 1]));
refus(@() isosurface(rand(3, 3), 0.5), 'MATLAB:isosurface:VolumeTooSmall');
close(f);

%% stream2, stream3, streamline
[x, y] = meshgrid(-2:0.2:2);
L = stream2(x, y, -y, x, [1 1.5], [0 0], [0.1 100]);
assert(isequal(size(L), [1 2]) && isequal(size(L{1}), [100 2]));
assert(isequal(L{1}(1, :), [1 0]) && all(abs(hypot(L{2}(:, 1), L{2}(:, 2)) - 1.5) < 1e-3));
L = stream2(ones(4, 6), zeros(4, 6), 1, 2, 0.5);
assert(pres(L{1}, [1:0.5:6; 2 * ones(1, 11)]', 1e-14));
L = stream2(ones(4, 6), zeros(4, 6), 9, 2);
assert(isempty(L{1}));
% Dans l'espace, sur une grille irreguliere : une droite.
[x, y, z] = meshgrid([0 1 3 4], 0:2, [0 2 3]);
L = stream3(x, y, z, x * 0 + 2, x * 0 + 1, x * 0 + 1, 0, 0, 0);
assert(size(L{1}, 2) == 3 && pres(L{1}(:, 1), 2 * L{1}(:, 2), 1e-13));
assert(pres(L{1}(:, 2), L{1}(:, 3), 1e-13) && L{1}(end, 1) > 3.8);
f = figure('Visible', 'off');
h = streamline(L);
assert(isscalar(h) && pres(get(h, 'ZData'), L{1}(:, 3)', 0));
[x, y] = meshgrid(-2:0.2:2);
h = streamline(gca, x, y, -y, x, [0.5 1 1.5], 0, 'Color', 'r', 'LineWidth', 2);
assert(numel(h) == 3 && isequal(get(h(2), 'Color'), [1 0 0]) && get(h(3), 'LineWidth') == 2);
refus(@() stream2(ones(3), ones(4), 1, 1), 'MATLAB:stream:SizeMismatch');
close(f);

%% dde23, ddesd, ddeset, ddeget
% y' = -y(t-1), y = 1 avant 0 : un polynome sur chaque intervalle.
o = ddeset('RelTol', 1e-9, 'AbsTol', 1e-11);
s = dde23(@(t, y, Z) -Z, 1, 1, [0 3], o);
q = 0:0.05:3;
exact = 1 - q + max(q - 1, 0) .^ 2 / 2 - max(q - 2, 0) .^ 3 / 6;
assert(pres(deval(s, q), exact, 1e-12) && strcmp(s.solver, 'dde23'));
assert(all(ismember([0 1 2 3], s.x)) && pres(s.yp, -deval_passe(s, s.x - 1), 1e-12));
% Les deux exemples de la page, contre une integration par etapes (scipy).
f = @(t, y, Z) [-2 * Z(1, 1) + y(2); y(1) - 2 * Z(2, 2)];
s = dde23(f, [2; 1], [0.1; 0.5], [0 10], ddeset('RelTol', 1e-7, 'AbsTol', 1e-9));
assert(pres(s.y(:, end), [-8.4210504674; -7.8150955597], 1e-4));
s = dde23(f, [2; 1], [0.1; 0.5], [0 10]);
assert(pres(s.y(:, end), [-8.42105; -7.81510], 0.5) && numel(s.x) < 100);
o = ddeset('Events', @(t, y, Z) deal(y(1), 0, 0), 'RelTol', 1e-7, 'AbsTol', 1e-9);
s = dde23(@(t, y, Z) -2 * Z * (1 + y), 1, @(t) t, [0 10], o);
assert(pres(s.xe, [1.67376799 4.27590090 5.98725916 8.66869537], 1e-5));
assert(isequal(s.ie, [1 1 1 1]) && all(abs(s.ye) < 1e-9));
% Valeur de depart imposee, arret sur evenement, reprise, retard minuscule.
s = dde23(@(t, y, Z) -Z, 1, 0, [0 2], ddeset('InitialY', 1));
assert(pres(deval(s, [0.5 1 1.5 2]), [1 1 0.5 0], 1e-12));
g = @(t, y, Z) -Z;
s = dde23(g, 1, 1, [0 3], ddeset('Events', @(t, y, Z) deal(y, 1, -1)));
assert(pres(s.x(end), 1, 1e-12) && isequal(s.x(end), s.xe));
a = dde23(g, 1, 1, [0 1.3]);
b = dde23(g, 1, a, [1.3 3]);
assert(b.x(1) == 0 && b.x(end) == 3 && pres(deval(b, 0:0.5:3), exact(1:10:end), 1e-12));
s = dde23(g, 1e-3, 1, [0 1]);
assert(pres(s.y(end), exp(-1.0010015), 1e-4) && numel(s.x) < 40);
% Un retard qui depend de la solution : y1 = log(t), y2 = 1/t.
s = ddesd(@(t, y, Z) [y(2); -Z(2) * y(2) ^ 2 * exp(1 - y(2))], @(t, y) exp(1 - y(2)), ...
          @(t) [log(t); 1 / t], [0.1 5], ddeset('RelTol', 1e-6, 'AbsTol', 1e-6));
assert(pres(s.y, [log(s.x); 1 ./ s.x], 2e-5) && strcmp(s.solver, 'ddesd'));
s = ddesd(g, 1, 1, [0 2]);
assert(pres(s.y(end), -0.5, 1e-10));
o = ddeset(ddeset('RelTol', 1e-4, 'max', 2), ddeset('RelTol', 1e-5));
assert(ddeget(o, 'RelTol') == 1e-5 && o.MaxStep == 2 && isempty(ddeget(o, 'AbsTol')));
assert(ddeget(o, 'AbsTol', 1e-6) == 1e-6 && numel(fieldnames(o)) == 11);
refus(@() ddeset('In', 1), 'MATLAB:ddeset:AmbiguousPropName');
refus(@() ddeset('Rien', 1), 'MATLAB:ddeset:InvalidPropName');
refus(@() dde23(g, -1, 1, [0 1]), 'MATLAB:dde23:NotPosLags');

disp('fonctions courantes : toutes les verifications passent');

function v = deval_passe(s, t)
    v = ones(size(t));
    v(t > 0) = deval(s, t(t > 0));
end

function refus(action, identifiant)
% L'action doit échouer, avec cet identifiant.
    try
        action();
    catch e
        assert(strcmp(e.identifier, identifiant), ...
               sprintf('%s attendu, %s obtenu : %s', identifiant, e.identifier, e.message));
        return
    end
    error('test:pasDErreur', 'Aucune erreur, %s attendu.', identifiant);
end
