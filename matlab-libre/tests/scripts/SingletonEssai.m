classdef SingletonEssai < handle
%SINGLETONESSAI Un constructeur prive et une fabrique statique, pour
%   test_classes.
    properties
        Valeur = 0
    end
    methods (Access = private)
        function obj = SingletonEssai()
            obj.Valeur = 1;
        end
    end
    methods
        function delete(~)
            global journalDestructeur
            journalDestructeur{end + 1} = 'singleton';
        end
    end
    methods (Static)
        function obj = instance()
            persistent unique
            if isempty(unique)
                unique = SingletonEssai();
            end
            obj = unique;
        end
    end
end
