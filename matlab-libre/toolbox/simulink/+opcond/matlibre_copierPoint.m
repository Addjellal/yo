function n = matlibre_copierPoint(o)
%OPCOND.MATLIBRE_COPIERPOINT Une copie indépendante d'un point ou d'un tableau.
%   N = OPCOND.MATLIBRE_COPIERPOINT(O) recopie O et chacun de ses éléments.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      op = operpoint(add_block(new_system('m'), 'integrator', 'x'));
%      autre = opcond.matlibre_copierPoint(op);
%      autre.States(1).x = 1;
%      op.States(1).x                    % 0
%
%   Voir aussi OPERPOINT, OPERSPEC.
    if numel(o) ~= 1
        n = o;
        for k = 1:numel(o)
            n(k) = opcond.matlibre_copierPoint(o(k));
        end
        return
    end
    n = feval(class(o));
    noms = [reshape(properties(o), 1, []), {'Modele'}];
    for nom = noms(~strcmp(noms, 'Version'))
        v = o.(nom{1});
        if any(strcmp(nom{1}, {'States', 'Inputs', 'Outputs'}))
            v = opcond.matlibre_elements(@(e) copy(e), v);
        end
        n.(nom{1}) = v;
    end
end
