classdef EnfantAppelEssai < ParentAppelEssai
%ENFANTAPPELESSAI Appelle les methodes de son parent : methode@Parent.
%
%   Exemple :
%      EnfantAppelEssai().aire(2)    % 5
    methods
        function r = aire(obj, x)
            r = aire@ParentAppelEssai(obj, x) + 1;
            obj.journal = [obj.journal 'E'];
        end
        function varargout = plusieurs(obj, varargin)
            [varargout{1:nargout}] = plusieurs@ParentAppelEssai(obj, varargin{:});
        end
        function ecrire(obj, texte)
            ecrire@ParentAppelEssai(obj, upper(texte));
        end
        function delete(obj)
            obj.journal = [obj.journal 'E'];
            delete@ParentAppelEssai(obj);
        end
        function disp(obj)
            fprintf('enfant de ');
            disp@handle(obj);
        end
        function r = lireSecret(obj)
            r = secret(obj);
        end
    end
    methods (Access = protected)
        function r = secret(obj)
            r = [secret@ParentAppelEssai(obj), 8];
        end
    end
end
