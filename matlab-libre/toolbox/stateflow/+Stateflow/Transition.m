classdef Transition < matlibre_sf_vue
%STATEFLOW.TRANSITION Une transition d'un diagramme Stateflow.
%   T = STATEFLOW.TRANSITION(PARENT) ajoute une transition. Source et
%   Destination sont des STATEFLOW.STATE ou des STATEFLOW.JUNCTION ; sans
%   source, c'est une transition par défaut. Elle appartient à ce qui contient
%   ses deux extrémités.
%
%   LabelString est « evenement[condition]{action}/action de transition » ;
%   Trigger, Condition, ConditionAction et TransitionAction s'en lisent.
%   ExecutionOrder est son rang parmi celles de même source.
%
%   SourceOClock et DestinationOClock placent ses extrémités sur le bord de ce
%   qu'elle touche, comme l'aiguille d'une montre ; SourceEndpoint,
%   DestinationEndpoint et MidPoint sont les points [x y].
%
%   Exemple :
%      sfnew transitionEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'transitionEssai/Chart');
%      a = Stateflow.State(ch);
%      a.Name = 'A';
%      t = Stateflow.Transition(ch);
%      t.Destination = a;
%      t.LabelString = '[x > 0]{n = 1;}';
%      t.Condition                        % 'x > 0'
%      t.Destination.Name                 % 'A'
%      close_system('transitionEssai', 0);
%
%   Voir aussi STATEFLOW.STATE, STATEFLOW.JUNCTION, SFTRANSITION.
    methods
        function o = Transition(varargin)
            o@matlibre_sf_vue('Transition', varargin{:});
        end

        function parent = getParent(o)
            parent = matlibre_sf_api('parent', o.Bloc, o.Numero);
        end

        function delete(o, varargin)
            matlibre_sf_api('supprimer', o.Bloc, o.Numero);
        end
    end
end
