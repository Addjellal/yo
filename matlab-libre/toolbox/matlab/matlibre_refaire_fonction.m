function matlibre_refaire_fonction(H)
%MATLIBRE_REFAIRE_FONCTION Recalcule un tracé de fonction.
%   Fonction interne : elle n'existe pas dans MATLAB. Les poignées l'appellent
%   quand la fonction, un intervalle ou la finesse de H vient de changer.
%
%   Exemple :
%      h = fplot(@sin);
%      h.Function = @cos;              % passe par ici
%
%   Voir aussi FPLOT, FSURF, FCONTOUR, FIMPLICIT.
    sorte = get(H, 'Type');
    noms = {'Function', 'XFunction', 'YFunction', 'ZFunction', 'XRange', 'YRange', ...
            'TRange', 'URange', 'VRange', 'MeshDensity'};
    if startsWith(sorte, 'parameterized')
        noms([1 5 6]) = [];
        if endsWith(sorte, 'line')
            noms(end - 2:end - 1) = [];
        else
            noms(strcmp(noms, 'TRange')) = [];
        end
    elseif strcmp(sorte, 'functionline')
        noms = {'Function', 'XRange', 'MeshDensity'};
    else
        noms = {'Function', 'XRange', 'YRange', 'MeshDensity'};
    end
    r = struct();
    for k = 1:numel(noms)
        r.(noms{k}) = get(H, noms{k});
    end
    [x, y, z] = matlibre_echantillon(r, strcmp(sorte, 'implicitfunctionline'));
    % Le temps d'écrire les données, que l'objet garde en lecture seule.
    if endsWith(sorte, 'line')
        nu = matlibre_sorte(H, 'line');
    elseif endsWith(sorte, 'contour')
        nu = matlibre_sorte(H, 'contour');
        [x, y] = deal(x(1, :), y(:, 1));
    else
        nu = matlibre_sorte(H, 'surface');
    end
    set(nu, 'XData', x, 'YData', y);
    if ~isempty(z)
        set(nu, 'ZData', z);
    end
    matlibre_sorte(nu, sorte);
end
