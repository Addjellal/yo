function s = boucleEssai(n)
% Une boucle parallele, dont les tours se comptent.
    s = zeros(1, n);
    parfor k = 1:n
        v = tour(k);
        s(k) = v;
    end
end

function v = tour(k)
    v = k ^ 2;
end
