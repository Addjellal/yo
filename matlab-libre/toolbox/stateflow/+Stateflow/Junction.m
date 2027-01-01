classdef Junction < matlibre_sf_vue
%STATEFLOW.JUNCTION Une jonction d'un diagramme Stateflow.
%   J = STATEFLOW.JUNCTION(PARENT) ajoute une jonction de connexion, où se
%   rejoignent et se partagent des transitions ; J.Type = 'HISTORY' en fait
%   la jonction d'historique de l'état qui la contient.
%
%   Position.Center est son centre [x y] et Position.Radius son rayon ; la
%   place dit le parent, comme pour un état. GETPARENT, SOURCEDTRANSITIONS et
%   SINKEDTRANSITIONS parcourent le diagramme, DELETE(J) la retire.
%
%   Exemple :
%      sfnew jonctionEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'jonctionEssai/Chart');
%      j = Stateflow.Junction(ch);
%      j.Position.Center = [120 40];
%      j.Type                             % 'CONNECTIVE'
%      close_system('jonctionEssai', 0);
%
%   Voir aussi STATEFLOW.TRANSITION, STATEFLOW.STATE, SFJUNCTION, SFHISTORY.
    methods
        function o = Junction(varargin)
            o@matlibre_sf_vue('Junction', varargin{:});
        end

        function parent = getParent(o)
            parent = matlibre_sf_api('parent', o.Bloc, o.Numero);
        end

        function t = sourcedTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'source');
        end

        function t = sinkedTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'cible');
        end

        function delete(o, varargin)
            matlibre_sf_api('supprimer', o.Bloc, o.Numero);
        end
    end
end
