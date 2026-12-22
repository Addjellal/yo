classdef StateReport < opcond.StateSpec
%OPCOND.STATEREPORT Un état trouvé par FINDOP.
%   RAPPORT.STATES porte les champs d'OPCOND.STATESPEC — ce qu'on demandait —,
%   x étant la valeur trouvée, et dx sa dérivée, ou x(k+1) - x(k) pour un
%   état discret.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x');
%      [op, r] = findop(m, operspec(m), findopOptions('DisplayReport', 'off'));
%      class(r.States)                   % 'opcond.StateReport'
%
%   Voir aussi FINDOP, OPCOND.OPERATINGREPORT.
    properties
        dx = []
    end
    methods
        function o = StateReport(e)
            if nargin == 0
                e = opcond.StateSpec();
            end
            o@opcond.StateSpec(e);
            if isa(e, 'opcond.StateSpec')
                for nom = {'Known', 'SteadyState', 'Min', 'Max', 'dxMin', 'dxMax'}
                    o.(nom{1}) = e.(nom{1});
                end
            end
        end
    end
end
