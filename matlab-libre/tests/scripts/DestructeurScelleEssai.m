classdef DestructeurScelleEssai < handle
    % « MATLAB will not call a noncompliant delete method when destroying
    % objects of the class » : celle-ci est Sealed.
    methods (Sealed)
        function delete(~)
            global journalDestructeur
            journalDestructeur{end + 1} = 'scelle';
        end
    end
end
