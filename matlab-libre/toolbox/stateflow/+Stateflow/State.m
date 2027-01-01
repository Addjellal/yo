classdef State < matlibre_sf_vue
%STATEFLOW.STATE Un état d'un diagramme Stateflow.
%   S = STATEFLOW.STATE(PARENT) ajoute un état dans PARENT, un
%   STATEFLOW.CHART ou un autre état.
%
%   LabelString est son étiquette : son nom sur la première ligne, puis ses
%   actions — « en: », « du: », « ex: », ou « en, du: » pour plusieurs. Ce qui
%   suit le nom sans préfixe vaut pour l'entrée et le séjour. Name en est le
%   nom ; EntryAction, DuringAction et ExitAction se lisent.
%
%   Position est [gauche haut largeur hauteur]. La place dit le parent : poser
%   Position met l'état dans le plus petit état qui l'entoure, ou dans le
%   diagramme. BadIntersection dit s'il en chevauche un autre.
%
%   Decomposition est celle de ses sous-états, Type ('OR' ou 'AND') celle où
%   il se trouve, ExecutionOrder son rang parmi des états parallèles.
%   IsExplicitlyCommented le met en commentaire, avec ce qu'il contient.
%
%   FIND, GETCHILDREN, GETPARENT, DEFAULTTRANSITIONS, SOURCEDTRANSITIONS,
%   SINKEDTRANSITIONS, INNERTRANSITIONS et OUTERTRANSITIONS parcourent le
%   diagramme. DELETE(S) le retire, avec ses données et ses transitions ; ses
%   sous-états passent à son parent.
%
%   Exemple :
%      sfnew etatEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'etatEssai/Chart');
%      s = Stateflow.State(ch);
%      s.LabelString = ['Marche' newline 'en: y = 1;' newline 'ex: y = 0;'];
%      s.Name                             % 'Marche'
%      s.ExitAction                       % 'y = 0;'
%      close_system('etatEssai', 0);
%
%   Voir aussi STATEFLOW.CHART, STATEFLOW.TRANSITION, STATEFLOW.JUNCTION, SFSTATE.
    methods
        function o = State(varargin)
            o@matlibre_sf_vue('State', varargin{:});
        end

        function trouves = find(o, varargin)
            trouves = matlibre_sf_api('trouver', o, varargin);
        end

        function enfants = getChildren(o)
            enfants = matlibre_sf_api('enfants', o.Bloc, o.Numero);
        end

        function parent = getParent(o)
            parent = matlibre_sf_api('parent', o.Bloc, o.Numero);
        end

        function t = defaultTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'defaut');
        end

        function t = sourcedTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'source');
        end

        function t = sinkedTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'cible');
        end

        function t = innerTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'interne');
        end

        function t = outerTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'externe');
        end

        function delete(o, varargin)
            matlibre_sf_api('supprimer', o.Bloc, o.Numero);
        end
    end
end
