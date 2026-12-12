classdef DefautPriveEssai
%DEFAUTPRIVEESSAI Valeur par defaut tiree d'une fonction de private/.
%   La classe a une methode privee : sa valeur par defaut s'evalue dans
%   son contexte, qui voit le dossier private/ de la classe.
%
%   Exemple :
%      DefautPriveEssai().P    % 11
    properties
        P = aideDefautEssai()
    end
    methods (Access = private)
        function r = cachee(~)
            r = 1;
        end
    end
end
