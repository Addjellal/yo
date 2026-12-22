function n = matlibre_copier(o)
%OPCOND.MATLIBRE_COPIER Une copie indépendante d'un élément de point.
%   N = OPCOND.MATLIBRE_COPIER(O) rend un nouvel objet de la classe de O,
%   qui a ses valeurs.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      op = operpoint(add_block(new_system('m'), 'integrator', 'x'));
%      autre = copy(op.States(1));
%      autre.x = 4;
%      op.States(1).x                    % 0 : l'original n'a pas changé
%
%   Voir aussi OPERPOINT, OPERSPEC.
    if isa(o, 'opcond.OutputSpec')
        depart = struct('rangs', 1:o.Ny, 'Block', o.Block, 'PortNumber', o.PortNumber);
        n = feval(class(o), depart, o.Racine);
        fixe = 'Ny';
    else
        n = feval(class(o), o);
        fixe = {'Nx', 'Nu'};
    end
    for nom = reshape(properties(o), 1, [])
        if ~any(strcmp(nom{1}, fixe))
            n.(nom{1}) = o.(nom{1});
        end
    end
end
