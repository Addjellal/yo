classdef DefautNommeEssai
%DEFAUTNOMMEESSAI Valeurs par defaut « pi » et « true », redefinies par la classe.
%   Le dossier private/ de la classe definit pi (3) ; une fonction locale
%   du fichier definit true. Une variable « pi » de l'appelant n'y fait
%   rien.
%
%   Exemple :
%      DefautNommeEssai().P    % 3
    properties
        P = pi
        L = true
        E = eps
    end
end

function v = true()
v = 'locale';
end
