classdef Event < matlibre_sf_vue
%STATEFLOW.EVENT Un événement d'un diagramme Stateflow.
%   E = STATEFLOW.EVENT(PARENT) ajoute un événement, local. Scope le change :
%   'Input' le fait venir du port de déclenchement du bloc, 'Output' lui donne
%   un port de sortie ; Port est son rang. Trigger est 'Function call',
%   'Rising', 'Falling' ou 'Either'.
%
%   Un événement local ne se simule pas : il se refuse quand on simule.
%
%   Exemple :
%      sfnew evenementEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'evenementEssai/Chart');
%      e = Stateflow.Event(ch);
%      e.Name = 'top';
%      e.Scope = 'Input';
%      e.Trigger = 'Rising';
%      get_param('evenementEssai/Chart', 'Ports')   % une entree
%      close_system('evenementEssai', 0);
%
%   Voir aussi STATEFLOW.DATA, STATEFLOW.TRANSITION, SFEVENT.
    methods
        function o = Event(varargin)
            o@matlibre_sf_vue('Event', varargin{:});
        end

        function parent = getParent(o)
            parent = matlibre_sf_api('parent', o.Bloc, o.Numero);
        end

        function delete(o, varargin)
            matlibre_sf_api('supprimer', o.Bloc, o.Numero);
        end
    end
end
