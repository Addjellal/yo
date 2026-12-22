classdef JsonMethodeEssai
%JSONMETHODEESSAI Une classe qui a sa méthode jsonencode : elle décide de
%   son texte, même quand l'objet est dans une structure (page jsonencode).
    properties
        a = 1
    end
    methods
        function txt = jsonencode(o, varargin)
            txt = jsonencode(struct('ici', o.a), varargin{:});
        end
    end
end
