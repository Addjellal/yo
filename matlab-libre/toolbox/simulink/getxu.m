function [x, u, xstruct] = getxu(op)
%GETXU Les états et les entrées d'un point de fonctionnement, en vecteurs.
%   X = GETXU(OP) rend les états de OP dans l'ordre d'OP.STATES, et
%   [X,U] = GETXU(OP) aussi les entrées, dans celui des Inport du modèle.
%   [X,U,XSTRUCT] = GETXU(OP) rend enfin les états comme une structure, la
%   forme que rend GETSTATESTRUCT.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x', 'InitialCondition', 3);
%      x = getxu(operpoint(m))           % 3
%
%   Voir aussi SETXU, GETSTATESTRUCT, GETINPUTSTRUCT, OPERPOINT.
    opcond.matlibre_verifier(op, 'GETXU');
    x = zeros(0, 1);
    for e = reshape(op.States, 1, [])
        x = [x; e.x]; %#ok<AGROW>
    end
    u = [];
    for e = reshape(op.Inputs, 1, [])
        u = [u; e.u]; %#ok<AGROW>
    end
    if nargout > 2
        xstruct = getstatestruct(op);
    end
end
