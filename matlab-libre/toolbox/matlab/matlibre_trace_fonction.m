function H = matlibre_trace_fonction(genre, entrees)
%MATLIBRE_TRACE_FONCTION Ce que FPLOT, FSURF, FCONTOUR et leurs voisines ont
%   en commun. Fonction interne : elle n'existe pas dans MATLAB.
%   H = MATLIBRE_TRACE_FONCTION(GENRE,ENTREES) lit les fonctions, puis
%   l'intervalle, le style et les paires de la cellule ENTREES, trace, et rend
%   l'objet. GENRE est 'fplot', 'fplot3', 'fsurf', 'fmesh', 'fcontour' ou
%   'fimplicit'. GENRE 'points' rend les réglages d'un FPLOT, sans tracer.
%
%   Exemple :
%      h = matlibre_trace_fonction('fplot', {@sin, [0 pi]});
%      h.XRange                        % [0 pi]
%
%   Voir aussi FPLOT, FPLOT3, FSURF, FMESH, FCONTOUR, FIMPLICIT.
    [d, style, ~, paires] = matlibre_lire_trace(entrees);
    combien = find([cellfun(@(v) isnumeric(v) || islogical(v), d), true], 1) - 1;
    permis = struct('fplot', [1 2], 'points', [1 2], 'fplot3', 3, 'fsurf', [1 3], ...
                    'fmesh', [1 3], 'fcontour', 1, 'fimplicit', 1);
    if ~any(combien == permis.(genre)) || numel(d) > combien + 1
        if combien < min(permis.(genre)) && numel(d) == combien
            error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
        end
        error(['MATLAB:' genre ':InvalidInput'], ...
              'Input must be a function handle, followed by an interval.');
    end
    surface = any(strcmp(genre, {'fsurf', 'fmesh', 'fcontour', 'fimplicit'}));
    parametree = combien > 1;

    % Les réglages, et leurs valeurs quand rien n'est donné.
    if parametree
        fonctions = [d(1:combien), cell(1, 3 - combien)];
        r = struct('XFunction', {fonctions{1}}, 'YFunction', {fonctions{2}}, ...
                   'ZFunction', {fonctions{3}});
    else
        r = struct('Function', {d{1}});
    end
    if surface && parametree
        axes_ = {'URange', 'VRange'};
    elseif surface
        axes_ = {'XRange', 'YRange'};
    elseif parametree
        axes_ = {'TRange'};
    else
        axes_ = {'XRange'};
    end
    intervalle = [];
    if numel(d) > combien
        intervalle = double(d{end});
        if ~isempty(intervalle) && ~any(numel(intervalle) == [2, 2 * numel(axes_)])
            error(['MATLAB:' genre ':InvalidInterval'], ...
                  'Interval must be a vector of %d elements.', 2 * numel(axes_));
        end
        intervalle = repmat(reshape(intervalle, 1, []), 1, ...
                            2 * numel(axes_) / max(numel(intervalle), 1));
    end
    for k = 1:numel(axes_)
        mode = 'manual';
        if ~isempty(intervalle)
            plage = intervalle(2 * k - 1:2 * k);
        else
            mode = 'auto';
            plage = [-5 5];
            % Des limites déjà fixées sur l'axe l'emportent.
            lettre = axes_{k}(1);
            if any(lettre == 'XY') && ~strcmp(genre, 'points') && ishold() && ...
               strcmp(get(gca, [lettre 'LimMode']), 'manual')
                plage = get(gca, [lettre 'Lim']);
            end
        end
        r.(axes_{k}) = plage;
        r.([axes_{k} 'Mode']) = mode;
    end
    densites = struct('fplot', 23, 'points', 23, 'fplot3', 23, 'fsurf', 35, 'fmesh', 35, ...
                      'fcontour', 71, 'fimplicit', 151);
    r.MeshDensity = densites.(genre);
    % Une paire qui nomme un de ces réglages le change.
    noms = fieldnames(r);
    gardees = true(1, numel(paires));
    for k = 1:2:numel(paires)
        lequel = find(strcmpi(paires{k}, noms), 1);
        if ~isempty(lequel)
            r.(noms{lequel}) = paires{k + 1};
            if any(strcmp(noms{lequel}, axes_))
                r.([noms{lequel} 'Mode']) = 'manual';
            end
            gardees(k:k + 1) = false;
        end
    end
    paires = paires(gardees);
    if strcmp(genre, 'points')
        H = r;
        return;
    end

    [x, y, z] = matlibre_echantillon(r, strcmp(genre, 'fimplicit'));
    if ~isempty(style)
        style = {style};
    else
        style = {};
    end
    switch genre
        case {'fplot', 'fplot3'}
            sorte = 'functionline';
            if isempty(z)
                H = plot(x, y, style{:}, paires{:});
            else
                H = plot3(x, y, z, style{:}, paires{:});
            end
        case 'fimplicit'
            sorte = 'implicitfunctionline';
            H = plot(x, y, style{:}, paires{:});
        case 'fcontour'
            sorte = 'functioncontour';
            remplir = {};
            for k = numel(paires) - 1:-2:1
                if strcmpi(paires{k}, 'Fill')
                    remplir = paires(k:k + 1);
                    paires(k:k + 1) = [];
                end
            end
            [~, H] = contour(x(1, :), y(:, 1), z, style{:}, paires{:});
        otherwise
            sorte = 'functionsurface';
            % fmesh : des faces blanches et des arêtes colorées, comme mesh.
            if strcmp(genre, 'fmesh')
                paires = [{'FaceColor', 'w', 'EdgeColor', 'flat'}, ...
                          matlibre_style_surface(style), paires];
            else
                % « FaceColor "interp" » : le défaut des pages FunctionSurface.
                paires = [{'FaceColor', 'interp'}, matlibre_style_surface(style), paires];
            end
            H = surf(x, y, z, paires{:});
    end
    if parametree
        sorte = ['parameterized' sorte];
    end
    reglages = [fieldnames(r), struct2cell(r)]';
    H = matlibre_sorte(H, sorte, reglages{:});
    if strcmp(genre, 'fcontour') && ~isempty(remplir)
        set(H, remplir{:});
    end
end

function paires = matlibre_style_surface(style)
    % « "-r" specifies red lines » : la couleur d'un style est celle des
    % arêtes ; un marqueur sans trait n'en laisse que les points.
    paires = {};
    if isempty(style)
        return;
    end
    style = style{1};
    trait = regexp(style, '--|-\.|-|:', 'match', 'once');
    style = strrep(style, trait, '');
    couleur = regexp(style, '[rgbcmykw]', 'match', 'once');
    marqueur = regexprep(style, '[rgbcmykw]', '');
    if ~isempty(marqueur)
        paires = {'Marker', marqueur};
        if isempty(trait)
            trait = 'none';
        end
    end
    if ~isempty(trait)
        paires = [paires, {'LineStyle', trait}];
    end
    if ~isempty(couleur)
        paires = [paires, {'EdgeColor', couleur}];
    end
end
