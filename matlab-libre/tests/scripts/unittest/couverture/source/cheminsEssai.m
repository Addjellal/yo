function r = cheminsEssai(n)
% Une unite de couverture par forme du langage, pour test_couverture_tests.
    persistent appels
    if isempty(appels), appels = 0; end
    appels = appels + 1;
    r = 0;
    if n < 0
        r = -1;
    elseif n == 0
        r = 0;
    else
        r = 1;
    end
    switch n
        case {1, 2}
            r = r + 10;
        case 3
            r = r + 20;
        otherwise
            r = r + 30;
    end
    for k = 1:3
        if k == 2, continue, end
        r = r + k;
    end
    while true
        break
    end
    try
        if n == 7
            error('essai:sept', 'sept');
        end
        r = r + interne(n);
    catch err
        r = numel(err.message);
    end
    texte = 'é😀'; r = r + 0 * numel(texte);
    eval('r = r + 1; r = r - 1;');
    f = @(x) x + 1;
    r = f(r) + jamais;
    return

    function v = interne(x)
        v = x * ...
            2;
    end
end

function v = jamais()
    v = 0;
end

function v = oubliee()
    v = 1;
end
