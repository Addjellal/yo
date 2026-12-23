function y = dbgSomme(n)
% la première ligne exécutable est la quatrième

y = 0;
for k = 1:n
    y = y + dbgAutre(k);
end
y = y + 1;
end

function z = dbgAutre(k)
z = k;
end
