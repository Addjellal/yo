classdef AccesAmiEssai
%ACCESAMIESSAI Une classe nommee dans la liste d'acces d'AccesEssai, pour
%   test_classes.
    methods (Static)
        function v = lire(a)
            v = a.PourAmi;
        end
        function v = lireSecret(a)
            v = a.Secret;
        end
        function v = appeler(a)
            v = a.pourAmi();
        end
    end
end
