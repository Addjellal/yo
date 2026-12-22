classdef OperatingReport < handle
%OPCOND.OPERATINGREPORT Ce que FINDOP a trouvé, et comment.
%   [OP,RAPPORT] = FINDOP(...) le rend. Ses propriétés :
%      Model, Time          comme dans OP
%      States               les états trouvés, ce qu'on leur demandait, et
%                           dx, leur dérivée — x(k+1) - x(k) s'il est discret
%      Inputs               les entrées, et ce qu'on leur demandait
%      Outputs              les sorties y, et yspec, la valeur voulue
%      TerminationString    comment la recherche s'est terminée
%      OptimizationOutput   ses compteurs : iterations, funcCount, algorithm,
%                           stepsize, constrviolation, message
%      CustomEqualityConstr, CustomInequalityConstr, CustomObj
%                           ce que valent les fonctions de la spécification
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x');
%      [op, r] = findop(m, operspec(m), findopOptions('DisplayReport', 'off'));
%      r.States(1).dx                    % 0
%
%   Voir aussi FINDOP, FINDOPOPTIONS, OPCOND.OPERATINGSPEC.
    properties
        Model = ''
        States = []
        Inputs = []
        Outputs = []
        Time = 0
        TerminationString = ''
        OptimizationOutput = struct()
        CustomEqualityConstr = []
        CustomInequalityConstr = []
        CustomObj = []
    end
    methods
        function disp(o)
            opcond.matlibre_montrer(o);
        end
    end
end
