classdef ParentMiseEnPlaceEssai < matlab.unittest.TestCase
%PARENTMISEENPLACEESSAI Superclasse de MiseEnPlaceEssai : sa mise en place
%   passe avant celle de la sous-classe.
%
%   Exemple :
%      % r = runtests('MiseEnPlaceEssai');
    methods (TestMethodSetup)
        function preparerParent(~)
            global journalTests
            journalTests{end + 1} = 'parent';
        end
    end
end
