classdef Data < matlibre_sf_vue
%STATEFLOW.DATA Une donnée d'un diagramme Stateflow.
%   D = STATEFLOW.DATA(PARENT) ajoute une donnée, locale. Scope la change :
%   'Input' et 'Output' en font un port du bloc, dont Port est le rang,
%   'Constant', ou 'Parameter', qui lit la variable de même nom.
%
%   DataType est son type ; le poser règle Props.Type. Props porte aussi
%   InitialValue, Array.Size, Complexity, Range... en texte : les champs se
%   posent un à un, D.Props.InitialValue = '0'. À la simulation, une donnée
%   typée se convertit à la fin de chaque réveil du diagramme.
%
%   Ne se simulent pas, et se refusent quand on simule : les portées Data
%   Store Memory, Temporary, Imported et Exported, les types bus, énuméré et
%   string. Range n'est pas vérifié.
%
%   Exemple :
%      sfnew donneeEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'donneeEssai/Chart');
%      d = Stateflow.Data(ch);
%      d.Name = 'seuil';
%      d.Scope = 'Constant';
%      d.Props.InitialValue = '0.5';
%      d.DataType                         % 'double'
%      close_system('donneeEssai', 0);
%
%   Voir aussi STATEFLOW.CHART, STATEFLOW.EVENT, SIMULINK.PARAMETER.
    methods
        function o = Data(varargin)
            o@matlibre_sf_vue('Data', varargin{:});
        end

        function parent = getParent(o)
            parent = matlibre_sf_api('parent', o.Bloc, o.Numero);
        end

        function delete(o, varargin)
            matlibre_sf_api('supprimer', o.Bloc, o.Numero);
        end
    end
end
