classdef EnfantVuEssai < ParentVuEssai
%ENFANTVUESSAI L'enfant de ParentVuEssai : il redefinit decrire, pour
%   test_classes.
    methods
        function obj = EnfantVuEssai()
            obj@ParentVuEssai('construit');
        end
        function t = decrire(~)
            t = 'enfant';
        end
    end
end
