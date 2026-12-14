classdef SecretConstanteEssai
%SECRETCONSTANTEESSAI Constante privee, et une fabrique de DefautSecretEssai.
%
%   Exemple :
%      SecretConstanteEssai.lire()    % 7
    properties (Constant, Access = private)
        K = 7
    end
    methods (Static)
        function o = fabriquer()
            o = DefautSecretEssai();
        end
        function v = lire()
            v = SecretConstanteEssai.K;
        end
    end
end
