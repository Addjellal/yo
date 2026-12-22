function neuf = setxu(op, x, u)
%SETXU Un point de fonctionnement à d'autres états et d'autres entrées.
%   NEUF = SETXU(OP,X,U) rend une copie de OP dont les états valent X, dans
%   l'ordre d'OP.STATES, et les entrées U, dans celui des Inport du modèle.
%   X peut aussi être la structure que rend GETSTATESTRUCT ; X ou U vide
%   laisse les siens.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x');
%      op = setxu(operpoint(m), 5, []);
%      op.States(1).x                    % 5
%
%   Voir aussi GETXU, OPERPOINT, INITOPSPEC.
    opcond.matlibre_verifier(op, 'SETXU');
    neuf = copy(op);
    if nargin < 3
        u = [];
    end
    opcond.matlibre_poserValeurs(neuf, x, u);
end
