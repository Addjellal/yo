classdef OutputReport < opcond.OutputSpec
%OPCOND.OUTPUTREPORT Une sortie, telle que FINDOP l'a trouvée.
%   RAPPORT.OUTPUTS porte les champs d'OPCOND.OUTPUTSPEC, y étant la valeur
%   trouvée et yspec celle qu'on voulait.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x');
%      spec = addoutputspec(operspec(m), 'm/x', 1);
%      set(spec.Outputs(1), 'Known', 1, 'y', 2);
%      [op, r] = findop(m, spec, findopOptions('DisplayReport', 'off'));
%      [r.Outputs(1).y, r.Outputs(1).yspec]        % [2 2]
%
%   Voir aussi FINDOP, OPCOND.OPERATINGREPORT.
    properties
        yspec = []
    end
    methods
        function o = OutputReport(e, racine)
            if nargin == 0
                e = struct('rangs', 1, 'Block', '', 'PortNumber', 1);
                racine = false;
            end
            o@opcond.OutputSpec(e, racine);
        end
    end
end
