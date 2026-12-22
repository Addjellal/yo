function matlibre_poserValeurs(op, x, u)
%OPCOND.MATLIBRE_POSERVALEURS Donne ses états et ses entrées à un point.
%   OPCOND.MATLIBRE_POSERVALEURS(OP,X,U) change OP lui-même. X est un
%   vecteur dans l'ordre d'OP.STATES, ou une structure de GETSTATESTRUCT ;
%   vide, X ou U ne change rien.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      op = operpoint(add_block(new_system('m'), 'integrator', 'x'));
%      opcond.matlibre_poserValeurs(op, 2, []);
%      op.States(1).x                    % 2
%
%   Voir aussi SETXU, INITOPSPEC.
    if isstruct(x)
        if ~isfield(x, 'signals') || ~all(isfield(x.signals, {'values', 'blockName'}))
            error('Simulink:Linearize:InvalidStateStructure', ...
                  'The state structure must be the one that GETSTATESTRUCT returns.');
        end
        for s = reshape(x.signals, 1, [])
            k = strcmp({op.States.Block}, s.blockName);
            if isfield(s, 'stateName')
                k = k & strcmp({op.States.StateName}, s.stateName);
            end
            k = find(k, 1);
            if isempty(k)
                error('Simulink:Linearize:InvalidStateStructure', ...
                      'The operating point has no state for block ''%s''.', s.blockName);
            end
            op.States(k).x = s.values(end, :);
        end
    elseif ~isempty(x)
        repartir(op.States, 'x', 'Nx', x, 'states');
    end
    if ~isempty(u)
        repartir(op.Inputs, 'u', 'Nu', u, 'inputs');
    end
end

function repartir(elements, champ, nombre, v, quoi)
    total = 0;
    for e = reshape(elements, 1, [])
        total = total + e.(nombre);
    end
    if ~isnumeric(v) || numel(v) ~= total
        error('Simulink:Linearize:InvalidOperatingValue', ...
              'The operating point has %d %s; %d value(s) were given.', total, quoi, numel(v));
    end
    pos = 0;
    for e = reshape(elements, 1, [])
        e.(champ) = v(pos + (1:e.(nombre)));
        pos = pos + e.(nombre);
    end
end
