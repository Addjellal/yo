classdef ParentAppelEssai < handle
%PARENTAPPELESSAI Methodes que la sous-classe redefinit et appelle.
%
%   Exemple :
%      ParentAppelEssai().aire(2)    % 4
    properties
        journal = ''
    end
    methods
        function r = aire(obj, x)
            obj.journal = [obj.journal 'P'];
            r = x ^ 2;
        end
        function [a, b, c] = plusieurs(~, varargin)
            a = nargin - 1;
            b = nargout;
            c = varargin;
        end
        function ecrire(obj, texte)
            obj.journal = [obj.journal '(' texte ')'];
        end
        function delete(obj)
            obj.journal = [obj.journal 'fin'];
        end
    end
    methods (Access = protected)
        function r = secret(~)
            r = 7;
        end
    end
end
