classdef SimpleDefautPriveEssai
%SIMPLEDEFAUTPRIVEESSAI Valeur par defaut tiree de private/, sans membre restreint.
%   Rien dans la classe n'est prive : sa valeur par defaut s'evalue
%   pourtant dans son contexte, qui voit le dossier private/ de la classe.
%
%   Exemple :
%      SimpleDefautPriveEssai().P    % 11
    properties
        P = aideDefautEssai()
    end
end
