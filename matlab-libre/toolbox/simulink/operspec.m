function spec = operspec(modele, dimensions)
%OPERSPEC Ce qu'on demande au point de fonctionnement que cherche FINDOP.
%   SPEC = OPERSPEC(MODELE) rend un OPCOND.OPERATINGSPEC : chaque état doit
%   être à l'équilibre (SteadyState = 1), aucun n'est imposé (Known = 0),
%   les valeurs du modèle servent de départ, et les sorties sont libres.
%   On le règle ensuite, puis on le donne à FINDOP :
%      SPEC.STATES(K)   x, Known, SteadyState, Min, Max, dxMin, dxMax
%      SPEC.INPUTS(K)   u, Known, Min, Max
%      SPEC.OUTPUTS(K)  y, Known, Min, Max — un par Outport du modèle, et par
%                       signal ajouté avec ADDOUTPUTSPEC
%      SPEC.TIME        l'instant où s'évalue ce qui dépend du temps
%   SPEC = OPERSPEC(MODELE,N) en rend une colonne de N, et
%   OPERSPEC(MODELE,[L C ...]) un tableau de ces dimensions.
%
%   Exemple :
%      m = new_system('cuve');
%      m = add_block(m, 'inport', 'debit');
%      m = add_block(m, 'fcn', 'bilan', 'Expr', 'u(1) - 2*sqrt(u(2))');
%      m = add_block(m, 'mux', 'm', 'Inputs', 2);
%      m = add_block(m, 'integrator', 'niveau', 'InitialCondition', 1);
%      m = add_line(add_line(m, 'debit', 'm', 1), 'niveau', 'm', 2);
%      m = add_line(add_line(m, 'm', 'bilan'), 'bilan', 'niveau');
%      spec = operspec(m);
%      set(spec.States(1), 'Known', 1, 'x', 9);
%      op = findop(m, spec, findopOptions('DisplayReport', 'off'));
%      op.Inputs(1).u                    % 6 : le debit qui tient le niveau 9
%
%   Voir aussi FINDOP, ADDOUTPUTSPEC, INITOPSPEC, OPERPOINT.
    if nargin < 1
        error('Simulink:Linearize:OperspecArguments', 'OPERSPEC(MODEL) requires a model.');
    end
    if nargin < 2
        dimensions = 1;
    end
    if ~(isnumeric(dimensions) && isrow(dimensions) && ...
         all(dimensions >= 1 & dimensions == fix(dimensions)))
        error('Simulink:Linearize:OperspecDimensions', ...
              'OPERSPEC(MODEL,DIM): DIM must be a row vector of positive integers.');
    end
    [modele, valeur] = matlibre_sl_modeleValeur(modele);
    D = matlibre_sl_fonctionnement('decrire', modele, 0);
    spec = opcond.OperatingSpec(valeur, D, 0);
    n = prod(dimensions);
    if n > 1
        for k = 2:n
            spec(k, 1) = opcond.OperatingSpec(valeur, D, 0);
        end
        if ~isscalar(dimensions)
            spec = reshape(spec, dimensions);
        end
    end
end
