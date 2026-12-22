function neuf = initopspec(spec, x, u)
%INITOPSPEC Donne ses valeurs de départ à une recherche.
%   NEUF = INITOPSPEC(SPEC,OP) rend une copie de SPEC dont les états et les
%   entrées partent des valeurs de OP — un point, une spécification ou un
%   rapport. INITOPSPEC(SPEC,X,U) les prend dans des vecteurs, tels que
%   GETXU les rend ; X peut être la structure de GETSTATESTRUCT.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x', 'InitialCondition', 3);
%      op = operpoint(m);
%      op.States(1).x = 7;
%      spec = initopspec(operspec(m), op);
%      spec.States(1).x                  % 7
%
%   Voir aussi OPERSPEC, FINDOP, GETXU, GETSTATESTRUCT.
    opcond.matlibre_verifier(spec, 'INITOPSPEC');
    neuf = copy(spec);
    if isobject(x)
        reprendre(neuf, x);
        return
    end
    if nargin < 3
        u = [];
    end
    opcond.matlibre_poserValeurs(neuf, x, u);
end

% Chaque état et chaque entrée par son nom : les deux objets ne les rangent
% pas forcément dans le même ordre.
function reprendre(neuf, op)
    cles = @(e) [e.Block '|' e.StateName '|' e.SampleType];
    anciens = arrayfun(@(e) {cles(e)}, reshape(op.States, 1, []));
    if numel(op.States) ~= numel(neuf.States) || numel(op.Inputs) ~= numel(neuf.Inputs)
        perime(neuf, op);
    end
    for e = reshape(neuf.States, 1, [])
        k = find(strcmp(anciens, cles(e)), 1);
        if isempty(k) || op.States(k).Nx ~= e.Nx
            perime(neuf, op);
        end
        e.x = op.States(k).x;
    end
    for e = reshape(neuf.Inputs, 1, [])
        k = find(strcmp({op.Inputs.Block}, e.Block), 1);
        if isempty(k) || op.Inputs(k).Nu ~= e.Nu
            perime(neuf, op);
        end
        e.u = op.Inputs(k).u;
    end
end

function perime(neuf, op)
    error('Simulink:Linearize:OperatingPointMismatch', ...
          ['The operating point of model ''%s'' does not have the states and inputs of the ' ...
           'specification of model ''%s''. Bring it up to date with UPDATE, or create it ' ...
           'again.'], op.Model, neuf.Model);
end
