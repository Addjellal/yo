function [x, y, z] = matlibre_echantillon(r, implicite)
%MATLIBRE_ECHANTILLON Les points d'un tracé de fonction.
%   Fonction interne : elle n'existe pas dans MATLAB. [X,Y,Z] =
%   MATLIBRE_ECHANTILLON(R,IMPLICITE) évalue la fonction, ou les trois
%   fonctions, de la structure R sur ses intervalles. Une courbe a au moins
%   400 points : FPLOT « uses adaptive evaluation », ici le pas est constant.
%   IMPLICITE demande la courbe où la fonction s'annule.
%
%   Exemple :
%      r = struct('Function', @(x) 2 * x, 'XRange', [0 1], 'MeshDensity', 23);
%      [x, y] = matlibre_echantillon(r, false);
%      y(end)                          % 2
%
%   Voir aussi FPLOT, FSURF, FCONTOUR, FIMPLICIT.
    n = r.MeshDensity;
    if ~isnumeric(n) || ~isscalar(n) || ~(n >= 2) || n ~= floor(n) || isinf(n)
        error('MATLAB:hg:InvalidProperty', ...
              'MeshDensity must be an integer greater than or equal to 2.');
    end
    n = double(n);
    noms = fieldnames(r);
    plages = {};
    for k = 1:numel(noms)
        if endsWith(noms{k}, 'Range')
            p = double(r.(noms{k}));
            if ~isreal(p) || numel(p) ~= 2 || ~all(isfinite(p)) || ~(p(1) < p(2))
                error('MATLAB:hg:InvalidProperty', ...
                      '%s must be a two-element vector of increasing values.', noms{k});
            end
            plages{end + 1} = p;                                     %#ok<AGROW>
        end
    end
    z = [];
    if isfield(r, 'Function') && isscalar(plages)
        x = linspace(plages{1}(1), plages{1}(2), max(n, 400));
        y = matlibre_evaluer_sur(r.Function, x)';
    elseif isscalar(plages)
        t = linspace(plages{1}(1), plages{1}(2), max(n, 400));
        x = matlibre_evaluer_sur(r.XFunction, t)';
        y = matlibre_evaluer_sur(r.YFunction, t)';
        if ~isempty(r.ZFunction)
            z = matlibre_evaluer_sur(r.ZFunction, t)';
        end
    else
        u = linspace(plages{1}(1), plages{1}(2), n);
        v = linspace(plages{2}(1), plages{2}(2), n);
        [x, y] = meshgrid(u, v);
        if ~isfield(r, 'Function')
            [u, v] = deal(x, y);
            x = matlibre_evaluer_grille(r.XFunction, u, v);
            y = matlibre_evaluer_grille(r.YFunction, u, v);
            z = matlibre_evaluer_grille(r.ZFunction, u, v);
        else
            z = matlibre_evaluer_grille(r.Function, x, y);
            if implicite
                % La ligne de niveau zéro, ses morceaux séparés par des NaN.
                morceaux = matlibre_contour_segments(contourc(u, v, z, [0 0]));
                points = zeros(2, 0);
                for k = 1:numel(morceaux)
                    points = [points, morceaux{k}, [NaN; NaN]];      %#ok<AGROW>
                end
                x = points(1, 1:end - 1);
                y = points(2, 1:end - 1);
                z = [];
            end
        end
    end
end
