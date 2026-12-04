function varargout = matlibre_sl_pressepapiers(action, varargin)
%MATLIBRE_SL_PRESSEPAPIERS Le presse-papiers des blocs de l'éditeur Simulink.
%   MATLIBRE_SL_PRESSEPAPIERS('copier',MODELE,NOMS) retient les blocs de
%   MODELE nommés dans la cellule NOMS, avec les liens et les connexions
%   physiques qui les relient entre eux. Un lien qui sort de la sélection
%   reste derrière, comme dans Simulink. Ce qui est retenu survit au
%   modèle : on colle aussi bien dans un autre modèle, ou après avoir
%   coupé.
%
%   MODELE = MATLIBRE_SL_PRESSEPAPIERS('coller',MODELE,DECALAGE) pose dans
%   MODELE une copie de ce qui est retenu et rend le modèle. Les blocs qui
%   ont une position sont décalés de DECALAGE = [dx dy], en unités du
%   schéma. Une copie garde son nom s'il est libre, sinon en prend un
%   numéroté : « Gain » devient « Gain1 », « Gain1 » « Gain2 », comme dans
%   Simulink. [MODELE,NOMS] = ... rend aussi les noms des copies.
%
%   N = MATLIBRE_SL_PRESSEPAPIERS('nombre') rend le nombre de blocs
%   retenus ; MATLIBRE_SL_PRESSEPAPIERS('vider') oublie tout.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%   L'éditeur Simulink du bureau s'en sert pour Ctrl+C, Ctrl+X et Ctrl+V.
%
%   Exemple :
%      m = add_block(new_system('m'), 'constant', 'c');
%      m = add_line(add_block(m, 'gain', 'k'), 'c', 'k');
%      matlibre_sl_pressepapiers('copier', m, {'c', 'k'});
%      m = matlibre_sl_pressepapiers('coller', m, [0 3]);
%      numel(m.blocs)                % 4
%      size(m.liens, 1)              % 2
%
%   Voir aussi ADD_BLOCK, DELETE_BLOCK, ADD_LINE.
    persistent retenu
    if isempty(retenu)
        retenu = struct('blocs', {{}}, 'liens', zeros(0, 4), 'connexions', zeros(0, 4));
    end
    switch lower(char(action))
        case 'copier'
            retenu = copier(varargin{1}, varargin{2});
        case 'coller'
            decalage = [0 0];
            if numel(varargin) >= 2, decalage = double(varargin{2}); end
            [modele, noms] = coller(varargin{1}, retenu, decalage);
            varargout{1} = modele;
            if nargout > 1, varargout{2} = noms; end
        case 'nombre'
            varargout{1} = numel(retenu.blocs);
        case 'vider'
            retenu = struct('blocs', {{}}, 'liens', zeros(0, 4), 'connexions', zeros(0, 4));
        otherwise
            error('MatLibre:simulink:ActionInconnue', ...
                  'Action inconnue pour le presse-papiers : %s.', char(action));
    end
end

function retenu = copier(modele, noms)
    if ischar(noms) || isstring(noms), noms = cellstr(noms); end
    rangs = zeros(1, numel(noms));
    for k = 1:numel(noms)
        rang = find(cellfun(@(b) strcmp(b.nom, char(noms{k})), modele.blocs), 1);
        if isempty(rang)
            error('Simulink:Commands:InvalidBlock', ...
                  'Model ''%s'' has no block named ''%s''.', char(modele.nom), char(noms{k}));
        end
        rangs(k) = rang;
    end
    rangs = unique(rangs, 'stable');
    retenu.blocs = modele.blocs(rangs);
    % Les rangs du modèle deviennent ceux de la sélection : 0 hors d'elle.
    local = zeros(1, numel(modele.blocs));
    local(rangs) = 1:numel(rangs);
    liens = matlibre_sl_liens(modele);
    garde = local(liens(:, 1)) > 0 & local(liens(:, 2)) > 0;
    liens = liens(garde, :);
    liens(:, 1:2) = reshape(local(liens(:, 1:2)), [], 2);
    retenu.liens = liens;
    connexions = zeros(0, 4);
    if isfield(modele, 'connexions') && ~isempty(modele.connexions)
        connexions = double(modele.connexions);
        garde = local(connexions(:, 1)) > 0 & local(connexions(:, 3)) > 0;
        connexions = connexions(garde, :);
        connexions(:, [1 3]) = reshape(local(connexions(:, [1 3])), [], 2);
    end
    retenu.connexions = connexions;
end

function [modele, noms] = coller(modele, retenu, decalage)
    pris = cellfun(@(b) b.nom, modele.blocs, 'UniformOutput', false);
    premier = numel(modele.blocs);
    noms = cell(1, numel(retenu.blocs));
    for k = 1:numel(retenu.blocs)
        bloc = retenu.blocs{k};
        nom = bloc.nom;
        if any(strcmp(pris, nom))
            base = regexprep(nom, '\d+$', '');
            rang = 1;
            while any(strcmp(pris, sprintf('%s%d', base, rang)))
                rang = rang + 1;
            end
            nom = sprintf('%s%d', base, rang);
        end
        bloc.nom = nom;
        pris{end + 1} = nom; %#ok<AGROW>
        noms{k} = nom;
        if isfield(bloc, 'parametres') && isstruct(bloc.parametres)
            if isfield(bloc.parametres, 'Position') && numel(bloc.parametres.Position) == 4
                bloc.parametres.Position = double(bloc.parametres.Position) + ...
                    [decalage(1) decalage(2) decalage(1) decalage(2)];
            end
            % Un port copié prend le rang qui suit les autres, non celui
            % de l'original.
            if any(strcmpi(bloc.type, {'inport', 'outport'})) && ...
                    isfield(bloc.parametres, 'Port')
                bloc.parametres = rmfield(bloc.parametres, 'Port');
            end
        end
        modele.blocs{end + 1} = bloc;
    end
    if ~isempty(retenu.liens)
        liens = retenu.liens;
        liens(:, 1:2) = liens(:, 1:2) + premier;
        modele.liens = [matlibre_sl_liens(modele); liens];
    end
    if ~isempty(retenu.connexions)
        connexions = retenu.connexions;
        connexions(:, [1 3]) = connexions(:, [1 3]) + premier;
        avant = zeros(0, 4);
        if isfield(modele, 'connexions') && ~isempty(modele.connexions)
            avant = double(modele.connexions);
        end
        modele.connexions = [avant; connexions];
    end
end
