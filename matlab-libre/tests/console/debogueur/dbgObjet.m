classdef dbgObjet < handle
    properties
        Fautif = false
    end
    methods
        function o = dbgObjet(fautif)
            o.Fautif = fautif;
        end
        function delete(o)
            if o.Fautif
                error('essai:delete', 'delete en erreur');
            end
            disp('== detruit')
        end
    end
end
