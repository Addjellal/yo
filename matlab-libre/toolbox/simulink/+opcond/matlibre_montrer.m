function matlibre_montrer(o)
%OPCOND.MATLIBRE_MONTRER Affiche un point, une spécification ou un rapport.
%   OPCOND.MATLIBRE_MONTRER(O) écrit O comme le montrent les pages
%   d'OPERPOINT, d'OPERSPEC et de FINDOP : une section par sorte
%   d'éléments, une ligne par état ou par voie.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      op = operpoint(add_block(new_system('m'), 'integrator', 'x'));
%      t = evalc('opcond.matlibre_montrer(op)');
%      contains(t, 'Operating point for the Model m.')            % 1
%
%   Voir aussi OPERPOINT, OPERSPEC, FINDOP.
    rapport = isa(o, 'opcond.OperatingReport');
    spec = isa(o, 'opcond.OperatingSpec');
    if numel(o) ~= 1
        noms = {'operating points', 'operating point specifications', ...
                'operating point search reports'};
        if isempty(o)
            fprintf(' Empty array of %s.\n', noms{1 + spec + 2 * rapport});
            return
        end
        fprintf([' Array of %s for the model %s. To display an\n' ...
                 ' element, select it: op(1).\n\n'], noms{1 + spec + 2 * rapport}, o(1).Model);
        return
    end
    titres = {'Operating point', 'Operating point specification', ...
              'Operating point search report'};
    fprintf(' %s for the Model %s.\n (Time-Varying Components Evaluated at time t=%s)\n\n', ...
            titres{1 + spec + 2 * rapport}, o.Model, num2str(o.Time));
    if rapport
        fprintf('%s\n', o.TerminationString);
        section('States', o.States, {'Min', 'x', 'Max', 'dxMin', 'dx', 'dxMax'});
        fprintf('\n');
        section('Inputs', o.Inputs, {'Min', 'u', 'Max'});
        fprintf('\n');
        section('Outputs', o.Outputs, {'Min', 'y', 'Max'});
    elseif spec
        section('States', o.States, ...
                {'x', 'Known', 'SteadyState', 'Min', 'Max', 'dxMin', 'dxMax'});
        fprintf('\n');
        section('Inputs', o.Inputs, {'u', 'Known', 'Min', 'Max'});
        fprintf('\n');
        section('Outputs', o.Outputs, ...
                {'y', 'Known', 'Min', 'Max', 'Period', 'PeriodicTolerance'});
    else
        section('States', o.States, {'x'});
        fprintf('\n');
        section('Inputs', o.Inputs, {'u'});
    end
    fprintf('\n');
end

function section(nom, elements, titres)
    if isempty(elements)
        fprintf('%s: None \n----------\n', nom);
        return
    end
    fprintf('%s: \n----------\n', nom);
    lignes = cell(1, numel(elements));
    chemins = cell(1, numel(elements));
    for k = 1:numel(elements)
        e = elements(k);
        chemins{k} = e.Block;
        if isprop(e, 'StateName') && ~isempty(e.StateName)
            chemins{k} = [e.Block '/' e.StateName];
        end
        colonnes = cell(1, numel(titres));
        for j = 1:numel(titres)
            colonnes{j} = colonne(e, titres, j);
        end
        n = max(cellfun(@numel, colonnes));
        lignes{k} = cell(n, numel(titres));
        for j = 1:numel(titres)
            v = colonnes{j};
            for i = 1:n
                lignes{k}{i, j} = v(min(i, numel(v)));
            end
        end
    end
    matlibre_sl_fonctionnement('tableau', titres, lignes, chemins);
end

% Dans un rapport, ce qui était fixé montre sa valeur pour bornes, et un
% état à l'équilibre a zéro pour celles de sa dérivée.
function v = colonne(e, titres, j)
    v = e.(titres{j});
    if ~strcmp(titres{1}, 'Min')
        return
    end
    if any(strcmp(titres{j}, {'Min', 'Max'}))
        voulu = e.(titres{2});
        if isa(e, 'opcond.OutputReport')
            voulu = e.yspec;
        end
        v(e.Known) = voulu(e.Known);
    elseif any(strcmp(titres{j}, {'dxMin', 'dxMax'}))
        v(e.SteadyState) = 0;
    end
end
