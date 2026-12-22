classdef JsonEssai
%JSONESSAI Une classe pour test_texte_es : propriétés publiques, cachées,
%   privées et calculées, que jsonencode trie.
    properties
        a = 1
        b = 'x'
    end
    properties (Hidden)
        cachee = 2
    end
    properties (Access = private)
        privee = 3
    end
    properties (Dependent)
        double
    end
    methods
        function o = JsonEssai(v)
            if nargin, o.a = v; end
        end
        function v = get.double(o)
            v = 2 * o.a;
        end
    end
end
