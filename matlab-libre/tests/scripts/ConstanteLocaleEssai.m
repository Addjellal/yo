classdef ConstanteLocaleEssai
%CONSTANTELOCALEESSAI Constante calculee par une fonction locale du fichier.
%   La classe a un membre prive : ses valeurs par defaut s'evaluent dans
%   son contexte, qui voit les fonctions locales du fichier.
%
%   Exemple :
%      ConstanteLocaleEssai.TABLE    % [1 2 3]
    properties (Constant)
        TABLE = construireTable()
    end
    properties (Access = private)
        Cache = 0
    end
end

function t = construireTable()
    t = [1 2 3];
end
