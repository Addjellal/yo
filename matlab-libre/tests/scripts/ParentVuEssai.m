classdef ParentVuEssai < handle
%PARENTVUESSAI Le constructeur d'un parent voit l'objet de l'enfant, pour
%   test_classes : il note sa classe et la methode qu'il appelle.
    properties
        VuClasse = ''
        VuDecrit = ''
        Trace = {}
    end
    methods
        function obj = ParentVuEssai(note)
            obj.VuClasse = class(obj);
            obj.VuDecrit = obj.decrire();
            obj.Trace{end + 1} = note;
        end
        function t = decrire(~)
            t = 'parent';
        end
    end
end
