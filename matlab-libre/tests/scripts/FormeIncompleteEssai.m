classdef FormeIncompleteEssai < FormeAbstraiteEssai
%FORMEINCOMPLETEESSAI Une sous-classe qui n'implemente qu'une partie de ce
%   que FormeAbstraiteEssai declare abstrait, pour test_classes : elle
%   reste abstraite.
    properties
        Nom = 'incomplete'
    end
    methods
        function a = aire(~)
            a = 0;
        end
    end
end
